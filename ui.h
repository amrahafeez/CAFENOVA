// Declarations of everything on screen (Qt).
#ifndef UI_H
#define UI_H
#include <stdio.h>
#include <QLabel>
#include <QLineEdit>
#include <QPalette>
#include <QPushButton>
#include <QString>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QWidget>
#include <functional>
#include <string>
#include <QButtonGroup>
#include <QFrame>
#include <vector>
#include <QDialog>
#include <QHBoxLayout>
#include <QListWidget>
#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QGridLayout>
#include <QSpinBox>
#include <QMainWindow>
#include <QStackedWidget>
#include "cafe.h"

// ==================== Ui ====================

// Small pieces shared by all screens, so every screen looks the same.
// The style sheet is in Style.cpp, the custom-drawn widgets are in Widgets.h
// and the pop-up windows in Popup.h.

// The screens, in the same order as the menu on the left.
enum PageId { DashboardScreen, OrderScreen, KitchenScreen, MenuScreen,
              CustomerScreen, InventoryScreen, ReportScreen };

// Every screen is a Page. refresh() is called each time the screen is opened.
class Page : public QWidget {
public:
    explicit Page(CafeSystem& system) : cafe(system) {}
    virtual void refresh() = 0;
    std::function<void(PageId)> goTo;     // opens another screen, set by MainWindow

protected:
    CafeSystem& cafe;
};

// A read-only table. Each row remembers an ID, so a click can be matched to an
// item in the trees. A column called "Status" is drawn as coloured pills.
class DataTable : public QTableWidget {
public:
    // stretchColumn is the column that takes up the spare width.
    DataTable(const QStringList& headers, int stretchColumn);

    void clearRows() { setRowCount(0); }
    void addRow(int id, const QStringList& cells, const QColor& color = QColor());
    void alignRight(int column);          // for numbers; call before adding rows
    void setLevel(int row, int column, double part, bool low);   // a bar, part is 0..1
    int selectedId() const;               // -1 if no row is selected
    void selectId(int id);

private:
    QList<int> rightColumns;
};

// Gives any table the same look as DataTable.
void styleTable(QTableWidget* table);

inline QString qs(const std::string& text) { return QString::fromStdString(text); }
inline std::string str(const QString& text) { return text.toStdString(); }

QString appStyle();                                        // the style sheet
QPalette appPalette();

// A label with one of the style names used in Style.cpp, e.g. "title", "hint".
QLabel* makeLabel(const QString& text, const QString& style = "");
QLabel* makeHint(const QString& text);                     // grey, and wraps
// style: "" (white), "primary", "danger", "accent" or "quiet"
QPushButton* makeButton(const QString& text, const QString& style = "", const QString& icon = "");
QLineEdit* makeSearch(const QString& placeholder);

// Starts a screen: the title on the left and buttons on the right.
QVBoxLayout* startPage(Page* page, const QString& title, const QString& hint,
                       const QList<QPushButton*>& actions = {});

// An icon from the icons folder in any colour, and a full-colour picture.
QPixmap icon(const QString& name, const QColor& color, int size);
QPixmap picture(const QString& name, int size);
// The picture that suits a menu item best.
QString pictureFor(const MenuItem& item, const CafeSystem& cafe);

namespace Colors {
const QColor Night("#12245c");          // the dark blue of the side menu
const QColor Cobalt("#1f43b0");         // buttons and selected things
const QColor Turquoise("#0b7d84");
const QColor Saffron("#f2a81d");        // the star
const QColor Line("#d5deef");
const QColor Ink("#16213f");
const QColor Muted("#556080");
const QColor Warning("#935600");
const QColor Danger("#c0273a");
}  // namespace Colors

// ==================== Widgets ====================

// Widgets that the program draws itself.

// The eight-pointed star of the logo: two squares, one turned by 45 degrees.
void drawStar(QPainter& painter, QPointF center, double radius, const QColor& color);

// A dark blue panel with a pattern of star tiles (side menu and dashboard).
class TilePanel : public QFrame {
public:
    explicit TilePanel(int cornerRadius) : radius(cornerRadius) {}

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    int radius;
};

// A star with an icon or a letter in the middle.
class StarBadge : public QWidget {
public:
    explicit StarBadge(int size, const QColor& color = Colors::Saffron);
    void setIcon(const QString& name, const QColor& color);
    void setLetter(const QString& text) { letter = text; update(); }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QColor color;
    QPixmap image;
    QString letter;
};

// A row (or column) of buttons where exactly one is chosen.
class Choice : public QWidget {
public:
    // style is "chip", "segment" or "listChoice"
    explicit Choice(const QString& style, bool vertical = false);
    void add(const QString& text, int value, const QString& iconName = "");
    int current() const { return group->checkedId(); }
    void setCurrent(int value);
    std::function<void()> onChange;              // called when the user clicks

private:
    QString style;
    QButtonGroup* group;
};

