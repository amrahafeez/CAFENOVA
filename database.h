// The records and the Database class. All SQL is in database.cpp.
#ifndef DATABASE_H
#define DATABASE_H
#include <stdio.h>
#include <string>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <stdexcept>
#include <vector>
#include "ds/SinglyLinkedList.h"
#include "ds/DoublyLinkedList.h"
#include "ds/Queue.h"
#include "ds/PriorityQueue.h"

// ==================== Models ====================

// Plain data types. Each one matches a table (or two) in the database.

struct Category {
    int id = 0;
    std::string name;
};

struct RecipeLine {                 // table MenuItemIngredients
    int ingredientId = 0;
    double quantity = 0;
};

struct MenuItem {
    int id = 0;
    std::string name;
    int categoryId = 0;
    std::string description;
    double price = 0;
    bool available = true;
    int soldCount = 0;              // total units sold, used for "popular"
    SinglyLinkedList<RecipeLine> recipe;
};

struct Customer {
    int id = 0;
    std::string name;
    std::string phone;
    std::string email;
    int points = 0;
    SinglyLinkedList<int> orderIds; // order history, newest first
};

struct Ingredient {                 // tables Ingredients + Inventory
    int id = 0;
    std::string name;
    std::string unit;
    double stock = 0;
    double reorderLevel = 0;

    bool isLow() const { return stock <= reorderLevel; }
};

struct OrderItem {                  // table OrderDetails; also one cart line
    int itemId = 0;
    std::string name;
    std::string size = "Regular";
    std::string note;
    int quantity = 1;
    double unitPrice = 0;

    double lineTotal() const { return unitPrice * quantity; }
};

struct Bill {
    double subtotal = 0;
    double discount = 0;
    int pointsRedeemed = 0;
    int pointsEarned = 0;

    double total() const { return subtotal - discount - pointsRedeemed; }
};

struct Order {                      // tables Orders + Payments
    int id = 0;
    int customerId = 0;             // 0 means walk-in
    std::string customerName = "Walk-in";
    std::string dateTime;           // "2026-12-20 14:30"
    std::string status = "Pending"; // Pending, Preparing, Ready, Completed
    bool priority = false;
    bool paid = false;
    std::string method = "Cash";    // Cash, Card, Online
    Bill bill;
    SinglyLinkedList<OrderItem> items;
};

// ==================== Database ====================

// Thrown when SQL Server refuses something. what() is safe to show to the user.
class DbError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// A query result as plain text, ready to be shown in a table.
struct ReportTable {
    QStringList headers;
    std::vector<QStringList> rows;
};

// All SQL in the program is in this class. Values are always passed with ?
// placeholders and never joined into the SQL text, which prevents SQL injection.
class Database {
public:
    ~Database();

    // Uses Windows authentication, so there is no password to store.
    void connectTo(const QString& server, const QString& databaseName);
    void reconnect();              // same server, used after a lost connection

    // Loading, used once at start-up to fill the trees.
    std::vector<Category> loadCategories();
    std::vector<MenuItem> loadMenu();
    std::vector<Customer> loadCustomers();
    std::vector<Ingredient> loadIngredients();
    std::vector<Order> loadOrders();               // oldest first

    // Saving. Each function that adds a row returns the new ID.
    int addMenuItem(const MenuItem& item);
    void updateMenuItem(const MenuItem& item);
    void deleteMenuItem(int id);

    int addCustomer(const Customer& customer);
    void updateCustomer(const Customer& customer);
    void deleteCustomer(int id);

    int addIngredient(const Ingredient& ingredient);
    void updateReorderLevel(int id, double level);
    void changeStock(int id, double change);
    void deleteIngredient(int id);

    // Saves the order, its items, the payment and the points in ONE
    // transaction, then fills in order.id and order.dateTime.
    void placeOrder(Order& order);
    void updateOrderStatus(int orderId, const std::string& status);
    void markOrderPaid(int orderId);

    // Reports, read from the views.
    ReportTable dailySales(const QString& from, const QString& to);
    ReportTable popularItems();
    ReportTable ordersBetween(const QString& from, const QString& to, const QString& status);
    ReportTable customerSpending();
    ReportTable inventoryLog();
    double salesToday();

private:
    QSqlDatabase db;

    QSqlQuery run(const QString& sql, const QVariantList& values = {});
    ReportTable table(const QString& sql, const QVariantList& values = {});
    void saveRecipe(int itemId, const SinglyLinkedList<RecipeLine>& recipe);
    void begin();
    void commit();
};

#endif
