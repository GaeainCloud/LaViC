QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = rcs_foo
TEMPLATE = lib
CONFIG += plugin c++17
CONFIG += force_debug_info

# https://doc.qt.io/qt-5/qfloat16.html
DEFINES += QT_NO_FLOAT16_OPERATORS

include($$_PRO_FILE_PWD_/../../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-rcs.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-rcs-plugin-install.pri)

SOURCES += rcs_foo.cpp
HEADERS += rcs_foo.h

copyrcsPlugin(rcs_foo)

DISTFILES += \
    rcs_foo.json
