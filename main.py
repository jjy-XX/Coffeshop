"""程序入口：创建 QApplication 与主窗口，进入 Qt 事件循环。

业务逻辑全部在类中，main() 只负责装配与启动（对应设计文档要求：
不把所有逻辑堆在 main 里）。
启动时会读取「一键同步到 bat」写入的状态文件，把 HTML 中修改后的
定价规则、库存与订单信息应用到桌面程序。
"""
import json
import os
import sys

from PySide6.QtCore import QTimer
from PySide6.QtGui import QFont
from PySide6.QtWidgets import QApplication

from src.models import drink as drink_mod
from src.models.enums import CupSize
from src.models.order_manager import OrderManager
from src.ui.main_window import MainWindow
from src.ui.styles import QSS

SYNC_STATE_FILE = "bat_sync_info.json"


def load_sync_state(data_dir: str) -> dict:
    """读取本地同步服务写入的状态文件。"""
    try:
        with open(os.path.join(data_dir, SYNC_STATE_FILE), encoding="utf-8") as f:
            state = json.load(f)
        return state if isinstance(state, dict) else {}
    except (OSError, ValueError):
        return {}


def apply_synced_config(config: dict, inventory: dict, data_dir: str) -> None:
    """把页面同步的定价规则与库存应用到桌面程序。"""
    if not isinstance(config, dict):
        return
    categories = config.get("categories") or []
    drinks = config.get("drinks") or []
    if not categories:
        return

    sizes = {str(s.get("name", "")): float(s.get("coefficient", 1))
             for s in (config.get("sizes") or [])}
    if sizes:
        drink_mod.Drink.size_coefficient = lambda self: sizes.get(self.size.value, 1.0)

    catalog = {}
    for cat in categories:
        name = str(cat.get("name", "")).strip()
        if not name:
            continue
        base = float(cat.get("basePrice", 0))
        toppings = {str(t.get("name", "")): float(t.get("price", 0))
                    for t in (cat.get("toppings") or [])}

        def make_class(base_price, allowed):
            class SyncedDrink(drink_mod.Drink):
                def __init__(self, drink_name, size=CupSize.MEDIUM):
                    super().__init__(drink_name, base_price, size)
                    self._allowed_toppings = dict(allowed)
            return SyncedDrink

        cls = make_class(base, toppings)
        catalog[name] = {
            str(d.get("name", "")): cls
            for d in drinks if d.get("categoryId") == cat.get("id")
        }
    drink_mod.CATALOG = catalog

    if isinstance(inventory, dict) and inventory:
        try:
            os.makedirs(data_dir, exist_ok=True)
            lines = ["INVENTORY_FILE_V1"] + [
                f"{k}|{v}" for k, v in inventory.items()
            ]
            with open(os.path.join(data_dir, "inventory.txt"), "w", encoding="utf-8") as f:
                f.write("\n".join(lines) + "\n")
        except OSError:
            pass


def _order_notice(mode: str, table: str, pay: str, note: str, strategy: str,
                  saving: str, total: str, stamp: str = "") -> str:
    """把订单方式、支付与优惠信息拼成状态栏提示。"""
    if not any((mode, table, pay, note, strategy, saving, total)):
        return ""
    parts = ["订单信息已同步"]
    if mode:
        parts.append(f"就餐方式：{mode}")
    if table:
        parts.append(f"桌号：{table}")
    if pay:
        parts.append(f"支付：{pay}")
    if note:
        parts.append(f"备注：{note}")
    if strategy:
        parts.append(f"优惠策略：{strategy}")
    if saving:
        parts.append(f"已减：¥{saving}")
    if total:
        parts.append(f"合计：¥{total}")
    if stamp:
        parts.append(f"同步时间：{stamp}")
    return " · ".join(parts)


def synced_notice(state: dict) -> str:
    """根据同步状态生成订单信息提示。"""
    return _order_notice(
        str(state.get("mode", "")).strip(),
        str(state.get("table", "")).strip(),
        str(state.get("pay", "")).strip(),
        str(state.get("note", "")).strip(),
        str(state.get("strategy", "")).strip(),
        str(state.get("saving", "")).strip(),
        str(state.get("total", "")).strip(),
        str(state.get("time", "")).strip(),
    )


def startup_notice() -> str:
    """读取启动脚本同步过来的订单与优惠信息环境变量。"""
    return _order_notice(
        os.environ.get("ORDER_MODE", "").strip(),
        os.environ.get("ORDER_TABLE", "").strip(),
        os.environ.get("ORDER_PAY", "").strip(),
        os.environ.get("ORDER_NOTE", "").strip(),
        os.environ.get("ORDER_STRATEGY", "").strip(),
        os.environ.get("ORDER_SAVING", "").strip(),
        os.environ.get("ORDER_TOTAL", "").strip(),
    )


def main() -> int:
    app = QApplication(sys.argv)
    app.setApplicationName("咖啡店点单与订单管理系统")
    app.setFont(QFont("Microsoft YaHei", 10))
    app.setStyleSheet(QSS)

    # 数据目录位于项目根下的 data/，持久化文件 orders.txt / error.log 在此生成
    base_dir = os.path.dirname(os.path.abspath(__file__))
    data_dir = os.path.join(base_dir, "data")

    try:
        manager = OrderManager(data_dir)
    except Exception as e:   # noqa: BLE001 - 启动期兜底，给出中文提示后退出
        from PySide6.QtWidgets import QMessageBox
        QMessageBox.critical(None, "初始化失败", f"无法初始化订单数据：\n{e}")
        return 1

    first_state = load_sync_state(data_dir)
    if first_state.get("config"):
        apply_synced_config(first_state["config"], first_state.get("inventory"), data_dir)

    win = MainWindow(manager)
    last_stamp = {"time": first_state.get("time", ""), "notice": ""}

    def refresh_state():
        state = load_sync_state(data_dir)
        stamp = state.get("time", "")
        if stamp and stamp != last_stamp["time"]:
            last_stamp["time"] = stamp
            if state.get("config"):
                apply_synced_config(state["config"], state.get("inventory"), data_dir)
                win.list_category.blockSignals(True)
                win.list_category.clear()
                win.list_category.addItems(drink_mod.categories())
                win.list_category.blockSignals(False)
                if win.list_category.count():
                    win.list_category.setCurrentRow(0)
        notice = synced_notice(state) or startup_notice()
        if notice and notice != last_stamp["notice"]:
            last_stamp["notice"] = notice
            print(notice, flush=True)
            win.statusBar().showMessage(notice)

    refresh_state()
    poller = QTimer(win)
    poller.timeout.connect(refresh_state)
    poller.start(1500)
    win.show()
    return app.exec()


if __name__ == "__main__":
    sys.exit(main())