// A quantity with a minus and a plus button.
class Stepper : public QWidget {
public:
    Stepper(int value, int maximum);
    int value() const { return number; }
    void setValue(int value);
    std::function<void(int change)> onStep;      // called after a button was pressed

private:
    int number = 1, maximum;
    QLabel* label;
    QPushButton *minus, *plus;
};

// A simple bar chart. One bar can be highlighted, for example today.
class BarChart : public QWidget {
public:
    struct Bar {
        QString name;                            // below the bar
        double value = 0;
        QString text;                            // above the bar
    };
    explicit BarChart(bool onDark) : dark(onDark) {}
    void setBars(const std::vector<Bar>& newBars, int highlighted = -1);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    bool dark;
    int highlight = -1;
    std::vector<Bar> bars;
};

// A level from empty to full, with a mark at the warning level.
class LevelBar : public QWidget {
public:
    LevelBar() { setFixedHeight(22); }
    void setLevel(double newPart, double newMark) { part = newPart; mark = newMark; update(); }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    double part = 0, mark = 0;                   // 0 is empty, 1 is full
};

QFrame* makeCard();                              // a white panel
QFrame* makeDivider();
void clearLayout(QLayout* layout);               // removes everything inside it

// ==================== Popup ====================

// The base of every pop-up window: a white panel without the Windows frame, a
// star with an icon, a title and a close button. While it is open, the window
// behind it is dimmed. It can be moved by dragging, and Esc closes it.
class Popup : public QDialog {
public:
    enum class Tone { Normal, Question, Problem };
    Popup(const QString& title, const QString& iconName, QWidget* parent, Tone tone = Tone::Normal);

    static const int Shadow = 18;               // empty space around the panel

protected:
    QVBoxLayout* body;                          // put the content here
    QHBoxLayout* footer;                        // and the buttons here

    // Adds Cancel and a main button. Enter presses the main button.
    void addButtons(QPushButton* main, const QString& cancelText = "Cancel");
    // Adds a caption with an input box under it.
    void addField(const QString& caption, QWidget* input);

    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    QWidget* dimmer = nullptr;
};

// Shows the message if the action failed. Returns true if it worked.
bool report(QWidget* parent, const Result& result);
void showMessage(QWidget* parent, const QString& text);
bool confirm(QWidget* parent, const QString& title, const QString& text, const QString& yesText);

// Ask for one value. They return false if the user cancels.
bool askNumber(QWidget* parent, const QString& title, const QString& caption,
               const QString& unit, double& value);
bool askText(QWidget* parent, const QString& title, const QString& message,
             const QString& caption, const QString& yesText, QString& value);

// A short note at the bottom of the window that disappears by itself.
void toast(QWidget* anyWidget, const QString& text);

// ==================== MenuGrid ====================

// The menu as a grid of picture tiles, used on the New order screen.
// Clicking a tile opens the item, clicking its + adds one straight away.
class MenuGrid : public QListWidget {
public:
    MenuGrid();
    void showItems(const std::vector<MenuItem*>& items, const CafeSystem& cafe);
    int firstId() const;                         // 0 if nothing is shown

    std::function<void(int itemId)> onOpen;
    std::function<void(int itemId)> onAddOne;

protected:
    void resizeEvent(QResizeEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
};

// ==================== Dialogs ====================

// The pop-up forms. Each form stays open until the save works or the user
// cancels, so nothing typed is lost when a check fails.

class ReceiptDialog : public Popup {
public:
    ReceiptDialog(const Order& order, QWidget* parent, const QString& title = "");
    static QString receiptText(const Order& order);
};

class AddToCartDialog : public Popup {              // size, quantity and note
public:
    AddToCartDialog(CafeSystem& cafe, const MenuItem& item, QWidget* parent);
    OrderItem line() const { return chosen; }

private:
    OrderItem chosen;
};

class CustomerDialog : public Popup {               // add or edit
public:
    CustomerDialog(CafeSystem& cafe, const Customer* existing, QWidget* parent);
    int customerId() const { return id; }

private:
    int id = 0;
};

class CustomerPicker : public Popup {               // used on the New order screen
public:
    CustomerPicker(CafeSystem& cafe, QWidget* parent);
    int customerId() const { return id; }

private:
    int id = 0;
};

class MenuItemDialog : public Popup {               // add or edit, with the recipe
public:
    MenuItemDialog(CafeSystem& cafe, const MenuItem* existing, QWidget* parent);

private:
    CafeSystem& cafe;
    MenuItem item;
    DataTable* recipeTable;

