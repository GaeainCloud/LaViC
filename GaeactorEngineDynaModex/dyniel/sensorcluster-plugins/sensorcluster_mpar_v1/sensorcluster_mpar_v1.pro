QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = sensorcluster_mpar_v1
TEMPLATE = lib
CONFIG += plugin c++17
CONFIG += force_debug_info

# https://doc.qt.io/qt-5/qfloat16.html
DEFINES += QT_NO_FLOAT16_OPERATORS

include($$_PRO_FILE_PWD_/../../../projects/phos-plugin-common.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-spline.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-clapack.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-exprtk.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-sensorcluster.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaeactor-utils.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-sensorcluster-plugin-install.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-fastrtps.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-sqlite-orm.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaeacomm.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-instagent.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-ecal_5.12.4.pri)
SOURCES += sensorcluster_mpar_v1.cpp \
    GeoHash/GeoHashModule.cpp
HEADERS += sensorcluster_mpar_v1.h \
    CoordConverter/GeoToRadarCoordConverter.h \
    CoordConverter/RadarToGeoCoordConverter.h \
    GeoHash/GeoHashModule.h

copySensorClusterPlugin(sensorcluster_mpar_v1)

DISTFILES += \
    sensorcluster_mpar_v1.json
