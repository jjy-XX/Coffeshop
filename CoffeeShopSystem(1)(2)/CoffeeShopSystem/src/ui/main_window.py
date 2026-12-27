"""主窗口：三栏点单页 + 历史订单查询页 + 菜单栏。

界面层只负责显示与收集输入；业务校验/计价/持久化全部交给模型层，
界面通过统一的 try/except 捕获异常并转为中文提示，程序不会退出。
"""
from datetime import date

from PySide6.QtCore import Qt, QDate
from PySide6.QtGui import QAction, QFont
from PySide6.QtWidgets import (
    QAbstractItemView, QButtonGroup, QCheckBox, QDateEdit, QGroupBox,
    QHBoxLayout, QHeaderView, QLabel, QLineEdit, QListWidget, QMainWindow,
    QMenuBar, QMessageBox, QPlainTextEdit, QPushButton, QRadioButton,
    QSizePolicy, QSpinBox, QTabWidget, QTableWidget, QTableWidgetItem,
    QVBoxLayout, QWidget,
)

from src.models.drink import categories, create_drink, drinks_of
from src.models.enums import CupSize, OrderStatus
from src.models.order import Order
from src.models.exceptions import (
    FileIOException, IllegalToppingException, InvalidStateException,
    OrderNotFoundException,
)


