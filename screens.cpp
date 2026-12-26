// The main window and its seven screens (Qt).
#include <stdio.h>
#include <QHBoxLayout>
#include <QToolButton>
#include <QDate>
#include <QScrollArea>
#include <QShortcut>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QHeaderView>
#include <QStandardPaths>
#include <QTextStream>
#include "ui.h"

// ==================== MainWindow ====================

MainWindow::MainWindow(CafeSystem& cafe, Database& db) {
    setWindowTitle("CAFENOVA - Smart Cafe Ordering and Management System");
    setWindowIcon(QIcon(picture("app", 64)));
    resize(1340, 800);
    setMinimumSize(1100, 660);

    pages = new QStackedWidget;
    buttons = new QButtonGroup(this);

    auto* rail = new TilePanel(0);
    rail->setObjectName("rail");
    rail->setFixedWidth(104);
    auto* menu = new QVBoxLayout(rail);
    menu->setContentsMargins(10, 12, 10, 10);
    menu->setSpacing(4);
    auto* logo = new QLabel;
    logo->setPixmap(picture("logo", 60));
    logo->setAlignment(Qt::AlignCenter);
    logo->setToolTip("CAFENOVA");
    menu->addWidget(logo);
    menu->addSpacing(6);

    // The same order as PageId in Ui.h.
    addPage(menu, "Dashboard", "home", new DashboardPage(cafe, db));
    addPage(menu, "New order", "order", new OrderPage(cafe));
    addPage(menu, "Kitchen", "kitchen", new KitchenPage(cafe));
    addPage(menu, "Menu", "menu", new MenuPage(cafe));
    addPage(menu, "Customers", "customers", new CustomerPage(cafe));
    addPage(menu, "Inventory", "inventory", new InventoryPage(cafe));
    addPage(menu, "Reports", "reports", new ReportPage(cafe, db));
    menu->addStretch();

    auto* body = new QWidget;
    auto* layout = new QHBoxLayout(body);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(rail);
    layout->addWidget(pages, 1);
    setCentralWidget(body);

    connect(buttons, &QButtonGroup::idClicked, this, [this](int index) { openPage(index); });
    openPage(DashboardScreen);
}

void MainWindow::addPage(QVBoxLayout* menu, const QString& name, const QString& iconName, Page* page) {
    int index = pages->addWidget(page);
    page->goTo = [this](PageId target) { openPage(target); };

    QIcon image;
    image.addPixmap(icon(iconName, QColor("#c9d5f5"), 24), QIcon::Normal, QIcon::Off);
    image.addPixmap(icon(iconName, Colors::Night, 24), QIcon::Normal, QIcon::On);
    auto* button = new QToolButton;
    button->setText(name);
    button->setIcon(image);
    button->setIconSize(QSize(24, 24));
    button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    button->setCheckable(true);
    button->setCursor(Qt::PointingHandCursor);
    button->setFocusPolicy(Qt::TabFocus);
    buttons->addButton(button, index);              // only one can be checked
    menu->addWidget(button);
}

void MainWindow::openPage(int index) {
    buttons->button(index)->setChecked(true);
    pages->setCurrentIndex(index);
    pages->currentWidget()->setFocus();
    static_cast<Page*>(pages->currentWidget())->refresh();
}

// ==================== DashboardPage ====================

// A white card with a heading. The content goes into the returned layout.
static QVBoxLayout* addCard(QHBoxLayout* row, const QString& heading) {
    QFrame* card = makeCard();
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 14, 18, 14);
    layout->setSpacing(8);
    layout->addWidget(makeLabel(heading, "section"));
    row->addWidget(card, 1);
    return layout;
}

// A wide button with a number on it, which opens another screen.
QLabel* DashboardPage::addStat(QHBoxLayout* row, const QString& iconName, const QString& caption,
                               PageId target) {
    QPushButton* button = makeButton("", "stat");
    button->setFixedHeight(76);
    button->setAccessibleName(caption);
    auto* badge = new StarBadge(44, QColor("#dfe7fb"));
    badge->setIcon(iconName, Colors::Cobalt);
    QLabel* value = makeLabel("0", "number");
    auto* layout = new QHBoxLayout(button);
    layout->setContentsMargins(16, 0, 16, 0);
    layout->setSpacing(12);
    layout->addWidget(badge);
    layout->addWidget(value);
    layout->addWidget(makeLabel(caption, "hint"), 1);
    for (QWidget* part : button->findChildren<QWidget*>())
        part->setAttribute(Qt::WA_TransparentForMouseEvents);       // the button gets the click
    row->addWidget(button, 1);
    connect(button, &QPushButton::clicked, this, [this, target] { goTo(target); });
    return value;
}

DashboardPage::DashboardPage(CafeSystem& system, Database& database) : Page(system), db(database) {
    QPushButton* reload = makeButton("Reload from database", "quiet", "reload");
    QVBoxLayout* layout = startPage(this, "Dashboard",
                                    QDate::currentDate().toString("dddd, d MMMM yyyy"), {reload});

    // The blue panel: today on the left, the last seven days on the right.
    auto* hero = new TilePanel(16);
    hero->setFixedHeight(196);
    sales = makeLabel("", "heroNumber");
    QPushButton* newOrder = makeButton("Take a new order", "accent", "plus");
    auto* today = new QVBoxLayout;
    today->setSpacing(2);
    today->addWidget(makeLabel("Sales today", "onDark"));
    today->addWidget(sales);
    today->addStretch();
    today->addWidget(newOrder, 0, Qt::AlignLeft);
    week = new BarChart(true);
    auto* heroLayout = new QHBoxLayout(hero);
    heroLayout->setContentsMargins(28, 22, 28, 20);
    heroLayout->setSpacing(40);
    heroLayout->addLayout(today, 2);
    heroLayout->addWidget(week, 3);
    layout->addWidget(hero);

    auto* stats = new QHBoxLayout;
    stats->setSpacing(14);
    waiting = addStat(stats, "kitchen", "waiting in the kitchen", KitchenScreen);
    unpaid = addStat(stats, "money", "orders not paid yet", KitchenScreen);
    lowStock = addStat(stats, "inventory", "ingredients running low", InventoryScreen);
    layout->addLayout(stats);

    auto* row = new QHBoxLayout;
    row->setSpacing(14);
    bestSellers = new QVBoxLayout;
    bestSellers->setSpacing(6);
    addCard(row, "Best sellers")->addLayout(bestSellers, 1);

    lowTable = new DataTable({"Ingredient", "Left", "Level"}, 0);
    lowTable->setObjectName("plain");
    lowTable->alignRight(1);
    lowTable->setSelectionMode(QAbstractItemView::NoSelection);
    lowTable->setFocusPolicy(Qt::NoFocus);
    addCard(row, "Needs restocking")->addWidget(lowTable, 1);

    activity = new QListWidget;
    activity->setObjectName("plain");
    activity->setWordWrap(true);
    activity->setSelectionMode(QAbstractItemView::NoSelection);
    activity->setFocusPolicy(Qt::NoFocus);
    activity->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    addCard(row, "Recent activity")->addWidget(activity, 1);
    layout->addLayout(row, 1);

    connect(newOrder, &QPushButton::clicked, this, [this] { goTo(OrderScreen); });
    connect(reload, &QPushButton::clicked, this, [this] {
        try {
            db.reconnect();                         // in case the connection was lost
            cafe.loadAll();
            toast(this, "Reloaded from the database");
        } catch (const DbError& e) {
            showMessage(this, e.what());
        }
        refresh();
    });
}

