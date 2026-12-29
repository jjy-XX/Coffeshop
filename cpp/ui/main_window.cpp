#include "main_window.h"

#include <QAbstractItemView>
#include <QAction>
#include <QComboBox>
#include <QCoreApplication>
#include <QDate>
#include <QDesktopServices>
#include <QUrl>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMenuBar>
#include <QMessageBox>
#include <QPainter>
#include <QPixmap>
#include <QStatusBar>
#include <QStringList>
#include <QVBoxLayout>

#include "models/exceptions.h"

namespace coffee {

namespace {

QString money(double value) {
    return QString::number(value, 'f', 2);
}

QTableWidgetItem* cell(const QString& text) {
    return new QTableWidgetItem(text);
}

// 居中等比铺满的背景画布，保留猫咪与咖啡插画，同时让上层卡片半透明显现层次
class BackgroundWidget : public QWidget {
public:
    explicit BackgroundWidget(const QString& path, QWidget* parent = nullptr) : QWidget(parent) {
        if (!path.isEmpty()) bg_.load(path);
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.fillRect(rect(), QColor(0xF7, 0xF1, 0xE8));
        if (!bg_.isNull()) {
            // 等比完整显示插画边框，避免裁切四周的猫咪与咖啡元素
            const QPixmap scaled = bg_.scaled(size(), Qt::KeepAspectRatio,
                                              Qt::SmoothTransformation);
            const QRect target((width() - scaled.width()) / 2, (height() - scaled.height()) / 2,
                               scaled.width(), scaled.height());
            p.drawPixmap(target, scaled);
            p.fillRect(rect(), QColor(255, 250, 240, 18));
        }
    }

private:
    QPixmap bg_;
};

} // namespace

MainWindow::MainWindow(OrderManager* manager, const QString& logoPath,
                       const QString& bgPath, QWidget* parent)
    : QMainWindow(parent), manager_(manager), cart_(std::make_unique<Order>()),
      logoPath_(logoPath), bgPath_(bgPath) {
    if (bgPath_.isEmpty() || !QFileInfo::exists(bgPath_)) {
        const QString fallback = QDir(QDir(QCoreApplication::applicationDirPath())
                                          .filePath(QStringLiteral("../../screenshots")))
                                     .filePath(QStringLiteral("bg.jpg"));
        if (QFileInfo::exists(fallback)) bgPath_ = fallback;
    }
    setWindowTitle(QStringLiteral("猫咖小栈·点单系统"));
    resize(1260, 800);

    buildMenu();
    buildCentral();

    if (listCategory_->count()) listCategory_->setCurrentRow(0);
    refreshPrice();
    refreshCartTable();
    refreshHistory();
    statusBar()->showMessage(QStringLiteral("就绪：选品类 → 选饮品 → 配规格 → 加入订单 → 生成订单"));
}

// ================================================================
// 菜单栏
// ================================================================
void MainWindow::buildMenu() {
    QMenuBar* bar = menuBar();

    QMenu* mFile = bar->addMenu(QStringLiteral("文件(&F)"));
    QAction* actQuit = new QAction(QStringLiteral("退出(&Q)"), this);
    actQuit->setShortcut(QKeySequence(QStringLiteral("Ctrl+Q")));
    connect(actQuit, &QAction::triggered, this, &QMainWindow::close);
    mFile->addAction(actQuit);

    QMenu* mOp = bar->addMenu(QStringLiteral("操作(&O)"));
    QAction* actClear = new QAction(QStringLiteral("清空当前点单(&C)"), this);
    connect(actClear, &QAction::triggered, this, &MainWindow::clearCart);
    mOp->addAction(actClear);
    QAction* actSubmit = new QAction(QStringLiteral("提交订单(&S)"), this);
    actSubmit->setShortcut(QKeySequence(QStringLiteral("Ctrl+S")));
    connect(actSubmit, &QAction::triggered, this, &MainWindow::submitOrder);
    mOp->addAction(actSubmit);

    QMenu* mHelp = bar->addMenu(QStringLiteral("帮助(&H)"));
    QAction* actShowcase = new QAction(QStringLiteral("打开交互展示页(&W)"), this);
    actShowcase->setShortcut(QKeySequence(QStringLiteral("Ctrl+H")));
    connect(actShowcase, &QAction::triggered, this, &MainWindow::openShowcasePage);
    mHelp->addAction(actShowcase);
    QAction* actAbout = new QAction(QStringLiteral("关于(&A)"), this);
    connect(actAbout, &QAction::triggered, this, &MainWindow::about);
    mHelp->addAction(actAbout);
}

void MainWindow::openShowcasePage() {
    QString rootDir;
    if (!bgPath_.isEmpty()) {
        rootDir = QFileInfo(bgPath_).absoluteDir().filePath(QStringLiteral(".."));
    }
    if (rootDir.isEmpty() || !QFileInfo::exists(QDir(rootDir).filePath(QStringLiteral("本页面.html")))) {
        rootDir = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("../.."));
    }
    const QString htmlPath = QDir::cleanPath(QDir(rootDir).filePath(QStringLiteral("本页面.html")));
    if (!QFileInfo::exists(htmlPath)) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("未找到交互展示页：%1").arg(htmlPath));
        return;
    }
    QDesktopServices::openUrl(QUrl::fromLocalFile(htmlPath));
}

