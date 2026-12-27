"""饮品家族：模板方法与多态的核心。

Drink 抽象基类用 calc_price() 模板方法统一实现「(基础价 + 加料总和) × 杯型系数」；
MilkTea / Coffee / Soda 只提供基础价与加料白名单，可覆写 size_coefficient() 扩展杯型规则。
"""
from abc import ABC
from typing import Dict

from .enums import CupSize
from .exceptions import IllegalToppingException

# 每杯最多可选加料数（设计文档：每杯最多 3 种，同一加料不可重复）
MAX_TOPPINGS = 3


class Drink(ABC):
    """饮品抽象基类：提供算价模板方法。

    基类统一实现 calc_price()：先汇总加料，再乘杯型系数；子类只需提供
    base_price 与加料白名单，必要时覆写 size_coefficient() 扩展新杯型规则。
    加料采用组合（字典成员）而非继承，避免子类数量随加料组合爆炸。
    """

    def __init__(self, name: str, base_price: float, size: CupSize = CupSize.MEDIUM):
        self.name: str = name
        self.base_price: float = float(base_price)
        self.size: CupSize = size
        self.toppings: Dict[str, float] = {}
        # 子类在 __init__ 中填充：加料名 -> 加价
        self._allowed_toppings: Dict[str, float] = {}

    # ---- 加料管理（组合） -------------------------------------------------
    @property
    def allowed_toppings(self) -> Dict[str, float]:
        return dict(self._allowed_toppings)

    def add_topping(self, name: str) -> None:
        if name not in self._allowed_toppings:
            raise IllegalToppingException(f"「{self.name}」不支持加料「{name}」")
        if name in self.toppings:
            raise IllegalToppingException(f"加料「{name}」已选择，不可重复添加")
        if len(self.toppings) >= MAX_TOPPINGS:
            raise IllegalToppingException("每杯最多选择 3 种加料，已达上限")
        self.toppings[name] = self._allowed_toppings[name]

    def set_toppings(self, names) -> None:
        """按给定名称列表重置加料（用于从文件还原）。"""
        self.toppings.clear()
        for n in names:
            if n in self._allowed_toppings:
                self.toppings[n] = self._allowed_toppings[n]

    def clear_toppings(self) -> None:
        self.toppings.clear()

    # ---- 模板方法：多态计价接口 ------------------------------------------
    def size_coefficient(self) -> float:
        """杯型系数：中杯 1.0、大杯 1.25；子类可覆写以扩展其他杯型规则。"""
        return 1.25 if self.size is CupSize.LARGE else 1.0

    def calc_price(self) -> float:
        """单杯价格（不含数量）：(基础价 + 加料总和) × 杯型系数。"""
        return round((self.base_price + sum(self.toppings.values())) * self.size_coefficient(), 2)

    def price(self) -> float:
        """对外取价：四舍五入到分。"""
        return round(self.calc_price(), 2)

    # ---- 展示/序列化辅助 --------------------------------------------------
    def toppings_text(self) -> str:
        if not self.toppings:
            return "无"
        return "、".join(self.toppings.keys())

    def spec_text(self) -> str:
        """配置摘要：名称×杯型＋加料。"""
        top = "＋" + "、".join(self.toppings.keys()) if self.toppings else ""
        return f"{self.name}×{self.size.value}{top}"

    def clone(self) -> "Drink":
        """复制当前配置（加入订单时用，避免界面再改动影响已加入项）。"""
        new = create_drink(self.name, self.size)
        new.set_toppings(list(self.toppings.keys()))
        return new


class MilkTea(Drink):
    """奶茶：基础价 12，加料白名单见下；计价由基类模板方法统一完成。"""

    def __init__(self, name: str, size: CupSize = CupSize.MEDIUM):
        super().__init__(name, 12.0, size)
        self._allowed_toppings = {"珍珠": 2.0, "椰果": 2.0, "布丁": 3.0, "奶盖": 3.0}


class Coffee(Drink):
    """咖啡：基础价 15，加料白名单见下；计价由基类模板方法统一完成。"""

    def __init__(self, name: str, size: CupSize = CupSize.MEDIUM):
        super().__init__(name, 15.0, size)
        self._allowed_toppings = {"浓缩": 4.0, "燕麦奶": 3.0}


class Soda(Drink):
    """汽水：基础价 10，加料白名单见下；计价由基类模板方法统一完成。"""

    def __init__(self, name: str, size: CupSize = CupSize.MEDIUM):
        super().__init__(name, 10.0, size)
        self._allowed_toppings = {"柠檬片": 1.0, "薄荷": 1.0}


# ---------------------------------------------------------------------------
# 饮品目录：品类 -> { 饮品名 : 构造类 }
# 同一品类下的饮品共享基础价与可选加料（对应设计文档表 2）。
# ---------------------------------------------------------------------------
CATALOG: Dict[str, Dict[str, type]] = {
    "奶茶": {
        "珍珠奶茶": MilkTea,
        "椰果奶茶": MilkTea,
        "布丁奶茶": MilkTea,
    },
    "咖啡": {
        "美式咖啡": Coffee,
        "拿铁": Coffee,
    },
    "汽水": {
        "可乐": Soda,
        "雪碧": Soda,
    },
}


def categories() -> list:
    return list(CATALOG.keys())


def drinks_of(category: str) -> list:
    return list(CATALOG.get(category, {}).keys())


def create_drink(name: str, size: CupSize = CupSize.MEDIUM) -> Drink:
    """工厂方法：按饮品名构造对应派生类对象。"""
    for cat, mapping in CATALOG.items():
        if name in mapping:
            return mapping[name](name, size)
    raise ValueError(f"未知饮品: {name}")
