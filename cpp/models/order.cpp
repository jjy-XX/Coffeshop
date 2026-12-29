#include "order.h"

#include <cmath>
#include <map>
#include <QStringList>

namespace coffee {

namespace {

double round2(double value) {
    return std::round(value * 100.0) / 100.0;
}

// 状态机合法转移：待支付 -> 已支付/已取消；已支付 -> 已完成/已取消；其余为终止态。
bool isLegalTransition(OrderStatus from, OrderStatus to) {
    if (from == OrderStatus::PendingPayment) {
        return to == OrderStatus::Paid || to == OrderStatus::Cancelled;
    }
    if (from == OrderStatus::Paid) {
        return to == OrderStatus::Completed || to == OrderStatus::Cancelled;
    }
    return false;
}

std::vector<QString> splitQString(const QString& text, QChar sep) {
    std::vector<QString> parts;
    for (const auto& chunk : text.split(sep)) {
        parts.push_back(chunk);
    }
    return parts;
}

// 与展示页 calcPromo 规则一致：会员九折按原价 10% 减；
// 同品类第二杯半价按购物车顺序累计各品类杯数，偶数杯减单价的 50%。
double computeSaving(DiscountStrategy strategy, const std::vector<OrderItem>& items) {
    double subtotal = 0.0;
    for (const auto& it : items) subtotal += it.lineTotal();
    if (strategy == DiscountStrategy::Member90) {
        return round2(subtotal * 0.1);
    }
    if (strategy == DiscountStrategy::SecondHalf) {
        std::map<QString, int> seen;
        double saving = 0.0;
        for (const auto& it : items) {
            const QString cat = categoryOfDrink(it.drink().name());
            const int start = seen[cat];
            for (int i = 1; i <= it.quantity(); ++i) {
                if ((start + i) % 2 == 0) saving += it.unitPrice() * 0.5;
            }
            seen[cat] = start + it.quantity();
        }
        return round2(saving);
    }
    return 0.0;
}

} // namespace

OrderItem::OrderItem(std::unique_ptr<Drink> drink, int quantity)
    : drink_(std::move(drink)), quantity_(quantity) {
    if (!drink_ || quantity < 1 || quantity > 99) {
        throw InvalidQuantityException(QStringLiteral("数量须为 1-99 的整数"));
    }
}

double OrderItem::lineTotal() const {
    return round2(unitPrice() * quantity_);
}

QString OrderItem::toStr() const {
    QStringList tops;
    for (const auto& t : drink_->toppings()) tops << t;
    const QString topText = tops.isEmpty() ? QStringLiteral("-") : tops.join(QStringLiteral(","));
    return QStringLiteral("%1×%2×%3×%4")
        .arg(drink_->name(), cupSizeText(drink_->size()), QString::number(quantity_), topText);
}

OrderItem OrderItem::fromStr(const QString& text) {
    // 明细字段数应为 4：名称×杯型×数量×加料(逗号分隔，无则 -)
    const auto parts = splitQString(text, QChar(L'×'));
    if (parts.size() != 4) {
        throw std::invalid_argument(("明细字段数错误: " + text).toStdString());
    }
    const CupSize size = cupSizeFromText(parts[1]);
    bool ok = false;
    const int qty = parts[2].trimmed().toInt(&ok);
    if (!ok) {
        throw InvalidQuantityException(QStringLiteral("明细数量不是整数: %1").arg(parts[2]));
    }
    auto drink = createDrink(parts[0], size);
    if (!parts[3].isEmpty() && parts[3] != QStringLiteral("-")) {
        std::vector<QString> names;
        for (const auto& t : parts[3].split(QChar(L','))) {
            if (!t.trimmed().isEmpty()) names.push_back(t.trimmed());
        }
        drink->setToppings(names);
    }
    return OrderItem(std::move(drink), qty);
}

std::unique_ptr<OrderItem> OrderItem::clone() const {
    return std::make_unique<OrderItem>(drink_->clone(), quantity_);
}

Order::Order(QString orderId, QDateTime createTime)
    : orderId_(std::move(orderId)), createTime_(std::move(createTime)) {}

void Order::addItem(std::unique_ptr<Drink> drink, int quantity) {
    items_.emplace_back(std::move(drink), quantity);
}

void Order::removeItem(int index) {
    if (index < 0 || index >= itemCount()) {
        throw std::out_of_range("明细序号越界");
    }
    items_.erase(items_.begin() + index);
}

double Order::subtotal() const {
    double sum = 0.0;
    for (const auto& item : items_) sum += item.lineTotal();
    return round2(sum);
}

void Order::applyStrategy(DiscountStrategy strategy) {
    strategy_ = strategy;
    saving_ = computeSaving(strategy, items_);
}

double Order::total() const {
    return round2(subtotal() - saving_);
}

bool Order::canTransitTo(OrderStatus target) const {
    return isLegalTransition(status_, target);
}

void Order::setStatus(OrderStatus target) {
    if (!canTransitTo(target)) {
        throw InvalidStateException(
            QStringLiteral("订单 %1 当前状态为「%2」，不能变更为「%3」")
                .arg(orderId_, orderStatusText(status_), orderStatusText(target)));
    }
    status_ = target;
}

QString Order::summary() const {
    if (items_.empty()) return QStringLiteral("（空订单）");
    QStringList parts;
    for (const auto& it : items_) {
        parts << QStringLiteral("%1×%2").arg(it.drink().specText(), QString::number(it.quantity()));
    }
    return parts.join(QStringLiteral("；"));
}

QString Order::detailText() const {
    QStringList lines;
    lines << QStringLiteral("订单号：%1").arg(orderId_)
          << QStringLiteral("下单时间：%1").arg(createTime_.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")))
          << QStringLiteral("状态：%1").arg(orderStatusText(status_))
          << QStringLiteral("就餐方式：%1").arg(mode_.isEmpty() ? QStringLiteral("堂食") : mode_)
          << QStringLiteral("桌号：%1").arg(table_.isEmpty() ? QStringLiteral("-") : table_)
          << QStringLiteral("备注：%1").arg(note_.isEmpty() ? QStringLiteral("-") : note_)
          << QString(30, QChar(L'-'));
    for (int i = 0; i < itemCount(); ++i) {
        const auto& it = items_[static_cast<size_t>(i)];
        lines << QStringLiteral("%1. %2  数量 %3  单价 %4  小计 %5")
                     .arg(QString::number(i + 1), it.drink().specText(),
                          QString::number(it.quantity()),
                          QString::number(it.unitPrice(), 'f', 2),
                          QString::number(it.lineTotal(), 'f', 2));
    }
    lines << QString(30, QChar(L'-'))
          << QStringLiteral("优惠策略：%1").arg(discountStrategyText(strategy_))
          << QStringLiteral("已减：%1 元").arg(QString::number(saving_, 'f', 2))
          << QStringLiteral("合计：%1 元").arg(QString::number(total(), 'f', 2));
    return lines.join(QStringLiteral("\n"));
}

QString Order::toLine() const {
    // 一行一条订单：订单号|下单时间|状态|应付金额|明细1;明细2...|优惠策略|已减金额|就餐方式|桌号|备注
    QStringList itemLines;
    for (const auto& it : items_) itemLines << it.toStr();
    return QStringLiteral("%1|%2|%3|%4|%5|%6|%7|%8|%9|%10")
        .arg(orderId_,
             createTime_.toString(QStringLiteral("yyyy-MM-ddTHH:mm:ss")),
             orderStatusText(status_),
             QString::number(total(), 'f', 2),
             itemLines.join(QStringLiteral(";")),
             discountStrategyText(strategy_),
             QString::number(saving_, 'f', 2))
        .arg(mode_, table_, note_);
}

Order Order::fromLine(const QString& line) {
    // 兼容 5 列旧格式、7 列优惠策略格式与 10 列订单信息格式，只按前 9 个 '|' 分割
    QStringList fields;
    QString current;
    int pipeCount = 0;
    for (QChar ch : line) {
        if (ch == QChar(L'|') && pipeCount < 9) {
            fields << current;
            current.clear();
            ++pipeCount;
        } else {
            current.append(ch);
        }
    }
    fields << current;
    if (fields.size() != 5 && fields.size() != 7 && fields.size() != 10) {
        throw std::invalid_argument(("订单字段数错误(应为5/7/10): " + line).toStdString());
    }
    const QDateTime createTime = QDateTime::fromString(fields[1], QStringLiteral("yyyy-MM-ddTHH:mm:ss"));
    if (!createTime.isValid()) {
        throw std::invalid_argument(("订单时间格式错误: " + fields[1]).toStdString());
    }
    Order order(fields[0], createTime);
    order.setStatusDirect(orderStatusFromText(fields[2]));
    if (fields.size() >= 7) {
        order.strategy_ = discountStrategyFromText(fields[5].trimmed());
        bool ok = false;
        const double saved = fields[6].trimmed().toDouble(&ok);
        order.saving_ = ok ? saved : 0.0;
    }
    if (fields.size() == 10) {
        order.mode_ = fields[7].trimmed();
        order.table_ = fields[8].trimmed();
        order.note_ = fields[9].trimmed();
    }
    if (!fields[4].trimmed().isEmpty()) {
        for (const auto& chunk : fields[4].split(QChar(L';'))) {
            if (!chunk.trimmed().isEmpty()) {
                order.items_.push_back(OrderItem::fromStr(chunk.trimmed()));
            }
        }
    }
    return order;
}

std::unique_ptr<Order> Order::clone() const {
    auto copy = std::make_unique<Order>(orderId_, createTime_);
    copy->setStatusDirect(status_);
    copy->strategy_ = strategy_;
    copy->saving_ = saving_;
    copy->mode_ = mode_;
    copy->table_ = table_;
    copy->note_ = note_;
    for (const auto& it : items_) {
        copy->items_.push_back(std::move(*it.clone()));
    }
    return copy;
}

} // namespace coffee
