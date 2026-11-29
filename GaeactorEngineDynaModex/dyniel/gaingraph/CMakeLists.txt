# gaingraph 配置
project(gaingraph VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/sdk.cmake)
include(${CMAKE_DIR}/lib3rd.cmake)

#file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
#file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)

find_package(Qt5 COMPONENTS Sql)

set(QT_INCLUDES
    ${Qt5Sql_INCLUDE_DIRS})

include_directories(${QT_INCLUDES})
set(QT_LIBRARIES
    Qt5::Sql)

set(SRCS_H 
    ${CMAKE_CURRENT_SOURCE_DIR}/GainGraphCommon.h
    ${CMAKE_CURRENT_SOURCE_DIR}/GainGraphFactory.h
    ${CMAKE_CURRENT_SOURCE_DIR}/GainGraphPlugins.h
    ${CMAKE_CURRENT_SOURCE_DIR}/GainGraph.h
    ${CMAKE_CURRENT_SOURCE_DIR}/GainGraphBase.h
    ${CMAKE_CURRENT_SOURCE_DIR}/GainGraphInterface.h
    ${CMAKE_CURRENT_SOURCE_DIR}/GainGraph_export_globals.h)

set(SRCS_CPP 
    ${CMAKE_CURRENT_SOURCE_DIR}/GainGraphCommon.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/GainGraphFactory.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/GainGraph.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/GainGraphBase.cpp)

add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES}
                        ${SDK_LIBRARIES}
                        ${LIB3RD_LIBRARIES}
                        ${sdk_gaeavariable})

target_compile_definitions(${PROJECT_NAME} PRIVATE GainGraph_EXPORT_LIBRARY UNICODE _UNICODE)

# install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/dyniel/${PROJECT_NAME}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")
