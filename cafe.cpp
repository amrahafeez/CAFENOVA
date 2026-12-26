// The work of the cafe: cart, menu, customers, stock, orders, kitchen.
#include <algorithm>
#include <cmath>
#include <stdio.h>
#include "cafe.h"

// ==================== Cart ====================

bool Cart::add(const OrderItem& item) {
    for (int i = 0; i < items.size(); i++) {
        const OrderItem& line = items.at(i);
        if (line.itemId == item.itemId && line.size == item.size && line.note == item.note) {
            return setQuantity(i, line.quantity + item.quantity);
        }
    }
    if (item.quantity < 1 || item.quantity > MaxQuantity) return false;
    items.addatend(item);

    Action action;                          // remember it, for Undo
    action.type = ActionType::Added;
    action.index = items.size() - 1;
    action.oldQuantity = 0;
    history.addatend(action);
    return true;
}

bool Cart::setQuantity(int index, int quantity) {
    if (quantity < 1 || quantity > MaxQuantity) return false;
    OrderItem& line = items.at(index);
    if (line.quantity == quantity) return true;      // nothing changed

    Action action;                          // remember the old value, for Undo
    action.type = ActionType::QuantityChanged;
    action.index = index;
    action.oldQuantity = line.quantity;
    history.addatend(action);

    line.quantity = quantity;
    return true;
}

void Cart::removeAt(int index) {
    Action action;                          // remember the line, for Undo
    action.type = ActionType::Removed;
    action.index = index;
    action.item = items.removeAt(index);
    action.oldQuantity = 0;
    history.addatend(action);
}

void Cart::clear() {
    items.clear();
    history.clear();
}

// Does the opposite of the most recent change.
bool Cart::undo() {
    if (history.isEmpty()) return false;
    Action last = history.removeAt(history.size() - 1);    // the newest change
    if (last.type == ActionType::Added) {
        items.removeAt(last.index);
    } else if (last.type == ActionType::Removed) {
        items.insertAt(last.index, last.item);
    } else {
        items.at(last.index).quantity = last.oldQuantity;
    }
    return true;
}

double Cart::subtotal() const {
    double sum = 0;
    for (int i = 0; i < items.size(); i++) sum += items.at(i).lineTotal();
    return sum;
}

// ==================== CafeSystem ====================

// ---------------------------------------------------------------- helpers

std::string trimmed(const std::string& text) {
    size_t first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

std::string number(double value) {
    char buffer[40];
    snprintf(buffer, sizeof buffer, "%.2f", value);
    std::string text = buffer;
    while (text.back() == '0') text.pop_back();      // 2.50 -> 2.5, 3.00 -> 3.
    if (text.back() == '.') text.pop_back();
    if (text == "-0") return "0";
    return text;
}

std::string money(double amount) {
    std::string text = number(std::fabs(amount));
    size_t dot = text.find('.');
    if (dot == std::string::npos) dot = text.size();     // no decimal point
    int digits = static_cast<int>(dot);
    for (int i = digits - 3; i > 0; i -= 3) {
        text.insert(i, ",");                             // 1250 -> 1,250
    }
    if (amount < 0) return "-Rs " + text;
    return "Rs " + text;
}

// True if the text is made of digits only and is short enough to be an ID.
static bool isId(const std::string& text) {
    if (text.empty() || text.size() > 9) return false;
    for (char c : text) {
        if (c < '0' || c > '9') return false;
    }
    return true;
}

// Keeps only small letters, digits and single spaces, so that names can be
// compared: "Club  SANDWICH!" becomes "club sandwich".
static std::string simpleName(const std::string& name) {
    std::string result;
    for (char c : name) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        bool keep = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
        if (keep) result += c;
        else if (!result.empty() && result.back() != ' ') result += ' ';
    }
    if (!result.empty() && result.back() == ' ') result.pop_back();
    return result;
}

// True if some word of the name starts with the typed text.
// A space is put in front of both, so only the start of a word can match.
static bool nameMatches(const std::string& name, const std::string& typed) {
    std::string wanted = simpleName(typed);
    if (wanted.empty()) return false;
    std::string full = " " + simpleName(name);
    return full.find(" " + wanted) != std::string::npos;
}

void CafeSystem::log(const std::string& message) {
    activity.insert(message);
    if (activity.size() > 12) activity.del();        // forget the oldest message
}

