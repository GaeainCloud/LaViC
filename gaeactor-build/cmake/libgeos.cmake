# 设置第三方库的路径
set(3RD_GEOS_DIR "${3RD_PATH}/geos-3.11.2" CACHE PATH "geos install path")
# 设置第三方库的路径
if (MSVC)
    # 包含头文件目录
    include_directories(${3RD_GEOS_DIR}/include)
    # 链接库目录
    link_directories("${3RD_GEOS_DIR}/lib/${CMAKE_BUILD_TYPE}")
    # 设置库名称
    set(libgeos geos)
    set(libgeos_c geos_c)
else()
    set(_use_system_geos FALSE)
    if ((CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64)$" OR "$ENV{TARGET_ARCH}" STREQUAL "arm64")
        AND NOT EXISTS "${3RD_GEOS_DIR}/${CMAKE_BUILD_TYPE}/lib/libgeos.so")
        if (EXISTS "/usr/lib/aarch64-linux-gnu/libgeos.so.3.10.2")
            set(_use_system_geos TRUE)
        endif ()
    endif ()

    if (_use_system_geos)
        if (EXISTS "${3RD_GEOS_DIR}/${CMAKE_BUILD_TYPE}/include")
            include_directories("${3RD_GEOS_DIR}/${CMAKE_BUILD_TYPE}/include")
        endif ()
        include_directories("/usr/include")
        set(libgeos "/usr/lib/aarch64-linux-gnu/libgeos.so.3.10.2")
    else ()
        # 包含头文件目录
        include_directories(${3RD_GEOS_DIR}/${CMAKE_BUILD_TYPE}/include)
        # 链接库目录
        link_directories("${3RD_GEOS_DIR}/${CMAKE_BUILD_TYPE}/lib")
        set(libgeos geos)
    endif ()
endif ()
