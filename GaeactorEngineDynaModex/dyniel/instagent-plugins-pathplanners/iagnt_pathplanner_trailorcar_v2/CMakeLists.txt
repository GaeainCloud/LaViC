# iagnt_pathplanner_trailorcar_v2 配置
project(iagnt_pathplanner_trailorcar_v2 VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/sdk.cmake)
include(${CMAKE_DIR}/lib3rd.cmake)

file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)

add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra)
endif()

if(MSVC)
    # 适用于 Visual Studio 2019 及更高版本
    add_compile_options("$<$<C_COMPILER_ID:MSVC>:/experimental:preprocessor>")  # 可选，部分情况下需要
    add_link_options("$<$<C_COMPILER_ID:MSVC>:/SAFESEH:NO>")  # 可选，部分情况下需要
    
    # 设置 EnableWin32LongPaths
    set(CMAKE_VS_WINRT_TARGET_NAME_NO_VERSION "true")  # 可选，避免长路径问题
    set(CMAKE_VS_NO_DEFAULT_PATHS "true")  # 可选，避免默认路径过长
    
    # 关键：在生成的项目中启用长路径支持
    set(CMAKE_VS_WINRT_BY_DEFAULT "false")  # 可选
    set_property(GLOBAL PROPERTY USE_FOLDERS ON)
    
    # 直接修改 MSVC 项目属性
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")  # 可选
    
    # 启用长路径支持（适用于 VS 2019 Update 9+ 和 VS 2022）
    add_compile_definitions(_WIN32_WINNT=0x0A00)  # Windows 10+
    add_compile_definitions(NOMINMAX)
    add_compile_definitions(UNICODE)
    add_compile_definitions(_UNICODE)
    
    # 关键：设置 EnableWin32LongPaths
    set(CMAKE_VS_PLATFORM_TOOLSET_HOST_ARCHITECTURE "x64")  # 可选，确保 64 位工具链
    set(CMAKE_VS_INCLUDE_INSTALL_TO_DEFAULT_BUILD "1")  # 可选
    
    # 直接修改 .vcxproj 文件生成规则
    set(CMAKE_MSVC_LONG_PATH_ENABLE "true")  # 关键：启用长路径支持
endif()

find_package(Qt5 COMPONENTS Widgets REQUIRED)
find_package(Qt5 COMPONENTS Network REQUIRED)
find_package(Qt5 COMPONENTS Gui REQUIRED)

set(QT_INCLUDES
    ${Qt5Widgets_INCLUDE_DIRS}
    ${Qt5Network_INCLUDE_DIRS}
    ${Qt5Gui_INCLUDE_DIRS})

include_directories(${QT_INCLUDES})
set(QT_LIBRARIES
    Qt5::Widgets
    Qt5::Network
    Qt5::Gui)

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES}
                        ${SDK_LIBRARIES}
                        ${LIB3RD_LIBRARIES}
                        ${sdk_instagent})

target_compile_definitions(${PROJECT_NAME} PRIVATE QT_PLUGIN UNICODE _UNICODE QT_NO_FLOAT16_OPERATORS )

# install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
if(MSVC)
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib/apps/DynaModex/pathplanner/plugins/${PROJECT_NAME} RUNTIME DESTINATION bin/apps/DynaModex/pathplanner/plugins) 
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/dyniel/pathplanner-plugins/${PROJECT_NAME}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")

install(DIRECTORY ${CMAKE_INSTALL_PREFIX}/lib/apps/DynaModex/pathplanner/plugins/${PROJECT_NAME}
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/lib/${CMAKE_BUILD_TYPE}/dyniel/pathplanner-plugins)
        
install(DIRECTORY ${CMAKE_INSTALL_PREFIX}/bin/apps/DynaModex/pathplanner/plugins
    DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/bin/${CMAKE_BUILD_TYPE}/apps/DynaModex/pathplanner)

install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
    DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/bin/${CMAKE_BUILD_TYPE}/apps/DynaModex/pathplanner/plugins
    FILES_MATCHING PATTERN ${PROJECT_NAME}.json) 
ELSE()
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 

install(DIRECTORY ${CMAKE_INSTALL_PREFIX}/lib/
    DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/lib/apps/DynaModex/pathplanner/plugins
    FILES_MATCHING PATTERN *${PROJECT_NAME}.so* )

install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
    DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/dyniel/pathplanner-plugins/${PROJECT_NAME}
    FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")

install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
    DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/lib/apps/DynaModex/pathplanner/plugins
    FILES_MATCHING PATTERN ${PROJECT_NAME}.json) 
    file(REMOVE ${DEPLOY_PATH}/${PLATFORM_DIR}/lib/*${PROJECT_NAME}.so*)
ENDIF(MSVC)  