void DashboardPage::refresh() {
    showWeek();
    int unpaidCount = 0;
    std::vector<Order*> allOrders;
    cafe.orderTree().inorder(allOrders);
    for (Order* o : allOrders)
        if (!o->paid) unpaidCount++;
    waiting->setText(QString::number(cafe.waitingCount()));
    unpaid->setText(QString::number(unpaidCount));

    // The five most sold items, read from the BST that sorts by popularity.
    clearLayout(bestSellers);
    MenuFilter filter;
    filter.sort = MenuSort::MostPopular;
    std::vector<MenuItem*> popular = cafe.listMenu(filter);
    for (size_t i = 0; i < popular.size() && i < 5; i++) {
        auto* line = new QWidget;
        auto* parts = new QHBoxLayout(line);
        parts->setContentsMargins(0, 0, 0, 0);
        parts->setSpacing(12);
        auto* image = new QLabel;
        image->setPixmap(picture(pictureFor(*popular[i], cafe), 32));
        parts->addWidget(image);
        parts->addWidget(makeLabel(qs(popular[i]->name)), 1);
        parts->addWidget(makeLabel(QString("%1 sold").arg(popular[i]->soldCount), "hint"));
        bestSellers->addWidget(line);
    }
    bestSellers->addStretch();

    std::vector<Ingredient*> low = cafe.listIngredients(true);
    lowStock->setText(QString::number(low.size()));
    lowStock->setStyleSheet(low.empty() ? "" : "color: " + Colors::Danger.name());
    lowTable->clearRows();
    for (Ingredient* x : low) {
        lowTable->addRow(x->id, {qs(x->name), qs(number(x->stock) + " " + x->unit), "            "});
        double part = x->reorderLevel > 0 ? x->stock / x->reorderLevel : 0;
        lowTable->setLevel(lowTable->rowCount() - 1, 2, part, true);
    }

    activity->clear();
    for (const std::string& message : cafe.recentActivity()) activity->addItem(qs(message));
}

void DashboardPage::showWeek() {
    QDate today = QDate::currentDate();
    std::vector<BarChart::Bar> bars;
    try {
        sales->setText(qs(money(db.salesToday())));
        ReportTable report = db.dailySales(today.addDays(-6).toString("yyyy-MM-dd"),
                                           today.toString("yyyy-MM-dd"));
        for (int back = 6; back >= 0; back--) {     // days without sales are not in the report
            QDate day = today.addDays(-back);
            double value = 0;
            for (const QStringList& row : report.rows)
                if (row[0] == day.toString("yyyy-MM-dd")) value = row[2].toDouble();
            bars.push_back({back == 0 ? QString("Today") : day.toString("ddd"), value, qs(money(value))});
        }
    } catch (const DbError&) {
        sales->setText("No connection");
        sales->setStyleSheet("font-size: 22pt;");
        bars.clear();
        week->setBars(bars);
        return;
    }
    sales->setStyleSheet("");
    week->setBars(bars, 6);
}

// ==================== OrderPage ====================

void fillCategories(Choice* choice, const CafeSystem& cafe) {
    choice->add("All", 0);
    for (const Category& c : cafe.allCategories()) choice->add(qs(c.name), c.id);
    choice->layout()->setAlignment(Qt::AlignLeft);
}

void fillSortOptions(QComboBox* box) {
    box->addItem("Menu order", static_cast<int>(MenuSort::ById));
    box->addItem("Price: low to high", static_cast<int>(MenuSort::PriceLowToHigh));
    box->addItem("Price: high to low", static_cast<int>(MenuSort::PriceHighToLow));
    box->addItem("Most popular", static_cast<int>(MenuSort::MostPopular));
}

OrderPage::OrderPage(CafeSystem& system) : Page(system) {
    search = makeSearch("Search the menu");
    search->setToolTip("Type a name or ID. Enter adds the first result.");
    sort = new QComboBox;
    fillSortOptions(sort);
    category = new Choice("chip");
    fillCategories(category, cafe);
    grid = new MenuGrid;

    auto* top = new QHBoxLayout;
    top->setSpacing(12);
    top->addWidget(makeLabel("New order", "title"));
    top->addSpacing(12);
    top->addWidget(search, 1);
    top->addWidget(sort);
    auto* left = new QVBoxLayout;
    left->setSpacing(14);
    left->addLayout(top);
    left->addWidget(category);
    left->addWidget(grid, 1);

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(28, 20, 24, 24);
    layout->setSpacing(16);
    layout->addLayout(left, 1);
    layout->addWidget(makeCartPanel());

    connect(search, &QLineEdit::textChanged, this, [this] { showMenu(); });
    connect(search, &QLineEdit::returnPressed, this, [this] { addOne(grid->firstId()); });
    connect(sort, &QComboBox::currentIndexChanged, this, [this] { showMenu(); });
    category->onChange = [this] { showMenu(); };
    grid->onOpen = [this](int id) { chooseOptions(id); };
    grid->onAddOne = [this](int id) { addOne(id); };
}

