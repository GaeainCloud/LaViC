# phos-core 配置
project(phos-core VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/libarmadillo.cmake)
include(${CMAKE_DIR}/librapidjson.cmake)

#file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
#file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)

include_directories(./plugin-core)
include_directories(./core)
include_directories(./core/frame)
include_directories(./core/frame/definitions)
include_directories(./core/frame/instances)
include_directories(./common)
include_directories(./jsonschema)
include_directories(./globals)


set(SRCS_H 
    ${CMAKE_CURRENT_SOURCE_DIR}/aosk_core_export_global.h
    ${CMAKE_CURRENT_SOURCE_DIR}/common/AosKernelCommon.h
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/definitions/CheckSumSettings.h
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/definitions/Filler.h
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/definitions/FillerInferrerGeneral.h
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/definitions/FillerRepeater.h
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/definitions/FrameEngineCore.h
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/definitions/FrameRuntimeGenerator.h
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/definitions/InterfaceItem.h
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/definitions/LocalSeq.h
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/definitions/ParamSugar.h
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/definitions/ParamValuePack.h
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/definitions/ParameterDef.h
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/definitions/ParameterEnumSet.h
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/definitions/fillers.h
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/instances/ParameterParcel.h
    ${CMAKE_CURRENT_SOURCE_DIR}/core/kernel/KernelEnginePool.h
    ${CMAKE_CURRENT_SOURCE_DIR}/core/kernel/SeqSingleton.h
    ${CMAKE_CURRENT_SOURCE_DIR}/jsonschema/JsonSchemaValidator.h
    ${CMAKE_CURRENT_SOURCE_DIR}/phos_core_export_global.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugin-core/CheckSum.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugin-core/CheckSumBase.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugin-core/CheckSumInterface.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugin-core/PluginBase.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugin-core/PluginConfig.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugin-core/PluginConfigCore.h)

set(SRCS_CPP 
    ${CMAKE_CURRENT_SOURCE_DIR}/common/AosKernelCommon.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/definitions/CheckSumSettings.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/definitions/Filler.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/definitions/FillerInferrerGeneral.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/definitions/FillerRepeater.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/definitions/FrameEngineCore.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/definitions/FrameRuntimeGenerator.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/definitions/InterfaceItem.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/definitions/LocalSeq.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/definitions/ParamSugar.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/definitions/ParamValuePack.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/definitions/ParameterDef.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/definitions/ParameterEnumSet.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/core/frame/instances/ParameterParcel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/core/kernel/KernelEnginePool.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/core/kernel/SeqSingleton.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/jsonschema/JsonSchemaValidator.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugin-core/CheckSum.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugin-core/CheckSumBase.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugin-core/PluginBase.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugin-core/PluginConfig.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugin-core/PluginConfigCore.cpp)

add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})


find_package(Qt5 COMPONENTS Network REQUIRED)

set(QT_INCLUDES
    ${Qt5Network_INCLUDE_DIRS})

include_directories(${QT_INCLUDES})
set(QT_LIBRARIES
    Qt5::Network)

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES})

target_compile_definitions(${PROJECT_NAME} PRIVATE PHOS_CORE_LIBRARY UNICODE _UNICODE BUILD_WITH_EASY_PROFILER )

# install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/gengine/${PROJECT_NAME}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")