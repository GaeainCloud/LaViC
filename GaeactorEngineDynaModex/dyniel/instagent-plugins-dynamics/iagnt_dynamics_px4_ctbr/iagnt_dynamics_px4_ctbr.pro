QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = iagnt_dynamics_px4_ctbr
TEMPLATE = lib
CONFIG += plugin c++17
CONFIG += force_debug_info

INCLUDEPATH += \
    $$PWD/../../instagent \
    $$PWD/../../instagent/MissionManagers

DEFINES += QT_NO_FLOAT16_OPERATORS

include($$_PRO_FILE_PWD_/../../../projects/sdk-spline.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-clapack.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaeactor-utils-heads.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-instagent.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-iagnt-dynamics-plugin-install.pri)

SOURCES += iagnt_dynamics_px4_ctbr.cpp \
    Px4CtbrSixDofModel.cpp
HEADERS += iagnt_dynamics_px4_ctbr.h \
    Px4CtbrSixDofModel.h \
    Px4CtbrMath.h

copyIagntDynamicsPlugin(iagnt_dynamics_px4_ctbr)

DISTFILES += \
    iagnt_dynamics_px4_ctbr.json