std::vector<std::string> CafeSystem::recentActivity() const {
    std::vector<std::string> list;
    Queue<std::string>::node* ptr = activity.getFront();
    while (ptr != NULL) {
        list.push_back(ptr->info);
        ptr = ptr->link;
    }
    std::reverse(list.begin(), list.end());          // newest first
    return list;
}

// ---------------------------------------------------------------- loading

void CafeSystem::loadAll() {
    // Read everything first. If the database fails here, the trees are untouched.
    std::vector<Category> newCategories = db.loadCategories();
    std::vector<MenuItem> newMenu = db.loadMenu();
    std::vector<Customer> newCustomers = db.loadCustomers();
    std::vector<Ingredient> newIngredients = db.loadIngredients();
    std::vector<Order> newOrders = db.loadOrders();

    menu.clear();
    customers.clear();
    ingredients.clear();
    orders.clear();
    phoneToCustomer.clear();
    kitchen.clear();
    inProgress.clear();

    categories = newCategories;
    for (const MenuItem& item : newMenu) menu.insert(item.id, item);
    for (const Customer& c : newCustomers) {
        customers.insert(c.id, c);
        phoneToCustomer.insert(c.phone, c.id);
    }
    for (const Ingredient& x : newIngredients) ingredients.insert(x.id, x);
    for (const Order& o : newOrders) {
        orders.insert(o.id, o);
        Customer* c = customers.find(o.customerId);
        if (c != NULL) c->orderIds.addatbeg(o.id);

        // Orders are loaded oldest first, so they join the queue in that order.
        if (o.status == "Pending") {
            int level = 2;                      // normal order
            if (o.priority) level = 1;          // priority order
            kitchen.insert(o.id, level);
        } else if (o.status != "Completed") {
            inProgress.addatend(o.id);
        }
    }
    log("Loaded " + std::to_string(menu.size()) + " menu items, " +
        std::to_string(customers.size()) + " customers and " +
        std::to_string(orders.size()) + " orders");
}

// ------------------------------------------------------------------- menu

std::string CafeSystem::categoryName(int id) const {
    for (const Category& c : categories) {
        if (c.id == id) return c.name;
    }
    return "";
}

std::vector<MenuItem*> CafeSystem::listMenu(const MenuFilter& filter) const {
    // Step 1: get every item from the AVL tree (in ID order) and keep the
    // ones that match the search.
    std::vector<MenuItem*> all;
    menu.inorder(all);

    std::string text = trimmed(filter.text);
    std::vector<MenuItem*> kept;
    for (MenuItem* item : all) {
        bool found = false;
        if (text.empty()) found = true;                             // show all
        else if (nameMatches(item->name, text)) found = true;       // by name
        else if (isId(text) && item->id == std::stoi(text)) found = true;   // by ID
        if (!found) continue;
        if (filter.categoryId != 0 && item->categoryId != filter.categoryId) continue;
        if (filter.availableOnly && !item->available) continue;
        kept.push_back(item);
    }

    // Step 2: sort with a BST. Reading a BST in order gives sorted output.
    std::vector<MenuItem*> sorted;
    if (filter.sort == MenuSort::ById) {
        sorted = kept;                               // already in ID order
    } else if (filter.sort == MenuSort::MostPopular) {
        BST<int, MenuItem*> bySales;
        for (MenuItem* item : kept) bySales.insert(item->soldCount, item);
        bySales.reverseInorder(sorted);               // most sold first
    } else {
        BST<double, MenuItem*> byPrice;
        for (MenuItem* item : kept) byPrice.insert(item->price, item);
        byPrice.range(filter.minPrice, filter.maxPrice, sorted);
        if (filter.sort == MenuSort::PriceHighToLow) std::reverse(sorted.begin(), sorted.end());
    }

    // Step 3: keep only the prices that were asked for.
    std::vector<MenuItem*> result;
    for (MenuItem* item : sorted) {
        if (item->price >= filter.minPrice && item->price <= filter.maxPrice) {
            result.push_back(item);
        }
    }
    return result;
}

