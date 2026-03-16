# What is this project

This project is a C++17 based mini relational database engine built entirely from scratch with zero external dependencies. It implements a working subset of SQL — you can create tables, insert rows, run SELECT with WHERE filters, update, delete, build indexes, and wrap everything in transactions. All data is persisted to disk using plain files.
The point is not to replace SQLite. The point is to understand how a real database works from the inside — how SQL text becomes a result, how indexes actually speed things up, and how transactions guarantee nothing gets half-written.

## Architecture

```
User types SQL
      │
      ▼
  Parser               →  Turns raw text into a structured SQLCommand
      │
      ▼
  Executor             →  Routes the command, tracks time, coordinates everything
      │
   ┌──┴──────────────────┬──────────────────┐
   ▼                     ▼                  ▼
SimpleStorage       QueryPlanner      TransactionManager
(reads/writes       (INDEX vs         (backup and restore
 .tbl/.idx files)    FULLSCAN)         on BEGIN/COMMIT/ROLLBACK)
   │
   ▼
data/ directory
(employees.tbl, employees.department.idx, ...)
```

Every component is a separate `.hpp`/`.cpp` pair. They don't know about each other — everything is wired together in `executor.cpp` and `main.cpp`.

---

## main.cpp — The entry point

`main.cpp` is a simple read-eval-print loop. It loads config, greets the user, and loops forever:

```cpp
while (true) {
    cout << "> ";
    getline(cin, input);

    if (input == "exit" || input == "quit") break;

    SQLCommand cmd = parser.parse(input);  // Step 1: parse
    executor.execute(cmd);                 // Step 2: execute
}
```

That's the whole engine from the user's perspective. Two calls. `parser.parse()` turns the string into a struct. `executor.execute()` does the actual work. Everything else is behind those two lines.

---

## Parser (parser.hpp, parser.cpp)

The parser converts a raw SQL string into a `SQLCommand` struct. That struct is the internal representation of any command:

```cpp
struct SQLCommand {
    std::string type;                    // "SELECT", "INSERT", "CREATE", etc.
    std::string tableName;               // "employees"
    std::vector<std::string> columns;    // column names for CREATE or SET column in UPDATE
    std::vector<std::string> values;     // values for INSERT or SET value in UPDATE
    std::string condition;               // "department = Engineering" (the WHERE clause)
};
```

`Parser::parse()` strips the semicolon (if any), reads the first word to detect the command type, then branches for each command. Here is how SELECT is parsed as an example:

```cpp
iss >> word; // expect *
iss >> word; // expect FROM
iss >> cmd.tableName;

std::string rest;
std::getline(iss, rest);  // everything after the table name

size_t wherePos = restUpper.find("WHERE");
if (wherePos != std::string::npos) {
    cmd.condition = trim(rest.substr(wherePos + 5));  // skip "WHERE" itself
}
```

The parser also handles `CREATE TABLE` column definitions in two formats:

- `name:TEXT` — the format this project uses natively
- `TEXT name` — standard SQL style (type first, then name)

It detects which format you used by checking if the first word before the space is a known SQL type keyword like `INT`, `TEXT`, `VARCHAR`, etc.

Transaction commands (`BEGIN`, `COMMIT`, `ROLLBACK`) need zero additional parsing — the type alone is enough, so they return immediately after setting `cmd.type`.

---

## SimpleStorage (simple_storage.hpp, simple_storage.cpp)

This is the core of the database. All data lives on disk in the `data/` directory. There is no in-memory cache, no buffer pool. Every operation opens a file, does its work, and closes it.

### On-disk format

**Table file** (`data/employees.tbl`):
```
id:INT,name:TEXT,department:TEXT,age:INT
1,Alice,Engineering,30
2,Bob,Marketing,25
3,Carol,Engineering,28
```

The first line is always the header. It has column names with optional `:TYPE` annotations. Every other line is a row, comma-separated, in the same column order.

**Index file** (`data/employees.department.idx`):
```
Engineering:1
Marketing:2
Engineering:3
```

The format is `value:line_number`. Line numbers here refer to data rows only (not counting the header). So `Engineering:1` means "the value Engineering is in row 1 of the data section".

