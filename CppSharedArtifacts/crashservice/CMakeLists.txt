# crashservice 配置
project(crashservice VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/libgooglebreakpad.cmake)

file(GLOB SRCS_CPP ./*.cpp)
file(GLOB SRCS_H ./*.h ./*.hpp)

add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})
target_link_libraries(${PROJECT_NAME} 
                ${QT_LIBRARIES} 
                ${libgooglebreakpad})
target_compile_definitions(${PROJECT_NAME} PRIVATE CRASHSERVICE_LIBRARY UNICODE _UNICODE)

# install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/${PROJECT_NAME}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")