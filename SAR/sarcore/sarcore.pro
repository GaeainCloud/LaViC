

TARGET = sarcore
TEMPLATE = lib
DEFINES += SAR_LIBRARY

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

# MSVC 编译器的 OpenMP 编译选项
win32: {
QMAKE_CXXFLAGS += /openmp
QMAKE_LFLAGS += /openmp
}

include($$_PRO_FILE_PWD_/../projects/sar-dynamic-lib-install.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../DynaModex/projects/sdk-concurrentqueue.pri)
include($$_PRO_FILE_PWD_/../../DynaModex/projects/sdk-clapack.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-loggingservice.pri)

copyDynamicLibrary(sarcore)

HEADERS += \
    SARCore.h \
    SARParameters.h \
    Utilities.h \
    sar_export_globals.h

SOURCES += \
    SARCore.cpp \
    SARParameters.cpp \
    Utilities.cpp

