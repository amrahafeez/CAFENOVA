// Colours, buttons, tables, popups and forms (Qt).
#include <stdio.h>
#include <QAction>
#include <QApplication>
#include <QFile>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QPainter>
#include <QStyledItemDelegate>
#include <QSvgRenderer>
#include <QPainterPath>
#include <algorithm>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPropertyAnimation>
#include <QTimer>
#include <QWindow>
#include <QKeyEvent>
#include <QScrollBar>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFileDialog>
#include <QGridLayout>
#include <QScrollArea>
#include <QStandardPaths>
#include <QTextStream>
#include "ui.h"

// ==================== Style ====================

// The whole look of the program. Widgets pick a rule by their object name, for
// example makeLabel("Menu", "title") uses the rule #title.
// The colours come from Multani blue pottery: cobalt, turquoise and saffron.

QPalette appPalette() {
    QPalette light(QColor("#ffffff"), QColor("#f3f6fc"));
    light.setColor(QPalette::Base, Qt::white);
    light.setColor(QPalette::Text, Colors::Ink);
    light.setColor(QPalette::WindowText, Colors::Ink);
    light.setColor(QPalette::PlaceholderText, QColor("#6b7694"));
    light.setColor(QPalette::Highlight, Colors::Cobalt);
    light.setColor(QPalette::HighlightedText, Qt::white);
    return light;
}

