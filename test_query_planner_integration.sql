-- Test QueryPlanner Integration with Executor
-- This test verifies the executor uses QueryPlanner and shows timing

-- Create a test table
CREATE TABLE employees name:TEXT,age:INT,department:TEXT

-- Insert test data
INSERT INTO employees Alice,30,Engineering
INSERT INTO employees Bob,25,Marketing
INSERT INTO employees Charlie,35,Engineering
INSERT INTO employees Diana,28,Sales
INSERT INTO employees Eve,32,Engineering

-- SELECT without WHERE (should show timing only)
SELECT FROM employees

-- SELECT with WHERE but no index (should show FULLSCAN plan)
SELECT FROM employees WHERE department = Engineering

-- Build index on department column
BUILD INDEX employees department

-- SELECT with WHERE and index (should show INDEX plan)
SELECT FROM employees WHERE department = Engineering

-- SELECT with WHERE on different column (should show FULLSCAN)
SELECT FROM employees WHERE name = Alice

