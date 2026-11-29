cmake_minimum_required(VERSION 3.10)
project(GAEACTOR)

# 设置 C++ 标准
# set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
# set(CMAKE_C_EXTENSIONS OFF)  # 禁用编译器扩展

# 为GCC或Clang添加特定的编译器标志
# if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
#     set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -std=c99")
# endif()



#设置构建参数
#set(BUILD_TYPE "Release" CACHE STRING "Set Cmake Build Type")
set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type")
add_compile_options("$<$<C_COMPILER_ID:MSVC>:/utf-8>")
add_compile_options("$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")

# 设置输出目录
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# 设置支持的构建配置类型
#set(CMAKE_CONFIGURATION_TYPES Release Release RelWithDebInfo MinSizeRel CACHE STRING "Supported build types" FORCE)

# 设置默认构建类型
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type")
endif()

set(CMAKE_DEBUG_POSTFIX "d")

# 设置C和C++编译器（可选）

# 指定MSVC的C和C++编译器

# set(CMAKE_C_COMPILER gcc)
# set(CMAKE_CXX_COMPILER g++)
IF (MSVC)
#下面代码开启/Zc:__cplusplus选项
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /Zc:__cplusplus")
ENDIF(MSVC)
# 强制用户输入部署路径
# set(DEPLOY_PATH "" CACHE PATH "You must provide a valid DEPLOY_PATH to continue")
# if(NOT DEPLOY_PATH)
#     message(FATAL_ERROR "DEPLOY_PATH must be set to a valid path!")
# endif()

IF (MSVC)
    set(PLATFORM_DIR "win64" CACHE PATH "You must provide a valid PLATFORM_DIR to continue")
    # 强制用户输入部署路径
    set(3RD_PATH "E:/Gaea/3rd/win64" CACHE PATH "You must provide a valid 3RD_PATH to continue")
    if(NOT 3RD_PATH)
        message(FATAL_ERROR "3RD_PATH must be set to a valid path!")
    endif()

    set(QT_PATH "C:/Qt/5.15.2/msvc2019_64/lib/cmake" CACHE PATH "You must provide a valid QT_PATH to continue")
    if(NOT QT_PATH)
        message(FATAL_ERROR "QT_PATH must be set to a valid path!")
    endif()
ELSE()
    set(PLATFORM_DIR "lnx" CACHE PATH "You must provide a valid PLATFORM_DIR to continue")
    # 强制用户输入部署路径
    set(3RD_PATH "/home/lj/work/projects/3rd/lnx" CACHE PATH "You must provide a valid 3RD_PATH to continue")
    if(NOT 3RD_PATH)
        message(FATAL_ERROR "3RD_PATH must be set to a valid path!")
    endif()

    set(QT_PATH "/opt/Qt/5.15.2/gcc_64/lib/cmake" CACHE PATH "You must provide a valid QT_PATH to continue")
    if(NOT QT_PATH)
        message(FATAL_ERROR "QT_PATH must be set to a valid path!")
    endif()
ENDIF(MSVC)


set(PROJECT_PATH "${CMAKE_SOURCE_DIR}" CACHE PATH "cmake install path")
set(DEPLOY_PATH "${CMAKE_SOURCE_DIR}/deploy_bin" CACHE PATH "cmake install path")
set(CMAKE_INSTALL_PREFIX "${CMAKE_SOURCE_DIR}/build_bin" CACHE PATH "cmake install path")
set(Qt5_DIR "${QT_PATH}" CACHE PATH "cmake install path")
list(APPEND CMAKE_PREFIX_PATH "${QT_PATH}")

# set(PROJECT_PATH "" CACHE PATH "You must provide a valid PROJECT_PATH to continue")
# if(NOT PROJECT_PATH)
#     message(PROJECT_PATH "PROJECT_PATH must be set to a valid path!")
# endif()
######################################################
# if(${CMAKE_BUILD_TYPE} STREQUAL "Debug")
#     set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /Od")#最低优化
#     set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} /Od")
#     add_definitions(-DBUILD_TYPE_DEBUG)
# elseif(${CMAKE_BUILD_TYPE} STREQUAL "Release")
#     set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /O2 /Oi /Ot")#最高优化
#     set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} /O2 /Oi /Ot")
#     add_definitions(-DBUILD_TYPE_RELEASE)
# endif ()

# If MSYS, set CMAKE_INSTALL_PREFIX to /usr/local; if WINDOWS, '..'
# if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
#     if(MSYS)
#     	execute_process(
#             COMMAND sh -c 'cd / && pwd -W'
#             OUTPUT_VARIABLE MSYS_PWD
#             ERROR_VARIABLE MSYS_ERR
#         )
#         if(MSYS_ERR STREQUAL "")
#             string(REPLACE "\n" "" MSYS_ROOT ${MSYS_PWD})
#             set(CMAKE_INSTALL_PREFIX "${MSYS_ROOT}/usr/local" CACHE PATH "Install to ${MSYS_ROOT}/usr/local" FORCE)
#         else()
#             message(STATUS "Use default MAKE_INSTALL_PREFIX due to ${MSYS_ERR}")
#         endif()
#     endif()
# endif()


