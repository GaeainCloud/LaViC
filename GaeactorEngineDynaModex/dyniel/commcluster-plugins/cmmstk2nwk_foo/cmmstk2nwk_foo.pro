QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = cmmstk2nwk_foo
TEMPLATE = lib
CONFIG += plugin c++17
CONFIG += force_debug_info

# https://doc.qt.io/qt-5/qfloat16.html
DEFINES += QT_NO_FLOAT16_OPERATORS

include($$_PRO_FILE_PWD_/../../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-commcluster.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-commcluster-plugin-install.pri)
SOURCES += cmmstk2nwk_foo.cpp
HEADERS += cmmstk2nwk_foo.h

copyCommClusterPlugin(cmmstk2nwk_foo)

DISTFILES += \
    cmmstk2nwk_foo.json
