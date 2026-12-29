# 猫咖小栈·点单系统 · MEOW COFFEE · ORDER SYSTEM

> 面向对象课程、C++ 课程设计项目。基于 **C++17 + Qt Widgets** 的猫咖小栈·点单系统，
> 配套一个**单文件离线交互展示页** `本页面.html`，把面向对象计价、订单状态机、异常类族与文件持久化做成可以直接点击验证的演示。
> 展示页提供「顾客点单 / 设计答辩」双模式：顾客模式只保留点单相关视图与业务语言，答辩模式展示类设计、异常族、定价规则与运行部署证据；同时显式区分浏览器沙箱演示与桌面程序落盘数据。

---

## 一、个人信息

| 项目 | 内容 |
|------|------|
| 姓名 | 丁梦熙 |
| 学号 | 202405318202 |
| 班级 | 数字媒体技术242班 |
| 课程 | C++程序设计 |
| 指导教师 | 王培娟 |
| 完成日期 | 2026 年 12 月 |

| 项目 | 内容 |
|------|------|
| 姓名 | 徐佳怡 |
| 学号 | （请填写） |
| 班级 | 数字媒体技术242班 |
| 课程 | C++程序设计 |
| 指导教师 | 王培娟 |
| 完成日期 | 2026 年 12 月 |

---

## 二、系统功能

### 1. 桌面程序（C++17 / Qt Widgets）

- **点单与实时计价**：左栏品类、中栏饮品、右栏杯型/加料/数量；`Drink::calcPrice()` 模板方法与 `sizeCoefficient()` 多态钩子统一计算 `(基础价 + 加料) × 杯型系数`，加料按品类白名单限制（≤ 3 种、不可重复），数量限 1–99，单价与合计实时刷新。
- **订单信息**：顶部填写就餐方式（堂食 / 外带 / 桌号，桌号必填校验）、支付方式（提交后支付 / 实时支付）与备注；随订单写入 `data/orders.txt` 并在详情与成功弹窗展示。
- **优惠策略**：正常价 / 会员价九折（×0.9）/ 时段价同品类第二杯半价（×0.5），单选不叠加；当前订单实时显示「原价 · 已减 · 应付」。
- **双入口下单**：当前订单「生成订单」（待支付）与「完成支付」（已支付）双按钮，与支付方式单选联动；订单号 `ORD + YYYYMMDDHHMMSS + 3 位序号`，提交时查重递增。
- **订单状态机与异常**：待支付 → 已支付 → 已完成，可取消至已取消；`Order::setStatus()` 统一校验，非法转移抛 `InvalidStateException`；`OrderException` 1 基类 + 7 子类，界面统一捕获并弹中文提示，不崩溃退出。
- **历史订单与持久化**：按日期或订单号查询、查看明细、完成/取消/二次确认删除；`std::ofstream` 临时文件 + `MoveFileExW` 原子替换，坏行跳过记 `data/error.log`，提交失败内存回滚；库存按配方扣减/回补并写入 `data/inventory.txt`。
- **可视化界面**：窗口与 bat 启动卡片均以 `screenshots/bg.jpg` 为背景，Qt 端 `BackgroundWidget` 等比完整显示插画边框，配半透明暖白卡片、渐变品牌栏与主按钮；启动器另以毛玻璃风格半透明面板展示订单快照。
- **配置热同步**：`BatSyncServer.exe` 接收展示页同步数据，C++ 主窗口 `QTimer` 每 1.5s 按完整状态签名比对并重建 `catalog()` 与库存，增删品类/饮品与补货即时生效。

### 2. 交互展示页（`本页面.html`，单文件离线）

- 7 个视图：概览、点单实验室、定价规则、订单档案、库存管理、统计报表、系统架构；支持「顾客点单 / 设计答辩」双模式和哈希路由。
- 点单实验室与 C++ 计价、优惠、库存规则逐行对齐；定价表可编辑、导入/导出 JSON、保存价格快照（仅浏览器 `localStorage` 沙箱）。
- 统计报表为「系统订单经营快照」，通过 `/api/orders` 每 3 秒与窗口聚焦同步磁盘订单，展示订单总数、订单总额与热销品类 Top3。
- 系统架构页提供类设计、异常族、可点击主流程图 + Mermaid 源码、一键同步四步面板、运行部署与 FAQ。

---

## 三、编译运行步骤

### 1. 环境准备