void MainWindow::about() {
    QMessageBox::about(this, QStringLiteral("关于本系统"),
        QStringLiteral("<h3>猫咖小栈·点单系统</h3>"
                       "<p>基于 C++ / Qt Widgets 的课程设计项目。</p>"
                       "<p>核心特性：面向对象建模（6 个核心类 + 异常类族）、"
                       "继承与多态（Drink 家族 calcPrice / sizeCoefficient）、"
                       "文件流持久化、异常处理、订单状态机、图形用户界面。</p>"));
}

// ================================================================
// 中心部件：两个页签
// ================================================================
void MainWindow::buildCentral() {
    tabs_ = new QTabWidget();
    tabs_->setObjectName(QStringLiteral("MainTabs"));
    tabs_->addTab(buildOrderTab(), QStringLiteral("点单"));
    tabs_->addTab(buildHistoryTab(), QStringLiteral("历史订单"));

    QWidget* host = new BackgroundWidget(bgPath_, this);
    host->setObjectName(QStringLiteral("BackgroundHost"));
    QVBoxLayout* lay = new QVBoxLayout(host);
    lay->setContentsMargins(30, 26, 30, 22);
    lay->addWidget(tabs_);
    setCentralWidget(host);
}

QWidget* MainWindow::buildOrderTab() {
    QWidget* page = new QWidget();
    QVBoxLayout* root = new QVBoxLayout(page);
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(10);

    const QString brandText = QStringLiteral("猫咖小栈·点单系统");
    QLabel* brand = nullptr;
    if (!logoPath_.isEmpty() && QFileInfo::exists(logoPath_)) {
        brand = new QLabel(QStringLiteral("<img src=\"%1\" width=\"31\" height=\"34\">  %2")
                               .arg(QDir::fromNativeSeparators(logoPath_), brandText));
    } else {
        brand = new QLabel(brandText);
    }
    brand->setObjectName(QStringLiteral("BrandLabel"));
    brand->setAlignment(Qt::AlignVCenter);
    QHBoxLayout* brandRow = new QHBoxLayout();
    brandRow->setSpacing(10);
    brandRow->addWidget(brand, 1);
    QPushButton* btnShowcase = new QPushButton(QStringLiteral("打开展示页 ↗"));
    btnShowcase->setObjectName(QStringLiteral("GhostButton"));
    btnShowcase->setCursor(Qt::PointingHandCursor);
    connect(btnShowcase, &QPushButton::clicked, this, &MainWindow::openShowcasePage);
    brandRow->addWidget(btnShowcase);
    root->addLayout(brandRow);

    QLabel* sub = new QLabel(
        QStringLiteral("MEOW COFFEE · ORDER SYSTEM  ·  实时计价  ·  本地持久化  ·  历史可查"));
    sub->setObjectName(QStringLiteral("BrandSubLabel"));
    root->addWidget(sub);
    root->addWidget(buildOrderInfoPanel());

    QHBoxLayout* columns = new QHBoxLayout();
    columns->setSpacing(12);
    columns->addWidget(buildCategoryPanel(), 2);
    columns->addWidget(buildDrinkPanel(), 3);
    columns->addWidget(buildConfigPanel(), 4);
    root->addLayout(columns, 3);

    root->addWidget(buildCartPanel(), 2);
    return page;
}

