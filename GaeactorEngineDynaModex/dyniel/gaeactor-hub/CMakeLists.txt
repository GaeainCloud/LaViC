# gaeactor-hub 配置
project(gaeactor-hub VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/sdk.cmake)
include(${CMAKE_DIR}/lib3rd.cmake)

#file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
#file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)

IF (MSVC)
    add_compile_options(/bigobj)
ENDIF (MSVC)

find_package(Qt5 COMPONENTS Network REQUIRED)
find_package(Qt5 COMPONENTS Widgets REQUIRED)
find_package(Qt5 COMPONENTS WebSockets)

set(QT_INCLUDES
    ${Qt5Network_INCLUDE_DIRS}
    ${Qt5Widgets_INCLUDE_DIRS}
    ${Qt5WebSockets_INCLUDE_DIRS})

include_directories(${QT_INCLUDES})
set(QT_LIBRARIES
    Qt5::Network
    Qt5::Widgets
    Qt5::WebSockets)

set(SRCS_H 
    ${CMAKE_CURRENT_SOURCE_DIR}/datadriver/TaskThreadPoolEx.h
    ${CMAKE_CURRENT_SOURCE_DIR}/datadriver/eventdriverEx.h
    ${CMAKE_CURRENT_SOURCE_DIR}/gaeactor_hub_instance.h
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/HttpServerComponent.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/ErrorHandler.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/SwaggerComponent.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/controller/StaticController.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/controller/AgentController.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/dto/StatusDto.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/dto/AgentDto.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/service/AgentService.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/handler.h
    ${CMAKE_CURRENT_SOURCE_DIR}/gaeactorhub_globals.h
    ${CMAKE_CURRENT_SOURCE_DIR}/transmitmanager.h
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver.h
    ${CMAKE_CURRENT_SOURCE_DIR}/InsbookCtrlPacket.h
    ${CMAKE_CURRENT_SOURCE_DIR}/InstanceListItem.h
    ${CMAKE_CURRENT_SOURCE_DIR}/configmanager.h
    ${CMAKE_CURRENT_SOURCE_DIR}/datadriver/agentdatadriver.h
    ${CMAKE_CURRENT_SOURCE_DIR}/datadriver/basedatadriver.h
    ${CMAKE_CURRENT_SOURCE_DIR}/datadriver/driverpool.h
    ${CMAKE_CURRENT_SOURCE_DIR}/datadriver/eventdriverparamdefine.h
    ${CMAKE_CURRENT_SOURCE_DIR}/datadriver/phosdatadriver.h
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/controller/AgentController.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/dto/AgentDto.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/service/AgentService.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/transmittool.h
    ${CMAKE_CURRENT_SOURCE_DIR}/env/EnvServiceClientHub.h)

set(SRCS_CPP     
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/ErrorHandler.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/service/AgentService.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/transmitmanager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/InsbookCtrlPacket.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/InstanceListItem.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/configmanager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/datadriver/agentdatadriver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/datadriver/basedatadriver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/datadriver/driverpool.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/datadriver/eventdriverEx.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/datadriver/phosdatadriver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/gaeactor_hub_instance.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/transmittool.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/env/EnvServiceClientHub.cpp)

add_executable(${PROJECT_NAME} ${SRCS_H} ${SRCS_CPP})

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES}
                        ${SDK_LIBRARIES}
                        ${LIB3RD_LIBRARIES}
                        ${sdk_gaeavariable}
                        ${sdk_gaeacomm}
                        ${sdk_gaeactor_comm}
                        ${sdk_commcluster}
                        ${sdk_instagent}
                        ${sdk_propagator}
                        ${sdk_radionoise}
                        ${sdk_cognitiveclusterservice}
                        ${sdk_commclusterservice}
                        ${sdk_doctrineclusterservice})
                        

target_compile_definitions(${PROJECT_NAME} PRIVATE  UNICODE _UNICODE BUILD_WITH_EASY_PROFILER)

install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 