QWidget* OrderPage::makeCartPanel() {
    QFrame* card = makeCard();
    card->setFixedWidth(364);

    // Who is ordering
    customerBadge = new StarBadge(44);
    customerName = makeLabel("", "section");
    customerPoints = makeLabel("", "hint");
    QPushButton* choose = makeButton("Choose", "", "user");
    choose->setToolTip("Choose a saved customer, who then collects points");
    walkIn = makeButton("", "round", "close");
    walkIn->setFixedSize(28, 28);
    walkIn->setIconSize(QSize(12, 12));
    walkIn->setToolTip("Back to a walk-in customer");
    auto* names = new QVBoxLayout;
    names->setSpacing(0);
    names->addWidget(customerName);
    names->addWidget(customerPoints);
    auto* customerRow = new QHBoxLayout;
    customerRow->setSpacing(10);
    customerRow->addWidget(customerBadge);
    customerRow->addLayout(names, 1);
    customerRow->addWidget(walkIn);
    customerRow->addWidget(choose);

    // What is in the cart
    auto* body = new QWidget;
    body->setObjectName("scrollBody");
    cartLines = new QVBoxLayout(body);
    cartLines->setContentsMargins(0, 0, 4, 0);
    cartLines->setSpacing(8);
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidget(body);
    scroll->setMinimumHeight(110);
    undo = makeButton("Undo", "quiet", "undo");
    undo->setToolTip("Undo the last change (Ctrl+Z)");
    clear = makeButton("Clear", "quiet", "trash");
    auto* cartButtons = new QHBoxLayout;
    cartButtons->addWidget(undo);
    cartButtons->addStretch();
    cartButtons->addWidget(clear);

    // How it is paid
    points = new QSpinBox;
    points->setSuffix(" points");
    pointsRow = new QWidget;
    auto* pointsLayout = new QHBoxLayout(pointsRow);
    pointsLayout->setContentsMargins(0, 0, 0, 0);
    pointsLayout->addWidget(makeLabel("Use loyalty points"), 1);
    pointsLayout->addWidget(points);
    method = new Choice("segment");
    const char* methods[] = {"Cash", "Card", "Online"};
    for (int i = 0; i < 3; i++) method->add(methods[i], i);
    paid = new QCheckBox("Paid now");
    paid->setChecked(true);
    priority = new QCheckBox("Priority order");
    auto* checks = new QHBoxLayout;
    checks->addWidget(paid, 1);
    checks->addWidget(priority, 1);

    bill = makeHint("");
    earned = makeLabel("", "hint");
    total = makeLabel("", "total");
    auto* totalRow = new QHBoxLayout;
    totalRow->addWidget(total, 1);
    totalRow->addWidget(earned, 0, Qt::AlignBottom);
    place = makeButton("Place order", "place");

    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 18);
    layout->setSpacing(10);
    layout->addLayout(customerRow);
    layout->addWidget(makeDivider());
    layout->addWidget(scroll, 1);
    layout->addLayout(cartButtons);
    layout->addWidget(makeDivider());
    layout->addWidget(pointsRow);
    layout->addWidget(method);
    layout->addLayout(checks);
    layout->addWidget(bill);
    layout->addLayout(totalRow);
    layout->addWidget(place);

    connect(choose, &QPushButton::clicked, this, [this] {
        CustomerPicker picker(cafe, this);
        if (picker.exec() != QDialog::Accepted) return;
        customerId = picker.customerId();
        points->setValue(0);
        showCart();
    });
    connect(walkIn, &QPushButton::clicked, this, [this] {
        customerId = 0;
        showCart();
    });
    connect(undo, &QPushButton::clicked, this, [this] {
        cart.undo();
        showCart();
    });
    auto* shortcut = new QShortcut(QKeySequence::Undo, this);
    connect(shortcut, &QShortcut::activated, undo, &QPushButton::click);
    connect(clear, &QPushButton::clicked, this, [this] {
        if (!confirm(this, "Clear the cart?", "Every item is removed. This cannot be undone.", "Clear cart"))
            return;
        cart.clear();
        showCart();
    });
    connect(points, &QSpinBox::valueChanged, this, [this] { showCart(); });
    connect(place, &QPushButton::clicked, this, [this] { placeOrder(); });
    return card;
}

void OrderPage::refresh() {
    if (!cafe.findCustomer(customerId)) customerId = 0;
    showMenu();
    showCart();
    search->setFocus();
}

void OrderPage::showMenu() {
    MenuFilter filter;
    filter.text = str(search->text());
    filter.categoryId = category->current();
    filter.sort = static_cast<MenuSort>(sort->currentData().toInt());
    filter.availableOnly = true;
    grid->showItems(cafe.listMenu(filter), cafe);
}

void OrderPage::showCart() {
    clearLayout(cartLines);
    for (int i = 0; i < cart.lines().size(); i++)
        cartLines->addWidget(makeCartLine(i, cart.lines().at(i)));
    if (cart.isEmpty()) {
        QLabel* empty = makeHint("The cart is empty.\nClick a picture to choose size and quantity, "
                                 "or press its + to add one.");
        empty->setAlignment(Qt::AlignCenter);
        cartLines->addSpacing(16);
        cartLines->addWidget(empty);
    }
    cartLines->addStretch();

    Customer* customer = cafe.findCustomer(customerId);
    if (customer) customerBadge->setLetter(qs(customer->name).left(1).toUpper());
    else {
        customerBadge->setLetter("");
        customerBadge->setIcon("user", Colors::Night);
    }
    QString shownName = customer ? qs(customer->name) : QString("Walk-in");
    customerName->setText(customerName->fontMetrics().elidedText(shownName, Qt::ElideRight, 140));
    customerName->setToolTip(shownName);
    customerPoints->setText(customer ? QString("%1 points").arg(customer->points) : QString("No points"));
    walkIn->setVisible(customer != nullptr);

    // The largest number of points that can be used on this bill.
    int limit = cafe.calculateBill(cart, customerId, 1000000000).pointsRedeemed;
    points->blockSignals(true);                     // avoid calling showCart again
    points->setMaximum(limit);
    points->blockSignals(false);
    pointsRow->setVisible(limit > 0);

    Bill b = cafe.calculateBill(cart, customerId, points->value());
    QStringList parts = {"Subtotal " + qs(money(b.subtotal))};
    if (b.discount > 0) parts << "discount " + qs(money(-b.discount));
    if (b.pointsRedeemed > 0) parts << "points " + qs(money(-b.pointsRedeemed));
    bill->setText(parts.join(", "));
    bill->setVisible(parts.size() > 1);
    earned->setText(b.pointsEarned > 0 ? QString("earns %1 points").arg(b.pointsEarned) : QString());
    total->setText(qs(money(b.total())));
    undo->setEnabled(cart.canUndo());
    clear->setEnabled(!cart.isEmpty());
    place->setEnabled(!cart.isEmpty());
}

