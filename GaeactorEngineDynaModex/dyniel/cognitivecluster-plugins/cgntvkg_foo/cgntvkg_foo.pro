QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = cgntvkg_foo
TEMPLATE = lib
CONFIG += plugin c++17
CONFIG += force_debug_info

# https://doc.qt.io/qt-5/qfloat16.html
DEFINES += QT_NO_FLOAT16_OPERATORS

include($$_PRO_FILE_PWD_/../../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-cognitivecluster.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-cognitivecluster-plugin-install.pri)

SOURCES += cgntvkg_foo.cpp
HEADERS += cgntvkg_foo.h

copyCognitiveClusterPlugin(cgntvkg_foo)

DISTFILES += \
    cgntvkg_foo.json
