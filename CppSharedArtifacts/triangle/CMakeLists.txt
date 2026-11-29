# triangle 配置
project(triangle VERSION 1.0 LANGUAGES C)

file(GLOB_RECURSE SRCS_CPP ./*.c)
file(GLOB_RECURSE SRCS_H ./*.h )

add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE "/std:c11")
elseif(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(${PROJECT_NAME} PRIVATE "-std=c11")
endif()

# add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})
target_link_libraries(${PROJECT_NAME} ${QT_LIBRARIES} )
target_compile_definitions(${PROJECT_NAME} PRIVATE TRIANGLE_LIBRARY UNICODE _UNICODE)
if(WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        WINDOWS_EXPORT_ALL_SYMBOLS TRUE
    )
endif()
# install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/${PROJECT_NAME}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")


# # 添加静态库目标
# add_library(${PROJECT_NAME}_static STATIC ${SRCS_H} ${SRCS_CPP})
# target_compile_definitions(${PROJECT_NAME}_static PRIVATE TRIANGLE_LIBRARY UNICODE _UNICODE)

# # 添加动态库目标
# add_library(${PROJECT_NAME}_shared SHARED ${SRCS_H} ${SRCS_CPP})
# target_compile_definitions(${PROJECT_NAME}_shared PRIVATE TRIANGLE_LIBRARY UNICODE _UNICODE)

# # 安装目标
# install(TARGETS ${PROJECT_NAME}_static
#         ARCHIVE DESTINATION lib)  # 静态库安装到 lib 目录

# install(TARGETS ${PROJECT_NAME}_shared
#         LIBRARY DESTINATION lib  # 动态库安装到 lib 目录
#         RUNTIME DESTINATION bin) # 可执行文件安装到 bin 目录（如果适用）