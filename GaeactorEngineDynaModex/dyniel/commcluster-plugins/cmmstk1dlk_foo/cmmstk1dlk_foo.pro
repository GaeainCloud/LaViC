QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = cmmstk1dlk_foo
TEMPLATE = lib
CONFIG += plugin c++17
CONFIG += force_debug_info

# https://doc.qt.io/qt-5/qfloat16.html
DEFINES += QT_NO_FLOAT16_OPERATORS

include($$_PRO_FILE_PWD_/../../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-commcluster.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-commcluster-plugin-install.pri)
SOURCES += cmmstk1dlk_foo.cpp
HEADERS += cmmstk1dlk_foo.h

copyCommClusterPlugin(cmmstk1dlk_foo)

DISTFILES += \
    cmmstk1dlk_foo.json