int CafeSystem::servingsLeft(const MenuItem& item) const {
    int servings = 999;                              // an item with no recipe
    SinglyLinkedList<RecipeLine>::node* ptr = item.recipe.getStart();
    while (ptr != NULL) {
        Ingredient* x = ingredients.find(ptr->info.ingredientId);
        int possible = 0;
        if (x != NULL) {
            // 1e-9 is a tiny number that hides rounding errors in decimals.
            possible = static_cast<int>(std::floor(x->stock / ptr->info.quantity + 1e-9));
        }
        if (possible < servings) servings = possible;
        ptr = ptr->link;
    }
    return servings;
}

Result CafeSystem::checkMenuItem(const MenuItem& item) const {
    std::string wanted = simpleName(item.name);
    if (wanted.empty()) return Result::failure("Enter a name that has English letters or digits.");
    if (!(item.price > 0)) return Result::failure("The price must be more than zero.");
    if (categoryName(item.categoryId).empty()) return Result::failure("Choose a category.");
    std::vector<MenuItem*> all;
    menu.inorder(all);
    for (MenuItem* other : all) {
        if (other->id != item.id && simpleName(other->name) == wanted) {
            return Result::failure("There is already a menu item called \"" + other->name + "\".");
        }
    }
    return Result::success();
}

Result CafeSystem::addMenuItem(MenuItem item) {
    item.id = 0;
    item.name = trimmed(item.name);
    Result check = checkMenuItem(item);
    if (!check.ok) return check;
    try {
        item.id = db.addMenuItem(item);
    } catch (const DbError& e) {
        return Result::failure(e.what());
    }
    item.soldCount = 0;
    menu.insert(item.id, item);
    log("Menu: added " + item.name);
    return Result::success();
}

Result CafeSystem::updateMenuItem(const MenuItem& changed) {
    MenuItem* current = menu.find(changed.id);
    if (!current) return Result::failure("This menu item no longer exists.");
    MenuItem item = changed;
    item.name = trimmed(item.name);
    item.soldCount = current->soldCount;
    Result check = checkMenuItem(item);
    if (!check.ok) return check;
    try {
        db.updateMenuItem(item);
    } catch (const DbError& e) {
        return Result::failure(e.what());
    }
    if (current->name != item.name) {
        // Old orders show the new name too, the same as after a reload.
        std::vector<Order*> all;
        orders.inorder(all);
        for (Order* order : all) {
            SinglyLinkedList<OrderItem>::node* ptr = order->items.getStart();
            while (ptr != NULL) {
                if (ptr->info.itemId == item.id) ptr->info.name = item.name;
                ptr = ptr->link;
            }
        }
    }
    *current = item;                                // the ID (key) never changes
    log("Menu: updated " + item.name);
    return Result::success();
}

Result CafeSystem::deleteMenuItem(int id) {
    MenuItem* item = menu.find(id);
    if (!item) return Result::failure("This menu item no longer exists.");
    if (item->soldCount > 0)
        return Result::failure("This item is on past orders, so it cannot be deleted. "
                               "Mark it as not available instead.");
    try {
        db.deleteMenuItem(id);
    } catch (const DbError& e) {
        return Result::failure(e.what());
    }
    std::string name = item->name;                   // copy before the node is deleted
    menu.del(id);
    log("Menu: deleted " + name);
    return Result::success();
}

// -------------------------------------------------------------- customers

std::vector<Customer*> CafeSystem::searchCustomers(const std::string& input) const {
    std::vector<Customer*> result;
    std::string text = trimmed(input);

    int* phoneOwner = phoneToCustomer.find(text);    // an exact phone number
    if (phoneOwner) {
        result.push_back(customers.find(*phoneOwner));
        return result;
    }

    std::vector<Customer*> all;
    customers.inorder(all);
    for (Customer* c : all) {
        bool found = false;
        if (text.empty()) found = true;                             // show all
        else if (nameMatches(c->name, text)) found = true;          // by name
        else if (isId(text) && c->id == std::stoi(text)) found = true;      // by ID
        if (found) result.push_back(c);
    }
    return result;
}

