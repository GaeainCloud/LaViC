QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = iagnt_dynamics_vehicle_simple
TEMPLATE = lib
CONFIG += plugin c++17
CONFIG += force_debug_info

# https://doc.qt.io/qt-5/qfloat16.html
DEFINES += QT_NO_FLOAT16_OPERATORS

include($$_PRO_FILE_PWD_/../../../projects/sdk-spline.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-clapack.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaeactor-utils-heads.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-instagent.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-iagnt-dynamics-plugin-install.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-demservice-standalone.pri)

SOURCES += iagnt_dynamics_vehicle_simple.cpp \
    VehicleSimple.cpp \
    VehicleUtilities.cpp
HEADERS += iagnt_dynamics_vehicle_simple.h \
    VehicleSimple.h \
    VehicleUtilities.h

copyIagntDynamicsPlugin(iagnt_dynamics_vehicle_simple)

DISTFILES += \
    iagnt_dynamics_vehicle_simple.json
