QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = cgntviff_prejudgment
TEMPLATE = lib
CONFIG += plugin c++17
CONFIG += force_debug_info

# https://doc.qt.io/qt-5/qfloat16.html
DEFINES += QT_NO_FLOAT16_OPERATORS

include($$_PRO_FILE_PWD_/../../../projects/sdk-spline.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-clapack.pri)

include($$_PRO_FILE_PWD_/../../../projects/phos-plugin-common.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-exprtk.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaeactor-utils-heads.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-cognitivecluster.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-cognitivecluster-plugin-install.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-fastrtps.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-sqlite-orm.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaeacomm.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-instagent.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-libcurl.pri)

include($$_PRO_FILE_PWD_/../../../projects/sdk-gaeactor-comm.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaeactor-transmit.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaeactor-utils.pri)

SOURCES += cgntviff_prejudgment.cpp

HEADERS += cgntviff_prejudgment.h

copyCognitiveClusterPlugin(cgntviff_prejudgment)

DISTFILES += \
    cgntviff_prejudgment.json
