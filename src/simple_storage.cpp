#include "../include/simple_storage.hpp"
#include <fstream>
#include <iostream>
#include <algorithm>
#include <sstream>

#ifdef _WIN32
#include <direct.h>
#define MKDIR(dir) _mkdir(dir)
#else
#include <sys/stat.h>
#define MKDIR(dir) mkdir(dir, 0755)
#endif

// Helper function to ensure data directory exists
static void ensureDataDirectory()
{
    static bool checked = false;
    if (!checked)
    {
        MKDIR("data");
        checked = true;
    }
}

// Helper function to trim whitespace
static std::string trim(const std::string &str)
{
    size_t first = str.find_first_not_of(" \t\n\r");
    if (first == std::string::npos)
        return "";
    size_t last = str.find_last_not_of(" \t\n\r");
    return str.substr(first, (last - first + 1));
}

void Storage::createTable(const std::string &name, const std::vector<std::string> &columns)
{
    ensureDataDirectory();
    std::ofstream file("data/" + name + ".tbl");
    if (!file.is_open())
    {
        std::cerr << "   Error: Could not create table file '" << name << ".tbl'." << std::endl;
        return;
    }
    for (size_t i = 0; i < columns.size(); ++i)
    {
        file << columns[i];
        if (i < columns.size() - 1)
            file << ",";
    }
    file << std::endl;
    file.close();
    std::cout << "   Table '" << name << "' created successfully." << std::endl;
}

void Storage::insertRow(const std::string &table, const std::vector<std::string> &values)
{
    ensureDataDirectory();
    std::ofstream file("data/" + table + ".tbl", std::ios::app);
    if (!file.is_open())
    {
        std::cerr << "   Error: Table '" << table << "' not found." << std::endl;
        return;
    }
    for (size_t i = 0; i < values.size(); ++i)
    {
        file << values[i];
        if (i < values.size() - 1)
            file << ",";
    }
    file << std::endl;
    file.close();
    std::cout << "   Row inserted into '" << table << "'." << std::endl;
}

std::vector<std::string> Storage::selectAll(const std::string &table)
{
    ensureDataDirectory();
    std::vector<std::string> rows;
    std::ifstream file("data/" + table + ".tbl");
    if (!file.is_open())
    {
        std::cerr << "   Error: Could not open table '" << table << "'." << std::endl;
        return rows;
    }
    std::string line;
    while (std::getline(file, line))
    {
        rows.push_back(line);
    }
    file.close();
    return rows;
}