- Windows 10 / 11；Visual Studio 2022「使用 C++ 的桌面开发」工作负载（MSVC + Windows SDK）。
- Qt 5（含 qmake、windeployqt；本机为 `C:\Users\koi\anaconda3\Library\bin`，脚本会自动检测或回退到 PATH）。
- 纯前端展示页无需安装任何环境，双击 `本页面.html` 即可打开。

### 2. 一键启动（推荐）

双击项目根目录 **`启动咖啡店系统.bat`**（GBK + CRLF）：

1. 回显定价规则、库存余量、订单信息与三种可选优惠策略快照。
2. 若 `cpp\bin\CoffeeShopSystem.exe` 不存在，自动调用 `build_cpp.bat` 编译并部署 Qt 运行库（含 `zlib.dll`、`libpng16.dll`、`libjpeg.dll` 与 `platforms\qwindows.dll`）。
3. 调用 `cpp\tools\bg_launcher.ps1` 展示以 `screenshots/bg.jpg` 为背景的可视化启动卡片，2 秒倒计时或点「立即启动点单系统」。
4. 自动拉起 `cpp\bin\BatSyncServer.exe`（127.0.0.1:8765，隐藏窗口）并启动 `CoffeeShopSystem.exe`。

> 浏览器点击 `.bat` 只会下载文件，请在项目文件夹中双击运行；若启动器不可用，bat 会回退直接运行 exe。

### 3. 手动编译与运行

```bash
cd /d "C:\Users\koi\Desktop\CoffeeShopSystem2"
build_cpp.bat                       # 编译主程序、自测与同步服务，并部署 Qt 运行库
cpp\bin\CoffeeShopSystem.exe        # 启动主程序
cpp\bin\selftest.exe                # 运行 26 项核心断言自测
cpp\bin\BatSyncServer.exe           # 单独启动同步服务（双击 bat 时已自动拉起）
```

`build_cpp.bat` 动态补齐 MSVC / Windows SDK 路径，依次 `qmake` + `nmake` 编译 `CoffeeShopSystem.pro`、`selftest.pro`、`bat_sync_server.pro`，再 `windeployqt` 部署运行库。若提示 `LNK1104 无法打开 selftest.exe / CoffeeShopSystem.exe`，请先结束对应残留进程（或关闭正在运行的主窗口）后重跑。

### 4. 常见问题

- **`could not find or load the Qt platform plugin "windows"`**：重新运行 `build_cpp.bat` 部署 `platforms\qwindows.dll`；bat 内置 `QT_QPA_PLATFORM_PLUGIN_PATH` 回退。
- **背景图不显示**：确认 `cpp\bin\libjpeg.dll` 与 `cpp\bin\imageformats\qjpeg.dll` 存在（Qt 的 JPEG 插件依赖 `libjpeg.dll`），以及 `screenshots\bg.jpg` 未被移动。
- **同步失败 / 连接拒绝**：先双击 `启动咖啡店系统.bat` 自动拉起同步服务，或手动运行 `cpp\bin\BatSyncServer.exe` 后再点同步；目标 bat 被占用时关闭旧窗口重试。

---

## 四、操作说明

### 1. 桌面程序点单

1. 在顶部「订单信息」选择就餐方式（堂食 / 外带 / 桌号；选桌号须填桌号）、支付方式（提交后支付 / 实时支付）并填写备注。
2. 左栏选品类 → 中栏选饮品 → 右栏选杯型、勾选加料（≤ 3 种）、调整数量 → 点 **＋ 加入订单**。
3. 在「当前订单」选择优惠策略，查看「原价 · 已减 · 应付」实时预览，可逐行删除或清空。
4. 点 **生成订单**（待支付）或 **完成支付**（已支付），弹窗显示订单号、就餐方式、桌号、备注、状态、优惠与金额，数据写入 `data/orders.txt` 并跳转历史订单页。

### 2. 历史订单

- 按日期或订单号关键字查询，也可显示全部；选中一行查看完整明细（含就餐方式、桌号、备注、优惠策略与已减金额）。
- 完成 / 取消按钮按当前状态自动启用或禁用；清空订单有二次确认。历史订单页不再单独提供「支付」按钮。

### 3. 菜单栏

- 文件 → 退出（`Ctrl+Q`）；操作 → 清空当前点单 / 提交订单（`Ctrl+S`）；帮助 → 关于。

### 4. 展示页与一键同步

