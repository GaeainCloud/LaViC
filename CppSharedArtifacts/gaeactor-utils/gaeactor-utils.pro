QT = core network

CONFIG += c++17

TARGET = gaeactor-utils
DEFINES += GAEACTOR_UTILS_LIBRARY
CONFIG += force_debug_info

TEMPLATE = lib
CONFIG -= app_bundle

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

DEFINES += BUILD_WITH_EASY_PROFILER
DEFINES += WIN32_LEAN_AND_MEAN

include($$_PRO_FILE_PWD_/../projects/sdk-easyprofiler.pri)
include($$_PRO_FILE_PWD_/../projects/dynamic-lib-install.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-loggingservice.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-hiredis103.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-libuv.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-redis++1_3_12.pri)

include($$_PRO_FILE_PWD_/../projects/sdk-libevent.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-libopenssl.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-libcurl.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-libuWS.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-libzlib.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-libWebsocketpp.pri)

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

HEADERS += \
    $$PWD/gaeactor_utils_define.h \
    $$PWD/gaeactor_utils_global.h \
    $$PWD/base_define.h \
    $$PWD/head_define.h \
    $$PWD/transformdata_define.h \
    $$PWD/internal_transformdata_define.h \
    $$PWD/ProjectionEPSG3857.h \
    $$PWD/src/algorithm/ConvexHull.h \
    $$PWD/src/algorithm/ConvexPoint.h \
    $$PWD/src/algorithm/ConvexPointSet.h \
    $$PWD/src/algorithm/HullFinder.h \
    $$PWD/src/algorithm/Vector2.hpp \
    $$PWD/src/algorithm/Vector2.inl \
    $$PWD/src/algorithm/basics.h \
    $$PWD/src/algorithm/utils.h \
    $$PWD/src/OriginalDateTime.h \
    $$PWD/src/OriginalDynamicBuffer.h \
    $$PWD/src/OriginalMutex.h \
    $$PWD/src/OriginalThread.h \
    KlusterWebSocketClient.h \
    KlusterWebSocketServer.h \
    ProcessHelper.h \
    StrDef.h \
    TaskThreadPool.h \
    eventdriver.h \
    httpclientinstance.h \
    redisconnector.h \
    redisdata.h \
    redismanager.h \
    runningmodeconfig.h \
    settingsconfig.h \
    snowflake.h \
    src/OriginalDir.h \
    src/OriginalFile.h \
    src/OriginalFileMMAP.h \
    src/OriginalPlatform.h \
    src/algorithm/Dijkstra.h \
    src/storage/Components/BaseDef.h \
    src/storage/Components/OriginalByteArray.h \
    src/storage/Input/OriginalDataInputBase.h \
    src/storage/Input/OriginalDataInputFile.h \
    src/storage/Input/OriginalDataReadBase.h \
    src/storage/Input/OriginalDataReadManager.h \
    src/storage/Input/OriginalDataReadV1.h \
    src/storage/OriginalDataInputManager.h \
    src/storage/OriginalDataOutputManager.h \
    src/storage/Output/OriginalDataOutputBase.h \
    src/storage/Output/OriginalDataOutputFile.h \
    src/storage/Output/OriginalDataStorageBase.h \
    src/storage/Output/OriginalDataStorageManager.h \
    src/storage/Output/OriginalDataStorageV1.h

SOURCES += \
    $$PWD/ProjectionEPSG3857.cpp \
    $$PWD/src/OriginalDateTime.cpp \
    $$PWD/src/algorithm/ConvexHull.cpp \
    $$PWD/src/algorithm/ConvexPoint.cpp \
    $$PWD/src/algorithm/ConvexPointSet.cpp \
    $$PWD/src/algorithm/HullFinder.cpp \
    $$PWD/src/algorithm/basics.cpp \
    $$PWD/src/algorithm/utils.cpp \
    $$PWD/src/OriginalDynamicBuffer.cpp \
    $$PWD/src/OriginalMutex.cpp \
    $$PWD/src/OriginalThread.cpp \
    KlusterWebSocketClient.cpp \
    KlusterWebSocketServer.cpp \
    ProcessHelper.cpp \
    TaskThreadPool.cpp \
    eventdriver.cpp \
    httpclientinstance.cpp \
    redisconnector.cpp \
    redisdata.cpp \
    redismanager.cpp \
    runningmodeconfig.cpp \
    settingsconfig.cpp \
    snowflake.cpp \
    src/OriginalDir.cpp \
    src/OriginalFile.cpp \
    src/OriginalFileMMAP.cpp \
    src/algorithm/Dijkstra.cpp \
    src/storage/Components/OriginalByteArray.cpp \
    src/storage/Input/OriginalDataInputBase.cpp \
    src/storage/Input/OriginalDataInputFile.cpp \
    src/storage/Input/OriginalDataReadBase.cpp \
    src/storage/Input/OriginalDataReadManager.cpp \
    src/storage/Input/OriginalDataReadV1.cpp \
    src/storage/OriginalDataInputManager.cpp \
    src/storage/OriginalDataOutputManager.cpp \
    src/storage/Output/OriginalDataOutputBase.cpp \
    src/storage/Output/OriginalDataOutputFile.cpp \
    src/storage/Output/OriginalDataStorageBase.cpp \
    src/storage/Output/OriginalDataStorageManager.cpp \
    src/storage/Output/OriginalDataStorageV1.cpp

win32: {
LIBS += -ladvapi32
}


copyDynamicLibrary(gaeactor-utils)
