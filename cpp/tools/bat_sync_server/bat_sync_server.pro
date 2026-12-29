# 展示页「一键同步到 bat」本地服务（C++ / WinSock2）
QT += core
CONFIG += console c++17
CONFIG -= app_bundle
TEMPLATE = app
TARGET = BatSyncServer

win32 {
    QMAKE_CXXFLAGS += /utf-8 /std:c++17
    DEFINES += UNICODE _UNICODE
}

DESTDIR = ../../bin
OBJECTS_DIR = ../../build/obj_sync
MOC_DIR = ../../build/moc_sync
RCC_DIR = ../../build/rcc_sync

INCLUDEPATH += ../../models ../../ui

HEADERS += ../../models/json_parser.h

SOURCES += \
    bat_sync_server.cpp \
    ../../models/json_parser.cpp
