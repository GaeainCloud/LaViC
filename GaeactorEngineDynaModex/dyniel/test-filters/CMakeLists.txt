# dynielcore 配置
project(dynielcore VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/libmatlab.cmake)

#file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
#file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)

include_directories(./plugin-core)
include_directories(./core)
include_directories(./core/frame)
include_directories(./core/frame/definitions)
include_directories(./core/frame/instances)
include_directories(./common)
include_directories(./jsonschema)
include_directories(./globals)


set(SRCS_H 
    ${CMAKE_CURRENT_SOURCE_DIR}/DTOs/DynielCoreDTOBase.h
    ${CMAKE_CURRENT_SOURCE_DIR}/DTOs/DynielCoreDTOGlobals.h
    ${CMAKE_CURRENT_SOURCE_DIR}/DTOs/DynielCoreHeartbeat.h
    ${CMAKE_CURRENT_SOURCE_DIR}/DTOs/DynielCoreInitDTO.h
    ${CMAKE_CURRENT_SOURCE_DIR}/DTOs/DynielCoreMonitorVarsDTO.h
    ${CMAKE_CURRENT_SOURCE_DIR}/DTOs/DynielCorePosAtt.h
    ${CMAKE_CURRENT_SOURCE_DIR}/DTOs/DynielCorePositionPickDTO.h
    ${CMAKE_CURRENT_SOURCE_DIR}/DTOs/DynielCoreStartDTO.h
    ${CMAKE_CURRENT_SOURCE_DIR}/DTOs/DynielCoreStopDTO.h
    ${CMAKE_CURRENT_SOURCE_DIR}/DTOs/DynielCoreVarSetDTO.h
    ${CMAKE_CURRENT_SOURCE_DIR}/DynielCoreGlobals.h
    ${CMAKE_CURRENT_SOURCE_DIR}/builtin_typeid_types.h
    ${CMAKE_CURRENT_SOURCE_DIR}/dynielcore_global.h
    ${CMAKE_CURRENT_SOURCE_DIR}/DynielCore.h
    ${CMAKE_CURRENT_SOURCE_DIR}/matlabModelInterface.h
    ${CMAKE_CURRENT_SOURCE_DIR}/rtwtypes.h)

set(SRCS_CPP 
    ${CMAKE_CURRENT_SOURCE_DIR}/DTOs/DynielCoreDTOBase.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/DTOs/DynielCoreHeartbeat.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/DTOs/DynielCoreInitDTO.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/DTOs/DynielCoreMonitorVarsDTO.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/DTOs/DynielCorePosAtt.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/DTOs/DynielCorePositionPickDTO.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/DTOs/DynielCoreStartDTO.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/DTOs/DynielCoreStopDTO.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/DTOs/DynielCoreVarSetDTO.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/DynielCore.cpp)

add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES})

target_compile_definitions(${PROJECT_NAME} PRIVATE DYNIELCORE_LIBRARY UMBCS)

# install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/dyniel/${PROJECT_NAME}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")
