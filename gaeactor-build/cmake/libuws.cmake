if (MSVC)
    # 设置第三方库的路径
    set(3RD_UWS_DIR "${3RD_PATH}/uWS" CACHE PATH "uws install path")
    # 包含头文件目录
    include_directories(${3RD_UWS_DIR}/include)
    # 链接库目录
    link_directories("${3RD_UWS_DIR}/lib/${CMAKE_BUILD_TYPE}")
    # 设置库名称
    set(libuws uWS)
else()
    # 设置第三方库的路径
    set(3RD_UWS_DIR "${3RD_PATH}/uWebSockets-0.14" CACHE PATH "uws install path")
    set(3RD_UWS_SRC_DIR "${3RD_UWS_DIR}/src" CACHE PATH "uws install path")
    string(TOLOWER ${CMAKE_BUILD_TYPE} BUILD_TYPE_LOWER)
    # 包含头文件目录
    include_directories(${3RD_UWS_DIR}/${BUILD_TYPE_LOWER}/include)

    # 包含头文件目录
    include_directories(${3RD_UWS_SRC_DIR})
    
    set(UWS_SRC_H 
        ${3RD_UWS_SRC_DIR}/Asio.h
        ${3RD_UWS_SRC_DIR}/Epoll.h
        ${3RD_UWS_SRC_DIR}/HTTPSocket.h
        ${3RD_UWS_SRC_DIR}/Libuv.h
        ${3RD_UWS_SRC_DIR}/Socket.h
        ${3RD_UWS_SRC_DIR}/WebSocket.h
        ${3RD_UWS_SRC_DIR}/Backend.h
        ${3RD_UWS_SRC_DIR}/Group.h
        ${3RD_UWS_SRC_DIR}/Node.h
        ${3RD_UWS_SRC_DIR}/uWS.h
        ${3RD_UWS_SRC_DIR}/WebSocketProtocol.h
        ${3RD_UWS_SRC_DIR}/Extensions.h
        ${3RD_UWS_SRC_DIR}/Hub.h
        ${3RD_UWS_SRC_DIR}/Networking.h
        ${3RD_UWS_SRC_DIR}/Room.h)

    set(UWS_SRC_CPP 
        ${3RD_UWS_SRC_DIR}/Group.cpp
        ${3RD_UWS_SRC_DIR}/Node.cpp
        ${3RD_UWS_SRC_DIR}/Extensions.cpp
        ${3RD_UWS_SRC_DIR}/Hub.cpp
        ${3RD_UWS_SRC_DIR}/Networking.cpp
        ${3RD_UWS_SRC_DIR}/Epoll.cpp
        ${3RD_UWS_SRC_DIR}/Socket.cpp
        ${3RD_UWS_SRC_DIR}/WebSocket.cpp
        ${3RD_UWS_SRC_DIR}/HTTPSocket.cpp
        ${3RD_UWS_SRC_DIR}/Room.cpp)
endif ()
