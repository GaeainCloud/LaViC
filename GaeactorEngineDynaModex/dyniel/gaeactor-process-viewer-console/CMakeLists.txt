# gaeactor-process-viewer-console 配置
project(gaeactor-process-viewer-console VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/sdk.cmake)
include(${CMAKE_DIR}/lib3rd.cmake)

#file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
#file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)

set(SRCS_H 
    ${CMAKE_CURRENT_SOURCE_DIR}/ConsoleTable.h
    ${CMAKE_CURRENT_SOURCE_DIR}/mainwindow.h)

set(SRCS_CPP 
    ${CMAKE_CURRENT_SOURCE_DIR}/ConsoleTable.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mainwindow.cpp)


add_executable(${PROJECT_NAME} ${SRCS_H} ${SRCS_CPP})

# add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES}
                        ${SDK_LIBRARIES}
                        ${LIB3RD_LIBRARIES})

target_compile_definitions(${PROJECT_NAME} PRIVATE H5_BUILT_AS_DYNAMIC_LIB UNICODE _UNICODE)

# install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 

