# demservice-standalone 配置
project(demservice-standalone VERSION 1.0 LANGUAGES CXX)


#file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
#file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)


set(SRCS_H 
    ${CMAKE_CURRENT_SOURCE_DIR}/DemserviceStandalone.h
    ${CMAKE_CURRENT_SOURCE_DIR}/demservice_standalone_global.h
    ${CMAKE_CURRENT_SOURCE_DIR}/srtmHgtReader.h)

set(SRCS_CPP 
    ${CMAKE_CURRENT_SOURCE_DIR}/DemserviceStandalone.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/srtmHgtReader.c)

add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES})

target_compile_definitions(${PROJECT_NAME} PRIVATE DEMSERVICESTANDALONE_LIBRARY UNICODE _UNICODE)

# install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/dyniel/${PROJECT_NAME}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")
