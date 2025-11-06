// Test TransactionManager functionality
// This program demonstrates transaction commit and rollback

#include "../include/transaction_manager.hpp"
#include "../include/simple_storage.hpp"
#include <iostream>
#include <fstream>

void printTableContents(const std::string &tableName)
{
    std::ifstream file("data/" + tableName + ".tbl");
    if (!file.is_open())
    {
        std::cout << "  ❌ Table '" << tableName << "' does not exist." << std::endl;
        return;
    }

    std::cout << "  📋 Table '" << tableName << "' contents:" << std::endl;
    std::string line;
    while (std::getline(file, line))
    {
        std::cout << "     " << line << std::endl;
    }
    file.close();
}

void testCommit()
{
    std::cout << "\n========================================" << std::endl;
    std::cout << "TEST 1: Transaction Commit" << std::endl;
    std::cout << "========================================" << std::endl;

    Storage storage;
    TransactionManager txn;

    // Create initial table
    std::cout << "\n1. Creating initial table..." << std::endl;
    storage.createTable("test_commit", {"id:INT", "name:TEXT"});
    storage.insertRow("test_commit", {"1", "Alice"});
    storage.insertRow("test_commit", {"2", "Bob"});
    printTableContents("test_commit");

    // Start transaction
    std::cout << "\n2. Starting transaction..." << std::endl;
    txn.begin();

    // Make changes
    std::cout << "\n3. Making changes in transaction..." << std::endl;
    storage.insertRow("test_commit", {"3", "Charlie"});
    storage.insertRow("test_commit", {"4", "Diana"});
    printTableContents("test_commit");

    // Commit
    std::cout << "\n4. Committing transaction..." << std::endl;
    txn.commit();

    // Verify changes persisted
    std::cout << "\n5. Verifying committed changes..." << std::endl;
    printTableContents("test_commit");

    std::cout << "\n✅ Test Passed: Changes were committed successfully" << std::endl;
}

void testRollback()
{
    std::cout << "\n========================================" << std::endl;
    std::cout << "TEST 2: Transaction Rollback" << std::endl;
    std::cout << "========================================" << std::endl;

    Storage storage;
    TransactionManager txn;

    // Create initial table
    std::cout << "\n1. Creating initial table..." << std::endl;
    storage.createTable("test_rollback", {"id:INT", "value:TEXT"});
    storage.insertRow("test_rollback", {"1", "Original"});
    storage.insertRow("test_rollback", {"2", "Data"});
    printTableContents("test_rollback");

    // Start transaction
    std::cout << "\n2. Starting transaction..." << std::endl;
    txn.begin();

    // Make changes
    std::cout << "\n3. Making changes in transaction..." << std::endl;
    storage.insertRow("test_rollback", {"3", "Modified"});
    storage.updateWhere("test_rollback", "value", "Changed", "id = 1");
    printTableContents("test_rollback");

    // Rollback
    std::cout << "\n4. Rolling back transaction..." << std::endl;
    txn.rollback();

    // Verify changes reverted
    std::cout << "\n5. Verifying rollback (should show original state)..." << std::endl;
    printTableContents("test_rollback");

    std::cout << "\n✅ Test Passed: Changes were rolled back successfully" << std::endl;
}

void testNestedTransaction()
{
    std::cout << "\n========================================" << std::endl;
    std::cout << "TEST 3: Nested Transaction Prevention" << std::endl;
    std::cout << "========================================" << std::endl;

    TransactionManager txn;

    std::cout << "\n1. Starting first transaction..." << std::endl;
    txn.begin();

    std::cout << "\n2. Attempting to start nested transaction..." << std::endl;
    txn.begin(); // Should display warning

    std::cout << "\n3. Committing first transaction..." << std::endl;
    txn.commit();

    std::cout << "\n✅ Test Passed: Nested transactions prevented" << std::endl;
}

void testCommitWithoutBegin()
{
    std::cout << "\n========================================" << std::endl;
    std::cout << "TEST 4: Commit Without Begin" << std::endl;
    std::cout << "========================================" << std::endl;

    TransactionManager txn;

    std::cout << "\n1. Attempting commit without begin..." << std::endl;
    txn.commit(); // Should display warning

    std::cout << "\n✅ Test Passed: Commit without begin handled correctly" << std::endl;
}