Result CafeSystem::checkCustomer(Customer& c) const {
    c.name = trimmed(c.name);
    c.phone = trimmed(c.phone);
    c.email = trimmed(c.email);
    if (simpleName(c.name).empty())
        return Result::failure("Enter a name that has English letters.");
    bool phoneOk = c.phone.size() == 11 && c.phone.compare(0, 2, "03") == 0;
    for (char ch : c.phone) {
        if (ch < '0' || ch > '9') phoneOk = false;
    }
    if (!phoneOk) return Result::failure("The phone number must be 11 digits and start with 03.");
    if (!c.email.empty()) {
        bool hasAt = c.email.find('@') != std::string::npos;
        bool hasSpace = c.email.find(' ') != std::string::npos;
        if (!hasAt || hasSpace) {
            return Result::failure("The email address is not valid. You can leave it empty.");
        }
    }
    int* owner = phoneToCustomer.find(c.phone);
    if (owner && *owner != c.id)
        return Result::failure("This phone number belongs to " + customers.find(*owner)->name + ".");
    return Result::success();
}

Result CafeSystem::addCustomer(Customer c, int* newId) {
    c.id = 0;
    Result check = checkCustomer(c);
    if (!check.ok) return check;
    try {
        c.id = db.addCustomer(c);
    } catch (const DbError& e) {
        return Result::failure(e.what());
    }
    c.points = 0;
    c.orderIds.clear();
    customers.insert(c.id, c);
    phoneToCustomer.insert(c.phone, c.id);
    if (newId) *newId = c.id;
    log("Customer: registered " + c.name);
    return Result::success();
}

Result CafeSystem::updateCustomer(const Customer& changed) {
    Customer* current = customers.find(changed.id);
    if (!current) return Result::failure("This customer no longer exists.");
    Customer c = changed;
    Result check = checkCustomer(c);
    if (!check.ok) return check;
    try {
        db.updateCustomer(c);
    } catch (const DbError& e) {
        return Result::failure(e.what());
    }
    phoneToCustomer.del(current->phone);
    phoneToCustomer.insert(c.phone, c.id);
    SinglyLinkedList<int>::node* ptr = current->orderIds.getStart();
    while (ptr != NULL) {
        orders.find(ptr->info)->customerName = c.name;
        ptr = ptr->link;
    }
    current->name = c.name;
    current->phone = c.phone;
    current->email = c.email;
    log("Customer: updated " + c.name);
    return Result::success();
}

Result CafeSystem::deleteCustomer(int id) {
    Customer* c = customers.find(id);
    if (!c) return Result::failure("This customer no longer exists.");
    if (!c->orderIds.isEmpty())
        return Result::failure("This customer has past orders, so the record must be kept.");
    try {
        db.deleteCustomer(id);
    } catch (const DbError& e) {
        return Result::failure(e.what());
    }
    std::string name = c->name;                      // copy before the node is deleted
    std::string phone = c->phone;
    phoneToCustomer.del(phone);
    customers.del(id);
    log("Customer: deleted " + name);
    return Result::success();
}

// -------------------------------------------------------------- inventory

std::vector<Ingredient*> CafeSystem::listIngredients(bool lowOnly) const {
    std::vector<Ingredient*> all;
    ingredients.inorder(all);
    std::vector<Ingredient*> result;
    for (Ingredient* x : all) {
        if (!lowOnly || x->isLow()) result.push_back(x);
    }
    return result;
}

Result CafeSystem::addIngredient(Ingredient x) {
    x.name = trimmed(x.name);
    x.unit = trimmed(x.unit);
    std::string wanted = simpleName(x.name);
    if (wanted.empty()) return Result::failure("Enter a name that has English letters.");
    if (x.unit.empty()) return Result::failure("Enter a unit, for example g, ml or pcs.");
    if (x.stock < 0 || x.reorderLevel < 0) return Result::failure("Amounts cannot be negative.");
    for (Ingredient* other : listIngredients()) {
        if (simpleName(other->name) == wanted) {
            return Result::failure("This ingredient already exists.");
        }
    }
    try {
        x.id = db.addIngredient(x);
    } catch (const DbError& e) {
        return Result::failure(e.what());
    }
    ingredients.insert(x.id, x);
    log("Inventory: added " + x.name);
    return Result::success();
}

Result CafeSystem::changeStock(int id, double change) {
    Ingredient* x = ingredients.find(id);
    if (!x) return Result::failure("This ingredient no longer exists.");
    if (change == 0) return Result::failure("Enter an amount other than zero.");
    if (x->stock + change < 0)
        return Result::failure("Only " + number(x->stock) + " " + x->unit + " of " + x->name +
                               " is in stock.");
    try {
        db.changeStock(id, change);
    } catch (const DbError& e) {
        return Result::failure(e.what());
    }
    x->stock += change;
    std::string sign = " ";
    if (change > 0) sign = " +";
    log("Inventory: " + x->name + sign + number(change) + " " + x->unit);
    return Result::success();
}

