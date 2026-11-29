if (MSVC)
    # 设置第三方库的路径
    set(3RD_PYBIND11_DIR "${3RD_PATH}/pybind11-master" CACHE PATH "pybind11 install path")
    set(3RD_PYTHON_DIR "${3RD_PATH}/python_3_12_2" CACHE PATH "python install path")
    # 包含头文件目录
    include_directories(${3RD_PYBIND11_DIR}/include)
    include_directories(${3RD_PYTHON_DIR}/include)
    # 链接库目录
    link_directories("${3RD_PYTHON_DIR}/libs")
    set(libpybind11 python312)
else()
    # 设置第三方库的路径
    set(3RD_PYBIND11_DIR "${3RD_PATH}/pybind11-master" CACHE PATH "pybind11 install path")
    set(3RD_PYTHON_DIR "${3RD_PATH}/Python-3.12.2" CACHE PATH "python install path")
    # 包含头文件目录
    include_directories(${3RD_PYBIND11_DIR}/include)

    string(TOLOWER ${CMAKE_BUILD_TYPE} BUILD_TYPE_LOWER)
    set(_use_system_python FALSE)
    if ((CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64)$" OR "$ENV{TARGET_ARCH}" STREQUAL "arm64")
        AND NOT EXISTS "${3RD_PYTHON_DIR}/${BUILD_TYPE_LOWER}/lib/libpython3.12.so")
        set(_use_system_python TRUE)
    endif ()

    if (_use_system_python)
        # Keep using bundled Python headers when present, even if bundled libpython is missing.
        if (EXISTS "${3RD_PYTHON_DIR}/${BUILD_TYPE_LOWER}/include/python3.12")
            include_directories("${3RD_PYTHON_DIR}/${BUILD_TYPE_LOWER}/include/python3.12")
        elseif (EXISTS "/usr/include/python3.10")
            include_directories("/usr/include/python3.10")
        endif ()
        if (EXISTS "/usr/lib/aarch64-linux-gnu/libpython3.10.so")
            link_directories("/usr/lib/aarch64-linux-gnu")
            set(libpybind11 python3.10)
        else ()
            message(WARNING "python3.10 arm64 dev library not found; skipping libpybind11 linkage.")
            set(libpybind11)
        endif ()
    else ()
        include_directories(${3RD_PYTHON_DIR}/${BUILD_TYPE_LOWER}/include/python3.12)
        # 链接库目录
        link_directories("${3RD_PYTHON_DIR}/${BUILD_TYPE_LOWER}/lib")
        set(libpybind11 python3.12)
    endif ()
endif ()
