QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = heightevent_earth_horizontal
TEMPLATE = lib
CONFIG += plugin c++17
CONFIG += force_debug_info

# https://doc.qt.io/qt-5/qfloat16.html
DEFINES += QT_NO_FLOAT16_OPERATORS

include($$_PRO_FILE_PWD_/../../../projects/sdk-spline.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-clapack.pri)

include($$_PRO_FILE_PWD_/../../../projects/sdk-exprtk.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaeactor-utils-heads.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-heightevent.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-heightevent-plugin-install.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-fastrtps.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-sqlite-orm.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaeavariable.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaeacomm.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-instagent.pri)

SOURCES += heightevent_earth_horizontal.cpp
HEADERS += heightevent_earth_horizontal.h

copyHeightEventPlugin(heightevent_earth_horizontal)

DISTFILES += \
    heightevent_earth_horizontal.json
