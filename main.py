"""程序入口：创建 QApplication 与主窗口，进入 Qt 事件循环。

业务逻辑全部在类中，main() 只负责装配与启动（对应设计文档要求：
不把所有逻辑堆在 main 里）。
"""
import os
import sys

from PySide6.QtGui import QFont
from PySide6.QtWidgets import QApplication

from src.models.order_manager import OrderManager
from src.ui.main_window import MainWindow
from src.ui.styles import QSS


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

    win = MainWindow(manager)
    win.show()
    return app.exec()


if __name__ == "__main__":
    sys.exit(main())
