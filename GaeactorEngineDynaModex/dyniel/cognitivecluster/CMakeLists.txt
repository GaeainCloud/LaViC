# cognitivecluster 配置
project(cognitivecluster VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/sdk.cmake)
include(${CMAKE_DIR}/lib3rd.cmake)

#file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
#file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)

set(SRCS_H 
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveBase.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveClusterGlobals.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveClusterCommon.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveClusterFactory.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveClusterPlugins.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveEMSigFeature.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveEMSigFeatureBase.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveEMSigFeatureInterface.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveIFF.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveIFFBase.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveIFFInterface.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveKnowledgeGraph.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveKnowledgeGraphBase.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveKnowledgeGraphInterface.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveSWSigFeature.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveSWSigFeatureBase.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveSWSigFeatureInterface.h
    ${CMAKE_CURRENT_SOURCE_DIR}/cognitivecluster_export_globals.h)

set(SRCS_CPP 
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveBase.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveClusterCommon.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveClusterFactory.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveEMSigFeature.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveEMSigFeatureBase.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveIFF.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveIFFBase.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveKnowledgeGraph.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveKnowledgeGraphBase.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveSWSigFeature.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CognitiveSWSigFeatureBase.cpp)


add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES}
                        ${SDK_LIBRARIES}
                        ${LIB3RD_LIBRARIES}
                        ${sdk_gaeavariable})

target_compile_definitions(${PROJECT_NAME} PRIVATE COGNITIVECLUSTER_EXPORT_LIBRARY UNICODE _UNICODE)

# install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/dyniel/${PROJECT_NAME}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")