QGroupBox* MainWindow::buildOrderInfoPanel() {
    QGroupBox* box = new QGroupBox(QStringLiteral("订单信息 · 取餐方式与备注"));
    QHBoxLayout* lay = new QHBoxLayout(box);

    lay->addWidget(new QLabel(QStringLiteral("就餐方式")));
    rbDineIn_ = new QRadioButton(QStringLiteral("堂食"));
    rbTakeaway_ = new QRadioButton(QStringLiteral("外带"));
    rbTable_ = new QRadioButton(QStringLiteral("桌号"));
    bgMode_ = new QButtonGroup(this);
    bgMode_->addButton(rbDineIn_);
    bgMode_->addButton(rbTakeaway_);
    bgMode_->addButton(rbTable_);
    rbDineIn_->setChecked(true);
    lay->addWidget(rbDineIn_);
    lay->addWidget(rbTakeaway_);
    lay->addWidget(rbTable_);
    editTable_ = new QLineEdit();
    editTable_->setPlaceholderText(QStringLiteral("请输入桌号，例如 A08"));
    editTable_->setMaxLength(12);
    editTable_->setEnabled(false);
    lay->addWidget(editTable_);
    connect(rbDineIn_, &QRadioButton::toggled, this, [this](bool) { onModeChanged(); });
    connect(rbTakeaway_, &QRadioButton::toggled, this, [this](bool) { onModeChanged(); });
    connect(rbTable_, &QRadioButton::toggled, this, [this](bool) { onModeChanged(); });

    lay->addSpacing(12);
    lay->addWidget(new QLabel(QStringLiteral("支付")));
    rbPayLater_ = new QRadioButton(QStringLiteral("提交后支付"));
    rbPayNow_ = new QRadioButton(QStringLiteral("实时支付"));
    bgPay_ = new QButtonGroup(this);
    bgPay_->addButton(rbPayLater_);
    bgPay_->addButton(rbPayNow_);
    rbPayLater_->setChecked(true);
    lay->addWidget(rbPayLater_);
    lay->addWidget(rbPayNow_);
    connect(rbPayLater_, &QRadioButton::toggled, this, [this](bool) { onPayOptionChanged(); });
    connect(rbPayNow_, &QRadioButton::toggled, this, [this](bool) { onPayOptionChanged(); });

    lay->addSpacing(12);
    lay->addWidget(new QLabel(QStringLiteral("备注")));
    editNote_ = new QLineEdit();
    editNote_->setPlaceholderText(QStringLiteral("其他备注：到店自取时间等"));
    editNote_->setMaxLength(60);
    lay->addWidget(editNote_, 1);
    return box;
}

QGroupBox* MainWindow::buildCategoryPanel() {
    QGroupBox* box = new QGroupBox(QStringLiteral("1. 选择品类"));
    QVBoxLayout* lay = new QVBoxLayout(box);
    listCategory_ = new QListWidget();
    for (const auto& cat : categories()) listCategory_->addItem(cat);
    connect(listCategory_, &QListWidget::currentItemChanged, this,
            [this](QListWidgetItem* cur, QListWidgetItem* prev) { onCategoryChanged(cur, prev); });
    lay->addWidget(listCategory_);
    return box;
}

QGroupBox* MainWindow::buildDrinkPanel() {
    QGroupBox* box = new QGroupBox(QStringLiteral("2. 选择饮品"));
    QVBoxLayout* lay = new QVBoxLayout(box);
    listDrink_ = new QListWidget();
    connect(listDrink_, &QListWidget::currentItemChanged, this,
            [this](QListWidgetItem* cur, QListWidgetItem* prev) { onDrinkChanged(cur, prev); });
    lay->addWidget(listDrink_);
    return box;
}

QGroupBox* MainWindow::buildConfigPanel() {
    QGroupBox* box = new QGroupBox(QStringLiteral("3. 配置规格与加料"));
    QVBoxLayout* lay = new QVBoxLayout(box);
    lay->setSpacing(10);

    QHBoxLayout* sizeRow = new QHBoxLayout();
    sizeRow->addWidget(new QLabel(QStringLiteral("杯型：")));
    rbMedium_ = new QRadioButton(QStringLiteral("中杯"));
    rbLarge_ = new QRadioButton(QStringLiteral("大杯"));
    rbMedium_->setChecked(true);
    bgSize_ = new QButtonGroup(this);
    bgSize_->addButton(rbMedium_);
    bgSize_->addButton(rbLarge_);
    connect(rbMedium_, &QRadioButton::toggled, this, [this](bool) { refreshPrice(); });
    connect(rbLarge_, &QRadioButton::toggled, this, [this](bool) { refreshPrice(); });
    sizeRow->addWidget(rbMedium_);
    sizeRow->addWidget(rbLarge_);
    sizeRow->addStretch(1);
    lay->addLayout(sizeRow);

    lay->addWidget(new QLabel(QStringLiteral("加料（每杯最多 3 种，不可重复）：")));
    toppingsContainer_ = new QWidget();
    toppingsLay_ = new QVBoxLayout(toppingsContainer_);
    toppingsLay_->setContentsMargins(0, 0, 0, 0);
    toppingsLay_->setSpacing(6);
    lay->addWidget(toppingsContainer_);
    lay->addStretch(1);

    QHBoxLayout* qtyRow = new QHBoxLayout();
    qtyRow->addWidget(new QLabel(QStringLiteral("数量：")));
    spinQty_ = new QSpinBox();
    spinQty_->setRange(1, 99);
    spinQty_->setValue(1);
    connect(spinQty_, QOverload<int>::of(&QSpinBox::valueChanged),
            this, [this](int) { refreshPrice(); });
    qtyRow->addWidget(spinQty_);
    qtyRow->addStretch(1);
    lay->addLayout(qtyRow);

    lblPrice_ = new QLabel(QStringLiteral("实时单价：¥ --"));
    lblPrice_->setObjectName(QStringLiteral("PriceLabel"));
    lblPrice_->setAlignment(Qt::AlignCenter);
    lay->addWidget(lblPrice_);

    QLabel* hint = new QLabel(QStringLiteral("切换杯型 / 勾选加料，单价立即刷新（与结账同源）"));
    hint->setObjectName(QStringLiteral("HintLabel"));
    hint->setAlignment(Qt::AlignCenter);
    lay->addWidget(hint);

    btnAdd_ = new QPushButton(QStringLiteral("＋  加入订单"));
    btnAdd_->setObjectName(QStringLiteral("PrimaryButton"));
    connect(btnAdd_, &QPushButton::clicked, this, &MainWindow::addToCart);
    lay->addWidget(btnAdd_);
    return box;
}

