include(${CMAKE_DIR}/libboost.cmake)
include(${CMAKE_DIR}/libmsgpack.cmake)

function(resolve_ecal_library out_var lib_dir)
    set(resolved "")
    foreach(pattern IN LISTS ARGN)
        file(GLOB matches "${lib_dir}/${pattern}")
        if (matches)
            list(SORT matches COMPARE NATURAL ORDER ASCENDING)
            list(REVERSE matches)
            list(GET matches 0 resolved)
            break()
        endif ()
    endforeach ()
    set(${out_var} "${resolved}" PARENT_SCOPE)
endfunction()

# 设置第三方库的路径
if (MSVC)
    add_compile_definitions (PROTOBUF_USE_DLLS)
    # 设置第三方库的路径
    set(3RD_ECAL_DIR "${3RD_PATH}/ecal-5.12.4" CACHE PATH "ecal-5.12.4 install path")
    # 包含头文件目录
    include_directories(${3RD_ECAL_DIR}/include)
    # 链接库目录
    link_directories("${3RD_ECAL_DIR}/lib/${CMAKE_BUILD_TYPE}")
    # 设置库名称
    if (${CMAKE_BUILD_TYPE} STREQUAL "Debug")
    ######################################################
    set(libecal 
        ecal_core_cd 
        ecal_cored 
        ecal_ecaltime_pbd 
        ecal_mon_plugin_libd 
        ecal_protod 
        hdf5_D 
        hdf5_cpp_D 
        libprotobuf-lited 
        libprotocd 
        ecal_app_pbd 
        ecal_core_pbd 
        ecal_ecal-utilsd 
        ecal_hdf5d 
        ecal_pbd 
        ecal_rec_addon_cored 
        libprotobufd)
    ######################################################
    else ()
    ######################################################
    set(libecal 
        ecal_core_c
        ecal_core
        ecal_ecaltime_pb
        ecal_mon_plugin_lib
        ecal_proto
        hdf5
        hdf5_cpp
        libprotobuf-lite
        libprotoc
        ecal_app_pb
        ecal_core_pb
        ecal_ecal-utils
        ecal_hdf5
        ecal_pb
        ecal_rec_addon_core
        libprotobuf)
    ######################################################
    endif ()
else()
    # 设置第三方库的路径
    set(3RD_ECAL_DIR "${3RD_PATH}/ecal-5.12.4" CACHE PATH "ecal-5.12.4 install path")
    set(3RD_ECAL_LIB_DIR "${3RD_ECAL_DIR}/${CMAKE_BUILD_TYPE}/lib")
    resolve_ecal_library(ECAL_PROTOBUF_LITE_LIB "${3RD_ECAL_LIB_DIR}" "libprotobuf-lite.so*" "libprotobuf-lite.a")
    resolve_ecal_library(ECAL_PROTOC_LIB "${3RD_ECAL_LIB_DIR}" "libprotoc.so*" "libprotoc.a")
    resolve_ecal_library(ECAL_PROTOBUF_LIB "${3RD_ECAL_LIB_DIR}" "libprotobuf.so*" "libprotobuf.a")
    resolve_ecal_library(ECAL_PROTOBUF_LITED_LIB "${3RD_ECAL_LIB_DIR}" "libprotobuf-lited.so*" "libprotobuf-lited.a")
    resolve_ecal_library(ECAL_PROTOCD_LIB "${3RD_ECAL_LIB_DIR}" "libprotocd.so*" "libprotocd.a")
    resolve_ecal_library(ECAL_PROTOBUFD_LIB "${3RD_ECAL_LIB_DIR}" "libprotobufd.so*" "libprotobufd.a")

    if (ECAL_PROTOBUF_LITE_LIB AND ECAL_PROTOC_LIB AND ECAL_PROTOBUF_LIB)
        set(ECAL_PROTOBUF_RELEASE_LIBS
            "${ECAL_PROTOBUF_LITE_LIB}"
            "${ECAL_PROTOC_LIB}"
            "${ECAL_PROTOBUF_LIB}")
    else ()
        set(ECAL_PROTOBUF_RELEASE_LIBS
            protobuf-lite
            protoc
            protobuf)
    endif ()

    if (ECAL_PROTOBUF_LITED_LIB AND ECAL_PROTOCD_LIB AND ECAL_PROTOBUFD_LIB)
        set(ECAL_PROTOBUF_DEBUG_LIBS
            "${ECAL_PROTOBUF_LITED_LIB}"
            "${ECAL_PROTOCD_LIB}"
            "${ECAL_PROTOBUFD_LIB}")
    else ()
        # Linux distro packages often ship one protobuf variant instead of
        # debug-suffixed libs, so fall back to the release set when needed.
        set(ECAL_PROTOBUF_DEBUG_LIBS ${ECAL_PROTOBUF_RELEASE_LIBS})
    endif ()

    # 包含头文件目录
    include_directories(${3RD_ECAL_DIR}/${CMAKE_BUILD_TYPE}/include)
    # 链接库目录
    link_directories("${3RD_ECAL_LIB_DIR}")
    # 设置库名称
    if (${CMAKE_BUILD_TYPE} STREQUAL "Debug")
    ######################################################
    set(libecal 
        ecal_core_c
        ecal_core
        ecal_ecaltime_pb
        ecal_mon_plugin_lib
        ecal_proto
        ${ECAL_PROTOBUF_DEBUG_LIBS}
        ecal_app_pb
        ecal_core_pb
        ecal_ecal-utils
        ecal_hdf5
        ecal_pb
        ecal_rec_addon_core
        hdf5_debug
        hdf5_cpp_debug
        tcp_pubsub)
    ######################################################
    else ()
    ######################################################
    set(libecal 
        ecal_core_c
        ecal_core
        ecal_ecaltime_pb
        ecal_mon_plugin_lib
        ecal_proto
        ${ECAL_PROTOBUF_RELEASE_LIBS}
        ecal_app_pb
        ecal_core_pb
        ecal_ecal-utils
        ecal_hdf5
        ecal_pb
        ecal_rec_addon_core
        hdf5
        hdf5_cpp
        tcp_pubsub)
    ######################################################
    endif ()
endif ()
