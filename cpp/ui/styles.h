#pragma once

// 全局 QSS 样式表：猫咖小栈暖色主题 + 半透明卡片叠加插画背景。
namespace coffee {
inline const char* QSS = R"(
QWidget {
    font-family: "Microsoft YaHei", "微软雅黑", "Segoe UI";
    font-size: 13px;
    color: #3B2A1E;
}
QMainWindow, QDialog {
    background-color: #F7F1E8;
}

/* ---------- 背景画布与顶层容器 ---------- */
#BackgroundHost, QTabWidget#MainTabs {
    background: transparent;
}

/* ---------- 标题与顶部品牌区 ---------- */
#BrandLabel {
    color: #FFFFFF;
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #6F4E37, stop:1 #9A6A45);
    font-size: 23px;
    font-weight: bold;
    padding: 12px 20px;
    border-radius: 8px;
}
#BrandSubLabel {
    color: #F3E5D0;
    background-color: rgba(111, 78, 55, 0.90);
    font-size: 12px;
    padding: 3px 20px 10px 20px;
    border-radius: 8px;
}

/* ---------- 分组框 ---------- */
QGroupBox {
    font-weight: bold;
    font-size: 14px;
    color: #5C3A21;
    border: 1px solid rgba(216, 195, 165, 0.9);
    border-radius: 10px;
    margin-top: 14px;
    padding-top: 12px;
    background-color: rgba(255, 253, 248, 0.88);
}
QGroupBox::title {
    subcontrol-origin: margin;
    left: 12px;
    padding: 0 6px;
}

/* ---------- 列表 ---------- */
QListWidget {
    background-color: rgba(255, 251, 243, 0.88);
    border: 1px solid #D8C3A5;
    border-radius: 6px;
    padding: 4px;
    outline: 0;
}
QListWidget::item {
    padding: 8px 10px;
    border-radius: 4px;
    margin: 2px;
}
QListWidget::item:hover {
    background-color: #F0E2CC;
}
QListWidget::item:selected {
    background-color: #C9A17A;
    color: #FFFFFF;
    font-weight: bold;
}

/* ---------- 按钮 ---------- */
QPushButton {
    background-color: #8B5E3C;
    color: white;
    border: none;
    border-radius: 6px;
    padding: 8px 16px;
    font-weight: bold;
}
QPushButton:hover {
    background-color: #A0714A;
}
QPushButton:pressed {
    background-color: #6F4E37;
}
QPushButton:disabled {
    background-color: #C9B79C;
    color: #F0E9DD;
}
QPushButton#PrimaryButton {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #B85C38, stop:1 #D0704A);
    font-size: 15px;
    padding: 12px 20px;
}
QPushButton#PrimaryButton:hover {
    background-color: #D97C54;
}
QPushButton#DangerButton {
    background-color: #A33B3B;
}
QPushButton#DangerButton:hover {
    background-color: #C04545;
}
QPushButton#GhostButton {
    background-color: transparent;
    color: #8B5E3C;
    border: 1px solid #B8956A;
}
QPushButton#GhostButton:hover {
    background-color: #F0E2CC;
}

/* ---------- 输入控件 ---------- */
QLineEdit, QSpinBox, QDateEdit {
    background-color: rgba(255, 255, 255, 0.92);
    border: 1px solid #D8C3A5;
    border-radius: 5px;
    padding: 5px 8px;
    selection-background-color: #C9A17A;
}
QLineEdit:focus, QSpinBox:focus, QDateEdit:focus {
    border: 1px solid #8B5E3C;
}

/* ---------- 单选/复选 ---------- */
QRadioButton, QCheckBox {
    spacing: 6px;
    padding: 3px;
}
QCheckBox {
    background-color: rgba(255, 251, 243, 0.90);
    border: 1px solid #E6D5B8;
    border-radius: 5px;
    padding: 6px 10px;
}
QCheckBox:hover {
    background-color: #F0E2CC;
}

/* ---------- 表格 ---------- */
QTableWidget {
    background-color: rgba(255, 251, 243, 0.90);
    alternate-background-color: rgba(247, 237, 221, 0.85);
    border: 1px solid #D8C3A5;
    border-radius: 6px;
    gridline-color: #E6D5B8;
    selection-background-color: #C9A17A;
    selection-color: #FFFFFF;
}
QHeaderView::section {
    background-color: #8B5E3C;
    color: white;
    padding: 6px;
    border: none;
    font-weight: bold;
}
QTableWidget::item {
    padding: 4px;
}

/* ---------- 标签 ---------- */
#PriceLabel {
    color: #B85C38;
    font-size: 24px;
    font-weight: bold;
}
#TotalLabel {
    color: #6F4E37;
    font-size: 22px;
    font-weight: bold;
}
#HintLabel {
    color: #8B7355;
    font-size: 12px;
}

/* ---------- 页签 ---------- */
QTabWidget::pane {
    border: 1px solid rgba(216, 195, 165, 0.85);
    border-radius: 10px;
    background-color: rgba(255, 253, 248, 0.76);
}
QTabBar::tab {
    background-color: rgba(230, 213, 184, 0.92);
    color: #5C3A21;
    padding: 8px 24px;
    border-top-left-radius: 8px;
    border-top-right-radius: 8px;
    margin-right: 3px;
    font-weight: bold;
}
QTabBar::tab:selected {
    background-color: #8B5E3C;
    color: white;
}

/* ---------- 菜单栏 ---------- */
QMenuBar {
    background-color: #6F4E37;
    color: #FFFFFF;
    padding: 2px;
}
QMenuBar::item:selected {
    background-color: #8B5E3C;
    border-radius: 3px;
}
QMenu {
    background-color: #FFFDF8;
    border: 1px solid #D8C3A5;
}
QMenu::item:selected {
    background-color: #C9A17A;
    color: white;
}

/* ---------- 状态栏 ---------- */
QStatusBar {
    background-color: #6F4E37;
    color: #E8D9C5;
}
)";
} // namespace coffee
