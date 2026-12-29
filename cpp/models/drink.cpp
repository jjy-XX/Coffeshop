#include "drink.h"

#include <QStringList>
#include <cmath>

namespace coffee {

namespace {

double round2(double value) {
    return std::round(value * 100.0) / 100.0;
}

Catalog makeDefaultCatalog() {
    Catalog cat;
    auto reg = [&](const QString& category, const QString& name,
                   std::unique_ptr<Drink> (*ctor)(const QString&, CupSize)) {
        cat[category][name] = ctor;
    };
    auto milkTea = [](const QString& n, CupSize s) -> std::unique_ptr<Drink> {
        return std::make_unique<MilkTea>(n, s);
    };
    auto coffee = [](const QString& n, CupSize s) -> std::unique_ptr<Drink> {
        return std::make_unique<Coffee>(n, s);
    };
    auto soda = [](const QString& n, CupSize s) -> std::unique_ptr<Drink> {
        return std::make_unique<Soda>(n, s);
    };
    reg(QStringLiteral("奶茶"), QStringLiteral("珍珠奶茶"), milkTea);
    reg(QStringLiteral("奶茶"), QStringLiteral("椰果奶茶"), milkTea);
    reg(QStringLiteral("奶茶"), QStringLiteral("布丁奶茶"), milkTea);
    reg(QStringLiteral("咖啡"), QStringLiteral("美式咖啡"), coffee);
    reg(QStringLiteral("咖啡"), QStringLiteral("拿铁"), coffee);
    reg(QStringLiteral("汽水"), QStringLiteral("可乐"), soda);
    reg(QStringLiteral("汽水"), QStringLiteral("雪碧"), soda);
    return cat;
}

} // namespace

Drink::Drink(QString name, double basePrice, CupSize size)
    : name_(std::move(name)), basePrice_(basePrice), size_(size) {}

void Drink::addTopping(const QString& name) {
    auto it = allowed_.find(name);
    if (it == allowed_.end()) {
        throw IllegalToppingException(QStringLiteral("「%1」不支持加料「%2」").arg(name_, name));
    }
    for (const auto& existing : toppings_) {
        if (existing == name) {
            throw IllegalToppingException(QStringLiteral("加料「%1」已选择，不可重复添加").arg(name));
        }
    }
    if (static_cast<int>(toppings_.size()) >= MAX_TOPPINGS) {
        throw IllegalToppingException(QStringLiteral("每杯最多选择 3 种加料，已达上限"));
    }
    toppings_.push_back(name);
}

void Drink::setToppings(const std::vector<QString>& names) {
    toppings_.clear();
    for (const auto& n : names) {
        if (allowed_.count(n)) {
            toppings_.push_back(n);
        }
    }
}

double Drink::calcPrice() const {
    double extra = 0.0;
    for (const auto& n : toppings_) {
        extra += allowed_.at(n);
    }
    return round2((basePrice_ + extra) * sizeCoefficient());
}

QString Drink::toppingsText() const {
    if (toppings_.empty()) return QStringLiteral("无");
    QStringList list;
    for (const auto& t : toppings_) list << t;
    return list.join(QStringLiteral("、"));
}

QString Drink::specText() const {
    QString top = toppings_.empty()
                      ? QString()
                      : QStringLiteral("＋") + toppingsText();
    return QStringLiteral("%1×%2%3").arg(name_, cupSizeText(size_), top);
}

std::unique_ptr<Drink> Drink::clone() const {
    std::unique_ptr<Drink> copy = createDrink(name_, size_);
    copy->setToppings(toppings_);
    return copy;
}

MilkTea::MilkTea(const QString& name, CupSize size) : Drink(name, 12.0, size) {
    allowed_ = {{QStringLiteral("珍珠"), 2.0}, {QStringLiteral("椰果"), 2.0},
                {QStringLiteral("布丁"), 3.0}, {QStringLiteral("奶盖"), 3.0}};
}

Coffee::Coffee(const QString& name, CupSize size) : Drink(name, 15.0, size) {
    allowed_ = {{QStringLiteral("浓缩"), 4.0}, {QStringLiteral("燕麦奶"), 3.0}};
}

Soda::Soda(const QString& name, CupSize size) : Drink(name, 10.0, size) {
    allowed_ = {{QStringLiteral("柠檬片"), 1.0}, {QStringLiteral("薄荷"), 1.0}};
}

SyncedDrink::SyncedDrink(const QString& name, double basePrice,
                         std::map<QString, double> allowed,
                         std::map<CupSize, double> coefficients,
                         CupSize size)
    : Drink(name, basePrice, size),
      coefficients_(std::move(coefficients)) {
    allowed_ = std::move(allowed);
}

double SyncedDrink::sizeCoefficient() const {
    auto it = coefficients_.find(size());
    return it == coefficients_.end() ? 1.0 : it->second;
}

Catalog& catalog() {
    static Catalog instance = makeDefaultCatalog();
    return instance;
}

std::vector<QString> categories() {
    std::vector<QString> result;
    for (const auto& kv : catalog()) result.push_back(kv.first);
    return result;
}

std::vector<QString> drinksOf(const QString& category) {
    std::vector<QString> result;
    auto it = catalog().find(category);
    if (it != catalog().end()) {
        for (const auto& kv : it->second) result.push_back(kv.first);
    }
    return result;
}

std::unique_ptr<Drink> createDrink(const QString& name, CupSize size) {
    for (const auto& cat : catalog()) {
        auto it = cat.second.find(name);
        if (it != cat.second.end()) {
            return it->second(name, size);
        }
    }
    throw std::invalid_argument(("未知饮品: " + name).toStdString());
}

QString categoryOfDrink(const QString& name) {
    for (const auto& cat : catalog()) {
        if (cat.second.count(name)) return cat.first;
    }
    return QString();
}

} // namespace coffee
