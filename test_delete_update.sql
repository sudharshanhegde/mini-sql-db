-- Test Script for DELETE and UPDATE Commands
-- mini-sql-db v0.4

-- Setup: Create a test table
CREATE TABLE employees (id, name, department, salary);

-- Insert test data
INSERT INTO employees VALUES (1, Alice, Engineering, 75000);
INSERT INTO employees VALUES (2, Bob, Marketing, 65000);
INSERT INTO employees VALUES (3, Charlie, Engineering, 80000);
INSERT INTO employees VALUES (4, Diana, HR, 70000);
INSERT INTO employees VALUES (5, Eve, Marketing, 68000);

-- Test 1: SELECT all employees (should show 5 rows)
SELECT * FROM employees;

-- Test 2: UPDATE with WHERE - Give Engineering a raise
UPDATE employees SET salary = 85000 WHERE department = Engineering;

-- Verify: Charlie should now have 85000
SELECT * FROM employees WHERE department = Engineering;

-- Test 3: UPDATE specific employee by ID
UPDATE employees SET name = Robert WHERE id = 2;

-- Verify: ID 2 should now be Robert
SELECT * FROM employees WHERE id = 2;

-- Test 4: DELETE with WHERE - Remove Marketing department
DELETE FROM employees WHERE department = Marketing;

-- Verify: Should only show 3 employees (Alice, Robert/Bob, Charlie, Diana)
SELECT * FROM employees;

-- Test 5: DELETE specific employee
DELETE FROM employees WHERE id = 4;

-- Verify: Diana should be gone
SELECT * FROM employees;

-- Test 6: UPDATE without WHERE - Give everyone a bonus (salary becomes "BONUS")
UPDATE employees SET salary = 90000;

-- Verify: All remaining employees should have 90000
SELECT * FROM employees;

-- Test 7: DELETE without WHERE - Remove all employees
-- Note: This will prompt for confirmation or delete all rows
-- DELETE FROM employees;

-- Final verification
-- SELECT * FROM employees;

-- Cleanup note: To reset, delete data/employees.tbl manually
