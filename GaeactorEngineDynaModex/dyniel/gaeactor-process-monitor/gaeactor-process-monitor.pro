QT       += core

TARGET = gaeactor-process-monitor
CONFIG += c++17
CONFIG += force_debug_info
CONFIG -= app_bundle

CONFIG += console
# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0
DEFINES += H5_BUILT_AS_DYNAMIC_LIB


SOURCES += \
    $$_PRO_FILE_PWD_/httpserver/ErrorHandler.cpp \
    $$_PRO_FILE_PWD_/httpserver/service/AgentService.cpp \
    $$_PRO_FILE_PWD_/httpserver.cpp \
    DataBaseSaveManager.cpp \
    Hdf5SaveHandle.cpp \
    TaskFlowManager.cpp \
    gaeactor-process-monitor.cpp \
    main.cpp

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
    DataBaseSaveManager.h \
    Hdf5SaveHandle.h \
    TaskFlowManager.h \
    datadefine.h \
    gaeactor-process-monitor.h \




# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target


include($$_PRO_FILE_PWD_/../../projects/sdk-tinyxml2-9_0_0.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-fastrtps.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-utils.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-comm.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeacomm.pri)
include($$_PRO_FILE_PWD_/../../projects/gui-app-install.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-loggingservice.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-redis++1_3_12.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-hiredis103.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-easyprofiler.pri)
include($$_PRO_FILE_PWD_/../../projects/phos-plugin-common.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-ecal_5.12.4.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-libuv.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-libcurl.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-libopenssl.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-oatpp-1.3.0.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-sqlite-orm.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-onetbb_2021.13.0.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-taskflow-3.7.0.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-genginecore.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-instagent.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-spline.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-exprtk.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-geos-3.11.2.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-gaingraph.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-freqdist.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-propagator.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-demservice-standalone.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-utils-location.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-crashservice.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-chaiscript.pri)
win32 {
include($$_PRO_FILE_PWD_/../../projects/sdk-HDF5-1.13.0.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-google_breakpad.pri)
DEFINES += WIN32_LEAN_AND_MEAN
}

unix {
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeavariable.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeaobject.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-commcluster.pri)
}

copyApp(gaeactor-process-monitor)
