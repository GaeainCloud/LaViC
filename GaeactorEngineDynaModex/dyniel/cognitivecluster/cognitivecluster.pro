
TARGET = cognitivecluster
TEMPLATE = lib
CONFIG += c++17 console
CONFIG += force_debug_info
CONFIG -= app_bundle
QT += sql

DEFINES += COGNITIVECLUSTER_EXPORT_LIBRARY

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-utils.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-clapack.pri)
#include($$_PRO_FILE_PWD_/../../projects/sdk-instagent.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-exprtk.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-spline.pri)
include($$_PRO_FILE_PWD_/../../projects/dynamic-lib-install.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-fastrtps.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-sqlite-orm.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeavariable.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeacomm.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-concurrentqueue.pri)

include($$_PRO_FILE_PWD_/../../projects/phos-plugin-common.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-genginecore.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-rapidjson.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-phoscore.pri)

copyDynamicLibrary(cognitivecluster)

HEADERS += \
    CognitiveBase.h \
    CognitiveClusterGlobals.h \
    CognitiveClusterCommon.h \
    CognitiveClusterFactory.h \
    CognitiveClusterPlugins.h \
    CognitiveEMSigFeature.h \
    CognitiveEMSigFeatureBase.h \
    CognitiveEMSigFeatureInterface.h \
    CognitiveIFF.h \
    CognitiveIFFBase.h \
    CognitiveIFFInterface.h \
    CognitiveKnowledgeGraph.h \
    CognitiveKnowledgeGraphBase.h \
    CognitiveKnowledgeGraphInterface.h \
    CognitiveSWSigFeature.h \
    CognitiveSWSigFeatureBase.h \
    CognitiveSWSigFeatureInterface.h \
    cognitivecluster_export_globals.h

SOURCES += \
    CognitiveBase.cpp \
    CognitiveClusterCommon.cpp \
    CognitiveClusterFactory.cpp \
    CognitiveEMSigFeature.cpp \
    CognitiveEMSigFeatureBase.cpp \
    CognitiveIFF.cpp \
    CognitiveIFFBase.cpp \
    CognitiveKnowledgeGraph.cpp \
    CognitiveKnowledgeGraphBase.cpp \
    CognitiveSWSigFeature.cpp \
    CognitiveSWSigFeatureBase.cpp
