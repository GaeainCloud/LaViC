QT += core websockets network

TARGET = gaeactor-hub-manager
CONFIG += force_debug_info
CONFIG += c++17 cmdline

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

include($$_PRO_FILE_PWD_/../../projects/sdk-gaeaobject.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeacomm.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-sensorcluster.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-redis++1_3_12.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-easyprofiler.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-tinyxml2-9_0_0.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-fastrtps.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-sqlite-orm.pri)
include($$_PRO_FILE_PWD_/../../projects/gui-app-install.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-ecal_5.12.4.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-hiredis103.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-transmit.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-utils.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-loggingservice.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-crashservice.pri)
include($$_PRO_FILE_PWD_/../../projects/phos-plugin-common.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-oatpp-1.3.0.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-libcurl.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-libzlib.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-libopenssl.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-libuWS.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-libWebsocketpp.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-spline.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-exprtk.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-instagent.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-utils-location.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-environment.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-sqlite-orm.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-onetbb_2021.13.0.pri)
SOURCES += \
        $$_PRO_FILE_PWD_/httpserver/ErrorHandler.cpp \
        $$_PRO_FILE_PWD_/httpserver/service/AgentService.cpp \
        $$_PRO_FILE_PWD_/httpserver.cpp \
        gaeactor_hub_manager.cpp \
        main.cpp \
        review_manager.cpp


HEADERS += \
    $$_PRO_FILE_PWD_/httpserver/HttpServerComponent.hpp \
    $$_PRO_FILE_PWD_/httpserver/ErrorHandler.hpp \
    $$_PRO_FILE_PWD_/httpserver/SwaggerComponent.hpp \
    $$_PRO_FILE_PWD_/httpserver/controller/StaticController.hpp \
    $$_PRO_FILE_PWD_/httpserver/controller/AgentController.hpp \
    $$_PRO_FILE_PWD_/httpserver/dto/StatusDto.hpp \
    $$_PRO_FILE_PWD_/httpserver/dto/AgentDto.hpp \
    $$_PRO_FILE_PWD_/httpserver/service/AgentService.hpp \
    $$_PRO_FILE_PWD_/httpserver/handler.h \
    $$_PRO_FILE_PWD_/httpserver.h \
    gaeactor_hub_manager.h \
    review_manager.h

win32: {
include($$_PRO_FILE_PWD_/../../projects/sdk-google_breakpad.pri)
QMAKE_CXXFLAGS += /bigobj
}

unix {
include($$_PRO_FILE_PWD_/../../projects/sdk-genginecore.pri)
include($$_PRO_FILE_PWD_/../../projects/phos-plugin-common.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeavariable.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-propagator.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaingraph.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-freqdist.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-commcluster.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-demservice-standalone.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-geos-3.11.2.pri)
}

copyApp(gaeactor-hub-manager)