Result CafeSystem::updateReorderLevel(int id, double level) {
    Ingredient* x = ingredients.find(id);
    if (!x) return Result::failure("This ingredient no longer exists.");
    if (level < 0) return Result::failure("The reorder level cannot be negative.");
    try {
        db.updateReorderLevel(id, level);
    } catch (const DbError& e) {
        return Result::failure(e.what());
    }
    x->reorderLevel = level;
    return Result::success();
}

Result CafeSystem::deleteIngredient(int id) {
    Ingredient* x = ingredients.find(id);
    if (!x) return Result::failure("This ingredient no longer exists.");
    std::string usedBy;
    std::vector<MenuItem*> all;
    menu.inorder(all);
    for (MenuItem* item : all) {
        SinglyLinkedList<RecipeLine>::node* ptr = item->recipe.getStart();
        while (ptr != NULL) {
            if (ptr->info.ingredientId == id) usedBy = item->name;
            ptr = ptr->link;
        }
    }
    if (!usedBy.empty())
        return Result::failure("This ingredient is in the recipe of " + usedBy +
                               ", so it cannot be deleted.");
    try {
        db.deleteIngredient(id);
    } catch (const DbError& e) {
        return Result::failure(e.what());
    }
    std::string name = x->name;
    ingredients.del(id);
    log("Inventory: deleted " + name);
    return Result::success();
}

// ----------------------------------------------------------------- orders

Bill CafeSystem::calculateBill(const Cart& cart, int customerId, int pointsToRedeem) const {
    Bill bill;
    bill.subtotal = cart.subtotal();
    bill.discount = Rules::discountFor(bill.subtotal);
    Customer* c = customers.find(customerId);
    if (c != NULL) {
        // Never redeem more points than the customer has, or than the bill needs.
        int limit = std::min(c->points,
                             static_cast<int>(std::floor(bill.subtotal - bill.discount)));
        bill.pointsRedeemed = std::max(0, std::min(pointsToRedeem, limit));
        bill.pointsEarned = Rules::pointsFor(bill.total());
    }
    return bill;
}

// Adds up the ingredients for the whole cart, because two different items may
// share one ingredient, and compares the sums with the stock.
Result CafeSystem::checkCart(const Cart& cart) const {
    AVLTree<int, double> needed;                     // ingredient ID -> amount
    for (int i = 0; i < cart.lines().size(); i++) {
        const OrderItem& line = cart.lines().at(i);
        MenuItem* item = menu.find(line.itemId);
        if (!item || !item->available)
            return Result::failure(line.name + " is not available any more.");
        SinglyLinkedList<RecipeLine>::node* ptr = item->recipe.getStart();
        while (ptr != NULL) {
            double amount = ptr->info.quantity * line.quantity;
            double* sum = needed.find(ptr->info.ingredientId);
            if (sum != NULL) {
                *sum += amount;                             // add to the total
            } else {
                needed.insert(ptr->info.ingredientId, amount);   // first time
            }
            ptr = ptr->link;
        }
    }

    for (Ingredient* x : listIngredients()) {
        double* amount = needed.find(x->id);
        if (amount != NULL && *amount > x->stock + 1e-9) {
            return Result::failure("Not enough " + x->name + ": this cart needs " + number(*amount) +
                                   " " + x->unit + " and " + number(x->stock) + " " + x->unit +
                                   " is left.");
        }
    }
    return Result::success();
}