QString appStyle() {
    return QString(R"(
* { font-family: "Segoe UI"; font-size: 10pt; color: #16213f; }
QMainWindow { background: #f3f6fc; }
QToolTip { background: #12245c; color: #ffffff; border: none; padding: 5px 8px; }

/* ---- side menu ---- */
#rail QToolButton {
    background: transparent; color: #c9d5f5; border: none; border-radius: 10px;
    font-size: 9pt; padding: 6px 0 4px 0;
}
#rail QToolButton:hover { background: #1d3478; color: #ffffff; }
#rail QToolButton:focus { border: 1px solid #8ea6e6; }
#rail QToolButton:checked { background: #f2a81d; color: #12245c; font-weight: 600; }

/* ---- text ---- */
#title { font-family: "Bahnschrift"; font-size: 21pt; font-weight: 600; }
#section { font-family: "Bahnschrift"; font-size: 13pt; font-weight: 600; }
#strong { font-weight: 600; }
#hint { color: #556080; }
#number { font-family: "Bahnschrift"; font-size: 19pt; font-weight: 600; }
#price { font-family: "Bahnschrift"; font-size: 15pt; font-weight: 600; color: #1f43b0; }
#total { font-family: "Bahnschrift"; font-size: 22pt; font-weight: 600; }
#unpaid { color: #c0273a; font-weight: 600; }
#badge {
    background: #f2a81d; color: #12245c; border-radius: 10px; padding: 2px 10px;
    font-size: 9pt; font-weight: 600;
}
#onDark { color: #c9d5f5; font-size: 11pt; }
#heroNumber { color: #ffffff; font-family: "Bahnschrift"; font-size: 36pt; font-weight: 600; }

/* ---- panels ---- */
#card { background: #ffffff; border: 1px solid #d5deef; border-radius: 12px; }
#glaze { background: #eaf0fa; border: none; border-radius: 10px; }
#divider { background: #e1e8f4; max-height: 1px; min-height: 1px; border: none; }

/* ---- buttons ---- */
QPushButton {
    background: #ffffff; border: 1px solid #b9c6e0; border-radius: 8px; padding: 8px 15px;
}
QPushButton:hover { background: #eaf0fa; border-color: #8ea6e6; }
QPushButton:pressed { background: #dbe5f7; }
QPushButton:focus { border: 2px solid #1f43b0; padding: 7px 14px; }
QPushButton:disabled { color: #8f9ab5; background: #f3f6fc; border-color: #dde4f1; }
#primary { background: #1f43b0; color: #ffffff; border: 1px solid #1f43b0; font-weight: 600; }
#primary:hover { background: #18368f; }
#primary:pressed { background: #12245c; }
#primary:focus { border: 2px solid #f2a81d; }
#primary:disabled { background: #b5c3e6; border-color: #b5c3e6; color: #ffffff; }
#danger { background: #c0273a; color: #ffffff; border: 1px solid #c0273a; font-weight: 600; }
#danger:hover { background: #9f1c2d; }
#danger:focus { border: 2px solid #16213f; }
#accent { background: #f2a81d; color: #12245c; border: 1px solid #f2a81d; font-weight: 600; }
#accent:hover { background: #ffbb3b; }
#accent:focus { border: 2px solid #ffffff; }
#quiet { background: transparent; border: 1px solid transparent; padding: 6px 10px; }
#quiet:hover { background: #eaf0fa; }
#quiet:focus { border: 2px solid #1f43b0; padding: 5px 9px; }
#quiet:disabled { color: #8f9ab5; background: transparent; }
#stat { border: 1px solid #d5deef; border-radius: 12px; padding: 0; }
#stat:hover { border: 1px solid #1f43b0; background: #ffffff; }
#stat:focus { border: 2px solid #1f43b0; padding: 0; }
#place {
    background: #1f43b0; color: #ffffff; border: none; border-radius: 10px;
    font-family: "Bahnschrift"; font-size: 13pt; font-weight: 600; padding: 13px;
}
#place:hover { background: #18368f; }
#place:focus { border: 2px solid #f2a81d; padding: 11px; }
#place:disabled { background: #b5c3e6; color: #ffffff; }
#round { background: #eaf0fa; border: 1px solid #eaf0fa; border-radius: 14px; padding: 0; }
#round:hover { background: #d3dff6; }
#round:focus { border: 2px solid #1f43b0; padding: 0; }
#round:disabled { background: #f3f6fc; }
)") + QString(R"(
/* ---- one choice out of a few ---- */
#chip { border-radius: 14px; padding: 6px 11px; border: 1px solid #c8d3e8; }
#chip:checked { background: #12245c; color: #ffffff; border-color: #12245c; }
#chip:focus { border: 2px solid #f2a81d; padding: 5px 10px; }
#segment { border-radius: 8px; padding: 7px 12px; border: 1px solid #c8d3e8; }
#segment:checked { background: #dfe7fb; color: #18368f; border: 1px solid #1f43b0; }
#segment:focus { border: 2px solid #1f43b0; padding: 6px 11px; }
#listChoice { border: none; border-radius: 8px; padding: 11px 14px; text-align: left; background: transparent; }
#listChoice:hover { background: #eaf0fa; }
#listChoice:checked { background: #dfe7fb; color: #18368f; }
#listChoice:focus { border: 2px solid #1f43b0; padding: 9px 12px; }

/* ---- input boxes ---- */
QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QDateEdit {
    background: #ffffff; border: 1px solid #b9c6e0; border-radius: 8px;
    padding: 6px 9px; min-height: 22px; selection-background-color: #1f43b0;
    selection-color: #ffffff;
}
QLineEdit:hover, QComboBox:hover, QSpinBox:hover, QDoubleSpinBox:hover, QDateEdit:hover {
    border-color: #8ea6e6;
}
QLineEdit:focus, QComboBox:focus { border: 2px solid #1f43b0; padding: 5px 8px; }
QAbstractSpinBox { padding-right: 24px; }
QSpinBox:focus, QDoubleSpinBox:focus, QDateEdit:focus {
    border: 2px solid #1f43b0; padding: 5px 23px 5px 8px;
}
QDateEdit:disabled, QSpinBox:disabled { color: #8f9ab5; background: #f3f6fc; }
QComboBox::drop-down { border: none; width: 28px; }
QComboBox::down-arrow { image: url(:/icons/arrow_down.svg); width: 12px; height: 12px; }
QAbstractSpinBox::up-button, QAbstractSpinBox::down-button {
    subcontrol-origin: border; width: 22px; border: none; background: transparent;
}
QAbstractSpinBox::up-button { subcontrol-position: top right; margin-top: 4px; }
QAbstractSpinBox::down-button { subcontrol-position: bottom right; margin-bottom: 4px; }
QAbstractSpinBox::up-arrow { image: url(:/icons/arrow_up.svg); width: 10px; height: 10px; }
QAbstractSpinBox::down-arrow { image: url(:/icons/arrow_down.svg); width: 10px; height: 10px; }
QDateEdit::drop-down {
    subcontrol-origin: border; subcontrol-position: center right; border: none; width: 28px;
}
QDateEdit::down-arrow { image: url(:/icons/arrow_down.svg); width: 12px; height: 12px; }
QComboBox QAbstractItemView {
    background: #ffffff; border: 1px solid #b9c6e0; outline: none;
    selection-background-color: #dfe7fb; selection-color: #16213f;
}
QComboBox QAbstractItemView::item { min-height: 32px; padding: 0 8px; }
QCheckBox { spacing: 8px; }
QCheckBox::indicator {
    width: 18px; height: 18px; border: 1px solid #8e9cbd; border-radius: 5px; background: #ffffff;
}
QCheckBox::indicator:hover, QCheckBox::indicator:focus { border: 1px solid #1f43b0; background: #eaf0fa; }
QCheckBox::indicator:checked {
    background: #1f43b0; border: 1px solid #1f43b0; image: url(:/icons/check_white.svg);
}
QCalendarWidget QWidget#qt_calendar_navigationbar { background: #12245c; }
QCalendarWidget QToolButton { color: #ffffff; background: transparent; border: none; padding: 6px; }

/* ---- tables and lists ---- */
QTableWidget, QListWidget {
    background: #ffffff; border: 1px solid #d5deef; border-radius: 12px; outline: none;
    selection-background-color: #dfe7fb; selection-color: #16213f;
}
#plain { border: none; background: transparent; }
#plain::item { padding: 6px 0; }
QTableWidget::item { padding: 0 8px; border: none; }
QTableWidget::item:selected { background: #dfe7fb; }
QHeaderView { background: transparent; }
QHeaderView::section {
    background: #f3f6fc; color: #556080; font-size: 9pt; border: none;
    border-bottom: 1px solid #d5deef; padding: 9px 10px;
}
QHeaderView::section:first { border-top-left-radius: 11px; }
QHeaderView::section:last { border-top-right-radius: 11px; }
QScrollArea, #scrollBody { background: transparent; border: none; }
QScrollBar:vertical { background: transparent; width: 12px; margin: 3px; }
QScrollBar:horizontal { background: transparent; height: 12px; margin: 3px; }
QScrollBar::handle { background: #bcc8e0; border-radius: 3px; min-height: 30px; min-width: 30px; }
QScrollBar::handle:hover { background: #8e9cbd; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }

/* ---- pop-ups ---- */
#popupTitle { font-family: "Bahnschrift"; font-size: 16pt; font-weight: 600; }
#popupText { font-size: 11pt; }
#fieldName { font-weight: 600; font-size: 9pt; }
#toast { background: #12245c; border-radius: 10px; }
#toast QLabel { color: #ffffff; }
)");
}

// ==================== Ui ====================

// ------------------------------------------------------------------ tables

static const int LevelRole = Qt::UserRole + 1;
static const int LowRole = Qt::UserRole + 2;

// The text and background colour of a status pill.
static QPair<QColor, QColor> pillColors(const QString& status) {
    if (status == "Low" || status == "Preparing") return {QColor("#7d4900"), QColor("#fdeac4")};
    if (status == "Pending") return {Colors::Cobalt, QColor("#dfe7fb")};
    if (status == "Not available") return {Colors::Muted, QColor("#e6eaf2")};
    return {QColor("#07656b"), QColor("#d5f0ef")};          // OK, Available, Ready, Completed
}

// Draws the cells: a thin line under each row, status pills and level bars.
class TableDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override {
        QVariant level = index.data(LevelRole);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        if (!isStatus(index) && !level.isValid()) {
            QStyledItemDelegate::paint(painter, option, index);
        } else {
            if (option.state & QStyle::State_Selected) painter->fillRect(option.rect, QColor("#dfe7fb"));
            QRect cell = option.rect.adjusted(8, 0, -8, 0);
            if (isStatus(index)) paintPill(painter, cell, index.data().toString(), option.fontMetrics);
            else paintLevel(painter, cell, level.toDouble(), index.data(LowRole).toBool());
        }
        painter->setPen(QColor("#e6ecf6"));
        painter->drawLine(option.rect.bottomLeft(), option.rect.bottomRight());
        painter->restore();
    }

    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override {
        return QStyledItemDelegate::sizeHint(option, index) + QSize(isStatus(index) ? 24 : 6, 0);
    }

private:
    static bool isStatus(const QModelIndex& index) {
        return index.model()->headerData(index.column(), Qt::Horizontal).toString() == "Status";
    }

    static void paintPill(QPainter* painter, const QRect& cell, const QString& text,
                          const QFontMetrics& metrics) {
        QRect pill(cell.left(), cell.center().y() - 12, metrics.horizontalAdvance(text) + 20, 25);
        painter->setPen(Qt::NoPen);
        painter->setBrush(pillColors(text).second);
        painter->drawRoundedRect(pill, 12, 12);
        painter->setPen(pillColors(text).first);
        painter->drawText(pill, Qt::AlignCenter, text);
    }

    static void paintLevel(QPainter* painter, const QRect& cell, double part, bool low) {
        QRectF bar(cell.left(), cell.center().y() - 3, cell.width(), 7);
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor("#e1e8f4"));
        painter->drawRoundedRect(bar, 3.5, 3.5);
        bar.setWidth(qMax(7.0, bar.width() * part));
        painter->setBrush(low ? Colors::Danger : Colors::Turquoise);
        painter->drawRoundedRect(bar, 3.5, 3.5);
    }
};

void styleTable(QTableWidget* table) {
    table->setItemDelegate(new TableDelegate(table));
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setShowGrid(false);
    table->setWordWrap(false);
    table->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    table->verticalHeader()->hide();
    table->verticalHeader()->setDefaultSectionSize(42);
    table->horizontalHeader()->setHighlightSections(false);
    table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
}

DataTable::DataTable(const QStringList& headers, int stretchColumn) {
    setColumnCount(static_cast<int>(headers.size()));
    setHorizontalHeaderLabels(headers);
    styleTable(this);
    horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    horizontalHeader()->setSectionResizeMode(stretchColumn, QHeaderView::Stretch);
}

void DataTable::alignRight(int column) {
    rightColumns << column;
    horizontalHeaderItem(column)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
}

void DataTable::addRow(int id, const QStringList& cells, const QColor& color) {
    int row = rowCount();
    insertRow(row);
    for (int col = 0; col < cells.size(); col++) {
        auto* cell = new QTableWidgetItem(cells[col]);
        cell->setData(Qt::UserRole, id);
        cell->setToolTip(cells[col]);
        if (color.isValid()) cell->setForeground(color);
        if (rightColumns.contains(col)) cell->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        setItem(row, col, cell);
    }
}

void DataTable::setLevel(int row, int column, double part, bool low) {
    item(row, column)->setData(LevelRole, qBound(0.0, part, 1.0));
    item(row, column)->setData(LowRole, low);
}

int DataTable::selectedId() const {
    QList<QTableWidgetItem*> selected = selectedItems();
    return selected.isEmpty() ? -1 : selected.first()->data(Qt::UserRole).toInt();
}

void DataTable::selectId(int id) {
    for (int row = 0; row < rowCount(); row++)
        if (item(row, 0)->data(Qt::UserRole).toInt() == id) selectRow(row);
}

// ------------------------------------------------------- labels and buttons

QLabel* makeLabel(const QString& text, const QString& style) {
    auto* label = new QLabel(text);
    label->setObjectName(style);
    label->setTextFormat(Qt::PlainText);
    return label;
}

QLabel* makeHint(const QString& text) {
    QLabel* label = makeLabel(text, "hint");
    label->setWordWrap(true);
    return label;
}

QPushButton* makeButton(const QString& text, const QString& style, const QString& iconName) {
    auto* button = new QPushButton(text);
    button->setObjectName(style);
    button->setAutoDefault(false);
    button->setCursor(Qt::PointingHandCursor);
    button->setFocusPolicy(Qt::TabFocus);                   // a click leaves no focus frame
    if (!iconName.isEmpty()) {
        bool onDark = style == "primary" || style == "danger";
        QPixmap image = icon(iconName, onDark ? QColor(Qt::white) : Colors::Ink, 18);
        int gap = text.isEmpty() ? 0 : 5;                   // space between icon and text
        QPixmap spaced(QSize(18 + gap, 18) * image.devicePixelRatio());
        spaced.setDevicePixelRatio(image.devicePixelRatio());
        spaced.fill(Qt::transparent);
        QPainter(&spaced).drawPixmap(0, 0, image);
        button->setIcon(spaced);
        button->setIconSize(QSize(18 + gap, 18));
    }
    return button;
}

QLineEdit* makeSearch(const QString& placeholder) {
    auto* box = new QLineEdit;
    box->setPlaceholderText(placeholder);
    box->setClearButtonEnabled(true);
    box->addAction(QIcon(icon("search", Colors::Muted, 18)), QLineEdit::LeadingPosition);
    return box;
}

QVBoxLayout* startPage(Page* page, const QString& title, const QString& hint,
                       const QList<QPushButton*>& actions) {
    auto* names = new QVBoxLayout;
    names->setSpacing(0);
    names->addWidget(makeLabel(title, "title"));
    if (!hint.isEmpty()) names->addWidget(makeLabel(hint, "hint"));
    auto* top = new QHBoxLayout;
    top->addLayout(names, 1);
    for (QPushButton* button : actions) top->addWidget(button, 0, Qt::AlignVCenter);

    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(28, 20, 28, 24);
    layout->setSpacing(14);
    layout->addLayout(top);
    return layout;
}

// ---------------------------------------------------------------- pictures

static QPixmap drawSvg(const QByteArray& svg, int size) {
    double scale = qApp->devicePixelRatio();                // stays sharp on any screen
    QPixmap result(QSize(size, size) * scale);
    result.fill(Qt::transparent);
    QPainter painter(&result);
    QSvgRenderer(svg).render(&painter);
    painter.end();
    result.setDevicePixelRatio(scale);
    return result;
}

static QByteArray readResource(const QString& path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

QPixmap icon(const QString& name, const QColor& color, int size) {
    QByteArray svg = readResource(":/icons/" + name + ".svg");
    return drawSvg(svg.replace("currentColor", color.name().toUtf8()), size);
}

QPixmap picture(const QString& name, int size) {
    return drawSvg(readResource(":/icons/" + name + ".svg"), size);
}

QString pictureFor(const MenuItem& item, const CafeSystem& cafe) {
    QString name = qs(item.name).toLower();
    if (name.contains("fries")) return "food/fries";
    if (name.contains("sandwich") || name.contains("grilled")) return "food/sandwich";
    if (name.contains("pancake") || name.contains("waffle")) return "food/pancakes";
    if (name.contains("brownie")) return "food/brownie";
    if (name.contains("shake")) return "food/milkshake";
    if (name.contains("lemonade")) return "food/lemonade";
    if (name.contains("green tea")) return "food/green_tea";
    if (name.contains("lemon tea")) return "food/lemon_tea";
    if (name.contains("espresso")) return "food/espresso";
    if (name.contains("cappuccino") && !name.contains("iced")) return "food/cappuccino";
    if (name.contains("latte") && !name.contains("iced")) return "food/latte";
    QString category = qs(cafe.categoryName(item.categoryId));
    if (category == "Cold Coffee") return "food/cold_coffee";
    if (category == "Tea") return "food/tea";
    if (category == "Cold Drinks") return "food/cold_drink";
    if (category == "Food") return "food/burger";
    if (category == "Desserts") return "food/cake";
    return "food/hot_coffee";
}

// ==================== Widgets ====================

static QPainterPath starPath(QPointF center, double radius) {
    double half = radius * 0.7071;                          // half the side of a square
    QPainterPath square;
    square.addRoundedRect(QRectF(-half, -half, 2 * half, 2 * half), radius * 0.1, radius * 0.1);
    QPainterPath turned = QTransform().rotate(45).map(square);
    return square.united(turned).translated(center);
}

void drawStar(QPainter& painter, QPointF center, double radius, const QColor& color) {
    painter.fillPath(starPath(center, radius), color);
}

// --------------------------------------------------------------- tile panel

void TilePanel::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(Colors::Night);
    painter.drawRoundedRect(rect(), radius, radius);

    QPainterPath inside;
    inside.addRoundedRect(rect(), radius, radius);
    painter.setClipPath(inside);
    painter.setPen(QPen(QColor(130, 160, 240, 36), 1.3));
    painter.setBrush(Qt::NoBrush);
    const int step = 54;
    QPainterPath big = starPath(QPointF(0, 0), 24);
    QPainterPath small = starPath(QPointF(0, 0), 10);
    QPolygonF diamond({QPointF(0, -14), QPointF(14, 0), QPointF(0, 14), QPointF(-14, 0)});
    for (int y = 0; y < height() + step; y += step) {
        for (int x = 0; x < width() + step; x += step) {
            painter.drawPath(big.translated(x, y));
            painter.drawPath(small.translated(x, y));
            painter.drawPolygon(diamond.translated(x + step / 2.0, y + step / 2.0));
        }
    }
}

// -------------------------------------------------------------- star badge

StarBadge::StarBadge(int size, const QColor& starColor) : color(starColor) {
    setFixedSize(size, size);
}

void StarBadge::setIcon(const QString& name, const QColor& iconColor) {
    image = icon(name, iconColor, width() * 45 / 100);
    update();
}

void StarBadge::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    drawStar(painter, QRectF(rect()).center(), width() / 2.0, color);
    if (!letter.isEmpty()) {
        QFont big("Bahnschrift");
        big.setPixelSize(width() * 2 / 5);
        big.setWeight(QFont::DemiBold);
        painter.setFont(big);
        painter.setPen(Colors::Night);
        painter.drawText(rect(), Qt::AlignCenter, letter);
    } else if (!image.isNull()) {
        int side = width() * 45 / 100;
        painter.drawPixmap((width() - side) / 2, (height() - side) / 2, image);
    }
}

// ------------------------------------------------------------------ choice

Choice::Choice(const QString& buttonStyle, bool vertical)
    : style(buttonStyle), group(new QButtonGroup(this)) {
    auto* layout = new QBoxLayout(vertical ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight, this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(vertical ? 4 : 6);
    connect(group, &QButtonGroup::idClicked, this, [this] { if (onChange) onChange(); });
}

void Choice::add(const QString& text, int value, const QString& iconName) {
    QPushButton* button = makeButton(text, style, iconName);
    button->setCheckable(true);
    group->addButton(button, value);
    layout()->addWidget(button);
    if (group->buttons().size() == 1) button->setChecked(true);
}

void Choice::setCurrent(int value) {
    if (QAbstractButton* button = group->button(value)) button->setChecked(true);
}

// ----------------------------------------------------------------- stepper

Stepper::Stepper(int value, int max) : maximum(max) {
    minus = makeButton("", "round", "minus");
    plus = makeButton("", "round", "plus");
    minus->setToolTip("One less");
    plus->setToolTip("One more");
    for (QPushButton* button : {minus, plus}) {
        button->setFixedSize(28, 28);
        button->setIconSize(QSize(14, 14));
    }
    label = makeLabel("", "strong");
    label->setAlignment(Qt::AlignCenter);
    label->setFixedWidth(28);
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(2);
    layout->addWidget(minus);
    layout->addWidget(label);
    layout->addWidget(plus);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setValue(value);

    auto step = [this](int change) {
        setValue(number + change);
        if (onStep) onStep(change);
    };
    connect(minus, &QPushButton::clicked, this, [step] { step(-1); });
    connect(plus, &QPushButton::clicked, this, [step] { step(+1); });
}

void Stepper::setValue(int value) {
    number = qBound(1, value, maximum);
    label->setText(QString::number(number));
    minus->setEnabled(number > 1);
    plus->setEnabled(number < maximum);
}

// --------------------------------------------------------------- bar chart

void BarChart::setBars(const std::vector<Bar>& newBars, int highlighted) {
    bars = newBars;
    highlight = highlighted;
    update();
}

void BarChart::paintEvent(QPaintEvent*) {
    if (bars.empty()) return;
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    QFont small = font();
    small.setPointSize(8);
    painter.setFont(small);
    QFontMetrics metrics(small);

    const int textHeight = 20;                              // for the names and the values
    const double slot = static_cast<double>(width()) / bars.size();
    const double barWidth = std::min(slot * 0.62, 56.0);
    const int space = height() - 2 * textHeight;            // the height of the tallest bar

    double biggest = 1;
    bool valuesFit = true, namesFit = slot >= 40;
    for (const Bar& bar : bars) {
        biggest = std::max(biggest, bar.value);
        if (metrics.horizontalAdvance(bar.text) > slot - 4) valuesFit = false;
    }

    for (size_t i = 0; i < bars.size(); i++) {
        const Bar& bar = bars[i];
        bool marked = static_cast<int>(i) == highlight;
        double length = std::max(3.0, bar.value / biggest * space);
        double middle = slot * (i + 0.5);
        QRectF shape(middle - barWidth / 2, height() - textHeight - length, barWidth, length);
        painter.setPen(Qt::NoPen);
        painter.setBrush(marked ? Colors::Saffron : dark ? QColor("#6485dd") : Colors::Cobalt);
        double corner = std::min({5.0, barWidth / 2, length / 2});
        painter.drawRoundedRect(shape, corner, corner);

        painter.setPen(!dark ? Colors::Muted : marked ? QColor(Qt::white) : QColor("#c9d5f5"));
        if (valuesFit)
            painter.drawText(QRectF(middle - slot / 2, shape.top() - textHeight, slot, textHeight),
                             Qt::AlignCenter, bar.text);
        if (namesFit || i % 3 == 0) {                       // too narrow: every third name
            double room = namesFit ? slot : slot * 3;
            QString name = metrics.elidedText(bar.name, Qt::ElideRight, static_cast<int>(room) - 6);
            painter.drawText(QRectF(middle - room / 2, height() - textHeight, room, textHeight),
                             Qt::AlignCenter, name);
        }
    }
}

// --------------------------------------------------------------- level bar

void LevelBar::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    QRectF bar(0, 6, width(), 10);
    painter.setBrush(QColor("#e1e8f4"));
    painter.drawRoundedRect(bar, 5, 5);
    bar.setWidth(std::max(10.0, width() * qBound(0.0, part, 1.0)));
    painter.setBrush(part <= mark ? Colors::Danger : Colors::Turquoise);
    painter.drawRoundedRect(bar, 5, 5);
    painter.setBrush(Colors::Ink);
    painter.drawRoundedRect(QRectF(width() * mark - 1.5, 0, 3, 22), 1.5, 1.5);
}

// ------------------------------------------------------------------ panels

QFrame* makeCard() {
    auto* card = new QFrame;
    card->setObjectName("card");
    return card;
}

QFrame* makeDivider() {
    auto* line = new QFrame;
    line->setObjectName("divider");
    return line;
}

void clearLayout(QLayout* layout) {
    while (QLayoutItem* old = layout->takeAt(0)) {
        if (old->widget()) {
            old->widget()->hide();
            old->widget()->deleteLater();           // safe even during its own click
        } else if (old->layout()) {
            clearLayout(old->layout());
        }
        delete old;
    }
}

// ==================== Popup ====================

// The half-transparent sheet over the window behind a pop-up.
class Dimmer : public QWidget {
public:
    explicit Dimmer(QWidget* window) : QWidget(window) {
        overPopup = dynamic_cast<Popup*>(window) != nullptr;
        setGeometry(window->rect());
        raise();
        show();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(18, 36, 92, 120));
        int gap = overPopup ? Popup::Shadow : 0;            // not over the shadow
        int corner = overPopup ? 16 : 0;
        painter.drawRoundedRect(rect().adjusted(gap, gap, -gap, -gap), corner, corner);
    }

private:
    bool overPopup;
};

Popup::Popup(const QString& title, const QString& iconName, QWidget* parent, Tone tone)
    : QDialog(parent, Qt::Dialog | Qt::FramelessWindowHint) {
    setAttribute(Qt::WA_TranslucentBackground);
    setWindowTitle(title);

    QColor star = tone == Tone::Problem ? QColor("#f8d9dd")
                : tone == Tone::Question ? QColor("#fdeac4") : QColor("#dfe7fb");
    QColor ink = tone == Tone::Problem ? Colors::Danger
               : tone == Tone::Question ? Colors::Warning : Colors::Cobalt;
    auto* badge = new StarBadge(48, star);
    badge->setIcon(iconName, ink);
    auto* close = makeButton("", "round", "close");
    close->setFixedSize(30, 30);
    close->setIconSize(QSize(14, 14));
    close->setToolTip("Close");
    close->setFocusPolicy(Qt::NoFocus);
    connect(close, &QPushButton::clicked, this, &QDialog::reject);

    QLabel* heading = makeLabel(title, "popupTitle");
    heading->setWordWrap(true);
    auto* header = new QHBoxLayout;
    header->setSpacing(14);
    header->addWidget(badge);
    header->addWidget(heading, 1);
    header->addWidget(close, 0, Qt::AlignTop);

    body = new QVBoxLayout;
    body->setSpacing(6);
    footer = new QHBoxLayout;
    footer->setSpacing(10);

    auto* layout = new QVBoxLayout(this);
    const int edge = Shadow + 24;
    layout->setContentsMargins(edge, edge - 4, edge, edge);
    layout->setSpacing(18);
    layout->addLayout(header);
    layout->addLayout(body, 1);
    layout->addLayout(footer);
}

void Popup::addButtons(QPushButton* main, const QString& cancelText) {
    footer->addStretch();
    if (!cancelText.isEmpty()) {
        QPushButton* cancel = makeButton(cancelText);
        connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
        footer->addWidget(cancel);
    }
    main->setDefault(true);
    footer->addWidget(main);
}

void Popup::addField(const QString& caption, QWidget* input) {
    if (body->count() > 0) body->addSpacing(8);
    QLabel* label = makeLabel(caption, "fieldName");
    label->setBuddy(input);
    body->addWidget(label);
    body->addWidget(input);
}

void Popup::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    // The shadow is a pile of very faint panels, each a little bigger.
    for (int i = Shadow; i > 0; i -= 2) {
        painter.setBrush(QColor(18, 36, 92, 5));
        int gap = Shadow - i;
        painter.drawRoundedRect(rect().adjusted(gap, gap + 4, -gap, -gap + 4), 16 + i, 16 + i);
    }
    painter.setBrush(Qt::white);
    painter.drawRoundedRect(rect().adjusted(Shadow, Shadow, -Shadow, -Shadow), 16, 16);
}

void Popup::showEvent(QShowEvent* event) {
    QDialog::showEvent(event);
    if (parentWidget()) dimmer = new Dimmer(parentWidget()->window());
    auto* fade = new QPropertyAnimation(this, "windowOpacity", this);
    fade->setDuration(120);
    fade->setStartValue(0.0);
    fade->setEndValue(1.0);
    fade->start(QAbstractAnimation::DeleteWhenStopped);
}

void Popup::hideEvent(QHideEvent* event) {
    if (dimmer) dimmer->deleteLater();
    dimmer = nullptr;
    QDialog::hideEvent(event);
}

void Popup::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && windowHandle()) windowHandle()->startSystemMove();
}

// ---------------------------------------------------------- ready-made ones

// A pop-up with a text and up to two buttons.
class MessagePopup : public Popup {
public:
    MessagePopup(const QString& title, const QString& text, const QString& iconName, Tone tone,
                 const QString& yesText, const QString& yesStyle, const QString& cancelText,
                 QWidget* parent)
        : Popup(title, iconName, parent, tone) {
        setFixedWidth(460);
        QLabel* label = makeLabel(text, "popupText");
        label->setWordWrap(true);
        body->addWidget(label);
        QPushButton* yes = makeButton(yesText, yesStyle);
        connect(yes, &QPushButton::clicked, this, &QDialog::accept);
        addButtons(yes, cancelText);
        // For a risky question, Enter must not say yes by accident.
        if (yesStyle == "danger") {
            yes->setDefault(false);
            auto* cancel = qobject_cast<QPushButton*>(footer->itemAt(1)->widget());
            cancel->setDefault(true);
            cancel->setFocus();
        }
    }
};

void showMessage(QWidget* parent, const QString& text) {
    MessagePopup("That did not work", text, "alert", Popup::Tone::Problem, "OK", "primary", "",
                 parent).exec();
}

bool report(QWidget* parent, const Result& result) {
    if (!result.ok) showMessage(parent, qs(result.message));
    return result.ok;
}

bool confirm(QWidget* parent, const QString& title, const QString& text, const QString& yesText) {
    return MessagePopup(title, text, "trash", Popup::Tone::Problem, yesText, "danger", "Cancel",
                        parent).exec() == QDialog::Accepted;
}

class AskPopup : public Popup {
public:
    AskPopup(const QString& title, const QString& iconName, const QString& message,
             const QString& caption, QWidget* input, const QString& yesText, QWidget* parent)
        : Popup(title, iconName, parent, Tone::Question) {
        setFixedWidth(460);
        if (!message.isEmpty()) body->addWidget(makeHint(message));
        addField(caption, input);
        QPushButton* yes = makeButton(yesText, "primary");
        connect(yes, &QPushButton::clicked, this, &QDialog::accept);
        addButtons(yes);
        input->setFocus();
    }
};

bool askNumber(QWidget* parent, const QString& title, const QString& caption,
               const QString& unit, double& value) {
    auto* box = new QDoubleSpinBox;
    box->setRange(0, 9999999);
    box->setValue(value);
    box->setSuffix(" " + unit);
    box->selectAll();
    AskPopup popup(title, "alert", "", caption, box, "Save", parent);
    if (popup.exec() != QDialog::Accepted) return false;
    value = box->value();
    return true;
}

bool askText(QWidget* parent, const QString& title, const QString& message,
             const QString& caption, const QString& yesText, QString& value) {
    auto* box = new QLineEdit(value);
    AskPopup popup(title, "server", message, caption, box, yesText, parent);
    if (popup.exec() != QDialog::Accepted) return false;
    value = box->text().trimmed();
    return true;
}

void toast(QWidget* anyWidget, const QString& text) {
    QWidget* window = anyWidget->window();
    for (QFrame* old : window->findChildren<QFrame*>("toast")) old->deleteLater();
    auto* note = new QFrame(window);
    note->setObjectName("toast");
    auto* tick = new QLabel;
    tick->setPixmap(icon("check", Colors::Saffron, 18));
    auto* layout = new QHBoxLayout(note);
    layout->setContentsMargins(16, 11, 20, 11);
    layout->addWidget(tick);
    layout->addWidget(makeLabel(text));
    note->adjustSize();
    note->move((window->width() - note->width()) / 2, window->height() - note->height() - 28);
    note->setAttribute(Qt::WA_TransparentForMouseEvents);
    note->show();
    note->raise();
    QTimer::singleShot(2600, note, &QObject::deleteLater);
}

// ==================== MenuGrid ====================

// What every tile remembers.
enum TileData { IdRole = Qt::UserRole, PriceRole, LeftRole, PictureRole };

static const int TileHeight = 178;
static const int FewLeft = 20;                   // warn when only this many can be made

// The circle with the + in the corner of a tile.
static QRect plusButton(const QRect& tile) {
    return QRect(tile.right() - 46, tile.bottom() - 46, 32, 32);
}

class TileDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override {
        QRect tile = option.rect.adjusted(0, 0, -12, -12);          // the gap between tiles
        int left = index.data(LeftRole).toInt();
        bool active = option.state & QStyle::State_MouseOver;
        bool focused = (option.state & QStyle::State_HasFocus) && (option.state & QStyle::State_Selected);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(QPen(active || focused ? Colors::Cobalt : Colors::Line, focused ? 2 : 1));
        painter->setBrush(Qt::white);
        painter->drawRoundedRect(QRectF(tile).adjusted(0.5, 0.5, -0.5, -0.5), 12, 12);

        // The picture on its pale panel.
        QRect panel = tile.adjusted(7, 7, -7, 0);
        panel.setHeight(88);
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(left > 0 ? "#eaf0fa" : "#f1f2f5"));
        painter->drawRoundedRect(panel, 8, 8);
        QPixmap image = index.data(PictureRole).value<QPixmap>();
        QPoint corner = panel.center() - QPoint(34, 33);
        if (left == 0) painter->setOpacity(0.35);
        painter->drawPixmap(corner, image);
        painter->setOpacity(1);

        // The name, the price and a warning if there is little left.
        QFont font = option.font;
        font.setWeight(QFont::DemiBold);
        painter->setFont(font);
        painter->setPen(left > 0 ? Colors::Ink : Colors::Muted);
        QRect text(tile.left() + 14, panel.bottom() + 8, tile.width() - 28, 20);
        painter->drawText(text, Qt::AlignVCenter,
                          QFontMetrics(font).elidedText(index.data().toString(), Qt::ElideRight, text.width()));

        QFont priceFont("Bahnschrift", 13);
        priceFont.setWeight(QFont::DemiBold);
        painter->setFont(priceFont);
        painter->setPen(left > 0 ? Colors::Cobalt : Colors::Muted);
        painter->drawText(text.translated(0, 23), Qt::AlignVCenter, index.data(PriceRole).toString());

        if (left <= FewLeft) {
            QFont small = option.font;
            small.setPointSize(8);
            painter->setFont(small);
            painter->setPen(left > 0 ? Colors::Warning : Colors::Danger);
            painter->drawText(text.translated(0, 42), Qt::AlignVCenter,
                              left > 0 ? QString("Only %1 left").arg(left) : QString("Sold out"));
        }
        if (left > 0) {
            QRect button = plusButton(tile);
            painter->setPen(Qt::NoPen);
            painter->setBrush(active ? Colors::Cobalt : QColor("#dfe7fb"));
            painter->drawEllipse(button);
            painter->drawPixmap(button.topLeft() + QPoint(8, 8),
                                icon("plus", active ? QColor(Qt::white) : Colors::Cobalt, 16));
        }
        painter->restore();
    }

    QSize sizeHint(const QStyleOptionViewItem&, const QModelIndex&) const override {
        return static_cast<MenuGrid*>(parent())->gridSize();
    }
};

MenuGrid::MenuGrid() {
    setObjectName("plain");
    setItemDelegate(new TileDelegate(this));
    setViewMode(QListView::IconMode);
    setMovement(QListView::Static);
    setResizeMode(QListView::Adjust);
    setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);      // so the tiles never jump
    setUniformItemSizes(true);
    setGridSize(QSize(170, TileHeight + 12));
    viewport()->setAttribute(Qt::WA_Hover);
    verticalScrollBar()->setSingleStep(30);
}

void MenuGrid::showItems(const std::vector<MenuItem*>& items, const CafeSystem& cafe) {
    int scroll = verticalScrollBar()->value();
    clear();
    for (MenuItem* item : items) {
        auto* tile = new QListWidgetItem(qs(item->name), this);
        tile->setData(IdRole, item->id);
        tile->setData(PriceRole, qs(money(item->price)));
        tile->setData(LeftRole, cafe.servingsLeft(*item));
        tile->setData(PictureRole, picture(pictureFor(*item, cafe), 68));
        tile->setToolTip(qs(item->description));
    }
    doItemsLayout();
    verticalScrollBar()->setValue(scroll);
}

int MenuGrid::firstId() const {
    return count() > 0 ? item(0)->data(IdRole).toInt() : 0;
}

// Makes the tiles fill the whole width, whatever the size of the window.
void MenuGrid::resizeEvent(QResizeEvent* event) {
    int width = viewport()->width() - 2;
    int columns = qMax(2, width / 168);
    setGridSize(QSize(width / columns, TileHeight + 12));
    QListWidget::resizeEvent(event);
}

void MenuGrid::mouseReleaseEvent(QMouseEvent* event) {
    QListWidget::mouseReleaseEvent(event);
    QListWidgetItem* tile = itemAt(event->pos());
    if (!tile || event->button() != Qt::LeftButton) return;
    QRect area = visualItemRect(tile).adjusted(0, 0, -12, -12);
    if (!area.contains(event->pos())) return;
    int id = tile->data(IdRole).toInt();
    if (plusButton(area).contains(event->pos())) onAddOne(id);
    else onOpen(id);
}

void MenuGrid::keyPressEvent(QKeyEvent* event) {
    bool enter = event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter;
    if (enter && currentItem()) onOpen(currentItem()->data(IdRole).toInt());
    else QListWidget::keyPressEvent(event);
}

// ==================== Dialogs ====================

// ---------------------------------------------------------------- receipt

static const int ReceiptWidth = 44;

static QString twoSides(const QString& left, const QString& right) {
    int spaces = ReceiptWidth - static_cast<int>(left.size() + right.size());
    return left + QString(qMax(1, spaces), ' ') + right + "\n";
}

static QString centered(const QString& text) {
    return QString(qMax(0, (ReceiptWidth - static_cast<int>(text.size())) / 2), ' ') + text + "\n";
}

QString ReceiptDialog::receiptText(const Order& order) {
    const QString line = QString(ReceiptWidth, '-') + "\n";
    QString text = centered("CAFENOVA") + centered("Smart Cafe") + line;
    text += twoSides("Order " + QString::number(order.id), qs(order.dateTime));
    text += twoSides("Customer", qs(order.customerName).left(30));
    if (order.priority) text += "PRIORITY ORDER\n";
    text += line;
    for (auto* node = order.items.getStart(); node != nullptr; node = node->link) {
        const OrderItem& item = node->info;
        QString name = qs(item.name);
        if (item.size == "Large") name += " (Large)";
        text += name + "\n";
        if (!item.note.empty()) text += "  * " + qs(item.note) + "\n";
        text += twoSides(QString("  %1 x %2").arg(item.quantity).arg(qs(money(item.unitPrice))),
                         qs(money(item.lineTotal())));
    }
    text += line + twoSides("Subtotal", qs(money(order.bill.subtotal)));
    if (order.bill.discount > 0) text += twoSides("Discount", qs(money(-order.bill.discount)));
    if (order.bill.pointsRedeemed > 0)
        text += twoSides("Points used", qs(money(-order.bill.pointsRedeemed)));
    text += twoSides("TOTAL", qs(money(order.bill.total())));
    text += twoSides("Payment", qs(order.method) + (order.paid ? " (paid)" : " (NOT PAID)"));
    if (order.bill.pointsEarned > 0)
        text += twoSides("Points earned", QString::number(order.bill.pointsEarned));
    return text + line + centered("Thank you, come again!");
}

// The receipt on screen: a strip of paper with a torn edge.
class ReceiptPaper : public QWidget {
public:
    explicit ReceiptPaper(const QString& text) {
        auto* logo = new QLabel;
        logo->setPixmap(picture("logo", 52));
        logo->setAlignment(Qt::AlignCenter);
        QLabel* words = makeLabel(text);
        words->setStyleSheet("font-family: Consolas; font-size: 10pt;");
        words->setTextInteractionFlags(Qt::TextSelectableByMouse);
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(24, 22, 24, 26);
        layout->setSpacing(10);
        layout->addWidget(logo);
        layout->addWidget(words, 0, Qt::AlignCenter);
        layout->addStretch();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPolygon paper({QPoint(0, 0), QPoint(width(), 0)});
        for (int x = width(), up = 0; x > -8; x -= 8, up = !up)
            paper << QPoint(x, height() - (up ? 8 : 1));
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(Colors::Line, 1));
        painter.setBrush(Qt::white);
        painter.drawPolygon(paper);
    }
};

