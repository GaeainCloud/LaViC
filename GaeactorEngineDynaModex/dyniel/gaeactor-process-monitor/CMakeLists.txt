# gaeactor-process-monitor 配置
project(gaeactor-process-monitor VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/sdk.cmake)
include(${CMAKE_DIR}/lib3rd.cmake)

#file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
#file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)

set(SRCS_H 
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
    ${CMAKE_CURRENT_SOURCE_DIR}/DataBaseSaveManager.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Hdf5SaveHandle.h
    ${CMAKE_CURRENT_SOURCE_DIR}/TaskFlowManager.h
    ${CMAKE_CURRENT_SOURCE_DIR}/datadefine.h
    ${CMAKE_CURRENT_SOURCE_DIR}/gaeactor-process-monitor.h)

set(SRCS_CPP 
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/ErrorHandler.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver/service/AgentService.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/httpserver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/DataBaseSaveManager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Hdf5SaveHandle.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/TaskFlowManager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/gaeactor-process-monitor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp)


add_executable(${PROJECT_NAME} ${SRCS_H} ${SRCS_CPP})

# add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES}
                        ${SDK_LIBRARIES}
                        ${LIB3RD_LIBRARIES}
                        ${sdk_instagent}
                        ${sdk_gaeacomm})

target_compile_definitions(${PROJECT_NAME} PRIVATE H5_BUILT_AS_DYNAMIC_LIB UNICODE _UNICODE)

# install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 

