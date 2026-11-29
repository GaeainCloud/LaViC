QT       += core gui network websockets
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = iagnt_dynamics_custom_simple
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
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaeactor-utils-heads.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-ecal_5.12.4.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-iagnt-dynamics-plugin-install.pri)

SOURCES += iagnt_dynamics_custom_simple.cpp
HEADERS += iagnt_dynamics_custom_simple.h

copyIagntDynamicsPlugin(iagnt_dynamics_custom_simple)

DISTFILES += \
    iagnt_dynamics_custom_simple.json