ReceiptDialog::ReceiptDialog(const Order& order, QWidget* parent, const QString& title)
    : Popup(title.isEmpty() ? QString("Receipt for order %1").arg(order.id) : title, "receipt", parent) {
    QString text = receiptText(order);
    int orderId = order.id;

    auto* desk = new QFrame;                        // the pale area around the paper
    desk->setObjectName("glaze");
    auto* deskLayout = new QVBoxLayout(desk);
    deskLayout->setContentsMargins(18, 18, 18, 18);
    auto* scroll = new QScrollArea;
    auto* paper = new ReceiptPaper(text);
    scroll->setWidget(paper);
    scroll->setWidgetResizable(true);
    scroll->viewport()->setAutoFillBackground(false);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setMinimumSize(paper->sizeHint().width() + 14, qMin(paper->sizeHint().height() + 4, 540));
    deskLayout->addWidget(scroll);
    body->addWidget(desk, 1);

    QPushButton* save = makeButton("Save as text file", "", "save");
    QPushButton* close = makeButton("Done", "primary");
    footer->addWidget(save);
    addButtons(close, "");

    connect(close, &QPushButton::clicked, this, &QDialog::accept);
    connect(save, &QPushButton::clicked, this, [=] {
        QString folder = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
        QString path = QFileDialog::getSaveFileName(
            this, "Save receipt", QDir(folder).filePath(QString("receipt_%1.txt").arg(orderId)),
            "Text files (*.txt)");
        if (path.isEmpty()) return;
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            showMessage(this, "The file could not be saved: " + file.errorString());
            return;
        }
        QTextStream(&file) << text;
    });
}