include(CMakeDependentOption)
option(BUILD_STATIC_LIBS "Build static libraries" ON)
option(BUILD_SHARED_LIBS "Build shared library" ON)
set(_NO_STATIC_LIBS NOCACHE INTERNAL (NOT ${BUILD_STATIC_LIBS}))
cmake_dependent_option(LINK_APPS_SHARED "Use shared library for linking applications"
    _NO_STATIC_LIBS
    "BUILD_SHARED_LIBS;BUILD_STATIC_LIBS"
    ${BUILD_SHARED_LIBS}
)

IF (MSVC)
    OPTION(WIN32_USE_MP "Set to ON to build osgEarth with the /MP option (Visual Studio 2005 and above)." ON)
    MARK_AS_ADVANCED(WIN32_USE_MP)
    IF (WIN32_USE_MP)
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /MP")
    ENDIF (WIN32_USE_MP)
    add_compile_options(/FS)
ENDIF (MSVC)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

#设置自动moc、uic、rcc
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)
######################################################
# 查找 Qt5
find_package(Qt5 COMPONENTS Core REQUIRED)
include_directories(${Qt5Core_INCLUDE_DIRS})
set(QT_LIBRARIES Qt5::Core)

# ChaiScript 6.1.0
include_directories(${3RD_PATH}/ChaiScript-6.1.0)
######################################################
# 部署路径
IF (MSVC)
    set(BUILD_INCLUDE_DIR "${DEPLOY_PATH}/${PLATFORM_DIR}/include" CACHE PATH "build include install path")
    set(BUILD_LIB_DIR "${DEPLOY_PATH}/${PLATFORM_DIR}/lib" CACHE PATH "build lib install path")
    set(BUILD_BIN_DIR "${DEPLOY_PATH}/${PLATFORM_DIR}/bin" CACHE PATH "build bin install path")
    set(BUILD_PDB_DIR "${DEPLOY_PATH}/${PLATFORM_DIR}/pdb" CACHE PATH "build pdb install path")
ELSE()
    set(BUILD_INCLUDE_DIR "${DEPLOY_PATH}/lnx/include" CACHE PATH "build include install path")
    set(BUILD_LIB_DIR "${DEPLOY_PATH}/lnx/lib" CACHE PATH "build lib install path")
    set(BUILD_BIN_DIR "${DEPLOY_PATH}/lnx/bin" CACHE PATH "build bin install path")
    set(BUILD_PDB_DIR "${DEPLOY_PATH}/lnx/pdb" CACHE PATH "build pdb install path")
ENDIF(MSVC)
######################################################
set(CMAKE_DIR "${CMAKE_SOURCE_DIR}/cmake" CACHE PATH "cmake install path")
######################################################

######################################################
set(CppSharedArtifacts_DIR "${PROJECT_PATH}/CppSharedArtifacts" CACHE PATH "cmake install path")
set(gaeactor_DIR "${PROJECT_PATH}/gaeactor" CACHE PATH "cmake install path")
set(DynaModex_DIR "${PROJECT_PATH}/DynaModex" CACHE PATH "cmake install path")
######################################################


# 设置库名称
if (${CMAKE_BUILD_TYPE} STREQUAL "Debug")
######################################################
add_compile_definitions (BUILD_DEBUG_SUFFIZ_D)
set(CMAKE_BUILD_TYPE_DIR "Debug" CACHE PATH "cmake install path")
######################################################
else ()
######################################################
set(CMAKE_BUILD_TYPE_DIR "Release" CACHE PATH "cmake install path")
######################################################
endif ()

# 设置第三方库路径

# 添加子项目
add_subdirectory(${PROJECT_PATH}/CppSharedArtifacts)
add_subdirectory(${PROJECT_PATH}/gaeactor)
add_subdirectory(${PROJECT_PATH}/DynaModex)


# 安装目标
IF (MSVC)
    install(DIRECTORY ${CMAKE_BINARY_DIR}/bin ${CMAKE_BINARY_DIR}/lib
            DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}
            COMPONENT runtime)
ELSE()
    install(DIRECTORY ${CMAKE_BINARY_DIR}/bin ${CMAKE_BINARY_DIR}/lib
            DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}
            COMPONENT runtime)
ENDIF(MSVC)

# 打印构建信息
message(STATUS "========== Build Information ==========")
message(STATUS "Install Prefix (CMAKE_INSTALL_PREFIX): ${CMAKE_INSTALL_PREFIX}")
message(STATUS "Include Directory (BUILD_INCLUDE_DIR): ${BUILD_INCLUDE_DIR}")
message(STATUS "Binary Directory (BUILD_BIN_DIR):    ${BUILD_BIN_DIR}")
message(STATUS "Library Directory (BUILD_LIB_DIR):   ${BUILD_LIB_DIR}")
message(STATUS "Build Type (CMAKE_BUILD_TYPE):         ${CMAKE_BUILD_TYPE}")
message(STATUS "Library Directory (BUILD_LIB_DIR):   ${BUILD_LIB_DIR}")
message(STATUS "Build Type Directory (CMAKE_BUILD_TYPE_DIR):         ${CMAKE_BUILD_TYPE_DIR}")
message(STATUS "Deploy Path (DEPLOY_PATH):             ${DEPLOY_PATH}")