    void showRecipe();
};

class IngredientDialog : public Popup {
public:
    IngredientDialog(CafeSystem& cafe, QWidget* parent);
};

class StockDialog : public Popup {                  // add stock or record wastage
public:
    StockDialog(CafeSystem& cafe, const Ingredient& ingredient, bool adding, QWidget* parent);
};

// ==================== Pages ====================

// The screens of the program, one class each.

class DashboardPage : public Page {
public:
    DashboardPage(CafeSystem& cafe, Database& db);
    void refresh() override;

private:
    Database& db;
    QLabel *sales, *waiting, *unpaid, *lowStock;
    BarChart* week;
    QVBoxLayout* bestSellers;
    QListWidget* activity;
    DataTable* lowTable;

    QLabel* addStat(QHBoxLayout* row, const QString& iconName, const QString& caption, PageId target);
    void showWeek();
};

class OrderPage : public Page {
public:
    explicit OrderPage(CafeSystem& cafe);
    void refresh() override;

private:
    Cart cart;
    int customerId = 0;                 // 0 means walk-in

    // Left side: the menu
    QLineEdit* search;
    Choice* category;
    QComboBox* sort;
    MenuGrid* grid;

    // Right side: the cart
    StarBadge* customerBadge;
    QLabel *customerName, *customerPoints;
    QPushButton *walkIn, *undo, *clear, *place;
    QVBoxLayout* cartLines;
    QWidget* pointsRow;
    QSpinBox* points;
    QCheckBox *priority, *paid;
    Choice* method;
    QLabel *bill, *earned, *total;

    QWidget* makeCartPanel();
    void showMenu();
    void showCart();
    QWidget* makeCartLine(int index, const OrderItem& line);
    void chooseOptions(int itemId);     // opens the pop-up with size and note
    void addOne(int itemId);            // adds one Regular straight away
    void addLine(const OrderItem& line);
    void changeQuantity(int index, int change);
    void placeOrder();
};

class KitchenPage : public Page {
public:
    explicit KitchenPage(CafeSystem& cafe);
    void refresh() override;

private:
    QPushButton* startNext;
    QLabel* counts[3];
    QVBoxLayout* columns[3];            // Waiting, Preparing, Ready

    void fillColumn(int index, const std::vector<Order*>& orders, const QString& emptyText);
    QWidget* makeTicket(const Order& order);
};

class MenuPage : public Page {
public:
    explicit MenuPage(CafeSystem& cafe);
    void refresh() override;

private:
    QLineEdit* search;
    Choice* category;
    QComboBox* sort;
    QSpinBox *minPrice, *maxPrice;
    QLabel* count;
    DataTable* table;

    // The panel on the right with the selected item
    QLabel *image, *name, *price, *description, *facts, *recipe;
    QPushButton *editButton, *toggle, *remove;

    void showDetails();
    void edit();
};

class CustomerPage : public Page {
public:
    explicit CustomerPage(CafeSystem& cafe);
    void refresh() override;

private:
    QLineEdit* search;
    DataTable *table, *history;
    StarBadge* badge;
    QLabel *name, *contact, *points, *orders, *spent;
    QPushButton *editButton, *remove;

    void showDetails();
    void edit();
};

class InventoryPage : public Page {
public:
    explicit InventoryPage(CafeSystem& cafe);
    void refresh() override;

private:
    Choice* filter;
    DataTable* table;
    QLabel *name, *stock, *warning, *usedIn;
    LevelBar* level;
    QList<QPushButton*> actions;        // all need a selected ingredient

    void showDetails();
    void changeStock(bool adding);
    void changeWarningLevel();
    void deleteSelected();
};

class ReportPage : public Page {
public:
    ReportPage(CafeSystem& cafe, Database& db);
    void refresh() override;

private:
    Database& db;
    Choice* kind;
    QComboBox* status;
    QDateEdit *from, *to;
    QWidget* filters;
    QFrame* chartCard;
    BarChart* chart;
    QLabel *heading, *source;
    QTableWidget* table;
    ReportTable current;

    void showChart();
    void exportCsv();
};

// Fills a row of buttons with "All" and the categories, and a box with the sort orders.
void fillCategories(Choice* choice, const CafeSystem& cafe);
void fillSortOptions(QComboBox* box);

// ==================== MainWindow ====================

// The main window: a menu on the left and one screen at a time on the right.
class MainWindow : public QMainWindow {
public:
    MainWindow(CafeSystem& cafe, Database& db);
    void openPage(int index);

private:
    QStackedWidget* pages;
    QButtonGroup* buttons;

    void addPage(QVBoxLayout* menu, const QString& name, const QString& iconName, Page* page);
};

#endif