QGroupBox* MainWindow::buildCartPanel() {
    QGroupBox* box = new QGroupBox(QStringLiteral("当前订单"));
    QVBoxLayout* lay = new QVBoxLayout(box);

    tableCart_ = new QTableWidget(0, 6);
    tableCart_->setHorizontalHeaderLabels(
        {QStringLiteral("饮品"), QStringLiteral("杯型"), QStringLiteral("加料"),
         QStringLiteral("数量"), QStringLiteral("单价"), QStringLiteral("小计")});
    tableCart_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tableCart_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableCart_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableCart_->setAlternatingRowColors(true);
    lay->addWidget(tableCart_);

    // 优惠策略单选，与展示页三种策略一致
    QHBoxLayout* promo = new QHBoxLayout();
    promo->addWidget(new QLabel(QStringLiteral("优惠策略")));
    comboStrategy_ = new QComboBox();
    comboStrategy_->addItem(discountStrategyText(DiscountStrategy::Normal),
                            static_cast<int>(DiscountStrategy::Normal));
    comboStrategy_->addItem(discountStrategyText(DiscountStrategy::Member90),
                            static_cast<int>(DiscountStrategy::Member90));
    comboStrategy_->addItem(discountStrategyText(DiscountStrategy::SecondHalf),
                            static_cast<int>(DiscountStrategy::SecondHalf));
    connect(comboStrategy_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onStrategyChanged);
    promo->addWidget(comboStrategy_);
    lblPromoDetail_ = new QLabel(QStringLiteral("优惠策略单选，不叠加"));
    lblPromoDetail_->setObjectName(QStringLiteral("HintLabel"));
    promo->addWidget(lblPromoDetail_, 1);
    lay->addLayout(promo);

    QHBoxLayout* bottom = new QHBoxLayout();
    btnRemove_ = new QPushButton(QStringLiteral("移除选中"));
    btnRemove_->setObjectName(QStringLiteral("GhostButton"));
    connect(btnRemove_, &QPushButton::clicked, this, &MainWindow::removeCartItem);
    btnClear_ = new QPushButton(QStringLiteral("清空"));
    btnClear_->setObjectName(QStringLiteral("GhostButton"));
    connect(btnClear_, &QPushButton::clicked, this, &MainWindow::clearCart);
    bottom->addWidget(btnRemove_);
    bottom->addWidget(btnClear_);
    bottom->addStretch(1);

    lblTotal_ = new QLabel(QStringLiteral("预估合计：¥ 0.00"));
    lblTotal_->setObjectName(QStringLiteral("TotalLabel"));
    bottom->addWidget(lblTotal_);
    bottom->addSpacing(12);

    btnSubmit_ = new QPushButton(QStringLiteral("生成订单"));
    btnSubmit_->setObjectName(QStringLiteral("PrimaryButton"));
    connect(btnSubmit_, &QPushButton::clicked, this, &MainWindow::submitOrder);
    btnPaySubmit_ = new QPushButton(QStringLiteral("完成支付"));
    btnPaySubmit_->setObjectName(QStringLiteral("PrimaryButton"));
    connect(btnPaySubmit_, &QPushButton::clicked, this, &MainWindow::submitOrderAndPay);
    bottom->addWidget(btnSubmit_);
    bottom->addWidget(btnPaySubmit_);
    lay->addLayout(bottom);
    return box;
}