class MainWindow(QMainWindow):
    def __init__(self, manager):
        super().__init__()
        self.manager = manager
        self.cart = Order()            # 当前正在点单、尚未提交的订单
        self.topping_checks = []       # 当前动态生成的加料复选框

        self.setWindowTitle("咖啡店点单与订单管理系统")
        self.resize(1260, 800)

        self._build_menu()
        self._build_central()

        # 初始化选中第一项
        if self.list_category.count():
            self.list_category.setCurrentRow(0)
        self._refresh_price()
        self._refresh_cart_table()
        self._refresh_history()
        self.statusBar().showMessage("就绪：选品类 → 选饮品 → 配规格 → 加入订单 → 生成订单")

    # ================================================================
    # 菜单栏
    # ================================================================
    def _build_menu(self) -> None:
        bar: QMenuBar = self.menuBar()

        m_file = bar.addMenu("文件(&F)")
        act_quit = QAction("退出(&Q)", self)
        act_quit.setShortcut("Ctrl+Q")
        act_quit.triggered.connect(self.close)
        m_file.addAction(act_quit)

        m_op = bar.addMenu("操作(&O)")
        act_clear = QAction("清空当前点单(&C)", self)
        act_clear.triggered.connect(self._clear_cart)
        m_op.addAction(act_clear)
        act_submit = QAction("提交订单(&S)", self)
        act_submit.setShortcut("Ctrl+S")
        act_submit.triggered.connect(self._submit_order)
        m_op.addAction(act_submit)

        m_help = bar.addMenu("帮助(&H)")
        act_about = QAction("关于(&A)", self)
        act_about.triggered.connect(self._about)
        m_help.addAction(act_about)

    def _about(self) -> None:
        QMessageBox.about(
            self, "关于本系统",
            "<h3>咖啡店点单与订单管理系统</h3>"
            "<p>基于 Qt 6 (PySide6) 的课程设计项目。</p>"
            "<p>核心特性：面向对象建模（6 个核心类 + 异常类族）、"
            "继承与多态（Drink 家族 calc_price）、文件流持久化、"
            "异常处理、订单状态机、图形用户界面。</p>"
        )

    # ================================================================
    # 中心部件：两个页签
    # ================================================================
    def _build_central(self) -> None:
        tabs = QTabWidget()
        tabs.addTab(self._build_order_tab(), "点单")
        tabs.addTab(self._build_history_tab(), "历史订单")
        self.setCentralWidget(tabs)
        self.tabs = tabs

    # ----------------------------------------------------------------
    # 页签一：点单（三栏）
    # ----------------------------------------------------------------
    def _build_order_tab(self) -> QWidget:
        page = QWidget()
        root = QVBoxLayout(page)
        root.setContentsMargins(12, 12, 12, 12)
        root.setSpacing(10)

        # 顶部品牌横幅
        brand = QLabel("☕  咖啡店点单与订单管理系统")
        brand.setObjectName("BrandLabel")
        brand.setAlignment(Qt.AlignVCenter)
        root.addWidget(brand)
        sub = QLabel("Coffee Shop Ordering System  ·  实时计价  ·  本地持久化  ·  历史可查")
        sub.setObjectName("BrandSubLabel")
        root.addWidget(sub)

        # 三栏：品类 / 饮品 / 配置
        columns = QHBoxLayout()
        columns.setSpacing(12)
        columns.addWidget(self._build_category_panel(), 2)
        columns.addWidget(self._build_drink_panel(), 3)
        columns.addWidget(self._build_config_panel(), 4)
        root.addLayout(columns, 3)

        # 当前订单
        root.addWidget(self._build_cart_panel(), 2)
        return page

    def _build_category_panel(self) -> QGroupBox:
        box = QGroupBox("1. 选择品类")
        lay = QVBoxLayout(box)
        self.list_category = QListWidget()
        self.list_category.addItems(categories())
        self.list_category.currentItemChanged.connect(self._on_category_changed)
        lay.addWidget(self.list_category)
        return box

    def _build_drink_panel(self) -> QGroupBox:
        box = QGroupBox("2. 选择饮品")
        lay = QVBoxLayout(box)
        self.list_drink = QListWidget()
        self.list_drink.currentItemChanged.connect(self._on_drink_changed)
        lay.addWidget(self.list_drink)
        return box

    def _build_config_panel(self) -> QGroupBox:
        box = QGroupBox("3. 配置规格与加料")
        lay = QVBoxLayout(box)
        lay.setSpacing(10)

        # 杯型
        size_row = QHBoxLayout()
        size_row.addWidget(QLabel("杯型："))
        self.rb_medium = QRadioButton("中杯")
        self.rb_large = QRadioButton("大杯")
        self.rb_medium.setChecked(True)
        self.bg_size = QButtonGroup(self)
        self.bg_size.addButton(self.rb_medium)
        self.bg_size.addButton(self.rb_large)
        self.rb_medium.toggled.connect(self._refresh_price)
        self.rb_large.toggled.connect(self._refresh_price)
        size_row.addWidget(self.rb_medium)
        size_row.addWidget(self.rb_large)
        size_row.addStretch(1)
        lay.addLayout(size_row)

        # 加料
        lay.addWidget(QLabel("加料（每杯最多 3 种，不可重复）："))
        self.toppings_container = QWidget()
        self.toppings_lay = QVBoxLayout(self.toppings_container)
        self.toppings_lay.setContentsMargins(0, 0, 0, 0)
        self.toppings_lay.setSpacing(6)
        lay.addWidget(self.toppings_container)
        lay.addStretch(1)

        # 数量 + 实时单价
        qty_row = QHBoxLayout()
        qty_row.addWidget(QLabel("数量："))
        self.spin_qty = QSpinBox()
        self.spin_qty.setRange(1, 99)
        self.spin_qty.setValue(1)
        self.spin_qty.valueChanged.connect(self._refresh_price)
        qty_row.addWidget(self.spin_qty)
        qty_row.addStretch(1)
        lay.addLayout(qty_row)

        self.lbl_price = QLabel("实时单价：¥ --")
        self.lbl_price.setObjectName("PriceLabel")
        self.lbl_price.setAlignment(Qt.AlignCenter)
        lay.addWidget(self.lbl_price)

        self.lbl_hint = QLabel("切换杯型 / 勾选加料，单价立即刷新（与结账同源）")
        self.lbl_hint.setObjectName("HintLabel")
        self.lbl_hint.setAlignment(Qt.AlignCenter)
        lay.addWidget(self.lbl_hint)

        self.btn_add = QPushButton("＋  加入订单")
        self.btn_add.setObjectName("PrimaryButton")
        self.btn_add.clicked.connect(self._add_to_cart)
        lay.addWidget(self.btn_add)
        return box

    def _build_cart_panel(self) -> QGroupBox:
        box = QGroupBox("当前订单")
        lay = QVBoxLayout(box)

        self.table_cart = QTableWidget(0, 6)
        self.table_cart.setHorizontalHeaderLabels(["饮品", "杯型", "加料", "数量", "单价", "小计"])
        self.table_cart.horizontalHeader().setSectionResizeMode(QHeaderView.Stretch)
        self.table_cart.setEditTriggers(QAbstractItemView.NoEditTriggers)
        self.table_cart.setSelectionBehavior(QAbstractItemView.SelectRows)
        self.table_cart.setAlternatingRowColors(True)
        lay.addWidget(self.table_cart)

        bottom = QHBoxLayout()
        self.btn_remove = QPushButton("移除选中")
        self.btn_remove.setObjectName("GhostButton")
        self.btn_remove.clicked.connect(self._remove_cart_item)
        self.btn_clear = QPushButton("清空")
        self.btn_clear.setObjectName("GhostButton")
        self.btn_clear.clicked.connect(self._clear_cart)
        bottom.addWidget(self.btn_remove)
        bottom.addWidget(self.btn_clear)
        bottom.addStretch(1)

        self.lbl_total = QLabel("预估合计：¥ 0.00")
        self.lbl_total.setObjectName("TotalLabel")
        bottom.addWidget(self.lbl_total)
        bottom.addSpacing(12)

        self.btn_submit = QPushButton("生成订单（提交）")
        self.btn_submit.setObjectName("PrimaryButton")
        self.btn_submit.clicked.connect(self._submit_order)
        bottom.addWidget(self.btn_submit)
        lay.addLayout(bottom)
        return box

    # ----------------------------------------------------------------
    # 页签二：历史订单
    # ----------------------------------------------------------------
    def _build_history_tab(self) -> QWidget:
        page = QWidget()
        lay = QVBoxLayout(page)
        lay.setContentsMargins(12, 12, 12, 12)
        lay.setSpacing(10)

        # 筛选行
        flt = QHBoxLayout()
        flt.addWidget(QLabel("日期："))
        self.date_edit = QDateEdit()
        self.date_edit.setCalendarPopup(True)
        self.date_edit.setDate(QDate.currentDate())
        self.date_edit.setDisplayFormat("yyyy-MM-dd")
        flt.addWidget(self.date_edit)
        self.btn_by_date = QPushButton("按日期查询")
        self.btn_by_date.clicked.connect(self._query_by_date)
        flt.addWidget(self.btn_by_date)
        flt.addSpacing(16)
        flt.addWidget(QLabel("订单号："))
        self.edit_id = QLineEdit()
        self.edit_id.setPlaceholderText("输入订单号关键字…")
        self.edit_id.returnPressed.connect(self._query_by_id)
        flt.addWidget(self.edit_id, 1)
        self.btn_by_id = QPushButton("按订单号查询")
        self.btn_by_id.clicked.connect(self._query_by_id)
        flt.addWidget(self.btn_by_id)
        self.btn_all = QPushButton("显示全部")
        self.btn_all.setObjectName("GhostButton")
        self.btn_all.clicked.connect(lambda: self._refresh_history(self.manager.all()))
        flt.addWidget(self.btn_all)
        lay.addLayout(flt)

        # 表格
        self.table_history = QTableWidget(0, 5)
        self.table_history.setHorizontalHeaderLabels(
            ["订单号", "下单时间", "状态", "明细摘要", "金额(元)"])
        hdr = self.table_history.horizontalHeader()
        hdr.setSectionResizeMode(0, QHeaderView.ResizeToContents)
        hdr.setSectionResizeMode(1, QHeaderView.ResizeToContents)
        hdr.setSectionResizeMode(2, QHeaderView.ResizeToContents)
        hdr.setSectionResizeMode(3, QHeaderView.Stretch)
        hdr.setSectionResizeMode(4, QHeaderView.ResizeToContents)
        self.table_history.setEditTriggers(QAbstractItemView.NoEditTriggers)
        self.table_history.setSelectionBehavior(QAbstractItemView.SelectRows)
        self.table_history.setSelectionMode(QAbstractItemView.SingleSelection)
        self.table_history.setAlternatingRowColors(True)
        self.table_history.itemSelectionChanged.connect(self._on_history_select)
        lay.addWidget(self.table_history, 2)

        # 明细 + 操作
        detail_box = QGroupBox("订单明细")
        dlay = QVBoxLayout(detail_box)
        self.txt_detail = QPlainTextEdit()
        self.txt_detail.setReadOnly(True)
        self.txt_detail.setFont(QFont("Consolas", 10))
        dlay.addWidget(self.txt_detail)

        op_row = QHBoxLayout()
        self.btn_pay = QPushButton("支付")
        self.btn_complete = QPushButton("完成")
        self.btn_cancel = QPushButton("取消")
        self.btn_pay.clicked.connect(lambda: self._transition_selected(OrderStatus.PAID))
        self.btn_complete.clicked.connect(lambda: self._transition_selected(OrderStatus.COMPLETED))
        self.btn_cancel.clicked.connect(lambda: self._transition_selected(OrderStatus.CANCELLED))
        op_row.addWidget(self.btn_pay)
        op_row.addWidget(self.btn_complete)
        op_row.addWidget(self.btn_cancel)
        op_row.addStretch(1)
        self.btn_remove_order = QPushButton("清空该订单")
        self.btn_remove_order.setObjectName("DangerButton")
        self.btn_remove_order.clicked.connect(self._remove_selected_order)
        op_row.addWidget(self.btn_remove_order)
        dlay.addLayout(op_row)
        lay.addWidget(detail_box, 1)
        return page

    # ================================================================
    # 点单页：联动逻辑
    # ================================================================
    def _on_category_changed(self, current, _previous) -> None:
        if current is None:
            return
        cat = current.text()
        self.list_drink.blockSignals(True)
        self.list_drink.clear()
        self.list_drink.addItems(drinks_of(cat))
        self.list_drink.blockSignals(False)
        if self.list_drink.count():
            self.list_drink.setCurrentRow(0)
        else:
            self._rebuild_toppings([])

    def _on_drink_changed(self, current, _previous) -> None:
        if current is None:
            self._rebuild_toppings([])
            self._refresh_price()
            return
        name = current.text()
        try:
            sample = create_drink(name)
            toppings = list(sample.allowed_toppings.keys())
        except ValueError:
            toppings = []
        # 重置杯型与数量
        self.rb_medium.setChecked(True)
        self.spin_qty.setValue(1)
        self._rebuild_toppings(toppings)
        self._refresh_price()

    def _rebuild_toppings(self, names) -> None:
        while self.toppings_lay.count():
            item = self.toppings_lay.takeAt(0)
            w = item.widget()
            if w:
                w.deleteLater()
        self.topping_checks.clear()
        if not names:
            tip = QLabel("（先选择饮品）")
            tip.setObjectName("HintLabel")
            self.toppings_lay.addWidget(tip)
            return
        for n in names:
            cb = QCheckBox(f"{n}  +¥{self._topping_price(n)}")
            cb.setProperty("topping_name", n)
            cb.toggled.connect(self._on_topping_toggled)
            self.toppings_lay.addWidget(cb)
            self.topping_checks.append(cb)

    def _topping_price(self, name: str) -> str:
        try:
            d = create_drink(self._selected_drink_name() or "")
            return f"{d.allowed_toppings.get(name, 0):.0f}"
        except ValueError:
            return "0"

    def _on_topping_toggled(self, checked: bool) -> None:
        if checked:
            checked_count = sum(1 for cb in self.topping_checks if cb.isChecked())
            if checked_count > 3:
                sender = self.sender()
                sender.blockSignals(True)
                sender.setChecked(False)
                sender.blockSignals(False)
                QMessageBox.warning(self, "加料超出上限",
                                    "每杯最多选择 3 种加料，已达上限。")
                return
        self._refresh_price()

    def _selected_drink_name(self) -> str:
        item = self.list_drink.currentItem()
        return item.text() if item else ""

    def _build_current_drink(self):
        """按当前界面选择构造一个临时 Drink 对象（多态取价）。"""
        name = self._selected_drink_name()
        if not name:
            return None
        size = CupSize.LARGE if self.rb_large.isChecked() else CupSize.MEDIUM
        try:
            drink = create_drink(name, size)
        except ValueError:
            return None
        for cb in self.topping_checks:
            if cb.isChecked():
                tname = cb.property("topping_name") or cb.text().split(" ")[0]
                try:
                    drink.add_topping(tname)
                except IllegalToppingException as e:
                    QMessageBox.warning(self, "加料错误", str(e))
                    return None
        return drink

    def _refresh_price(self) -> None:
        drink = self._build_current_drink()
        if drink is not None:
            unit = drink.price()
            self.lbl_price.setText(f"实时单价：¥ {unit:.2f}")
            extra = round(unit * self.spin_qty.value(), 2)
        else:
            self.lbl_price.setText("实时单价：¥ --")
            extra = 0.0
        total = round(self.cart.total() + extra, 2)
        self.lbl_total.setText(f"预估合计：¥ {total:.2f}")

    # ---------------------------------------------------------------
    # 购物车操作
    # ---------------------------------------------------------------
    def _add_to_cart(self) -> None:
        drink = self._build_current_drink()
        if drink is None:
            QMessageBox.information(self, "提示", "请先选择饮品。")
            return
        try:
            qty = self.spin_qty.value()
            self.cart.add_item(drink.clone(), qty)
        except Exception as e:   # noqa: BLE001 - 统一兜底，界面不退出
            QMessageBox.warning(self, "加入失败", str(e))
            return
        # 重置配置以便连续点单：保留饮品，杯型回中杯、清加料、数量归 1
        self.rb_medium.setChecked(True)
        for cb in self.topping_checks:
            cb.setChecked(False)
        self.spin_qty.setValue(1)
        self._refresh_cart_table()
        self._refresh_price()
        self.statusBar().showMessage(f"已加入：{drink.spec_text()} × {qty}")

    def _remove_cart_item(self) -> None:
        row = self.table_cart.currentRow()
        if row < 0:
            QMessageBox.information(self, "提示", "请先选中要移除的明细行。")
            return
        try:
            self.cart.remove_item(row)
        except IndexError as e:
            QMessageBox.warning(self, "移除失败", str(e))
            return
        self._refresh_cart_table()
        self._refresh_price()

    def _clear_cart(self) -> None:
        if self.cart.is_empty():
            return
        self.cart.clear_items()
        self._refresh_cart_table()
        self._refresh_price()
        self.statusBar().showMessage("已清空当前点单")

    def _refresh_cart_table(self) -> None:
        self.table_cart.setRowCount(0)
        for it in self.cart.items:
            r = self.table_cart.rowCount()
            self.table_cart.insertRow(r)
            self.table_cart.setItem(r, 0, QTableWidgetItem(it.drink.name))
            self.table_cart.setItem(r, 1, QTableWidgetItem(it.drink.size.value))
            self.table_cart.setItem(r, 2, QTableWidgetItem(it.drink.toppings_text()))
            self.table_cart.setItem(r, 3, QTableWidgetItem(str(it.quantity)))
            self.table_cart.setItem(r, 4, QTableWidgetItem(f"{it.unit_price():.2f}"))
            self.table_cart.setItem(r, 5, QTableWidgetItem(f"{it.line_total():.2f}"))

    def _submit_order(self) -> None:
        if self.cart.is_empty():
            QMessageBox.information(self, "提示", "当前订单为空，请先加入饮品。")
            return
        try:
            submitted = self.manager.submit(self.cart)
        except FileIOException as e:
            # 落盘失败：数据仍留在内存（cart 未清空），可重试
            QMessageBox.critical(self, "提交失败（数据已保留在内存）", str(e))
            return
        except Exception as e:   # noqa: BLE001
            QMessageBox.warning(self, "提交失败", str(e))
            return

        QMessageBox.information(
            self, "下单成功",
            f"订单号：{submitted.order_id}\n"
            f"下单时间：{submitted.create_time.strftime('%Y-%m-%d %H:%M:%S')}\n"
            f"金额：¥ {submitted.total():.2f}\n\n订单已写入 orders.txt，重启仍可查询。")
        self.cart = Order()
        self._refresh_cart_table()
        self._refresh_price()
        self._refresh_history()
        self.tabs.setCurrentIndex(1)
        self.statusBar().showMessage(f"已提交订单 {submitted.order_id}，金额 ¥{submitted.total():.2f}")

    # ================================================================
    # 历史订单页
    # ================================================================
    def _refresh_history(self, orders=None) -> None:
        if orders is None:
            orders = self.manager.all()
        self._history_orders = list(orders)
        self.table_history.setRowCount(0)
        self.table_history.blockSignals(True)
        for o in self._history_orders:
            r = self.table_history.rowCount()
            self.table_history.insertRow(r)
            self.table_history.setItem(r, 0, QTableWidgetItem(o.order_id))
            self.table_history.setItem(r, 1, QTableWidgetItem(
                o.create_time.strftime("%Y-%m-%d %H:%M:%S")))
            self.table_history.setItem(r, 2, QTableWidgetItem(o.status.value))
            self.table_history.setItem(r, 3, QTableWidgetItem(o.summary()))
            self.table_history.setItem(r, 4, QTableWidgetItem(f"{o.total():.2f}"))
        self.table_history.blockSignals(False)
        self.txt_detail.clear()
        self._update_status_buttons()
        self.statusBar().showMessage(f"历史订单共 {len(self._history_orders)} 条")

    def _query_by_date(self) -> None:
        qd = self.date_edit.date().toPython()
        if isinstance(qd, date):
            day = qd
        else:
            day = date(qd.year(), qd.month(), qd.day())
        self._refresh_history(self.manager.query_by_date(day))

    def _query_by_id(self) -> None:
        self._refresh_history(self.manager.query_by_id(self.edit_id.text()))

    def _selected_history_order(self):
        row = self.table_history.currentRow()
        if 0 <= row < len(self._history_orders):
            return self._history_orders[row]
        return None

    def _on_history_select(self) -> None:
        order = self._selected_history_order()
        if order is not None:
            self.txt_detail.setPlainText(order.detail_text())
        else:
            self.txt_detail.clear()
        self._update_status_buttons()

    def _update_status_buttons(self) -> None:
        order = self._selected_history_order()
        if order is None:
            for b in (self.btn_pay, self.btn_complete, self.btn_cancel, self.btn_remove_order):
                b.setEnabled(False)
            return
        self.btn_remove_order.setEnabled(True)
        self.btn_pay.setEnabled(order.can_transit_to(OrderStatus.PAID))
        self.btn_complete.setEnabled(order.can_transit_to(OrderStatus.COMPLETED))
        self.btn_cancel.setEnabled(order.can_transit_to(OrderStatus.CANCELLED))

    def _transition_selected(self, target: OrderStatus) -> None:
        order = self._selected_history_order()
        if order is None:
            QMessageBox.information(self, "提示", "请先在表格中选中一个订单。")
            return
        try:
            self.manager.update_status(order.order_id, target)
        except (InvalidStateException, OrderNotFoundException, FileIOException) as e:
            QMessageBox.warning(self, "操作失败", str(e))
            return
        except Exception as e:   # noqa: BLE001
            QMessageBox.warning(self, "操作失败", str(e))
            return
        # 刷新列表（manager 已落盘，内存中的 order 状态也已被 update_status 更新）
        self._refresh_history(self._history_orders)
        # 重新选中同一行
        for i, o in enumerate(self._history_orders):
            if o.order_id == order.order_id:
                self.table_history.selectRow(i)
                break
        self.statusBar().showMessage(f"订单 {order.order_id} 状态已更新为「{target.value}」")

    def _remove_selected_order(self) -> None:
        order = self._selected_history_order()
        if order is None:
            QMessageBox.information(self, "提示", "请先在表格中选中一个订单。")
            return
        ret = QMessageBox.question(
            self, "确认清空",
            f"确定要清空订单 {order.order_id} 吗？此操作不可撤销。",
            QMessageBox.Yes | QMessageBox.No, QMessageBox.No)
        if ret != QMessageBox.Yes:
            return
        try:
            self.manager.remove(order.order_id)
        except (OrderNotFoundException, FileIOException) as e:
            QMessageBox.warning(self, "删除失败", str(e))
            return
        self._refresh_history()
        self.statusBar().showMessage(f"已清空订单 {order.order_id}")
