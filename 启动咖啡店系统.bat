@echo off
title Coffee Shop Ordering System - Launcher
cd /d "%~dp0"

rem === 由 本页面.html「一键同步到 bat」生成 ===
rem === 定价规则快照 ===
set "PRICE_MilkTea=12.00"
set "PRICE_Coffee=15.00"
set "PRICE_Soda=10.00"
set "PRICE_Custom4=10.00"
set "PRICE_Custom5=15.00"
rem 杯型系数: 中杯 1.0 / 大杯 1.25
rem 奶茶(MilkTea) · 基础价 12 · 加料: 珍珠+2 椰果+2 布丁+3 奶盖+3
rem 咖啡(Coffee) · 基础价 15 · 加料: 浓缩+4 燕麦奶+3
rem 汽水(Soda) · 基础价 10 · 加料: 柠檬片+1 薄荷+1
rem 牛奶(Custom4) · 基础价 10 · 加料: 无
rem 果茶(Custom5) · 基础价 15 · 加料: 椰果+2 布丁+3 浓缩+4
rem 饮品: 珍珠奶茶、椰果奶茶、布丁奶茶、美式咖啡、拿铁、可乐、雪碧、香蕉牛奶、草莓牛奶、百香果果茶、荔枝果茶

rem === 库存余量快照 ===
set "STOCK_珍珠=12"
set "STOCK_椰果=20"
set "STOCK_布丁=10"
set "STOCK_奶盖=10"
set "STOCK_奶茶基底=24"
set "STOCK_浓缩=10"
set "STOCK_燕麦奶=12"
set "STOCK_咖啡豆=20"
set "STOCK_柠檬片=12"
set "STOCK_薄荷=12"
set "STOCK_汽水基底=24"
set "STOCK_牛奶基底=24"
set "STOCK_果茶基底=24"

rem === 订单信息（来自 本页面.html 点单实验室）===
set "ORDER_MODE=堂食"
set "ORDER_TABLE="
set "ORDER_PAY=提交后支付"
set "ORDER_NOTE="
set "ORDER_STRATEGY=正常价"
set "ORDER_SUBTOTAL=0.00"
set "ORDER_SAVING=0.00"
set "ORDER_TOTAL=0.00"
echo.
echo ============== 订单信息 ==============
echo   就餐方式 : 堂食
echo   桌号     : -
echo   支付方式 : 提交后支付
echo   备注     : -
echo ============== 优惠与账单 ==============
echo   优惠策略 : 正常价
echo   优惠标签 : 正常价
echo   原价     : ￥0.00
echo   优惠     : -￥0.00
echo   合计     : ￥0.00
echo   同步时间 : 2026-12-28 16:49:54
echo ============== 定价规则 ==============
echo   奶茶 基础价 12 · 加料 4 种
echo   咖啡 基础价 15 · 加料 2 种
echo   汽水 基础价 10 · 加料 2 种
echo   牛奶 基础价 10 · 加料 0 种
echo   果茶 基础价 15 · 加料 3 种
echo ============== 库存余量 ==============
echo   珍珠=12  椰果=20  布丁=10  奶盖=10  奶茶基底=24  浓缩=10  燕麦奶=12  咖啡豆=20  柠檬片=12  薄荷=12  汽水基底=24  牛奶基底=24  果茶基底=24
echo ======================================

if not exist "main.py" (
    echo [ERROR] main.py not found. Keep this file in the same folder as main.py.
    echo.
    pause
    exit /b 1
)

where pythonw >nul 2>nul
if not errorlevel 1 (
    pythonw main.py
    exit /b 0
)
where python >nul 2>nul
if not errorlevel 1 (
    python main.py
    exit /b 0
)

echo [ERROR] Python was not found. Please install Python 3.10 or newer,
echo         then run: pip install -r requirements.txt
echo.
pause
exit /b 1
