# Deconflictor 配置
project(Deconflictor VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/sdk_gaeactor_utils.cmake)
include(${CMAKE_DIR}/sdk_gaeactor_utils_location.cmake)
include(${CMAKE_DIR}/sdk_gaeactor_environment_ex.cmake)
include(${CMAKE_DIR}/sdk_gaeactor_presentation.cmake)
include(${CMAKE_DIR}/sdk_crashservice.cmake)
include(${CMAKE_DIR}/sdk_loggingservice.cmake)
include(${CMAKE_DIR}/lib3rd.cmake)

find_package(Qt5 COMPONENTS Gui REQUIRED)

set(QT_INCLUDES
    ${Qt5Gui_INCLUDE_DIRS})

include_directories(${QT_INCLUDES})
set(QT_LIBRARIES
    Qt5::Gui)

set(SRCS_H 
    ${CMAKE_CURRENT_SOURCE_DIR}/../Deconflictor-gui/ConcurrentHashMapManager.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../Deconflictor-gui/mainwindow.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../Deconflictor-gui/httpserver/httpserver/HttpServerComponent.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../Deconflictor-gui/httpserver/httpserver/ErrorHandler.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../Deconflictor-gui/httpserver/httpserver/SwaggerComponent.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../Deconflictor-gui/httpserver/httpserver/controller/StaticController.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../Deconflictor-gui/httpserver/httpserver/dto/StatusDto.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../Deconflictor-gui/httpserver/httpserver/handler.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../Deconflictor-gui/httpserver/httpserver.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../Deconflictor-gui/httpserver/httpserver/controller/AgentController.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../Deconflictor-gui/httpserver/httpserver/dto/AgentDto.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../Deconflictor-gui/httpserver/httpserver/dto/PageDto.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../Deconflictor-gui/httpserver/httpserver/service/AgentService.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../Deconflictor-gui/params_define.h)

set(SRCS_CPP 
    ${CMAKE_CURRENT_SOURCE_DIR}/../Deconflictor-gui/ConcurrentHashMapManager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../Deconflictor-gui/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../Deconflictor-gui/mainwindow.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../Deconflictor-gui/httpserver/httpserver/ErrorHandler.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../Deconflictor-gui/httpserver/httpserver/service/AgentService.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../Deconflictor-gui/httpserver/httpserver.cpp)

add_executable(${PROJECT_NAME} ${SRCS_H} ${SRCS_CPP})


target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES} 
                        ${LIB3RD_LIBRARIES}
                        ${sdk_crashservice}
                        ${sdk_loggingservice}
                        ${sdk_gaeactor_utils}
                        ${sdk_gaeactor_utils_location}
                        ${sdk_gaeactor_environment_ex})

target_compile_definitions(${PROJECT_NAME} PRIVATE UNICODE _UNICODE BUILD_WITH_EASY_PROFILER)

install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 