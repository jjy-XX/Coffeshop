#pragma once

#include <memory>
#include <QString>
#include <vector>

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>

#include "models/drink.h"
#include "models/enums.h"
#include "models/order.h"
#include "models/order_manager.h"

namespace coffee {

// 主窗口：三栏点单页 + 历史订单查询页 + 菜单栏。
// 界面层只负责显示与收集输入；业务校验/计价/持久化全部交给模型层，
// 界面通过统一的 try/catch 捕获异常并转为中文提示，程序不会退出。
class MainWindow : public QMainWindow {
public:
    explicit MainWindow(OrderManager* manager, const QString& logoPath = QString(),
                        const QString& bgPath = QString(), QWidget* parent = nullptr);

    // 供启动器在同步状态变化时刷新品类列表
    void reloadCategoriesFromCatalog();

private:
    void buildMenu();
    void buildCentral();
    QWidget* buildOrderTab();
    QGroupBox* buildOrderInfoPanel();
    QGroupBox* buildCategoryPanel();
    QGroupBox* buildDrinkPanel();
    QGroupBox* buildConfigPanel();
    QGroupBox* buildCartPanel();
    QWidget* buildHistoryTab();

    void about();
    void onCategoryChanged(QListWidgetItem* current, QListWidgetItem* previous);
    void onDrinkChanged(QListWidgetItem* current, QListWidgetItem* previous);
    void rebuildToppings(const std::vector<QString>& names);
    QString toppingPriceText(const QString& name) const;
    void onToppingToggled(bool checked);
    QString selectedDrinkName() const;
    std::unique_ptr<Drink> buildCurrentDrink();
    void refreshPrice();
    void refreshCategoryList();
    DiscountStrategy selectedStrategy() const;
    void onStrategyChanged();
    void openShowcasePage();
    void onModeChanged();
    void onPayOptionChanged();
    void syncPayOption(bool payNow);

    void addToCart();
    void removeCartItem();
    void clearCart();
    void refreshCartTable();
    void submitOrder();
    void submitOrderAndPay();
    void doSubmitOrder(OrderStatus status, const QString& action);

    void refreshHistory(const std::vector<Order*>* orders = nullptr);
    void queryByDate();
    void queryById();
    Order* selectedHistoryOrder() const;
    void onHistorySelect();
    void updateStatusButtons();
    void transitionSelected(OrderStatus target);
    void removeSelectedOrder();

    OrderManager* manager_;
    std::unique_ptr<Order> cart_;
    QTabWidget* tabs_ = nullptr;

    QListWidget* listCategory_ = nullptr;
    QListWidget* listDrink_ = nullptr;
    QRadioButton* rbMedium_ = nullptr;
    QRadioButton* rbLarge_ = nullptr;
    QButtonGroup* bgSize_ = nullptr;
    QWidget* toppingsContainer_ = nullptr;
    QVBoxLayout* toppingsLay_ = nullptr;
    std::vector<QCheckBox*> toppingChecks_;
    QSpinBox* spinQty_ = nullptr;
    QLabel* lblPrice_ = nullptr;
    QLabel* lblTotal_ = nullptr;
    QComboBox* comboStrategy_ = nullptr;
    QLabel* lblPromoDetail_ = nullptr;
    QPushButton* btnAdd_ = nullptr;
    QPushButton* btnRemove_ = nullptr;
    QPushButton* btnClear_ = nullptr;
    QPushButton* btnSubmit_ = nullptr;
    QPushButton* btnPaySubmit_ = nullptr;
    QTableWidget* tableCart_ = nullptr;

    QRadioButton* rbDineIn_ = nullptr;
    QRadioButton* rbTakeaway_ = nullptr;
    QRadioButton* rbTable_ = nullptr;
    QButtonGroup* bgMode_ = nullptr;
    QLineEdit* editTable_ = nullptr;
    QRadioButton* rbPayLater_ = nullptr;
    QRadioButton* rbPayNow_ = nullptr;
    QButtonGroup* bgPay_ = nullptr;
    QLineEdit* editNote_ = nullptr;

    QDateEdit* dateEdit_ = nullptr;
    QLineEdit* editId_ = nullptr;
    QPushButton* btnByDate_ = nullptr;
    QPushButton* btnById_ = nullptr;
    QPushButton* btnAll_ = nullptr;
    QTableWidget* tableHistory_ = nullptr;
    QPlainTextEdit* txtDetail_ = nullptr;
    QPushButton* btnComplete_ = nullptr;
    QPushButton* btnCancel_ = nullptr;
    QPushButton* btnRemoveOrder_ = nullptr;
    std::vector<Order*> historyOrders_;
    QString logoPath_;
    QString bgPath_;
};

} // namespace coffee
