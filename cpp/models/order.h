#pragma once

#include <memory>
#include <QDateTime>
#include <QString>
#include <vector>

#include "drink.h"
#include "enums.h"
#include "exceptions.h"

namespace coffee {

// 一条订单明细：一杯（一种配置的）饮品 × 数量。
// 组合持有 Drink 基类指针，通过虚函数 calcPrice() 实现多态计价。
class OrderItem {
public:
    OrderItem(std::unique_ptr<Drink> drink, int quantity);
    OrderItem(const OrderItem&) = delete;
    OrderItem& operator=(const OrderItem&) = delete;
    OrderItem(OrderItem&&) noexcept = default;
    OrderItem& operator=(OrderItem&&) noexcept = default;

    const Drink& drink() const { return *drink_; }
    Drink& drink() { return *drink_; }
    int quantity() const noexcept { return quantity_; }
    double unitPrice() const { return drink_->price(); }
    double lineTotal() const;

    QString toStr() const;
    static OrderItem fromStr(const QString& text);
    std::unique_ptr<OrderItem> clone() const;

private:
    std::unique_ptr<Drink> drink_;
    int quantity_;
};

// 一笔订单：聚合明细、计算总额，并维护订单状态机。
class Order {
public:
    explicit Order(QString orderId = QString(),
                   QDateTime createTime = QDateTime::currentDateTime());
    Order(const Order&) = delete;
    Order& operator=(const Order&) = delete;
    Order(Order&&) noexcept = default;
    Order& operator=(Order&&) noexcept = default;

    const QString& orderId() const noexcept { return orderId_; }
    void setOrderId(const QString& id) { orderId_ = id; }
    const QDateTime& createTime() const noexcept { return createTime_; }
    OrderStatus status() const noexcept { return status_; }
    void setStatusDirect(OrderStatus status) noexcept { status_ = status; }
    const std::vector<OrderItem>& items() const noexcept { return items_; }

    void addItem(std::unique_ptr<Drink> drink, int quantity);
    void removeItem(int index);
    void clearItems() noexcept { items_.clear(); }
    bool isEmpty() const noexcept { return items_.empty(); }
    int itemCount() const noexcept { return static_cast<int>(items_.size()); }
    double subtotal() const;
    double saving() const noexcept { return saving_; }
    DiscountStrategy strategy() const noexcept { return strategy_; }
    void applyStrategy(DiscountStrategy strategy);
    const QString& mode() const noexcept { return mode_; }
    void setMode(const QString& mode) { mode_ = mode; }
    const QString& table() const noexcept { return table_; }
    void setTable(const QString& table) { table_ = table; }
    const QString& note() const noexcept { return note_; }
    void setNote(const QString& note) { note_ = note; }
    double total() const;

    bool canTransitTo(OrderStatus target) const;
    void setStatus(OrderStatus target);

    QString summary() const;
    QString detailText() const;
    QString toLine() const;
    static Order fromLine(const QString& line);
    std::unique_ptr<Order> clone() const;

private:
    QString orderId_;
    QDateTime createTime_;
    OrderStatus status_ = OrderStatus::PendingPayment;
    DiscountStrategy strategy_ = DiscountStrategy::Normal;
    double saving_ = 0.0;
    QString mode_;
    QString table_;
    QString note_;
    std::vector<OrderItem> items_;
};

} // namespace coffee
