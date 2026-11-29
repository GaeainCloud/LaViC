# loggingservice 配置
project(loggingservice VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/lib3rd.cmake)

file(GLOB SRCS_CPP ./*.cpp)
file(GLOB SRCS_H ./*.h ./*.hpp)

add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})
target_link_libraries(${PROJECT_NAME} 
                ${QT_LIBRARIES} 
                ${libeasyprofiler})

target_compile_definitions(${PROJECT_NAME} PRIVATE LOGGINGSERVICE_LIBRARY UNICODE _UNICODE BUILD_WITH_EASY_PROFILER)

# install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/${PROJECT_NAME}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")