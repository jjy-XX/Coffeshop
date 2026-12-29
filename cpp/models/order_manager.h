#pragma once

#include <map>
#include <memory>
#include <QDate>
#include <QString>
#include <vector>

#include "enums.h"
#include "exceptions.h"
#include "order.h"

namespace coffee {

// 订单管理器：统一管理订单集合、文件流持久化、查询与删除。
// - 持久化：orders.txt 纯文本，首行版本号，每行一条订单。
//   写入采用「临时文件 + 原子替换」，避免中途中断截断历史。
// - 读取容错：逐行校验，坏行跳过并记入 error.log。
// - 提交事务：先写入内存再落盘；落盘失败则回滚内存。
class OrderManager {
public:
    explicit OrderManager(const QString& dataDir);

    void save() const;
    void load();

    Order* submit(const Order& order);
    Order* get(const QString& orderId);
    void remove(const QString& orderId);
    Order* updateStatus(const QString& orderId, OrderStatus target);

    std::vector<Order*> all() const;
    std::vector<Order*> queryByDate(const QDate& day) const;
    std::vector<Order*> queryById(const QString& keyword) const;
    int count() const noexcept { return static_cast<int>(orders_.size()); }

    const QString& dataDir() const noexcept { return dataDir_; }
    const QString& filePath() const noexcept { return filePath_; }
    QString generateOrderId();

private:
    void logError(const QString& message) const;
    void bumpSeq(const QString& orderId);

    QString dataDir_;
    QString filePath_;
    QString logPath_;
    std::map<QString, std::unique_ptr<Order>> orders_;
    int seq_ = 0;
};

} // namespace coffee
