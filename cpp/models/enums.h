#pragma once

#include <QString>
#include <stdexcept>

namespace coffee {

// 杯型：中杯为基准价，大杯系数由 Drink 派生类或同步配置决定。
enum class CupSize { Medium, Large };

inline QString cupSizeText(CupSize size) {
    return size == CupSize::Large ? QStringLiteral("大杯") : QStringLiteral("中杯");
}

inline CupSize cupSizeFromText(const QString& text) {
    if (text == QStringLiteral("中杯")) return CupSize::Medium;
    if (text == QStringLiteral("大杯")) return CupSize::Large;
    throw std::invalid_argument(("未知杯型: " + text).toStdString());
}

// 订单状态机的四个状态（见设计文档图 5-1）。
enum class OrderStatus { PendingPayment, Paid, Completed, Cancelled };

inline QString orderStatusText(OrderStatus status) {
    switch (status) {
    case OrderStatus::PendingPayment: return QStringLiteral("待支付");
    case OrderStatus::Paid:           return QStringLiteral("已支付");
    case OrderStatus::Completed:      return QStringLiteral("已完成");
    case OrderStatus::Cancelled:      return QStringLiteral("已取消");
    }
    return QStringLiteral("未知状态");
}

inline OrderStatus orderStatusFromText(const QString& text) {
    if (text == QStringLiteral("待支付")) return OrderStatus::PendingPayment;
    if (text == QStringLiteral("已支付")) return OrderStatus::Paid;
    if (text == QStringLiteral("已完成")) return OrderStatus::Completed;
    if (text == QStringLiteral("已取消")) return OrderStatus::Cancelled;
    throw std::invalid_argument(("未知订单状态: " + text).toStdString());
}

// 优惠策略：单选、不叠加，与展示页保持一致
enum class DiscountStrategy { Normal, Member90, SecondHalf };

inline QString discountStrategyText(DiscountStrategy strategy) {
    switch (strategy) {
    case DiscountStrategy::Normal:     return QStringLiteral("正常价");
    case DiscountStrategy::Member90:   return QStringLiteral("会员价九折");
    case DiscountStrategy::SecondHalf: return QStringLiteral("时段价同品类第二杯半价");
    }
    return QStringLiteral("正常价");
}

inline DiscountStrategy discountStrategyFromText(const QString& text) {
    if (text == QStringLiteral("会员价九折")) return DiscountStrategy::Member90;
    if (text == QStringLiteral("时段价同品类第二杯半价") ||
        text == QStringLiteral("同品类第二杯半价")) return DiscountStrategy::SecondHalf;
    return DiscountStrategy::Normal;
}

} // namespace coffee
