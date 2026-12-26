-- CAFENOVA database: creates the database and its 11 tables.
-- Run the numbered scripts in order, 01 to 04. Each one needs to run only once.

-- Applied:  CREATE DATABASE.
-- Used for: making the CAFENOVA database.
CREATE DATABASE CAFENOVA;
GO
USE CAFENOVA;
GO

-- TABLE 1: Categories
-- Applied:  CREATE TABLE with PRIMARY KEY and UNIQUE.
-- Used for: storing the menu groups, such as Tea and Food.
CREATE TABLE Categories (
    CategoryID   INT IDENTITY(1,1) PRIMARY KEY,
    CategoryName NVARCHAR(50) NOT NULL UNIQUE
);

-- TABLE 2: MenuItems
-- Applied:  CREATE TABLE with a FOREIGN KEY to Categories, and CHECK (price above 0).
-- Used for: storing what the cafe sells.
CREATE TABLE MenuItems (
    ItemID      INT IDENTITY(1,1) PRIMARY KEY,
    ItemName    NVARCHAR(80)  NOT NULL UNIQUE,
    CategoryID  INT           NOT NULL REFERENCES Categories(CategoryID),
    Description NVARCHAR(200) NOT NULL DEFAULT '',
    Price       DECIMAL(10,2) NOT NULL CHECK (Price > 0),
    IsAvailable BIT           NOT NULL DEFAULT 1
);

-- TABLE 3: Customers
-- Applied:  CREATE TABLE with UNIQUE and CHECK (phone has 11 digits, starts with 03).
-- Used for: storing registered customers and their loyalty points.
CREATE TABLE Customers (
    CustomerID    INT IDENTITY(1,1) PRIMARY KEY,
    FullName      NVARCHAR(80)  NOT NULL,
    Phone         VARCHAR(11)   NOT NULL UNIQUE
                  CHECK (Phone LIKE '03[0-9][0-9][0-9][0-9][0-9][0-9][0-9][0-9][0-9]'),
    Email         NVARCHAR(100) NOT NULL DEFAULT '',
    LoyaltyPoints INT           NOT NULL DEFAULT 0 CHECK (LoyaltyPoints >= 0),
    CreatedAt     DATETIME2(0)  NOT NULL DEFAULT SYSDATETIME()
);

-- TABLE 4: Ingredients
-- Applied:  CREATE TABLE with PRIMARY KEY and UNIQUE.
-- Used for: storing the raw materials and the unit each one is measured in.
CREATE TABLE Ingredients (
    IngredientID   INT IDENTITY(1,1) PRIMARY KEY,
    IngredientName NVARCHAR(60) NOT NULL UNIQUE,
    Unit           NVARCHAR(10) NOT NULL        -- g, ml, pcs
);

-- TABLE 5: Inventory
-- Applied:  CREATE TABLE. Its PRIMARY KEY is also a FOREIGN KEY (one-to-one).
-- Used for: storing the stock and the warning level of each ingredient.
CREATE TABLE Inventory (
    IngredientID  INT PRIMARY KEY
                  REFERENCES Ingredients(IngredientID) ON DELETE CASCADE,
    StockQuantity DECIMAL(12,2) NOT NULL DEFAULT 0 CHECK (StockQuantity >= 0),
    ReorderLevel  DECIMAL(12,2) NOT NULL DEFAULT 0 CHECK (ReorderLevel >= 0),
    LastUpdated   DATETIME2(0)  NOT NULL DEFAULT SYSDATETIME()
);

-- TABLE 6: MenuItemIngredients
-- Applied:  CREATE TABLE with a PRIMARY KEY of two columns (many-to-many).
-- Used for: storing the recipes: how much of each ingredient an item needs.
CREATE TABLE MenuItemIngredients (
    ItemID           INT NOT NULL REFERENCES MenuItems(ItemID) ON DELETE CASCADE,
    IngredientID     INT NOT NULL REFERENCES Ingredients(IngredientID),
    QuantityRequired DECIMAL(10,2) NOT NULL CHECK (QuantityRequired > 0),
    PRIMARY KEY (ItemID, IngredientID)
);

-- TABLE 7: Orders
-- Applied:  CREATE TABLE with DEFAULT and CHECK.
-- Used for: storing each order and its bill. CustomerID is NULL for a walk-in.
--           TotalAmount = Subtotal - Discount - PointsRedeemed. The program saves it.
CREATE TABLE Orders (
    OrderID        INT IDENTITY(1,1) PRIMARY KEY,
    CustomerID     INT NULL REFERENCES Customers(CustomerID),
    OrderDate      DATETIME2(0)  NOT NULL DEFAULT SYSDATETIME(),
    Status         VARCHAR(10)   NOT NULL DEFAULT 'Pending'
                   CHECK (Status IN ('Pending', 'Preparing', 'Ready', 'Completed')),
    IsPriority     BIT           NOT NULL DEFAULT 0,
    Subtotal       DECIMAL(10,2) NOT NULL DEFAULT 0 CHECK (Subtotal >= 0),
    Discount       DECIMAL(10,2) NOT NULL DEFAULT 0 CHECK (Discount >= 0),
    PointsRedeemed INT           NOT NULL DEFAULT 0 CHECK (PointsRedeemed >= 0),
    TotalAmount    DECIMAL(10,2) NOT NULL DEFAULT 0 CHECK (TotalAmount >= 0)
);

-- TABLE 8: OrderDetails
-- Applied:  CREATE TABLE with FOREIGN KEYs to Orders and MenuItems (many-to-many).
-- Used for: storing the items inside each order. UnitPrice is copied here, so old
--           bills stay correct when menu prices change. LineTotal = Quantity x UnitPrice.
CREATE TABLE OrderDetails (
    OrderDetailID INT IDENTITY(1,1) PRIMARY KEY,
    OrderID       INT NOT NULL REFERENCES Orders(OrderID),
    ItemID        INT NOT NULL REFERENCES MenuItems(ItemID),
    Quantity      INT NOT NULL CHECK (Quantity BETWEEN 1 AND 99),
    UnitPrice     DECIMAL(10,2) NOT NULL CHECK (UnitPrice > 0),
    Size          VARCHAR(10)   NOT NULL DEFAULT 'Regular'
                  CHECK (Size IN ('Regular', 'Large')),
    Note          NVARCHAR(100) NOT NULL DEFAULT '',
    LineTotal     DECIMAL(10,2) NOT NULL CHECK (LineTotal > 0)
);

-- TABLE 9: Payments
-- Applied:  CREATE TABLE. UNIQUE on OrderID allows one payment per order.
-- Used for: storing how each order is paid, and if it is paid yet.
CREATE TABLE Payments (
    PaymentID     INT IDENTITY(1,1) PRIMARY KEY,
    OrderID       INT NOT NULL UNIQUE REFERENCES Orders(OrderID),
    Method        VARCHAR(10)   NOT NULL CHECK (Method IN ('Cash', 'Card', 'Online')),
    Amount        DECIMAL(10,2) NOT NULL CHECK (Amount >= 0),
    PaymentStatus VARCHAR(10)   NOT NULL CHECK (PaymentStatus IN ('Paid', 'Unpaid')),
    PaidAt        DATETIME2(0)  NULL
);

-- TABLE 10: LoyaltyTransactions
-- Applied:  CREATE TABLE with CHECK (points are never zero).
-- Used for: storing the points history: plus when earned, minus when redeemed.
CREATE TABLE LoyaltyTransactions (
    TransactionID INT IDENTITY(1,1) PRIMARY KEY,
    CustomerID    INT NOT NULL REFERENCES Customers(CustomerID),
    OrderID       INT NOT NULL REFERENCES Orders(OrderID),
    Points        INT NOT NULL CHECK (Points <> 0),
    CreatedAt     DATETIME2(0) NOT NULL DEFAULT SYSDATETIME()
);

-- TABLE 11: InventoryLog
-- Applied:  CREATE TABLE with FOREIGN KEYs to Ingredients and Orders.
-- Used for: storing the history of every stock change.
CREATE TABLE InventoryLog (
    LogID          INT IDENTITY(1,1) PRIMARY KEY,
    IngredientID   INT NOT NULL
                   REFERENCES Ingredients(IngredientID) ON DELETE CASCADE,
    QuantityChange DECIMAL(12,2) NOT NULL,
    Reason         VARCHAR(10)   NOT NULL CHECK (Reason IN ('Order', 'Restock', 'Wastage')),
    OrderID        INT NULL REFERENCES Orders(OrderID),
    ChangedAt      DATETIME2(0)  NOT NULL DEFAULT SYSDATETIME()
);
GO
GO