QWidget* MainWindow::buildHistoryTab() {
    QWidget* page = new QWidget();
    QVBoxLayout* lay = new QVBoxLayout(page);
    lay->setContentsMargins(12, 12, 12, 12);
    lay->setSpacing(10);

    QHBoxLayout* flt = new QHBoxLayout();
    flt->addWidget(new QLabel(QStringLiteral("日期：")));
    dateEdit_ = new QDateEdit();
    dateEdit_->setCalendarPopup(true);
    dateEdit_->setDate(QDate::currentDate());
    dateEdit_->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    flt->addWidget(dateEdit_);
    btnByDate_ = new QPushButton(QStringLiteral("按日期查询"));
    connect(btnByDate_, &QPushButton::clicked, this, &MainWindow::queryByDate);
    flt->addWidget(btnByDate_);
    flt->addSpacing(16);
    flt->addWidget(new QLabel(QStringLiteral("订单号：")));
    editId_ = new QLineEdit();
    editId_->setPlaceholderText(QStringLiteral("输入订单号关键字…"));
    connect(editId_, &QLineEdit::returnPressed, this, &MainWindow::queryById);
    flt->addWidget(editId_, 1);
    btnById_ = new QPushButton(QStringLiteral("按订单号查询"));
    connect(btnById_, &QPushButton::clicked, this, &MainWindow::queryById);
    flt->addWidget(btnById_);
    btnAll_ = new QPushButton(QStringLiteral("显示全部"));
    btnAll_->setObjectName(QStringLiteral("GhostButton"));
    connect(btnAll_, &QPushButton::clicked, this, [this]() {
        const auto orders = manager_->all();
        refreshHistory(&orders);
    });
    flt->addWidget(btnAll_);
    lay->addLayout(flt);

    tableHistory_ = new QTableWidget(0, 5);
    tableHistory_->setHorizontalHeaderLabels(
        {QStringLiteral("订单号"), QStringLiteral("下单时间"), QStringLiteral("状态"),
         QStringLiteral("明细摘要"), QStringLiteral("金额(元)")});
    QHeaderView* hdr = tableHistory_->horizontalHeader();
    hdr->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    hdr->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    hdr->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    hdr->setSectionResizeMode(3, QHeaderView::Stretch);
    hdr->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    tableHistory_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableHistory_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableHistory_->setSelectionMode(QAbstractItemView::SingleSelection);
    tableHistory_->setAlternatingRowColors(true);
    connect(tableHistory_, &QTableWidget::itemSelectionChanged,
            this, &MainWindow::onHistorySelect);
    lay->addWidget(tableHistory_, 2);

    QGroupBox* detailBox = new QGroupBox(QStringLiteral("订单明细"));
    QVBoxLayout* dlay = new QVBoxLayout(detailBox);
    txtDetail_ = new QPlainTextEdit();
    txtDetail_->setReadOnly(true);
    txtDetail_->setFont(QFont(QStringLiteral("Consolas"), 10));
    dlay->addWidget(txtDetail_);

    QHBoxLayout* opRow = new QHBoxLayout();
    btnComplete_ = new QPushButton(QStringLiteral("完成"));
    btnCancel_ = new QPushButton(QStringLiteral("取消"));
    connect(btnComplete_, &QPushButton::clicked, this,
            [this]() { transitionSelected(OrderStatus::Completed); });
    connect(btnCancel_, &QPushButton::clicked, this,
            [this]() { transitionSelected(OrderStatus::Cancelled); });
    opRow->addWidget(btnComplete_);
    opRow->addWidget(btnCancel_);
    opRow->addStretch(1);
    btnRemoveOrder_ = new QPushButton(QStringLiteral("清空该订单"));
    btnRemoveOrder_->setObjectName(QStringLiteral("DangerButton"));
    connect(btnRemoveOrder_, &QPushButton::clicked, this, &MainWindow::removeSelectedOrder);
    opRow->addWidget(btnRemoveOrder_);
    dlay->addLayout(opRow);
    lay->addWidget(detailBox, 1);
    return page;
}

// ================================================================
// 点单页：联动逻辑
// ================================================================
void MainWindow::onCategoryChanged(QListWidgetItem* current, QListWidgetItem* /*previous*/) {
    if (!current) return;
    const QString cat = current->text();
    listDrink_->blockSignals(true);
    listDrink_->clear();
    for (const auto& name : drinksOf(cat)) listDrink_->addItem(name);
    listDrink_->blockSignals(false);
    if (listDrink_->count()) {
        listDrink_->setCurrentRow(0);
    } else {
        rebuildToppings({});
    }
}

void MainWindow::onDrinkChanged(QListWidgetItem* current, QListWidgetItem* /*previous*/) {
    if (!current) {
        rebuildToppings({});
        refreshPrice();
        return;
    }
    std::vector<QString> names;
    try {
        auto sample = createDrink(current->text());
        for (const auto& kv : sample->allowedToppings()) names.push_back(kv.first);
    } catch (const std::exception&) {
        names.clear();
    }
    rbMedium_->setChecked(true);
    spinQty_->setValue(1);
    rebuildToppings(names);
    refreshPrice();
}

void MainWindow::rebuildToppings(const std::vector<QString>& names) {
    while (toppingsLay_->count()) {
        QLayoutItem* item = toppingsLay_->takeAt(0);
        if (QLayout* sub = item->layout()) {
            while (sub->count()) {
                QLayoutItem* inner = sub->takeAt(0);
                delete inner->widget();
                delete inner;
            }
            delete sub;
        }
        if (QWidget* w = item->widget()) w->deleteLater();
        delete item;
    }
    toppingChecks_.clear();
    if (names.empty()) {
        QLabel* tip = new QLabel(QStringLiteral("（先选择饮品）"));
        tip->setObjectName(QStringLiteral("HintLabel"));
        toppingsLay_->addWidget(tip);
        return;
    }
    for (const auto& n : names) {
        QCheckBox* cb = new QCheckBox(QStringLiteral("%1  +¥%2").arg(n, toppingPriceText(n)));
        cb->setProperty("toppingName", n);
        connect(cb, &QCheckBox::toggled, this, &MainWindow::onToppingToggled);
        toppingsLay_->addWidget(cb);
        toppingChecks_.push_back(cb);
    }
}

