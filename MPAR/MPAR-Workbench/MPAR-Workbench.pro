QT       += core gui printsupport

TARGET = MPAR-Workbench
CONFIG += c++17 console
CONFIG += force_debug_info

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11

# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

include($$_PRO_FILE_PWD_/../projects/mpar-app-install.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-mpar.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../DynaModex/projects/sdk-concurrentqueue.pri)
include($$_PRO_FILE_PWD_/../../DynaModex/projects/sdk-clapack.pri)


include($$_PRO_FILE_PWD_/../../DynaModex/projects/phos-plugin-common.pri)
include($$_PRO_FILE_PWD_/../../DynaModex/projects/sdk-gaeacomm.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-gaeactor-utils.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-libcurl.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-libopenssl.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-redis++1_3_12.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-hiredis103.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-easyprofiler.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-loggingservice.pri)


SOURCES += \
    DialogLog.cpp \
    MotionDataDriver.cpp \
    UtilitiesEx.cpp \
    main.cpp \
    MainWindowMPARWorkbench.cpp \
    qcustomplot.cpp

HEADERS += \
    CoordConverterCPP/GeoToRadarCoordConverter.h \
    CoordConverterCPP/RadarToGeoCoordConverter.h \
    DialogLog.h \
    MainWindowMPARWorkbench.h \
    MotionDataDriver.h \
    UtilitiesEx.h \
    qcustomplot.h

FORMS += \
    DialogLog.ui \
    MainWindowMPARWorkbench.ui

RESOURCES += \
    resources.qrc \
    resources/common_style/style.qrc

copyApp(MPAR-Workbench)

