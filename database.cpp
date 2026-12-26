// Every SQL query of the program.
#include <stdio.h>
#include <QDate>
#include <QDateTime>
#include <QSqlError>
#include <QSqlRecord>
#include "database.h"
#include "cafe.h"

// ==================== Database ====================

namespace {

const char* ConnectionName = "cafenova";

QString q(const std::string& text) { return QString::fromStdString(text); }

// "[Microsoft][ODBC Driver 18 for SQL Server][SQL Server]Order not found."
// becomes "Order not found."
std::string cleanMessage(const QSqlError& error) {
    QString text = error.databaseText();
    if (text.contains("connection is broken") || text.contains("Communication link failure"))
        return "The connection to SQL Server was lost, so nothing was saved. Check that SQL "
               "Server is running, then press \"Reload from database\" on the Dashboard.";
    const QString marker = "[SQL Server]";
    int start = text.indexOf(marker);
    if (start >= 0) {
        text = text.mid(start + marker.size());
        int next = text.indexOf("[Microsoft]");
        if (next >= 0) text = text.left(next);
    }
    text = text.trimmed();
    return text.isEmpty() ? "Unknown database error." : text.toStdString();
}

}  // namespace

Database::~Database() {
    if (!db.isValid()) return;
    db.close();
    db = QSqlDatabase();
    QSqlDatabase::removeDatabase(ConnectionName);
}

void Database::connectTo(const QString& server, const QString& databaseName) {
    if (!db.isValid()) db = QSqlDatabase::addDatabase("QODBC", ConnectionName);

    // Different PCs have different versions of the ODBC driver, so try each.
    QString lastError;
    for (const QString& driver : {QString("ODBC Driver 18 for SQL Server"),
                                  QString("ODBC Driver 17 for SQL Server"),
                                  QString("SQL Server")}) {
        db.setDatabaseName(QString("DRIVER={%1};SERVER=%2;DATABASE=%3;"
                                   "Trusted_Connection=yes;TrustServerCertificate=yes;")
                               .arg(driver, server, databaseName));
        // On a PC with little free memory, SQL Server can need a while to wake up.
        db.setConnectOptions("SQL_ATTR_LOGIN_TIMEOUT=30");
        if (db.open()) return;
        lastError = db.lastError().databaseText();
        bool driverMissing = lastError.contains("Data source name not found");
        if (!driverMissing) break;                  // a real answer from the server
    }
    throw DbError(("Could not connect to SQL Server.\n\n" + lastError).toStdString());
}

void Database::reconnect() {
    db.close();
    if (!db.open())
        throw DbError(("Could not connect to SQL Server.\n\n" +
                       db.lastError().databaseText()).toStdString());
}

QSqlQuery Database::run(const QString& sql, const QVariantList& values) {
    QSqlQuery query(db);
    query.setForwardOnly(true);
    if (!query.prepare(sql)) throw DbError(cleanMessage(query.lastError()));
    for (const QVariant& value : values) query.addBindValue(value);
    if (!query.exec()) throw DbError(cleanMessage(query.lastError()));
    return query;
}

void Database::begin() {
    if (!db.transaction()) throw DbError(cleanMessage(db.lastError()));
}

void Database::commit() {
    if (!db.commit()) throw DbError(cleanMessage(db.lastError()));
}

// ---------------------------------------------------------------- loading

std::vector<Category> Database::loadCategories() {
    std::vector<Category> list;
    // QUERY 1
    // Applied:  SELECT with ORDER BY.
    // Used for: getting all menu categories, such as Tea and Food, when the program starts.
    QSqlQuery query = run("SELECT CategoryID, CategoryName FROM Categories ORDER BY CategoryID");
    while (query.next())
        list.push_back({query.value(0).toInt(), query.value(1).toString().toStdString()});
    return list;
}