// ------------------------------------------------------------- add to cart

AddToCartDialog::AddToCartDialog(CafeSystem& cafe, const MenuItem& item, QWidget* parent)
    : Popup(qs(item.name), "order", parent) {
    setFixedWidth(500);
    double regular = item.price;
    double large = Rules::priceFor(item.price, true);
    int left = cafe.servingsLeft(item);

    auto* image = new QLabel;
    image->setObjectName("glaze");
    image->setPixmap(picture(pictureFor(item, cafe), 104));
    image->setAlignment(Qt::AlignCenter);
    image->setFixedHeight(140);
    body->addWidget(image);
    body->addSpacing(6);
    if (!item.description.empty()) body->addWidget(makeHint(qs(item.description)));
    if (left <= 20) {
        QLabel* few = makeLabel(QString("Only %1 left").arg(left), "unpaid");
        body->addWidget(few);
    }

    auto* size = new Choice("segment");
    size->add("Regular  " + qs(money(regular)), 0);
    size->add("Large  " + qs(money(large)), 1);
    addField("Size", size);
    auto* note = new QLineEdit;
    note->setMaxLength(100);
    note->setPlaceholderText("For example: less sugar");
    addField("Note for the kitchen", note);

    auto* quantity = new Stepper(1, Cart::MaxQuantity);
    QPushButton* add = makeButton("", "primary", "plus");
    footer->addWidget(quantity);
    addButtons(add);

    auto showPrice = [=] {
        double price = size->current() ? large : regular;
        add->setText("Add to cart  " + qs(money(price * quantity->value())));
    };
    showPrice();
    size->onChange = showPrice;
    quantity->onStep = [=](int) { showPrice(); };

    int id = item.id;
    std::string name = item.name;
    connect(add, &QPushButton::clicked, this, [=] {
        chosen.itemId = id;
        chosen.name = name;
        chosen.size = size->current() ? "Large" : "Regular";
        chosen.note = str(note->text().trimmed());
        chosen.quantity = quantity->value();
        chosen.unitPrice = size->current() ? large : regular;
        accept();
    });
    add->setFocus();
}

