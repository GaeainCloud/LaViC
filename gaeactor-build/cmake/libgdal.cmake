# 设置第三方库的路径
set(3RD_GDAL_DIR "${3RD_PATH}/gdal-3.7.0" CACHE PATH "gdal install path")
# 设置第三方库的路径
if (MSVC)
    # 包含头文件目录
    include_directories(${3RD_GDAL_DIR}/include)
    # 链接库目录
    link_directories("${3RD_GDAL_DIR}/lib/${CMAKE_BUILD_TYPE}")
    # 设置库名称
else()
    # 包含头文件目录
    include_directories(${3RD_GDAL_DIR}/${CMAKE_BUILD_TYPE}/include)
    # 链接库目录
    string(TOLOWER ${CMAKE_BUILD_TYPE} BUILD_TYPE_LOWER)
    set(3RD_JPEG_DIR "${3RD_PATH}/jpeg-9e" CACHE PATH "jpeg install path")
    set(3RD_TIFF_DIR "${3RD_PATH}/tiff-4.5.1" CACHE PATH "tiff install path")
    set(3RD_PROJ_DIR "${3RD_PATH}/proj-9.2.1" CACHE PATH "proj install path")
    set(3RD_ZLIB_DIR "${3RD_PATH}/zlib-1.3" CACHE PATH "zlib install path")
    set(3RD_SQLITE3_DIR "${3RD_PATH}/sqlite-3430100" CACHE PATH "sqlite3 install path")
    set(3RD_GEOS_DIR "${3RD_PATH}/geos-3.11.2" CACHE PATH "geos install path")
    set(3RD_HDF5_DIR "${3RD_PATH}/hdf5-1.14.4-3" CACHE PATH "hdf5 install path")
    link_directories(
        "${3RD_GDAL_DIR}/${CMAKE_BUILD_TYPE}/lib"
        "${3RD_JPEG_DIR}/${BUILD_TYPE_LOWER}/lib"
        "${3RD_TIFF_DIR}/${CMAKE_BUILD_TYPE}/lib"
        "${3RD_PROJ_DIR}/${CMAKE_BUILD_TYPE}/lib"
        "${3RD_GEOS_DIR}/${CMAKE_BUILD_TYPE}/lib"
        "${3RD_HDF5_DIR}/${CMAKE_BUILD_TYPE}/lib"
        "${3RD_ZLIB_DIR}/${BUILD_TYPE_LOWER}/lib"
        "${3RD_SQLITE3_DIR}/${BUILD_TYPE_LOWER}/lib"
    )
    # 设置库名称
endif ()
if (${CMAKE_BUILD_TYPE} STREQUAL "Debug")
######################################################
set(libgdal gdald jpeg tiff proj geos_c sqlite3 z hdf5_D)
######################################################
else ()
######################################################
set(libgdal gdal)
######################################################
endif ()