-- CAFENOVA database: indexes.
-- An index works like the index at the back of a book: SQL Server finds rows
-- faster, without reading the whole table.
USE CAFENOVA;
GO

-- Applied:  CREATE INDEX on the columns that reports filter and join on most.
-- Used for: finding the orders of one customer faster.
CREATE INDEX IX_Orders_Customer      ON Orders(CustomerID);
-- Used for: finding orders between two dates faster.
CREATE INDEX IX_Orders_Date          ON Orders(OrderDate);
-- Used for: finding all items of one order faster.
CREATE INDEX IX_OrderDetails_Order   ON OrderDetails(OrderID);
-- Used for: finding all sales of one menu item faster.
CREATE INDEX IX_OrderDetails_Item    ON OrderDetails(ItemID);
GO
GO

-- CAFENOVA database: views. The Reports screen reads its data from these.
USE CAFENOVA;
GO

-- VIEW 1: one row per order, with its customer and payment.
-- Applied:  JOIN and LEFT JOIN. COALESCE writes "Walk-in" if there is no customer.
-- Used for: loading the orders, and the orders report.
CREATE VIEW vw_OrderSummary AS
SELECT o.OrderID, o.OrderDate, o.Status, o.IsPriority,
       o.CustomerID, COALESCE(c.FullName, 'Walk-in') AS CustomerName,
       o.Subtotal, o.Discount, o.PointsRedeemed, o.TotalAmount,
       p.Method, p.PaymentStatus
FROM Orders AS o
LEFT JOIN Customers AS c ON c.CustomerID = o.CustomerID
JOIN Payments AS p ON p.OrderID = o.OrderID;
GO

-- VIEW 2: sales of each day. Only paid orders count.
-- Applied:  GROUP BY with COUNT, SUM, AVG and MAX.
-- Used for: the daily sales report and the sales on the Dashboard.
CREATE VIEW vw_DailySales AS
SELECT CAST(OrderDate AS DATE) AS SaleDate,
       COUNT(*)                AS OrderCount,
       SUM(TotalAmount)        AS TotalSales,
       AVG(TotalAmount)        AS AverageBill,
       MAX(TotalAmount)        AS BiggestBill
FROM vw_OrderSummary
WHERE PaymentStatus = 'Paid'
GROUP BY CAST(OrderDate AS DATE);
GO

-- VIEW 3: units sold and money earned for each menu item.
-- Applied:  GROUP BY with SUM. LEFT JOIN keeps items that were never sold.
-- Used for: the popular items report.
CREATE VIEW vw_PopularItems AS
SELECT m.ItemID, m.ItemName, g.CategoryName,
       COALESCE(SUM(d.Quantity), 0)  AS UnitsSold,
       COALESCE(SUM(d.LineTotal), 0) AS Revenue
FROM MenuItems AS m
JOIN Categories AS g ON g.CategoryID = m.CategoryID
LEFT JOIN OrderDetails AS d ON d.ItemID = m.ItemID
GROUP BY m.ItemID, m.ItemName, g.CategoryName;
GO

-- VIEW 4: ingredients at or below their warning level.
-- Applied:  JOIN with WHERE.
-- Used for: finding what the cafe must buy soon (demo query 5).
CREATE VIEW vw_LowStock AS
SELECT i.IngredientID, i.IngredientName, i.Unit, v.StockQuantity, v.ReorderLevel
FROM Ingredients AS i
JOIN Inventory AS v ON v.IngredientID = i.IngredientID
WHERE v.StockQuantity <= v.ReorderLevel;
GO

-- VIEW 5: number of orders and total spent for each customer.
-- Applied:  GROUP BY with COUNT and SUM. LEFT JOIN keeps customers with no orders.
-- Used for: the customer report.
CREATE VIEW vw_CustomerSpending AS
SELECT c.CustomerID, c.FullName, c.Phone, c.LoyaltyPoints,
       COUNT(o.OrderID)                AS OrderCount,
       COALESCE(SUM(o.TotalAmount), 0) AS TotalSpent
FROM Customers AS c
LEFT JOIN Orders AS o ON o.CustomerID = c.CustomerID
GROUP BY c.CustomerID, c.FullName, c.Phone, c.LoyaltyPoints;
GO
GO

-- CAFENOVA database: sample data for the demo. All customers are made up.
-- Only INSERT and UPDATE are used. In a new database the IDs start at 1, so
-- the first row added gets ID 1, the next one ID 2, and so on.
USE CAFENOVA;
GO

-- Applied:  INSERT with a list of VALUES.
-- Used for: adding 6 categories (IDs 1 to 6).
INSERT INTO Categories (CategoryName) VALUES
('Hot Coffee'), ('Cold Coffee'), ('Tea'), ('Cold Drinks'), ('Food'), ('Desserts');

-- Applied:  INSERT with a list of VALUES.
-- Used for: adding 24 menu items (IDs 1 to 24).
-- CategoryID: 1 Hot Coffee, 2 Cold Coffee, 3 Tea, 4 Cold Drinks, 5 Food, 6 Desserts.
INSERT INTO MenuItems (ItemName, CategoryID, Description, Price) VALUES
('Espresso',              1, 'Single strong shot',                   280),
('Cappuccino',            1, 'Espresso with steamed milk and foam',  450),
('Cafe Latte',            1, 'Espresso with plenty of milk',         480),
('Caramel Macchiato',     1, 'Milk, espresso and caramel',           560),
('Mocha',                 1, 'Espresso, milk and chocolate',         540),
('Iced Cappuccino',       2, 'Cappuccino over ice',                  500),
('Iced Latte',            2, 'Cold milk and espresso over ice',      520),
('Chocolate Frappe',      2, 'Blended ice, coffee and chocolate',    620),
('Karak Chai',            3, 'Strong milk tea',                      180),
('Green Tea',             3, 'Light and unsweetened',                150),
('Lemon Tea',             3, 'Black tea with fresh lemon',           170),
('Mint Margarita',        4, 'Crushed ice, mint and lemon',          350),
('Fresh Lemonade',        4, 'Lemon, sugar and ice',                 250),
('Chocolate Milkshake',   4, 'Milk, cream and chocolate',            480),
('Club Sandwich',         5, 'Chicken, egg and vegetables',          650),
('Grilled Cheese',        5, 'Toasted bread with melted cheese',     420),
('Zinger Burger',         5, 'Crispy chicken in a soft bun',         590),
('Chicken Cheese Burger', 5, 'Grilled chicken with cheese',          680),
('French Fries',          5, 'Crispy and salted',                    290),
('Loaded Fries',          5, 'Fries with chicken and cheese',        520),
('Brownie',               6, 'Warm chocolate brownie',               320),
('Chocolate Cake Slice',  6, 'Layered chocolate cake',               390),
('Pancakes',              6, 'Stack of three with butter',           460),
('Waffle with Cream',     6, 'Crisp waffle, cream and chocolate',    540);

-- Applied:  INSERT with a list of VALUES.
-- Used for: adding 20 ingredients with their units (IDs 1 to 20).
INSERT INTO Ingredients (IngredientName, Unit) VALUES
('Coffee Beans',     'g'),
('Milk',             'ml'),
('Sugar',            'g'),
('Ice',              'g'),
('Tea Leaves',       'g'),
('Chocolate Syrup',  'ml'),
('Caramel Syrup',    'ml'),
('Cream',            'ml'),
('Bread Slices',     'pcs'),
('Burger Buns',      'pcs'),
('Chicken',          'g'),
('Cheese',           'g'),
('Eggs',             'pcs'),
('Potatoes',         'g'),
('Vegetables',       'g'),
('Flour',            'g'),
('Cocoa Powder',     'g'),
('Lemons',           'pcs'),
('Mint',             'g'),
('Butter',           'g');

-- Applied:  INSERT with a list of VALUES.
-- Used for: the starting stock and the warning level of each ingredient.
INSERT INTO Inventory (IngredientID, StockQuantity, ReorderLevel) VALUES
(1, 8000, 1500),        -- Coffee Beans
(2, 60000, 10000),      -- Milk
(3, 12000, 2000),       -- Sugar
(4, 40000, 5000),       -- Ice
(5, 3000, 400),         -- Tea Leaves
(6, 6000, 800),         -- Chocolate Syrup
(7, 2500, 300),         -- Caramel Syrup
(8, 8000, 1000),        -- Cream
(9, 400, 60),           -- Bread Slices
(10, 200, 30),          -- Burger Buns
(11, 40000, 5000),      -- Chicken
(12, 9000, 1000),       -- Cheese
(13, 400, 60),          -- Eggs
(14, 50000, 6000),      -- Potatoes
(15, 12000, 1500),      -- Vegetables
(16, 20000, 2500),      -- Flour
(17, 4000, 500),        -- Cocoa Powder
(18, 300, 40),          -- Lemons
(19, 1500, 200),        -- Mint
(20, 5000, 600);        -- Butter