std::vector<MenuItem> Database::loadMenu() {
    std::vector<MenuItem> list;
    // QUERY 2
    // Applied:  SELECT with JOIN (MenuItems table + vw_PopularItems view).
    // Used for: getting every menu item, and how many of it were sold.
    QSqlQuery query = run(
        "SELECT m.ItemID, m.ItemName, m.CategoryID, m.Description, m.Price, m.IsAvailable, "
        "       p.UnitsSold "
        "FROM MenuItems m JOIN vw_PopularItems p ON p.ItemID = m.ItemID "
        "ORDER BY m.ItemID");
    while (query.next()) {
        MenuItem item;
        item.id = query.value(0).toInt();
        item.name = query.value(1).toString().toStdString();
        item.categoryId = query.value(2).toInt();
        item.description = query.value(3).toString().toStdString();
        item.price = query.value(4).toDouble();
        item.available = query.value(5).toBool();
        item.soldCount = query.value(6).toInt();
        list.push_back(item);
    }

    // Both lists are sorted by ItemID, so one pass is enough to match them.
    // QUERY 3
    // Applied:  SELECT with ORDER BY.
    // Used for: getting the recipes: how much of each ingredient an item needs.
    query = run("SELECT ItemID, IngredientID, QuantityRequired "
                "FROM MenuItemIngredients ORDER BY ItemID, IngredientID");
    size_t i = 0;
    while (query.next()) {
        int itemId = query.value(0).toInt();
        while (i < list.size() && list[i].id < itemId) i++;
        if (i < list.size() && list[i].id == itemId)
            list[i].recipe.addatend({query.value(1).toInt(), query.value(2).toDouble()});
    }
    return list;
}

std::vector<Customer> Database::loadCustomers() {
    std::vector<Customer> list;
    // QUERY 4
    // Applied:  SELECT with ORDER BY.
    // Used for: getting all customers and their loyalty points when the program starts.
    QSqlQuery query = run("SELECT CustomerID, FullName, Phone, Email, LoyaltyPoints "
                          "FROM Customers ORDER BY CustomerID");
    while (query.next()) {
        Customer c;
        c.id = query.value(0).toInt();
        c.name = query.value(1).toString().toStdString();
        c.phone = query.value(2).toString().toStdString();
        c.email = query.value(3).toString().toStdString();
        c.points = query.value(4).toInt();
        list.push_back(c);
    }
    return list;
}

std::vector<Ingredient> Database::loadIngredients() {
    std::vector<Ingredient> list;
    // QUERY 5
    // Applied:  SELECT with JOIN (Ingredients + Inventory).
    // Used for: getting each ingredient together with its stock, which is in another table.
    QSqlQuery query = run(
        "SELECT i.IngredientID, i.IngredientName, i.Unit, v.StockQuantity, v.ReorderLevel "
        "FROM Ingredients i JOIN Inventory v ON v.IngredientID = i.IngredientID "
        "ORDER BY i.IngredientID");
    while (query.next()) {
        Ingredient x;
        x.id = query.value(0).toInt();
        x.name = query.value(1).toString().toStdString();
        x.unit = query.value(2).toString().toStdString();
        x.stock = query.value(3).toDouble();
        x.reorderLevel = query.value(4).toDouble();
        list.push_back(x);
    }
    return list;
}

