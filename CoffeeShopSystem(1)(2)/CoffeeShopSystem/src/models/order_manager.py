"""订单管理器：统一管理订单集合、文件持久化、查询与删除。

- 持久化：orders.txt 纯文本，首行版本号，每行一条订单。
  写入采用“临时文件 + 重命名替换”，避免写到一半中断导致历史被截断。
- 读取容错：逐行校验，坏行跳过并记入 error.log，不让整份历史无法打开。
- 提交事务：submit() 先写入内存再落盘；落盘失败则回滚内存，
  绝不留下“订单没生成却少了数据”的中间态。
"""
import os
import tempfile
from datetime import date, datetime
from typing import Dict, List, Optional

from .exceptions import FileIOException, OrderNotFoundException
from .order import Order

FILE_VERSION = "COFFEE_ORDER_FILE_V1"


class OrderManager:
    def __init__(self, data_dir: str):
        self.data_dir = data_dir
        self.file_path = os.path.join(data_dir, "orders.txt")
        self.log_path = os.path.join(data_dir, "error.log")
        self.orders: Dict[str, Order] = {}
        self._seq = 0
        try:
            os.makedirs(data_dir, exist_ok=True)
        except OSError as e:
            raise FileIOException(f"无法创建数据目录 {data_dir}: {e}") from e
        self.load()

    # ------------------------------------------------------------------
    # 持久化：写
    # ------------------------------------------------------------------
    def save(self) -> None:
        """把全部订单写回 orders.txt（临时文件 + 原子替换）。"""
        try:
            fd, tmp_path = tempfile.mkstemp(prefix="orders_", suffix=".tmp",
                                            dir=self.data_dir, text=True)
            with os.fdopen(fd, "w", encoding="utf-8") as f:
                f.write(FILE_VERSION + "\n")
                for order in sorted(self.orders.values(),
                                    key=lambda o: o.create_time):
                    f.write(order.to_line() + "\n")
            os.replace(tmp_path, self.file_path)
        except OSError as e:
            # 清理可能残留的临时文件
            try:
                if 'tmp_path' in locals() and os.path.exists(tmp_path):
                    os.remove(tmp_path)
            except OSError:
                pass
            raise FileIOException(f"保存订单失败：{self.file_path} ({e})") from e

    # ------------------------------------------------------------------
    # 持久化：读（容错）
    # ------------------------------------------------------------------
    def load(self) -> None:
        self.orders.clear()
        if not os.path.exists(self.file_path):
            return
        try:
            with open(self.file_path, "r", encoding="utf-8") as f:
                lines = f.readlines()
        except OSError as e:
            raise FileIOException(f"读取订单文件失败：{self.file_path} ({e})") from e

        if not lines:
            return
        # 首行版本号校验
        first = lines[0].strip()
        start = 0
        if first != FILE_VERSION:
            self._log_error(f"缺少版本头，按数据行尝试解析：{first!r}")
            start = 0  # 整文件都当数据行尝试
        else:
            start = 1

        for raw in lines[start:]:
            line = raw.rstrip("\n")
            if not line.strip():
                continue
            try:
                order = Order.from_line(line)
            except (ValueError, IndexError, KeyError) as e:
                self._log_error(f"跳过坏行：{line!r}  原因：{e}")
                continue
            if order.order_id and order.order_id not in self.orders:
                self.orders[order.order_id] = order
                self._bump_seq(order.order_id)

    def _log_error(self, message: str) -> None:
        try:
            with open(self.log_path, "a", encoding="utf-8") as f:
                f.write(f"[{datetime.now().isoformat(timespec='seconds')}] {message}\n")
        except OSError:
            pass

    # ------------------------------------------------------------------
    # 订单号生成
    # ------------------------------------------------------------------
    def _bump_seq(self, order_id: str) -> None:
        # 从已有订单号推断序号，避免重启后重复
        digits = "".join(ch for ch in order_id if ch.isdigit())
        if digits:
            try:
                self._seq = max(self._seq, int(digits[-6:]) % 1000)
            except ValueError:
                pass

    def generate_order_id(self) -> str:
        while True:
            self._seq = (self._seq + 1) % 1000
            oid = "ORD" + datetime.now().strftime("%Y%m%d%H%M%S") + f"{self._seq:03d}"
            if oid not in self.orders:
                return oid

    # ------------------------------------------------------------------
    # 业务操作
    # ------------------------------------------------------------------
    def submit(self, order: Order) -> Order:
        """提交订单：生成订单号 → 入内存 → 落盘；落盘失败则回滚。"""
        if order.is_empty():
            raise FileIOException("订单为空，无法提交")
        order.order_id = self.generate_order_id()
        self.orders[order.order_id] = order
        try:
            self.save()
        except FileIOException:
            # 回滚：移除刚加入的内存订单，保持内存与文件一致
            self.orders.pop(order.order_id, None)
            raise
        return order

    def get(self, order_id: str) -> Order:
        if order_id not in self.orders:
            raise OrderNotFoundException(f"订单 {order_id} 不存在或已被删除")
        return self.orders[order_id]

    def remove(self, order_id: str) -> None:
        if order_id not in self.orders:
            raise OrderNotFoundException(f"订单 {order_id} 不存在或已被删除")
        del self.orders[order_id]
        self.save()

    def update_status(self, order_id: str, target) -> Order:
        order = self.get(order_id)
        order.set_status(target)  # 非法转移会抛 InvalidStateException
        self.save()
        return order

    # ------------------------------------------------------------------
    # 查询
    # ------------------------------------------------------------------
    def all(self) -> List[Order]:
        return sorted(self.orders.values(),
                      key=lambda o: o.create_time, reverse=True)

    def query_by_date(self, day: date) -> List[Order]:
        return [o for o in self.all() if o.create_time.date() == day]

    def query_by_id(self, keyword: str) -> List[Order]:
        kw = keyword.strip()
        if not kw:
            return self.all()
        return [o for o in self.all() if kw in o.order_id]

    def count(self) -> int:
        return len(self.orders)
