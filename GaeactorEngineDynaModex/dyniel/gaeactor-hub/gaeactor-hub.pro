QT += websockets network
TARGET = gaeactor-hub
CONFIG += c++17 console
CONFIG += force_debug_info
CONFIG -= app_bundle

win32:QMAKE_CXXFLAGS += /bigobj

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0
DEFINES += BUILD_WITH_EASY_PROFILER
win32 {
DEFINES  -= UNICODE
DEFINES  += UMBCS
}

SOURCES += \
    $$_PRO_FILE_PWD_/httpserver/ErrorHandler.cpp \
    $$_PRO_FILE_PWD_/httpserver/service/AgentService.cpp \
    $$_PRO_FILE_PWD_/httpserver.cpp \
    $$_PRO_FILE_PWD_/main.cpp \
    $$_PRO_FILE_PWD_/transmitmanager.cpp \
    InsbookCtrlPacket.cpp \
    InstanceListItem.cpp \
    configmanager.cpp \
    datadriver/agentdatadriver.cpp \
    datadriver/basedatadriver.cpp \
    datadriver/driverpool.cpp \
    datadriver/eventdriverEx.cpp \
    datadriver/phosdatadriver.cpp \
    gaeactor_hub_instance.cpp \
    env/EnvServiceClientHub.cpp \
    transmittool.cpp

HEADERS += \
    datadriver/TaskThreadPoolEx.h \
    datadriver/eventdriverEx.h \
    gaeactor_hub_instance.h \
    httpserver/HttpServerComponent.hpp \
    httpserver/ErrorHandler.hpp \
    httpserver/SwaggerComponent.hpp \
    httpserver/controller/StaticController.hpp \
    httpserver/controller/AgentController.hpp \
    httpserver/dto/StatusDto.hpp \
    httpserver/dto/AgentDto.hpp \
    httpserver/service/AgentService.hpp \
    httpserver/handler.h \
    gaeactorhub_globals.h \
    transmitmanager.h \
    httpserver.h \
    InsbookCtrlPacket.h \
    InstanceListItem.h \
    configmanager.h \
    datadriver/agentdatadriver.h \
    datadriver/basedatadriver.h \
    datadriver/driverpool.h \
    datadriver/eventdriverparamdefine.h \
    datadriver/phosdatadriver.h \
    httpserver/controller/AgentController.hpp \
    httpserver/dto/AgentDto.hpp \
    httpserver/service/AgentService.hpp \
    transmittool.h \
    env/EnvServiceClientHub.h


include($$_PRO_FILE_PWD_/../../projects/sdk-genginecore.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-spline.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-clapack.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-exprtk.pri)
include($$_PRO_FILE_PWD_/../../projects/phos-plugin-common.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-instagent.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-easyprofiler.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-libuv.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-ecal_5.12.4.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-libevent.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-libzlib.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-libuWS.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-libopenssl.pri)
#include($$_PRO_FILE_PWD_/../../projects/sdk-libuSockets.pri)
#include($$_PRO_FILE_PWD_/../../projects/sdk-uWebSockets.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-libWebsocketpp.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-agent-cores.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-agent-sensors.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-interactions.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-auditions.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-event-engine.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-environment.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-transmit.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-utils.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-utils-location.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-comm.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-oatpp-1.3.0.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-phoscore.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-hiredis103.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-loggingservice.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-crashservice.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-tinyxml2-9_0_0.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-fastrtps.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeacomm.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-redis++1_3_12.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-sqlite-orm.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-demservice-standalone.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-commcluster.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-redis++1_3_12.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-CXXGraph-3.0.0.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-onetbb_2021.13.0.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-concurrentqueue.pri)



include($$_PRO_FILE_PWD_/../../projects/sdk-cognitivecluster.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-commcluster.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-cognitiveclusterservice.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-doctrineclusterservice.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-commclusterservice.pri)
#include($$_PRO_FILE_PWD_/../../projects/sdk-sensorclusterservice.pri)
#include($$_PRO_FILE_PWD_/../../projects/sdk-commphysicslayerservice.pri)


include($$_PRO_FILE_PWD_/../../projects/sdk-gaingraph.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-freqdist.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-propagator.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-radionoiseservice.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-chaiscript.pri)

win32: {

include($$_PRO_FILE_PWD_/../../projects/sdk-google_breakpad.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-iceoryx.pri)

SOURCES += drivetimer/TimerDriver.cpp

HEADERS += drivetimer/TimerDriver.h

    LIBS += -lwinmm
}
unix {
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeavariable.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeaobject.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-libcurl.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-libopenssl.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-geos-3.11.2.pri)

}



include($$_PRO_FILE_PWD_/../../projects/gui-app-install.pri)

copyApp(gaeactor-hub)
