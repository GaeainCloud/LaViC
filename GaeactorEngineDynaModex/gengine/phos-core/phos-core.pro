#-------------------------------------------------
#
# Project created by QtCreator 2019-06-05T15:37:01
#
#-------------------------------------------------

QT       += network websockets
QT       -= gui

TARGET = phos-core
DEFINES += PHOS_CORE_LIBRARY
TEMPLATE = lib
CONFIG += c++17
CONFIG += force_debug_info

# The following define makes your compiler emit warnings if you use
# any feature of Qt which has been marked as deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# https://doc.qt.io/qt-5/qfloat16.html
DEFINES += QT_NO_FLOAT16_OPERATORS

DEFINES += BUILD_WITH_EASY_PROFILER

include($$_PRO_FILE_PWD_/../../projects/sdk-rapidjson.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../projects/dynamic-lib-install.pri)


INCLUDEPATH += $$_PRO_FILE_PWD_/plugin-core
INCLUDEPATH += $$_PRO_FILE_PWD_/core
INCLUDEPATH += $$_PRO_FILE_PWD_/core/frame
INCLUDEPATH += $$_PRO_FILE_PWD_/core/frame/definitions
INCLUDEPATH += $$_PRO_FILE_PWD_/core/frame/instances
INCLUDEPATH += $$_PRO_FILE_PWD_/common
INCLUDEPATH += $$_PRO_FILE_PWD_/jsonschema
INCLUDEPATH += $$_PRO_FILE_PWD_/globals

#INCLUDEPATH += $$_PRO_FILE_PWD_/3rd/rapidjson-1.1.0/include

HEADERS += \
    aosk_core_export_global.h \
    common/AosKernelCommon.h \
    core/frame/definitions/CheckSumSettings.h \
    core/frame/definitions/Filler.h \
    core/frame/definitions/FillerInferrerGeneral.h \
    core/frame/definitions/FillerRepeater.h \
    core/frame/definitions/FrameEngineCore.h \
    core/frame/definitions/FrameRuntimeGenerator.h \
    core/frame/definitions/InterfaceItem.h \
    core/frame/definitions/LocalSeq.h \
    core/frame/definitions/ParamSugar.h \
    core/frame/definitions/ParamValuePack.h \
    core/frame/definitions/ParameterDef.h \
    core/frame/definitions/ParameterEnumSet.h \
    core/frame/definitions/fillers.h \
    core/frame/instances/ParameterParcel.h \
    core/kernel/KernelEnginePool.h \
    core/kernel/SeqSingleton.h \
    jsonschema/JsonSchemaValidator.h \
    phos_core_export_global.h \
    plugin-core/CheckSum.h \
    plugin-core/CheckSumBase.h \
    plugin-core/CheckSumInterface.h \
    plugin-core/PluginBase.h \
    plugin-core/PluginConfig.h \
    plugin-core/PluginConfigCore.h

SOURCES += \
    common/AosKernelCommon.cpp \
    core/frame/definitions/CheckSumSettings.cpp \
    core/frame/definitions/Filler.cpp \
    core/frame/definitions/FillerInferrerGeneral.cpp \
    core/frame/definitions/FillerRepeater.cpp \
    core/frame/definitions/FrameEngineCore.cpp \
    core/frame/definitions/FrameRuntimeGenerator.cpp \
    core/frame/definitions/InterfaceItem.cpp \
    core/frame/definitions/LocalSeq.cpp \
    core/frame/definitions/ParamSugar.cpp \
    core/frame/definitions/ParamValuePack.cpp \
    core/frame/definitions/ParameterDef.cpp \
    core/frame/definitions/ParameterEnumSet.cpp \
    core/frame/instances/ParameterParcel.cpp \
    core/kernel/KernelEnginePool.cpp \
    core/kernel/SeqSingleton.cpp \
    jsonschema/JsonSchemaValidator.cpp \
    plugin-core/CheckSum.cpp \
    plugin-core/CheckSumBase.cpp \
    plugin-core/PluginBase.cpp \
    plugin-core/PluginConfig.cpp \
    plugin-core/PluginConfigCore.cpp

copyDynamicLibrary(phos-core)