-- Applied:  INSERT with a list of VALUES (ItemID, IngredientID, amount).
-- Used for: the recipes: how much of each ingredient one item needs.
INSERT INTO MenuItemIngredients (ItemID, IngredientID, QuantityRequired) VALUES
(1, 1, 18),                                               -- Espresso: coffee beans
(2, 1, 18), (2, 2, 150), (2, 3, 10),                      -- Cappuccino: coffee beans, milk, sugar
(3, 1, 18), (3, 2, 220),                                  -- Cafe Latte: coffee beans, milk
(4, 1, 18), (4, 2, 200), (4, 7, 25),                      -- Caramel Macchiato: coffee beans, milk, caramel syrup
(5, 1, 18), (5, 2, 180), (5, 6, 25),                      -- Mocha: coffee beans, milk, chocolate syrup
(6, 1, 18), (6, 2, 150), (6, 4, 150),                     -- Iced Cappuccino: coffee beans, milk, ice
(7, 1, 18), (7, 2, 200), (7, 4, 150),                     -- Iced Latte: coffee beans, milk, ice
(8, 1, 18), (8, 2, 150), (8, 4, 200), (8, 6, 30),         -- Chocolate Frappe: coffee beans, milk, ice, chocolate syrup
(9, 5, 8), (9, 2, 150), (9, 3, 12),                       -- Karak Chai: tea leaves, milk, sugar
(10, 5, 4),                                               -- Green Tea: tea leaves
(11, 5, 5), (11, 18, 1), (11, 3, 10),                     -- Lemon Tea: tea leaves, lemons, sugar
(12, 19, 10), (12, 18, 1), (12, 4, 250), (12, 3, 20),     -- Mint Margarita: mint, lemons, ice, sugar
(13, 18, 2), (13, 3, 20), (13, 4, 150),                   -- Fresh Lemonade: lemons, sugar, ice
(14, 2, 250), (14, 8, 40), (14, 6, 30),                   -- Chocolate Milkshake: milk, cream, chocolate syrup
(15, 9, 3), (15, 11, 100), (15, 13, 1), (15, 15, 50),     -- Club Sandwich: bread slices, chicken, eggs, vegetables
(16, 9, 2), (16, 12, 60), (16, 20, 15),                   -- Grilled Cheese: bread slices, cheese, butter
(17, 10, 1), (17, 11, 150), (17, 16, 40), (17, 15, 30),   -- Zinger Burger: burger buns, chicken, flour, vegetables
(18, 10, 1), (18, 11, 150), (18, 12, 30), (18, 15, 30),   -- Chicken Cheese Burger: burger buns, chicken, cheese, vegetables
(19, 14, 200),                                            -- French Fries: potatoes
(20, 14, 200), (20, 11, 60), (20, 12, 40),                -- Loaded Fries: potatoes, chicken, cheese
(21, 16, 50), (21, 17, 20), (21, 13, 1), (21, 20, 25), (21, 3, 30), -- Brownie: flour, cocoa powder, eggs, butter, sugar
(22, 16, 45), (22, 17, 15), (22, 8, 30), (22, 3, 25),     -- Chocolate Cake Slice: flour, cocoa powder, cream, sugar
(23, 16, 90), (23, 2, 100), (23, 13, 1), (23, 20, 15),    -- Pancakes: flour, milk, eggs, butter
(24, 16, 80), (24, 2, 80), (24, 8, 40), (24, 6, 20);      -- Waffle with Cream: flour, milk, cream, chocolate syrup

-- Applied:  INSERT with a list of VALUES.
-- Used for: adding 12 customers (IDs 1 to 12). Their points are set after the orders.
INSERT INTO Customers (FullName, Phone, Email) VALUES
('Ayesha Khan',    '03001000001', 'ayesha@example.com'),
('Bilal Ahmed',    '03001000002', 'bilal@example.com'),
('Fatima Noor',    '03001000003', 'fatima@example.com'),
('Hamza Tariq',    '03001000004', ''),
('Iqra Saleem',    '03001000005', 'iqra@example.com'),
('Junaid Malik',   '03001000006', ''),
('Maryam Iqbal',   '03001000007', 'maryam@example.com'),
('Omar Farooq',    '03001000008', 'omar@example.com'),
('Sana Riaz',      '03001000009', ''),
('Usman Ali',      '03001000010', 'usman@example.com'),
('Zainab Hussain', '03001000011', 'zainab@example.com'),
('Ayesha Siddiqa', '03001000012', '');
GO

-- 64 orders: 56 over the last 14 days (4 a day), then 8 from today.
-- Each order has the same 5 kinds of rows that the program saves:
--   Orders              the order and its bill (TotalAmount = Subtotal - Discount)
--   OrderDetails        the items (LineTotal = Quantity x UnitPrice)
--   Payments            how it was paid. PaidAt is NULL if it is not paid yet.
--   LoyaltyTransactions points earned: 1 for every full Rs 100 (customers only)
--   InventoryLog        ingredients taken out of stock (minus numbers)
-- Bills of Rs 2000 or more get 10% off.
DECLARE @Today DATETIME2(0) = CAST(CAST(GETDATE() AS DATE) AS DATETIME2(0));   -- today at 00:00
DECLARE @Now   DATETIME2(0) = GETDATE();                                       -- now
DECLARE @When  DATETIME2(0);                                                   -- date of one order