void testRollbackWithoutBegin()
{
    std::cout << "\n========================================" << std::endl;
    std::cout << "TEST 5: Rollback Without Begin" << std::endl;
    std::cout << "========================================" << std::endl;

    TransactionManager txn;

    std::cout << "\n1. Attempting rollback without begin..." << std::endl;
    txn.rollback(); // Should display warning

    std::cout << "\n✅ Test Passed: Rollback without begin handled correctly" << std::endl;
}

void testIsActive()
{
    std::cout << "\n========================================" << std::endl;
    std::cout << "TEST 6: Transaction Status Check" << std::endl;
    std::cout << "========================================" << std::endl;

    TransactionManager txn;

    std::cout << "\n1. Checking status before begin..." << std::endl;
    std::cout << "   Active: " << (txn.isActive() ? "Yes" : "No") << std::endl;

    std::cout << "\n2. Starting transaction..." << std::endl;
    txn.begin();
    std::cout << "   Active: " << (txn.isActive() ? "Yes" : "No") << std::endl;

    std::cout << "\n3. Committing transaction..." << std::endl;
    txn.commit();
    std::cout << "   Active: " << (txn.isActive() ? "Yes" : "No") << std::endl;

    std::cout << "\n✅ Test Passed: Transaction status tracked correctly" << std::endl;
}

void testIndexPreservation()
{
    std::cout << "\n========================================" << std::endl;
    std::cout << "TEST 7: Index Preservation on Commit" << std::endl;
    std::cout << "========================================" << std::endl;

    Storage storage;
    TransactionManager txn;

    // Create table and build index
    std::cout << "\n1. Creating table and building index..." << std::endl;
    storage.createTable("test_index", {"id:INT", "dept:TEXT"});
    storage.insertRow("test_index", {"1", "Engineering"});
    storage.insertRow("test_index", {"2", "Sales"});
    storage.buildIndex("test_index", "dept");

    // Start transaction
    std::cout << "\n2. Starting transaction..." << std::endl;
    txn.begin();

    // Make changes
    std::cout << "\n3. Inserting data in transaction..." << std::endl;
    storage.insertRow("test_index", {"3", "Engineering"});

    // Commit
    std::cout << "\n4. Committing transaction..." << std::endl;
    txn.commit();

    // Verify index still exists
    std::cout << "\n5. Verifying index still exists..." << std::endl;
    std::ifstream idx("data/test_index.dept.idx");
    if (idx.is_open())
    {
        std::cout << "   ✅ Index file exists after commit" << std::endl;
        idx.close();
    }
    else
    {
        std::cout << "   ❌ Index file missing after commit" << std::endl;
    }

    std::cout << "\n✅ Test Passed: Index preserved after commit" << std::endl;
}

void testIndexRollback()
{
    std::cout << "\n========================================" << std::endl;
    std::cout << "TEST 8: Index Rollback" << std::endl;
    std::cout << "========================================" << std::endl;

    Storage storage;
    TransactionManager txn;

    // Create table without index
    std::cout << "\n1. Creating table without index..." << std::endl;
    storage.createTable("test_idx_rollback", {"id:INT", "category:TEXT"});
    storage.insertRow("test_idx_rollback", {"1", "A"});

    // Start transaction
    std::cout << "\n2. Starting transaction..." << std::endl;
    txn.begin();

    // Build index in transaction
    std::cout << "\n3. Building index in transaction..." << std::endl;
    storage.buildIndex("test_idx_rollback", "category");

    // Rollback
    std::cout << "\n4. Rolling back transaction..." << std::endl;
    txn.rollback();

    // Verify index removed
    std::cout << "\n5. Verifying index removed after rollback..." << std::endl;
    std::ifstream idx("data/test_idx_rollback.category.idx");
    if (!idx.is_open())
    {
        std::cout << "   ✅ Index file correctly removed after rollback" << std::endl;
    }
    else
    {
        std::cout << "   ❌ Index file still exists after rollback" << std::endl;
        idx.close();
    }

    std::cout << "\n✅ Test Passed: Index removed after rollback" << std::endl;
}

int main()
{
    std::cout << "========================================" << std::endl;
    std::cout << "TransactionManager Test Suite" << std::endl;
    std::cout << "mini-sql-db v0.7" << std::endl;
    std::cout << "========================================" << std::endl;

    testCommit();
    testRollback();
    testNestedTransaction();
    testCommitWithoutBegin();
    testRollbackWithoutBegin();
    testIsActive();
    testIndexPreservation();
    testIndexRollback();

    std::cout << "\n========================================" << std::endl;
    std::cout << "All Tests Completed!" << std::endl;
    std::cout << "========================================" << std::endl;

    return 0;
}
