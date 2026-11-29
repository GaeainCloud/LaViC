# sensorcluster 配置
project(sensorcluster VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/sdk.cmake)
include(${CMAKE_DIR}/lib3rd.cmake)

#file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
#file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)

set(SRCS_H 
    ${CMAKE_CURRENT_SOURCE_DIR}/SensorCluster.h
    ${CMAKE_CURRENT_SOURCE_DIR}/SensorClusterBase.h
    ${CMAKE_CURRENT_SOURCE_DIR}/SensorClusterCommon.h
    ${CMAKE_CURRENT_SOURCE_DIR}/SensorClusterFactory.h
    ${CMAKE_CURRENT_SOURCE_DIR}/SensorClusterInterface.h
    ${CMAKE_CURRENT_SOURCE_DIR}/SensorClusterPlugins.h
    ${CMAKE_CURRENT_SOURCE_DIR}/SensorFusionUnit.h
    ${CMAKE_CURRENT_SOURCE_DIR}/SensorFusionUnitBase.h
    ${CMAKE_CURRENT_SOURCE_DIR}/SensorFusionUnitFactory.h
    ${CMAKE_CURRENT_SOURCE_DIR}/SensorFusionUnitInterface.h
    ${CMAKE_CURRENT_SOURCE_DIR}/sensorcluster_export_globals.h)

set(SRCS_CPP     
    ${CMAKE_CURRENT_SOURCE_DIR}/SensorCluster.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/SensorClusterBase.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/SensorClusterCommon.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/SensorClusterFactory.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/SensorFusionUnit.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/SensorFusionUnitBase.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/SensorFusionUnitFactory.cpp)


add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES}
                        ${SDK_LIBRARIES}
                        ${LIB3RD_LIBRARIES}
                        ${sdk_gaeavariable}
                        ${sdk_gaeacomm}                        
                        ${sdk_gaingraph}
                        ${sdk_propagator}
                        ${sdk_freqdist}
                        ${sdk_instagent})

target_compile_definitions(${PROJECT_NAME} PRIVATE SENSORCLUSTER_EXPORT_LIBRARY UNICODE _UNICODE)

# install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/dyniel/${PROJECT_NAME}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")