// -------------------------------------------------------------- customers

CustomerDialog::CustomerDialog(CafeSystem& cafe, const Customer* existing, QWidget* parent)
    : Popup(existing ? "Edit customer" : "New customer", "user", parent),
      id(existing ? existing->id : 0) {
    setFixedWidth(480);
    auto* name = new QLineEdit;
    name->setMaxLength(80);
    auto* phone = new QLineEdit;
    phone->setMaxLength(11);
    phone->setPlaceholderText("03001234567");
    auto* email = new QLineEdit;
    email->setMaxLength(100);
    if (existing) {
        name->setText(qs(existing->name));
        phone->setText(qs(existing->phone));
        email->setText(qs(existing->email));
    }
    addField("Full name", name);
    addField("Phone, 11 digits", phone);
    addField("Email (optional)", email);
    QPushButton* save = makeButton("Save customer", "primary");
    addButtons(save);
    name->setFocus();

    connect(save, &QPushButton::clicked, this, [=, &cafe] {
        Customer c;
        c.id = id;
        c.name = str(name->text());
        c.phone = str(phone->text());
        c.email = str(email->text());
        if (report(this, id ? cafe.updateCustomer(c) : cafe.addCustomer(c, &id))) accept();
    });
}

CustomerPicker::CustomerPicker(CafeSystem& cafe, QWidget* parent)
    : Popup("Who is ordering?", "customers", parent) {
    QLineEdit* search = makeSearch("Type a name, phone number or ID");
    auto* table = new DataTable({"ID", "Name", "Phone", "Points"}, 1);
    table->alignRight(3);
    table->setMinimumSize(540, 320);
    body->setSpacing(12);
    body->addWidget(search);
    body->addWidget(table, 1);
    QPushButton* add = makeButton("New customer", "", "plus");
    QPushButton* choose = makeButton("Choose customer", "primary");
    footer->addWidget(add);
    addButtons(choose);
    search->setFocus();

    auto fill = [=, &cafe] {
        table->clearRows();
        for (Customer* c : cafe.searchCustomers(str(search->text())))
            table->addRow(c->id, {QString::number(c->id), qs(c->name), qs(c->phone),
                                  QString::number(c->points)});
        if (table->rowCount() > 0) table->selectRow(0);
        choose->setEnabled(table->rowCount() > 0);
    };
    auto pick = [=] {
        if (table->selectedId() < 0) return;
        id = table->selectedId();
        accept();
    };
    fill();
    connect(search, &QLineEdit::textChanged, this, fill);
    connect(choose, &QPushButton::clicked, this, pick);
    connect(table, &QTableWidget::cellDoubleClicked, this, pick);
    connect(add, &QPushButton::clicked, this, [=, &cafe] {
        CustomerDialog dialog(cafe, nullptr, this);
        if (dialog.exec() != QDialog::Accepted) return;
        id = dialog.customerId();
        accept();
    });
}

