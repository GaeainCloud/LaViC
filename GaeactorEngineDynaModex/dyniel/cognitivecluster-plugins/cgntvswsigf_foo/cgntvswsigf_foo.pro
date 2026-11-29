QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = cgntvswsigf_foo
TEMPLATE = lib
CONFIG += plugin c++17
CONFIG += force_debug_info

# https://doc.qt.io/qt-5/qfloat16.html
DEFINES += QT_NO_FLOAT16_OPERATORS

include($$_PRO_FILE_PWD_/../../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-cognitivecluster.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-cognitivecluster-plugin-install.pri)

SOURCES += cgntvswsigf_foo.cpp
HEADERS += cgntvswsigf_foo.h

copyCognitiveClusterPlugin(cgntvswsigf_foo)

DISTFILES += \
    cgntvswsigf_foo.json
