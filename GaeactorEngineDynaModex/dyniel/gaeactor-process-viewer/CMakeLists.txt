# dynielcore 配置
project(gaeactor-process-viewer VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/sdk.cmake)
include(${CMAKE_DIR}/lib3rd.cmake)

#file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
#file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)

find_package(Qt5 COMPONENTS Widgets REQUIRED)
find_package(Qt5 COMPONENTS Gui REQUIRED)

set(QT_INCLUDES
    ${Qt5Widgets_INCLUDE_DIRS}
    ${Qt5Gui_INCLUDE_DIRS})

include_directories(${QT_INCLUDES})
set(QT_LIBRARIES
    Qt5::Widgets
    Qt5::Gui)

    
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/qtpropertybrowser)

set(SRCS_H 
    ${CMAKE_CURRENT_SOURCE_DIR}/listviewwgt.h
    ${CMAKE_CURRENT_SOURCE_DIR}/mainwindow.h
    ${CMAKE_CURRENT_SOURCE_DIR}/qtpropertybrowser/qtpropertybrowser.h
    ${CMAKE_CURRENT_SOURCE_DIR}/qtpropertybrowser/qtpropertymanager.h
    ${CMAKE_CURRENT_SOURCE_DIR}/qtpropertybrowser/qteditorfactory.h
    ${CMAKE_CURRENT_SOURCE_DIR}/qtpropertybrowser/qtvariantproperty.h
    ${CMAKE_CURRENT_SOURCE_DIR}/qtpropertybrowser/qttreepropertybrowser.h
    ${CMAKE_CURRENT_SOURCE_DIR}/qtpropertybrowser/qtbuttonpropertybrowser.h
    ${CMAKE_CURRENT_SOURCE_DIR}/qtpropertybrowser/qtgroupboxpropertybrowser.h
    ${CMAKE_CURRENT_SOURCE_DIR}/qtpropertybrowser/qtpropertybrowserutils_p.h)

set(SRCS_CPP 
    ${CMAKE_CURRENT_SOURCE_DIR}/listviewwgt.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mainwindow.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/qtpropertybrowser/qtpropertybrowser.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/qtpropertybrowser/qtpropertymanager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/qtpropertybrowser/qteditorfactory.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/qtpropertybrowser/qtvariantproperty.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/qtpropertybrowser/qttreepropertybrowser.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/qtpropertybrowser/qtbuttonpropertybrowser.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/qtpropertybrowser/qtgroupboxpropertybrowser.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/qtpropertybrowser/qtpropertybrowserutils.cpp)


file(GLOB SRCS_UI_FORMS *.ui *.qrc)

add_executable(${PROJECT_NAME} ${SRCS_H} ${SRCS_CPP} ${SRCS_UI_FORMS})

# add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES}
                        ${SDK_LIBRARIES}
                        ${LIB3RD_LIBRARIES}
                        ${sdk_gaeacomm})

target_compile_definitions(${PROJECT_NAME} PRIVATE H5_BUILT_AS_DYNAMIC_LIB UNICODE _UNICODE)

# install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 