### createTable()

```cpp
void Storage::createTable(const std::string &name, const std::vector<std::string> &columns) {
    std::ofstream file("data/" + name + ".tbl");
    for (size_t i = 0; i < columns.size(); ++i) {
        file << columns[i];
        if (i < columns.size() - 1) file << ",";
    }
    file << std::endl;
}
```

Creates a `.tbl` file and writes the header line. That is all. The table exists on disk the moment this returns.

### insertRow()

```cpp
void Storage::insertRow(const std::string &table, const std::vector<std::string> &values) {
    std::ofstream file("data/" + table + ".tbl", std::ios::app);  // append mode
    for (size_t i = 0; i < values.size(); ++i) {
        file << values[i];
        if (i < values.size() - 1) file << ",";
    }
    file << std::endl;
}
```

Opens in append mode (`std::ios::app`), writes the values comma-separated, done. Fast — O(1), no reading involved.

### selectWhere() — The smart one

This is the most interesting method. It handles both index-accelerated and full-scan queries.

First it parses the condition to find the operator:

```cpp
// Check two-character operators FIRST to avoid misreading <= as <
if ((opPos = condition.find("<=")) != std::string::npos) { op = "<="; opLen = 2; }
else if ((opPos = condition.find(">=")) != std::string::npos) { op = ">="; opLen = 2; }
else if ((opPos = condition.find("!=")) != std::string::npos) { op = "!="; opLen = 2; }
else if ((opPos = condition.find("<>")) != std::string::npos) { op = "<>"; opLen = 2; }
else if ((opPos = condition.find('=')) != std::string::npos)  { op = "=";  opLen = 1; }
// ...and so on
```

Two-character operators are checked first on purpose. If you check `=` before `<=`, you'd split `<=` at the wrong position and produce garbage.

Then, if the operator is `=`, it tries to use an index:

```cpp
if (op == "=") {
    std::ifstream idx("data/" + table + "." + condCol + ".idx");
    if (idx.good()) {
        // Collect all line numbers where key matches
        std::vector<int> matchingLines;
        while (std::getline(idx, idxLine)) {
            size_t pos = idxLine.find(':');
            std::string key = trim(idxLine.substr(0, pos));
            if (key == condVal) {
                matchingLines.push_back(std::stoi(idxLine.substr(pos + 1)));
            }
        }

        // Read only those specific lines from the table
        int current = 1;
        size_t nextMatchIdx = 0;
        while (std::getline(file, line) && nextMatchIdx < matchingLines.size()) {
            if (current == matchingLines[nextMatchIdx]) {
                result.push_back(line);
                nextMatchIdx++;
            }
            current++;
        }
        return result;  // Done — no full scan needed
    }
}
```

If no index exists (or operator is `<`, `>`, etc.), it falls back to a full table scan — reads every row, parses each into values, compares the target field:

```cpp
while (std::getline(file, line)) {
    // split line by comma into vals[]
    std::string cellValue = trim(vals[condIdx]);

    // Try numeric comparison first, fall back to string
    try {
        double cellNum = std::stod(cellValue);
        double condNum = std::stod(condVal);
        if (op == "<") matches = (cellNum < condNum);
        // ...
    } catch (...) {
        // Not a number — use string comparison
        if (op == "<") matches = (cellValue < condVal);
    }
}
```

The `try/catch` around `stod()` is the type detection: if the value converts to a double, do numeric comparison. If it throws, treat it as a string. This is how the engine handles INT vs TEXT columns without enforcing types at write time.

### updateWhere() and deleteWhere()

Both follow the same pattern: read everything into memory, modify or filter, write everything back:

```cpp
// 1. Load all rows
std::vector<std::string> rows = selectAll(table);

// 2. Process
for (size_t i = 1; i < rows.size(); i++) {  // i=0 is the header
    // split row into values
    // check if WHERE matches
    // modify (update) or skip (delete)
    updatedRows.push_back(modifiedRow);
}

// 3. Rewrite the whole file
std::ofstream file("data/" + table + ".tbl");
for (const auto &row : updatedRows) file << row << std::endl;
```

