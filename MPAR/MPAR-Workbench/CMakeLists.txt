# MPAR-Workbench 配置
project(MPAR-Workbench VERSION 1.0 LANGUAGES CXX)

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

find_package(Qt5 COMPONENTS Gui REQUIRED)
find_package(Qt5 COMPONENTS OpenGL REQUIRED)
find_package(Qt5 COMPONENTS Widgets REQUIRED)
find_package(Qt5 COMPONENTS PrintSupport REQUIRED)

set(QT_INCLUDES
    ${Qt5Gui_INCLUDE_DIRS}
    ${Qt5OpenGL_INCLUDE_DIRS}
    ${Qt5Widgets_INCLUDE_DIRS}
    ${Qt5PrintSupport_INCLUDE_DIRS})

include_directories(${QT_INCLUDES})
set(QT_LIBRARIES
    Qt5::Gui
    Qt5::OpenGL
    Qt5::Widgets
    Qt5::PrintSupport)
    

set(SRCS_H 
    ${CMAKE_CURRENT_SOURCE_DIR}/CoordConverterCPP/GeoToRadarCoordConverter.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CoordConverterCPP/RadarToGeoCoordConverter.h
    ${CMAKE_CURRENT_SOURCE_DIR}/DialogLog.h
    ${CMAKE_CURRENT_SOURCE_DIR}/MainWindowMPARWorkbench.h
    ${CMAKE_CURRENT_SOURCE_DIR}/MotionDataDriver.h
    ${CMAKE_CURRENT_SOURCE_DIR}/UtilitiesEx.h
    ${CMAKE_CURRENT_SOURCE_DIR}/qcustomplot.h)

set(SRCS_CPP 
    ${CMAKE_CURRENT_SOURCE_DIR}/DialogLog.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/MotionDataDriver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/UtilitiesEx.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/MainWindowMPARWorkbench.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/qcustomplot.cpp)
    
file(GLOB SRCS_UI_FORMS *.ui)

add_executable(${PROJECT_NAME} ${SRCS_H} ${SRCS_CPP} ${SRCS_UI_FORMS})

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

target_compile_definitions(${PROJECT_NAME} PRIVATE QT_DEPRECATED_WARNINGS UNICODE _UNICODE)

install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
