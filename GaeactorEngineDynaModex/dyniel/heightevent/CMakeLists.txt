# heightevent 配置
project(heightevent VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/sdk.cmake)
include(${CMAKE_DIR}/lib3rd.cmake)

#file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
#file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)

set(SRCS_H 
    ${CMAKE_CURRENT_SOURCE_DIR}/HeightEventCommon.h
    ${CMAKE_CURRENT_SOURCE_DIR}/HeightEventFactory.h
    ${CMAKE_CURRENT_SOURCE_DIR}/HeightEventPlugins.h
    ${CMAKE_CURRENT_SOURCE_DIR}/HeightEvent.h
    ${CMAKE_CURRENT_SOURCE_DIR}/HeightEventBase.h
    ${CMAKE_CURRENT_SOURCE_DIR}/HeightEventInterface.h
    ${CMAKE_CURRENT_SOURCE_DIR}/HeightEvent_export_globals.h)

set(SRCS_CPP     
    ${CMAKE_CURRENT_SOURCE_DIR}/HeightEventCommon.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/HeightEventFactory.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/HeightEvent.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/HeightEventBase.cpp)


add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES}
                        ${SDK_LIBRARIES}
                        ${LIB3RD_LIBRARIES}
                        ${sdk_gaeavariable})

target_compile_definitions(${PROJECT_NAME} PRIVATE HeightEvent_EXPORT_LIBRARY UNICODE _UNICODE)

# install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/dyniel/${PROJECT_NAME}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")

