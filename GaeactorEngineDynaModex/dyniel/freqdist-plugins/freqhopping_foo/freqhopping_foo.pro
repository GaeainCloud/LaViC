QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = freqhopping_foo
TEMPLATE = lib
CONFIG += plugin c++17
CONFIG += force_debug_info

# https://doc.qt.io/qt-5/qfloat16.html
DEFINES += QT_NO_FLOAT16_OPERATORS

include($$_PRO_FILE_PWD_/../../../projects/sdk-instagent.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-freqdist.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-freqhopping-plugin-install.pri)

SOURCES += freqhopping_foo.cpp
HEADERS += freqhopping_foo.h

copyFreqHoppingPlugin(freqhopping_foo)

DISTFILES += \
    freqhopping_foo.json
