#include "../include/parser.hpp"
#include <sstream>
#include <algorithm>
#include <cctype>
#include <iostream>

static std::string toUpper(const std::string &str)
{
    std::string out = str;
    std::transform(out.begin(), out.end(), out.begin(),
                   [](unsigned char c)
                   { return std::toupper(c); });
    return out;
}

static std::string trim(const std::string &str)
{
    size_t first = str.find_first_not_of(" \t\n\r");
    if (first == std::string::npos)
        return "";
    size_t last = str.find_last_not_of(" \t\n\r");
    return str.substr(first, (last - first + 1));
}

static std::vector<std::string> parseParentheses(const std::string &str)
{
    std::vector<std::string> result;
    size_t start = str.find('(');
    size_t end = str.find(')');

    if (start == std::string::npos || end == std::string::npos)
        return result;

    std::string content = str.substr(start + 1, end - start - 1);
    std::istringstream ss(content);
    std::string token;

    while (std::getline(ss, token, ','))
    {
        token = trim(token);
        // For CREATE TABLE, extract column name
        // Handle both "column_name" and "type column_name" formats
        size_t spacePos = token.find(' ');
        if (spacePos != std::string::npos)
        {
            // If there's a space, the column name could be before or after it
            // Check if the first word looks like a type (int, char, varchar, etc.)
            std::string firstWord = token.substr(0, spacePos);
            std::string firstWordUpper = toUpper(firstWord);

            // Common SQL type keywords
            if (firstWordUpper == "INT" || firstWordUpper == "INTEGER" ||
                firstWordUpper == "CHAR" || firstWordUpper == "VARCHAR" ||
                firstWordUpper == "TEXT" || firstWordUpper == "FLOAT" ||
                firstWordUpper == "DOUBLE" || firstWordUpper == "BOOLEAN" ||
                firstWordUpper == "DATE" || firstWordUpper == "DATETIME")
            {
                // Type comes first, column name is after the space
                token = trim(token.substr(spacePos + 1));
            }
            else
            {
                // Column name comes first, type is after (standard SQL)
                token = firstWord;
            }
        }
        if (!token.empty())
        {
            result.push_back(token);
        }
    }

    return result;
}