std::vector<Order> Database::loadOrders() {
    std::vector<Order> list;
    // QUERY 6
    // Applied:  SELECT from a view (vw_OrderSummary), with ORDER BY.
    // Used for: getting all orders with their bills.
    QSqlQuery query = run(
        "SELECT OrderID, CustomerID, CustomerName, OrderDate, Status, IsPriority, "
        "       Subtotal, Discount, PointsRedeemed, Method, PaymentStatus "
        "FROM vw_OrderSummary ORDER BY OrderID");
    while (query.next()) {
        Order o;
        o.id = query.value(0).toInt();
        o.customerId = query.value(1).toInt();          // NULL becomes 0
        o.customerName = query.value(2).toString().toStdString();
        o.dateTime = query.value(3).toDateTime().toString("yyyy-MM-dd HH:mm").toStdString();
        o.status = query.value(4).toString().toStdString();
        o.priority = query.value(5).toBool();
        o.bill.subtotal = query.value(6).toDouble();
        o.bill.discount = query.value(7).toDouble();
        o.bill.pointsRedeemed = query.value(8).toInt();
        o.method = query.value(9).toString().toStdString();
        o.paid = query.value(10).toString() == "Paid";
        list.push_back(o);
    }

    // Both lists are sorted by OrderID, so one pass is enough to match them.
    // QUERY 6b
    // Applied:  SELECT with SUM, WHERE and GROUP BY.
    // Used for: the points earned on each order (earned points are above 0).
    query = run("SELECT OrderID, SUM(Points) FROM LoyaltyTransactions "
                "WHERE Points > 0 GROUP BY OrderID ORDER BY OrderID");
    size_t k = 0;
    while (query.next()) {
        int orderId = query.value(0).toInt();
        while (k < list.size() && list[k].id < orderId) k++;
        if (k < list.size() && list[k].id == orderId) list[k].bill.pointsEarned = query.value(1).toInt();
    }

    // QUERY 7
    // Applied:  SELECT with JOIN (OrderDetails + MenuItems).
    // Used for: getting the items inside each order, with their names.
    query = run("SELECT d.OrderID, d.ItemID, m.ItemName, d.Size, d.Note, d.Quantity, d.UnitPrice "
                "FROM OrderDetails d JOIN MenuItems m ON m.ItemID = d.ItemID "
                "ORDER BY d.OrderID, d.OrderDetailID");
    size_t i = 0;
    while (query.next()) {
        int orderId = query.value(0).toInt();
        while (i < list.size() && list[i].id < orderId) i++;
        if (i == list.size() || list[i].id != orderId) continue;
        OrderItem line;
        line.itemId = query.value(1).toInt();
        line.name = query.value(2).toString().toStdString();
        line.size = query.value(3).toString().toStdString();
        line.note = query.value(4).toString().toStdString();
        line.quantity = query.value(5).toInt();
        line.unitPrice = query.value(6).toDouble();
        list[i].items.addatend(line);
    }
    return list;
}

// ------------------------------------------------------------------- menu

void Database::saveRecipe(int itemId, const SinglyLinkedList<RecipeLine>& recipe) {
    // QUERY 8
    // Applied:  DELETE with WHERE.
    // Used for: clearing the old recipe of an item before the new one is saved.
    run("DELETE FROM MenuItemIngredients WHERE ItemID = ?", {itemId});
    for (auto* node = recipe.getStart(); node != nullptr; node = node->link) {
        const RecipeLine& line = node->info;
        // QUERY 9
        // Applied:  INSERT.
        // Used for: saving the recipe of an item. It runs once for each ingredient.
        run("INSERT INTO MenuItemIngredients (ItemID, IngredientID, QuantityRequired) "
            "VALUES (?, ?, ?)", {itemId, line.ingredientId, line.quantity});
    }
}

int Database::addMenuItem(const MenuItem& item) {
    begin();
    try {
        // QUERY 10
        // Applied:  INSERT.
        // Used for: adding a new item on the Menu screen.
        run("INSERT INTO MenuItems (ItemName, CategoryID, Description, Price, IsAvailable) "
            "VALUES (?, ?, ?, ?, ?)",
            {q(item.name), item.categoryId, q(item.description), item.price, item.available});
        // QUERY 10b
        // Applied:  SELECT with MAX.
        // Used for: getting the ID of the new item. New rows get the biggest ID.
        int id = 0;
        {
            QSqlQuery query = run("SELECT MAX(ItemID) FROM MenuItems");
            if (query.next()) id = query.value(0).toInt();
        }
        saveRecipe(id, item.recipe);
        commit();
        return id;
    } catch (...) {
        db.rollback();
        throw;
    }
}

void Database::updateMenuItem(const MenuItem& item) {
    begin();
    try {
        // QUERY 11
        // Applied:  UPDATE with WHERE.
        // Used for: saving changes to one menu item, such as its name or price.
        run("UPDATE MenuItems SET ItemName = ?, CategoryID = ?, Description = ?, Price = ?, "
            "IsAvailable = ? WHERE ItemID = ?",
            {q(item.name), item.categoryId, q(item.description), item.price, item.available,
             item.id});
        saveRecipe(item.id, item.recipe);
        commit();
    } catch (...) {
        db.rollback();
        throw;
    }
}

void Database::deleteMenuItem(int id) {
    // QUERY 12
    // Applied:  DELETE with WHERE.
    // Used for: deleting one menu item. ON DELETE CASCADE deletes its recipe too.
    run("DELETE FROM MenuItems WHERE ItemID = ?", {id});
}