This means UPDATE and DELETE are always O(n) — the entire table gets rewritten every time. For a small embedded database this is fine, but it means you would not want to run UPDATE on a million-row table.

### buildIndex()

Reads through the table once, and for each row writes `value:lineNumber` into the index file:

```cpp
int lineNum = 1;
while (std::getline(in, line)) {
    // split line into values
    // pick the value at colIndex
    idx << values[colIndex] << ":" << lineNum << std::endl;
    lineNum++;
}
```

After this runs, the `.idx` file is a flat list mapping every value in that column to its row number. Future `=` queries on that column will hit the index instead of scanning the table.

Important: the index is a snapshot. If you insert more rows after building the index, the index does not update automatically. You would need to run `BUILD INDEX` again.

---

## QueryPlanner (query_planner.hpp, query_planner.cpp)

The query planner decides whether a SELECT should use an index or do a full scan. It runs before the storage call and tells the executor (and the user) what path was taken.

```cpp
std::string QueryPlanner::planExecution(const std::string &table, const std::string &condition) {
    std::string column = extractColumn(condition);  // e.g., "department"

    if (indexExists(table, column)) {
        std::cout << " QueryPlanner: Using INDEX plan on column '" << column << "'" << std::endl;
        return "INDEX";
    }

    std::cout << " QueryPlanner: No index found on '" << column << "' — using FULLSCAN" << std::endl;
    return "FULLSCAN";
}
```

`indexExists()` just tries to open the `.idx` file. If it opens successfully, the index exists:

```cpp
bool QueryPlanner::indexExists(const std::string &table, const std::string &column) {
    std::string indexPath = "data/" + table + "." + column + ".idx";
    std::ifstream idx(indexPath);
    return idx.good();
}
```

The planner also has an `estimate()` method that computes a cost score — 1.0 for an index hit (constant cost), or N for a full scan (where N is the row count). This is informational and logged, not used to switch between paths. The executor always trusts that `selectWhere()` will do the right thing internally.

So the output you see when running a SELECT with WHERE looks like this:

```
 QueryPlanner: Using INDEX plan on column 'department'
  Execution Plan: INDEX | Time: 45 µs
```

---

## Executor (executor.hpp, executor.cpp)

The executor is the coordinator. It receives a `SQLCommand`, routes it to the right storage method, times it, and displays results. It also manages transactions and tracks which tables were read or written.

```cpp
void Executor::execute(const SQLCommand &cmd) {
    // Transaction commands
    if (cmd.type == "BEGIN") {
        isolationManager.beginTransaction();
        txnManager.begin();
        return;
    }
    if (cmd.type == "COMMIT") {
        txnManager.commit();
        isolationManager.commitTransaction();
        return;
    }
    // ...

    if (cmd.type == "SELECT") {
        isolationManager.trackRead(cmd.tableName);

        QueryPlanner planner;
        auto start = std::chrono::high_resolution_clock::now();

        std::string planType = planner.planExecution(cmd.tableName, cmd.condition);
        std::vector<std::string> rows = storage.selectWhere(cmd.tableName, cmd.condition);

        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();

        std::cout << "  Execution Plan: " << planType << " | Time: " << duration << " µs" << std::endl;
        // print rows...
    }
}
```

Timing is done with `std::chrono::high_resolution_clock` — microsecond precision. The QueryPlanner runs before `selectWhere()`, prints its decision, then the storage call actually executes. The time you see printed includes both.

`isolationManager.trackRead()` and `trackWrite()` just record which tables were accessed during a transaction, for informational reporting. They don't enforce locking — this is a single-threaded engine.

---

## TransactionManager (transaction_manager.hpp, transaction_manager.cpp)

The transaction manager implements ACID semantics using a simple backup-and-restore strategy. No write-ahead log, no undo journal — just copy the files before you touch them.

### BEGIN

```cpp
void TransactionManager::begin() {
    if (active) {
        std::cerr << "  Transaction already active." << std::endl;
        return;  // No nested transactions
    }

    createDirectory(tempPath);   // creates data/.transaction_temp/
    copyFilesToTemp();            // copies every .tbl and .idx into that folder
    active = true;
}
```