// -------------------------------------------------------------- menu item

// A caption with an input box under it, for the two-column part of the form.
static QVBoxLayout* fieldColumn(const QString& caption, QWidget* input) {
    auto* column = new QVBoxLayout;
    column->setSpacing(6);
    column->addWidget(makeLabel(caption, "fieldName"));
    column->addWidget(input);
    return column;
}

MenuItemDialog::MenuItemDialog(CafeSystem& system, const MenuItem* existing, QWidget* parent)
    : Popup(existing ? "Edit menu item" : "New menu item", "menu", parent), cafe(system) {
    if (existing) item = *existing;
    setFixedWidth(820);

    // Left half: the item itself.
    auto* name = new QLineEdit(qs(item.name));
    name->setMaxLength(80);
    auto* category = new QComboBox;
    for (const Category& c : cafe.allCategories()) category->addItem(qs(c.name), c.id);
    if (existing) category->setCurrentIndex(category->findData(item.categoryId));
    auto* price = new QDoubleSpinBox;
    price->setRange(0, 99999);
    price->setDecimals(0);
    price->setPrefix("Rs ");
    price->setValue(item.price);
    auto* description = new QLineEdit(qs(item.description));
    description->setMaxLength(200);
    auto* available = new QCheckBox("Customers can order it now");
    available->setChecked(item.available);
    auto* left = new QVBoxLayout;
    left->setSpacing(14);
    left->addLayout(fieldColumn("Name", name));
    left->addLayout(fieldColumn("Category", category));
    left->addLayout(fieldColumn("Regular price", price));
    left->addLayout(fieldColumn("Description", description));
    left->addWidget(available);
    left->addStretch();

    // Right half: the recipe.
    auto* ingredient = new QComboBox;
    for (Ingredient* x : cafe.listIngredients())
        ingredient->addItem(QString("%1 (%2)").arg(qs(x->name), qs(x->unit)), x->id);
    auto* amount = new QDoubleSpinBox;
    amount->setRange(0.01, 99999);
    amount->setValue(1);
    QPushButton* set = makeButton("Add", "", "plus");
    QPushButton* remove = makeButton("Remove selected", "quiet", "trash");
    auto* recipeRow = new QHBoxLayout;
    recipeRow->addWidget(ingredient, 1);
    recipeRow->addWidget(amount);
    recipeRow->addWidget(set);
    recipeTable = new DataTable({"Ingredient", "Amount for one"}, 0);
    recipeTable->alignRight(1);
    recipeTable->setMinimumHeight(210);
    auto* right = new QVBoxLayout;
    right->setSpacing(8);
    right->addWidget(makeLabel("Recipe", "fieldName"));
    right->addWidget(makeHint("These amounts leave the stock each time one is sold. "
                              "Adding an ingredient again changes its amount."));
    right->addLayout(recipeRow);
    right->addWidget(recipeTable, 1);
    right->addWidget(remove, 0, Qt::AlignLeft);

    auto* halves = new QHBoxLayout;
    halves->setSpacing(28);
    halves->addLayout(left, 2);
    halves->addLayout(right, 3);
    body->addLayout(halves, 1);
    QPushButton* save = makeButton("Save item", "primary");
    addButtons(save);
    showRecipe();
    name->setFocus();

    connect(set, &QPushButton::clicked, this, [=] {
        if (ingredient->currentIndex() < 0) return;
        int id = ingredient->currentData().toInt();
        bool found = false;
        for (auto* node = item.recipe.getStart(); node != nullptr; node = node->link) {
            if (node->info.ingredientId == id) {
                node->info.quantity = amount->value();
                found = true;
            }
        }
        if (!found) item.recipe.addatend({id, amount->value()});
        showRecipe();
    });
    connect(remove, &QPushButton::clicked, this, [=] {
        int id = recipeTable->selectedId();
        int index = 0;
        for (auto* node = item.recipe.getStart(); node != nullptr; node = node->link) {
            if (node->info.ingredientId == id) {
                item.recipe.removeAt(index);
                break;
            }
            index++;
        }
        showRecipe();
    });
    connect(save, &QPushButton::clicked, this, [=] {
        item.name = str(name->text());
        item.categoryId = category->currentData().toInt();
        item.price = price->value();
        item.description = str(description->text().trimmed());
        item.available = available->isChecked();
        if (report(this, item.id ? cafe.updateMenuItem(item) : cafe.addMenuItem(item))) accept();
    });
}

