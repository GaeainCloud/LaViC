QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = freqdist_foo
TEMPLATE = lib
CONFIG += plugin c++17
CONFIG += force_debug_info

# https://doc.qt.io/qt-5/qfloat16.html
DEFINES += QT_NO_FLOAT16_OPERATORS

include($$_PRO_FILE_PWD_/../../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-freqdist.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-freqdist-plugin-install.pri)

SOURCES += freqdist_foo.cpp
HEADERS += freqdist_foo.h

copyFreqDistPlugin(freqdist_foo)

DISTFILES += \
    freqdist_foo.json
