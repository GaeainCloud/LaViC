# Deconflictor-gui 配置
project(Deconflictor-gui VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/sdk_gaeactor_utils.cmake)
include(${CMAKE_DIR}/sdk_gaeactor_utils_location.cmake)
include(${CMAKE_DIR}/sdk_gaeactor_environment_ex.cmake)
include(${CMAKE_DIR}/sdk_gaeactor_presentation.cmake)
include(${CMAKE_DIR}/sdk_crashservice.cmake)
include(${CMAKE_DIR}/sdk_loggingservice.cmake)

include(${CMAKE_DIR}/lib3rd.cmake)


find_package(Qt5 COMPONENTS Gui REQUIRED)
find_package(Qt5 COMPONENTS OpenGL REQUIRED)
find_package(Qt5 COMPONENTS Widgets REQUIRED)

set(QT_INCLUDES
    ${Qt5Gui_INCLUDE_DIRS}
    ${Qt5OpenGL_INCLUDE_DIRS}
    ${Qt5Widgets_INCLUDE_DIRS})

include_directories(${QT_INCLUDES})
set(QT_LIBRARIES
    Qt5::Gui
    Qt5::OpenGL
    Qt5::Widgets)


set(SRCS_H 
    ${CMAKE_CURRENT_SOURCE_DIR}/ConcurrentHashMapManager.h
    ${CMAKE_CURRENT_SOURCE_DIR}/mainwindow.h
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/httpserver/HttpServerComponent.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/httpserver/ErrorHandler.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/httpserver/SwaggerComponent.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/httpserver/controller/StaticController.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/httpserver/dto/StatusDto.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/httpserver/handler.h
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/httpserver.h
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/httpserver/controller/AgentController.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/httpserver/dto/AgentDto.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/httpserver/dto/PageDto.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/httpserver/service/AgentService.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/params_define.h)

set(SRCS_CPP 
    ${CMAKE_CURRENT_SOURCE_DIR}/ConcurrentHashMapManager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mainwindow.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/httpserver/ErrorHandler.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/httpserver/service/AgentService.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/httpserver.cpp)

# file(GLOB RC_FILES ./*.qrc)
file(GLOB SRCS_UI_FORMS *.ui)

add_executable(${PROJECT_NAME} ${SRCS_H} ${SRCS_CPP} ${SRCS_UI_FORMS})


target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES} 
                        ${LIB3RD_LIBRARIES}  
                        ${sdk_crashservice}
                        ${sdk_loggingservice}
                        ${sdk_gaeactor_utils}
                        ${sdk_gaeactor_utils_location}
                        ${sdk_gaeactor_environment_ex}
                        ${sdk_gaeactor_presentation})

target_compile_definitions(${PROJECT_NAME} PRIVATE USING_GUI_SHOW UNICODE _UNICODE USING_QT_OPENGL_FUNCTION USING_SHADER BUILD_WITH_EASY_PROFILER)

install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 