void MenuItemDialog::showRecipe() {
    recipeTable->clearRows();
    for (auto* node = item.recipe.getStart(); node != nullptr; node = node->link) {
        const RecipeLine& line = node->info;
        Ingredient* x = cafe.findIngredient(line.ingredientId);
        recipeTable->addRow(x->id, {qs(x->name), qs(number(line.quantity) + " " + x->unit)});
    }
}

// ------------------------------------------------------------- ingredients

IngredientDialog::IngredientDialog(CafeSystem& cafe, QWidget* parent)
    : Popup("New ingredient", "inventory", parent) {
    setFixedWidth(480);
    auto* name = new QLineEdit;
    name->setMaxLength(60);
    auto* unit = new Choice("segment");
    const QStringList units = {"g", "ml", "pcs"};
    for (int i = 0; i < units.size(); i++) unit->add(units[i], i);
    auto* stock = new QDoubleSpinBox;
    auto* reorder = new QDoubleSpinBox;
    for (QDoubleSpinBox* box : {stock, reorder}) box->setRange(0, 9999999);
    addField("Name", name);
    addField("Measured in", unit);
    addField("In stock now", stock);
    addField("Warn when at or below", reorder);
    QPushButton* save = makeButton("Save ingredient", "primary");
    addButtons(save);
    name->setFocus();

    connect(save, &QPushButton::clicked, this, [=, &cafe] {
        Ingredient x;
        x.name = str(name->text());
        x.unit = str(units[unit->current()]);
        x.stock = stock->value();
        x.reorderLevel = reorder->value();
        if (report(this, cafe.addIngredient(x))) accept();
    });
}

