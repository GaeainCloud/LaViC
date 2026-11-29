# MPAR-Service 配置
project(MPAR-Service VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/lib3rd.cmake)
include(${CMAKE_DIR}/libfftw3.cmake)
include(${CMAKE_DIR}/sdk_mpar.cmake)
include(${CMAKE_DIR}/sdk_gaeacomm.cmake)
include(${CMAKE_DIR}/sdk_gaeactor_utils.cmake)
include(${CMAKE_DIR}/sdk_gaeactor_comm.cmake)
include(${CMAKE_DIR}/sdk_phos_core.cmake)
include(${CMAKE_DIR}/sdk_loggingservice.cmake)

#file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
#file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)

set(SRCS_H 
    ${CMAKE_CURRENT_SOURCE_DIR}/MPARMainService.h
    ${CMAKE_CURRENT_SOURCE_DIR}/MotionService/MotionDataDriverService.h
    ${CMAKE_CURRENT_SOURCE_DIR}/MotionService/UtilitiesServiceEx.h
    ${CMAKE_CURRENT_SOURCE_DIR}/RDP/DouglasPeucker.h
    ${CMAKE_CURRENT_SOURCE_DIR}/RDP/Utils.h)

set(SRCS_CPP 
    ${CMAKE_CURRENT_SOURCE_DIR}/MPARMainService.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/MotionService/MotionDataDriverService.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/MotionService/UtilitiesServiceEx.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/RDP/DouglasPeucker.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp)

add_executable(${PROJECT_NAME} ${SRCS_H} ${SRCS_CPP})

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES}    
                        ${LIB3RD_LIBRARIES}                    
                        ${libfftw3}
                        ${sdk_mpar}
                        ${sdk_gaeacomm}
                        ${sdk_gaeactor_comm}
                        ${sdk_gaeactor_utils}  
                        ${sdk_phos_core}          
                        ${sdk_loggingservice})

target_compile_definitions(${PROJECT_NAME} PRIVATE UNICODE _UNICODE)

install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