std::vector<std::string> Storage::selectWhere(const std::string &table, const std::string &condition)
{
    std::vector<std::string> result;
    std::ifstream file("data/" + table + ".tbl");
    if (!file.is_open())
    {
        std::cerr << "   Error: Could not open table '" << table << "'." << std::endl;
        return result;
    }

    std::string headers;
    if (!std::getline(file, headers))
    {
        return result;
    }

    std::vector<std::string> columns;
    std::istringstream hs(headers);
    std::string col;
    while (std::getline(hs, col, ','))
    {
        std::string trimmedCol = trim(col);
        // Extract column name without type (e.g., "name:TEXT" -> "name")
        size_t colonPos = trimmedCol.find(':');
        if (colonPos != std::string::npos)
        {
            trimmedCol = trimmedCol.substr(0, colonPos);
        }
        columns.push_back(trimmedCol);
    }

    // Parse condition: support =, <, >, <=, >=, !=, <>
    size_t opPos = std::string::npos;
    size_t opLen = 0;
    std::string op;

    // Check for two-character operators first
    if ((opPos = condition.find("<=")) != std::string::npos)
    {
        opLen = 2;
        op = "<=";
    }
    else if ((opPos = condition.find(">=")) != std::string::npos)
    {
        opLen = 2;
        op = ">=";
    }
    else if ((opPos = condition.find("!=")) != std::string::npos)
    {
        opLen = 2;
        op = "!=";
    }
    else if ((opPos = condition.find("<>")) != std::string::npos)
    {
        opLen = 2;
        op = "<>";
    }
    // Check for single-character operators
    else if ((opPos = condition.find('=')) != std::string::npos)
    {
        opLen = 1;
        op = "=";
    }
    else if ((opPos = condition.find('<')) != std::string::npos)
    {
        opLen = 1;
        op = "<";
    }
    else if ((opPos = condition.find('>')) != std::string::npos)
    {
        opLen = 1;
        op = ">";
    }
    else
    {
        std::cerr << "   Error: Invalid condition format. Expected 'column operator value'." << std::endl;
        return result;
    }

    std::string condCol = trim(condition.substr(0, opPos));
    std::string condVal = trim(condition.substr(opPos + opLen));
    // Remove quotes from value if present
    condVal.erase(std::remove(condVal.begin(), condVal.end(), '\''), condVal.end());
    condVal.erase(std::remove(condVal.begin(), condVal.end(), '\"'), condVal.end());

    // Add header row to result
    result.push_back(headers);

    // Index can only be used for equality (=) comparisons
    if (op == "=")
    {
        // Try using index if available
        std::ifstream idx("data/" + table + "." + condCol + ".idx");
        if (idx.good())
        {
            // Collect all matching line numbers from index
            std::vector<int> matchingLines;
            std::string idxLine;
            while (std::getline(idx, idxLine))
            {
                size_t pos = idxLine.find(':');
                if (pos != std::string::npos)
                {
                    std::string key = trim(idxLine.substr(0, pos));
                    std::string lineNumStr = trim(idxLine.substr(pos + 1));
                    if (key == condVal)
                    {
                        matchingLines.push_back(std::stoi(lineNumStr));
                    }
                }
            }
            idx.close();

            // Read the table file and collect matching rows
            if (!matchingLines.empty())
            {
                std::string line;
                int current = 1;
                size_t nextMatchIdx = 0;

                while (std::getline(file, line) && nextMatchIdx < matchingLines.size())
                {
                    if (current == matchingLines[nextMatchIdx])
                    {
                        result.push_back(line);
                        nextMatchIdx++;
                    }
                    current++;
                }
            }

            file.close();
            return result;
        }
    }

    // Fallback: full table scan
    int condIdx = -1;
    for (size_t i = 0; i < columns.size(); ++i)
    {
        if (columns[i] == condCol)
        {
            condIdx = static_cast<int>(i);
            break;
        }
    }

    if (condIdx == -1)
    {
        std::cerr << "   Error: Column '" << condCol << "' not found in table '" << table << "'." << std::endl;
        file.close();
        return result;
    }

    std::string line;
    while (std::getline(file, line))
    {
        std::istringstream ls(line);
        std::vector<std::string> vals;
        std::string v;
        while (std::getline(ls, v, ','))
        {
            vals.push_back(trim(v));
        }

        if (condIdx < static_cast<int>(vals.size()))
        {
            std::string cellValue = trim(vals[condIdx]);
            bool matches = false;

            // Perform comparison based on operator
            if (op == "=")
            {
                matches = (cellValue == condVal);
            }
            else if (op == "!=" || op == "<>")
            {
                matches = (cellValue != condVal);
            }
            else
            {
                // Try numeric comparison for <, >, <=, >=
                try
                {
                    double cellNum = std::stod(cellValue);
                    double condNum = std::stod(condVal);

                    if (op == "<")
                        matches = (cellNum < condNum);
                    else if (op == ">")
                        matches = (cellNum > condNum);
                    else if (op == "<=")
                        matches = (cellNum <= condNum);
                    else if (op == ">=")
                        matches = (cellNum >= condNum);
                }
                catch (...)
                {
                    // Not numeric, try string comparison
                    if (op == "<")
                        matches = (cellValue < condVal);
                    else if (op == ">")
                        matches = (cellValue > condVal);
                    else if (op == "<=")
                        matches = (cellValue <= condVal);
                    else if (op == ">=")
                        matches = (cellValue >= condVal);
                }
            }

            if (matches)
            {
                result.push_back(line);
            }
        }
    }

    file.close();
    return result;
}

