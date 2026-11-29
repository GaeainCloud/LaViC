# genginecore 配置
project(genginecore VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/libexprtk.cmake)
include(${CMAKE_DIR}/sdk_phos_core.cmake)

#file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
#file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)

IF (MSVC)
    add_compile_options(/bigobj)
ENDIF (MSVC)


set(SRCS_H 
    ${CMAKE_CURRENT_SOURCE_DIR}/GengineCommon.h
    ${CMAKE_CURRENT_SOURCE_DIR}/GengineDefines.h
    ${CMAKE_CURRENT_SOURCE_DIR}/GengineFuncContext.h
    ${CMAKE_CURRENT_SOURCE_DIR}/GengineFuncMIMO.h
    ${CMAKE_CURRENT_SOURCE_DIR}/gengine_global.h
    ${CMAKE_CURRENT_SOURCE_DIR}/get_frame_2int_vec.h
    ${CMAKE_CURRENT_SOURCE_DIR}/get_frame_3int_vec.h
    ${CMAKE_CURRENT_SOURCE_DIR}/get_frame_4int_vec.h
    ${CMAKE_CURRENT_SOURCE_DIR}/get_frame_5int_vec.h
    ${CMAKE_CURRENT_SOURCE_DIR}/get_frame_int.h
    ${CMAKE_CURRENT_SOURCE_DIR}/get_frame_str.h
    ${CMAKE_CURRENT_SOURCE_DIR}/set_frame_by_hex.h
    ${CMAKE_CURRENT_SOURCE_DIR}/set_frame_bytes.h
    ${CMAKE_CURRENT_SOURCE_DIR}/set_frame_int32.h)

set(SRCS_CPP 
    ${CMAKE_CURRENT_SOURCE_DIR}/GengineCommon.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/GengineFuncContext.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/GengineFuncMIMO.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/get_frame_2int_vec.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/get_frame_3int_vec.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/get_frame_4int_vec.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/get_frame_5int_vec.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/get_frame_int.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/get_frame_str.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/set_frame_by_hex.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/set_frame_bytes.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/set_frame_int32.cpp)

add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES}
                        ${sdk_phos_core})

target_compile_definitions(${PROJECT_NAME} PRIVATE GENGINE_LIBRARY UNICODE _UNICODE QT_DEPRECATED_WARNINGS )

# install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/gengine/${PROJECT_NAME}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")