QWidget* OrderPage::makeCartLine(int index, const OrderItem& line) {
    auto* row = new QFrame;
    QLabel* name = makeLabel(qs(line.name), "strong");
    name->setWordWrap(true);
    QString details = qs(line.size) + ", " + qs(money(line.unitPrice));
    if (!line.note.empty()) details += "\n" + qs(line.note);
    auto* quantity = new Stepper(line.quantity, Cart::MaxQuantity);
    QPushButton* remove = makeButton("", "round", "trash");
    remove->setFixedSize(28, 28);
    remove->setIconSize(QSize(15, 15));
    remove->setToolTip("Remove " + qs(line.name));

    auto* layout = new QGridLayout(row);
    layout->setContentsMargins(0, 2, 0, 8);
    layout->setHorizontalSpacing(8);
    layout->setVerticalSpacing(2);
    layout->addWidget(name, 0, 0);
    layout->addWidget(makeLabel(qs(money(line.lineTotal())), "strong"), 0, 1, 1, 2,
                      Qt::AlignRight | Qt::AlignTop);
    layout->addWidget(makeHint(details), 1, 0);
    layout->addWidget(quantity, 1, 1);
    layout->addWidget(remove, 1, 2);
    layout->setColumnStretch(0, 1);

    quantity->onStep = [this, index](int change) { changeQuantity(index, change); };
    connect(remove, &QPushButton::clicked, this, [this, index] {
        cart.removeAt(index);
        showCart();
    });
    return row;
}

void OrderPage::chooseOptions(int itemId) {
    MenuItem* item = cafe.findMenuItem(itemId);
    if (!item) return;
    if (cafe.servingsLeft(*item) == 0) {            // the message says what has run out
        addOne(itemId);
        return;
    }
    AddToCartDialog dialog(cafe, *item, this);
    if (dialog.exec() == QDialog::Accepted) addLine(dialog.line());
}

void OrderPage::addOne(int itemId) {
    MenuItem* item = cafe.findMenuItem(itemId);
    if (!item) return;
    OrderItem line;
    line.itemId = item->id;
    line.name = item->name;
    line.unitPrice = item->price;
    addLine(line);
}

void OrderPage::addLine(const OrderItem& line) {
    if (!cart.add(line)) {
        showMessage(this, QString("One line can hold at most %1.").arg(Cart::MaxQuantity));
        return;
    }
    // Check the stock straight away, and take the item back out if it fails.
    Result check = cafe.checkCart(cart);
    if (!check.ok) cart.undo();
    showCart();
    report(this, check);
}

void OrderPage::changeQuantity(int index, int change) {
    if (!cart.setQuantity(index, cart.lines().at(index).quantity + change)) return;
    Result check = cafe.checkCart(cart);
    if (change > 0 && !check.ok) cart.undo();
    showCart();
    if (change > 0) report(this, check);
}

void OrderPage::placeOrder() {
    const char* methods[] = {"Cash", "Card", "Online"};
    int orderId = 0;
    Result result = cafe.placeOrder(cart, customerId, priority->isChecked(), points->value(),
                                    methods[method->current()], paid->isChecked(), &orderId);
    if (!report(this, result)) return;
    customerId = 0;
    points->setValue(0);
    priority->setChecked(false);
    paid->setChecked(true);
    method->setCurrent(0);
    refresh();
    ReceiptDialog(*cafe.findOrder(orderId), this,
                  QString("Order %1 is in the kitchen").arg(orderId)).exec();
}

// ==================== KitchenPage ====================

KitchenPage::KitchenPage(CafeSystem& system) : Page(system) {
    startNext = makeButton("Start next order", "primary", "kitchen");
    QVBoxLayout* layout = startPage(this, "Kitchen",
                                    "Priority orders are cooked first, then the oldest order.", {startNext});

    auto* row = new QHBoxLayout;
    row->setSpacing(14);
    const QString names[3] = {"Waiting", "Preparing", "Ready"};
    for (int i = 0; i < 3; i++) {
        auto* lane = new QFrame;
        lane->setObjectName("glaze");
        counts[i] = makeLabel("0", "badge");
        auto* top = new QHBoxLayout;
        top->addWidget(makeLabel(names[i], "section"));
        top->addStretch();
        top->addWidget(counts[i]);

        auto* body = new QWidget;
        body->setObjectName("scrollBody");
        columns[i] = new QVBoxLayout(body);
        columns[i]->setContentsMargins(0, 0, 4, 0);
        columns[i]->setSpacing(10);
        auto* scroll = new QScrollArea;
        scroll->setWidgetResizable(true);
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        scroll->setWidget(body);

        auto* column = new QVBoxLayout(lane);
        column->setContentsMargins(14, 12, 10, 12);
        column->setSpacing(10);
        column->addLayout(top);
        column->addWidget(scroll, 1);
        row->addWidget(lane, 1);
    }
    layout->addLayout(row, 1);

    connect(startNext, &QPushButton::clicked, this, [this] {
        report(this, cafe.startNextOrder());
        refresh();
    });
}

void KitchenPage::refresh() {
    std::vector<Order*> waiting = cafe.waitingOrders();
    startNext->setEnabled(!waiting.empty());
    fillColumn(0, waiting, "New orders appear here.");
    fillColumn(1, cafe.ordersWithStatus("Preparing"), "Press \"Start next order\" to begin cooking.");
    fillColumn(2, cafe.ordersWithStatus("Ready"), "Finished orders wait here for the customer.");
}

void KitchenPage::fillColumn(int index, const std::vector<Order*>& orders, const QString& emptyText) {
    counts[index]->setText(QString::number(orders.size()));
    clearLayout(columns[index]);
    for (Order* order : orders) columns[index]->addWidget(makeTicket(*order));
    if (orders.empty()) columns[index]->addWidget(makeHint(emptyText));
    columns[index]->addStretch();
}

QWidget* KitchenPage::makeTicket(const Order& order) {
    QFrame* card = makeCard();
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 12, 16, 14);
    layout->setSpacing(8);

    auto* top = new QHBoxLayout;
    top->addWidget(makeLabel(QString("Order %1").arg(order.id), "section"));
    top->addStretch();
    if (order.priority) top->addWidget(makeLabel("Priority", "badge"));
    layout->addLayout(top);
    layout->addWidget(makeHint(qs(order.customerName) + ", ordered at " + qs(order.dateTime).right(5)));
    layout->addWidget(makeDivider());

    for (auto* node = order.items.getStart(); node != nullptr; node = node->link) {
        const OrderItem& item = node->info;
        QString name = qs(item.name) + (item.size == "Large" ? " (Large)" : "");
        auto* line = new QHBoxLayout;
        line->setSpacing(10);
        QLabel* quantity = makeLabel(QString::number(item.quantity), "price");
        quantity->setFixedWidth(26);
        QLabel* text = makeLabel(name);
        text->setWordWrap(true);
        line->addWidget(quantity, 0, Qt::AlignTop);
        line->addWidget(text, 1);
        layout->addLayout(line);
        if (!item.note.empty()) {
            QLabel* note = makeHint("Note: " + qs(item.note));
            note->setContentsMargins(36, 0, 0, 0);
            layout->addWidget(note);
        }
    }

    int id = order.id;
    auto addAction = [&](const QString& caption, const QString& style, const QString& done,
                         Result (CafeSystem::*action)(int)) {
        QPushButton* button = makeButton(caption, style);
        layout->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, id, done, action] {
            if (report(this, (cafe.*action)(id))) toast(this, QString("Order %1 %2").arg(id).arg(done));
            refresh();
        });
    };
    if (!order.paid) {
        layout->addWidget(makeLabel("Not paid: " + qs(money(order.bill.total())), "unpaid"));
        addAction("Mark as paid", "", "is paid", &CafeSystem::markPaid);
    }
    if (order.status == "Preparing")
        addAction("Mark as ready", "primary", "is ready", &CafeSystem::finishCooking);
    if (order.status == "Ready")
        addAction("Hand over to customer", "primary", "was handed over", &CafeSystem::completeOrder);
    return card;
}