// -------------------------------------------------------------- customers

int Database::addCustomer(const Customer& c) {
    // QUERY 13
    // Applied:  INSERT.
    // Used for: adding a new customer.
    run("INSERT INTO Customers (FullName, Phone, Email) VALUES (?, ?, ?)",
        {q(c.name), q(c.phone), q(c.email)});
    // QUERY 13b
    // Applied:  SELECT with MAX.
    // Used for: getting the ID of the new customer. New rows get the biggest ID.
    QSqlQuery query = run("SELECT MAX(CustomerID) FROM Customers");
    return query.next() ? query.value(0).toInt() : 0;
}

void Database::updateCustomer(const Customer& c) {
    // QUERY 14
    // Applied:  UPDATE with WHERE.
    // Used for: changing the name, phone or email of one customer.
    run("UPDATE Customers SET FullName = ?, Phone = ?, Email = ? WHERE CustomerID = ?",
        {q(c.name), q(c.phone), q(c.email), c.id});
}

void Database::deleteCustomer(int id) {
    // QUERY 15
    // Applied:  DELETE with WHERE.
    // Used for: deleting a customer who has no orders.
    run("DELETE FROM Customers WHERE CustomerID = ?", {id});
}

// -------------------------------------------------------------- inventory

int Database::addIngredient(const Ingredient& x) {
    begin();                        // save all rows below, or none of them
    try {
        // QUERY 16
        // Applied:  INSERT.
        // Used for: adding a new ingredient (its name and unit) on the Inventory screen.
        run("INSERT INTO Ingredients (IngredientName, Unit) VALUES (?, ?)", {q(x.name), q(x.unit)});
        // QUERY 16b
        // Applied:  SELECT with MAX.
        // Used for: getting the ID of the new ingredient. New rows get the biggest ID.
        int id = 0;
        {
            QSqlQuery query = run("SELECT MAX(IngredientID) FROM Ingredients");
            if (query.next()) id = query.value(0).toInt();
        }
        // QUERY 16c
        // Applied:  INSERT.
        // Used for: saving the stock of the new ingredient in the Inventory table.
        run("INSERT INTO Inventory (IngredientID, StockQuantity, ReorderLevel) VALUES (?, ?, ?)",
            {id, x.stock, x.reorderLevel});
        if (x.stock > 0) {
            // QUERY 16d
            // Applied:  INSERT.
            // Used for: writing the first stock in the stock history as a Restock.
            run("INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason) "
                "VALUES (?, ?, 'Restock')", {id, x.stock});
        }
        commit();
        return id;
    } catch (...) {
        db.rollback();
        throw;
    }
}

void Database::updateReorderLevel(int id, double level) {
    // QUERY 17
    // Applied:  UPDATE with WHERE.
    // Used for: changing the level at which the low stock warning appears.
    run("UPDATE Inventory SET ReorderLevel = ? WHERE IngredientID = ?", {level, id});
}

void Database::changeStock(int id, double change) {
    begin();                        // save both rows, or none of them
    try {
        // QUERY 18
        // Applied:  UPDATE with WHERE.
        // Used for: adding new stock (plus number) or removing wasted stock (minus number).
        run("UPDATE Inventory SET StockQuantity = StockQuantity + ?, LastUpdated = GETDATE() "
            "WHERE IngredientID = ?", {change, id});
        // QUERY 18b
        // Applied:  INSERT.
        // Used for: saving the change in the stock history: Restock or Wastage.
        QString reason = change > 0 ? "Restock" : "Wastage";
        run("INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason) VALUES (?, ?, ?)",
            {id, change, reason});
        commit();
    } catch (...) {
        db.rollback();
        throw;
    }
}

void Database::deleteIngredient(int id) {
    // QUERY 19
    // Applied:  DELETE with WHERE.
    // Used for: deleting an ingredient. ON DELETE CASCADE deletes its stock row too.
    run("DELETE FROM Ingredients WHERE IngredientID = ?", {id});
}

// ----------------------------------------------------------------- orders

