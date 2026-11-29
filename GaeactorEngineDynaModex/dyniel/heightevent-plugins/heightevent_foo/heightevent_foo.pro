QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = heightevent_foo
TEMPLATE = lib
CONFIG += plugin c++17
CONFIG += force_debug_info

# https://doc.qt.io/qt-5/qfloat16.html
DEFINES += QT_NO_FLOAT16_OPERATORS

include($$_PRO_FILE_PWD_/../../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-heightevent.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-heightevent-plugin-install.pri)

SOURCES += heightevent_foo.cpp
HEADERS += heightevent_foo.h

copyHeightEventPlugin(heightevent_foo)

DISTFILES += \
    heightevent_foo.json
