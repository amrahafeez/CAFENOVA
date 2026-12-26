-- CAFENOVA: six short queries for the presentation.
-- First run the USE line. Then select one query with the mouse and press F5.
-- None of them changes the data.
USE CAFENOVA;
GO

-- QUERY 1: the items in order 6.
-- Applied:  JOIN and LEFT JOIN, which connect 4 tables by their IDs.
-- Used for: showing who ordered, what they ordered and the price.
--           LEFT JOIN keeps the order even if it has no customer (walk-in).
SELECT c.FullName, m.ItemName, d.Quantity, d.LineTotal
FROM Orders AS o
JOIN OrderDetails AS d ON d.OrderID = o.OrderID
JOIN MenuItems AS m ON m.ItemID = d.ItemID
LEFT JOIN Customers AS c ON c.CustomerID = o.CustomerID
WHERE o.OrderID = 6;

-- QUERY 2: number of items and prices in each category.
-- Applied:  GROUP BY with COUNT, MIN, MAX and AVG. It makes one row per category.
-- Used for: comparing the categories: how many items, and the lowest, highest
--           and average price.
SELECT g.CategoryName, COUNT(*) AS Items,
       MIN(m.Price) AS Lowest, MAX(m.Price) AS Highest,
       CAST(AVG(m.Price) AS DECIMAL(10,2)) AS Average
FROM MenuItems AS m
JOIN Categories AS g ON g.CategoryID = m.CategoryID
GROUP BY g.CategoryName;

-- QUERY 3: items that cost more than the average.
-- Applied:  SUBQUERY. The inner SELECT finds the average price first.
-- Used for: finding the expensive items on the menu.
SELECT ItemName, Price FROM MenuItems
WHERE Price > (SELECT AVG(Price) FROM MenuItems);

-- QUERY 4: customers who ordered more than 3 times.
-- Applied:  GROUP BY with COUNT and SUM, then HAVING. HAVING filters the groups
--           (WHERE filters single rows, HAVING filters after grouping).
-- Used for: finding the regular customers and how much they spent.
SELECT c.FullName, COUNT(*) AS Orders, SUM(o.TotalAmount) AS TotalSpent
FROM Orders AS o
JOIN Customers AS c ON c.CustomerID = o.CustomerID
GROUP BY c.FullName
HAVING COUNT(*) > 3;

-- QUERY 5: ingredients that are running low.
-- Applied:  SELECT from a VIEW. A view is a saved SELECT.
-- Used for: knowing which ingredients the cafe must buy soon.
SELECT IngredientName, StockQuantity, Unit FROM vw_LowStock;

-- QUERY 6: change a price, then undo it. Always run this whole block together.
-- Applied:  TRANSACTION with UPDATE and ROLLBACK.
-- Used for: showing that a change can be cancelled. The old price comes back.
BEGIN TRANSACTION;
SELECT Price AS OldPrice FROM MenuItems WHERE ItemID = 1;
UPDATE MenuItems SET Price = Price + 50 WHERE ItemID = 1;
SELECT Price AS NewPrice FROM MenuItems WHERE ItemID = 1;
ROLLBACK;
SELECT Price AS PriceAfterRollback FROM MenuItems WHERE ItemID = 1;
GO
