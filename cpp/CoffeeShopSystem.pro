# 猫咖小栈·点单系统 · C++ / Qt Widgets 工程文件
# 编译：qmake CoffeeShopSystem.pro && nmake /f Makefile.Release（见 build_cpp.bat）
QT += core gui widgets
CONFIG += c++17
CONFIG -= debug_and_release
TEMPLATE = app
TARGET = CoffeeShopSystem

win32 {
    QMAKE_CXXFLAGS += /utf-8 /std:c++17
    DEFINES += UNICODE _UNICODE
}

DESTDIR = bin
OBJECTS_DIR = build/obj
MOC_DIR = build/moc
RCC_DIR = build/rcc
UI_DIR = build/ui

INCLUDEPATH += models ui

HEADERS += \
    models/enums.h \
    models/exceptions.h \
    models/drink.h \
    models/order.h \
    models/order_manager.h \
    models/json_parser.h \
    models/catalog_config.h \
    ui/styles.h \
    ui/main_window.h

SOURCES += \
    main.cpp \
    models/drink.cpp \
    models/order.cpp \
    models/order_manager.cpp \
    models/json_parser.cpp \
    models/catalog_config.cpp \
    ui/main_window.cpp
