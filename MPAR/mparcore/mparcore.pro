

TARGET = mparcore
TEMPLATE = lib
DEFINES += MPAR_LIBRARY

CONFIG += force_debug_info
CONFIG += c++17
CONFIG -= app_bundle

# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0


include($$_PRO_FILE_PWD_/../projects/mpar-dynamic-lib-install.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../DynaModex/projects/sdk-concurrentqueue.pri)
include($$_PRO_FILE_PWD_/../../DynaModex/projects/sdk-clapack.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-loggingservice.pri)

HEADERS += \
    BeamArrangeData.h \
    MPARGlobals.h \
    ParameterSettings/EchoParams.h \
    ParameterSettings/JamParams.h \
    ParameterSettings/MPARParam.h \
    RuntimeObjects/MPARRuntime.h \
    ParameterSettings/SimEnvironment.h \
    RuntimeObjects/BeamEventSingleton.h \
    RuntimeObjects/RadarExecutionResult.h \
    RuntimeObjects/RadarExecutionResultSingleton.h \
    RuntimeObjects/RouteFusionSingleton.h \
    RuntimeObjects/ScheduleEventSingleton.h \
    Utilities/CoordTrans.h \
    Utilities/RadarEquations.h \
    Utilities/Utilities.h \
    Utilities/base.h \
    Utilities/window.h \
    mpar_export_globals.h

SOURCES += \
    BeamArrangeData.cpp \
    ParameterSettings/EchoParams.cpp \
    ParameterSettings/JamParams.cpp \
    ParameterSettings/MPARParam.cpp \
    RuntimeObjects/MPARRuntime.cpp \
    ParameterSettings/SimEnvironment.cpp \
    RuntimeObjects/BeamEventSingleton.cpp \
    RuntimeObjects/RadarExecutionResult.cpp \
    RuntimeObjects/RadarExecutionResultSingleton.cpp \
    RuntimeObjects/RouteFusionSingleton.cpp \
    RuntimeObjects/ScheduleEventSingleton.cpp \
    Utilities/CoordTrans.cpp \
    Utilities/RadarEquations.cpp \
    Utilities/Utilities.cpp

copyDynamicLibrary(mparcore)

