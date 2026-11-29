QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = gaingraph_foo
TEMPLATE = lib
CONFIG += plugin c++17
CONFIG += force_debug_info

# https://doc.qt.io/qt-5/qfloat16.html
DEFINES += QT_NO_FLOAT16_OPERATORS

include($$_PRO_FILE_PWD_/../../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaingraph.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-propagator.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaingraph-plugin-install.pri)

SOURCES += gaingraph_foo.cpp
HEADERS += gaingraph_foo.h

copyGainGraphPlugin(gaingraph_foo)

DISTFILES += \
    gaingraph_foo.json
