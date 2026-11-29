# gaeactor-utils-location 配置
project(gaeactor-utils-location VERSION 1.0 LANGUAGES CXX)
#下面代码开启/Zc:__cplusplus选项
# set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /Zc:__cplusplus")


include(${CMAKE_DIR}/lib3rd.cmake)
include(${CMAKE_DIR}/sdk_gaeactor_utils.cmake)
include(${CMAKE_DIR}/sdk_loggingservice.cmake)

IF (MSVC)
    set(advapi32 advapi32)
ENDIF (MSVC)

# find_package(Qt5 COMPONENTS Network REQUIRED)
# include_directories(${Qt5Network_INCLUDE_DIRS})
# set(QT_LIBRARIES Qt5::Network)

file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx)
file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp)

add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES} 
                        ${LIB3RD_LIBRARIES} 
                        ${sdk_gaeactor_utils}
                        ${sdk_loggingservice}
                        ${advapi32})
target_compile_definitions(${PROJECT_NAME} PRIVATE GAEACTOR_UTILS_LOCATION_LIBRARY UNICODE _UNICODE BUILD_WITH_EASY_PROFILER WIN32_LEAN_AND_MEAN)

# install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/${PROJECT_NAME}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")