# freqdist 配置
project(freqdist VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/sdk.cmake)
include(${CMAKE_DIR}/lib3rd.cmake)

#file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
#file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)

set(SRCS_H 
    ${CMAKE_CURRENT_SOURCE_DIR}/FreqDistCommon.h
    ${CMAKE_CURRENT_SOURCE_DIR}/FreqDistFactory.h
    ${CMAKE_CURRENT_SOURCE_DIR}/FreqDistInterface.h
    ${CMAKE_CURRENT_SOURCE_DIR}/FreqDistPlugins.h
    ${CMAKE_CURRENT_SOURCE_DIR}/FreqDist.h
    ${CMAKE_CURRENT_SOURCE_DIR}/FreqDistBase.h
    ${CMAKE_CURRENT_SOURCE_DIR}/FreqDistInterface.h
    ${CMAKE_CURRENT_SOURCE_DIR}/FreqHopping.h
    ${CMAKE_CURRENT_SOURCE_DIR}/FreqHoppingBase.h
    ${CMAKE_CURRENT_SOURCE_DIR}/FreqHoppingFactory.h
    ${CMAKE_CURRENT_SOURCE_DIR}/FreqHoppingInterface.h
    ${CMAKE_CURRENT_SOURCE_DIR}/freqdist_export_globals.h)

set(SRCS_CPP 
    ${CMAKE_CURRENT_SOURCE_DIR}/FreqDistCommon.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/FreqDistFactory.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/FreqDist.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/FreqDistBase.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/FreqHopping.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/FreqHoppingBase.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/FreqHoppingFactory.cpp)

add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES}
                        ${SDK_LIBRARIES}
                        ${LIB3RD_LIBRARIES}
                        ${sdk_gaeavariable}
                        ${sdk_gaeacomm})

target_compile_definitions(${PROJECT_NAME} PRIVATE FREQDIST_EXPORT_LIBRARY UNICODE _UNICODE)

# install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/dyniel/${PROJECT_NAME}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")
