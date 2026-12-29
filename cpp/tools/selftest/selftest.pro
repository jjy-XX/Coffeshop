# C++ 核心逻辑自测程序
QT += core gui widgets
CONFIG += console c++17
CONFIG -= app_bundle
TEMPLATE = app
TARGET = selftest

win32 {
    QMAKE_CXXFLAGS += /utf-8 /std:c++17
    DEFINES += UNICODE _UNICODE
}

DESTDIR = ../../bin
OBJECTS_DIR = ../../build/obj_test
MOC_DIR = ../../build/moc_test
RCC_DIR = ../../build/rcc_test

INCLUDEPATH += ../.. ../../models ../../ui

HEADERS += \
    ../../models/enums.h \
    ../../models/exceptions.h \
    ../../models/drink.h \
    ../../models/order.h \
    ../../models/order_manager.h \
    ../../models/json_parser.h \
    ../../models/catalog_config.h \
    ../../ui/styles.h \
    ../../ui/main_window.h

SOURCES += \
    selftest.cpp \
    ../../models/drink.cpp \
    ../../models/order.cpp \
    ../../models/order_manager.cpp \
    ../../models/json_parser.cpp \
    ../../models/catalog_config.cpp \
    ../../ui/main_window.cpp
