// Business rules, the cart and CafeSystem (which owns the trees).
#ifndef CAFE_H
#define CAFE_H
#include <stdio.h>
#include <cmath>
#include <string>
#include <vector>
#include "ds/AVLTree.h"
#include "ds/BST.h"
#include "ds/SinglyLinkedList.h"
#include "ds/DoublyLinkedList.h"
#include "ds/Queue.h"
#include "ds/PriorityQueue.h"
#include "database.h"

// ==================== Rules ====================

// The cafe's business rules, kept in one place so they are easy to change.
// Database::placeOrder also uses pointsFor when it saves the points.
namespace Rules {

const double DiscountMinimum = 2000;   // bills of Rs 2000 or more ...
const double DiscountRate = 0.10;      // ... get 10% off
const double RupeesPerPoint = 100;     // 1 point for every Rs 100 paid
                                       // 1 point is worth Rs 1 when redeemed
const double LargeSizeFactor = 1.25;   // a Large costs 25% more

inline double discountFor(double subtotal) {
    return subtotal >= DiscountMinimum ? std::round(subtotal * DiscountRate) : 0;
}

inline int pointsFor(double total) {
    return static_cast<int>(std::floor(total / RupeesPerPoint));
}

// Large prices are rounded to the nearest Rs 10.
inline double priceFor(double regularPrice, bool large) {
    return large ? std::round(regularPrice * LargeSizeFactor / 10) * 10 : regularPrice;
}

}  // namespace Rules

// ==================== Cart ====================

// The shopping cart: a doubly linked list of lines, plus a second list that
// remembers every change so it can be undone (newest change at the end).
class Cart {
public:
    static const int MaxQuantity = 99;

    // Adds an item. The same item with the same size and note is merged into
    // the existing line. Returns false if the line would go over MaxQuantity.
    bool add(const OrderItem& item);
    bool setQuantity(int index, int quantity);   // false if not 1..MaxQuantity
    void removeAt(int index);
    void clear();                                // also forgets the undo history

    bool undo();                                 // false if nothing to undo
    bool canUndo() const { return !history.isEmpty(); }

    const DoublyLinkedList<OrderItem>& lines() const { return items; }
    bool isEmpty() const { return items.isEmpty(); }
    double subtotal() const;

private:
    enum class ActionType { Added, Removed, QuantityChanged };
    struct Action {
        ActionType type;
        int index;              // which line was changed
        OrderItem item;         // Removed: the line that was taken out
        int oldQuantity;        // QuantityChanged: the value before
    };

    DoublyLinkedList<OrderItem> items;
    DoublyLinkedList<Action> history;
};

// ==================== CafeSystem ====================

// The outcome of an action: either ok, or a message that explains the problem.
struct Result {
    bool ok = true;
    std::string message;

    static Result success() { return {}; }
    static Result failure(const std::string& why) { return {false, why}; }
};

enum class MenuSort { ById, PriceLowToHigh, PriceHighToLow, MostPopular };

struct MenuFilter {
    std::string text;               // a name, part of a name, or an item ID
    int categoryId = 0;             // 0 means all categories
    double minPrice = 0;
    double maxPrice = 1e9;
    bool availableOnly = false;
    MenuSort sort = MenuSort::ById;
};

// The heart of the program. SQL Server keeps the data permanently; this class
// keeps a live copy in trees, and every search on screen is answered by them.
//
// Every change follows the same order:
//   1. check the input   2. save it to SQL Server   3. update the trees
// If step 2 fails, step 3 never happens, so the two copies always agree.
class CafeSystem {
public:
    explicit CafeSystem(Database& database) : db(database) {}

    void loadAll();                 // throws DbError

    // Menu
    std::vector<MenuItem*> listMenu(const MenuFilter& filter) const;
    MenuItem* findMenuItem(int id) const { return menu.find(id); }
    const std::vector<Category>& allCategories() const { return categories; }
    std::string categoryName(int id) const;
    int servingsLeft(const MenuItem& item) const;   // limited by the stock
    Result addMenuItem(MenuItem item);
    Result updateMenuItem(const MenuItem& changed);
    Result deleteMenuItem(int id);

    // Customers
    std::vector<Customer*> searchCustomers(const std::string& text) const;
    Customer* findCustomer(int id) const { return customers.find(id); }
    Result addCustomer(Customer customer, int* newId = nullptr);
    Result updateCustomer(const Customer& changed);
    Result deleteCustomer(int id);

    // Inventory
    std::vector<Ingredient*> listIngredients(bool lowOnly = false) const;
    Ingredient* findIngredient(int id) const { return ingredients.find(id); }
    Result addIngredient(Ingredient ingredient);
    Result changeStock(int id, double change);
    Result updateReorderLevel(int id, double level);
    Result deleteIngredient(int id);

    // Orders
    Bill calculateBill(const Cart& cart, int customerId, int pointsToRedeem) const;
    Result checkCart(const Cart& cart) const;
    Result placeOrder(Cart& cart, int customerId, bool priority, int pointsToRedeem,
                      const std::string& method, bool paid, int* newId = nullptr);
    Order* findOrder(int id) const { return orders.find(id); }
    Result markPaid(int orderId);

    // Kitchen
    std::vector<Order*> waitingOrders() const;       // in the order to be cooked
    std::vector<Order*> ordersWithStatus(const std::string& status) const;
    Result startNextOrder();                         // takes the front of the queue
    Result finishCooking(int orderId);               // Preparing -> Ready
    Result completeOrder(int orderId);               // Ready -> Completed

    // Recent activity, newest first
    std::vector<std::string> recentActivity() const;

    // Read-only access for the screens and the tests
    const AVLTree<int, MenuItem>& menuTree() const { return menu; }
    const AVLTree<int, Customer>& customerTree() const { return customers; }
    const AVLTree<int, Ingredient>& ingredientTree() const { return ingredients; }
    const AVLTree<int, Order>& orderTree() const { return orders; }
    int waitingCount() const { return kitchen.size(); }

private:
    Database& db;

    // Main data structures: trees
    AVLTree<int, MenuItem> menu;
    AVLTree<int, Customer> customers;
    AVLTree<int, Ingredient> ingredients;
    AVLTree<int, Order> orders;
    AVLTree<std::string, int> phoneToCustomer;       // phone number -> customer ID

    // Supporting data structures
    std::vector<Category> categories;                // a small fixed list
    PriorityQueue kitchen;                           // waiting orders: 1 = priority, 2 = normal
    SinglyLinkedList<int> inProgress;                // Preparing and Ready orders
    Queue<std::string> activity;                     // the last 12 messages

    void log(const std::string& message);
    Result checkMenuItem(const MenuItem& item) const;
    Result checkCustomer(Customer& customer) const;
    Result moveOrder(int orderId, const std::string& newStatus);
};

// Small helpers shared with the screens.
std::string trimmed(const std::string& text);
std::string money(double amount);                    // 1250 -> "Rs 1,250"
std::string number(double value);                    // 2.50 -> "2.5"

#endif
