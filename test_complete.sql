CREATE TABLE products (id:INT,name:TEXT,price:DOUBLE,stock:INT)
INSERT INTO products VALUES (1,Laptop,999.99,10)
INSERT INTO products VALUES (2,Mouse,24.99,50)
INSERT INTO products VALUES (3,Keyboard,79.99,30)
INSERT INTO products VALUES (4,Monitor,299.99,15)
SELECT * FROM products
BUILD INDEX ON products (price)
SELECT * FROM products WHERE price < 100
BEGIN
INSERT INTO products VALUES (5,Webcam,89.99,25)
INSERT INTO products VALUES (6,Headset,149.99,20)
SELECT * FROM products
COMMIT
SELECT * FROM products
BEGIN
UPDATE products SET stock = 0 WHERE id = 1
DELETE FROM products WHERE id = 2
SELECT * FROM products
ROLLBACK
SELECT * FROM products
