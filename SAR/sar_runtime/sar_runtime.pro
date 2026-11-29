
TARGET = sar_runtime
CONFIG += c++17 console
CONFIG += force_debug_info
CONFIG -= app_bundle
QT += sql

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

include($$_PRO_FILE_PWD_/../projects/sar-app-install.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-sar.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../DynaModex/projects/sdk-concurrentqueue.pri)
include($$_PRO_FILE_PWD_/../../DynaModex/projects/sdk-clapack.pri)

include($$_PRO_FILE_PWD_/../../DynaModex/projects/phos-plugin-common.pri)
include($$_PRO_FILE_PWD_/../../DynaModex/projects/sdk-gaeacomm.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-gaeactor-utils.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-libcurl.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-libopenssl.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-redis++1_3_12.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-hiredis103.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-easyprofiler.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-loggingservice.pri)



SOURCES += \
        Context/ContextDataRuntime.cpp \
        Context/ProjectorRuntime.cpp \
        Context/hilbert.cpp \
        SAR2Image.cpp \
        SARRuntimeService.cpp \
        main.cpp

copyApp(sar_runtime)

HEADERS += \
    Context/ContextDataRuntime.h \
    Context/ProjectorRuntime.h \
    Context/hilbert.h \
    Context/stl_reader.h \
    SAR2Image.h \
    SARRuntimeService.h
