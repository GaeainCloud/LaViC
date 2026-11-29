cmake_minimum_required(VERSION 3.10)
project(GAEACTOR)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Build type")
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

set(CMAKE_DEBUG_POSTFIX "d")

if(MSVC)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /Zc:__cplusplus")
endif()

if(MSVC)
    set(PLATFORM_DIR "win64" CACHE PATH "Platform directory")
    set(3RD_PATH "D:/project/WorkProject_20240402001152/3rd/win64" CACHE PATH "Third-party path")
    set(QT_PATH "C:/Qt/5.15.2/msvc2019_64/lib/cmake" CACHE PATH "Qt path")
else()
    set(PLATFORM_DIR "lnx" CACHE PATH "Platform directory")
    set(3RD_PATH "${CMAKE_SOURCE_DIR}/3rd/lnx" CACHE PATH "Third-party path")
    set(QT_PATH "/opt/Qt/5.15.2/gcc_64/lib/cmake" CACHE PATH "Qt path")
endif()

if(NOT MSVC)
    set(CMAKE_INSTALL_RPATH "$ORIGIN")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,--no-as-needed")
    set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -Wl,--no-as-needed")
endif()

set(PROJECT_PATH "${CMAKE_SOURCE_DIR}" CACHE PATH "Project path")
set(DEPLOY_PATH "${CMAKE_SOURCE_DIR}/deploy_bin" CACHE PATH "Deploy path")
set(CMAKE_INSTALL_PREFIX "${CMAKE_SOURCE_DIR}/build_bin" CACHE PATH "Install prefix")
set(Qt5_DIR "${QT_PATH}" CACHE PATH "Qt cmake path")
list(APPEND CMAKE_PREFIX_PATH "${QT_PATH}")

include(CMakeDependentOption)
option(BUILD_STATIC_LIBS "Build static libraries" ON)
option(BUILD_SHARED_LIBS "Build shared library" ON)
set(_NO_STATIC_LIBS NOCACHE INTERNAL (NOT ${BUILD_STATIC_LIBS}))
cmake_dependent_option(LINK_APPS_SHARED "Use shared library for linking applications"
    _NO_STATIC_LIBS
    "BUILD_SHARED_LIBS;BUILD_STATIC_LIBS"
    ${BUILD_SHARED_LIBS}
)

if(MSVC)
    option(WIN32_USE_MP "Enable /MP option" ON)
    if(WIN32_USE_MP)
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /MP")
    endif()
endif()

set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt5 COMPONENTS Core REQUIRED)
include_directories(${Qt5Core_INCLUDE_DIRS})
set(QT_LIBRARIES Qt5::Core)

if(MSVC)
    set(BUILD_INCLUDE_DIR "${DEPLOY_PATH}/${PLATFORM_DIR}/include" CACHE PATH "Include install path")
    set(BUILD_LIB_DIR "${DEPLOY_PATH}/${PLATFORM_DIR}/lib" CACHE PATH "Lib install path")
    set(BUILD_BIN_DIR "${DEPLOY_PATH}/${PLATFORM_DIR}/bin" CACHE PATH "Bin install path")
    set(BUILD_PDB_DIR "${DEPLOY_PATH}/${PLATFORM_DIR}/pdb" CACHE PATH "Pdb install path")
else()
    set(BUILD_INCLUDE_DIR "${DEPLOY_PATH}/lnx/include" CACHE PATH "Include install path")
    set(BUILD_LIB_DIR "${DEPLOY_PATH}/lnx/lib" CACHE PATH "Lib install path")
    set(BUILD_BIN_DIR "${DEPLOY_PATH}/lnx/bin" CACHE PATH "Bin install path")
    set(BUILD_PDB_DIR "${DEPLOY_PATH}/lnx/pdb" CACHE PATH "Pdb install path")
endif()

set(CMAKE_DIR "${CMAKE_SOURCE_DIR}/cmake" CACHE PATH "CMake helper path")

set(CppSharedArtifacts_DIR "${PROJECT_PATH}/CppSharedArtifacts" CACHE PATH "CppSharedArtifacts path")
set(GaeactorEngine_DIR "${PROJECT_PATH}/GaeactorEngine" CACHE PATH "GaeactorEngine path")
set(GaeactorEngineDynaModex_DIR "${PROJECT_PATH}/GaeactorEngineDynaModex" CACHE PATH "GaeactorEngineDynaModex path")
set(Mapr_DIR "${PROJECT_PATH}/MPAR" CACHE PATH "MPAR path")
set(Sar_DIR "${PROJECT_PATH}/SAR" CACHE PATH "SAR path")

if(${CMAKE_BUILD_TYPE} STREQUAL "Debug")
    add_compile_definitions(BUILD_DEBUG_SUFFIZ_D)
endif()

add_subdirectory(${PROJECT_PATH}/CppSharedArtifacts ${CMAKE_BINARY_DIR}/CppSharedArtifacts)
add_subdirectory(${PROJECT_PATH}/GaeactorEngine ${CMAKE_BINARY_DIR}/GaeactorEngine)
add_subdirectory(${PROJECT_PATH}/GaeactorEngineDynaModex ${CMAKE_BINARY_DIR}/GaeactorEngineDynaModex)
add_subdirectory(${PROJECT_PATH}/Deconflictor ${CMAKE_BINARY_DIR}/Deconflictor)
add_subdirectory(${PROJECT_PATH}/MPAR ${CMAKE_BINARY_DIR}/MPAR)
add_subdirectory(${PROJECT_PATH}/SAR ${CMAKE_BINARY_DIR}/SAR)

install(DIRECTORY ${CMAKE_BINARY_DIR}/bin ${CMAKE_BINARY_DIR}/lib
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}
        COMPONENT runtime)

message(STATUS "========== Build Information ==========")
message(STATUS "ThirdParty Path (3RD_PATH): ${3RD_PATH}")
message(STATUS "Qt Path (QT_PATH): ${QT_PATH}")
message(STATUS "Project Path (PROJECT_PATH): ${PROJECT_PATH}")
message(STATUS "Build Binary Directory (CMAKE_BINARY_DIR): ${CMAKE_BINARY_DIR}")
message(STATUS "Install Prefix (CMAKE_INSTALL_PREFIX): ${CMAKE_INSTALL_PREFIX}")
message(STATUS "Include Directory (BUILD_INCLUDE_DIR): ${BUILD_INCLUDE_DIR}")
message(STATUS "Binary Directory (BUILD_BIN_DIR): ${BUILD_BIN_DIR}")
message(STATUS "Library Directory (BUILD_LIB_DIR): ${BUILD_LIB_DIR}")
