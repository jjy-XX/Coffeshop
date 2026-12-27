"""异常类族：统一继承 OrderException（对应 C++ 中的 std::runtime_error），
业务层只负责抛出，界面层统一捕获并转为中文提示。

兼容式结构（1 基类 + 7 子类）：新增 InvalidInputException 作为输入类异常的父类，
原有的 IllegalToppingException / InvalidQuantityException 改继承它但保留类名，
旧代码中的 catch 依然有效；另新增 OutOfStockException 对应库存不足。
"""


class OrderException(Exception):
    """系统所有业务异常的基类，携带中文提示信息。"""

    def __init__(self, message: str = ""):
        super().__init__(message)
        self.message = message

    def __str__(self) -> str:
        return self.message


class InvalidInputException(OrderException):
    """输入非法（R1/R4）：加料非法、数量越界等输入校验失败的统一入口。"""


class IllegalToppingException(InvalidInputException):
    """加料非法：勾选了不支持的加料、重复加料或超过 3 种上限。"""


class InvalidQuantityException(InvalidInputException):
    """数量非法：数量不在 1–99 范围内。"""


class OutOfStockException(OrderException):
    """库存不足（R5）：提交订单时原料余量不足以完成该明细。"""


class FileIOException(OrderException):
    """订单文件读写失败：打开失败、写入失败等。"""


class OrderNotFoundException(OrderException):
    """要查询或删除的订单号不存在。"""


class InvalidStateException(OrderException):
    """订单状态机非法转移（见设计文档图 5-1）。"""
