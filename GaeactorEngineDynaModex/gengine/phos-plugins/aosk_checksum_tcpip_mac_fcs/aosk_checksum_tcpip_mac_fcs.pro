
QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = aosk_checksum_tcpip_mac_fcs
TEMPLATE = lib
CONFIG += plugin c++17

# https://doc.qt.io/qt-5/qfloat16.html
DEFINES += QT_NO_FLOAT16_OPERATORS

SOURCES += aosk_checksum_tcpip_mac_fcs.cpp
HEADERS += aosk_checksum_tcpip_mac_fcs.h

include($$_PRO_FILE_PWD_/../../../projects/phos-plugin-common.pri)
include($$_PRO_FILE_PWD_/../../../projects/phos-plugin-install.pri)

DISTFILES += \
    aosk_checksum_tcpip_mac_fcs.json

copyPlugin(aosk_checksum_tcpip_mac_fcs)