1. 双击 `本页面.html`，右上角可切换「日间 / 夜间」模式与「顾客点单 / 设计答辩」模式（日间模式右下角轻提示为白色加粗文字）。
2. 在「点单实验室」选择就餐方式、桌号、支付、备注与优惠策略，提交体验校验 → 扣库存 → 落盘 → 生成订单号全流程（仅浏览器内存与预览，不直接写磁盘）。
3. 在「定价规则」或「库存管理」编辑配置后点 **一键同步到 bat**：需先启动同步服务（`cpp\bin\BatSyncServer.exe`），同步会原地改写 `启动咖啡店系统.bat` 与 `data/bat_sync_info.json`；关闭旧 bat 窗口后重新双击生效，桌面程序状态栏与目录/库存实时刷新。
4. 统计报表自动通过 `/api/orders` 同步系统订单，点击「订单总数」卡片可查看每笔订单明细。

---

## 五、版本演进（1.0 → 5.1 → v6.0 → v6.1）

| 版本 | 主线 | 关键交付 |
|---|---|---|
| 1.0 | 基线对齐与交互化 | 类口径改为「6 核心类 + 异常类族」；异常 1 基类 + 5 子类；加料增奶盖；订单号统一 `ORD+YYYYMMDDHHMMSS+3 位序号`；提交、异常演示、Mermaid 主流程、历史查询与二次删除确认 |
| 2.0 | 规则重构 | 三套计价统一为模板方法 `(基础价+加料)×杯型系数`；异常扩为 1 基类 + 7 子类（新增 `InvalidInputException`、`OutOfStockException`）；糖度冰量、优惠策略、库存扣减/回补事务、历史三条件查询、详情弹窗、统计页 |
| 3.0 | 单一数据源 | 建立 `DEFAULT_CONFIG/CONFIG`，价格、品类、SKU、加料、票据、订单预览统一由 CONFIG 渲染；localStorage 持久化与 `CoffeeConfig.reset()`；导航由 8 项精简为 7 项，删除「快速启动」入口与弹窗，启动说明迁入「运行与部署」 |
| 4.0 | 配置可编辑化 | 定价表可编辑、增删改品类/饮品、校验与中文提示；购物车引入价格快照；配置 JSON 导入导出；图库占位卡 |
| 5.0 | 品牌重塑 | 全站改为「喵咖小栈・点单系统 / MEOW COFFEE · ORDER SYSTEM」；`logo.PNG`、7 个导航 PNG、`bg.jpg` 背景；线性 SVG sprite 统一图标；票据加 tabular-nums、虚线分隔、CSS 齿孔与状态徽章；新增页脚；业务逻辑与 CONFIG 零改动 |
| 5.1 | 体验与展示口径优化 | 7 个导航 PNG 换内联 SVG（减约 5MB）；新增「顾客点单 / 设计答辩」模式分流与顾客业务指标；缩略图改等比显示；对比度达 WCAG AA、补 `:focus-visible` 与弹窗焦点陷阱；伪按钮改 `<button>`；窄屏固定结算底栏；启动器下载链接改复制启动命令/路径；统计标「演示数据快照」、定价编辑标浏览器沙箱；清除「截图后续放入」矛盾文案 |
| **v6.0** | **C++17 / Qt Widgets 全量迁移** | 删除 `main.py`、`bat_sync_server.py`、`requirements.txt`、`src/`、`__pycache__`，Python 源码 0 行；新增 `cpp/` 工程与 `build_cpp.bat`；`Drink`/`OrderItem`/`Order`/`OrderManager`/`MainWindow`/`JsonValue` + `OrderException` 1 基类 7 子类；`std::ifstream/ofstream` + `MoveFileExW` 原子替换、坏行记 `error.log`；WinSock2 同步服务 `BatSyncServer.exe` 替代 Python 版；HTML/文档全面改为 C++ 口径，新增一键同步四步面板与 FAQ；`selftest.exe` 自测 |
| **v6.1** | **品牌 / 可视化 / 交互与同步增强** | 统一改名「猫咖小栈·点单系统」；`BatSyncServer.exe` 启用 `SetConsoleOutputCP(CP_UTF8)` 修复乱码控制台；新增 `GET /api/orders`，统计页改「系统订单经营快照」；三种优惠策略落地桌面程序（`DiscountStrategy`、`categoryOfDrink()`、实时原价/已减/应付）；历史订单页移除「支付」，当前订单改「生成订单 / 完成支付」双按钮；点单页新增「订单信息」（堂食/外带/桌号、支付、备注）；`orders.txt` 由 5 列扩至 10 列并兼容旧行；Qt 窗口与 bat 启动卡片以 `screenshots/bg.jpg` 为背景，QSS 半透明卡片可视化；补齐 `libjpeg.dll` 修复 JPEG 插件加载；日间模式右下角提示字改白色加粗 |

