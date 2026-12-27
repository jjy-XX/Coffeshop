"""系统用到的枚举：杯型与订单状态。"""
from enum import Enum


class CupSize(Enum):
    """杯型。中杯为基准价，大杯规则由各饮品种类自己决定。"""
    MEDIUM = "中杯"
    LARGE = "大杯"

    @classmethod
    def from_text(cls, text: str) -> "CupSize":
        for member in cls:
            if member.value == text:
                return member
        raise ValueError(f"未知杯型: {text}")


class OrderStatus(Enum):
    """订单状态机的四个状态（见设计文档图 5-1）。"""
    PENDING_PAYMENT = "待支付"
    PAID = "已支付"
    COMPLETED = "已完成"
    CANCELLED = "已取消"

    @classmethod
    def from_text(cls, text: str) -> "OrderStatus":
        for member in cls:
            if member.value == text:
                return member
        raise ValueError(f"未知订单状态: {text}")
