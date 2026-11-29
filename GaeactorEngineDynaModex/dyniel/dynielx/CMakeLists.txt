# dynielx 配置
project(dynielx VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/sdk_dynielcore.cmake)
include(${CMAKE_DIR}/sdk_dynielmssn.cmake)
include(${CMAKE_DIR}/sdk_phos_core.cmake)
include(${CMAKE_DIR}/libhv.cmake)
include(${CMAKE_DIR}/libmatlab.cmake)

#file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
#file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)

set(SRCS_H )

set(SRCS_CPP 
    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp)

#add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})
add_executable(${PROJECT_NAME} ${SRCS_H} ${SRCS_CPP})

find_package(Qt5 COMPONENTS Network REQUIRED)

set(QT_INCLUDES
    ${Qt5Network_INCLUDE_DIRS})

include_directories(${QT_INCLUDES})
set(QT_LIBRARIES
    Qt5::Network)

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES}
                        ${sdk_dynielcore}
                        ${sdk_dynielmssn}
                        ${sdk_phos_core}
                        ${libhv})

target_compile_definitions(${PROJECT_NAME} PRIVATE UNICODE _UNICODE)

install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin)