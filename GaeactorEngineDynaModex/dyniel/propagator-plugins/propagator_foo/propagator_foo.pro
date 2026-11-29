QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = propagator_foo
TEMPLATE = lib
CONFIG += plugin c++17
CONFIG += force_debug_info

# https://doc.qt.io/qt-5/qfloat16.html
DEFINES += QT_NO_FLOAT16_OPERATORS

include($$_PRO_FILE_PWD_/../../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-propagator.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-propagator-plugin-install.pri)

SOURCES += propagator_foo.cpp
HEADERS += propagator_foo.h

copyPropagatorPlugin(propagator_foo)

DISTFILES += \
    propagator_foo.json