// ==================== MenuPage ====================

MenuPage::MenuPage(CafeSystem& system) : Page(system) {
    QPushButton* add = makeButton("New item", "primary", "plus");
    QVBoxLayout* layout = startPage(this, "Menu", "", {add});

    // Filters
    search = makeSearch("Search by name or ID");
    category = new Choice("chip");
    fillCategories(category, cafe);
    sort = new QComboBox;
    fillSortOptions(sort);
    minPrice = new QSpinBox;
    maxPrice = new QSpinBox;
    for (QSpinBox* box : {minPrice, maxPrice}) {
        box->setRange(0, 99999);
        box->setSingleStep(50);
        box->setPrefix("Rs ");
    }
    maxPrice->setValue(99999);
    auto* filters = new QHBoxLayout;
    filters->setSpacing(10);
    filters->addWidget(search, 1);
    filters->addWidget(makeLabel("Price from"));
    filters->addWidget(minPrice);
    filters->addWidget(makeLabel("to"));
    filters->addWidget(maxPrice);
    filters->addWidget(sort);
    layout->addLayout(filters);
    count = makeLabel("", "hint");
    auto* chips = new QHBoxLayout;
    chips->addWidget(category, 1);
    chips->addWidget(count);
    layout->addLayout(chips);

    table = new DataTable({"ID", "Item", "Category", "Price", "Sold", "Status"}, 1);
    table->alignRight(3);
    table->alignRight(4);

    // The selected item
    QFrame* card = makeCard();
    card->setFixedWidth(316);
    image = new QLabel;
    image->setObjectName("glaze");
    image->setAlignment(Qt::AlignCenter);
    image->setFixedHeight(128);
    name = makeLabel("", "section");
    name->setWordWrap(true);
    price = makeLabel("", "price");
    description = makeHint("");
    facts = makeHint("");
    recipe = makeLabel("");
    recipe->setWordWrap(true);
    editButton = makeButton("Edit item", "primary", "edit");
    toggle = makeButton("");
    remove = makeButton("Delete item", "quiet", "trash");
    auto* details = new QVBoxLayout(card);
    details->setContentsMargins(16, 16, 16, 14);
    details->setSpacing(8);
    details->addWidget(image);
    details->addWidget(name);
    details->addWidget(price);
    details->addWidget(description);
    details->addWidget(facts);
    details->addWidget(makeDivider());
    details->addWidget(makeLabel("Recipe for one", "strong"));
    details->addWidget(recipe);
    details->addStretch();
    details->addWidget(editButton);
    details->addWidget(toggle);
    details->addWidget(remove);

    auto* row = new QHBoxLayout;
    row->setSpacing(14);
    row->addWidget(table, 1);
    row->addWidget(card);
    layout->addLayout(row, 1);

    connect(search, &QLineEdit::textChanged, this, [this] { refresh(); });
    connect(sort, &QComboBox::currentIndexChanged, this, [this] { refresh(); });
    connect(minPrice, &QSpinBox::valueChanged, this, [this] { refresh(); });
    connect(maxPrice, &QSpinBox::valueChanged, this, [this] { refresh(); });
    category->onChange = [this] { refresh(); };
    connect(table, &QTableWidget::itemSelectionChanged, this, [this] { showDetails(); });
    connect(table, &QTableWidget::cellDoubleClicked, this, [this] { edit(); });
    connect(editButton, &QPushButton::clicked, this, [this] { edit(); });
    connect(add, &QPushButton::clicked, this, [this] {
        if (MenuItemDialog(cafe, nullptr, this).exec() == QDialog::Accepted)
            toast(this, "The item is on the menu");
        refresh();
    });
    connect(toggle, &QPushButton::clicked, this, [this] {
        MenuItem* item = cafe.findMenuItem(table->selectedId());
        if (!item) return;
        MenuItem changed = *item;
        changed.available = !changed.available;
        report(this, cafe.updateMenuItem(changed));
        refresh();
    });
    connect(remove, &QPushButton::clicked, this, [this] {
        MenuItem* item = cafe.findMenuItem(table->selectedId());
        if (!item || !confirm(this, "Delete " + qs(item->name) + "?",
                              "It is removed from the menu for good.", "Delete item")) return;
        if (report(this, cafe.deleteMenuItem(item->id))) toast(this, "The item was deleted");
        refresh();
    });
}

void MenuPage::refresh() {
    int selected = table->selectedId();
    MenuFilter filter;
    filter.text = str(search->text());
    filter.categoryId = category->current();
    filter.minPrice = minPrice->value();
    filter.maxPrice = maxPrice->value();
    filter.sort = static_cast<MenuSort>(sort->currentData().toInt());

    table->clearRows();
    for (MenuItem* item : cafe.listMenu(filter))
        table->addRow(item->id,
                      {QString::number(item->id), qs(item->name),
                       qs(cafe.categoryName(item->categoryId)), qs(money(item->price)),
                       QString::number(item->soldCount),
                       item->available ? "Available" : "Not available"},
                      item->available ? QColor() : Colors::Muted);
    table->selectId(selected);
    if (table->selectedId() < 0 && table->rowCount() > 0) table->selectRow(0);
    count->setText(QString("%1 of %2 items").arg(table->rowCount()).arg(cafe.menuTree().size()));
    showDetails();
}

void MenuPage::showDetails() {
    MenuItem* item = cafe.findMenuItem(table->selectedId());
    for (QPushButton* button : {editButton, toggle, remove}) button->setEnabled(item != nullptr);
    image->setPixmap(item ? picture(pictureFor(*item, cafe), 96) : QPixmap());
    name->setText(item ? qs(item->name) : QString("No item found"));
    price->setText(item ? qs(money(item->price)) : QString());
    description->setText(item ? qs(item->description) : QString("Try another search or price range."));
    facts->setText(item ? QString("%1 sold. Stock is enough for %2.")
                              .arg(item->soldCount).arg(cafe.servingsLeft(*item)) : QString());
    toggle->setText(item && !item->available ? "Make available" : "Take off sale");

    QStringList lines;
    if (item) {
        for (auto* node = item->recipe.getStart(); node != nullptr; node = node->link) {
            Ingredient* x = cafe.findIngredient(node->info.ingredientId);
            lines << qs(x->name + ", " + number(node->info.quantity) + " " + x->unit);
        }
    }
    recipe->setText(lines.isEmpty() ? QString("No recipe yet") : lines.join("\n"));
}