int Storage::deleteWhere(const std::string &table, const std::string &condition)
{
    ensureDataDirectory();
    std::vector<std::string> rows = selectAll(table);
    if (rows.empty())
    {
        return -1; // Table not found or empty
    }

    int deletedCount = 0;
    std::vector<std::string> remainingRows;
    remainingRows.push_back(rows[0]); // Keep header

    // If no condition (DELETE FROM table), delete all rows
    if (condition.empty())
    {
        deletedCount = static_cast<int>(rows.size() - 1);
        // Write back only the header
        std::ofstream file("data/" + table + ".tbl");
        if (file.is_open())
        {
            file << rows[0] << std::endl;
            file.close();
        }
        return deletedCount;
    }

    // Parse condition: column = value
    size_t eqPos = condition.find('=');
    if (eqPos == std::string::npos)
    {
        std::cerr << "   Invalid WHERE condition in DELETE." << std::endl;
        return -1;
    }

    std::string column = condition.substr(0, eqPos);
    std::string value = condition.substr(eqPos + 1);

    // Trim spaces
    column.erase(0, column.find_first_not_of(" \t"));
    column.erase(column.find_last_not_of(" \t") + 1);
    value.erase(0, value.find_first_not_of(" \t"));
    value.erase(value.find_last_not_of(" \t") + 1);

    // Parse header to find column index
    std::string header = rows[0];
    std::vector<std::string> columnNames;
    size_t pos = 0;
    while ((pos = header.find(',')) != std::string::npos)
    {
        std::string colName = header.substr(0, pos);
        // Strip type info (e.g., "id:INT" -> "id")
        size_t colonPos = colName.find(':');
        if (colonPos != std::string::npos)
        {
            colName = colName.substr(0, colonPos);
        }
        columnNames.push_back(colName);
        header.erase(0, pos + 1);
    }
    // Handle last column
    std::string lastCol = header;
    size_t colonPos = lastCol.find(':');
    if (colonPos != std::string::npos)
    {
        lastCol = lastCol.substr(0, colonPos);
    }
    columnNames.push_back(lastCol);

    int columnIndex = -1;
    for (size_t i = 0; i < columnNames.size(); i++)
    {
        if (columnNames[i] == column)
        {
            columnIndex = static_cast<int>(i);
            break;
        }
    }

    if (columnIndex == -1)
    {
        std::cerr << "   Column '" << column << "' not found in table." << std::endl;
        return -1;
    }

    // Filter rows that don't match the condition (keep them)
    for (size_t i = 1; i < rows.size(); i++)
    {
        std::string row = rows[i];
        std::vector<std::string> values;
        pos = 0;
        while ((pos = row.find(',')) != std::string::npos)
        {
            values.push_back(row.substr(0, pos));
            row.erase(0, pos + 1);
        }
        values.push_back(row);

        if (columnIndex < static_cast<int>(values.size()) && values[columnIndex] == value)
        {
            deletedCount++;
        }
        else
        {
            remainingRows.push_back(rows[i]);
        }
    }

    // Write remaining rows back to file
    std::ofstream file("data/" + table + ".tbl");
    if (!file.is_open())
    {
        std::cerr << "   Error: Could not write to table '" << table << "'." << std::endl;
        return -1;
    }
    for (const auto &row : remainingRows)
    {
        file << row << std::endl;
    }
    file.close();

    return deletedCount;
}

int Storage::updateWhere(const std::string &table, const std::string &column, const std::string &value, const std::string &condition)
{
    ensureDataDirectory();
    std::vector<std::string> rows = selectAll(table);
    if (rows.empty())
    {
        return -1; // Table not found or empty
    }

    int updatedCount = 0;

    // Parse header to find column index for SET column
    std::string header = rows[0];
    std::vector<std::string> columnNames;
    size_t pos = 0;
    while ((pos = header.find(',')) != std::string::npos)
    {
        std::string colName = header.substr(0, pos);
        // Strip type info (e.g., "stock:INT" -> "stock")
        size_t colonPos = colName.find(':');
        if (colonPos != std::string::npos)
        {
            colName = colName.substr(0, colonPos);
        }
        columnNames.push_back(colName);
        header.erase(0, pos + 1);
    }
    // Handle last column
    std::string lastCol = header;
    size_t colonPos = lastCol.find(':');
    if (colonPos != std::string::npos)
    {
        lastCol = lastCol.substr(0, colonPos);
    }
    columnNames.push_back(lastCol);

    int setColumnIndex = -1;
    for (size_t i = 0; i < columnNames.size(); i++)
    {
        if (columnNames[i] == column)
        {
            setColumnIndex = static_cast<int>(i);
            break;
        }
    }

    if (setColumnIndex == -1)
    {
        std::cerr << "   Column '" << column << "' not found in table." << std::endl;
        return -1;
    }

    // Parse WHERE condition if provided
    int whereColumnIndex = -1;
    std::string whereValue;
    if (!condition.empty())
    {
        size_t eqPos = condition.find('=');
        if (eqPos == std::string::npos)
        {
            std::cerr << "   Invalid WHERE condition in UPDATE." << std::endl;
            return -1;
        }

        std::string whereColumn = condition.substr(0, eqPos);
        whereValue = condition.substr(eqPos + 1);

        // Trim spaces
        whereColumn.erase(0, whereColumn.find_first_not_of(" \t"));
        whereColumn.erase(whereColumn.find_last_not_of(" \t") + 1);
        whereValue.erase(0, whereValue.find_first_not_of(" \t"));
        whereValue.erase(whereValue.find_last_not_of(" \t") + 1);

        for (size_t i = 0; i < columnNames.size(); i++)
        {
            if (columnNames[i] == whereColumn)
            {
                whereColumnIndex = static_cast<int>(i);
                break;
            }
        }

        if (whereColumnIndex == -1)
        {
            std::cerr << "   WHERE column '" << whereColumn << "' not found in table." << std::endl;
            return -1;
        }
    }

    std::vector<std::string> updatedRows;
    updatedRows.push_back(rows[0]); // Keep header

    // Update matching rows
    for (size_t i = 1; i < rows.size(); i++)
    {
        std::string row = rows[i];
        std::vector<std::string> values;
        pos = 0;
        while ((pos = row.find(',')) != std::string::npos)
        {
            values.push_back(row.substr(0, pos));
            row.erase(0, pos + 1);
        }
        values.push_back(row);

        bool shouldUpdate = false;
        if (condition.empty())
        {
            // No WHERE clause, update all rows
            shouldUpdate = true;
        }
        else if (whereColumnIndex >= 0 && whereColumnIndex < static_cast<int>(values.size()))
        {
            // Check WHERE condition
            shouldUpdate = (values[whereColumnIndex] == whereValue);
        }

        if (shouldUpdate && setColumnIndex < static_cast<int>(values.size()))
        {
            values[setColumnIndex] = value;
            updatedCount++;
        }

        // Rebuild row string
        std::string updatedRow;
        for (size_t j = 0; j < values.size(); j++)
        {
            updatedRow += values[j];
            if (j < values.size() - 1)
                updatedRow += ",";
        }
        updatedRows.push_back(updatedRow);
    }

    // Write updated rows back to file
    std::ofstream file("data/" + table + ".tbl");
    if (!file.is_open())
    {
        std::cerr << "   Error: Could not write to table '" << table << "'." << std::endl;
        return -1;
    }
    for (const auto &row : updatedRows)
    {
        file << row << std::endl;
    }
    file.close();

    return updatedCount;
}

