QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = sensorcluster_points_sar_v1
TEMPLATE = lib
CONFIG += plugin c++17
CONFIG += force_debug_info

# https://doc.qt.io/qt-5/qfloat16.html
DEFINES += QT_NO_FLOAT16_OPERATORS

include($$_PRO_FILE_PWD_/../../../projects/phos-plugin-common.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaeactor-utils-heads.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaeacomm.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-instagent.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-sensorcluster.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-sensorcluster-plugin-install.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-ecal_5.12.4.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-clapack.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-exprtk.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaeactor-utils.pri)

SOURCES += sensorcluster_points_sar_v1.cpp
HEADERS += sensorcluster_points_sar_v1.h

copySensorClusterPlugin(sensorcluster_points_sar_v1)

DISTFILES += \
    sensorcluster_points_sar_v1.json