QString MainWindow::toppingPriceText(const QString& name) const {
    try {
        auto d = createDrink(selectedDrinkName());
        auto it = d->allowedToppings().find(name);
        return QString::number(it == d->allowedToppings().end() ? 0.0 : it->second, 'f', 0);
    } catch (const std::exception&) {
        return QStringLiteral("0");
    }
}

void MainWindow::onToppingToggled(bool checked) {
    if (checked) {
        int count = 0;
        for (QCheckBox* cb : toppingChecks_) {
            if (cb->isChecked()) ++count;
        }
        if (count > MAX_TOPPINGS) {
            if (QCheckBox* sender = qobject_cast<QCheckBox*>(QObject::sender())) {
                sender->blockSignals(true);
                sender->setChecked(false);
                sender->blockSignals(false);
            }
            QMessageBox::warning(this, QStringLiteral("加料超出上限"),
                                 QStringLiteral("每杯最多选择 3 种加料，已达上限。"));
            return;
        }
    }
    refreshPrice();
}

QString MainWindow::selectedDrinkName() const {
    QListWidgetItem* item = listDrink_->currentItem();
    return item ? item->text() : QString();
}

std::unique_ptr<Drink> MainWindow::buildCurrentDrink() {
    const QString name = selectedDrinkName();
    if (name.isEmpty()) return nullptr;
    const CupSize size = rbLarge_->isChecked() ? CupSize::Large : CupSize::Medium;
    std::unique_ptr<Drink> drink;
    try {
        drink = createDrink(name, size);
    } catch (const std::exception&) {
        return nullptr;
    }
    for (QCheckBox* cb : toppingChecks_) {
        if (!cb->isChecked()) continue;
        QString tname = cb->property("toppingName").toString();
        if (tname.isEmpty()) tname = cb->text().split(QChar(L' ')).value(0);
        try {
            drink->addTopping(tname);
        } catch (const IllegalToppingException& e) {
            QMessageBox::warning(this, QStringLiteral("加料错误"),
                                 QString::fromStdString(e.what()));
            return nullptr;
        }
    }
    return drink;
}

DiscountStrategy MainWindow::selectedStrategy() const {
    return comboStrategy_ && comboStrategy_->currentIndex() >= 0
               ? static_cast<DiscountStrategy>(comboStrategy_->currentData().toInt())
               : DiscountStrategy::Normal;
}

void MainWindow::onStrategyChanged() {
    cart_->applyStrategy(selectedStrategy());
    refreshPrice();
}

void MainWindow::onModeChanged() {
    editTable_->setEnabled(rbTable_->isChecked());
    if (!rbTable_->isChecked()) editTable_->clear();
}

void MainWindow::onPayOptionChanged() {
    const bool payNow = rbPayNow_->isChecked();
    btnSubmit_->setObjectName(payNow ? QStringLiteral("GhostButton") : QStringLiteral("PrimaryButton"));
    btnPaySubmit_->setObjectName(payNow ? QStringLiteral("PrimaryButton") : QStringLiteral("GhostButton"));
    btnSubmit_->style()->unpolish(btnSubmit_);
    btnSubmit_->style()->polish(btnSubmit_);
    btnPaySubmit_->style()->unpolish(btnPaySubmit_);
    btnPaySubmit_->style()->polish(btnPaySubmit_);
}

void MainWindow::syncPayOption(bool payNow) {
    (payNow ? rbPayNow_ : rbPayLater_)->setChecked(true);
}

void MainWindow::refreshPrice() {
    auto drink = buildCurrentDrink();
    double extra = 0.0;
    if (drink) {
        const double unit = drink->price();
        lblPrice_->setText(QStringLiteral("实时单价：¥ %1").arg(money(unit)));
        extra = unit * spinQty_->value();
    } else {
        lblPrice_->setText(QStringLiteral("实时单价：¥ --"));
    }

    // 把左侧正在配置的饮品一起纳入优惠试算，便于下单前预览折后金额
    std::unique_ptr<Order> preview(cart_->clone());
    if (drink) preview->addItem(drink->clone(), spinQty_->value());
    preview->applyStrategy(selectedStrategy());
    const double subtotal = preview->subtotal();
    const double saving = preview->saving();
    lblTotal_->setText(QStringLiteral("原价 ¥%1 · 已减 ¥%2 · 应付 ¥%3")
                           .arg(money(subtotal), money(saving), money(subtotal - saving)));
    lblPromoDetail_->setText(saving > 0
                                 ? QStringLiteral("已减 ¥%1 · 优惠策略单选，不叠加").arg(money(saving))
                                 : QStringLiteral("优惠策略单选，不叠加"));
}