When you call `BEGIN`, every `.tbl` and `.idx` file in `data/` gets copied to `data/.transaction_temp/`. This is the pre-transaction snapshot.

### COMMIT

```cpp
void TransactionManager::commit() {
    deleteTempFiles();   // delete the backup — current state is the committed state
    active = false;
}
```

On commit, just delete the backup. The current files in `data/` are already the result of your work — they stay as-is. The backup was only needed in case of rollback.

### ROLLBACK

```cpp
void TransactionManager::rollback() {
    restoreFilesFromTemp();  // wipe data/ and copy everything back from temp
    deleteTempFiles();        // clean up the temp dir
    active = false;
}
```

On rollback, first delete all current `.tbl` and `.idx` files in `data/`, then copy every file from `.transaction_temp/` back. The database is now exactly as it was before `BEGIN`.

The restore logic handles both `.tbl` and `.idx` files — including indexes — so even a `BUILD INDEX` inside a transaction gets rolled back correctly.

The backup uses a binary copy (`std::ios::binary`, streaming with `src.rdbuf()`), so no text encoding issues:

```cpp
static bool copyFile(const std::string &source, const std::string &destination) {
    std::ifstream src(source, std::ios::binary);
    std::ofstream dst(destination, std::ios::binary);
    dst << src.rdbuf();   // stream entire file content in one shot
    return true;
}
```

The cross-platform directory listing uses `dirent.h` on Linux and `WIN32_FIND_DATA` on Windows — the same logic, just different system calls. Both `#ifdef` branches do the same thing: walk the `data/` directory, find files ending in `.tbl` or `.idx`.

---

## Logger (logger.hpp, logger.cpp)

Every command and result gets appended to `logs/commands.log` with a timestamp. The logger creates the `logs/` directory automatically if it doesn't exist.

Log entries look like this:
```
[2026-03-16 14:23:01] COMMAND: SELECT employees
[2026-03-16 14:23:01] RESULT: SELECT (Plan=INDEX Time=45µs) returned 3 rows from 'employees'
```

This is purely informational — the log is not used for crash recovery or transaction replay.

---

## How a full query flows end-to-end

Let's trace `SELECT * FROM employees WHERE department = Engineering` all the way through:

**Step 1 — Parser**

```
Input:  "SELECT * FROM employees WHERE department = Engineering"
Output: SQLCommand {
    type: "SELECT",
    tableName: "employees",
    condition: "department = Engineering"
}
```

Parser reads tokens one by one: `SELECT` → `*` → `FROM` → `employees` → then `getline` captures `WHERE department = Engineering`, extracts the condition after `WHERE`.

**Step 2 — Executor**

Calls `isolationManager.trackRead("employees")`, creates a `QueryPlanner`, starts the timer.

**Step 3 — QueryPlanner**

Extracts column name `"department"` from the condition. Tries to open `data/employees.department.idx`. If the file opens — returns `"INDEX"`. Otherwise `"FULLSCAN"`.

**Step 4 — SimpleStorage.selectWhere()**

- Opens `data/employees.tbl`, reads header line
- Parses condition: `condCol = "department"`, `op = "="`, `condVal = "Engineering"`
- Since `op == "="`, tries to open `data/employees.department.idx`
- Reads index file line by line, collects line numbers where key is `"Engineering"` → e.g., `[1, 3]`
- Reads `employees.tbl` sequentially, includes only lines 1 and 3
- Returns `["id:INT,name:TEXT,...", "1,Alice,Engineering,30", "3,Carol,Engineering,28"]`

**Step 5 — Executor**

Stops timer. Prints plan type and microsecond duration. Iterates result rows and prints them. Calls `logger.logResult()`.

**Output:**
```
 QueryPlanner: Using INDEX plan on column 'department'
  Execution Plan: INDEX | Time: 45 µs
Results from 'employees':
----------------------------------------
id:INT,name:TEXT,department:TEXT,age:INT
1,Alice,Engineering,30
3,Carol,Engineering,28
----------------------------------------
Total rows: 2
```

---

## How to build and run

Clone or download the project, then:

```bash
cd mini-sql-db
mkdir build
cd build
cmake ..
make
./mini-sql-db
```