---

## 六、交互展示页导览

页面顶部导航共 7 个视图，支持 `#overview` / `#lab` / `#pricing` / `#orders` / `#inventory` / `#stats` / `#arch` 哈希路由，
`#arch/arch-run-deploy` 可直接定位到“运行与部署”。导航栏图标使用页面内联 SVG sprite，不加载额外 PNG。

| 视图 | 主要内容 | 顾客模式 |
|------|----------|----------|
| **概览** | 品牌首屏、示例票据、6 张能力卡、运行截图画廊（灯箱预览）；顾客模式首屏改为均价区间、预计出杯、可选优惠与加料上限 | 可见（业务指标） |
| **点单实验室** | 品类 → SKU → 杯型/糖度/冰量 → 加料（按品类白名单灰化禁用、满 3 种抛 `InvalidInputException`）→ 数量（1–99 越界异常化）→ 堂食外带/桌号/备注 → 三种优惠策略 → 提交「校验 → 扣库存 → 落盘 → 生成订单号」失败回滚；窄屏附固定结算底栏 | 可见（隐藏技术术语） |
| **定价规则** | `编辑定价` 开关、导入/导出 JSON、实时校验；表格与柱状图由 CONFIG 渲染；显式标注仅存浏览器 `localStorage`，不改动桌面程序数据 | 隐藏 |
| **订单档案** | 日期范围 + 状态 + 关键字筛选、实时计数、详情弹窗、状态机操作、删除二次确认；终止态非法转移弹 `InvalidStateException` | 可见 |
| **库存管理** | 3 种基底 + 8 种加料共 11 项原料、缺货高亮、快速补货、`data/inventory.txt` 文本预览 | 隐藏 |
| **统计报表** | **系统订单经营快照**：通过 `/api/orders` 每 3 秒与窗口聚焦同步 `data/orders.txt`，展示订单总数、订单总额与热销品类 Top3 | 隐藏 |
| **系统架构** | 类设计与继承关系、异常族、可点击主流程图 + Mermaid 源码、项目目录、一键同步四步链路、运行与部署与失败排查 FAQ | 隐藏 |

概览页“运行界面预览”画廊的 6 张截图（`01_点单页.png` ~ `06_统计报表.png`）均来自本项目实际运行画面，
以等比方式展示并支持灯箱查看大图；仅在图片文件缺失时才显示带文件名与画面说明的虚线占位卡，不进入灯箱预览。7 张旧导航 PNG（`概览.PNG` 等）仍留在 `screenshots/` 目录，但 HTML 已改用内联 SVG，不再加载。

---

## 七、数据与规则口径（已与源码核对）

- **唯一数据源**：`DEFAULT_CONFIG`（`本页面.html` 内 `CONFIG`），`schemaVersion: 1`；3 品类、7 款 SKU、8 种加料、杯型系数中杯 1.0 / 大杯 1.25、数量上限 99、加料上限 3、3 种促销；支持一键同步扩展品类/饮品与生效库存。
- **计价一致性**：页面 `priceParts()` 与 C++ `Drink::calcPrice()` 模板方法统一算 `(基础价 + 加料) × 杯型系数`；`sizeCoefficient()` 为可覆写纯虚钩子；`lineOf()` 与 `OrderItem` 保存下单时价格快照，改价不追溯历史订单；示例票据复算 `42.50 / 22.50 / 合计 65.00`。
- **源码对齐**：`cpp/models/drink.cpp` 派生 `MilkTea`/`Coffee`/`Soda`/`SyncedDrink`；`cpp/models/exceptions.h` 为兼容式 1 基类 + 7 子类，旧异常类继承 `InvalidInputException` 且保留类名。
- **订单号与落盘**：`ORD + YYYYMMDDHHMMSS + 3 位序号`；`data/orders.txt` 当前 8 条订单，金额与票据公式一致，10 列格式含优惠策略、已减金额与订单信息。

### 定价表与约束

| 品类 | 基础价 | 杯型系数 | 加料及加价 |
|------|--------|----------|------------|
| 奶茶 | 12 元 | 中杯 1.0 / 大杯 1.25 | 珍珠 2、椰果 2、布丁 3、奶盖 3 |
| 咖啡 | 15 元 | 中杯 1.0 / 大杯 1.25 | 浓缩 4、燕麦奶 3 |
| 汽水 | 10 元 | 中杯 1.0 / 大杯 1.25 | 柠檬片 1、薄荷 1 |

