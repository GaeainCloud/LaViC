QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = sensorfusionunit_foo
TEMPLATE = lib
CONFIG += plugin c++17
CONFIG += force_debug_info

# https://doc.qt.io/qt-5/qfloat16.html
DEFINES += QT_NO_FLOAT16_OPERATORS

include($$_PRO_FILE_PWD_/../../../projects/sdk-gaeactor-utils-heads.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaeacomm.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-sensorcluster.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-sensorfusionunit-plugin-install.pri)

SOURCES += sensorfusionunit_foo.cpp
HEADERS += sensorfusionunit_foo.h

copySensorClusterPlugin(sensorfusionunit_foo)

DISTFILES += \
    sensorfusionunit_foo.json
