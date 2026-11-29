QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = cmmstk3tsf_foo
TEMPLATE = lib
CONFIG += plugin c++17
CONFIG += force_debug_info

# https://doc.qt.io/qt-5/qfloat16.html
DEFINES += QT_NO_FLOAT16_OPERATORS

include($$_PRO_FILE_PWD_/../../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-commcluster.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-commcluster-plugin-install.pri)
SOURCES += cmmstk3tsf_foo.cpp
HEADERS += cmmstk3tsf_foo.h

copyCommClusterPlugin(cmmstk3tsf_foo)

DISTFILES += \
    cmmstk3tsf_foo.json
