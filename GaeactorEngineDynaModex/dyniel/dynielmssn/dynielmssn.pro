
TARGET = dynielmssn
TEMPLATE = lib
DEFINES += DYNIELMSSN_LIBRARY
CONFIG += force_debug_info
CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    DynielConfigs.cpp \
    DynielMssn.cpp \
    DynielMssnCommon.cpp \
    DynielStatePool.cpp

HEADERS += \
    DynielConfigs.h \
    DynielConfigsConstants.h \
    DynielMssn.h \
    DynielMssnCommon.h \
    DynielStatePool.h \
    dynielmssn_global.h

include($$_PRO_FILE_PWD_/../../projects/phos-plugin-common.pri)
include($$_PRO_FILE_PWD_/../../projects/dynamic-lib-install.pri)
include($$_PRO_FILE_PWD_/../../projects/dynamodex-3rd-libhv.pri)
#include($$_PRO_FILE_PWD_/../../projects/dynamodex-3rd-cpptime.pri)

win32 {

DEFINES  -= UNICODE
DEFINES  += UMBCS

}

unix {

LIBS += -lGL

}

copyDynamicLibrary(dynielmssn)