void MainWindow::refreshCategoryList() {
    listCategory_->blockSignals(true);
    listCategory_->clear();
    for (const auto& cat : categories()) listCategory_->addItem(cat);
    listCategory_->blockSignals(false);
    if (listCategory_->count()) listCategory_->setCurrentRow(0);
    else rebuildToppings({});
    refreshPrice();
}

void MainWindow::reloadCategoriesFromCatalog() {
    refreshCategoryList();
}

// ---------------------------------------------------------------
// 购物车操作
// ---------------------------------------------------------------
void MainWindow::addToCart() {
    auto drink = buildCurrentDrink();
    if (!drink) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先选择饮品。"));
        return;
    }
    const int qty = spinQty_->value();
    try {
        cart_->addItem(drink->clone(), qty);
    } catch (const std::exception& e) {
        QMessageBox::warning(this, QStringLiteral("加入失败"), QString::fromStdString(e.what()));
        return;
    }
    rbMedium_->setChecked(true);
    for (QCheckBox* cb : toppingChecks_) cb->setChecked(false);
    spinQty_->setValue(1);
    cart_->applyStrategy(selectedStrategy());
    refreshCartTable();
    refreshPrice();
    statusBar()->showMessage(QStringLiteral("已加入：%1 × %2")
                                 .arg(drink->specText(), QString::number(qty)));
}

void MainWindow::removeCartItem() {
    const int row = tableCart_->currentRow();
    if (row < 0) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先选中要移除的明细行。"));
        return;
    }
    try {
        cart_->removeItem(row);
    } catch (const std::exception& e) {
        QMessageBox::warning(this, QStringLiteral("移除失败"), QString::fromStdString(e.what()));
        return;
    }
    cart_->applyStrategy(selectedStrategy());
    refreshCartTable();
    refreshPrice();
}

void MainWindow::clearCart() {
    if (cart_->isEmpty()) return;
    cart_->clearItems();
    cart_->applyStrategy(selectedStrategy());
    refreshCartTable();
    refreshPrice();
    statusBar()->showMessage(QStringLiteral("已清空当前点单"));
}

void MainWindow::refreshCartTable() {
    tableCart_->setRowCount(0);
    for (const auto& it : cart_->items()) {
        const int r = tableCart_->rowCount();
        tableCart_->insertRow(r);
        tableCart_->setItem(r, 0, cell(it.drink().name()));
        tableCart_->setItem(r, 1, cell(cupSizeText(it.drink().size())));
        tableCart_->setItem(r, 2, cell(it.drink().toppingsText()));
        tableCart_->setItem(r, 3, cell(QString::number(it.quantity())));
        tableCart_->setItem(r, 4, cell(money(it.unitPrice())));
        tableCart_->setItem(r, 5, cell(money(it.lineTotal())));
    }
}

void MainWindow::submitOrder() {
    syncPayOption(false);
    doSubmitOrder(OrderStatus::PendingPayment, QStringLiteral("生成订单"));
}

void MainWindow::submitOrderAndPay() {
    syncPayOption(true);
    doSubmitOrder(OrderStatus::Paid, QStringLiteral("完成支付"));
}

void MainWindow::doSubmitOrder(OrderStatus status, const QString& action) {
    if (cart_->isEmpty()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("当前订单为空，请先加入饮品。"));
        return;
    }
    const QString mode = rbTable_->isChecked() ? QStringLiteral("桌号")
                         : (rbTakeaway_->isChecked() ? QStringLiteral("外带") : QStringLiteral("堂食"));
    const QString table = rbTable_->isChecked() ? editTable_->text().trimmed() : QString();
    const QString note = editNote_->text().trimmed();
    if (rbTable_->isChecked() && table.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请填写桌号。"));
        editTable_->setFocus();
        return;
    }
    cart_->setMode(mode);
    cart_->setTable(table);
    cart_->setNote(note);
    cart_->setStatusDirect(status);
    Order* submitted = nullptr;
    try {
        submitted = manager_->submit(*cart_);
    } catch (const FileIOException& e) {
        // 落盘失败：数据仍留在内存（cart 未清空），可重试
        QMessageBox::critical(this, QStringLiteral("提交失败（数据已保留在内存）"),
                              QString::fromStdString(e.what()));
        return;
    } catch (const std::exception& e) {
        QMessageBox::warning(this, QStringLiteral("提交失败"), QString::fromStdString(e.what()));
        return;
    }
    QStringList infoLines;
    infoLines << QStringLiteral("%1成功").arg(action)
              << QStringLiteral("订单号：%1").arg(submitted->orderId())
              << QStringLiteral("下单时间：%1").arg(submitted->createTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")))
              << QStringLiteral("就餐方式：%1").arg(submitted->mode().isEmpty() ? QStringLiteral("堂食") : submitted->mode());
    if (!submitted->table().isEmpty()) infoLines << QStringLiteral("桌号：%1").arg(submitted->table());
    if (!submitted->note().isEmpty())   infoLines << QStringLiteral("备注：%1").arg(submitted->note());
    infoLines << QStringLiteral("状态：%1").arg(orderStatusText(submitted->status()))
              << QStringLiteral("优惠策略：%1").arg(discountStrategyText(submitted->strategy()))
              << QStringLiteral("已减：¥ %1").arg(money(submitted->saving()))
              << QStringLiteral("应付金额：¥ %1").arg(money(submitted->total()))
              << QStringLiteral("")
              << QStringLiteral("订单已写入 orders.txt，重启仍可查询。");
    QMessageBox::information(this, QStringLiteral("下单成功"), infoLines.join(QStringLiteral("\n")));
    cart_ = std::make_unique<Order>();
    cart_->applyStrategy(selectedStrategy());
    refreshCartTable();
    refreshPrice();
    refreshHistory();
    tabs_->setCurrentIndex(1);
    statusBar()->showMessage(QStringLiteral("%1：订单 %2，金额 ¥%3")
                                 .arg(action, submitted->orderId(), money(submitted->total())));
}

