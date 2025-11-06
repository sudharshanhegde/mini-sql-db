#include "../include/executor.hpp"
#include "../include/query_planner.hpp"
#include <iostream>
#include <chrono>

void Executor::execute(const SQLCommand &cmd)
{
    // Log the command being executed
    std::string commandStr = cmd.type;
    if (!cmd.tableName.empty())
    {
        commandStr += " " + cmd.tableName;
    }
    logger.logCommand(commandStr);

    if (cmd.type == "INVALID")
    {
        logger.logResult("Invalid command skipped");
        // Error already printed by parser, just skip execution
        return;
    }

    // Transaction management commands
    if (cmd.type == "BEGIN")
    {
        if (!isolationManager.beginTransaction())
        {
            return; // Error message already printed
        }
        txnManager.begin();
        logger.logCommand("BEGIN TRANSACTION");
        return;
    }
    else if (cmd.type == "COMMIT")
    {
        txnManager.commit();
        isolationManager.commitTransaction();
        logger.logCommand("COMMIT TRANSACTION");
        return;
    }
    else if (cmd.type == "ROLLBACK")
    {
        txnManager.rollback();
        isolationManager.rollbackTransaction();
        logger.logCommand("ROLLBACK TRANSACTION");
        return;
    }

    if (cmd.type == "CREATE")
    {
        if (cmd.columns.empty())
        {
            logger.logResult("CREATE failed - no columns specified");
            std::cout << "⚠️  No columns specified for table creation." << std::endl;
            return;
        }

        // Track write operation
        isolationManager.trackWrite(cmd.tableName);

        storage.createTable(cmd.tableName, cmd.columns);
        logger.logResult("Table '" + cmd.tableName + "' created successfully");
    }
    else if (cmd.type == "INSERT")
    {
        if (cmd.values.empty())
        {
            logger.logResult("INSERT failed - no values provided");
            std::cout << "⚠️  No values provided for INSERT." << std::endl;
            return;
        }

        // Track write operation
        isolationManager.trackWrite(cmd.tableName);

        storage.insertRow(cmd.tableName, cmd.values);
        logger.logResult("Row inserted into '" + cmd.tableName + "'");
    }
    else if (cmd.type == "SELECT")
    {
        // Track read operation
        isolationManager.trackRead(cmd.tableName);

        // Measure execution time and use QueryPlanner for optimization
        QueryPlanner planner;
        auto start = std::chrono::high_resolution_clock::now();

        std::vector<std::string> rows;
        std::string planType = "FULLSCAN";

        if (!cmd.condition.empty())
        {
            // Use QueryPlanner to determine execution strategy
            planType = planner.planExecution(cmd.tableName, cmd.condition);

            // selectWhere() automatically uses index if available
            rows = storage.selectWhere(cmd.tableName, cmd.condition);
        }
        else
        {
            // No WHERE clause, use full scan
            rows = storage.selectAll(cmd.tableName);
        }

        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();

        // Check if query returned results
        if (rows.empty())
        {
            logger.logResult("SELECT returned 0 rows from '" + cmd.tableName + "'");
            std::cout << "⚠️  Table is empty or does not exist." << std::endl;
            return;
        }

        // Log and display execution plan and timing
        std::string logMsg = "SELECT ";
        if (!cmd.condition.empty())
        {
            logMsg += "with WHERE (Plan=" + planType + " Time=" + std::to_string(duration) + "µs) ";
        }
        else
        {
            logMsg += "(Time=" + std::to_string(duration) + "µs) ";
        }
        logMsg += "returned " + std::to_string(rows.size() - 1) + " rows from '" + cmd.tableName + "'";
        logger.logResult(logMsg);

        // Display execution plan and timing to console
        if (!cmd.condition.empty())
        {
            std::cout << "⚙️  Execution Plan: " << planType << " | Time: " << duration << " µs" << std::endl;
        }
        else
        {
            std::cout << "⚙️  Execution Time: " << duration << " µs" << std::endl;
        }

        // Display results
        if (rows.size() == 1)
        {
            std::cout << "⚠️  No rows match the WHERE condition." << std::endl;
            return;
        }

        std::cout << "Results from '" << cmd.tableName << "':" << std::endl;
        std::cout << "----------------------------------------" << std::endl;
        for (const auto &row : rows)
        {
            std::cout << row << std::endl;
        }
        std::cout << "----------------------------------------" << std::endl;
        std::cout << "Total rows: " << (rows.size() - 1) << std::endl;
    }
    else if (cmd.type == "DELETE")
    {
        // Track write operation
        isolationManager.trackWrite(cmd.tableName);

        int deleted = storage.deleteWhere(cmd.tableName, cmd.condition);
        if (deleted >= 0)
        {
            std::cout << "🗑️  Deleted " << deleted << " rows from '" << cmd.tableName << "'." << std::endl;
            logger.logResult("Deleted " + std::to_string(deleted) + " rows from '" + cmd.tableName + "'");
        }
        else
        {
            logger.logError("DELETE failed on table '" + cmd.tableName + "'");
            std::cout << "⚠️  Table not found or invalid condition." << std::endl;
        }
    }
    else if (cmd.type == "UPDATE")
    {
        if (cmd.columns.empty() || cmd.values.empty())
        {
            logger.logError("UPDATE failed - missing SET clause");
            std::cout << "⚠️  Missing SET clause in UPDATE." << std::endl;
            return;
        }

        // Track write operation
        isolationManager.trackWrite(cmd.tableName);

        int updated = storage.updateWhere(cmd.tableName, cmd.columns[0], cmd.values[0], cmd.condition);
        if (updated >= 0)
        {
            std::cout << "🔄 Updated " << updated << " rows in '" << cmd.tableName << "'." << std::endl;
            logger.logResult("Updated " + std::to_string(updated) + " rows in '" + cmd.tableName + "'");
        }
        else
        {
            logger.logError("UPDATE failed on table '" + cmd.tableName + "'");
            std::cout << "⚠️  Table not found or invalid condition." << std::endl;
        }
    }
    else if (cmd.type == "BUILD")
    {
        // BUILD INDEX table column
        if (cmd.columns.empty())
        {
            logger.logError("BUILD INDEX failed - no column specified");
            std::cout << "⚠️  No column specified for BUILD INDEX." << std::endl;
            return;
        }

        // Track write operation
        isolationManager.trackWrite(cmd.tableName);

        std::string columnName = cmd.columns[0];
        storage.buildIndex(cmd.tableName, columnName);

        std::cout << "🔍 Index built successfully on '" << cmd.tableName << "." << columnName << "'" << std::endl;
        logger.logResult("Index built on '" + cmd.tableName + "." + columnName + "'");
    }
    else
    {
        logger.logError("Unsupported command type: " + cmd.type);
        std::cout << "❌ Unsupported command type: " << cmd.type << std::endl;
    }
}
