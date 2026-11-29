

#DEFINES += USING_GUI_SHOW

contains(DEFINES, USING_GUI_SHOW){
QT       += core gui opengl
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

DEFINES += USING_QT_OPENGL_FUNCTION
DEFINES += USING_SHADER
TARGET = Deconflictor-gui
}
else{
QT += core
CONFIG -= app_bundle
TARGET = Deconflictor
}


CONFIG += c++17 console
CONFIG += force_debug_info
# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0




DEFINES += BUILD_WITH_EASY_PROFILER

include($$_PRO_FILE_PWD_/../../gaeactor/projects/gui-app-install.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-gaeactor-utils.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-gaeactor-utils-location.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-gaeactor-environment-ex.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-oatpp-1.3.0.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-loggingservice.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-libglm.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-sqlite-orm.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-crashservice.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-easyprofiler.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-onetbb_2021.13.0.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-geos-3.11.2.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-gdal-3.7.0.pri)
win32: {
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-google_breakpad.pri)
contains(DEFINES, USING_GUI_SHOW){
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-gaeactor-presentation.pri)
}
}

unix {
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-libcurl.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-libopenssl.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-redis++1_3_12.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-libuv.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-libzlib.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-libuWS.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-hiredis103.pri)
}


SOURCES += \
    $$_PRO_FILE_PWD_/../Deconflictor-gui/ConcurrentHashMapManager.cpp \
    $$_PRO_FILE_PWD_/../Deconflictor-gui/main.cpp \
    $$_PRO_FILE_PWD_/../Deconflictor-gui/mainwindow.cpp \
    $$_PRO_FILE_PWD_/../Deconflictor-gui/httpserver/httpserver/ErrorHandler.cpp \
    $$_PRO_FILE_PWD_/../Deconflictor-gui/httpserver/httpserver/service/AgentService.cpp \
    $$_PRO_FILE_PWD_/../Deconflictor-gui/httpserver/httpserver.cpp \

HEADERS += \
    $$_PRO_FILE_PWD_/../Deconflictor-gui/ConcurrentHashMapManager.h \
    $$_PRO_FILE_PWD_/../Deconflictor-gui/mainwindow.h \
    $$_PRO_FILE_PWD_/../Deconflictor-gui/httpserver/httpserver/HttpServerComponent.hpp \
    $$_PRO_FILE_PWD_/../Deconflictor-gui/httpserver/httpserver/ErrorHandler.hpp \
    $$_PRO_FILE_PWD_/../Deconflictor-gui/httpserver/httpserver/SwaggerComponent.hpp \
    $$_PRO_FILE_PWD_/../Deconflictor-gui/httpserver/httpserver/controller/StaticController.hpp \
    $$_PRO_FILE_PWD_/../Deconflictor-gui/httpserver/httpserver/controller/UserController.hpp \
    $$_PRO_FILE_PWD_/../Deconflictor-gui/httpserver/httpserver/dto/StatusDto.hpp \
    $$_PRO_FILE_PWD_/../Deconflictor-gui/httpserver/httpserver/dto/UserDto.hpp \
    $$_PRO_FILE_PWD_/../Deconflictor-gui/httpserver/httpserver/service/UserService.hpp \
    $$_PRO_FILE_PWD_/../Deconflictor-gui/httpserver/httpserver/handler.h \
    $$_PRO_FILE_PWD_/../Deconflictor-gui/httpserver/httpserver.h \
    $$_PRO_FILE_PWD_/../Deconflictor-gui/httpserver/httpserver/controller/AgentController.hpp \
    $$_PRO_FILE_PWD_/../Deconflictor-gui/httpserver/httpserver/dto/AgentDto.hpp \
    $$_PRO_FILE_PWD_/../Deconflictor-gui/httpserver/httpserver/dto/PageDto.hpp \
    $$_PRO_FILE_PWD_/../Deconflictor-gui/httpserver/httpserver/service/AgentService.hpp \
    $$_PRO_FILE_PWD_/../Deconflictor-gui/params_define.h

contains(DEFINES, USING_GUI_SHOW){
FORMS += \
    mainwindow.ui
}

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

contains(DEFINES, USING_GUI_SHOW){
copyApp(Deconflictor-gui)
}
else
{
copyApp(Deconflictor)
}

