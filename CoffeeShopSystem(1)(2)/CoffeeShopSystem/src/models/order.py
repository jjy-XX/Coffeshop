"""订单：聚合若干饮品明细，计算总额，并维护订单状态机。"""
from datetime import datetime
from typing import List

from .drink import Drink, create_drink
from .enums import CupSize, OrderStatus
from .exceptions import InvalidQuantityException, InvalidStateException


class OrderItem:
    """一条订单明细：一杯（一种配置的）饮品 × 数量。

    用组合持有 Drink 对象；界面层通过基类指针调用 calc_price()，
    不关心它究竟是奶茶、咖啡还是汽水（多态调用点之一）。
    """

    def __init__(self, drink: Drink, quantity: int):
        if not isinstance(quantity, int) or not 1 <= quantity <= 99:
            raise InvalidQuantityException("数量须为 1-99 的整数")
        self.drink: Drink = drink
        self.quantity: int = quantity

    def unit_price(self) -> float:
        return self.drink.price()

    def line_total(self) -> float:
        return round(self.drink.price() * self.quantity, 2)

    def to_str(self) -> str:
        """序列化一条明细：名称×杯型×数量×加料(逗号分隔，无则 -)"""
        toppings = ",".join(self.drink.toppings.keys()) if self.drink.toppings else "-"
        return f"{self.drink.name}×{self.drink.size.value}×{self.quantity}×{toppings}"

    @staticmethod
    def from_str(text: str) -> "OrderItem":
        parts = text.split("×")
        if len(parts) != 4:
            raise ValueError(f"明细字段数错误: {text}")
        name, size_text, qty_text, toppings_text = parts
        size = CupSize.from_text(size_text)
        qty = int(qty_text)
        drink = create_drink(name, size)
        if toppings_text and toppings_text != "-":
            drink.set_toppings([t for t in toppings_text.split(",") if t])
        return OrderItem(drink, qty)


class Order:
    """一笔订单。"""

    # 状态机合法转移（设计文档图 5-1）：
    # 待支付 -> 已支付 / 已取消；已支付 -> 已完成 / 已取消；其余为终止态。
    _TRANSITIONS = {
        OrderStatus.PENDING_PAYMENT: {OrderStatus.PAID, OrderStatus.CANCELLED},
        OrderStatus.PAID: {OrderStatus.COMPLETED, OrderStatus.CANCELLED},
        OrderStatus.COMPLETED: set(),
        OrderStatus.CANCELLED: set(),
    }

    def __init__(self, order_id: str = None, create_time: datetime = None):
        self.order_id: str = order_id or ""
        self.create_time: datetime = create_time or datetime.now()
        self.items: List[OrderItem] = []
        self.status: OrderStatus = OrderStatus.PENDING_PAYMENT

    # ---- 明细管理 ---------------------------------------------------------
    def add_item(self, drink: Drink, quantity: int) -> None:
        self.items.append(OrderItem(drink, quantity))

    def remove_item(self, index: int) -> None:
        if index < 0 or index >= len(self.items):
            raise IndexError("明细序号越界")
        self.items.pop(index)

    def clear_items(self) -> None:
        self.items.clear()

    def is_empty(self) -> bool:
        return len(self.items) == 0

    def item_count(self) -> int:
        return len(self.items)

    def total(self) -> float:
        """整单金额：遍历明细，通过基类引用调用多态 calc_price()。"""
        return round(sum(item.line_total() for item in self.items), 2)

    # ---- 状态机 -----------------------------------------------------------
    def can_transit_to(self, target: OrderStatus) -> bool:
        return target in self._TRANSITIONS.get(self.status, set())

    def set_status(self, target: OrderStatus) -> None:
        if not self.can_transit_to(target):
            raise InvalidStateException(
                f"订单 {self.order_id} 当前状态为「{self.status.value}」，"
                f"不能变更为「{target.value}」"
            )
        self.status = target

    # ---- 展示 -------------------------------------------------------------
    def summary(self) -> str:
        if not self.items:
            return "（空订单）"
        parts = [f"{it.drink.spec_text()}×{it.quantity}" for it in self.items]
        return "；".join(parts)

    def detail_text(self) -> str:
        lines = [f"订单号：{self.order_id}",
                 f"下单时间：{self.create_time.strftime('%Y-%m-%d %H:%M:%S')}",
                 f"状态：{self.status.value}",
                 "-" * 30]
        for i, it in enumerate(self.items, 1):
            lines.append(f"{i}. {it.drink.spec_text()}  数量 {it.quantity}  "
                         f"单价 {it.unit_price():.2f}  小计 {it.line_total():.2f}")
        lines.append("-" * 30)
        lines.append(f"合计：{self.total():.2f} 元")
        return "\n".join(lines)

    # ---- 持久化序列化 -----------------------------------------------------
    def to_line(self) -> str:
        """一行一条订单：订单号|时间|状态|总金额|明细1;明细2..."""
        items = ";".join(it.to_str() for it in self.items)
        return "|".join([
            self.order_id,
            self.create_time.isoformat(timespec="seconds"),
            self.status.value,
            f"{self.total():.2f}",
            items,
        ])

    @staticmethod
    def from_line(line: str) -> "Order":
        fields = line.split("|")
        if len(fields) != 5:
            raise ValueError(f"订单字段数错误(应为5): {line}")
        order_id, time_text, status_text, _total, items_text = fields
        create_time = datetime.fromisoformat(time_text)
        order = Order(order_id, create_time)
        order.status = OrderStatus.from_text(status_text)
        if items_text:
            for chunk in items_text.split(";"):
                if chunk.strip():
                    order.items.append(OrderItem.from_str(chunk))
        return order
