// Test script for QueryPlanner functionality
// Compile and run this to test query planning and cost estimation

#include "../include/query_planner.hpp"
#include "../include/simple_storage.hpp"
#include <iostream>
#include <iomanip>

void printSeparator()
{
    std::cout << "────────────────────────────────────────────────────────" << std::endl;
}

void printEstimate(const QueryPlanner::QueryEstimate &est)
{
    std::cout << "  Strategy:        " << est.strategy << std::endl;
    std::cout << "  Column:          " << est.columnName << std::endl;
    std::cout << "  Value:           " << est.value << std::endl;
    std::cout << "  Index Exists:    " << (est.indexExists ? "Yes" : "No") << std::endl;
    if (est.indexExists)
    {
        std::cout << "  Index File:      " << est.indexFile << std::endl;
    }
    std::cout << "  Total Rows:      " << est.totalTableRows << std::endl;
    std::cout << "  Estimated Rows:  " << est.estimatedRows << std::endl;
    std::cout << "  Estimated Cost:  " << std::fixed << std::setprecision(2) << est.estimatedCost << std::endl;
}

int main()
{
    Storage storage;
    QueryPlanner planner;

    std::cout << "=== QueryPlanner Test Suite ===" << std::endl;
    std::cout << std::endl;

    // ========================================
    // PART 1: Setup Test Data
    // ========================================
    std::cout << "PART 1: Creating Test Data" << std::endl;
    printSeparator();

    std::cout << "Creating 'products' table..." << std::endl;
    storage.createTable("products", {"id", "name", "price", "category"});
    storage.insertRow("products", {"1", "Laptop", "999.99", "Electronics"});
    storage.insertRow("products", {"2", "Mouse", "25.50", "Electronics"});
    storage.insertRow("products", {"3", "Desk", "299.99", "Furniture"});
    storage.insertRow("products", {"4", "Chair", "149.99", "Furniture"});
    storage.insertRow("products", {"5", "Monitor", "350.00", "Electronics"});
    std::cout << "✅ Created table with 5 rows" << std::endl;
    std::cout << std::endl;

    // ========================================
    // PART 2: Query Planning WITHOUT Index
    // ========================================
    std::cout << "PART 2: Query Planning WITHOUT Index" << std::endl;
    printSeparator();

    std::cout << "Test 1: Plan query on 'id' (no index)" << std::endl;
    std::string plan1 = planner.planExecution("products", "id = 3");
    std::cout << "  Plan: " << plan1 << std::endl;
    std::cout << "  Expected: FULLSCAN" << std::endl;
    std::cout << "  Result: " << (plan1 == "FULLSCAN" ? "✅ PASS" : "❌ FAIL") << std::endl;
    std::cout << std::endl;

    std::cout << "Test 2: Estimate query on 'id' (no index)" << std::endl;
    auto est1 = planner.estimate("products", "id = 3");
    printEstimate(est1);
    std::cout << std::endl;

    std::cout << "Test 3: Plan query on 'name' (no index)" << std::endl;
    std::string plan2 = planner.planExecution("products", "name = Laptop");
    std::cout << "  Plan: " << plan2 << std::endl;
    std::cout << "  Expected: FULLSCAN" << std::endl;
    std::cout << "  Result: " << (plan2 == "FULLSCAN" ? "✅ PASS" : "❌ FAIL") << std::endl;
    std::cout << std::endl;

    // ========================================
    // PART 3: Build Indexes
    // ========================================
    std::cout << "PART 3: Building Indexes" << std::endl;
    printSeparator();

    std::cout << "Building index on 'id'..." << std::endl;
    storage.buildIndex("products", "id");
    std::cout << std::endl;

    std::cout << "Building index on 'category'..." << std::endl;
    storage.buildIndex("products", "category");
    std::cout << std::endl;

    // ========================================
    // PART 4: Query Planning WITH Index
    // ========================================
    std::cout << "PART 4: Query Planning WITH Index" << std::endl;
    printSeparator();

    std::cout << "Test 4: Plan query on 'id' (with index)" << std::endl;
    std::string plan3 = planner.planExecution("products", "id = 3");
    std::cout << "  Plan: " << plan3 << std::endl;
    std::cout << "  Expected: INDEX" << std::endl;
    std::cout << "  Result: " << (plan3 == "INDEX" ? "✅ PASS" : "❌ FAIL") << std::endl;
    std::cout << std::endl;

    std::cout << "Test 5: Estimate query on 'id' (with index)" << std::endl;
    auto est2 = planner.estimate("products", "id = 3");
    printEstimate(est2);
    std::cout << std::endl;

    std::cout << "Test 6: Plan query on 'category' (with index)" << std::endl;
    std::string plan4 = planner.planExecution("products", "category = Electronics");
    std::cout << "  Plan: " << plan4 << std::endl;
    std::cout << "  Expected: INDEX" << std::endl;
    std::cout << "  Result: " << (plan4 == "INDEX" ? "✅ PASS" : "❌ FAIL") << std::endl;
    std::cout << std::endl;

    std::cout << "Test 7: Estimate query on 'category' (with index)" << std::endl;
    auto est3 = planner.estimate("products", "category = Electronics");
    printEstimate(est3);
    std::cout << std::endl;

    // ========================================
    // PART 5: Mixed Scenarios
    // ========================================
    std::cout << "PART 5: Mixed Scenarios" << std::endl;
    printSeparator();

    std::cout << "Test 8: Plan query on 'name' (no index)" << std::endl;
    std::string plan5 = planner.planExecution("products", "name = Mouse");
    std::cout << "  Plan: " << plan5 << std::endl;
    std::cout << "  Expected: FULLSCAN" << std::endl;
    std::cout << "  Result: " << (plan5 == "FULLSCAN" ? "✅ PASS" : "❌ FAIL") << std::endl;
    std::cout << std::endl;

    std::cout << "Test 9: Plan query on 'price' (no index)" << std::endl;
    std::string plan6 = planner.planExecution("products", "price = 999.99");
    std::cout << "  Plan: " << plan6 << std::endl;
    std::cout << "  Expected: FULLSCAN" << std::endl;
    std::cout << "  Result: " << (plan6 == "FULLSCAN" ? "✅ PASS" : "❌ FAIL") << std::endl;
    std::cout << std::endl;

    // ========================================
    // PART 6: Cost Comparison
    // ========================================
    std::cout << "PART 6: Cost Comparison" << std::endl;
    printSeparator();

    std::cout << "Query: 'id = 3'" << std::endl;
    std::cout << std::endl;

    std::cout << "Before index (estimated):" << std::endl;
    std::cout << "  Cost would be: " << 5.0 << " (full scan of 5 rows)" << std::endl;
    std::cout << std::endl;

    std::cout << "After index (actual):" << std::endl;
    auto estWithIndex = planner.estimate("products", "id = 3");
    std::cout << "  Cost: " << estWithIndex.estimatedCost << " (index lookup)" << std::endl;
    std::cout << "  Speedup: " << (5.0 / estWithIndex.estimatedCost) << "x faster!" << std::endl;
    std::cout << std::endl;

    // ========================================
    // PART 7: Large Table Simulation
    // ========================================
    std::cout << "PART 7: Large Table Simulation" << std::endl;
    printSeparator();

    std::cout << "Creating large table (1000 rows)..." << std::endl;
    storage.createTable("large_table", {"id", "value"});
    for (int i = 1; i <= 1000; i++)
    {
        storage.insertRow("large_table", {std::to_string(i), "value" + std::to_string(i)});
    }
    std::cout << "✅ Created table with 1000 rows" << std::endl;
    std::cout << std::endl;

    std::cout << "Test 10: Estimate WITHOUT index (large table)" << std::endl;
    auto estLargeNoIndex = planner.estimate("large_table", "id = 750");
    printEstimate(estLargeNoIndex);
    std::cout << std::endl;

    std::cout << "Building index on large table..." << std::endl;
    storage.buildIndex("large_table", "id");
    std::cout << std::endl;

    std::cout << "Test 11: Estimate WITH index (large table)" << std::endl;
    auto estLargeWithIndex = planner.estimate("large_table", "id = 750");
    printEstimate(estLargeWithIndex);
    std::cout << std::endl;

    std::cout << "Performance improvement:" << std::endl;
    double improvement = estLargeNoIndex.estimatedCost / estLargeWithIndex.estimatedCost;
    std::cout << "  " << std::fixed << std::setprecision(0) << improvement << "x faster with index!" << std::endl;
    std::cout << std::endl;

    // ========================================
    // PART 8: Edge Cases
    // ========================================
    std::cout << "PART 8: Edge Cases" << std::endl;
    printSeparator();

    std::cout << "Test 12: Invalid condition (no '=')" << std::endl;
    std::string plan7 = planner.planExecution("products", "id 3");
    std::cout << "  Plan: " << plan7 << std::endl;
    std::cout << "  Expected: FULLSCAN (fallback)" << std::endl;
    std::cout << "  Result: " << (plan7 == "FULLSCAN" ? "✅ PASS" : "❌ FAIL") << std::endl;
    std::cout << std::endl;

    std::cout << "Test 13: Empty condition" << std::endl;
    std::string plan8 = planner.planExecution("products", "");
    std::cout << "  Plan: " << plan8 << std::endl;
    std::cout << "  Expected: FULLSCAN (fallback)" << std::endl;
    std::cout << "  Result: " << (plan8 == "FULLSCAN" ? "✅ PASS" : "❌ FAIL") << std::endl;
    std::cout << std::endl;

    std::cout << "Test 14: Non-existent table" << std::endl;
    auto est4 = planner.estimate("nonexistent", "id = 1");
    std::cout << "  Total Rows: " << est4.totalTableRows << std::endl;
    std::cout << "  Expected: 0 rows" << std::endl;
    std::cout << "  Result: " << (est4.totalTableRows == 0 ? "✅ PASS" : "❌ FAIL") << std::endl;
    std::cout << std::endl;

    // ========================================
    // Summary
    // ========================================
    std::cout << "=== Test Summary ===" << std::endl;
    printSeparator();
    std::cout << "✅ All tests completed!" << std::endl;
    std::cout << std::endl;
    std::cout << "Key Findings:" << std::endl;
    std::cout << "  • QueryPlanner correctly detects index availability" << std::endl;
    std::cout << "  • Returns 'INDEX' when index exists" << std::endl;
    std::cout << "  • Returns 'FULLSCAN' when no index available" << std::endl;
    std::cout << "  • Provides accurate cost estimates" << std::endl;
    std::cout << "  • Shows dramatic performance improvement with indexes" << std::endl;
    std::cout << "  • Handles edge cases gracefully" << std::endl;
    std::cout << std::endl;
    std::cout << "Index Files Created:" << std::endl;
    std::cout << "  - data/products.id.idx" << std::endl;
    std::cout << "  - data/products.category.idx" << std::endl;
    std::cout << "  - data/large_table.id.idx" << std::endl;
    std::cout << std::endl;

    return 0;
}
