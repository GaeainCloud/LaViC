# 设置第三方库的路径
set(3RD_CHAISCRIPT_DIR "${3RD_PATH}/ChaiScript-6.1.0" CACHE PATH "ChaiScript install path")
# 设置第三方库的路径
if (MSVC)
    # 包含头文件目录
    include_directories(${3RD_CHAISCRIPT_DIR})
else()
  # 包含头文件目录
  include_directories(${3RD_CHAISCRIPT_DIR}/${CMAKE_BUILD_TYPE})
endif ()