void Database::placeOrder(Order& order) {
    begin();
    try {
        QVariant customer = order.customerId == 0 ? QVariant(QMetaType::fromType<int>())
                                                  : QVariant(order.customerId);
        // ---- Step 1: start the order.
        // QUERY 20
        // Applied:  INSERT.
        // Used for: starting a new, empty order. The bill is filled in at step 3.
        run("INSERT INTO Orders (CustomerID, IsPriority) VALUES (?, ?)", {customer, order.priority});
        // QUERY 20b
        // Applied:  SELECT with MAX.
        // Used for: getting the ID of the new order. New rows get the biggest ID.
        int id = 0;
        {
            QSqlQuery query = run("SELECT MAX(OrderID) FROM Orders");
            if (query.next()) id = query.value(0).toInt();
        }

        // ---- Step 2: save each cart line and take its ingredients out of stock.
        for (auto* node = order.items.getStart(); node != nullptr; node = node->link) {
            const OrderItem& line = node->info;
            // QUERY 21
            // Applied:  SELECT with COUNT and WHERE.
            // Used for: checking that the item can still be sold.
            QSqlQuery check = run("SELECT COUNT(*) FROM MenuItems WHERE ItemID = ? AND IsAvailable = 1",
                                  {line.itemId});
            bool available = check.next() && check.value(0).toInt() > 0;
            check.finish();             // done with this result, so the next query can run
            if (!available) throw DbError("This menu item is not available.");

            // QUERY 21b
            // Applied:  INSERT.
            // Used for: saving one cart line. LineTotal = quantity x price.
            run("INSERT INTO OrderDetails (OrderID, ItemID, Quantity, UnitPrice, LineTotal, Size, Note) "
                "VALUES (?, ?, ?, ?, ?, ?, ?)",
                {id, line.itemId, line.quantity, line.unitPrice, line.quantity * line.unitPrice,
                 q(line.size), q(line.note)});

            // QUERY 21c
            // Applied:  SELECT with JOIN and WHERE.
            // Used for: reading the recipe of the item, with the stock of each ingredient.
            QSqlQuery recipe = run(
                "SELECT r.IngredientID, r.QuantityRequired, v.StockQuantity "
                "FROM MenuItemIngredients r JOIN Inventory v ON v.IngredientID = r.IngredientID "
                "WHERE r.ItemID = ?", {line.itemId});
            std::vector<int> ingredientIds;
            std::vector<double> needed;
            while (recipe.next()) {
                double need = recipe.value(1).toDouble() * line.quantity;
                if (recipe.value(2).toDouble() < need)
                    throw DbError("Not enough ingredients in stock for this order.");
                ingredientIds.push_back(recipe.value(0).toInt());
                needed.push_back(need);
            }
            recipe.finish();
            for (size_t i = 0; i < ingredientIds.size(); i++) {
                // QUERY 21d
                // Applied:  UPDATE with WHERE.
                // Used for: taking the ingredient out of stock.
                run("UPDATE Inventory SET StockQuantity = StockQuantity - ?, LastUpdated = GETDATE() "
                    "WHERE IngredientID = ?", {needed[i], ingredientIds[i]});
                // QUERY 21e
                // Applied:  INSERT.
                // Used for: writing the change in the stock history (minus, stock went down).
                run("INSERT INTO InventoryLog (IngredientID, QuantityChange, Reason, OrderID) "
                    "VALUES (?, ?, 'Order', ?)", {ingredientIds[i], -needed[i], id});
            }
        }

        // ---- Step 3: save the bill, the payment and the points.
        // QUERY 22
        // Applied:  SELECT with SUM and WHERE.
        // Used for: adding up all lines of the order.
        double subtotal = 0;
        {
            QSqlQuery query = run("SELECT SUM(LineTotal) FROM OrderDetails WHERE OrderID = ?", {id});
            if (query.next()) subtotal = query.value(0).toDouble();
        }
        double total = subtotal - order.bill.discount - order.bill.pointsRedeemed;
        // QUERY 22b
        // Applied:  UPDATE with WHERE.
        // Used for: saving the bill of the order.
        run("UPDATE Orders SET Subtotal = ?, Discount = ?, PointsRedeemed = ?, TotalAmount = ? "
            "WHERE OrderID = ?",
            {subtotal, order.bill.discount, order.bill.pointsRedeemed, total, id});
        // QUERY 22c
        // Applied:  INSERT.
        // Used for: saving the payment. PaidAt stays empty (NULL) until it is paid.
        if (order.paid)
            run("INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus, PaidAt) "
                "VALUES (?, ?, ?, 'Paid', GETDATE())", {id, q(order.method), total});
        else
            run("INSERT INTO Payments (OrderID, Method, Amount, PaymentStatus) "
                "VALUES (?, ?, ?, 'Unpaid')", {id, q(order.method), total});

        if (order.customerId == 0 && order.bill.pointsRedeemed > 0)
            throw DbError("A walk-in customer has no points to redeem.");
        if (order.customerId != 0) {
            // Points used are saved as a minus number, points earned as a plus number.
            int earned = Rules::pointsFor(total);
            for (int points : {-order.bill.pointsRedeemed, earned}) {
                if (points == 0) continue;
                // QUERY 22d
                // Applied:  INSERT.
                // Used for: saving the points in the points history.
                run("INSERT INTO LoyaltyTransactions (CustomerID, OrderID, Points) VALUES (?, ?, ?)",
                    {order.customerId, id, points});
                // QUERY 22e
                // Applied:  UPDATE with WHERE.
                // Used for: changing the points balance of the customer.
                run("UPDATE Customers SET LoyaltyPoints = LoyaltyPoints + ? WHERE CustomerID = ?",
                    {points, order.customerId});
            }
        }
        QString when;
        {
            // QUERY 23
            // Applied:  SELECT with WHERE.
            // Used for: getting the date and time of the new order for the receipt.
            QSqlQuery query = run("SELECT OrderDate FROM Orders WHERE OrderID = ?", {id});
            if (query.next()) when = query.value(0).toDateTime().toString("yyyy-MM-dd HH:mm");
        }
        commit();
        order.id = id;
        order.dateTime = when.toStdString();
    } catch (...) {
        db.rollback();              // nothing is saved if any step failed
        throw;
    }
}