StockDialog::StockDialog(CafeSystem& cafe, const Ingredient& x, bool adding, QWidget* parent)
    : Popup((adding ? "Add stock: " : "Record wastage: ") + qs(x.name), adding ? "plus" : "trash",
            parent, adding ? Tone::Normal : Tone::Question) {
    setFixedWidth(460);
    int id = x.id;
    double before = x.stock;
    QString unit = qs(x.unit);

    auto* amount = new QDoubleSpinBox;
    amount->setRange(0, 9999999);
    amount->setSuffix(" " + unit);
    addField(adding ? "How much arrived?" : "How much was wasted?", amount);

    // Shows the result before it is saved.
    auto* panel = new QFrame;
    panel->setObjectName("glaze");
    QLabel* after = makeLabel("", "number");
    auto* grid = new QGridLayout(panel);
    grid->setContentsMargins(16, 12, 16, 12);
    grid->addWidget(makeLabel("In stock now", "hint"), 0, 0);
    grid->addWidget(makeLabel("After this", "hint"), 0, 1);
    grid->addWidget(makeLabel(qs(number(before)) + " " + unit, "number"), 1, 0);
    grid->addWidget(after, 1, 1);
    body->addSpacing(8);
    body->addWidget(panel);

    auto showAfter = [=] {
        double left = adding ? before + amount->value() : before - amount->value();
        after->setText(left < 0 ? QString("Not enough") : qs(number(left)) + " " + unit);
    };
    showAfter();
    connect(amount, &QDoubleSpinBox::valueChanged, this, showAfter);

    QPushButton* save = makeButton(adding ? "Add stock" : "Record wastage", "primary");
    addButtons(save);
    amount->setFocus();
    amount->selectAll();
    connect(save, &QPushButton::clicked, this, [=, &cafe] {
        if (report(this, cafe.changeStock(id, adding ? amount->value() : -amount->value()))) accept();
    });
}
