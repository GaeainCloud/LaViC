# sar_runtime 配置
project(sar_runtime VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/lib3rd.cmake)
include(${CMAKE_DIR}/libfftw3.cmake)
include(${CMAKE_DIR}/sdk_sar.cmake)
include(${CMAKE_DIR}/sdk_gaeacomm.cmake)
include(${CMAKE_DIR}/sdk_gaeactor_utils.cmake)
include(${CMAKE_DIR}/sdk_gaeactor_comm.cmake)
include(${CMAKE_DIR}/sdk_phos_core.cmake)
include(${CMAKE_DIR}/sdk_loggingservice.cmake)

#file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
#file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)

find_package(Qt5 COMPONENTS Gui REQUIRED)

set(QT_INCLUDES
    ${Qt5Gui_INCLUDE_DIRS})

include_directories(${QT_INCLUDES})
set(QT_LIBRARIES
    Qt5::Gui)

set(SRCS_H 
    ${CMAKE_CURRENT_SOURCE_DIR}/Context/ContextDataRuntime.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Context/ProjectorRuntime.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Context/hilbert.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Context/stl_reader.h
    ${CMAKE_CURRENT_SOURCE_DIR}/SAR2Image.h
    ${CMAKE_CURRENT_SOURCE_DIR}/SARRuntimeService.h)

set(SRCS_CPP 
    ${CMAKE_CURRENT_SOURCE_DIR}/Context/ContextDataRuntime.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Context/ProjectorRuntime.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Context/hilbert.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/SAR2Image.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/SARRuntimeService.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp)

add_executable(${PROJECT_NAME} ${SRCS_H} ${SRCS_CPP})

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES}                        
                        ${LIB3RD_LIBRARIES}
                        ${libfftw3}
                        ${sdk_sar}
                        ${sdk_gaeacomm}
                        ${sdk_gaeactor_comm}
                        ${sdk_gaeactor_utils}  
                        ${sdk_phos_core}          
                        ${sdk_loggingservice})

target_compile_definitions(${PROJECT_NAME} PRIVATE UNICODE _UNICODE)

install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
