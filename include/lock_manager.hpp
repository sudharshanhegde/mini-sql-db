// 💡 LockManager for mini-sql-db v0.8
// Provides thread-safe table-level locking for concurrent transactions
// Supports:
// - Shared locks (multiple readers)
// - Exclusive locks (single writer)
// - Deadlock prevention through timeout
// - Lock statistics and monitoring

#pragma once
#include <string>
#include <map>
#include <set>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>

class LockManager
{
private:
    // Lock information per table
    struct LockInfo
    {
        int sharedCount = 0;                    // Number of shared locks held
        bool exclusive = false;                 // Whether exclusive lock is held
        std::set<std::thread::id> sharedOwners; // Thread IDs holding shared locks
        std::thread::id exclusiveOwner;         // Thread ID holding exclusive lock
    };

    std::map<std::string, LockInfo> locks; // Table name -> lock info
    std::mutex globalMutex;                // Protects the locks map
    std::condition_variable cv;            // For waiting threads

    // Lock statistics
    int totalSharedLocks = 0;
    int totalExclusiveLocks = 0;
    int lockWaits = 0;

public:
    /**
     * Acquire a shared (read) lock on a table.
     * Multiple threads can hold shared locks simultaneously.
     * Blocks if another thread holds an exclusive lock.
     *
     * @param table - Name of the table to lock
     * @return true if lock acquired, false on timeout
     */
    bool sharedLock(const std::string &table);

    /**
     * Acquire an exclusive (write) lock on a table.
     * Only one thread can hold an exclusive lock.
     * Blocks if any other thread holds any lock on the table.
     *
     * @param table - Name of the table to lock
     * @return true if lock acquired, false on timeout
     */
    bool exclusiveLock(const std::string &table);

    /**
     * Release all locks held by the current thread.
     * Should be called at the end of a transaction.
     */
    void unlockAll();

    /**
     * Check if the current thread holds any locks.
     *
     * @return true if current thread holds any locks
     */
    bool hasLocks() const;

    /**
     * Get the number of shared locks on a table.
     *
     * @param table - Name of the table
     * @return Number of shared locks
     */
    int getSharedLockCount(const std::string &table) const;

    /**
     * Check if a table has an exclusive lock.
     *
     * @param table - Name of the table
     * @return true if table has exclusive lock
     */
    bool hasExclusiveLock(const std::string &table) const;

    /**
     * Print lock statistics for debugging.
     */
    void printStats() const;

    /**
     * Reset lock statistics.
     */
    void resetStats();
};