void MenuPage::edit() {
    MenuItem* item = cafe.findMenuItem(table->selectedId());
    if (!item) return;
    if (MenuItemDialog(cafe, item, this).exec() == QDialog::Accepted) toast(this, "Changes saved");
    refresh();
}

// ==================== CustomerPage ====================

// One number with a caption under it, inside the pale panel.
static QLabel* addFact(QGridLayout* grid, int column, const QString& caption) {
    QLabel* value = makeLabel("", "price");
    grid->addWidget(value, 0, column);
    grid->addWidget(makeLabel(caption, "hint"), 1, column);
    grid->setColumnStretch(column, 1);
    return value;
}

CustomerPage::CustomerPage(CafeSystem& system) : Page(system) {
    QPushButton* add = makeButton("New customer", "primary", "plus");
    QVBoxLayout* layout = startPage(this, "Customers", "", {add});

    search = makeSearch("Search by name, phone number or ID");
    table = new DataTable({"ID", "Name", "Phone", "Points", "Orders"}, 1);
    table->alignRight(3);
    table->alignRight(4);
    auto* left = new QVBoxLayout;
    left->setSpacing(14);
    left->addWidget(search);
    left->addWidget(table, 1);

    // The selected customer
    QFrame* card = makeCard();
    badge = new StarBadge(64);
    name = makeLabel("", "section");
    name->setWordWrap(true);
    contact = makeHint("");
    auto* names = new QVBoxLayout;
    names->setSpacing(2);
    names->addWidget(name);
    names->addWidget(contact);
    auto* top = new QHBoxLayout;
    top->setSpacing(14);
    top->addWidget(badge);
    top->addLayout(names, 1);

    auto* panel = new QFrame;
    panel->setObjectName("glaze");
    auto* facts = new QGridLayout(panel);
    facts->setContentsMargins(16, 10, 16, 10);
    facts->setVerticalSpacing(0);
    points = addFact(facts, 0, "points");
    orders = addFact(facts, 1, "orders");
    spent = addFact(facts, 2, "spent");

    history = new DataTable({"Order", "Date", "Status", "Total"}, 1);
    history->alignRight(3);
    editButton = makeButton("Edit customer", "", "edit");
    remove = makeButton("Delete customer", "quiet", "trash");
    auto* buttons = new QHBoxLayout;
    buttons->addWidget(editButton);
    buttons->addWidget(remove);
    buttons->addStretch();

    auto* details = new QVBoxLayout(card);
    details->setContentsMargins(18, 16, 18, 16);
    details->setSpacing(12);
    details->addLayout(top);
    details->addWidget(panel);
    details->addWidget(history, 1);
    details->addWidget(makeHint("Double-click an order to see its receipt."));
    details->addLayout(buttons);

    auto* body = new QHBoxLayout;
    body->setSpacing(14);
    body->addLayout(left, 5);
    body->addWidget(card, 4);
    layout->addLayout(body, 1);

    connect(search, &QLineEdit::textChanged, this, [this] { refresh(); });
    connect(table, &QTableWidget::itemSelectionChanged, this, [this] { showDetails(); });
    connect(table, &QTableWidget::cellDoubleClicked, this, [this] { edit(); });
    connect(editButton, &QPushButton::clicked, this, [this] { edit(); });
    connect(add, &QPushButton::clicked, this, [this] {
        CustomerDialog dialog(cafe, nullptr, this);
        if (dialog.exec() != QDialog::Accepted) return;
        search->clear();
        refresh();
        table->selectId(dialog.customerId());
        toast(this, "Customer saved");
    });
    connect(remove, &QPushButton::clicked, this, [this] {
        Customer* c = cafe.findCustomer(table->selectedId());
        if (!c || !confirm(this, "Delete " + qs(c->name) + "?", "Their loyalty points are lost.",
                           "Delete customer")) return;
        if (report(this, cafe.deleteCustomer(c->id))) toast(this, "The customer was deleted");
        refresh();
    });
    connect(history, &QTableWidget::cellDoubleClicked, this, [this] {
        if (Order* order = cafe.findOrder(history->selectedId())) ReceiptDialog(*order, this).exec();
    });
}

void CustomerPage::refresh() {
    int selected = table->selectedId();
    table->clearRows();
    for (Customer* c : cafe.searchCustomers(str(search->text())))
        table->addRow(c->id, {QString::number(c->id), qs(c->name), qs(c->phone),
                              QString::number(c->points), QString::number(c->orderIds.size())});
    table->selectId(selected);
    if (table->selectedId() < 0 && table->rowCount() > 0) table->selectRow(0);
    showDetails();
}

void CustomerPage::showDetails() {
    history->clearRows();
    Customer* c = cafe.findCustomer(table->selectedId());
    editButton->setEnabled(c != nullptr);
    remove->setEnabled(c != nullptr);
    badge->setLetter(c ? qs(c->name).left(1).toUpper() : QString("?"));
    name->setText(c ? qs(c->name) : QString("No customer found"));
    contact->setText(!c ? QString("Try another search.")
                        : c->email.empty() ? qs(c->phone) : qs(c->phone + "\n" + c->email));
    points->setText(c ? QString::number(c->points) : QString("0"));
    orders->setText(c ? QString::number(c->orderIds.size()) : QString("0"));

    double sum = 0;
    if (c) {
        for (auto* node = c->orderIds.getStart(); node != nullptr; node = node->link) {
            int id = node->info;
            Order* o = cafe.findOrder(id);
            if (o->paid) sum += o->bill.total();
            history->addRow(id, {QString::number(id), qs(o->dateTime), qs(o->status),
                                 qs(money(o->bill.total()))});
        }
    }
    spent->setText(qs(money(sum)));
}

void CustomerPage::edit() {
    Customer* c = cafe.findCustomer(table->selectedId());
    if (!c) return;
    if (CustomerDialog(cafe, c, this).exec() == QDialog::Accepted) toast(this, "Changes saved");
    refresh();
}

// ==================== InventoryPage ====================

// Bars are full when there is eight times as much as the warning level.
static const double FullLevel = 8;

static double partOf(const Ingredient& x) {
    if (x.reorderLevel <= 0) return x.stock > 0 ? 1 : 0;
    return x.stock / (x.reorderLevel * FullLevel);
}