void Database::updateOrderStatus(int orderId, const std::string& status) {
    // QUERY 24
    // Applied:  SELECT with WHERE.
    // Used for: reading the status the order has now.
    QString old;
    {
        QSqlQuery query = run("SELECT Status FROM Orders WHERE OrderID = ?", {orderId});
        if (!query.next()) throw DbError("Order not found.");
        old = query.value(0).toString();
    }                               // the query is closed here, at the end of the block
    // An order moves one step at a time: Pending -> Preparing -> Ready -> Completed.
    QString next = q(status);
    bool oneStep = (old == "Pending" && next == "Preparing") ||
                   (old == "Preparing" && next == "Ready") ||
                   (old == "Ready" && next == "Completed");
    if (!oneStep) throw DbError("An order can only move one step forward.");
    if (next == "Completed") {
        // QUERY 24b
        // Applied:  SELECT with COUNT and WHERE.
        // Used for: checking that the order is paid before it is completed.
        QSqlQuery query = run("SELECT COUNT(*) FROM Payments "
                              "WHERE OrderID = ? AND PaymentStatus = 'Paid'", {orderId});
        if (!query.next() || query.value(0).toInt() == 0)
            throw DbError("This order must be paid before it is completed.");
    }
    // QUERY 24c
    // Applied:  UPDATE with WHERE.
    // Used for: moving the order to its next step in the kitchen.
    run("UPDATE Orders SET Status = ? WHERE OrderID = ?", {next, orderId});
}

void Database::markOrderPaid(int orderId) {
    // QUERY 25
    // Applied:  SELECT with COUNT and WHERE.
    // Used for: checking that the order has a bill that is not paid yet.
    QSqlQuery query = run("SELECT COUNT(*) FROM Payments "
                          "WHERE OrderID = ? AND PaymentStatus = 'Unpaid'", {orderId});
    bool unpaid = query.next() && query.value(0).toInt() > 0;
    query.finish();
    if (!unpaid) throw DbError("This order has no unpaid bill.");
    // QUERY 25b
    // Applied:  UPDATE with WHERE.
    // Used for: marking the bill as paid and saving the time.
    run("UPDATE Payments SET PaymentStatus = 'Paid', PaidAt = GETDATE() WHERE OrderID = ?",
        {orderId});
}

// ---------------------------------------------------------------- reports

