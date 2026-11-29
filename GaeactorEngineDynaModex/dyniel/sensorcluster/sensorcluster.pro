
TARGET = sensorcluster
TEMPLATE = lib
CONFIG += c++17 console
CONFIG += force_debug_info
CONFIG -= app_bundle
QT += sql

DEFINES += SENSORCLUSTER_EXPORT_LIBRARY

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-utils.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-instagent.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-exprtk.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-spline.pri)
include($$_PRO_FILE_PWD_/../../projects/dynamic-lib-install.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-fastrtps.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-sqlite-orm.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeacomm.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-ecal_5.12.4.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-propagator.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-freqdist.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaingraph.pri)

unix {
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeavariable.pri)
}
copyDynamicLibrary(sensorcluster)

HEADERS += \
    SensorCluster.h \
    SensorClusterBase.h \
    SensorClusterCommon.h \
    SensorClusterFactory.h \
    SensorClusterInterface.h \
    SensorClusterPlugins.h \
    SensorFusionUnit.h \
    SensorFusionUnitBase.h \
    SensorFusionUnitFactory.h \
    SensorFusionUnitInterface.h \
    sensorcluster_export_globals.h

SOURCES += \
    SensorCluster.cpp \
    SensorClusterBase.cpp \
    SensorClusterCommon.cpp \
    SensorClusterFactory.cpp \
    SensorFusionUnit.cpp \
    SensorFusionUnitBase.cpp \
    SensorFusionUnitFactory.cpp