SQLCommand Parser::parse(const std::string &input)
{
    SQLCommand cmd;
    std::string clean = input;
    clean.erase(remove(clean.begin(), clean.end(), ';'), clean.end());

    std::istringstream iss(clean);
    std::string word;
    iss >> word;

    if (word.empty())
    {
        cmd.type = "INVALID";
        std::cerr << "❌ Error: Empty command." << std::endl;
        return cmd;
    }

    cmd.type = toUpper(word);

    // Transaction control commands (no additional parsing needed)
    if (cmd.type == "BEGIN" || cmd.type == "COMMIT" || cmd.type == "ROLLBACK")
    {
        // These commands don't require any additional parameters
        return cmd;
    }

    if (cmd.type == "CREATE")
    {
        iss >> word; // expect TABLE
        if (toUpper(word) != "TABLE")
        {
            std::cerr << "❌ Syntax error: expected 'TABLE' after CREATE." << std::endl;
            cmd.type = "INVALID";
            return cmd;
        }
        if (!(iss >> cmd.tableName))
        {
            std::cerr << "❌ Missing table name." << std::endl;
            cmd.type = "INVALID";
            return cmd;
        }

        // Remove parenthesis from table name if attached (e.g., "sudha(int" -> "sudha")
        size_t parenPos = cmd.tableName.find('(');
        if (parenPos != std::string::npos)
        {
            cmd.tableName = cmd.tableName.substr(0, parenPos);
        }

        // Extract columns from parentheses
        cmd.columns = parseParentheses(clean);
        if (cmd.columns.empty())
        {
            std::cerr << "❌ Missing column definition in CREATE TABLE." << std::endl;
            cmd.type = "INVALID";
            return cmd;
        }
    }
    else if (cmd.type == "INSERT")
    {
        iss >> word; // expect INTO
        if (toUpper(word) != "INTO")
        {
            std::cerr << "❌ Syntax error: expected 'INTO' after INSERT." << std::endl;
            cmd.type = "INVALID";
            return cmd;
        }
        if (!(iss >> cmd.tableName))
        {
            std::cerr << "❌ Missing table name in INSERT." << std::endl;
            cmd.type = "INVALID";
            return cmd;
        }
        // Read the rest and check for VALUES keyword
        std::string rest;
        std::getline(iss, rest);
        std::string restUpper = toUpper(rest);
        if (restUpper.find("VALUES") == std::string::npos)
        {
            std::cerr << "❌ Syntax error: expected 'VALUES' after table name." << std::endl;
            cmd.type = "INVALID";
            return cmd;
        }
        // Extract values from parentheses
        cmd.values = parseParentheses(clean);
        if (cmd.values.empty())
        {
            std::cerr << "❌ Missing VALUES section in INSERT." << std::endl;
            cmd.type = "INVALID";
            return cmd;
        }
    }
    else if (cmd.type == "SELECT")
    {
        iss >> word; // expect *
        if (word != "*")
        {
            std::cerr << "❌ Only SELECT * is supported." << std::endl;
            cmd.type = "INVALID";
            return cmd;
        }
        iss >> word; // expect FROM
        if (toUpper(word) != "FROM")
        {
            std::cerr << "❌ Syntax error: expected 'FROM' after SELECT *." << std::endl;
            cmd.type = "INVALID";
            return cmd;
        }
        if (!(iss >> cmd.tableName))
        {
            std::cerr << "❌ Missing table name in SELECT." << std::endl;
            cmd.type = "INVALID";
            return cmd;
        }

        // Check for WHERE clause
        std::string rest;
        std::getline(iss, rest);
        rest = trim(rest);

        if (!rest.empty())
        {
            std::string restUpper = toUpper(rest);
            size_t wherePos = restUpper.find("WHERE");

            if (wherePos != std::string::npos)
            {
                // Extract condition after WHERE keyword
                std::string condition = rest.substr(wherePos + 5); // skip "WHERE"
                cmd.condition = trim(condition);

                if (cmd.condition.empty())
                {
                    std::cerr << "❌ Missing condition after WHERE." << std::endl;
                    cmd.type = "INVALID";
                    return cmd;
                }
            }
            else
            {
                // Extra text after table name but not WHERE clause
                std::cerr << "❌ Unexpected text after table name: '" << rest << "'" << std::endl;
                cmd.type = "INVALID";
                return cmd;
            }
        }
        // If rest is empty, it's a simple SELECT without WHERE (valid)
    }
    else if (cmd.type == "DELETE")
    {
        iss >> word; // expect FROM
        if (toUpper(word) != "FROM")
        {
            std::cerr << "❌ Syntax error: expected 'FROM' after DELETE." << std::endl;
            cmd.type = "INVALID";
            return cmd;
        }
        if (!(iss >> cmd.tableName))
        {
            std::cerr << "❌ Missing table name in DELETE." << std::endl;
            cmd.type = "INVALID";
            return cmd;
        }

        // Check for WHERE clause
        std::string rest;
        std::getline(iss, rest);
        rest = trim(rest);

        if (!rest.empty())
        {
            std::string restUpper = toUpper(rest);
            size_t wherePos = restUpper.find("WHERE");

            if (wherePos != std::string::npos)
            {
                // Extract condition after WHERE keyword
                std::string condition = rest.substr(wherePos + 5); // skip "WHERE"
                cmd.condition = trim(condition);

                if (cmd.condition.empty())
                {
                    std::cerr << "❌ Missing condition after WHERE." << std::endl;
                    cmd.type = "INVALID";
                    return cmd;
                }
            }
            else
            {
                // Extra text after table name but not WHERE clause
                std::cerr << "❌ Unexpected text after table name: '" << rest << "'" << std::endl;
                cmd.type = "INVALID";
                return cmd;
            }
        }
        // If rest is empty, it's a DELETE without WHERE (delete all rows)
    }
    else if (cmd.type == "UPDATE")
    {
        if (!(iss >> cmd.tableName))
        {
            std::cerr << "❌ Missing table name in UPDATE." << std::endl;
            cmd.type = "INVALID";
            return cmd;
        }

        iss >> word; // expect SET
        if (toUpper(word) != "SET")
        {
            std::cerr << "❌ Syntax error: expected 'SET' after UPDATE table_name." << std::endl;
            cmd.type = "INVALID";
            return cmd;
        }

        // Read the rest of the line
        std::string rest;
        std::getline(iss, rest);
        rest = trim(rest);

        if (rest.empty())
        {
            std::cerr << "❌ Missing SET clause in UPDATE." << std::endl;
            cmd.type = "INVALID";
            return cmd;
        }

        // Find WHERE clause if present
        std::string restUpper = toUpper(rest);
        size_t wherePos = restUpper.find("WHERE");

        std::string setClause;
        if (wherePos != std::string::npos)
        {
            setClause = rest.substr(0, wherePos);
            std::string condition = rest.substr(wherePos + 5); // skip "WHERE"
            cmd.condition = trim(condition);

            if (cmd.condition.empty())
            {
                std::cerr << "❌ Missing condition after WHERE." << std::endl;
                cmd.type = "INVALID";
                return cmd;
            }
        }
        else
        {
            setClause = rest;
        }

        setClause = trim(setClause);

        // Parse SET clause: column = value
        size_t eqPos = setClause.find('=');
        if (eqPos == std::string::npos)
        {
            std::cerr << "❌ Invalid SET clause: expected format 'column = value'." << std::endl;
            cmd.type = "INVALID";
            return cmd;
        }

        std::string column = setClause.substr(0, eqPos);
        std::string value = setClause.substr(eqPos + 1);

        column = trim(column);
        value = trim(value);

        if (column.empty() || value.empty())
        {
            std::cerr << "❌ Invalid SET clause: column or value is empty." << std::endl;
            cmd.type = "INVALID";
            return cmd;
        }

        cmd.columns.push_back(column);
        cmd.values.push_back(value);
    }
    else if (cmd.type == "BUILD")
    {
        // BUILD INDEX ON table (column)
        iss >> word; // expect INDEX
        if (toUpper(word) != "INDEX")
        {
            std::cerr << "❌ Syntax error: expected 'INDEX' after BUILD." << std::endl;
            cmd.type = "INVALID";
            return cmd;
        }

        iss >> word; // expect ON
        if (toUpper(word) != "ON")
        {
            std::cerr << "❌ Syntax error: expected 'ON' after BUILD INDEX." << std::endl;
            cmd.type = "INVALID";
            return cmd;
        }

        if (!(iss >> cmd.tableName))
        {
            std::cerr << "❌ Missing table name in BUILD INDEX." << std::endl;
            cmd.type = "INVALID";
            return cmd;
        }

        // Extract column from parentheses
        std::string rest;
        std::getline(iss, rest);
        std::vector<std::string> columns = parseParentheses(rest);

        if (columns.empty())
        {
            std::cerr << "❌ Missing column name in BUILD INDEX. Use format: BUILD INDEX ON table (column)" << std::endl;
            cmd.type = "INVALID";
            return cmd;
        }

        cmd.columns.push_back(columns[0]); // Use first column
    }
    else
    {
        cmd.type = "INVALID";
        std::cerr << "❌ Unknown command: " << word << std::endl;
    }

    return cmd;
}
