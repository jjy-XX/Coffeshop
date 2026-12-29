#include "order_manager.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <QDateTime>
#include <QDir>
#include <QStringList>
#include <windows.h>

namespace coffee {

namespace {

const char* FILE_VERSION = "COFFEE_ORDER_FILE_V1";

std::string toUtf8(const QString& s) {
    const QByteArray bytes = s.toUtf8();
    return std::string(bytes.constData(), static_cast<size_t>(bytes.size()));
}

QString fromUtf8(const std::string& s) {
    return QString::fromUtf8(s.data(), static_cast<int>(s.size()));
}

// 与 Python os.replace 等价的原子替换（Windows 目标存在时也可直接替换）。
bool replaceFile(const QString& from, const QString& to) {
    return MoveFileExW(from.toStdWString().c_str(), to.toStdWString().c_str(),
                       MOVEFILE_REPLACE_EXISTING) != 0;
}

QString timestampNow() {
    return QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-ddTHH:mm:ss"));
}

} // namespace

OrderManager::OrderManager(const QString& dataDir) : dataDir_(dataDir) {
    filePath_ = QDir(dataDir_).filePath(QStringLiteral("orders.txt"));
    logPath_ = QDir(dataDir_).filePath(QStringLiteral("error.log"));
    std::error_code ec;
    if (!std::filesystem::create_directories(dataDir_.toStdWString(), ec) && ec) {
        throw FileIOException(QStringLiteral("无法创建数据目录 %1: %2")
                                  .arg(dataDir_, QString::fromStdString(ec.message())));
    }
    load();
}

void OrderManager::save() const {
    const QString tmpPath = filePath_ + QStringLiteral(".tmp");
    try {
        std::ofstream out(tmpPath.toStdWString(), std::ios::binary | std::ios::trunc);
        if (!out.is_open()) {
            throw FileIOException(QStringLiteral("保存订单失败：无法打开临时文件 %1").arg(tmpPath));
        }
        out << FILE_VERSION << "\n";
        std::vector<Order*> sorted = all();
        std::reverse(sorted.begin(), sorted.end()); // 按时间升序写回，与 Python 一致
        for (const Order* order : sorted) {
            out << toUtf8(order->toLine()) << "\n";
        }
        out.close();
        if (!out) {
            throw FileIOException(QStringLiteral("保存订单失败：写入中断 %1").arg(tmpPath));
        }
        if (!replaceFile(tmpPath, filePath_)) {
            throw FileIOException(QStringLiteral("保存订单失败：无法替换 %1").arg(filePath_));
        }
    } catch (...) {
        std::error_code ec;
        std::filesystem::remove(tmpPath.toStdWString(), ec);
        throw;
    }
}

void OrderManager::load() {
    orders_.clear();
    seq_ = 0;
    std::ifstream in(filePath_.toStdWString(), std::ios::binary);
    if (!in.is_open()) {
        return; // 首次启动时文件不存在属正常情况
    }
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        lines.push_back(line);
    }
    if (lines.empty()) return;

    size_t start = 0;
    if (lines[0] == FILE_VERSION) {
        start = 1;
    } else {
        logError(QStringLiteral("缺少版本头，按数据行尝试解析：%1").arg(fromUtf8(lines[0])));
    }
    for (size_t i = start; i < lines.size(); ++i) {
        const QString text = fromUtf8(lines[i]);
        if (text.trimmed().isEmpty()) continue;
        try {
            Order order = Order::fromLine(text);
            const QString id = order.orderId();
            if (!id.isEmpty() && !orders_.count(id)) {
                bumpSeq(id);
                orders_[id] = std::make_unique<Order>(std::move(order));
            }
        } catch (const std::exception& e) {
            logError(QStringLiteral("跳过坏行：%1  原因：%2")
                         .arg(text, QString::fromStdString(e.what())));
        }
    }
}

void OrderManager::logError(const QString& message) const {
    std::ofstream out(logPath_.toStdWString(), std::ios::binary | std::ios::app);
    if (out.is_open()) {
        out << "[" << timestampNow().toStdString() << "] " << toUtf8(message) << "\n";
    }
}

void OrderManager::bumpSeq(const QString& orderId) {
    QString digits;
    for (QChar ch : orderId) {
        if (ch.isDigit()) digits.append(ch);
    }
    if (!digits.isEmpty()) {
        bool ok = false;
        const int tail = digits.right(6).toInt(&ok);
        if (ok) seq_ = (std::max)(seq_, tail % 1000);
    }
}

QString OrderManager::generateOrderId() {
    while (true) {
        seq_ = (seq_ + 1) % 1000;
        const QString oid = QStringLiteral("ORD") +
            QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMddHHmmss")) +
            QStringLiteral("%1").arg(seq_, 3, 10, QChar(L'0'));
        if (!orders_.count(oid)) return oid;
    }
}

Order* OrderManager::submit(const Order& order) {
    if (order.isEmpty()) {
        throw FileIOException(QStringLiteral("订单为空，无法提交"));
    }
    std::unique_ptr<Order> copy = order.clone();
    copy->setOrderId(generateOrderId());
    const QString id = copy->orderId();
    orders_[id] = std::move(copy);
    try {
        save();
    } catch (...) {
        orders_.erase(id); // 事务回滚：内存与文件保持一致
        throw;
    }
    return orders_.at(id).get();
}

Order* OrderManager::get(const QString& orderId) {
    auto it = orders_.find(orderId);
    if (it == orders_.end()) {
        throw OrderNotFoundException(QStringLiteral("订单 %1 不存在或已被删除").arg(orderId));
    }
    return it->second.get();
}

void OrderManager::remove(const QString& orderId) {
    auto it = orders_.find(orderId);
    if (it == orders_.end()) {
        throw OrderNotFoundException(QStringLiteral("订单 %1 不存在或已被删除").arg(orderId));
    }
    orders_.erase(it);
    save();
}

Order* OrderManager::updateStatus(const QString& orderId, OrderStatus target) {
    Order* order = get(orderId);
    order->setStatus(target);   // 非法转移抛 InvalidStateException
    save();
    return order;
}

std::vector<Order*> OrderManager::all() const {
    std::vector<Order*> result;
    for (const auto& kv : orders_) result.push_back(kv.second.get());
    std::sort(result.begin(), result.end(), [](const Order* a, const Order* b) {
        return a->createTime() > b->createTime(); // 按时间倒序，与 Python 一致
    });
    return result;
}

std::vector<Order*> OrderManager::queryByDate(const QDate& day) const {
    std::vector<Order*> result;
    for (Order* o : all()) {
        if (o->createTime().date() == day) result.push_back(o);
    }
    return result;
}

std::vector<Order*> OrderManager::queryById(const QString& keyword) const {
    const QString kw = keyword.trimmed();
    if (kw.isEmpty()) return all();
    std::vector<Order*> result;
    for (Order* o : all()) {
        if (o->orderId().contains(kw)) result.push_back(o);
    }
    return result;
}

} // namespace coffee
