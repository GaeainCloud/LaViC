QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = rcs_swelling_series
TEMPLATE = lib
CONFIG += plugin c++17
CONFIG += force_debug_info

# https://doc.qt.io/qt-5/qfloat16.html
DEFINES += QT_NO_FLOAT16_OPERATORS

include($$_PRO_FILE_PWD_/../../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-clapack.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-rcs.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-rcs-plugin-install.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaeavariable.pri)

SOURCES += rcs_swelling_series.cpp
HEADERS += rcs_swelling_series.h

copyrcsPlugin(rcs_swelling_series)

DISTFILES += \
    rcs_swelling_series.json
