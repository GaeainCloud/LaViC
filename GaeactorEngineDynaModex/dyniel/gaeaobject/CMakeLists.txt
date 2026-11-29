# gaeaobject 配置
project(gaeaobject VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/sdk.cmake)
include(${CMAKE_DIR}/lib3rd.cmake)

#file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
#file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)
IF (MSVC)
    add_compile_options(/bigobj)
ENDIF (MSVC)

set(SRCS_H 
    ${CMAKE_CURRENT_SOURCE_DIR}/GaeaObjectSerializor.h
    ${CMAKE_CURRENT_SOURCE_DIR}/gaeaobject_export_global.h)

set(SRCS_CPP 
    ${CMAKE_CURRENT_SOURCE_DIR}/GaeaObjectSerializor.cpp)

add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES}
                        ${LIB3RD_LIBRARIES})

target_compile_definitions(${PROJECT_NAME} PRIVATE GAEAOBJECT_EXPORT_LIBRARY UMBCS DEMSERVICESTANDALONE_LIBRARY)

# install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/dyniel/${PROJECT_NAME}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")
