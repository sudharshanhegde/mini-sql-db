#pragma once
#include <string>
#include <fstream>

class QueryPlanner
{
public:
    // Plan query execution strategy
    std::string planExecution(const std::string &table, const std::string &condition);

    // Estimate query cost (optional, for logging)
    struct QueryEstimate
    {
        std::string strategy;   // "INDEX" or "FULLSCAN"
        int estimatedRows;      // Estimated rows to process
        std::string indexFile;  // Index file path (if using index)
        std::string columnName; // Column in WHERE condition
        std::string value;      // Value in WHERE condition
        bool indexExists;       // Whether index file exists
        int totalTableRows;     // Total rows in table
        double estimatedCost;   // Estimated query cost (arbitrary units)
    };

    QueryEstimate estimate(const std::string &table, const std::string &condition);

private:
    // Helper: Extract column name from condition
    std::string extractColumn(const std::string &condition);

    // Helper: Extract value from condition
    std::string extractValue(const std::string &condition);

    // Helper: Check if index file exists
    bool indexExists(const std::string &table, const std::string &column);

    // Helper: Count total rows in table
    int countTableRows(const std::string &table);

    // Helper: Trim whitespace
    std::string trim(const std::string &str);
};
