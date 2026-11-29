# commcluster 配置
project(commcluster VERSION 1.0 LANGUAGES CXX)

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
    ${CMAKE_CURRENT_SOURCE_DIR}/CommClusterCommon.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CommClusterFactory.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CommClusterPlugins.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStack.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStack1DataLink.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStack1DataLinkBase.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStack1DataLinkInterface.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStack2Network.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStack2NetworkBase.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStack2NetworkInterface.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStack3Transfer.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStack3TransferBase.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStack3TransferInterface.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStack4Application.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStack4ApplicationBase.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStack4ApplicationInterface.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStackGlobals.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStackPluginBase.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStackSettings.h
    ${CMAKE_CURRENT_SOURCE_DIR}/commcluster_export_globals.h
    ${CMAKE_CURRENT_SOURCE_DIR}/ferber_queue.h)

set(SRCS_CPP 
    ${CMAKE_CURRENT_SOURCE_DIR}/CommClusterCommon.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CommClusterFactory.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStack.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStack1DataLink.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStack1DataLinkBase.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStack2Network.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStack2NetworkBase.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStack3Transfer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStack3TransferBase.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStack4Application.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStack4ApplicationBase.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStackPluginBase.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CommStackSettings.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ferber_queue.cpp)

add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES}
                        ${SDK_LIBRARIES}
                        ${LIB3RD_LIBRARIES}
                        ${sdk_gaeavariable})

target_compile_definitions(${PROJECT_NAME} PRIVATE COMMCLUSTER_EXPORT_LIBRARY UNICODE _UNICODE)

# install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/dyniel/${PROJECT_NAME}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")
