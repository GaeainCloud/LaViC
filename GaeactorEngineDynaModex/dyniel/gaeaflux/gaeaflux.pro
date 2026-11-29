
TARGET = gaeaflux
TEMPLATE = lib
CONFIG += c++17 console
CONFIG += force_debug_info
CONFIG -= app_bundle
QT += sql

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

DEFINES += DOXYGEN_SHOULD_SKIP_THIS

SOURCES += \
        GaeaFlux.cpp \

DEFINES += GAEAFLUX_EXPORT_LIBRARY

DEFINES += USE_COMM_SIMPLE_QHASH
#DEFINES += USE_COMM_LAN_REDIS

#DEFINES += USE_FASTRTPS_DDS
DEFINES += USE_SIMPLE_QT_SIGSLOT

include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-transmit.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-utils.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-h3.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-armadillo.pri)
#include($$_PRO_FILE_PWD_/../../projects/sdk-instagent.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-exprtk.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-spline.pri)
include($$_PRO_FILE_PWD_/../../projects/dynamic-lib-install.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-fastrtps.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-sqlite-orm.pri)
include($$(DYNAMODEX_ROOT)/projects/phos-plugin-common.pri)
include($$(DYNAMODEX_ROOT)/projects/sdk-genginecore.pri)

copyDynamicLibrary(gaeaflux)

HEADERS += \
    GaeaFlux.h \
    GaeaFluxGlobals.h \
    gaeaflux_export_global.h \
