// 💡 TransactionIsolationManager Implementation
// Simple transaction isolation without threading (MinGW 6.3.0 compatible)

#include "../include/transaction_isolation.hpp"
#include <iostream>
#include <algorithm>

bool TransactionIsolationManager::beginTransaction()
{
    if (inTransaction)
    {
        std::cerr << "❌ Transaction already active. Please COMMIT or ROLLBACK first." << std::endl;
        return false;
    }

    inTransaction = true;
    operationCount = 0;
    modifiedTables.clear();
    readTables.clear();

    std::cout << "🔄 Transaction isolation enabled. All operations are now tracked." << std::endl;
    return true;
}

bool TransactionIsolationManager::commitTransaction()
{
    if (!inTransaction)
    {
        std::cerr << "⚠️  No active transaction to commit." << std::endl;
        return false;
    }

    std::cout << "✅ Transaction isolation released. " << operationCount
              << " operations committed." << std::endl;

    if (!modifiedTables.empty())
    {
        std::cout << "   Modified tables: ";
        bool first = true;
        for (const auto &table : modifiedTables)
        {
            if (!first)
                std::cout << ", ";
            std::cout << table;
            first = false;
        }
        std::cout << std::endl;
    }

    clear();
    return true;
}

bool TransactionIsolationManager::rollbackTransaction()
{
    if (!inTransaction)
    {
        std::cerr << "⚠️  No active transaction to rollback." << std::endl;
        return false;
    }

    std::cout << "↩️  Transaction isolation released. " << operationCount
              << " operations will be reverted." << std::endl;

    if (!modifiedTables.empty())
    {
        std::cout << "   Reverting changes to: ";
        bool first = true;
        for (const auto &table : modifiedTables)
        {
            if (!first)
                std::cout << ", ";
            std::cout << table;
            first = false;
        }
        std::cout << std::endl;
    }

    clear();
    return true;
}

void TransactionIsolationManager::trackRead(const std::string &table)
{
    if (!inTransaction)
        return;

    readTables.insert(table);
    operationCount++;

    std::cout << "📖 Read tracked: " << table
              << " (op #" << operationCount << ")" << std::endl;
}

void TransactionIsolationManager::trackWrite(const std::string &table)
{
    if (!inTransaction)
        return;

    modifiedTables.insert(table);
    operationCount++;

    std::cout << "✏️  Write tracked: " << table
              << " (op #" << operationCount << ")" << std::endl;
}

bool TransactionIsolationManager::isTableModified(const std::string &table) const
{
    return modifiedTables.find(table) != modifiedTables.end();
}

std::vector<std::string> TransactionIsolationManager::getModifiedTables() const
{
    std::vector<std::string> tables;
    for (const auto &table : modifiedTables)
    {
        tables.push_back(table);
    }
    return tables;
}

void TransactionIsolationManager::printStats() const
{
    std::cout << "\n📊 Transaction Isolation Statistics:" << std::endl;
    std::cout << "  Active Transaction: " << (inTransaction ? "YES" : "NO") << std::endl;
    std::cout << "  Operations: " << operationCount << std::endl;
    std::cout << "  Tables Read: " << readTables.size() << std::endl;
    std::cout << "  Tables Modified: " << modifiedTables.size() << std::endl;

    if (!readTables.empty())
    {
        std::cout << "\n  Read Tables:" << std::endl;
        for (const auto &table : readTables)
        {
            std::cout << "    - " << table << std::endl;
        }
    }

    if (!modifiedTables.empty())
    {
        std::cout << "\n  Modified Tables:" << std::endl;
        for (const auto &table : modifiedTables)
        {
            std::cout << "    - " << table << std::endl;
        }
    }
}

void TransactionIsolationManager::clear()
{
    inTransaction = false;
    operationCount = 0;
    modifiedTables.clear();
    readTables.clear();
}
