@echo off
title CoffeeShopSystem - C++ Build
cd /d "%~dp0"

set "VCVARS=C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
if not exist "%VCVARS%" (
    echo [ERROR] 未找到 VS2022 的 vcvars64.bat，请先安装「使用 C++ 的桌面开发」工作负载。
    pause
    exit /b 1
)
call "%VCVARS%" >nul

rem === 兜底补全 MSVC 与 Windows SDK 路径（避免 vcvars64 查询注册表失败时缺头文件）===
set "MSVC_ROOT=C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Tools\MSVC"
for /f "delims=" %%v in ('dir /b /ad "%MSVC_ROOT%" 2^>nul') do set "VCROOT=%MSVC_ROOT%\%%v"
set "SDK_ROOT=C:\Program Files (x86)\Windows Kits\10"
for /f "delims=" %%w in ('dir /b /ad "%SDK_ROOT%\Include" 2^>nul') do set "WINSDKVER=%%w"
set "INCLUDE=%VCROOT%\include;%SDK_ROOT%\Include\%WINSDKVER%\ucrt;%SDK_ROOT%\Include\%WINSDKVER%\um;%SDK_ROOT%\Include\%WINSDKVER%\shared;%SDK_ROOT%\Include\%WINSDKVER%\winrt;%SDK_ROOT%\Include\%WINSDKVER%\cppwinrt;%INCLUDE%"
set "LIB=%VCROOT%\lib\x64;%SDK_ROOT%\Lib\%WINSDKVER%\ucrt\x64;%SDK_ROOT%\Lib\%WINSDKVER%\um\x64;%LIB%"
set "PATH=%VCROOT%\bin\Hostx64\x64;%SDK_ROOT%\bin\%WINSDKVER%\x64;%PATH%"

set "QT_BIN=C:\Users\koi\anaconda3\Library\bin"
if not exist "%QT_BIN%\qmake.exe" (
    for /f "delims=" %%i in ('where qmake 2^>nul') do set "QT_BIN=%%~dpi"
)
set "PATH=%QT_BIN%;%PATH%"
where qmake >nul 2>nul
if errorlevel 1 (
    echo [ERROR] 未找到 qmake，请把 Qt 的 bin 目录加入 PATH 或修改本脚本的 QT_BIN。
    pause
    exit /b 1
)

echo [1/4] 编译主程序 CoffeeShopSystem.exe ...
cd /d "%~dp0cpp"
qmake CoffeeShopSystem.pro
if errorlevel 1 goto fail
nmake /f Makefile
if errorlevel 1 goto fail

echo [2/4] 编译核心逻辑自测 selftest.exe ...
cd /d "%~dp0cpp\tools\selftest"
qmake selftest.pro
if errorlevel 1 goto fail
nmake /f Makefile.Release
if errorlevel 1 goto fail

echo [3/4] 编译页面同步服务 BatSyncServer.exe ...
cd /d "%~dp0cpp\tools\bat_sync_server"
qmake bat_sync_server.pro
if errorlevel 1 goto fail
nmake /f Makefile.Release
if errorlevel 1 goto fail

echo [4/4] 部署 Qt 运行库与平台插件到 cpp\bin ...
cd /d "%~dp0cpp\bin"
windeployqt --no-translations --no-angle --no-opengl-sw CoffeeShopSystem.exe >nul
if exist "%QT_BIN%\zlib.dll" copy /y "%QT_BIN%\zlib.dll" . >nul
if exist "%QT_BIN%\libpng16.dll" copy /y "%QT_BIN%\libpng16.dll" . >nul
if exist "%QT_BIN%\libjpeg.dll" copy /y "%QT_BIN%\libjpeg.dll" . >nul
if not exist "platforms\qwindows.dll" (
    echo [WARN] 未生成 platforms\qwindows.dll，启动脚本将回退到 QT_QPA_PLATFORM_PLUGIN_PATH。
)

echo.
echo [OK] 编译与部署完成，可执行文件位于 cpp\bin：
echo      CoffeeShopSystem.exe  主程序（可直接双击运行）
echo      selftest.exe          核心逻辑自测
echo      BatSyncServer.exe     展示页同步服务
exit /b 0

:fail
echo.
echo [ERROR] 编译失败，请查看上方错误信息。
echo         若提示 LNK1104 无法打开 exe，请先关闭正在运行的 CoffeeShopSystem.exe 再重试。
pause
exit /b 1
