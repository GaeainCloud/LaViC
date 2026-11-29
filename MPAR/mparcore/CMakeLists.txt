# mparcore 配置
project(mparcore VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/lib3rd.cmake)
include(${CMAKE_DIR}/libfftw3.cmake)
include(${CMAKE_DIR}/libconcurrentqueue.cmake)
include(${CMAKE_DIR}/sdk_loggingservice.cmake)

#file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
#file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)

set(SRCS_H 
    ${CMAKE_CURRENT_SOURCE_DIR}/BeamArrangeData.h
    ${CMAKE_CURRENT_SOURCE_DIR}/MPARGlobals.h
    ${CMAKE_CURRENT_SOURCE_DIR}/ParameterSettings/EchoParams.h
    ${CMAKE_CURRENT_SOURCE_DIR}/ParameterSettings/JamParams.h
    ${CMAKE_CURRENT_SOURCE_DIR}/ParameterSettings/MPARParam.h
    ${CMAKE_CURRENT_SOURCE_DIR}/RuntimeObjects/MPARRuntime.h
    ${CMAKE_CURRENT_SOURCE_DIR}/ParameterSettings/SimEnvironment.h
    ${CMAKE_CURRENT_SOURCE_DIR}/RuntimeObjects/BeamEventSingleton.h
    ${CMAKE_CURRENT_SOURCE_DIR}/RuntimeObjects/RadarExecutionResult.h
    ${CMAKE_CURRENT_SOURCE_DIR}/RuntimeObjects/RadarExecutionResultSingleton.h
    ${CMAKE_CURRENT_SOURCE_DIR}/RuntimeObjects/RouteFusionSingleton.h
    ${CMAKE_CURRENT_SOURCE_DIR}/RuntimeObjects/ScheduleEventSingleton.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Utilities/CoordTrans.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Utilities/RadarEquations.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Utilities/Utilities.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Utilities/base.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Utilities/window.h
    ${CMAKE_CURRENT_SOURCE_DIR}/mpar_export_globals.h)

set(SRCS_CPP 
    ${CMAKE_CURRENT_SOURCE_DIR}/BeamArrangeData.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ParameterSettings/EchoParams.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ParameterSettings/JamParams.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ParameterSettings/MPARParam.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/RuntimeObjects/MPARRuntime.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ParameterSettings/SimEnvironment.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/RuntimeObjects/BeamEventSingleton.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/RuntimeObjects/RadarExecutionResult.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/RuntimeObjects/RadarExecutionResultSingleton.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/RuntimeObjects/RouteFusionSingleton.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/RuntimeObjects/ScheduleEventSingleton.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Utilities/CoordTrans.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Utilities/RadarEquations.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Utilities/Utilities.cpp)

add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES}    
                        ${LIB3RD_LIBRARIES}                    
                        ${libfftw3}
                        ${sdk_loggingservice})

target_compile_definitions(${PROJECT_NAME} PRIVATE MPAR_LIBRARY UNICODE _UNICODE)

# install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/dyniel/${PROJECT_NAME}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")
