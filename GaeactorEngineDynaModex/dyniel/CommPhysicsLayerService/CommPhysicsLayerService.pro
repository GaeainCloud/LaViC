QT = core
QT += websockets network

TARGET = CommPhysicsLayerService
CONFIG += force_debug_info
CONFIG += c++17 cmdline

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

DEFINES += BUILD_WITH_EASY_PROFILER

#DEFINES += USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB

contains(DEFINES, USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB) {
    DEFINES += COMMPHYSICALLAYERSERVICELIBRARY
    TEMPLATE = lib
    CONFIG -= app_bundle
include($$_PRO_FILE_PWD_/../../projects/dynamic-lib-install.pri)
copyDynamicLibrary(CommPhysicsLayerService)
} else{
include($$_PRO_FILE_PWD_/../../projects/gui-app-install.pri)
copyApp(CommPhysicsLayerService)
}

include($$_PRO_FILE_PWD_/../../projects/sdk-gaeaobject.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-armadillo.pri)
#include($$_PRO_FILE_PWD_/../../projects/sdk-gaeacomm.pri)
#include($$_PRO_FILE_PWD_/../../projects/sdk-sensorcluster.pri)
#include($$_PRO_FILE_PWD_/../../projects/sdk-commcluster.pri)
#include($$_PRO_FILE_PWD_/../../projects/sdk-tinyxml2-9_0_0.pri)
#include($$_PRO_FILE_PWD_/../../projects/sdk-fastrtps.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-sqlite-orm.pri)
include($$_PRO_FILE_PWD_/../../projects/gui-app-install.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-gaeavariable.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-commcluster.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-demservice-standalone.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-easyprofiler.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-tinyxml2-9_0_0.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-fastrtps.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-hiredis103.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-loggingservice.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-crashservice.pri)
include($$_PRO_FILE_PWD_/../../projects/phos-plugin-common.pri)

win32: {
include($$_PRO_FILE_PWD_/../../projects/sdk-google_breakpad.pri)
}
include($$_PRO_FILE_PWD_/../../projects/sdk-genginecore.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-libevent.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-libuv.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-libevent.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-utils.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-utils-location.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-comm.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeacomm.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-libcurl.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-libopenssl.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-instagent.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-redis++1_3_12.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-hiredis103.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-ecal_5.12.4.pri)
#include($$_PRO_FILE_PWD_/../../projects/sdk-CXXGraph-3.0.0.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-commcluster.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-gaingraph.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-freqdist.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-propagator.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-radionoiseservice.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-geos.pri)


unix {
include($$_PRO_FILE_PWD_/../../projects/sdk-onetbb_2021.13.0.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-geos-3.11.2.pri)

}


SOURCES += \
        CommPhysicalLayerServiceManager.cpp \
        CommPhysicsLayerService_interface.cpp \
        main.cpp



HEADERS += \
    CommPhysicalLayerServiceManager.h \
    CommPhysicsLayerService_global.h \
    CommPhysicsLayerService_interface.h \
    eventdriverparamdefine.h
