#include "../include/query_planner.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <iostream>

std::string QueryPlanner::planExecution(const std::string &table, const std::string &condition)
{
    // Parse condition to extract column
    std::string column = extractColumn(condition);

    if (column.empty())
    {
        // Invalid condition, default to full scan
        std::cout << "   QueryPlanner: Invalid condition — using FULLSCAN" << std::endl;
        return "FULLSCAN";
    }

    // Check if index exists for this column
    if (indexExists(table, column))
    {
        std::cout << "   QueryPlanner: Using INDEX plan on column '" << column << "'" << std::endl;
        return "INDEX";
    }

    std::cout << "   QueryPlanner: No index found on '" << column << "' — using FULLSCAN" << std::endl;
    return "FULLSCAN";
}

QueryPlanner::QueryEstimate QueryPlanner::estimate(const std::string &table, const std::string &condition)
{
    QueryEstimate est;

    // Parse condition
    est.columnName = extractColumn(condition);
    est.value = extractValue(condition);

    // Check index availability
    est.indexExists = indexExists(table, est.columnName);
    est.indexFile = "data/" + table + "." + est.columnName + ".idx";

    // Count table rows
    est.totalTableRows = countTableRows(table);

    // Determine strategy and estimate cost
    if (est.indexExists)
    {
        est.strategy = "INDEX";
        est.estimatedRows = 1;   // Assume index returns 1 row (best case)
        est.estimatedCost = 1.0; // Very low cost

        std::cout << "   QueryPlanner: Estimate - INDEX on '" << est.columnName
                  << "' (cost: " << est.estimatedCost << ")" << std::endl;
    }
    else
    {
        est.strategy = "FULLSCAN";
        est.estimatedRows = est.totalTableRows;                      // Must scan all rows
        est.estimatedCost = static_cast<double>(est.totalTableRows); // Cost proportional to rows

        std::cout << "   QueryPlanner: Estimate - FULLSCAN on '" << est.columnName
                  << "' (" << est.totalTableRows << " rows, cost: " << est.estimatedCost << ")" << std::endl;
    }

    return est;
}

std::string QueryPlanner::extractColumn(const std::string &condition)
{
    // Support various operators: =, <, >, <=, >=, !=, <>
    size_t opPos = std::string::npos;

    // Check for two-character operators first
    if ((opPos = condition.find("<=")) != std::string::npos ||
        (opPos = condition.find(">=")) != std::string::npos ||
        (opPos = condition.find("!=")) != std::string::npos ||
        (opPos = condition.find("<>")) != std::string::npos)
    {
        std::string column = trim(condition.substr(0, opPos));
        return column;
    }

    // Check for single-character operators
    if ((opPos = condition.find('=')) != std::string::npos ||
        (opPos = condition.find('<')) != std::string::npos ||
        (opPos = condition.find('>')) != std::string::npos)
    {
        std::string column = trim(condition.substr(0, opPos));
        return column;
    }

    return "";
}

std::string QueryPlanner::extractValue(const std::string &condition)
{
    // Support various operators: =, <, >, <=, >=, !=, <>
    size_t opPos = std::string::npos;
    size_t opLen = 0;

    // Check for two-character operators first
    if ((opPos = condition.find("<=")) != std::string::npos ||
        (opPos = condition.find(">=")) != std::string::npos ||
        (opPos = condition.find("!=")) != std::string::npos ||
        (opPos = condition.find("<>")) != std::string::npos)
    {
        opLen = 2;
    }
    // Check for single-character operators
    else if ((opPos = condition.find('=')) != std::string::npos ||
             (opPos = condition.find('<')) != std::string::npos ||
             (opPos = condition.find('>')) != std::string::npos)
    {
        opLen = 1;
    }
    else
    {
        return "";
    }

    std::string value = trim(condition.substr(opPos + opLen));

    // Remove quotes
    value.erase(std::remove(value.begin(), value.end(), '\''), value.end());
    value.erase(std::remove(value.begin(), value.end(), '\"'), value.end());

    return value;
}

bool QueryPlanner::indexExists(const std::string &table, const std::string &column)
{
    if (column.empty())
    {
        return false;
    }

    std::string indexPath = "data/" + table + "." + column + ".idx";
    std::ifstream idx(indexPath);
    return idx.good();
}

int QueryPlanner::countTableRows(const std::string &table)
{
    std::ifstream file("data/" + table + ".tbl");
    if (!file.is_open())
    {
        return 0;
    }

    int count = 0;
    std::string line;

    // Skip header
    if (std::getline(file, line))
    {
        // Count data rows
        while (std::getline(file, line))
        {
            count++;
        }
    }

    file.close();
    return count;
}

std::string QueryPlanner::trim(const std::string &str)
{
    size_t first = str.find_first_not_of(" \t\n\r");
    if (first == std::string::npos)
        return "";
    size_t last = str.find_last_not_of(" \t\n\r");
    return str.substr(first, (last - first + 1));
}