InventoryPage::InventoryPage(CafeSystem& system) : Page(system) {
    QPushButton* add = makeButton("New ingredient", "primary", "plus");
    QVBoxLayout* layout = startPage(this, "Inventory", "", {add});

    filter = new Choice("chip");
    filter->add("All ingredients", 0);
    filter->add("Running low", 1);
    filter->layout()->setAlignment(Qt::AlignLeft);
    layout->addWidget(filter);
    table = new DataTable({"ID", "Ingredient", "Level", "In stock", "Warn at", "Status"}, 1);
    table->alignRight(3);
    table->alignRight(4);

    // The selected ingredient
    QFrame* card = makeCard();
    card->setFixedWidth(316);
    name = makeLabel("", "section");
    name->setWordWrap(true);
    stock = makeLabel("", "total");
    level = new LevelBar;
    warning = makeHint("");
    usedIn = makeLabel("");
    usedIn->setWordWrap(true);
    QPushButton* restock = makeButton("Add stock", "primary", "plus");
    QPushButton* waste = makeButton("Record wastage");
    QPushButton* change = makeButton("Change warning level");
    QPushButton* remove = makeButton("Delete ingredient", "quiet", "trash");
    actions = {restock, waste, change, remove};
    auto* details = new QVBoxLayout(card);
    details->setContentsMargins(18, 16, 18, 14);
    details->setSpacing(8);
    details->addWidget(name);
    details->addWidget(stock);
    details->addWidget(level);
    details->addWidget(warning);
    details->addWidget(makeDivider());
    details->addWidget(makeLabel("Used in", "strong"));
    details->addWidget(usedIn);
    details->addStretch();
    for (QPushButton* button : actions) details->addWidget(button);

    auto* row = new QHBoxLayout;
    row->setSpacing(14);
    row->addWidget(table, 1);
    row->addWidget(card);
    layout->addLayout(row, 1);

    filter->onChange = [this] { refresh(); };
    connect(table, &QTableWidget::itemSelectionChanged, this, [this] { showDetails(); });
    connect(table, &QTableWidget::cellDoubleClicked, this, [this] { changeStock(true); });
    connect(restock, &QPushButton::clicked, this, [this] { changeStock(true); });
    connect(waste, &QPushButton::clicked, this, [this] { changeStock(false); });
    connect(change, &QPushButton::clicked, this, [this] { changeWarningLevel(); });
    connect(remove, &QPushButton::clicked, this, [this] { deleteSelected(); });
    connect(add, &QPushButton::clicked, this, [this] {
        if (IngredientDialog(cafe, this).exec() == QDialog::Accepted) toast(this, "Ingredient saved");
        refresh();
    });
}

void InventoryPage::refresh() {
    int selected = table->selectedId();
    table->clearRows();
    for (Ingredient* x : cafe.listIngredients(filter->current() == 1)) {
        table->addRow(x->id, {QString::number(x->id), qs(x->name), QString(26, ' '),
                              qs(number(x->stock) + " " + x->unit),
                              qs(number(x->reorderLevel) + " " + x->unit), x->isLow() ? "Low" : "OK"});
        table->setLevel(table->rowCount() - 1, 2, partOf(*x), x->isLow());
    }
    table->selectId(selected);
    if (table->selectedId() < 0 && table->rowCount() > 0) table->selectRow(0);
    showDetails();
}

void InventoryPage::showDetails() {
    Ingredient* x = cafe.findIngredient(table->selectedId());
    for (QPushButton* button : actions) button->setEnabled(x != nullptr);
    if (!x) {
        name->setText("Nothing to show");
        stock->setText("");
        warning->setText("No ingredient is running low.");
        usedIn->setText("");
        level->setLevel(0, 0);
        return;
    }
    name->setText(qs(x->name));
    stock->setText(qs(number(x->stock) + " " + x->unit));
    level->setLevel(partOf(*x), x->reorderLevel > 0 ? 1 / FullLevel : 0);
    warning->setText(QString(x->isLow() ? "At or below the warning level of %1 %2."
                                        : "The mark shows the warning level, %1 %2.")
                         .arg(qs(number(x->reorderLevel)), qs(x->unit)));

    QStringList names;
    std::vector<MenuItem*> allItems;
    cafe.menuTree().inorder(allItems);
    for (MenuItem* item : allItems) {
        for (auto* node = item->recipe.getStart(); node != nullptr; node = node->link) {
            if (node->info.ingredientId == x->id) names << qs(item->name);
        }
    }
    usedIn->setText(names.isEmpty() ? QString("No menu item") : names.join(", "));
}

void InventoryPage::changeStock(bool adding) {
    Ingredient* x = cafe.findIngredient(table->selectedId());
    if (!x) return;
    if (StockDialog(cafe, *x, adding, this).exec() == QDialog::Accepted)
        toast(this, QString("%1: %2 %3 in stock").arg(qs(x->name), qs(number(x->stock)), qs(x->unit)));
    refresh();
}

void InventoryPage::changeWarningLevel() {
    Ingredient* x = cafe.findIngredient(table->selectedId());
    if (!x) return;
    double value = x->reorderLevel;
    if (askNumber(this, "Warning level for " + qs(x->name), "Warn when at or below", qs(x->unit), value) &&
        report(this, cafe.updateReorderLevel(x->id, value)))
        toast(this, "Warning level saved");
    refresh();
}

void InventoryPage::deleteSelected() {
    Ingredient* x = cafe.findIngredient(table->selectedId());
    if (!x || !confirm(this, "Delete " + qs(x->name) + "?", "Its stock history is deleted too.",
                       "Delete ingredient")) return;
    if (report(this, cafe.deleteIngredient(x->id))) toast(this, "The ingredient was deleted");
    refresh();
}

// ==================== ReportPage ====================

enum ReportKind { DailySales, PopularItems, OrderList, CustomerSpending, StockHistory };

static const QStringList KindNames = {"Daily sales", "Popular items", "Orders",
                                      "Customer spending", "Stock history"};

