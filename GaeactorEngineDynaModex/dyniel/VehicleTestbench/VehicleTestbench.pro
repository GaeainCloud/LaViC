QT       += core gui printsupport websockets

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = VehicleTestbench

CONFIG += c++17

# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

include($$_PRO_FILE_PWD_/../../projects/sdk-genginecore.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-spline.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-clapack.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-exprtk.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-matplotplusplus.pri)
include($$_PRO_FILE_PWD_/../../projects/phos-plugin-common.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-instagent.pri)

include($$_PRO_FILE_PWD_/../../projects/gui-app-install.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-utils.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-phoscore.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-hiredis103.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-tinyxml2-9_0_0.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-fastrtps.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeacomm.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-easyprofiler.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-demservice-standalone.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-ecal_5.12.4.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-commcluster.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-redis++1_3_12.pri)


SOURCES += \
    DialogPrepareAndShiftMode.cpp \
    DialogTimeIntervalInput.cpp \
    FormDynamicsInfo.cpp \
    InstagentController.cpp \
    TestTools.cpp \
    main.cpp \
    MainWindowTestVehiclePursuit.cpp \
    qcustomplot.cpp

HEADERS += \
    DialogPrepareAndShiftMode.h \
    DialogTimeIntervalInput.h \
    FormDynamicsInfo.h \
    InstagentController.h \
    MainWindowTestVehiclePursuit.h \
    TestTools.h \
    qcustomplot.h \
    redirector.h

FORMS += \
    DialogPrepareAndShiftMode.ui \
    DialogTimeIntervalInput.ui \
    FormDynamicsInfo.ui \
    MainWindowTestVehiclePursuit.ui

RESOURCES += \
    ../resources.qrc \
    ../resources/common_style/style.qrc

copyApp(VehicleTestbench)
