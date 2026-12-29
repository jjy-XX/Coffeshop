#pragma once

#include <functional>
#include <map>
#include <memory>
#include <QString>
#include <vector>

#include "enums.h"
#include "exceptions.h"

namespace coffee {

constexpr int MAX_TOPPINGS = 3;

// 饮品抽象基类：模板方法与多态的核心。
// calcPrice() 统一实现「(基础价 + 加料总和) × 杯型系数」，
// sizeCoefficient() 为纯虚钩子，由派生类按品类规则覆写。
class Drink {
public:
    Drink(QString name, double basePrice, CupSize size = CupSize::Medium);
    virtual ~Drink() = default;

    const QString& name() const noexcept { return name_; }
    double basePrice() const noexcept { return basePrice_; }
    CupSize size() const noexcept { return size_; }
    const std::map<QString, double>& allowedToppings() const noexcept { return allowed_; }
    const std::vector<QString>& toppings() const noexcept { return toppings_; }

    void addTopping(const QString& name);
    void setToppings(const std::vector<QString>& names);
    void clearToppings() noexcept { toppings_.clear(); }

    virtual double sizeCoefficient() const = 0;      // 多态钩子
    double calcPrice() const;                        // 模板方法
    double price() const { return calcPrice(); }

    QString toppingsText() const;
    QString specText() const;
    std::unique_ptr<Drink> clone() const;

protected:
    std::map<QString, double> allowed_;              // 加料名 -> 加价（组合而非继承）

private:
    QString name_;
    double basePrice_;
    CupSize size_;
    std::vector<QString> toppings_;
};

// 奶茶：基础价 12，加料白名单见构造函数。
class MilkTea : public Drink {
public:
    explicit MilkTea(const QString& name, CupSize size = CupSize::Medium);
    double sizeCoefficient() const override { return size() == CupSize::Large ? 1.25 : 1.0; }
};

// 咖啡：基础价 15，加料白名单见构造函数。
class Coffee : public Drink {
public:
    explicit Coffee(const QString& name, CupSize size = CupSize::Medium);
    double sizeCoefficient() const override { return size() == CupSize::Large ? 1.25 : 1.0; }
};

// 汽水：基础价 10，加料白名单见构造函数。
class Soda : public Drink {
public:
    explicit Soda(const QString& name, CupSize size = CupSize::Medium);
    double sizeCoefficient() const override { return size() == CupSize::Large ? 1.25 : 1.0; }
};

// 由展示页同步配置动态构造的饮品（定价、加料白名单与杯型系数来自配置）。
class SyncedDrink : public Drink {
public:
    SyncedDrink(const QString& name, double basePrice,
                std::map<QString, double> allowed,
                std::map<CupSize, double> coefficients,
                CupSize size = CupSize::Medium);
    double sizeCoefficient() const override;

private:
    std::map<CupSize, double> coefficients_;
};

// 饮品目录：品类 -> { 饮品名 : 工厂函数 }
using DrinkFactory = std::function<std::unique_ptr<Drink>(const QString&, CupSize)>;
using Catalog = std::map<QString, std::map<QString, DrinkFactory>>;

Catalog& catalog();
std::vector<QString> categories();
std::vector<QString> drinksOf(const QString& category);
std::unique_ptr<Drink> createDrink(const QString& name, CupSize size = CupSize::Medium);
QString categoryOfDrink(const QString& name);

} // namespace coffee
