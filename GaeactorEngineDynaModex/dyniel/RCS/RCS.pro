
TARGET = RCS
TEMPLATE = lib
CONFIG += c++17 console
CONFIG += force_debug_info
CONFIG -= app_bundle
QT += sql

DEFINES += RCS_EXPORT_LIBRARY

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

include($$_PRO_FILE_PWD_/../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeavariable.pri)
include($$_PRO_FILE_PWD_/../../projects/dynamic-lib-install.pri)

copyDynamicLibrary(RCS)

HEADERS += \
    RCSCommon.h \
    RCSFactory.h \
    RCSPlugins.h \
    RCS.h \
    RCSBase.h \
    RCSInterface.h \
    RCS_export_globals.h

SOURCES += \
    RCSCommon.cpp \
    RCSFactory.cpp \
    RCS.cpp \
    RCSBase.cpp