- 单杯价 = **(基础价 + 所选加料加价之和) × 杯型系数**；整单金额 = 各明细单杯价 × 数量之和。
- 每杯最多 3 种加料，不可重复；不兼容加料在界面灰化禁用，加入账单与提交订单时二次校验。
- 数量范围 1–99；糖度 4 档、冰量 3 档仅作展示，不参与计价。
- 优惠策略三选一（单选、不叠加，桌面程序与展示页规则一致）：正常价 / 会员价九折（×0.9）/ 时段价同品类第二杯半价（×0.5，按品类累计偶数杯减单价 50%）。

### 订单状态机与异常类族

```
待支付 ──支付──▶ 已支付 ──完成──▶ 已完成
   │                │
   └──取消──▶ 已取消 ◀──取消──┘
```

已完成、已取消为终止态；所有转移经 `Order::setStatus()` 校验，非法转移抛 `InvalidStateException` 并弹中文提示。
异常统一继承 `OrderException`（1 基类 + 7 子类）：`InvalidInputException` ← `IllegalToppingException`、`InvalidQuantityException`；以及 `OutOfStockException`、`FileIOException`、`OrderNotFoundException`、`InvalidStateException`。业务层只负责抛出，界面层统一捕获并转为中文提示，程序不会崩溃退出。

---

## 八、配置中心（仅展示页 · 浏览器沙箱）

> 口径说明：本页所有定价编辑、库存调整与订单提交仅更新浏览器内存与 `localStorage`，
> **不会直接改动桌面程序的 `data/` 目录**；点「一键同步到 bat」会通过本地同步服务原地更新启动脚本与配置文件。

- 定价表、点单实验室、示例票据、订单文件预览四处均从 CONFIG 渲染，无硬编码金额。
- “编辑定价”开启后可修改基础价与加料名/加价，并新增品类、新增饮品、删除品类（级联删除饮品）与删除饮品；
  保存时校验价格 > 0、名称非空、同品类内不重复、跨品类同名加料加价一致。
- 购物车与历史订单保存**下单时价格快照**：改价后旧条目不变，新条目使用新价格。
- 配置保存在浏览器 `localStorage`，键名 `coffee-shop-config-v1`；版本不匹配时自动回退默认配置；`initialOrders` 始终以系统订单为准，覆盖旧演示订单。
- 支持导出/导入 JSON（导出文件名 `coffee-config-YYYYMMDD.json`），导出的 `categories` / `drinks` 字段可用于回填 `cpp/models/drink.cpp` 的 `catalog()` 与设计文档定价表。
- 控制台 API：`window.CoffeeConfig.get()` / `save()` / `reload()` / `reset()` / `update()`。

---

## 九、数据持久化

- `data/orders.txt`：首行 `COFFEE_ORDER_FILE_V1`，其后每行一条订单，字段以 `|` 分隔：
  `订单号 | 下单时间 | 状态 | 应付金额 | 明细 | 优惠策略 | 已减金额 | 就餐方式 | 桌号 | 备注`（兼容旧 5/7 列格式）。
- 写入采用 `std::ofstream` **临时文件 + `MoveFileExW` 原子替换**，避免中途中断截断历史；读取逐行校验，坏行跳过并追加到 `data/error.log`，提交失败内存回滚。
- `data/inventory.txt`：首行为版本号，其后每行 `原料|余量`；提交按配方扣减、取消回补、手动补货都会更新。
- `data/bat_sync_info.json`：一键同步的完整配置与生效库存快照，供 C++ 主窗口按签名比对实时重建 `catalog()` 与库存。
- 注意：**`本页面.html` 的定价编辑只在浏览器沙箱生效**；正式数据由桌面程序落盘，统计页通过 `/api/orders` 只读同步。

---

## 十、一键同步链路

1. 展示页点「一键同步到 bat」，把 CONFIG 与生效库存（`activeInventory()` 只含生效原料，`syncStockToConfig()` 保证补货/扣减不被重算覆盖）编码为 GBK + CRLF 文本，POST 到 `127.0.0.1:8765/api/bat`。
2. `cpp/bin/BatSyncServer.exe`（WinSock2，双击 bat 时自动拉起，启动时 `SetConsoleOutputCP(CP_UTF8)` 避免乱码控制台）校验并原地覆盖 `启动咖啡店系统.bat`，写出 `data/bat_sync_info.json`（目标被占用时原地覆盖兜底）。
3. C++ 主窗口用 `QTimer` 每 1.5s 按完整状态签名比对，发现变化即调用 `applySyncedConfig()` 重建目录与库存，增删品类/饮品与补货即时生效、删除品类同步移除原料。
4. 同步服务另提供 `GET /api/orders`（读 `orders.txt`，时间倒序/订单号升序，附策略、优惠、就餐方式、桌号、备注），供展示页统计报表与订单预览同步系统订单。

