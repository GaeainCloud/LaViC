QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = iagnt_vardecorator_value_directed
TEMPLATE = lib
CONFIG += plugin c++17
CONFIG += force_debug_info

# https://doc.qt.io/qt-5/qfloat16.html
DEFINES += QT_NO_FLOAT16_OPERATORS

include($$_PRO_FILE_PWD_/../../../projects/sdk-spline.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-clapack.pri)

include($$_PRO_FILE_PWD_/../../../projects/sdk-exprtk.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-instagent.pri)
include($$_PRO_FILE_PWD_/../../../projects/phos-plugin-common.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaeacomm.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaeactor-utils-heads.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-iagnt-vardecorators-plugin-install.pri)

SOURCES += iagnt_vardecorator_value_directed.cpp
HEADERS += iagnt_vardecorator_value_directed.h

copyIagntVarDecoratorPlugin(iagnt_vardecorator_value_directed)

DISTFILES += \
    iagnt_vardecorator_value_directed.json