**Requires:** CMake 3.10+, any C++17 compiler (GCC, Clang, MSVC).

No external libraries. No package manager. Just the C++ standard library.

---

## CLI commands

```sql
CREATE TABLE employees (id:INT, name:TEXT, department:TEXT, age:INT)
INSERT INTO employees VALUES (1, Alice, Engineering, 30)
INSERT INTO employees VALUES (2, Bob, Marketing, 25)
SELECT * FROM employees
SELECT * FROM employees WHERE department = Engineering
SELECT * FROM employees WHERE age > 26
UPDATE employees SET age=31 WHERE name = Alice
DELETE FROM employees WHERE name = Bob
BUILD INDEX ON employees (department)
SELECT * FROM employees WHERE department = Engineering  -- now uses index
BEGIN
UPDATE employees SET age=35 WHERE name = Alice
ROLLBACK   -- or COMMIT
SHOW CONFIG
exit
```

Operators supported in WHERE: `=`, `!=`, `<>`, `<`, `>`, `<=`, `>=`

---

## Running the tests

The test files are in the project root and need to be compiled manually:

```bash
# Test SELECT WHERE with and without indexes
g++ -std=c++17 test_selectwhere.cpp src/simple_storage.cpp -o test_selectwhere -Iinclude
./test_selectwhere

# Test index building and lookups
g++ -std=c++17 test_indexing.cpp src/simple_storage.cpp -o test_indexing -Iinclude
./test_indexing

# Test query planner decisions
g++ -std=c++17 test_query_planner.cpp src/simple_storage.cpp src/query_planner.cpp -o test_planner -Iinclude
./test_planner

# Test transactions (commit, rollback, nested prevention)
g++ -std=c++17 test_transaction_manager.cpp src/simple_storage.cpp src/transaction_manager.cpp -o test_txn -Iinclude
./test_txn
```

---

## File structure

```
mini-sql-db/
├── CMakeLists.txt
├── commands.txt                   pre-written SQL commands for quick testing
│
├── include/
│   ├── parser.hpp                 SQLCommand struct + Parser class
│   ├── simple_storage.hpp         Storage class (main data layer)
│   ├── executor.hpp               Executor class
│   ├── query_planner.hpp          QueryPlanner + QueryEstimate struct
│   ├── transaction_manager.hpp    TransactionManager class
│   ├── transaction_isolation.hpp  tracks reads/writes per transaction
│   ├── logger.hpp                 Logger class
│   └── config.hpp                 Config class
│
├── src/
│   ├── main.cpp                   REPL loop
│   ├── parser.cpp                 SQL parsing (~400 lines)
│   ├── simple_storage.cpp         file I/O for tables and indexes (~700 lines)
│   ├── executor.cpp               command routing and timing (~220 lines)
│   ├── query_planner.cpp          index vs fullscan decisions (~175 lines)
│   ├── transaction_manager.cpp    backup/restore logic (~407 lines)
│   ├── transaction_isolation.cpp  read/write tracking (~156 lines)
│   ├── logger.cpp                 file logging (~76 lines)
│   └── config.cpp                 config file load/save (~116 lines)
│
├── test_selectwhere.cpp           18 test cases including 1000-row stress test
├── test_indexing.cpp              index build and lookup tests
├── test_query_planner.cpp         planner decision and cost estimate tests
└── test_transaction_manager.cpp   commit, rollback, nested transaction tests

Generated at runtime:
├── data/
│   ├── tablename.tbl              table files (CSV with typed header)
│   ├── tablename.column.idx       index files (value:lineNumber)
│   └── .transaction_temp/         backup during active transactions
└── logs/
    └── commands.log               timestamped command and result log
```

---

## Limitations

- No JOINs — queries work on a single table only
- No aggregate functions (COUNT, SUM, AVG, etc.)
- No ORDER BY or GROUP BY
- No PRIMARY KEY, UNIQUE, or FOREIGN KEY constraints — types and uniqueness are not enforced
- Indexes are not updated on INSERT/UPDATE/DELETE — you must rebuild them manually with `BUILD INDEX`
- UPDATE and DELETE always rewrite the entire table file (no in-place edit)
- Only one transaction at a time — no concurrency
