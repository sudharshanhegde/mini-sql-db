CREATE TABLE accounts (id:INT,name:TEXT,balance:INT)
INSERT INTO accounts VALUES (1,Alice,1000)
INSERT INTO accounts VALUES (2,Bob,500)
SELECT * FROM accounts
BEGIN
INSERT INTO accounts VALUES (3,Charlie,750)
INSERT INTO accounts VALUES (4,Diana,1250)
SELECT * FROM accounts
COMMIT
SELECT * FROM accounts
BEGIN
INSERT INTO accounts VALUES (5,Eve,2000)
DELETE FROM accounts WHERE id = 1
SELECT * FROM accounts
ROLLBACK
SELECT * FROM accounts
exit