---

## 十一、项目结构

```
CoffeeShopSystem/
├── cpp/
│   ├── main.cpp                 # 程序入口：装配 Main
│   ├── CoffeeShopSystem.pro     # qmake 工程文件
│   ├── models/                  # 业务模型（仅依赖 QtCore）
│   │   ├── enums.h              # CupSize / OrderStatus / DiscountStrategy
│   │   ├── exceptions.h         # OrderException 1 基类 + 7 子类
│   │   ├── drink.cpp/.h         # Drink 抽象基类 + 派生类 + catalog()
│   │   ├── order.cpp/.h         # OrderItem + Order（优惠、状态机、10 列持久化）
│   │   └── order_manager.cpp/.h # 持久化、查询与事务回滚
│   ├── ui/                      # main_window + styles(QSS 可视化背景主题)
│   └── tools/                   # bat_sync_server / selftest / bg_launcher.ps1
├── build_cpp.bat                # 编译并部署 Qt 运行库（含 libjpeg.dll）
├── 启动咖啡店系统.bat           # GBK+CRLF 启动器（可视化背景卡片 + 自动拉起同步服务）
├── README.md                    # 本文件
├── 本页面.html                  # 交互展示页（单文件离线，双模式）
├── 总修改.md                    # 版本演进与口径核对记录
├── 提交文档_咖啡店点单与订单管理系统.docx  # 设计文档 + README + 运行截图合并稿
├── data/
│   ├── orders.txt               # 订单数据（10 列）
│   ├── inventory.txt            # 原料余量
│   ├── bat_sync_info.json       # 同步状态快照
│   └── error.log                # 坏行日志
└── screenshots/                 # logo、bg.jpg 与 6 张运行截图（7 张导航 PNG 已由内联 SVG 取代，不再加载）
```

---

## 十二、核对发现的差异与遗留

1. **bat 与 HTML 协同边界**：可在 HTML 中点「一键同步到 bat」原地改写启动脚本，但 bat 本身不能直接调用 HTML 中的 JS 函数；同步后的 bat 需关闭旧窗口后重新双击生效。
2. **图库与导航资源**：画廊 6 张截图等比显示，缺失时才显示占位卡；7 张旧导航 PNG 仍留在 `screenshots/` 但不再加载。
3. **390px 窄屏**：已给 `.table-wrap` 加横向滚动、表格 `min-width:620px` 并在点单页加固定结算底栏；定价页/订单页/架构页仍需一次真机溢出复测。
4. **个人信息**：徐佳怡学号栏仍为「（请填写）」，待补全。
5. **功能保留项**：角色权限模块未实现，页面无对应入口；Mermaid 仍为离线 DOM 渲染 + 源码展示，未接真实渲染库。
6. **构建占用**：若 `selftest.exe` 被残留进程占用，`build_cpp.bat` 会报 LNK1104，结束该进程后重跑即可；主程序与同步服务已是最新构建，直接双击 bat 不受影响。
7. **待办**：提交推送本次改动到 Gitee；用 C++ 版重新截图并更新 Word 文档。

---

## 十三、当前状态与验证

- 页面业务逻辑、CONFIG 与价格已与 `cpp/` 源码对齐；示例票据、价格表与订单文件预览均由 CONFIG 驱动，系统订单通过 `/api/orders` 同步。
- 桌面程序采用「猫咖小栈·点单系统」品牌与 `screenshots/bg.jpg` 背景半透明卡片可视化主题；`libjpeg.dll` 已部署并写入 `build_cpp.bat`，Qt 可正常解码背景图（`2048×1152`）。
- 主程序、同步服务与启动器均编译/语法校验通过；`selftest.exe` **26 项断言全通过**（含 5/7/10 列订单兼容与坏行容错），页面脚本 `node --check` 通过。

---

## 十四、Git 与 Gitee 托管

代码使用 Git 管理，两人各建分支开发，通过合并请求汇入主分支；提交信息统一为
`模块: 动作` 形式（如 `drink: 实现 calcPrice 多态计价`），每人不少于 3 次可追溯提交，最终托管于 Gitee。