Result CafeSystem::placeOrder(Cart& cart, int customerId, bool priority, int pointsToRedeem,
                              const std::string& method, bool paid, int* newId) {
    if (cart.isEmpty()) return Result::failure("The cart is empty.");
    Customer* customer = customers.find(customerId);
    if (customerId != 0 && !customer) return Result::failure("This customer no longer exists.");
    Result check = checkCart(cart);
    if (!check.ok) return check;

    Order order;
    order.customerId = customerId;
    if (customer) order.customerName = customer->name;
    order.priority = priority;
    order.method = method;
    order.paid = paid;
    order.bill = calculateBill(cart, customerId, pointsToRedeem);
    for (int i = 0; i < cart.lines().size(); i++) {
        OrderItem line = cart.lines().at(i);
        line.name = menu.find(line.itemId)->name;    // it may have been renamed since
        order.items.addatend(line);
    }

    try {
        db.placeOrder(order);                        // one transaction
    } catch (const DbError& e) {
        return Result::failure(e.what());
    }

    // Saved. Now make the same changes in the trees.
    SinglyLinkedList<OrderItem>::node* line = order.items.getStart();
    while (line != NULL) {
        MenuItem* item = menu.find(line->info.itemId);
        item->soldCount += line->info.quantity;

        SinglyLinkedList<RecipeLine>::node* ptr = item->recipe.getStart();
        while (ptr != NULL) {                        // take the ingredients from stock
            Ingredient* x = ingredients.find(ptr->info.ingredientId);
            bool wasLow = x->isLow();
            x->stock -= ptr->info.quantity * line->info.quantity;
            if (x->stock < 0) x->stock = 0;
            if (!wasLow && x->isLow()) log("LOW STOCK: " + x->name);
            ptr = ptr->link;
        }
        line = line->link;
    }
    if (customer) {
        customer->points += order.bill.pointsEarned - order.bill.pointsRedeemed;
        customer->orderIds.addatbeg(order.id);
    }
    orders.insert(order.id, order);
    int level = 2;                                   // normal order
    if (priority) level = 1;                         // priority order
    kitchen.insert(order.id, level);
    log("Order " + std::to_string(order.id) + " placed, " + money(order.bill.total()));
    cart.clear();
    if (newId) *newId = order.id;
    return Result::success();
}

Result CafeSystem::markPaid(int orderId) {
    Order* order = orders.find(orderId);
    if (!order) return Result::failure("Order not found.");
    if (order->paid) return Result::failure("This order is already paid.");
    try {
        db.markOrderPaid(orderId);
    } catch (const DbError& e) {
        return Result::failure(e.what());
    }
    order->paid = true;
    log("Order " + std::to_string(orderId) + " paid");
    return Result::success();
}

// ---------------------------------------------------------------- kitchen

// The cooking order is the order of the priority queue, from front to back.
std::vector<Order*> CafeSystem::waitingOrders() const {
    std::vector<Order*> result;
    PriorityQueue::node* ptr = kitchen.getFront();
    while (ptr != NULL) {
        result.push_back(orders.find(ptr->info));
        ptr = ptr->link;
    }
    return result;
}

std::vector<Order*> CafeSystem::ordersWithStatus(const std::string& status) const {
    std::vector<Order*> result;
    SinglyLinkedList<int>::node* ptr = inProgress.getStart();
    while (ptr != NULL) {
        Order* order = orders.find(ptr->info);
        if (order->status == status) result.push_back(order);
        ptr = ptr->link;
    }
    return result;
}

Result CafeSystem::moveOrder(int orderId, const std::string& newStatus) {
    Order* order = orders.find(orderId);
    if (!order) return Result::failure("Order not found.");
    try {
        db.updateOrderStatus(orderId, newStatus);    // the procedure checks the step
    } catch (const DbError& e) {
        return Result::failure(e.what());
    }
    order->status = newStatus;
    log("Order " + std::to_string(orderId) + " is now " + newStatus);
    return Result::success();
}

Result CafeSystem::startNextOrder() {
    if (waitingCount() == 0) return Result::failure("No orders are waiting.");
    int orderId = kitchen.getFront()->info;          // the front of the queue
    Result result = moveOrder(orderId, "Preparing");
    if (result.ok) {
        kitchen.del();
        inProgress.addatend(orderId);
    }
    return result;
}

Result CafeSystem::finishCooking(int orderId) {
    return moveOrder(orderId, "Ready");
}

Result CafeSystem::completeOrder(int orderId) {
    Result result = moveOrder(orderId, "Completed");
    if (!result.ok) return result;
    int index = 0;
    SinglyLinkedList<int>::node* ptr = inProgress.getStart();
    while (ptr != NULL) {
        if (ptr->info == orderId) {
            inProgress.removeAt(index);
            break;
        }
        index++;
        ptr = ptr->link;
    }
    return result;
}