ReportTable Database::table(const QString& sql, const QVariantList& values) {
    ReportTable result;
    QSqlQuery query = run(sql, values);
    QSqlRecord record = query.record();
    for (int i = 0; i < record.count(); i++) result.headers << record.fieldName(i);
    while (query.next()) {
        QStringList row;
        for (int i = 0; i < record.count(); i++) {
            QVariant value = query.value(i);
            if (value.isNull())
                row << "";                          // an empty number would become 0
            else if (value.typeId() == QMetaType::QDateTime)
                row << value.toDateTime().toString("yyyy-MM-dd HH:mm");
            else if (value.typeId() == QMetaType::QDate)
                row << value.toDate().toString("yyyy-MM-dd");
            else
                row << value.toString();
        }
        result.rows.push_back(row);
    }
    return result;
}

ReportTable Database::dailySales(const QString& from, const QString& to) {
    // QUERY 26
    // Applied:  SELECT from a view (vw_DailySales), with BETWEEN and ORDER BY.
    // Used for: the daily sales report, and the sales of the last 7 days on the Dashboard.
    return table("SELECT SaleDate AS [Date], OrderCount AS [Orders], TotalSales AS [Sales (Rs)], "
                 "CAST(AverageBill AS DECIMAL(10,2)) AS [Average bill (Rs)], "
                 "BiggestBill AS [Biggest bill (Rs)] "
                 "FROM vw_DailySales WHERE SaleDate BETWEEN ? AND ? ORDER BY SaleDate DESC",
                 {from, to});
}

ReportTable Database::popularItems() {
    // QUERY 27
    // Applied:  SELECT from a view (vw_PopularItems), with ORDER BY.
    // Used for: the popular items report, with the best seller first.
    return table("SELECT ItemName AS [Item], CategoryName AS [Category], "
                 "UnitsSold AS [Units sold], Revenue AS [Revenue (Rs)] "
                 "FROM vw_PopularItems ORDER BY UnitsSold DESC, Revenue DESC");
}

ReportTable Database::ordersBetween(const QString& from, const QString& to,
                                    const QString& status) {
    // QUERY 28
    // Applied:  SELECT from a view (vw_OrderSummary), with BETWEEN and LIKE.
    // Used for: the orders report, filtered by date and status. LIKE "%" means any status.
    return table("SELECT OrderID AS [Order], OrderDate AS [Date], CustomerName AS [Customer], "
                 "Status, TotalAmount AS [Total (Rs)], Method AS [Payment], "
                 "PaymentStatus AS [Paid?] "
                 "FROM vw_OrderSummary "
                 "WHERE CAST(OrderDate AS DATE) BETWEEN ? AND ? AND Status LIKE ? "
                 "ORDER BY OrderID DESC",
                 {from, to, status});
}

ReportTable Database::customerSpending() {
    // QUERY 29
    // Applied:  SELECT from a view (vw_CustomerSpending), with ORDER BY.
    // Used for: the customer report: who has spent the most.
    return table("SELECT FullName AS [Customer], Phone, OrderCount AS [Orders], "
                 "TotalSpent AS [Total spent (Rs)], LoyaltyPoints AS [Points] "
                 "FROM vw_CustomerSpending ORDER BY TotalSpent DESC");
}

ReportTable Database::inventoryLog() {
    // QUERY 30
    // Applied:  SELECT TOP with JOIN (InventoryLog + Ingredients).
    // Used for: the stock report: the latest 200 stock changes.
    return table("SELECT TOP 200 l.ChangedAt AS [Date], i.IngredientName AS [Ingredient], "
                 "l.QuantityChange AS [Change], i.Unit, l.Reason, l.OrderID AS [Order] "
                 "FROM InventoryLog l JOIN Ingredients i ON i.IngredientID = l.IngredientID "
                 "ORDER BY l.LogID DESC");
}

double Database::salesToday() {
    // QUERY 31
    // Applied:  SELECT from a view (vw_DailySales), with WHERE.
    // Used for: showing the total sales of today on the Dashboard.
    QSqlQuery query = run("SELECT TotalSales FROM vw_DailySales "
                          "WHERE SaleDate = CAST(SYSDATETIME() AS DATE)");
    return query.next() ? query.value(0).toDouble() : 0;
}