// ================================================================
// 历史订单页
// ================================================================
void MainWindow::refreshHistory(const std::vector<Order*>* orders) {
    const std::vector<Order*> source = orders ? *orders : manager_->all();
    historyOrders_ = source;
    tableHistory_->setRowCount(0);
    tableHistory_->blockSignals(true);
    for (Order* o : historyOrders_) {
        const int r = tableHistory_->rowCount();
        tableHistory_->insertRow(r);
        tableHistory_->setItem(r, 0, cell(o->orderId()));
        tableHistory_->setItem(r, 1, cell(o->createTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"))));
        tableHistory_->setItem(r, 2, cell(orderStatusText(o->status())));
        tableHistory_->setItem(r, 3, cell(o->summary()));
        tableHistory_->setItem(r, 4, cell(money(o->total())));
    }
    tableHistory_->blockSignals(false);
    txtDetail_->clear();
    updateStatusButtons();
    statusBar()->showMessage(QStringLiteral("历史订单共 %1 条")
                                 .arg(QString::number(static_cast<int>(historyOrders_.size()))));
}

void MainWindow::queryByDate() {
    const auto orders = manager_->queryByDate(dateEdit_->date());
    refreshHistory(&orders);
}

void MainWindow::queryById() {
    const auto orders = manager_->queryById(editId_->text());
    refreshHistory(&orders);
}

Order* MainWindow::selectedHistoryOrder() const {
    const int row = tableHistory_->currentRow();
    if (row >= 0 && row < static_cast<int>(historyOrders_.size())) {
        return historyOrders_[static_cast<size_t>(row)];
    }
    return nullptr;
}

void MainWindow::onHistorySelect() {
    if (Order* order = selectedHistoryOrder()) {
        txtDetail_->setPlainText(order->detailText());
    } else {
        txtDetail_->clear();
    }
    updateStatusButtons();
}

void MainWindow::updateStatusButtons() {
    Order* order = selectedHistoryOrder();
    if (!order) {
        btnComplete_->setEnabled(false);
        btnCancel_->setEnabled(false);
        btnRemoveOrder_->setEnabled(false);
        return;
    }
    btnRemoveOrder_->setEnabled(true);
    btnComplete_->setEnabled(order->canTransitTo(OrderStatus::Completed));
    btnCancel_->setEnabled(order->canTransitTo(OrderStatus::Cancelled));
}

void MainWindow::transitionSelected(OrderStatus target) {
    Order* order = selectedHistoryOrder();
    if (!order) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选中一个订单。"));
        return;
    }
    try {
        manager_->updateStatus(order->orderId(), target);
    } catch (const std::exception& e) {
        QMessageBox::warning(this, QStringLiteral("操作失败"), QString::fromStdString(e.what()));
        return;
    }
    refreshHistory(&historyOrders_);
    for (int i = 0; i < static_cast<int>(historyOrders_.size()); ++i) {
        if (historyOrders_[static_cast<size_t>(i)]->orderId() == order->orderId()) {
            tableHistory_->selectRow(i);
            break;
        }
    }
    statusBar()->showMessage(QStringLiteral("订单 %1 状态已更新为「%2」")
                                 .arg(order->orderId(), orderStatusText(target)));
}

void MainWindow::removeSelectedOrder() {
    Order* order = selectedHistoryOrder();
    if (!order) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选中一个订单。"));
        return;
    }
    const auto ret = QMessageBox::question(
        this, QStringLiteral("确认清空"),
        QStringLiteral("确定要清空订单 %1 吗？此操作不可撤销。").arg(order->orderId()),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (ret != QMessageBox::Yes) return;
    try {
        manager_->remove(order->orderId());
    } catch (const std::exception& e) {
        QMessageBox::warning(this, QStringLiteral("删除失败"), QString::fromStdString(e.what()));
        return;
    }
    refreshHistory();
    statusBar()->showMessage(QStringLiteral("已清空订单 %1").arg(order->orderId()));
}

} // namespace coffee
