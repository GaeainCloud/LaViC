
TARGET = heightevent
TEMPLATE = lib
CONFIG += c++17 console
CONFIG += force_debug_info
CONFIG -= app_bundle
QT += sql

DEFINES += HeightEvent_EXPORT_LIBRARY

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-utils.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-armadillo.pri)
#include($$_PRO_FILE_PWD_/../../projects/sdk-instagent.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-exprtk.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-spline.pri)
include($$_PRO_FILE_PWD_/../../projects/dynamic-lib-install.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-fastrtps.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-sqlite-orm.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeavariable.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeacomm.pri)

copyDynamicLibrary(heightevent)

HEADERS += \
    HeightEventCommon.h \
    HeightEventFactory.h \
    HeightEventPlugins.h \
    HeightEvent.h \
    HeightEventBase.h \
    HeightEventInterface.h \
    HeightEvent_export_globals.h

SOURCES += \
    HeightEventCommon.cpp \
    HeightEventFactory.cpp \
    HeightEvent.cpp \
    HeightEventBase.cpp