ReportPage::ReportPage(CafeSystem& system, Database& database) : Page(system), db(database) {
    QPushButton* exportButton = makeButton("Export to CSV", "", "save");
    QVBoxLayout* layout = startPage(this, "Reports", "", {exportButton});

    kind = new Choice("listChoice", true);
    for (int i = 0; i < KindNames.size(); i++) kind->add(KindNames[i], i);
    QFrame* menu = makeCard();
    menu->setFixedWidth(200);
    auto* menuLayout = new QVBoxLayout(menu);
    menuLayout->setContentsMargins(10, 10, 10, 10);
    menuLayout->addWidget(kind);
    menuLayout->addStretch();

    heading = makeLabel("", "section");
    status = new QComboBox;
    status->addItem("All statuses", "%");
    for (const char* name : {"Pending", "Preparing", "Ready", "Completed"}) status->addItem(name, name);
    from = new QDateEdit(QDate::currentDate().addDays(-14));
    to = new QDateEdit(QDate::currentDate());
    for (QDateEdit* box : {from, to}) {
        box->setCalendarPopup(true);
        box->setDisplayFormat("dd MMM yyyy");
        box->setMinimumWidth(140);
    }
    filters = new QWidget;
    auto* filterRow = new QHBoxLayout(filters);
    filterRow->setContentsMargins(0, 0, 0, 0);
    filterRow->setSpacing(10);
    filterRow->addWidget(status);
    filterRow->addWidget(makeLabel("From"));
    filterRow->addWidget(from);
    filterRow->addWidget(makeLabel("to"));
    filterRow->addWidget(to);
    auto* top = new QHBoxLayout;
    top->addWidget(heading, 1);
    top->addWidget(filters);

    chart = new BarChart(false);
    chart->setFixedHeight(168);
    chartCard = makeCard();
    auto* chartLayout = new QVBoxLayout(chartCard);
    chartLayout->setContentsMargins(16, 10, 16, 8);
    chartLayout->addWidget(chart);

    source = makeHint("");
    table = new QTableWidget;
    styleTable(table);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    auto* right = new QVBoxLayout;
    right->setSpacing(12);
    right->addLayout(top);
    right->addWidget(chartCard);
    right->addWidget(table, 1);
    right->addWidget(source);
    auto* row = new QHBoxLayout;
    row->setSpacing(16);
    row->addWidget(menu);
    row->addLayout(right, 1);
    layout->addLayout(row, 1);

    kind->onChange = [this] { refresh(); };
    connect(status, &QComboBox::currentIndexChanged, this, [this] { refresh(); });
    connect(from, &QDateEdit::dateChanged, this, [this] { refresh(); });
    connect(to, &QDateEdit::dateChanged, this, [this] { refresh(); });
    connect(exportButton, &QPushButton::clicked, this, [this] { exportCsv(); });
    connect(table, &QTableWidget::cellDoubleClicked, this, [this](int row, int) {
        if (kind->current() != OrderList) return;
        if (Order* order = cafe.findOrder(table->item(row, 0)->text().toInt()))
            ReceiptDialog(*order, this).exec();
    });
}

void ReportPage::refresh() {
    int selected = kind->current();
    heading->setText(KindNames[selected]);
    bool usesDates = selected == DailySales || selected == OrderList;
    filters->setVisible(usesDates);
    status->setVisible(selected == OrderList);

    QString first = from->date().toString("yyyy-MM-dd");
    QString last = to->date().toString("yyyy-MM-dd");
    QString note;
    try {
        switch (selected) {
            case DailySales:
                current = db.dailySales(first, last);
                note = "SQL view vw_DailySales. Only paid orders are counted.";
                break;
            case PopularItems:
                current = db.popularItems();
                note = "SQL view vw_PopularItems.";
                break;
            case OrderList:
                current = db.ordersBetween(first, last, status->currentData().toString());
                note = "SQL view vw_OrderSummary. Double-click an order to see its receipt.";
                break;
            case CustomerSpending:
                current = db.customerSpending();
                note = "SQL view vw_CustomerSpending.";
                break;
            default:
                current = db.inventoryLog();
                note = "Table InventoryLog, the latest 200 changes.";
        }
    } catch (const DbError& e) {
        current = ReportTable();
        note = e.what();
    }
    if (current.rows.empty() && !current.headers.isEmpty()) note = "Nothing to show for this choice.";
    source->setText(note);
    showChart();

    table->clear();
    table->setColumnCount(static_cast<int>(current.headers.size()));
    table->setRowCount(static_cast<int>(current.rows.size()));
    table->setHorizontalHeaderLabels(current.headers);
    for (int col = 0; col < table->columnCount(); col++) {
        const QString header = current.headers[col];
        Qt::Alignment side = Qt::AlignLeft;
        table->horizontalHeader()->setSectionResizeMode(
            col, header == "Date" || header == "Customer" ? QHeaderView::ResizeToContents
                                                          : QHeaderView::Stretch);
        for (int row = 0; row < table->rowCount(); row++) {
            QString text = current.rows[row][col];
            bool isNumber = false;
            double value = text.toDouble(&isNumber);
            if (isNumber && header != "Phone" && header != "Order") {
                text = qs(number(value));               // 450.00 becomes 450
                if (header.endsWith("(Rs)")) text = qs(money(value)).mid(3);    // 11184 becomes 11,184
                side = Qt::AlignRight;
            }
            auto* cell = new QTableWidgetItem(text);
            cell->setTextAlignment(side | Qt::AlignVCenter);
            table->setItem(row, col, cell);
        }
        table->horizontalHeaderItem(col)->setTextAlignment(side | Qt::AlignVCenter);
    }
}

// Daily sales, popular items and customer spending also get a bar chart.
void ReportPage::showChart() {
    std::vector<BarChart::Bar> bars;
    const std::vector<QStringList>& rows = current.rows;
    switch (kind->current()) {
        case DailySales:                            // the newest day is the first row
            for (size_t i = 0; i < rows.size() && i < 31; i++) {
                double value = rows[i][2].toDouble();
                QString day = QDate::fromString(rows[i][0], "yyyy-MM-dd").toString("d MMM");
                bars.insert(bars.begin(), {day, value, qs(money(value))});
            }
            break;
        case PopularItems:
            for (size_t i = 0; i < rows.size() && i < 8; i++)
                bars.push_back({rows[i][0], rows[i][2].toDouble(), rows[i][2] + " sold"});
            break;
        case CustomerSpending:
            for (size_t i = 0; i < rows.size() && i < 8; i++)
                bars.push_back({rows[i][0], rows[i][3].toDouble(), qs(money(rows[i][3].toDouble()))});
            break;
        default: break;
    }
    chart->setBars(bars);
    chartCard->setVisible(!bars.empty());
}

void ReportPage::exportCsv() {
    QString folder = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    QString name = KindNames[kind->current()].toLower().replace(' ', '_') + ".csv";
    QString path = QFileDialog::getSaveFileName(this, "Export report", QDir(folder).filePath(name),
                                                "CSV files (*.csv)");
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        showMessage(this, "The file could not be saved: " + file.errorString());
        return;
    }
    QTextStream out(&file);
    out.setGenerateByteOrderMark(true);             // so Excel reads it as UTF-8
    auto writeRow = [&](const QStringList& cells) {
        QStringList quoted;
        for (QString cell : cells) quoted << '"' + cell.replace("\"", "\"\"") + '"';
        out << quoted.join(',') << "\n";
    };
    writeRow(current.headers);
    for (const QStringList& row : current.rows) writeRow(row);
    toast(this, "Report exported");
}
