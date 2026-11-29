# gaeactor-utils 配置

project(gaeactor-utils VERSION 1.0 LANGUAGES CXX)
#下面代码开启/Zc:__cplusplus选项
# set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /Zc:__cplusplus")

include(${CMAKE_DIR}/libeasyprofiler.cmake)
include(${CMAKE_DIR}/libcurl.cmake)
include(${CMAKE_DIR}/libevent.cmake)
include(${CMAKE_DIR}/libopenssl.cmake)
include(${CMAKE_DIR}/libuv.cmake)
include(${CMAKE_DIR}/libuws.cmake)
include(${CMAKE_DIR}/libwebsocketpp.cmake)
include(${CMAKE_DIR}/libzlib.cmake)
include(${CMAKE_DIR}/libredisplusplus.cmake)
include(${CMAKE_DIR}/libhiredis.cmake)
include(${CMAKE_DIR}/sdk_loggingservice.cmake)

IF (MSVC)
    set(advapi32 advapi32)
ENDIF (MSVC)

find_package(Qt5 COMPONENTS Network REQUIRED)
include_directories(${Qt5Network_INCLUDE_DIRS})
set(QT_LIBRARIES Qt5::Network)

file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx)
file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp)

IF (MSVC)
    add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})
ELSE ()
    add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP} ${UWS_SRC_H} ${UWS_SRC_CPP})
ENDIF (MSVC)

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES} 
                        ${libeasyprofiler} 
                        ${libcurl}
                        ${libevent} 
                        ${libopenssl} 
                        ${libuv} 
                        ${libuws} 
                        ${libzlib} 
                        ${libredisplusplus} 
                        ${libhiredis}
                        ${sdk_loggingservice}
                        ${advapi32})
target_compile_definitions(${PROJECT_NAME} PRIVATE GAEACTOR_UTILS_LIBRARY UNICODE _UNICODE BUILD_WITH_EASY_PROFILER WIN32_LEAN_AND_MEAN)

# install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/${PROJECT_NAME}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")