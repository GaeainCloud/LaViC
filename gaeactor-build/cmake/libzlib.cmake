# 设置第三方库的路径
set(_ZLIB_DIR_DEFAULT "${3RD_PATH}/zlib-1.3.0")
set(_ZLIB_DIR_FALLBACK "${3RD_PATH}/zlib-1.3")
if(NOT DEFINED 3RD_ZLIB_DIR OR NOT EXISTS "${3RD_ZLIB_DIR}")
    if(EXISTS "${_ZLIB_DIR_DEFAULT}")
        set(3RD_ZLIB_DIR "${_ZLIB_DIR_DEFAULT}" CACHE PATH "zlib install path" FORCE)
    elseif(EXISTS "${_ZLIB_DIR_FALLBACK}")
        set(3RD_ZLIB_DIR "${_ZLIB_DIR_FALLBACK}" CACHE PATH "zlib install path" FORCE)
    else()
        set(3RD_ZLIB_DIR "${_ZLIB_DIR_DEFAULT}" CACHE PATH "zlib install path" FORCE)
    endif()
endif()
if (MSVC)
    # 包含头文件目录
    include_directories(${3RD_ZLIB_DIR}/include)
    # 链接库目录
    link_directories("${3RD_ZLIB_DIR}/lib/${CMAKE_BUILD_TYPE}")
    # 设置库名称
    set(libzlib zlibwapi)
else()
    string(TOLOWER ${CMAKE_BUILD_TYPE} BUILD_TYPE_LOWER)
    # 包含头文件目录
    include_directories(${3RD_ZLIB_DIR}/${BUILD_TYPE_LOWER}/include)
    # 链接库目录
    link_directories("${3RD_ZLIB_DIR}/${BUILD_TYPE_LOWER}/lib")
    # 设置库名称
    set(libzlib z)
endif ()
