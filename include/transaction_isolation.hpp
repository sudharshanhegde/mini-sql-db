// 💡 TransactionIsolationManager for mini-sql-db v0.8
// Simple transaction isolation without threading (MinGW 6.3.0 compatible)
// Provides:
// - Transaction-level isolation (no concurrent transactions)
// - Operation tracking for COMMIT/ROLLBACK
// - Conflict detection for nested operations
// - Works with existing TransactionManager

#pragma once
#include <string>
#include <vector>
#include <set>

class TransactionIsolationManager
{
private:
    bool inTransaction;                   // Is there an active transaction?
    std::set<std::string> modifiedTables; // Tables modified in current transaction
    std::set<std::string> readTables;     // Tables read in current transaction
    int operationCount;                   // Number of operations in current transaction

public:
    TransactionIsolationManager()
        : inTransaction(false), operationCount(0) {}

    /**
     * Begin a new transaction (called by BEGIN command)
     * Returns false if already in transaction
     */
    bool beginTransaction();

    /**
     * Commit current transaction (called by COMMIT command)
     * Returns false if not in transaction
     */
    bool commitTransaction();

    /**
     * Rollback current transaction (called by ROLLBACK command)
     * Returns false if not in transaction
     */
    bool rollbackTransaction();

    /**
     * Check if currently in a transaction
     */
    bool isInTransaction() const { return inTransaction; }

    /**
     * Track a read operation on a table
     */
    void trackRead(const std::string &table);

    /**
     * Track a write operation (INSERT/UPDATE/DELETE) on a table
     */
    void trackWrite(const std::string &table);

    /**
     * Check if a table has been modified in current transaction
     */
    bool isTableModified(const std::string &table) const;

    /**
     * Get number of operations in current transaction
     */
    int getOperationCount() const { return operationCount; }

    /**
     * Get list of modified tables
     */
    std::vector<std::string> getModifiedTables() const;

    /**
     * Print transaction statistics
     */
    void printStats() const;

    /**
     * Clear all tracking data (called after COMMIT/ROLLBACK)
     */
    void clear();
};