-- Order 1: walk-in, 14 days ago at 10:00. 1 x Mint Margarita
SET @When = DATEADD(HOUR, 10, DATEADD(DAY, -14, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (NULL, @When, 'Completed', 0, 350, 0, 350);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (1, 12, 1, 350, 350);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (1, 'Card', 350, 'Paid', @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (19, -10, 'Order', 1, @When), (18, -1, 'Order', 1, @When), (4, -250, 'Order', 1, @When), (3, -20, 'Order', 1, @When);

-- Order 2: Zainab Hussain, 14 days ago at 13:00. 1 x Cafe Latte, 2 x Iced Cappuccino
SET @When = DATEADD(HOUR, 13, DATEADD(DAY, -14, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (11, @When, 'Completed', 0, 1480, 0, 1480);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (2, 3, 1, 480, 480), (2, 6, 2, 500, 1000);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (2, 'Online', 1480, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (11, 2, 14, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (1, -18, 'Order', 2, @When), (2, -220, 'Order', 2, @When), (1, -36, 'Order', 2, @When), (2, -300, 'Order', 2, @When), (4, -300, 'Order', 2, @When);

-- Order 3: Hamza Tariq, 14 days ago at 16:00. 2 x Pancakes
SET @When = DATEADD(HOUR, 16, DATEADD(DAY, -14, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (4, @When, 'Completed', 0, 920, 0, 920);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (3, 23, 2, 460, 920);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (3, 'Cash', 920, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (4, 3, 9, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (16, -180, 'Order', 3, @When), (2, -200, 'Order', 3, @When), (13, -2, 'Order', 3, @When), (20, -30, 'Order', 3, @When);

-- Order 4: Usman Ali, 14 days ago at 19:00. 2 x Iced Latte, 1 x Iced Latte
SET @When = DATEADD(HOUR, 19, DATEADD(DAY, -14, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (10, @When, 'Completed', 0, 1560, 0, 1560);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (4, 7, 2, 520, 1040), (4, 7, 1, 520, 520);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (4, 'Card', 1560, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (10, 4, 15, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (1, -36, 'Order', 4, @When), (2, -400, 'Order', 4, @When), (4, -300, 'Order', 4, @When), (1, -18, 'Order', 4, @When), (2, -200, 'Order', 4, @When), (4, -150, 'Order', 4, @When);

-- Order 5: Hamza Tariq, 13 days ago at 10:00. 2 x Loaded Fries
SET @When = DATEADD(HOUR, 10, DATEADD(DAY, -13, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (4, @When, 'Completed', 0, 1040, 0, 1040);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (5, 20, 2, 520, 1040);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (5, 'Online', 1040, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (4, 5, 10, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (14, -400, 'Order', 5, @When), (11, -120, 'Order', 5, @When), (12, -80, 'Order', 5, @When);

-- Order 6: Zainab Hussain, 13 days ago at 13:00. 1 x Grilled Cheese, 2 x Cafe Latte, 2 x French Fries
SET @When = DATEADD(HOUR, 13, DATEADD(DAY, -13, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (11, @When, 'Completed', 0, 1960, 0, 1960);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (6, 16, 1, 420, 420), (6, 3, 2, 480, 960), (6, 19, 2, 290, 580);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (6, 'Cash', 1960, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (11, 6, 19, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (9, -2, 'Order', 6, @When), (12, -60, 'Order', 6, @When), (20, -15, 'Order', 6, @When), (1, -36, 'Order', 6, @When), (2, -440, 'Order', 6, @When), (14, -400, 'Order', 6, @When);

-- Order 7: Maryam Iqbal, 13 days ago at 16:00. 2 x Club Sandwich, 2 x Brownie
SET @When = DATEADD(HOUR, 16, DATEADD(DAY, -13, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (7, @When, 'Completed', 0, 1940, 0, 1940);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (7, 15, 2, 650, 1300), (7, 21, 2, 320, 640);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (7, 'Card', 1940, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (7, 7, 19, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (9, -6, 'Order', 7, @When), (11, -200, 'Order', 7, @When), (13, -2, 'Order', 7, @When), (15, -100, 'Order', 7, @When), (16, -100, 'Order', 7, @When), (17, -40, 'Order', 7, @When), (13, -2, 'Order', 7, @When), (20, -50, 'Order', 7, @When), (3, -60, 'Order', 7, @When);

-- Order 8: Omar Farooq, 13 days ago at 19:00. 1 x Pancakes, 1 x Chicken Cheese Burger, 2 x Lemon Tea
SET @When = DATEADD(HOUR, 19, DATEADD(DAY, -13, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (8, @When, 'Completed', 0, 1480, 0, 1480);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (8, 23, 1, 460, 460), (8, 18, 1, 680, 680), (8, 11, 2, 170, 340);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (8, 'Online', 1480, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (8, 8, 14, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (16, -90, 'Order', 8, @When), (2, -100, 'Order', 8, @When), (13, -1, 'Order', 8, @When), (20, -15, 'Order', 8, @When), (10, -1, 'Order', 8, @When), (11, -150, 'Order', 8, @When), (12, -30, 'Order', 8, @When), (15, -30, 'Order', 8, @When), (5, -10, 'Order', 8, @When), (18, -2, 'Order', 8, @When), (3, -20, 'Order', 8, @When);

-- Order 9: Sana Riaz, 12 days ago at 10:00. 1 x Grilled Cheese
SET @When = DATEADD(HOUR, 10, DATEADD(DAY, -12, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (9, @When, 'Completed', 0, 420, 0, 420);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (9, 16, 1, 420, 420);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (9, 'Cash', 420, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (9, 9, 4, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (9, -2, 'Order', 9, @When), (12, -60, 'Order', 9, @When), (20, -15, 'Order', 9, @When);

-- Order 10: Junaid Malik, 12 days ago at 13:00, priority. 1 x Mocha, 2 x Fresh Lemonade, 2 x Lemon Tea
SET @When = DATEADD(HOUR, 13, DATEADD(DAY, -12, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (6, @When, 'Completed', 1, 1380, 0, 1380);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (10, 5, 1, 540, 540), (10, 13, 2, 250, 500), (10, 11, 2, 170, 340);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (10, 'Card', 1380, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (6, 10, 13, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (1, -18, 'Order', 10, @When), (2, -180, 'Order', 10, @When), (6, -25, 'Order', 10, @When), (18, -4, 'Order', 10, @When), (3, -40, 'Order', 10, @When), (4, -300, 'Order', 10, @When), (5, -10, 'Order', 10, @When), (18, -2, 'Order', 10, @When), (3, -20, 'Order', 10, @When);

-- Order 11: Sana Riaz, 12 days ago at 16:00. 1 x Zinger Burger, 1 x Mint Margarita
SET @When = DATEADD(HOUR, 16, DATEADD(DAY, -12, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (9, @When, 'Completed', 0, 940, 0, 940);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (11, 17, 1, 590, 590), (11, 12, 1, 350, 350);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (11, 'Online', 940, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (9, 11, 9, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (10, -1, 'Order', 11, @When), (11, -150, 'Order', 11, @When), (16, -40, 'Order', 11, @When), (15, -30, 'Order', 11, @When), (19, -10, 'Order', 11, @When), (18, -1, 'Order', 11, @When), (4, -250, 'Order', 11, @When), (3, -20, 'Order', 11, @When);

-- Order 12: Sana Riaz, 12 days ago at 19:00. 1 x Fresh Lemonade, 1 x Iced Latte
SET @When = DATEADD(HOUR, 19, DATEADD(DAY, -12, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (9, @When, 'Completed', 0, 770, 0, 770);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (12, 13, 1, 250, 250), (12, 7, 1, 520, 520);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (12, 'Cash', 770, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (9, 12, 7, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (18, -2, 'Order', 12, @When), (3, -20, 'Order', 12, @When), (4, -150, 'Order', 12, @When), (1, -18, 'Order', 12, @When), (2, -200, 'Order', 12, @When), (4, -150, 'Order', 12, @When);

-- Order 13: Sana Riaz, 11 days ago at 10:00. 1 x Karak Chai, 2 x Espresso
SET @When = DATEADD(HOUR, 10, DATEADD(DAY, -11, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (9, @When, 'Completed', 0, 740, 0, 740);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (13, 9, 1, 180, 180), (13, 1, 2, 280, 560);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (13, 'Card', 740, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (9, 13, 7, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (5, -8, 'Order', 13, @When), (2, -150, 'Order', 13, @When), (3, -12, 'Order', 13, @When), (1, -36, 'Order', 13, @When);

-- Order 14: Maryam Iqbal, 11 days ago at 13:00. 1 x Espresso, 1 x Iced Cappuccino
SET @When = DATEADD(HOUR, 13, DATEADD(DAY, -11, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (7, @When, 'Completed', 0, 780, 0, 780);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (14, 1, 1, 280, 280), (14, 6, 1, 500, 500);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (14, 'Online', 780, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (7, 14, 7, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (1, -18, 'Order', 14, @When), (1, -18, 'Order', 14, @When), (2, -150, 'Order', 14, @When), (4, -150, 'Order', 14, @When);

-- Order 15: Usman Ali, 11 days ago at 16:00. 2 x Caramel Macchiato, 1 x Espresso
SET @When = DATEADD(HOUR, 16, DATEADD(DAY, -11, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (10, @When, 'Completed', 0, 1400, 0, 1400);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (15, 4, 2, 560, 1120), (15, 1, 1, 280, 280);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (15, 'Cash', 1400, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (10, 15, 14, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (1, -36, 'Order', 15, @When), (2, -400, 'Order', 15, @When), (7, -50, 'Order', 15, @When), (1, -18, 'Order', 15, @When);

-- Order 16: Zainab Hussain, 11 days ago at 19:00, 10% discount. 2 x Loaded Fries, 2 x Chocolate Frappe, 1 x Grilled Cheese
SET @When = DATEADD(HOUR, 19, DATEADD(DAY, -11, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (11, @When, 'Completed', 0, 2700, 270, 2430);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (16, 20, 2, 520, 1040), (16, 8, 2, 620, 1240), (16, 16, 1, 420, 420);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (16, 'Card', 2430, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (11, 16, 24, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (14, -400, 'Order', 16, @When), (11, -120, 'Order', 16, @When), (12, -80, 'Order', 16, @When), (1, -36, 'Order', 16, @When), (2, -300, 'Order', 16, @When), (4, -400, 'Order', 16, @When), (6, -60, 'Order', 16, @When), (9, -2, 'Order', 16, @When), (12, -60, 'Order', 16, @When), (20, -15, 'Order', 16, @When);

-- Order 17: Omar Farooq, 10 days ago at 10:00. 1 x Green Tea
SET @When = DATEADD(HOUR, 10, DATEADD(DAY, -10, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (8, @When, 'Completed', 0, 150, 0, 150);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (17, 10, 1, 150, 150);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (17, 'Online', 150, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (8, 17, 1, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (5, -4, 'Order', 17, @When);

-- Order 18: Hamza Tariq, 10 days ago at 13:00. 2 x Iced Cappuccino, 1 x Caramel Macchiato, 1 x Chocolate Cake Slice
SET @When = DATEADD(HOUR, 13, DATEADD(DAY, -10, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (4, @When, 'Completed', 0, 1950, 0, 1950);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (18, 6, 2, 500, 1000), (18, 4, 1, 560, 560), (18, 22, 1, 390, 390);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (18, 'Cash', 1950, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (4, 18, 19, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (1, -36, 'Order', 18, @When), (2, -300, 'Order', 18, @When), (4, -300, 'Order', 18, @When), (1, -18, 'Order', 18, @When), (2, -200, 'Order', 18, @When), (7, -25, 'Order', 18, @When), (16, -45, 'Order', 18, @When), (17, -15, 'Order', 18, @When), (8, -30, 'Order', 18, @When), (3, -25, 'Order', 18, @When);

-- Order 19: Sana Riaz, 10 days ago at 16:00. 1 x Iced Cappuccino
SET @When = DATEADD(HOUR, 16, DATEADD(DAY, -10, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (9, @When, 'Completed', 0, 500, 0, 500);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (19, 6, 1, 500, 500);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (19, 'Card', 500, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (9, 19, 5, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (1, -18, 'Order', 19, @When), (2, -150, 'Order', 19, @When), (4, -150, 'Order', 19, @When);

-- Order 20: Fatima Noor, 10 days ago at 19:00. 2 x Fresh Lemonade, 1 x Cafe Latte, 1 x Chocolate Milkshake
SET @When = DATEADD(HOUR, 19, DATEADD(DAY, -10, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (3, @When, 'Completed', 0, 1460, 0, 1460);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (20, 13, 2, 250, 500), (20, 3, 1, 480, 480), (20, 14, 1, 480, 480);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (20, 'Online', 1460, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (3, 20, 14, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (18, -4, 'Order', 20, @When), (3, -40, 'Order', 20, @When), (4, -300, 'Order', 20, @When), (1, -18, 'Order', 20, @When), (2, -220, 'Order', 20, @When), (2, -250, 'Order', 20, @When), (8, -40, 'Order', 20, @When), (6, -30, 'Order', 20, @When);

-- Order 21: Ayesha Khan, 9 days ago at 10:00. 2 x Brownie
SET @When = DATEADD(HOUR, 10, DATEADD(DAY, -9, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (1, @When, 'Completed', 0, 640, 0, 640);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (21, 21, 2, 320, 640);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (21, 'Cash', 640, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (1, 21, 6, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (16, -100, 'Order', 21, @When), (17, -40, 'Order', 21, @When), (13, -2, 'Order', 21, @When), (20, -50, 'Order', 21, @When), (3, -60, 'Order', 21, @When);

-- Order 22: Ayesha Siddiqa, 9 days ago at 13:00. 1 x Pancakes
SET @When = DATEADD(HOUR, 13, DATEADD(DAY, -9, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (12, @When, 'Completed', 0, 460, 0, 460);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (22, 23, 1, 460, 460);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (22, 'Card', 460, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (12, 22, 4, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (16, -90, 'Order', 22, @When), (2, -100, 'Order', 22, @When), (13, -1, 'Order', 22, @When), (20, -15, 'Order', 22, @When);

-- Order 23: Fatima Noor, 9 days ago at 16:00. 1 x Brownie, 1 x Fresh Lemonade, 1 x Chocolate Milkshake
SET @When = DATEADD(HOUR, 16, DATEADD(DAY, -9, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (3, @When, 'Completed', 0, 1050, 0, 1050);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (23, 21, 1, 320, 320), (23, 13, 1, 250, 250), (23, 14, 1, 480, 480);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (23, 'Online', 1050, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (3, 23, 10, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (16, -50, 'Order', 23, @When), (17, -20, 'Order', 23, @When), (13, -1, 'Order', 23, @When), (20, -25, 'Order', 23, @When), (3, -30, 'Order', 23, @When), (18, -2, 'Order', 23, @When), (3, -20, 'Order', 23, @When), (4, -150, 'Order', 23, @When), (2, -250, 'Order', 23, @When), (8, -40, 'Order', 23, @When), (6, -30, 'Order', 23, @When);

-- Order 24: Bilal Ahmed, 9 days ago at 19:00. 1 x Espresso
SET @When = DATEADD(HOUR, 19, DATEADD(DAY, -9, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (2, @When, 'Completed', 0, 280, 0, 280);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (24, 1, 1, 280, 280);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (24, 'Cash', 280, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (2, 24, 2, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (1, -18, 'Order', 24, @When);

-- Order 25: Ayesha Khan, 8 days ago at 10:00. 2 x Mocha
SET @When = DATEADD(HOUR, 10, DATEADD(DAY, -8, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (1, @When, 'Completed', 0, 1080, 0, 1080);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (25, 5, 2, 540, 1080);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (25, 'Card', 1080, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (1, 25, 10, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (1, -36, 'Order', 25, @When), (2, -360, 'Order', 25, @When), (6, -50, 'Order', 25, @When);

-- Order 26: Usman Ali, 8 days ago at 13:00. 1 x Zinger Burger, 1 x Zinger Burger
SET @When = DATEADD(HOUR, 13, DATEADD(DAY, -8, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (10, @When, 'Completed', 0, 1180, 0, 1180);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (26, 17, 1, 590, 590), (26, 17, 1, 590, 590);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (26, 'Online', 1180, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (10, 26, 11, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (10, -1, 'Order', 26, @When), (11, -150, 'Order', 26, @When), (16, -40, 'Order', 26, @When), (15, -30, 'Order', 26, @When), (10, -1, 'Order', 26, @When), (11, -150, 'Order', 26, @When), (16, -40, 'Order', 26, @When), (15, -30, 'Order', 26, @When);

-- Order 27: Zainab Hussain, 8 days ago at 16:00. 1 x Espresso, 1 x Iced Latte
SET @When = DATEADD(HOUR, 16, DATEADD(DAY, -8, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (11, @When, 'Completed', 0, 800, 0, 800);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (27, 1, 1, 280, 280), (27, 7, 1, 520, 520);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (27, 'Cash', 800, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (11, 27, 8, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (1, -18, 'Order', 27, @When), (1, -18, 'Order', 27, @When), (2, -200, 'Order', 27, @When), (4, -150, 'Order', 27, @When);

-- Order 28: Junaid Malik, 8 days ago at 19:00. 2 x Green Tea, 1 x Mint Margarita
SET @When = DATEADD(HOUR, 19, DATEADD(DAY, -8, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (6, @When, 'Completed', 0, 650, 0, 650);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (28, 10, 2, 150, 300), (28, 12, 1, 350, 350);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (28, 'Card', 650, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (6, 28, 6, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (5, -8, 'Order', 28, @When), (19, -10, 'Order', 28, @When), (18, -1, 'Order', 28, @When), (4, -250, 'Order', 28, @When), (3, -20, 'Order', 28, @When);

-- Order 29: walk-in, 7 days ago at 10:00. 1 x Chicken Cheese Burger, 1 x Chicken Cheese Burger, 1 x Mint Margarita
SET @When = DATEADD(HOUR, 10, DATEADD(DAY, -7, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (NULL, @When, 'Completed', 0, 1710, 0, 1710);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (29, 18, 1, 680, 680), (29, 18, 1, 680, 680), (29, 12, 1, 350, 350);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (29, 'Online', 1710, 'Paid', @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (10, -1, 'Order', 29, @When), (11, -150, 'Order', 29, @When), (12, -30, 'Order', 29, @When), (15, -30, 'Order', 29, @When), (10, -1, 'Order', 29, @When), (11, -150, 'Order', 29, @When), (12, -30, 'Order', 29, @When), (15, -30, 'Order', 29, @When), (19, -10, 'Order', 29, @When), (18, -1, 'Order', 29, @When), (4, -250, 'Order', 29, @When), (3, -20, 'Order', 29, @When);

-- Order 30: Sana Riaz, 7 days ago at 13:00. 1 x Caramel Macchiato, 2 x Brownie
SET @When = DATEADD(HOUR, 13, DATEADD(DAY, -7, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (9, @When, 'Completed', 0, 1200, 0, 1200);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (30, 4, 1, 560, 560), (30, 21, 2, 320, 640);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (30, 'Cash', 1200, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (9, 30, 12, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (1, -18, 'Order', 30, @When), (2, -200, 'Order', 30, @When), (7, -25, 'Order', 30, @When), (16, -100, 'Order', 30, @When), (17, -40, 'Order', 30, @When), (13, -2, 'Order', 30, @When), (20, -50, 'Order', 30, @When), (3, -60, 'Order', 30, @When);

-- Order 31: Sana Riaz, 7 days ago at 16:00, 10% discount. 2 x Chocolate Frappe, 2 x Chocolate Frappe, 2 x Iced Latte
SET @When = DATEADD(HOUR, 16, DATEADD(DAY, -7, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (9, @When, 'Completed', 0, 3520, 352, 3168);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (31, 8, 2, 620, 1240), (31, 8, 2, 620, 1240), (31, 7, 2, 520, 1040);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (31, 'Card', 3168, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (9, 31, 31, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (1, -36, 'Order', 31, @When), (2, -300, 'Order', 31, @When), (4, -400, 'Order', 31, @When), (6, -60, 'Order', 31, @When), (1, -36, 'Order', 31, @When), (2, -300, 'Order', 31, @When), (4, -400, 'Order', 31, @When), (6, -60, 'Order', 31, @When), (1, -36, 'Order', 31, @When), (2, -400, 'Order', 31, @When), (4, -300, 'Order', 31, @When);

-- Order 32: Zainab Hussain, 7 days ago at 19:00. 1 x Waffle with Cream, 2 x Chocolate Milkshake, 1 x Fresh Lemonade
SET @When = DATEADD(HOUR, 19, DATEADD(DAY, -7, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (11, @When, 'Completed', 0, 1750, 0, 1750);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (32, 24, 1, 540, 540), (32, 14, 2, 480, 960), (32, 13, 1, 250, 250);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (32, 'Online', 1750, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (11, 32, 17, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (16, -80, 'Order', 32, @When), (2, -80, 'Order', 32, @When), (8, -40, 'Order', 32, @When), (6, -20, 'Order', 32, @When), (2, -500, 'Order', 32, @When), (8, -80, 'Order', 32, @When), (6, -60, 'Order', 32, @When), (18, -2, 'Order', 32, @When), (3, -20, 'Order', 32, @When), (4, -150, 'Order', 32, @When);

-- Order 33: Hamza Tariq, 6 days ago at 10:00, priority. 1 x Mocha
SET @When = DATEADD(HOUR, 10, DATEADD(DAY, -6, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (4, @When, 'Completed', 1, 540, 0, 540);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (33, 5, 1, 540, 540);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (33, 'Cash', 540, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (4, 33, 5, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (1, -18, 'Order', 33, @When), (2, -180, 'Order', 33, @When), (6, -25, 'Order', 33, @When);

-- Order 34: Ayesha Khan, 6 days ago at 13:00. 1 x Cafe Latte, 1 x Karak Chai, 2 x Cafe Latte
SET @When = DATEADD(HOUR, 13, DATEADD(DAY, -6, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (1, @When, 'Completed', 0, 1620, 0, 1620);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (34, 3, 1, 480, 480), (34, 9, 1, 180, 180), (34, 3, 2, 480, 960);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (34, 'Card', 1620, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (1, 34, 16, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (1, -18, 'Order', 34, @When), (2, -220, 'Order', 34, @When), (5, -8, 'Order', 34, @When), (2, -150, 'Order', 34, @When), (3, -12, 'Order', 34, @When), (1, -36, 'Order', 34, @When), (2, -440, 'Order', 34, @When);

-- Order 35: Maryam Iqbal, 6 days ago at 16:00. 1 x Pancakes, 2 x Fresh Lemonade, 2 x Espresso
SET @When = DATEADD(HOUR, 16, DATEADD(DAY, -6, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (7, @When, 'Completed', 0, 1520, 0, 1520);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (35, 23, 1, 460, 460), (35, 13, 2, 250, 500), (35, 1, 2, 280, 560);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (35, 'Online', 1520, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (7, 35, 15, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (16, -90, 'Order', 35, @When), (2, -100, 'Order', 35, @When), (13, -1, 'Order', 35, @When), (20, -15, 'Order', 35, @When), (18, -4, 'Order', 35, @When), (3, -40, 'Order', 35, @When), (4, -300, 'Order', 35, @When), (1, -36, 'Order', 35, @When);

-- Order 36: Fatima Noor, 6 days ago at 19:00. 1 x Club Sandwich
SET @When = DATEADD(HOUR, 19, DATEADD(DAY, -6, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (3, @When, 'Completed', 0, 650, 0, 650);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (36, 15, 1, 650, 650);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (36, 'Cash', 650, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (3, 36, 6, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (9, -3, 'Order', 36, @When), (11, -100, 'Order', 36, @When), (13, -1, 'Order', 36, @When), (15, -50, 'Order', 36, @When);

-- Order 37: Ayesha Khan, 5 days ago at 10:00. 1 x Caramel Macchiato, 1 x Cappuccino
SET @When = DATEADD(HOUR, 10, DATEADD(DAY, -5, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (1, @When, 'Completed', 0, 1010, 0, 1010);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (37, 4, 1, 560, 560), (37, 2, 1, 450, 450);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (37, 'Card', 1010, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (1, 37, 10, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (1, -18, 'Order', 37, @When), (2, -200, 'Order', 37, @When), (7, -25, 'Order', 37, @When), (1, -18, 'Order', 37, @When), (2, -150, 'Order', 37, @When), (3, -10, 'Order', 37, @When);

-- Order 38: walk-in, 5 days ago at 13:00. 1 x Chocolate Cake Slice
SET @When = DATEADD(HOUR, 13, DATEADD(DAY, -5, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (NULL, @When, 'Completed', 0, 390, 0, 390);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (38, 22, 1, 390, 390);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (38, 'Online', 390, 'Paid', @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (16, -45, 'Order', 38, @When), (17, -15, 'Order', 38, @When), (8, -30, 'Order', 38, @When), (3, -25, 'Order', 38, @When);

-- Order 39: Ayesha Khan, 5 days ago at 16:00. 1 x French Fries, 2 x Grilled Cheese
SET @When = DATEADD(HOUR, 16, DATEADD(DAY, -5, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (1, @When, 'Completed', 0, 1130, 0, 1130);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (39, 19, 1, 290, 290), (39, 16, 2, 420, 840);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (39, 'Cash', 1130, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (1, 39, 11, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (14, -200, 'Order', 39, @When), (9, -4, 'Order', 39, @When), (12, -120, 'Order', 39, @When), (20, -30, 'Order', 39, @When);

-- Order 40: Maryam Iqbal, 5 days ago at 19:00. 1 x Espresso
SET @When = DATEADD(HOUR, 19, DATEADD(DAY, -5, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (7, @When, 'Completed', 0, 280, 0, 280);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (40, 1, 1, 280, 280);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (40, 'Card', 280, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (7, 40, 2, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (1, -18, 'Order', 40, @When);

-- Order 41: Fatima Noor, 4 days ago at 10:00. 2 x Green Tea
SET @When = DATEADD(HOUR, 10, DATEADD(DAY, -4, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (3, @When, 'Completed', 0, 300, 0, 300);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (41, 10, 2, 150, 300);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (41, 'Online', 300, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (3, 41, 3, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (5, -8, 'Order', 41, @When);

-- Order 42: Usman Ali, 4 days ago at 13:00. 1 x Chocolate Milkshake
SET @When = DATEADD(HOUR, 13, DATEADD(DAY, -4, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (10, @When, 'Completed', 0, 480, 0, 480);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (42, 14, 1, 480, 480);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (42, 'Cash', 480, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (10, 42, 4, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (2, -250, 'Order', 42, @When), (8, -40, 'Order', 42, @When), (6, -30, 'Order', 42, @When);

-- Order 43: Hamza Tariq, 4 days ago at 16:00. 1 x Brownie, 2 x Mint Margarita
SET @When = DATEADD(HOUR, 16, DATEADD(DAY, -4, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (4, @When, 'Completed', 0, 1020, 0, 1020);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (43, 21, 1, 320, 320), (43, 12, 2, 350, 700);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (43, 'Card', 1020, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (4, 43, 10, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (16, -50, 'Order', 43, @When), (17, -20, 'Order', 43, @When), (13, -1, 'Order', 43, @When), (20, -25, 'Order', 43, @When), (3, -30, 'Order', 43, @When), (19, -20, 'Order', 43, @When), (18, -2, 'Order', 43, @When), (4, -500, 'Order', 43, @When), (3, -40, 'Order', 43, @When);

-- Order 44: Maryam Iqbal, 4 days ago at 19:00. 2 x Chocolate Frappe
SET @When = DATEADD(HOUR, 19, DATEADD(DAY, -4, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (7, @When, 'Completed', 0, 1240, 0, 1240);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (44, 8, 2, 620, 1240);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (44, 'Online', 1240, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (7, 44, 12, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (1, -36, 'Order', 44, @When), (2, -300, 'Order', 44, @When), (4, -400, 'Order', 44, @When), (6, -60, 'Order', 44, @When);

-- Order 45: Ayesha Siddiqa, 3 days ago at 10:00. 1 x Grilled Cheese
SET @When = DATEADD(HOUR, 10, DATEADD(DAY, -3, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (12, @When, 'Completed', 0, 420, 0, 420);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (45, 16, 1, 420, 420);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (45, 'Cash', 420, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (12, 45, 4, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (9, -2, 'Order', 45, @When), (12, -60, 'Order', 45, @When), (20, -15, 'Order', 45, @When);

-- Order 46: Ayesha Siddiqa, 3 days ago at 13:00. 1 x Loaded Fries, 1 x Iced Latte
SET @When = DATEADD(HOUR, 13, DATEADD(DAY, -3, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (12, @When, 'Completed', 0, 1040, 0, 1040);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (46, 20, 1, 520, 520), (46, 7, 1, 520, 520);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (46, 'Card', 1040, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (12, 46, 10, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (14, -200, 'Order', 46, @When), (11, -60, 'Order', 46, @When), (12, -40, 'Order', 46, @When), (1, -18, 'Order', 46, @When), (2, -200, 'Order', 46, @When), (4, -150, 'Order', 46, @When);

-- Order 47: Usman Ali, 3 days ago at 16:00. 1 x Mocha, 1 x Chocolate Milkshake, 1 x Mint Margarita
SET @When = DATEADD(HOUR, 16, DATEADD(DAY, -3, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (10, @When, 'Completed', 0, 1370, 0, 1370);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (47, 5, 1, 540, 540), (47, 14, 1, 480, 480), (47, 12, 1, 350, 350);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (47, 'Online', 1370, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (10, 47, 13, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (1, -18, 'Order', 47, @When), (2, -180, 'Order', 47, @When), (6, -25, 'Order', 47, @When), (2, -250, 'Order', 47, @When), (8, -40, 'Order', 47, @When), (6, -30, 'Order', 47, @When), (19, -10, 'Order', 47, @When), (18, -1, 'Order', 47, @When), (4, -250, 'Order', 47, @When), (3, -20, 'Order', 47, @When);

-- Order 48: Bilal Ahmed, 3 days ago at 19:00, 10% discount. 2 x Caramel Macchiato, 2 x Fresh Lemonade, 1 x Waffle with Cream
SET @When = DATEADD(HOUR, 19, DATEADD(DAY, -3, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (2, @When, 'Completed', 0, 2160, 216, 1944);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (48, 4, 2, 560, 1120), (48, 13, 2, 250, 500), (48, 24, 1, 540, 540);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (48, 'Cash', 1944, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (2, 48, 19, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (1, -36, 'Order', 48, @When), (2, -400, 'Order', 48, @When), (7, -50, 'Order', 48, @When), (18, -4, 'Order', 48, @When), (3, -40, 'Order', 48, @When), (4, -300, 'Order', 48, @When), (16, -80, 'Order', 48, @When), (2, -80, 'Order', 48, @When), (8, -40, 'Order', 48, @When), (6, -20, 'Order', 48, @When);

-- Order 49: Fatima Noor, 2 days ago at 10:00, 10% discount. 1 x Cafe Latte, 2 x Zinger Burger, 1 x Cafe Latte
SET @When = DATEADD(HOUR, 10, DATEADD(DAY, -2, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (3, @When, 'Completed', 0, 2140, 214, 1926);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (49, 3, 1, 480, 480), (49, 17, 2, 590, 1180), (49, 3, 1, 480, 480);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (49, 'Card', 1926, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (3, 49, 19, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (1, -18, 'Order', 49, @When), (2, -220, 'Order', 49, @When), (10, -2, 'Order', 49, @When), (11, -300, 'Order', 49, @When), (16, -80, 'Order', 49, @When), (15, -60, 'Order', 49, @When), (1, -18, 'Order', 49, @When), (2, -220, 'Order', 49, @When);

-- Order 50: Usman Ali, 2 days ago at 13:00. 2 x Chocolate Milkshake
SET @When = DATEADD(HOUR, 13, DATEADD(DAY, -2, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (10, @When, 'Completed', 0, 960, 0, 960);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (50, 14, 2, 480, 960);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (50, 'Online', 960, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (10, 50, 9, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (2, -500, 'Order', 50, @When), (8, -80, 'Order', 50, @When), (6, -60, 'Order', 50, @When);

-- Order 51: Hamza Tariq, 2 days ago at 16:00. 1 x Grilled Cheese, 1 x Chocolate Frappe
SET @When = DATEADD(HOUR, 16, DATEADD(DAY, -2, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (4, @When, 'Completed', 0, 1040, 0, 1040);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (51, 16, 1, 420, 420), (51, 8, 1, 620, 620);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (51, 'Cash', 1040, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (4, 51, 10, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (9, -2, 'Order', 51, @When), (12, -60, 'Order', 51, @When), (20, -15, 'Order', 51, @When), (1, -18, 'Order', 51, @When), (2, -150, 'Order', 51, @When), (4, -200, 'Order', 51, @When), (6, -30, 'Order', 51, @When);

-- Order 52: Maryam Iqbal, 2 days ago at 19:00. 2 x Lemon Tea, 1 x Grilled Cheese
SET @When = DATEADD(HOUR, 19, DATEADD(DAY, -2, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (7, @When, 'Completed', 0, 760, 0, 760);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (52, 11, 2, 170, 340), (52, 16, 1, 420, 420);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (52, 'Card', 760, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (7, 52, 7, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (5, -10, 'Order', 52, @When), (18, -2, 'Order', 52, @When), (3, -20, 'Order', 52, @When), (9, -2, 'Order', 52, @When), (12, -60, 'Order', 52, @When), (20, -15, 'Order', 52, @When);

-- Order 53: Hamza Tariq, 1 days ago at 10:00. 1 x Green Tea, 1 x Karak Chai, 2 x French Fries
SET @When = DATEADD(HOUR, 10, DATEADD(DAY, -1, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (4, @When, 'Completed', 0, 910, 0, 910);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (53, 10, 1, 150, 150), (53, 9, 1, 180, 180), (53, 19, 2, 290, 580);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (53, 'Online', 910, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (4, 53, 9, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (5, -4, 'Order', 53, @When), (5, -8, 'Order', 53, @When), (2, -150, 'Order', 53, @When), (3, -12, 'Order', 53, @When), (14, -400, 'Order', 53, @When);

-- Order 54: Usman Ali, 1 days ago at 13:00. 1 x Espresso, 2 x Karak Chai, 1 x Karak Chai
SET @When = DATEADD(HOUR, 13, DATEADD(DAY, -1, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (10, @When, 'Completed', 0, 820, 0, 820);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (54, 1, 1, 280, 280), (54, 9, 2, 180, 360), (54, 9, 1, 180, 180);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (54, 'Cash', 820, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (10, 54, 8, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (1, -18, 'Order', 54, @When), (5, -16, 'Order', 54, @When), (2, -300, 'Order', 54, @When), (3, -24, 'Order', 54, @When), (5, -8, 'Order', 54, @When), (2, -150, 'Order', 54, @When), (3, -12, 'Order', 54, @When);

-- Order 55: Bilal Ahmed, 1 days ago at 16:00. 2 x French Fries, 2 x Brownie
SET @When = DATEADD(HOUR, 16, DATEADD(DAY, -1, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (2, @When, 'Completed', 0, 1220, 0, 1220);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (55, 19, 2, 290, 580), (55, 21, 2, 320, 640);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (55, 'Card', 1220, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (2, 55, 12, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (14, -400, 'Order', 55, @When), (16, -100, 'Order', 55, @When), (17, -40, 'Order', 55, @When), (13, -2, 'Order', 55, @When), (20, -50, 'Order', 55, @When), (3, -60, 'Order', 55, @When);

-- Order 56: Bilal Ahmed, 1 days ago at 19:00. 1 x Chocolate Frappe, 2 x Mint Margarita
SET @When = DATEADD(HOUR, 19, DATEADD(DAY, -1, @Today));
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (2, @When, 'Completed', 0, 1320, 0, 1320);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (56, 8, 1, 620, 620), (56, 12, 2, 350, 700);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (56, 'Online', 1320, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (2, 56, 13, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (1, -18, 'Order', 56, @When), (2, -150, 'Order', 56, @When), (4, -200, 'Order', 56, @When), (6, -30, 'Order', 56, @When), (19, -20, 'Order', 56, @When), (18, -2, 'Order', 56, @When), (4, -500, 'Order', 56, @When), (3, -40, 'Order', 56, @When);

-- Order 57: Junaid Malik, today, 56 minutes ago. 1 x Chocolate Cake Slice
SET @When = DATEADD(MINUTE, -56, @Now);
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (6, @When, 'Completed', 0, 390, 0, 390);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (57, 22, 1, 390, 390);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (57, 'Cash', 390, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (6, 57, 3, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (16, -45, 'Order', 57, @When), (17, -15, 'Order', 57, @When), (8, -30, 'Order', 57, @When), (3, -25, 'Order', 57, @When);

-- Order 58: Zainab Hussain, today, 49 minutes ago. 1 x Loaded Fries, 1 x Cafe Latte
SET @When = DATEADD(MINUTE, -49, @Now);
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (11, @When, 'Completed', 0, 1000, 0, 1000);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (58, 20, 1, 520, 520), (58, 3, 1, 480, 480);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (58, 'Card', 1000, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (11, 58, 10, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (14, -200, 'Order', 58, @When), (11, -60, 'Order', 58, @When), (12, -40, 'Order', 58, @When), (1, -18, 'Order', 58, @When), (2, -220, 'Order', 58, @When);

-- Order 59: Omar Farooq, today, 42 minutes ago. 1 x Zinger Burger, 1 x Fresh Lemonade, 1 x Cafe Latte
SET @When = DATEADD(MINUTE, -42, @Now);
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (8, @When, 'Ready', 0, 1320, 0, 1320);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (59, 17, 1, 590, 590), (59, 13, 1, 250, 250), (59, 3, 1, 480, 480);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (59, 'Online', 1320, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (8, 59, 13, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (10, -1, 'Order', 59, @When), (11, -150, 'Order', 59, @When), (16, -40, 'Order', 59, @When), (15, -30, 'Order', 59, @When), (18, -2, 'Order', 59, @When), (3, -20, 'Order', 59, @When), (4, -150, 'Order', 59, @When), (1, -18, 'Order', 59, @When), (2, -220, 'Order', 59, @When);

-- Order 60: Iqra Saleem, today, 35 minutes ago. 2 x Zinger Burger, 1 x Lemon Tea
SET @When = DATEADD(MINUTE, -35, @Now);
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (5, @When, 'Preparing', 0, 1350, 0, 1350);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (60, 17, 2, 590, 1180), (60, 11, 1, 170, 170);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (60, 'Cash', 1350, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (5, 60, 13, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (10, -2, 'Order', 60, @When), (11, -300, 'Order', 60, @When), (16, -80, 'Order', 60, @When), (15, -60, 'Order', 60, @When), (5, -5, 'Order', 60, @When), (18, -1, 'Order', 60, @When), (3, -10, 'Order', 60, @When);

-- Order 61: Maryam Iqbal, today, 28 minutes ago. 2 x Mint Margarita
SET @When = DATEADD(MINUTE, -28, @Now);
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (7, @When, 'Preparing', 0, 700, 0, 700);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (61, 12, 2, 350, 700);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (61, 'Card', 700, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (7, 61, 7, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (19, -20, 'Order', 61, @When), (18, -2, 'Order', 61, @When), (4, -500, 'Order', 61, @When), (3, -40, 'Order', 61, @When);

-- Order 62: Junaid Malik, today, 21 minutes ago, not paid. 1 x Chocolate Frappe
SET @When = DATEADD(MINUTE, -21, @Now);
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (6, @When, 'Pending', 0, 620, 0, 620);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (62, 8, 1, 620, 620);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus) VALUES (62, 'Online', 620, 'Unpaid');
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (6, 62, 6, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (1, -18, 'Order', 62, @When), (2, -150, 'Order', 62, @When), (4, -200, 'Order', 62, @When), (6, -30, 'Order', 62, @When);

-- Order 63: Sana Riaz, today, 14 minutes ago, priority, 10% discount. 1 x Espresso, 2 x Caramel Macchiato, 2 x Iced Cappuccino
SET @When = DATEADD(MINUTE, -14, @Now);
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (9, @When, 'Pending', 1, 2400, 240, 2160);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (63, 1, 1, 280, 280), (63, 4, 2, 560, 1120), (63, 6, 2, 500, 1000);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (63, 'Cash', 2160, 'Paid', @When);
INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points, CreatedAt) VALUES (9, 63, 21, @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (1, -18, 'Order', 63, @When), (1, -36, 'Order', 63, @When), (2, -400, 'Order', 63, @When), (7, -50, 'Order', 63, @When), (1, -36, 'Order', 63, @When), (2, -300, 'Order', 63, @When), (4, -300, 'Order', 63, @When);

-- Order 64: walk-in, today, 7 minutes ago. 1 x Chocolate Frappe, 2 x Karak Chai, 1 x Cappuccino
SET @When = DATEADD(MINUTE, -7, @Now);
INSERT INTO Orders (CustomerID, OrderDate, Status, IsPriority, Subtotal, Discount, TotalAmount) VALUES (NULL, @When, 'Pending', 0, 1430, 0, 1430);
INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal) VALUES (64, 8, 1, 620, 620), (64, 9, 2, 180, 360), (64, 2, 1, 450, 450);
INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) VALUES (64, 'Card', 1430, 'Paid', @When);
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID, ChangedAt) VALUES
    (1, -18, 'Order', 64, @When), (2, -150, 'Order', 64, @When), (4, -200, 'Order', 64, @When), (6, -30, 'Order', 64, @When), (5, -16, 'Order', 64, @When), (2, -300, 'Order', 64, @When), (3, -24, 'Order', 64, @When), (1, -18, 'Order', 64, @When), (2, -150, 'Order', 64, @When), (3, -10, 'Order', 64, @When);

-- Applied:  UPDATE with WHERE.
-- Used for: the points balance of each customer: the total of their points above.
UPDATE Customers SET LoyaltyPoints = 53 WHERE CustomerID = 1;        -- Ayesha Khan
UPDATE Customers SET LoyaltyPoints = 46 WHERE CustomerID = 2;        -- Bilal Ahmed
UPDATE Customers SET LoyaltyPoints = 52 WHERE CustomerID = 3;        -- Fatima Noor
UPDATE Customers SET LoyaltyPoints = 72 WHERE CustomerID = 4;        -- Hamza Tariq
UPDATE Customers SET LoyaltyPoints = 13 WHERE CustomerID = 5;        -- Iqra Saleem
UPDATE Customers SET LoyaltyPoints = 28 WHERE CustomerID = 6;        -- Junaid Malik
UPDATE Customers SET LoyaltyPoints = 69 WHERE CustomerID = 7;        -- Maryam Iqbal
UPDATE Customers SET LoyaltyPoints = 28 WHERE CustomerID = 8;        -- Omar Farooq
UPDATE Customers SET LoyaltyPoints = 96 WHERE CustomerID = 9;        -- Sana Riaz
UPDATE Customers SET LoyaltyPoints = 74 WHERE CustomerID = 10;       -- Usman Ali
UPDATE Customers SET LoyaltyPoints = 92 WHERE CustomerID = 11;       -- Zainab Hussain
UPDATE Customers SET LoyaltyPoints = 18 WHERE CustomerID = 12;       -- Ayesha Siddiqa

-- Applied:  UPDATE with WHERE.
-- Used for: the stock that is left after the orders above.
--           Mint and Caramel Syrup are set very low, so the alerts have something to show.
UPDATE Inventory SET StockQuantity = 6812 WHERE IngredientID = 1;    -- Coffee Beans
UPDATE Inventory SET StockQuantity = 46120 WHERE IngredientID = 2;   -- Milk
UPDATE Inventory SET StockQuantity = 10979 WHERE IngredientID = 3;   -- Sugar
UPDATE Inventory SET StockQuantity = 30650 WHERE IngredientID = 4;   -- Ice
UPDATE Inventory SET StockQuantity = 2877 WHERE IngredientID = 5;    -- Tea Leaves
UPDATE Inventory SET StockQuantity = 5235 WHERE IngredientID = 6;    -- Chocolate Syrup
UPDATE Inventory SET StockQuantity = 10 WHERE IngredientID = 7;      -- Caramel Syrup
UPDATE Inventory SET StockQuantity = 7510 WHERE IngredientID = 8;    -- Cream
UPDATE Inventory SET StockQuantity = 375 WHERE IngredientID = 9;     -- Bread Slices
UPDATE Inventory SET StockQuantity = 189 WHERE IngredientID = 10;    -- Burger Buns
UPDATE Inventory SET StockQuantity = 37690 WHERE IngredientID = 11;  -- Chicken
UPDATE Inventory SET StockQuantity = 8190 WHERE IngredientID = 12;   -- Cheese
UPDATE Inventory SET StockQuantity = 382 WHERE IngredientID = 13;    -- Eggs
UPDATE Inventory SET StockQuantity = 47400 WHERE IngredientID = 14;  -- Potatoes
UPDATE Inventory SET StockQuantity = 11520 WHERE IngredientID = 15;  -- Vegetables
UPDATE Inventory SET StockQuantity = 18435 WHERE IngredientID = 16;  -- Flour
UPDATE Inventory SET StockQuantity = 3755 WHERE IngredientID = 17;   -- Cocoa Powder
UPDATE Inventory SET StockQuantity = 258 WHERE IngredientID = 18;    -- Lemons
UPDATE Inventory SET StockQuantity = 120 WHERE IngredientID = 19;    -- Mint
UPDATE Inventory SET StockQuantity = 4555 WHERE IngredientID = 20;   -- Butter

-- Applied:  INSERT.
-- Used for: writing the two stock removals of Mint and Caramel Syrup in the history.
INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason) VALUES (19, -1270, 'Wastage'), (7, -2265, 'Wastage');
GO
GO

