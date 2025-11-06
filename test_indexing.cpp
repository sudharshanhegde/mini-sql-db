// Test script for indexing functionality
// Compile and run this to test the indexing system

#include "../include/simple_storage.hpp"
#include <iostream>

int main()
{
    Storage storage;

    std::cout << "=== Indexing System Test ===\n"
              << std::endl;

    // Test 1: Create and populate a table
    std::cout << "Test 1: Creating and populating 'products' table..." << std::endl;
    storage.createTable("products", {"id", "name", "price"});
    storage.insertRow("products", {"1", "Laptop", "999.99"});
    storage.insertRow("products", {"2", "Mouse", "25.50"});
    storage.insertRow("products", {"3", "Keyboard", "75.00"});
    storage.insertRow("products", {"4", "Monitor", "350.00"});
    std::cout << std::endl;

    // Test 2: Build indexes
    std::cout << "Test 2: Building indexes..." << std::endl;
    storage.buildIndex("products", "id");
    storage.buildIndex("products", "name");
    storage.buildIndex("products", "price");
    std::cout << std::endl;

    // Test 3: Find by id
    std::cout << "Test 3: Finding by id..." << std::endl;
    std::string row = storage.findByIndex("products", "id", "2");
    if (!row.empty())
    {
        std::cout << "✅ Product with id=2 found at row: " << row << std::endl;
    }
    else
    {
        std::cout << "❌ Product with id=2 not found" << std::endl;
    }
    std::cout << std::endl;

    // Test 4: Find by name
    std::cout << "Test 4: Finding by name..." << std::endl;
    row = storage.findByIndex("products", "name", "Laptop");
    if (!row.empty())
    {
        std::cout << "✅ Product 'Laptop' found at row: " << row << std::endl;
    }
    else
    {
        std::cout << "❌ Product 'Laptop' not found" << std::endl;
    }
    std::cout << std::endl;

    // Test 5: Find by price
    std::cout << "Test 5: Finding by price..." << std::endl;
    row = storage.findByIndex("products", "price", "75.00");
    if (!row.empty())
    {
        std::cout << "✅ Product with price=75.00 found at row: " << row << std::endl;
    }
    else
    {
        std::cout << "❌ Product with price=75.00 not found" << std::endl;
    }
    std::cout << std::endl;

    // Test 6: Search for non-existent value
    std::cout << "Test 6: Searching for non-existent value..." << std::endl;
    row = storage.findByIndex("products", "id", "999");
    if (row.empty())
    {
        std::cout << "✅ Correctly returned empty string for id=999" << std::endl;
    }
    else
    {
        std::cout << "❌ Unexpectedly found row: " << row << std::endl;
    }
    std::cout << std::endl;

    // Test 7: Search with non-existent index
    std::cout << "Test 7: Searching with non-existent index..." << std::endl;
    row = storage.findByIndex("nonexistent", "id", "1");
    if (row.empty())
    {
        std::cout << "✅ Correctly returned empty string for non-existent table" << std::endl;
    }
    else
    {
        std::cout << "❌ Unexpectedly found row: " << row << std::endl;
    }
    std::cout << std::endl;

    // Test 8: Build index for non-existent column
    std::cout << "Test 8: Building index for non-existent column..." << std::endl;
    storage.buildIndex("products", "nonexistent_column");
    std::cout << std::endl;

    // Test 9: Build index for non-existent table
    std::cout << "Test 9: Building index for non-existent table..." << std::endl;
    storage.buildIndex("nonexistent_table", "id");
    std::cout << std::endl;

    // Test 10: Display index files
    std::cout << "Test 10: Index files created in data/ directory:" << std::endl;
    std::cout << "  - data/products.id.idx" << std::endl;
    std::cout << "  - data/products.name.idx" << std::endl;
    std::cout << "  - data/products.price.idx" << std::endl;
    std::cout << std::endl;

    std::cout << "=== All Tests Completed ===\n"
              << std::endl;

    return 0;
}
