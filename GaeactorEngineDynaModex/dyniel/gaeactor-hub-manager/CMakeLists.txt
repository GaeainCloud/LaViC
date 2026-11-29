# gaeactor-hub-manager 配置
project(gaeactor-hub-manager VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/sdk.cmake)
include(${CMAKE_DIR}/lib3rd.cmake)

#file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
#file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)

IF (MSVC)
    add_compile_options(/bigobj)
ENDIF (MSVC)

find_package(Qt5 COMPONENTS Network REQUIRED)
find_package(Qt5 COMPONENTS Widgets REQUIRED)

set(QT_INCLUDES
    ${Qt5Network_INCLUDE_DIRS}
    ${Qt5Widgets_INCLUDE_DIRS})

include_directories(${QT_INCLUDES})
set(QT_LIBRARIES
    Qt5::Network
    Qt5::Widgets)

set(SRCS_H 
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/ErrorHandler.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/service/AgentService.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/gaeactor_hub_manager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/review_manager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/HttpServerComponent.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/ErrorHandler.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/SwaggerComponent.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/controller/StaticController.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/controller/AgentController.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/dto/StatusDto.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/dto/AgentDto.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/service/AgentService.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/handler.h
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver.h
    ${CMAKE_CURRENT_SOURCE_DIR}/gaeactor_hub_manager.h
    ${CMAKE_CURRENT_SOURCE_DIR}/review_manager.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../gaeactor-hub/env/EnvServiceClientHub.h)

set(SRCS_CPP     
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/ErrorHandler.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/service/AgentService.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/gaeactor_hub_manager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/review_manager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../gaeactor-hub/env/EnvServiceClientHub.cpp)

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
                        ${sdk_cognitiveclusterservice}
                        ${sdk_commclusterservice}
                        ${sdk_doctrineclusterservice})
                        

target_compile_definitions(${PROJECT_NAME} PRIVATE  UNICODE _UNICODE BUILD_WITH_EASY_PROFILER)

install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
