#include <iostream>
#include "../include/simple_storage.hpp"

int main()
{
    Storage storage;

    std::cout << "========================================" << std::endl;
    std::cout << " Simple Storage Demo" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << std::endl;

    // Create a table
    std::vector<std::string> columns = {"id", "name", "email"};
    storage.createTable("users", columns);
    std::cout << std::endl;

    // Insert some rows
    storage.insertRow("users", {"1", "Alice", "alice@email.com"});
    storage.insertRow("users", {"2", "Bob", "bob@email.com"});
    storage.insertRow("users", {"3", "Charlie", "charlie@email.com"});
    std::cout << std::endl;

    // Select all rows
    std::cout << "Reading all rows from 'users' table:" << std::endl;
    std::cout << "----------------------------------------" << std::endl;
    std::vector<std::string> rows = storage.selectAll("users");

    if (rows.empty())
    {
        std::cout << "No data found." << std::endl;
    }
    else
    {
        // Print header
        std::cout << "id,name,email" << std::endl;
        std::cout << "----------------------------------------" << std::endl;

        // Print rows
        for (const auto &row : rows)
        {
            std::cout << row << std::endl;
        }
    }

    std::cout << std::endl;
    std::cout << "Total rows: " << rows.size() << std::endl;

    return 0;
}
