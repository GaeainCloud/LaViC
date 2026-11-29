
TARGET = gaeacomm
TEMPLATE = lib
CONFIG += c++17 console
CONFIG += force_debug_info
CONFIG -= app_bundle
QT += sql


win32:QMAKE_CXXFLAGS += /bigobj
# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

DEFINES += DOXYGEN_SHOULD_SKIP_THIS
DEFINES += BUILD_WITH_EASY_PROFILER


SOURCES += \
        AgentContacts.cpp \
        CommChannel.cpp \
        ConnectionChannels.cpp \
        ConnectionGraph.cpp \
        ConnectionRedis.cpp \
        GaeaComm.cpp \
        CommString.cxx \
        CommStringPubSubTypes.cxx \
        CommDouble.cxx \
        CommDoublePubSubTypes.cxx

DEFINES += GAEACOMM_EXPORT_LIBRARY

DEFINES += USE_COMM_SIMPLE_QHASH
#DEFINES += USE_COMM_LAN_REDIS

#DEFINES += USE_FASTRTPS_DDS
DEFINES += USE_SIMPLE_QT_SIGSLOT


include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-utils.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-armadillo.pri)
#include($$_PRO_FILE_PWD_/../../projects/sdk-instagent.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-exprtk.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-spline.pri)
include($$_PRO_FILE_PWD_/../../projects/dynamic-lib-install.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-fastrtps.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-sqlite-orm.pri)
include($$_PRO_FILE_PWD_/../../projects/phos-plugin-common.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-genginecore.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-ecal_5.12.4.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-onetbb_2021.13.0.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-loggingservice.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-easyprofiler.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-comm.pri)


DEFINES += USING_COMMCLUSTERSERVICE_EXPORT_LIB
#include($$_PRO_FILE_PWD_/../../projects/sdk-commclusterservice.pri)

#contains(DEFINES, USING_COMMCLUSTERSERVICE_EXPORT_LIB) {
#include($$_PRO_FILE_PWD_/../../projects/sdk-onetbb_2021.13.0.pri)

#include($$_PRO_FILE_PWD_/../../projects/sdk-libuv.pri)
#include($$_PRO_FILE_PWD_/../../projects/sdk-libevent.pri)
#include($$_PRO_FILE_PWD_/../../projects/sdk-commcluster.pri)
#include($$_PRO_FILE_PWD_/../../projects/sdk-concurrentqueue.pri)
#include($$_PRO_FILE_PWD_/../../projects/sdk-loggingservice.pri)
#}
#else {
#}

copyDynamicLibrary(gaeacomm)

HEADERS += \
    AgentContacts.h \
    CommChannel.h \
    ConnectionChannels.h \
    ConnectionGraph.h \
    ConnectionRedis.h \
    GaeaComm.h \
    GaeaCommGlobals.h \
    gaeacomm_export_global.h \
    CommString.h \
    CommStringPubSubTypes.h \
    CommDouble.h \
    CommDoublePubSubTypes.h
