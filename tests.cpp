// Tests of the data structures and of the whole system with SQL Server.
#include <stdio.h>
#include <cmath>
#include <cstdlib>
#include <map>
#include <random>
#include <string>
#include <vector>
#include <QThread>
#include <QCoreApplication>
#include <QDate>
#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <memory>
#include "cafe.h"

// ==================== check ====================

// A very small test helper: counts checks and prints the ones that fail.
inline int passed = 0;
inline int failed = 0;

#define CHECK(...)                                                             \
    do {                                                                       \
        if (__VA_ARGS__) {                                                     \
            passed++;                                                          \
        } else {                                                               \
            failed++;                                                          \
            printf("  FAILED line %d: %s\n", __LINE__, #__VA_ARGS__);                 \
        }                                                                      \
    } while (false)

inline int finishTests() {
    printf("%d checks passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}

// ==================== test_structures ====================
// Tests every data structure on its own. No Qt and no database needed.
// std::map appears only here, as a trusted answer to compare our trees against.

using Avl = AVLTree<int, int>;
using Numbers = std::vector<int>;

// Returns the real height, or -1 if any node breaks the AVL rules.
int verify(const Avl::node* n) {
    if (n == nullptr) return 0;
    int l = verify(n->lchild), r = verify(n->rchild);
    if (l < 0 || r < 0 || std::abs(l - r) > 1) return -1;
    int height = 1 + (l > r ? l : r);
    return height == n->height ? height : -1;
}

Numbers listOf(const Avl& tree) {
    std::vector<int*> pointers;
    tree.inorder(pointers);
    Numbers out;
    for (int* p : pointers) out.push_back(*p);
    return out;
}

Numbers listOf(const BST<int, int>& tree) {
    Numbers out;
    tree.inorder(out);
    return out;
}

// Inserting three values in any of these orders must leave 20 at the root.
void checkRotation(int a, int b, int c) {
    Avl t;
    t.insert(a, a);
    t.insert(b, b);
    t.insert(c, c);
    CHECK(t.getRoot()->key == 20);
    CHECK(t.height() == 2);
}

void testAvlRotations() {
    checkRotation(30, 20, 10);      // Left Left
    checkRotation(10, 20, 30);      // Right Right
    checkRotation(30, 10, 20);      // Left Right
    checkRotation(10, 30, 20);      // Right Left
}

void testAvlBasics() {
    Avl t;
    CHECK(t.find(1) == nullptr);
    CHECK(!t.del(1));
    CHECK(t.insert(1, 100));
    CHECK(!t.insert(1, 200));                         // duplicate is refused
    CHECK(*t.find(1) == 100);
    CHECK(t.del(1));
    CHECK(t.isEmpty() && t.height() == 0);

    for (int i = 1; i <= 1000; i++) t.insert(i, i);   // sorted input
    CHECK(t.height() == 10);
    CHECK(verify(t.getRoot()) == 10);

    // Removing a node with two children keeps the other values correct.
    int rootKey = t.getRoot()->key;
    CHECK(t.del(rootKey));
    CHECK(!t.find(rootKey));
    CHECK(*t.find(777) == 777);
    CHECK(verify(t.getRoot()) >= 0);
}

void testAvlAgainstMap() {
    std::mt19937 random(7);
    Avl t;
    std::map<int, int> expected;
    bool same = true, balanced = true;
    for (int step = 0; step < 20000; step++) {
        int key = static_cast<int>(random() % 500);
        if (random() % 2)
            same &= t.insert(key, step) == expected.emplace(key, step).second;
        else
            same &= t.del(key) == (expected.erase(key) == 1);
        if (step % 20 == 0) balanced &= verify(t.getRoot()) >= 0;
    }
    Numbers values;
    for (auto& pair : expected) values.push_back(pair.second);
    CHECK(same);
    CHECK(balanced);
    CHECK(t.size() == static_cast<int>(expected.size()));
    CHECK(listOf(t) == values);
}

void testBst() {
    BST<int, int> t;
    for (int k : {50, 30, 70, 20, 40, 60, 80, 50}) t.insert(k, k);
    CHECK(listOf(t) == Numbers{20, 30, 40, 50, 50, 60, 70, 80});

    Numbers backward;
    t.reverseInorder(backward);
    CHECK(backward == Numbers{80, 70, 60, 50, 50, 40, 30, 20});

    Numbers found;
    t.range(35, 60, found);
    CHECK(found == Numbers{40, 50, 50, 60});
    found.clear();
    t.range(50, 50, found);
    CHECK(found.size() == 2);

    CHECK(t.del(50));                              // root with two children
    CHECK(t.del(20));                              // leaf
    CHECK(t.del(30));                              // one child
    CHECK(!t.del(999));
    CHECK(listOf(t) == Numbers{40, 50, 60, 70, 80});
    CHECK(t.find(60) && !t.find(30));

    std::mt19937 random(3);
    BST<int, int> r;
    std::multimap<int, int> expected;
    bool same = true;
    for (int i = 0; i < 5000; i++) {
        int key = static_cast<int>(random() % 200);
        if (random() % 2) {
            r.insert(key, key);
            expected.emplace(key, key);
        } else {
            auto it = expected.find(key);
            same &= r.del(key) == (it != expected.end());
            if (it != expected.end()) expected.erase(it);
        }
    }
    Numbers values;
    for (auto& pair : expected) values.push_back(pair.first);
    CHECK(same);
    CHECK(listOf(r) == values);

    BST<int, int> chain;
    for (int i = 1; i <= 1000; i++) chain.insert(i, i);
    CHECK(chain.height() == 1000);                    // the weakness AVL fixes
}

void testSinglyList() {
    SinglyLinkedList<int> s;
    s.addatend(2);
    s.addatend(3);
    s.addatbeg(1);
    s.removeAt(2);                                    // removes the last one
    s.addatend(4);
    s.removeAt(99);                                   // a bad position does nothing
    SinglyLinkedList<int> copy = s;
    s.clear();
    Numbers out;
    for (auto* node = copy.getStart(); node != nullptr; node = node->link) out.push_back(node->info);
    CHECK(out == Numbers{1, 2, 4});
    CHECK(s.isEmpty() && copy.size() == 3);
}

void testDoublyList() {
    DoublyLinkedList<int> d;
    d.addatend(1);
    d.addatend(3);
    d.insertAt(1, 2);
    d.insertAt(0, 0);
    CHECK(d.size() == 4 && d.at(0) == 0 && d.at(2) == 2 && d.at(3) == 3);
    CHECK(d.removeAt(0) == 0);
    CHECK(d.removeAt(2) == 3);
    CHECK(d.size() == 2 && d.at(0) == 1 && d.at(1) == 2);
}

void testQueue() {
    Queue<int> q;
    q.del();                                          // empty: does nothing
    CHECK(q.isEmpty());
    q.insert(1);
    q.insert(2);
    CHECK(q.size() == 2 && q.getFront()->info == 1);  // first in, first out
    q.del();
    CHECK(q.getFront()->info == 2);
    q.del();
    q.insert(4);                                      // works again after emptying
    CHECK(q.getFront()->info == 4 && q.size() == 1);

    PriorityQueue p;
    p.insert(10, 2);
    p.insert(11, 1);                                  // priority goes to the front
    p.insert(12, 2);
    p.insert(13, 1);
    Numbers out;
    for (auto* ptr = p.getFront(); ptr != NULL; ptr = ptr->link) out.push_back(ptr->info);
    CHECK(out == Numbers{11, 13, 10, 12});
    p.del();
    CHECK(p.getFront()->info == 13 && p.size() == 3);
}

// Puts 1000 records into both trees in sorted order and searches for each one once.
void testSpeed() {
    const int records = 1000;
    AVLTree<int, int> avl;
    BST<int, int> bst;
    for (int i = 1; i <= records; i++) {
        avl.insert(i, i);
        bst.insert(i, i);
    }
    double avlTotal = 0, bstTotal = 0;
    bool allFound = true;
    for (int i = 1; i <= records; i++) {
        allFound &= avl.find(i) != nullptr && bst.find(i) != nullptr;
        avlTotal += avl.lastComparisons();
        bstTotal += bst.lastComparisons();
    }
    CHECK(allFound);
    CHECK(avl.height() == 10);
    CHECK(bst.height() == records);
    CHECK(std::abs(avlTotal / records - 9.0) < 0.1);
    CHECK(bstTotal / records == 500.5);
    printf("  %d sorted records, average comparisons: AVL tree %.3f, plain BST %.1f\n",
           records, avlTotal / records, bstTotal / records);
}

void testStructures() {
    testAvlRotations();
    testAvlBasics();
    testAvlAgainstMap();
    testBst();
    testSpeed();
    testSinglyList();
    testDoublyList();
    testQueue();
}

// ==================== test_system ====================
// Tests the whole system (trees + business rules + SQL Server) together.
//
// It runs on a separate database called CAFENOVA_TEST, which it deletes and
// builds again from the scripts in /database. The real data is never touched.
//
// Usage: test_system <server> <database scripts folder>

static const QString TestDb = "CAFENOVA_TEST";
static QSqlDatabase admin;      // a second connection, to check the tables directly

// Runs one .sql file against the test database, one GO batch at a time.
bool runScript(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        printf("Cannot open %s\n", qPrintable(path));
        return false;
    }
    QString sql = QString::fromUtf8(file.readAll());
    sql.replace("CAFENOVA", TestDb);
    static const QRegularExpression go("^GO\\s*$", QRegularExpression::MultilineOption);
    for (const QString& batch : sql.split(go, Qt::SkipEmptyParts)) {
        if (batch.trimmed().isEmpty()) continue;
        QSqlQuery query(admin);
        bool ok = query.exec(batch);
        while (ok && query.nextResult()) {}         // run every statement to the end
        if (query.lastError().isValid()) {
            printf("%s: %s\n", qPrintable(path), qPrintable(query.lastError().text()));
            return false;
        }
    }
    return true;
}

// Deletes the test database (never the real one).
void dropTestDatabase() {
    QSqlQuery query(admin);
    query.exec("USE master");
    query.exec("IF DB_ID('CAFENOVA_TEST') IS NOT NULL BEGIN "
               "ALTER DATABASE CAFENOVA_TEST SET SINGLE_USER WITH ROLLBACK IMMEDIATE; "
               "DROP DATABASE CAFENOVA_TEST; END");
}

double scalar(const QString& sql) {
    QSqlQuery query(admin);
    if (!query.exec(sql) || !query.next()) {
        printf("  query failed: %s\n", qPrintable(sql));
        return -999999;
    }
    return query.value(0).toDouble();
}

OrderItem lineFor(CafeSystem& cafe, const std::string& name, int quantity, bool large = false) {
    MenuFilter filter;
    filter.text = name;
    OrderItem line;
    for (MenuItem* item : cafe.listMenu(filter)) {
        if (item->name != name) continue;
        line.itemId = item->id;
        line.name = item->name;
        line.unitPrice = Rules::priceFor(item->price, large);
    }
    line.size = large ? "Large" : "Regular";
    line.quantity = quantity;
    return line;
}

// The trees in memory must hold exactly what the database holds.
void checkTreesMatchDatabase(CafeSystem& cafe, Database& db) {
    CafeSystem fresh(db);
    fresh.loadAll();
    bool same = true;
    std::vector<Ingredient*> ingredients;
    cafe.ingredientTree().inorder(ingredients);
    for (Ingredient* x : ingredients) {
        Ingredient* y = fresh.findIngredient(x->id);
        same &= y && std::abs(x->stock - y->stock) < 0.001 && x->reorderLevel == y->reorderLevel;
    }
    CHECK(same);
    std::vector<Customer*> customers;
    cafe.customerTree().inorder(customers);
    for (Customer* x : customers) {
        Customer* y = fresh.findCustomer(x->id);
        same &= y && x->points == y->points && x->name == y->name && x->phone == y->phone &&
                x->orderIds.size() == y->orderIds.size();
    }
    CHECK(same);
    std::vector<MenuItem*> items;
    cafe.menuTree().inorder(items);
    for (MenuItem* x : items) {
        MenuItem* y = fresh.findMenuItem(x->id);
        same &= y && x->soldCount == y->soldCount && x->price == y->price && x->name == y->name &&
                x->available == y->available && x->recipe.size() == y->recipe.size();
    }
    CHECK(same);
    std::vector<Order*> orders;
    cafe.orderTree().inorder(orders);
    for (Order* x : orders) {
        Order* y = fresh.findOrder(x->id);
        same &= y && x->status == y->status && x->paid == y->paid && x->dateTime == y->dateTime &&
                x->customerName == y->customerName && x->bill.total() == y->bill.total() &&
                x->bill.pointsEarned == y->bill.pointsEarned && x->items.size() == y->items.size();
        std::string names, freshNames;
        for (auto* node = x->items.getStart(); node != nullptr; node = node->link)
            names += node->info.name + ";";
        if (y)
            for (auto* node = y->items.getStart(); node != nullptr; node = node->link)
                freshNames += node->info.name + ";";
        same &= names == freshNames;
    }
    CHECK(same);
    CHECK(cafe.menuTree().size() == fresh.menuTree().size());
    CHECK(cafe.customerTree().size() == fresh.customerTree().size());
    CHECK(cafe.ingredientTree().size() == fresh.ingredientTree().size());
    CHECK(cafe.orderTree().size() == fresh.orderTree().size());
    CHECK(cafe.waitingCount() == fresh.waitingCount());
}

void testHelpers() {
    CHECK(money(1250) == "Rs 1,250");
    CHECK(money(999) == "Rs 999");
    CHECK(money(1234567.5) == "Rs 1,234,567.5");
    CHECK(money(0) == "Rs 0");
    CHECK(money(-1250) == "-Rs 1,250");
    CHECK(number(100) == "100");
    CHECK(Rules::discountFor(1999) == 0);
    CHECK(Rules::discountFor(2000) == 200);
    CHECK(Rules::pointsFor(99) == 0 && Rules::pointsFor(100) == 1);
    CHECK(Rules::priceFor(450, true) == 560);
}

void testCart() {
    Cart cart;
    OrderItem tea;
    tea.itemId = 1;
    tea.unitPrice = 100;
    OrderItem cake = tea;
    cake.itemId = 2;
    cake.unitPrice = 300;

    CHECK(!cart.undo());
    CHECK(cart.add(tea));
    CHECK(cart.add(cake));
    CHECK(cart.add(tea));                              // merged with line 0
    CHECK(cart.lines().size() == 2 && cart.lines().at(0).quantity == 2);
    CHECK(cart.subtotal() == 500);
    CHECK(!cart.setQuantity(0, 0));
    CHECK(!cart.setQuantity(0, 100));
    CHECK(cart.setQuantity(0, 5));
    cart.removeAt(0);
    CHECK(cart.lines().size() == 1 && cart.subtotal() == 300);

    CHECK(cart.undo());                                // the removed line returns
    CHECK(cart.lines().at(0).itemId == 1 && cart.lines().at(0).quantity == 5);
    CHECK(cart.undo());
    CHECK(cart.lines().at(0).quantity == 2);
    CHECK(cart.undo());
    CHECK(cart.lines().at(0).quantity == 1);
    CHECK(cart.undo());
    CHECK(cart.lines().size() == 1);
    CHECK(cart.undo());
    CHECK(cart.isEmpty() && !cart.canUndo());

    OrderItem largeTea = tea;
    largeTea.size = "Large";
    cart.add(tea);
    cart.add(largeTea);                                // other size, other line
    CHECK(cart.lines().size() == 2);
}

void testMenu(CafeSystem& cafe) {
    MenuFilter f;
    CHECK(cafe.listMenu(f).size() == 24);
    f.text = "cap";
    CHECK(cafe.listMenu(f).size() == 2);
    f.text = "2";
    CHECK(cafe.listMenu(f).size() == 1 && cafe.listMenu(f)[0]->name == "Cappuccino");
    f.text = "99999999999999";                         // must not crash
    CHECK(cafe.listMenu(f).empty());
    f.text = "'; DROP TABLE Orders; --";
    CHECK(cafe.listMenu(f).empty());

    f = MenuFilter();
    f.sort = MenuSort::PriceLowToHigh;
    auto list = cafe.listMenu(f);
    bool sorted = list.size() == 24;
    for (size_t i = 1; i < list.size(); i++) sorted &= list[i - 1]->price <= list[i]->price;
    CHECK(sorted);
    f.sort = MenuSort::PriceHighToLow;
    list = cafe.listMenu(f);
    for (size_t i = 1; i < list.size(); i++) sorted &= list[i - 1]->price >= list[i]->price;
    CHECK(sorted);
    f.sort = MenuSort::MostPopular;
    list = cafe.listMenu(f);
    for (size_t i = 1; i < list.size(); i++) sorted &= list[i - 1]->soldCount >= list[i]->soldCount;
    CHECK(sorted && list.size() == 24);
    f.minPrice = 300;
    f.maxPrice = 500;
    size_t inRange = cafe.listMenu(f).size();
    f.sort = MenuSort::PriceLowToHigh;
    CHECK(cafe.listMenu(f).size() == inRange);
    CHECK(inRange == scalar("SELECT COUNT(*) FROM MenuItems WHERE Price BETWEEN 300 AND 500"));

    MenuItem item;
    item.name = "  Test Latte ";
    item.categoryId = 1;
    item.price = 333;
    item.recipe.addatend({1, 18});
    CHECK(cafe.addMenuItem(item).ok);
    CHECK(!cafe.addMenuItem(item).ok);                 // same name again
    item.name = "cafe LATTE";
    CHECK(!cafe.addMenuItem(item).ok);                 // differs only in capitals
    item.name = "Free Coffee";
    item.price = 0;
    CHECK(!cafe.addMenuItem(item).ok);
    item.price = 10;
    item.name = " ";
    CHECK(!cafe.addMenuItem(item).ok);

    f = MenuFilter();
    f.text = "test lat";
    list = cafe.listMenu(f);
    CHECK(list.size() == 1 && list[0]->name == "Test Latte");
    MenuItem edited = *list[0];
    edited.name = "O'Brien Coffee";                    // a quote must be safe in SQL
    edited.price = 444;
    edited.recipe.clear();
    CHECK(cafe.updateMenuItem(edited).ok);
    CHECK(cafe.listMenu(f).empty());
    CHECK(scalar("SELECT Price FROM MenuItems WHERE ItemName = 'O''Brien Coffee'") == 444);
    CHECK(cafe.deleteMenuItem(edited.id).ok);
    CHECK(!cafe.findMenuItem(edited.id));
    CHECK(!cafe.deleteMenuItem(2).ok);                 // it is on past orders
}

void testCustomers(CafeSystem& cafe) {
    CHECK(cafe.searchCustomers("").size() == 12);
    CHECK(cafe.searchCustomers("ayesha").size() == 2);
    CHECK(cafe.searchCustomers("khan").size() == 1);
    CHECK(cafe.searchCustomers("03001000003").size() == 1);
    CHECK(cafe.searchCustomers("3").size() == 1);
    CHECK(cafe.searchCustomers("nobody").empty());

    Customer c;
    c.name = "Test Person";
    c.phone = "03119999999";
    int id = 0;
    CHECK(cafe.addCustomer(c, &id).ok && id > 0);
    CHECK(!cafe.addCustomer(c).ok);                    // the phone is taken
    for (const char* bad : {"", "0300", "04001234567", "0300123456x", "030012345678"}) {
        c.phone = bad;
        CHECK(!cafe.addCustomer(c).ok);
    }
    c.phone = "03118888888";
    c.email = "not-an-email";
    CHECK(!cafe.addCustomer(c).ok);
    c.email = "";
    c.name = "";
    CHECK(!cafe.addCustomer(c).ok);

    Customer edited = *cafe.findCustomer(id);
    edited.name = "Renamed Person";
    edited.phone = "03117777777";
    CHECK(cafe.updateCustomer(edited).ok);
    CHECK(cafe.searchCustomers("test").empty());
    CHECK(cafe.searchCustomers("03119999999").empty());
    CHECK(cafe.searchCustomers("03117777777").size() == 1);
    edited.phone = "03001000001";
    CHECK(!cafe.updateCustomer(edited).ok);
    CHECK(cafe.deleteCustomer(id).ok);
    CHECK(cafe.searchCustomers("renamed").empty());
    CHECK(!cafe.deleteCustomer(1).ok);                 // has past orders
}

void testInventory(CafeSystem& cafe) {
    CHECK(cafe.listIngredients(true).size() == 2);
    CHECK(scalar("SELECT COUNT(*) FROM vw_LowStock") == 2);
    Ingredient* mint = cafe.findIngredient(19);
    CHECK(mint->stock == 120);
    CHECK(cafe.changeStock(19, 500).ok && mint->stock == 620 && !mint->isLow());
    CHECK(cafe.changeStock(19, -20.5).ok && mint->stock == 599.5);
    CHECK(!cafe.changeStock(19, -10000).ok && mint->stock == 599.5);
    CHECK(!cafe.changeStock(19, 0).ok);
    CHECK(scalar("SELECT StockQuantity FROM Inventory WHERE IngredientID = 19") == 599.5);
    CHECK(cafe.updateReorderLevel(19, 250).ok && mint->reorderLevel == 250);
    CHECK(!cafe.deleteIngredient(19).ok);              // used in a recipe

    Ingredient x;
    x.name = "Oat Milk";
    x.unit = "ml";
    x.stock = 100;
    CHECK(cafe.addIngredient(x).ok);
    CHECK(!cafe.addIngredient(x).ok);
    CHECK(cafe.deleteIngredient(cafe.listIngredients().back()->id).ok);
}

void testOrders(CafeSystem& cafe) {
    Cart cart;
    int id = 0;
    CHECK(!cafe.placeOrder(cart, 0, false, 0, "Cash", true).ok);       // empty cart

    // A large order with discount, points and shared ingredients.
    Customer* customer = cafe.findCustomer(1);
    int pointsBefore = customer->points;
    double milkBefore = cafe.findIngredient(2)->stock;
    int soldBefore = cafe.findMenuItem(2)->soldCount;
    cart.add(lineFor(cafe, "Cappuccino", 4));                          // 4 x 450
    cart.add(lineFor(cafe, "Cafe Latte", 1, true));                    // 1 x 600
    Bill bill = cafe.calculateBill(cart, 1, 5);
    CHECK(bill.subtotal == 2400 && bill.discount == 240);
    CHECK(bill.pointsRedeemed == 5 && bill.total() == 2155 && bill.pointsEarned == 21);
    CHECK(cafe.calculateBill(cart, 1, 999999).pointsRedeemed == std::min(pointsBefore, 2160));
    CHECK(cafe.calculateBill(cart, 1, -50).pointsRedeemed == 0);
    CHECK(cafe.calculateBill(cart, 0, 50).pointsRedeemed == 0);        // walk-in

    CHECK(cafe.placeOrder(cart, 1, false, 5, "Card", true, &id).ok);
    CHECK(cart.isEmpty());
    CHECK(customer->points == pointsBefore - 5 + 21);
    CHECK(cafe.findIngredient(2)->stock == milkBefore - 4 * 150 - 220);
    CHECK(cafe.findMenuItem(2)->soldCount == soldBefore + 4);
    QString where = QString(" WHERE OrderID = %1").arg(id);
    CHECK(scalar("SELECT TotalAmount FROM Orders" + where) == 2155);
    CHECK(scalar("SELECT Amount FROM Payments" + where) == 2155);
    CHECK(scalar("SELECT SUM(Points) FROM LoyaltyTransactions" + where) == 16);
    CHECK(scalar("SELECT COUNT(*) FROM InventoryLog" + where) > 0);

    // Stock rules.
    int caramelItem = lineFor(cafe, "Caramel Macchiato", 1).itemId;
    CHECK(cafe.servingsLeft(*cafe.findMenuItem(caramelItem)) == 0);
    cart.add(lineFor(cafe, "Caramel Macchiato", 1));
    Result refused = cafe.placeOrder(cart, 0, false, 0, "Cash", true);
    CHECK(!refused.ok && refused.message.find("Caramel Syrup") != std::string::npos);
    cart.clear();

    // Someone else changes the stock directly in SQL Server. Our trees do not
    // know yet, so Database::placeOrder must refuse, and nothing may be half saved.
    double orders = scalar("SELECT COUNT(*) FROM Orders");
    double details = scalar("SELECT COUNT(*) FROM OrderDetails");
    double beans = cafe.findIngredient(1)->stock;
    double treeOrders = cafe.orderTree().size();
    double teaBefore = scalar("SELECT StockQuantity FROM Inventory WHERE IngredientID = 5");
    QSqlQuery(admin).exec("UPDATE Inventory SET StockQuantity = 1 WHERE IngredientID = 1");
    cart.add(lineFor(cafe, "Green Tea", 1));
    cart.add(lineFor(cafe, "Espresso", 1));
    refused = cafe.placeOrder(cart, 0, false, 0, "Cash", true);
    CHECK(!refused.ok && refused.message.find("Not enough ingredients") != std::string::npos);
    CHECK(scalar("SELECT COUNT(*) FROM Orders") == orders);
    CHECK(scalar("SELECT COUNT(*) FROM OrderDetails") == details);
    CHECK(scalar("SELECT StockQuantity FROM Inventory WHERE IngredientID = 5") == teaBefore);
    CHECK(cafe.orderTree().size() == treeOrders && cafe.findIngredient(1)->stock == beans);
    CHECK(cart.lines().size() == 2);                                   // the cart is kept
    QSqlQuery(admin).exec(QString("UPDATE Inventory SET StockQuantity = %1 WHERE IngredientID = 1")
                              .arg(beans));
    // Works again, even if an item in the cart was renamed in the meantime. The
    // last checkTreesMatchDatabase compares the item names in old and new orders.
    MenuItem espresso = *cafe.findMenuItem(1);
    espresso.name = "Single Espresso";
    CHECK(cafe.updateMenuItem(espresso).ok &&
          cafe.placeOrder(cart, 0, false, 0, "Cash", true).ok);

    // An unavailable item cannot be ordered.
    MenuItem brownie = *cafe.findMenuItem(lineFor(cafe, "Brownie", 1).itemId);
    brownie.available = false;
    CHECK(cafe.updateMenuItem(brownie).ok);
    cart.add(lineFor(cafe, "Brownie", 1));
    CHECK(!cafe.placeOrder(cart, 0, false, 0, "Cash", true).ok);
    cart.clear();
    brownie.available = true;
    CHECK(cafe.updateMenuItem(brownie).ok);
}

void testKitchen(CafeSystem& cafe) {
    Cart cart;
    int normalId = 0, urgentId = 0;
    cart.add(lineFor(cafe, "Green Tea", 1));
    CHECK(cafe.placeOrder(cart, 0, false, 0, "Cash", false, &normalId).ok);
    cart.add(lineFor(cafe, "Green Tea", 1));
    CHECK(cafe.placeOrder(cart, 0, true, 0, "Cash", true, &urgentId).ok);

    // Priority orders first, then the oldest first.
    auto waiting = cafe.waitingOrders();
    bool ordered = waiting.size() > 3;
    for (size_t i = 1; i < waiting.size(); i++) {
        Order *a = waiting[i - 1], *b = waiting[i];
        ordered &= a->priority == b->priority ? a->id < b->id : a->priority;
    }
    CHECK(ordered);
    CHECK(waiting.back()->id == normalId);

    while (cafe.waitingCount() > 0) {
        int expected = cafe.waitingOrders()[0]->id;
        CHECK(cafe.startNextOrder().ok);
        CHECK(cafe.findOrder(expected)->status == "Preparing");
    }
    CHECK(!cafe.startNextOrder().ok);                                  // none left

    CHECK(!cafe.completeOrder(normalId).ok);                           // skips a step
    CHECK(cafe.finishCooking(normalId).ok);
    CHECK(!cafe.finishCooking(normalId).ok);                           // already done
    Result unpaid = cafe.completeOrder(normalId);
    CHECK(!unpaid.ok && unpaid.message.find("paid") != std::string::npos);
    CHECK(cafe.findOrder(normalId)->status == "Ready");
    CHECK(cafe.markPaid(normalId).ok);
    CHECK(!cafe.markPaid(normalId).ok);
    CHECK(cafe.completeOrder(normalId).ok);
    CHECK(cafe.ordersWithStatus("Ready").size() == 1);                 // from the sample data
    CHECK(!cafe.completeOrder(999999).ok);
}

void testReports(CafeSystem& cafe, Database& db) {
    QString today = QDate::currentDate().toString("yyyy-MM-dd");
    QString early = QDate::currentDate().addDays(-30).toString("yyyy-MM-dd");
    CHECK(db.dailySales(early, today).rows.size() >= 14);
    CHECK(db.dailySales(today, early).rows.empty());
    CHECK(db.ordersBetween(early, today, "%").rows.size() ==
          static_cast<size_t>(cafe.orderTree().size()));
    CHECK(db.ordersBetween(early, today, "Completed").rows.size() ==
          scalar("SELECT COUNT(*) FROM Orders WHERE Status = 'Completed'"));
    CHECK(db.customerSpending().rows.size() == 12);
    CHECK(!db.inventoryLog().rows.empty());
    for (const QStringList& row : db.inventoryLog().rows)      // only sales have an order
        if (row[4] != "Order") CHECK(row[5].isEmpty());
    CHECK(db.salesToday() > 0);

    // The BST and the SQL view must agree on the best seller's units.
    MenuFilter f;
    f.sort = MenuSort::MostPopular;
    CHECK(db.popularItems().rows[0][2].toInt() == cafe.listMenu(f)[0]->soldCount);

    // Data integrity of the whole database.
    CHECK(scalar("SELECT COUNT(*) FROM (SELECT c.CustomerID FROM Customers c "
                 "LEFT JOIN LoyaltyTransactions t ON t.CustomerID = c.CustomerID "
                 "GROUP BY c.CustomerID, c.LoyaltyPoints "
                 "HAVING c.LoyaltyPoints <> COALESCE(SUM(t.Points), 0)) x") == 0);
    CHECK(scalar("SELECT COUNT(*) FROM Orders o JOIN Payments p ON p.OrderID = o.OrderID "
                 "WHERE p.Amount <> o.TotalAmount") == 0);
    CHECK(scalar("SELECT COUNT(*) FROM Orders o WHERE o.Subtotal <> "
                 "(SELECT SUM(LineTotal) FROM OrderDetails d WHERE d.OrderID = o.OrderID)") == 0);
}

void adminRun(const QString& sql) {
    QSqlQuery query(admin);
    CHECK(query.exec(sql));
}

void testLostConnection(CafeSystem& cafe, Database& db) {
    Cart cart;
    cart.add(lineFor(cafe, "Green Tea", 1));

    // A short break: the sessions are cut, and the ODBC driver reconnects.
    const QString sessions = "FROM sys.dm_exec_sessions WHERE session_id <> @@SPID "
                             "AND database_id = DB_ID('CAFENOVA_TEST')";
    CHECK(scalar("SELECT COUNT(*) " + sessions) == 1);
    adminRun("DECLARE @sql NVARCHAR(MAX) = ''; SELECT @sql += 'KILL ' + "
             "CAST(session_id AS VARCHAR) + ';' " + sessions + "; EXEC (@sql)");
    for (int i = 0; i < 50 && scalar("SELECT COUNT(*) " + sessions) > 0; i++)
        QThread::msleep(100);                          // KILL needs a moment to finish
    CHECK(scalar("SELECT COUNT(*) " + sessions) == 0);
    CHECK(cafe.placeOrder(cart, 0, false, 0, "Cash", true).ok);

    // A real outage: the database goes offline.
    cart.add(lineFor(cafe, "Green Tea", 1));
    int orders = cafe.orderTree().size();
    double tea = cafe.findIngredient(5)->stock;
    adminRun("USE master");
    adminRun("ALTER DATABASE CAFENOVA_TEST SET OFFLINE WITH ROLLBACK IMMEDIATE");
    Result result = cafe.placeOrder(cart, 0, false, 0, "Cash", true);
    CHECK(!result.ok && !result.message.empty());
    printf("  message shown during an outage: %s\n", result.message.c_str());
    CHECK(cafe.orderTree().size() == orders && cafe.findIngredient(5)->stock == tea);
    CHECK(cart.lines().size() == 1);                   // nothing typed is lost
    bool failedCleanly = false;
    try { db.reconnect(); cafe.loadAll(); } catch (const DbError&) { failedCleanly = true; }
    CHECK(failedCleanly && cafe.orderTree().size() == orders);

    adminRun("ALTER DATABASE CAFENOVA_TEST SET ONLINE");
    adminRun("USE CAFENOVA_TEST");
    db.reconnect();
    CHECK(cafe.placeOrder(cart, 0, false, 0, "Cash", true).ok);
}

int main(int argc, char* argv[]) {
    QCoreApplication app(argc, argv);
    QString server = argc > 1 ? argv[1] : "localhost";
    QString folder = argc > 2 ? argv[2] : ".";

    testStructures();
    testHelpers();
    testCart();

    {
        admin = QSqlDatabase::addDatabase("QODBC", "admin");
        admin.setDatabaseName("DRIVER={ODBC Driver 18 for SQL Server};SERVER=" + server +
                              ";DATABASE=master;Trusted_Connection=yes;TrustServerCertificate=yes;");
        if (!admin.open()) {
            printf("No connection: %s\n", qPrintable(admin.lastError().text()));
            return 1;
        }
        QDir dir(folder);
        dropTestDatabase();
        for (const char* name : {"database.sql", "queries.sql"})
            if (!runScript(dir.filePath(name))) return 1;

        try {
            Database db;
            db.connectTo(server, TestDb);
            CafeSystem cafe(db);
            cafe.loadAll();
            CHECK(cafe.menuTree().size() == 24 && cafe.orderTree().size() == 64);
            CHECK(cafe.waitingCount() == 3);
            checkTreesMatchDatabase(cafe, db);
            testMenu(cafe);
            testCustomers(cafe);
            testInventory(cafe);
            testOrders(cafe);
            testKitchen(cafe);
            testReports(cafe, db);
            testLostConnection(cafe, db);
            checkTreesMatchDatabase(cafe, db);
            CHECK(cafe.recentActivity().size() == 12);
        } catch (const DbError& e) {
            printf("Database error: %s\n", e.what());
            failed++;
        }
        dropTestDatabase();
        admin.close();
        admin = QSqlDatabase();
    }
    QSqlDatabase::removeDatabase("admin");
    return finishTests();
}
