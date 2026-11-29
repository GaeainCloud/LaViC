
TARGET = commcluster
TEMPLATE = lib
CONFIG += c++17 console
CONFIG += force_debug_info
CONFIG -= app_bundle
QT += sql

DEFINES += COMMCLUSTER_EXPORT_LIBRARY

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-utils.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-armadillo.pri)
#include($$_PRO_FILE_PWD_/../../projects/sdk-instagent.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-exprtk.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-spline.pri)
include($$_PRO_FILE_PWD_/../../projects/dynamic-lib-install.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-fastrtps.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-sqlite-orm.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeavariable.pri)
#include($$_PRO_FILE_PWD_/../../projects/sdk-gaeacomm.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-concurrentqueue.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-ecal_5.12.4.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-redis++1_3_12.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-libuv.pri)
include($$_PRO_FILE_PWD_/../../projects/phos-plugin-common.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-genginecore.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-rapidjson.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-phoscore.pri)

copyDynamicLibrary(commcluster)

HEADERS += \
    CommClusterCommon.h \
    CommClusterFactory.h \
    CommClusterPlugins.h \
    CommStack.h \
    CommStack1DataLink.h \
    CommStack1DataLinkBase.h \
    CommStack1DataLinkInterface.h \
    CommStack2Network.h \
    CommStack2NetworkBase.h \
    CommStack2NetworkInterface.h \
    CommStack3Transfer.h \
    CommStack3TransferBase.h \
    CommStack3TransferInterface.h \
    CommStack4Application.h \
    CommStack4ApplicationBase.h \
    CommStack4ApplicationInterface.h \
    CommStackGlobals.h \
    CommStackPluginBase.h \
    CommStackSettings.h \
    commcluster_export_globals.h \
    ferber_queue.h

SOURCES += \
    CommClusterCommon.cpp \
    CommClusterFactory.cpp \
    CommStack.cpp \
    CommStack1DataLink.cpp \
    CommStack1DataLinkBase.cpp \
    CommStack2Network.cpp \
    CommStack2NetworkBase.cpp \
    CommStack3Transfer.cpp \
    CommStack3TransferBase.cpp \
    CommStack4Application.cpp \
    CommStack4ApplicationBase.cpp \
    CommStackPluginBase.cpp \
    CommStackSettings.cpp \
    ferber_queue.cpp

