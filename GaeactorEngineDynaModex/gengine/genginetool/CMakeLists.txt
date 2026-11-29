# genginetool 配置
project(genginetool VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/sdk_phos_core.cmake)
include(${CMAKE_DIR}/sdk_genginecore.cmake)

#file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
#file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)


set(SRCS_H )

set(SRCS_CPP 
    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp)

#add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})
add_executable(${PROJECT_NAME} ${SRCS_H} ${SRCS_CPP})

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES}
                        ${sdk_phos_core}
                        ${sdk_genginecore})

target_compile_definitions(${PROJECT_NAME} PRIVATE UNICODE _UNICODE )

install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
