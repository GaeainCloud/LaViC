if (MSVC)
    add_compile_definitions (ARMA_USE_FFTW3)  
    # 设置第三方库的路径
    set(3RD_FFTW_DIR "${3RD_PATH}/fftw-3.3.5-dll64" CACHE PATH "fftw install path")
    # 包含头文件目录
    link_directories("${3RD_FFTW_DIR}")    
    set(libfftw3 libfftw3-3 libfftw3f-3 libfftw3l-3)
else()
    add_compile_definitions (ARMA_USE_FFTW3)  
    # 设置第三方库的路径
    set(3RD_FFTW_DIR "${3RD_PATH}/fftw-3.3.5" CACHE PATH "fftw install path")
    
    string(TOLOWER ${CMAKE_BUILD_TYPE} BUILD_TYPE_LOWER)
    # 包含头文件目录
    include_directories(${3RD_FFTW_DIR}/${BUILD_TYPE_LOWER}/include)
        # 链接库目录
    link_directories("${3RD_FFTW_DIR}/${BUILD_TYPE_LOWER}/lib")
    set(libfftw3 armadillo fftw3 fftw3f fftw3l)
endif ()