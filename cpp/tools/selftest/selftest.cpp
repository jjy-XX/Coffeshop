// C++ 版核心逻辑自测：验证继承与多态、异常族、文件流持久化、同步配置与界面装配。
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <cmath>
#include <cstdio>
#include <iostream>

#include "catalog_config.h"
#include "drink.h"
#include "order.h"
#include "order_manager.h"
#include "main_window.h"
#include "styles.h"

using namespace coffee;

namespace {

int failures = 0;

void check(bool condition, const char* label) {
    if (condition) {
        std::cout << "[PASS] " << label << std::endl;
    } else {
        std::cout << "[FAIL] " << label << std::endl;
        ++failures;
    }
}

bool near(double a, double b) { return std::fabs(a - b) < 0.005; }

template <typename Ex, typename Fn>
void checkThrow(Fn fn, const char* label) {
    try {
        fn();
        std::cout << "[FAIL] " << label << " (未抛出异常)" << std::endl;
        ++failures;
    } catch (const Ex&) {
        std::cout << "[PASS] " << label << std::endl;
    } catch (const std::exception& e) {
        std::cout << "[FAIL] " << label << " (异常类型不符: " << e.what() << ")" << std::endl;
        ++failures;
    }
}

} // namespace

int main(int argc, char* argv[]) {
    // 1. 继承与多态：Drink 抽象基类 + 三个派生类 + 模板方法 calcPrice()
    {
        auto tea = createDrink(QStringLiteral("珍珠奶茶"), CupSize::Large);
        tea->addTopping(QStringLiteral("珍珠"));
        tea->addTopping(QStringLiteral("布丁"));
        check(near(tea->price(), 21.25), "MilkTea 大杯加料计价 21.25");

        auto coffeeDrink = createDrink(QStringLiteral("美式咖啡"), CupSize::Large);
        coffeeDrink->addTopping(QStringLiteral("浓缩"));
        check(near(coffeeDrink->price(), 23.75), "Coffee 大杯加料计价 23.75");

        auto soda = createDrink(QStringLiteral("可乐"), CupSize::Medium);
        soda->addTopping(QStringLiteral("柠檬片"));
        check(near(soda->price(), 11.0), "Soda 中杯加料计价 11.00");

        Order order;
        order.addItem(tea->clone(), 2);
        order.addItem(coffeeDrink->clone(), 1);
        order.addItem(soda->clone(), 3);
        check(near(order.total(), 42.50 + 23.75 + 33.00), "Order 多态汇总金额与 orders.txt 一致");
    }

    // 2. 异常类族：非法输入、越界、状态机非法转移
    {
        auto tea = createDrink(QStringLiteral("珍珠奶茶"));
        checkThrow<IllegalToppingException>([&]() { tea->addTopping(QStringLiteral("浓缩")); },
                                            "非法加料抛 IllegalToppingException");
        tea->addTopping(QStringLiteral("珍珠"));
        tea->addTopping(QStringLiteral("椰果"));
        tea->addTopping(QStringLiteral("布丁"));
        checkThrow<IllegalToppingException>([&]() { tea->addTopping(QStringLiteral("奶盖")); },
                                            "超过 3 种加料抛 IllegalToppingException");
        checkThrow<InvalidQuantityException>([&]() { Order o; o.addItem(tea->clone(), 100); },
                                             "数量越界抛 InvalidQuantityException");
        Order o;
        o.addItem(tea->clone(), 1);
        checkThrow<std::out_of_range>([&]() { o.removeItem(5); }, "明细越界抛 std::out_of_range");
        checkThrow<InvalidStateException>([&]() { o.setStatus(OrderStatus::Completed); },
                                          "待支付直达已完成抛 InvalidStateException");
        o.setStatus(OrderStatus::Paid);
        o.setStatus(OrderStatus::Completed);
        check(o.status() == OrderStatus::Completed, "合法状态转移 待支付->已支付->已完成");
    }

    // 3. 文件流持久化：提交 -> 重载 -> 状态变更 -> 删除；坏行容错
    {
        QTemporaryDir temp;
        check(temp.isValid(), "创建临时数据目录");
        const QString dir = temp.path();
        OrderManager manager(dir);
        // 写入一条坏行，验证 load 容错与 error.log
        QFile f(QDir(dir).filePath(QStringLiteral("orders.txt")));
        f.open(QIODevice::Append | QIODevice::Text);
        f.write("BAD_LINE|not-a-date|未知状态|xx|yy\n");
        f.close();
        manager.load();
        check(QFileInfo::exists(QDir(dir).filePath(QStringLiteral("error.log"))),
              "坏行跳过并写入 error.log");

        Order cart;
        auto drink = createDrink(QStringLiteral("拿铁"), CupSize::Large);
        drink->addTopping(QStringLiteral("燕麦奶"));
        cart.addItem(std::move(drink), 2);
        Order* submitted = manager.submit(cart);
        check(submitted && submitted->orderId().startsWith(QStringLiteral("ORD")),
              "提交订单生成 ORD 订单号");
        check(near(submitted->total(), 45.0), "提交订单金额 45.00");
        manager.updateStatus(submitted->orderId(), OrderStatus::Paid);

        OrderManager reloaded(dir);
        check(reloaded.count() == 1, "重启后从 orders.txt 恢复订单");
        Order* restored = reloaded.get(submitted->orderId());
        check(restored->status() == OrderStatus::Paid, "状态持久化恢复为已支付");
        check(near(restored->total(), 45.0), "金额与明细持久化恢复一致");
        reloaded.remove(submitted->orderId());
        check(reloaded.count() == 0, "删除订单并落盘");
    }

    // 4. 同步配置解析（bat_sync_info.json -> 饮品目录 + 库存）
    {
        const QString projectRoot = QDir(QDir::currentPath()).filePath(QStringLiteral(".."));
        const SyncState state = readSyncState(projectRoot + QStringLiteral("/data"));
        check(state.hasConfig, "解析 bat_sync_info.json 的 config 字段");
        check(!state.signature.isEmpty(), "生成同步状态签名（检测同秒修改）");
        QTemporaryDir invTemp;
        applySyncedConfig(state.config, state.inventory, invTemp.path());
        const auto cats = categories();
        check(!cats.empty(), "同步后饮品目录非空");
        check(createDrink(QStringLiteral("百香果果茶")) != nullptr, "同步后支持展示页新增饮品");

        // 新增品类/饮品 + 库存补充后再同步
        const QString editJson = QStringLiteral(R"({
            "categories": [
                {"id":"c1","name":"奶茶","basePrice":12,"ingredientName":"奶茶基底",
                 "toppings":[{"name":"珍珠","price":2}]},
                {"id":"c2","name":"果茶","basePrice":16,"ingredientName":"果茶基底",
                 "toppings":[{"name":"椰果","price":2}]}
            ],
            "drinks": [
                {"id":"d1","name":"珍珠奶茶","categoryId":"c1"},
                {"id":"d2","name":"百香果果茶","categoryId":"c2"}
            ]
        })");
        std::map<QString, int> inv = {{QStringLiteral("奶茶基底"), 99},
                                      {QStringLiteral("珍珠"), 50},
                                      {QStringLiteral("果茶基底"), 30},
                                      {QStringLiteral("椰果"), 20}};
        applySyncedConfig(JsonValue::parse(editJson), inv, invTemp.path());
        auto tea = createDrink(QStringLiteral("百香果果茶"), CupSize::Large);
        check(near(tea->price(), 20.0), "新增品类/饮品后按新基础价多态计价 20.00");
        QFile invFile(QDir(invTemp.path()).filePath(QStringLiteral("inventory.txt")));
        check(invFile.open(QIODevice::ReadOnly | QIODevice::Text) &&
              QString::fromUtf8(invFile.readAll()).contains(QStringLiteral("奶茶基底|99")),
              "库存补充后同步写入 data/inventory.txt");

        // 删除品类后再次同步：目录与库存同步移除
        const QString delJson = QStringLiteral(R"({
            "categories": [
                {"id":"c1","name":"奶茶","basePrice":12,"ingredientName":"奶茶基底",
                 "toppings":[{"name":"珍珠","price":2}]}
            ],
            "drinks": [{"id":"d1","name":"珍珠奶茶","categoryId":"c1"}]
        })");
        std::map<QString, int> inv2 = {{QStringLiteral("奶茶基底"), 99},
                                       {QStringLiteral("珍珠"), 50}};
        applySyncedConfig(JsonValue::parse(delJson), inv2, invTemp.path());
        bool removed = true;
        try { createDrink(QStringLiteral("百香果果茶")); removed = false; } catch (const std::exception&) {}
        check(removed, "删除品类后目录不再包含该品类饮品");
        invFile.close();
        check(invFile.open(QIODevice::ReadOnly | QIODevice::Text) &&
              !QString::fromUtf8(invFile.readAll()).contains(QStringLiteral("果茶基底")),
              "删除品类后库存文件同步移除其原料");
    }

    // 5. GUI 装配（离屏模式，不弹出窗口）
    {
        QApplication app(argc, argv);
        app.setStyleSheet(QSS);
        QTemporaryDir temp;
        OrderManager manager(temp.path());
        MainWindow win(&manager);
        check(win.findChildren<QPushButton*>().size() > 10, "主窗口按钮与控件已装配");
        check(win.findChildren<QTableWidget*>().size() == 2, "购物车与历史订单表格已装配");
    }

    std::cout << "\n失败用例数: " << failures << "\n";
    return failures == 0 ? 0 : 1;
}
