
TARGET = dynielcore
TEMPLATE = lib
DEFINES += DYNIELCORE_LIBRARY
CONFIG += force_debug_info
CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    DTOs/DynielCoreDTOBase.cpp \
    DTOs/DynielCoreHeartbeat.cpp \
    DTOs/DynielCoreInitDTO.cpp \
    DTOs/DynielCoreMonitorVarsDTO.cpp \
    DTOs/DynielCorePosAtt.cpp \
    DTOs/DynielCorePositionPickDTO.cpp \
    DTOs/DynielCoreStartDTO.cpp \
    DTOs/DynielCoreStopDTO.cpp \
    DTOs/DynielCoreVarSetDTO.cpp \
    DynielCore.cpp

HEADERS += \
    DTOs/DynielCoreDTOBase.h \
    DTOs/DynielCoreDTOGlobals.h \
    DTOs/DynielCoreHeartbeat.h \
    DTOs/DynielCoreInitDTO.h \
    DTOs/DynielCoreMonitorVarsDTO.h \
    DTOs/DynielCorePosAtt.h \
    DTOs/DynielCorePositionPickDTO.h \
    DTOs/DynielCoreStartDTO.h \
    DTOs/DynielCoreStopDTO.h \
    DTOs/DynielCoreVarSetDTO.h \
    DynielCoreGlobals.h \
    builtin_typeid_types.h \
    dynielcore_global.h \
    DynielCore.h \
    matlabModelInterface.h \
    rtwtypes.h


#message($$(MATLAB_SIMULINK_ROOT))

include($$_PRO_FILE_PWD_/../../projects/dynamic-lib-install.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-matlab.pri)

win32 {

DEFINES  -= UNICODE
DEFINES  += UMBCS

}

unix {

LIBS += -lGL

}

copyDynamicLibrary(dynielcore)
