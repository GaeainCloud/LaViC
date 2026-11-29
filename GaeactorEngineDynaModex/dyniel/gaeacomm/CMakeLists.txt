# gaeacomm 配置
project(gaeacomm VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/sdk.cmake)
include(${CMAKE_DIR}/lib3rd.cmake)

#file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
#file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)
IF (MSVC)
    add_compile_options(/bigobj)
ENDIF (MSVC)

set(SRCS_H 
    ${CMAKE_CURRENT_SOURCE_DIR}/AgentContacts.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CommChannel.h
    ${CMAKE_CURRENT_SOURCE_DIR}/ConnectionChannels.h
    ${CMAKE_CURRENT_SOURCE_DIR}/ConnectionGraph.h
    ${CMAKE_CURRENT_SOURCE_DIR}/ConnectionRedis.h
    ${CMAKE_CURRENT_SOURCE_DIR}/GaeaComm.h
    ${CMAKE_CURRENT_SOURCE_DIR}/GaeaCommGlobals.h
    ${CMAKE_CURRENT_SOURCE_DIR}/gaeacomm_export_global.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CommString.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStringPubSubTypes.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CommDouble.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CommDoublePubSubTypes.h)

set(SRCS_CPP 
    ${CMAKE_CURRENT_SOURCE_DIR}/AgentContacts.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CommChannel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ConnectionChannels.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ConnectionGraph.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ConnectionRedis.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/GaeaComm.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CommString.cxx
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStringPubSubTypes.cxx
    ${CMAKE_CURRENT_SOURCE_DIR}/CommDouble.cxx
    ${CMAKE_CURRENT_SOURCE_DIR}/CommDoublePubSubTypes.cxx)

add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES}
                        ${SDK_LIBRARIES}
                        ${LIB3RD_LIBRARIES})

target_compile_definitions(${PROJECT_NAME} PRIVATE GAEACOMM_EXPORT_LIBRARY UNICODE _UNICODE USE_COMM_SIMPLE_QHASH USE_SIMPLE_QT_SIGSLOT USING_COMMCLUSTERSERVICE_EXPORT_LIB DOXYGEN_SHOULD_SKIP_THIS BUILD_WITH_EASY_PROFILER)

# install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/dyniel/${PROJECT_NAME}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")
