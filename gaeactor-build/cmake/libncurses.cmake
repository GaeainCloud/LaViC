if (MSVC)

else()
    # 设置第三方库的路径
    set(3RD_NCURSES_DIR "${3RD_PATH}/ncurses-6.3" CACHE PATH "ncurses install path")
    string(TOLOWER ${CMAKE_BUILD_TYPE} BUILD_TYPE_LOWER)

    set(_use_system_ncurses FALSE)
    if ((CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64)$" OR "$ENV{TARGET_ARCH}" STREQUAL "arm64")
        AND NOT EXISTS "${3RD_NCURSES_DIR}/${BUILD_TYPE_LOWER}/lib/libform_g.so"
        AND NOT EXISTS "${3RD_NCURSES_DIR}/${BUILD_TYPE_LOWER}/lib/libform_g.a")
        if (EXISTS "/usr/lib/aarch64-linux-gnu/libncurses.so")
            set(_use_system_ncurses TRUE)
        endif ()
    endif ()

    if (_use_system_ncurses)
        include_directories("/usr/include")
        link_directories("/usr/lib/aarch64-linux-gnu")
        set(libncurses form menu ncurses++ ncurses panel)
    else ()
        # 包含头文件目录
        include_directories(${3RD_NCURSES_DIR}/${BUILD_TYPE_LOWER}/include)
        # 链接库目录
        link_directories("${3RD_NCURSES_DIR}/${BUILD_TYPE_LOWER}/lib")
        # 设置库名称
        ######################################################
        set(libncurses form form_g menu menu_g ncurses++ ncurses ncurses++_g ncurses_g panel panel_g)
        ######################################################
    endif ()
endif ()