void Storage::buildIndex(const std::string &table, const std::string &column)
{
    std::ifstream in("data/" + table + ".tbl");
    if (!in.is_open())
    {
        std::cerr << "   Cannot open table for indexing: " << table << std::endl;
        return;
    }

    std::string headers;
    std::getline(in, headers);

    std::vector<std::string> columns;
    std::string col;
    size_t pos = 0;
    std::string headerCopy = headers;
    while ((pos = headerCopy.find(',')) != std::string::npos)
    {
        col = headerCopy.substr(0, pos);
        std::string trimmedCol = trim(col);
        // Extract column name without type (e.g., "name:TEXT" -> "name")
        size_t colonPos = trimmedCol.find(':');
        if (colonPos != std::string::npos)
        {
            trimmedCol = trimmedCol.substr(0, colonPos);
        }
        columns.push_back(trimmedCol);
        headerCopy.erase(0, pos + 1);
    }
    // Handle last column
    std::string lastCol = trim(headerCopy);
    size_t colonPos = lastCol.find(':');
    if (colonPos != std::string::npos)
    {
        lastCol = lastCol.substr(0, colonPos);
    }
    columns.push_back(lastCol);

    int colIndex = -1;
    for (size_t i = 0; i < columns.size(); ++i)
    {
        if (columns[i] == column)
        {
            colIndex = static_cast<int>(i);
            break;
        }
    }
    if (colIndex == -1)
    {
        std::cerr << "   Column not found for indexing: " << column << std::endl;
        return;
    }

    std::ofstream idx("data/" + table + "." + column + ".idx");
    if (!idx.is_open())
    {
        std::cerr << "   Failed to create index file." << std::endl;
        return;
    }

    std::string line;
    int lineNum = 1;
    while (std::getline(in, line))
    {
        std::vector<std::string> values;
        std::string v;
        size_t p = 0;
        std::string lineCopy = line;
        while ((p = lineCopy.find(',')) != std::string::npos)
        {
            v = lineCopy.substr(0, p);
            values.push_back(trim(v));
            lineCopy.erase(0, p + 1);
        }
        values.push_back(trim(lineCopy));

        if (colIndex < static_cast<int>(values.size()))
        {
            idx << values[colIndex] << ":" << lineNum << std::endl;
        }
        lineNum++;
    }

    std::cout << "   Index built for " << table << "." << column << std::endl;
    in.close();
    idx.close();
}

std::string Storage::findByIndex(const std::string &table, const std::string &column, const std::string &value)
{
    std::ifstream idx("data/" + table + "." + column + ".idx");
    if (!idx.is_open())
        return "";

    std::string line;
    while (std::getline(idx, line))
    {
        size_t pos = line.find(':');
        if (pos != std::string::npos)
        {
            std::string key = trim(line.substr(0, pos));
            std::string lineNum = trim(line.substr(pos + 1));
            if (key == value)
            {
                return lineNum;
            }
        }
    }
    return "";
}
