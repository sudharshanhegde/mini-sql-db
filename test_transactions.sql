-- Test Transaction Commands in SQL
-- This script tests BEGIN, COMMIT, and ROLLBACK commands

-- Create a test table
CREATE TABLE txn_test (id:INT,name:TEXT,status:TEXT)

-- Insert initial data
INSERT INTO txn_test VALUES (1,Alice,Active)
INSERT INTO txn_test VALUES (2,Bob,Active)

-- View initial state
SELECT * FROM txn_test

-- Test 1: Transaction with COMMIT
BEGIN
INSERT INTO txn_test VALUES (3,Charlie,Pending)
INSERT INTO txn_test VALUES (4,Diana,Pending)
SELECT * FROM txn_test
COMMIT

-- Verify changes persisted after COMMIT
SELECT * FROM txn_test

-- Test 2: Transaction with ROLLBACK
BEGIN
INSERT INTO txn_test VALUES (5,Eve,Temporary)
UPDATE txn_test SET status = Deleted WHERE id = 1
SELECT * FROM txn_test
ROLLBACK

-- Verify changes reverted after ROLLBACK (should not have Eve, Alice should still be Active)
SELECT * FROM txn_test

exit
