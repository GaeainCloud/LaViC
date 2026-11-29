# sarcore 配置
project(sarcore VERSION 1.0 LANGUAGES CXX)


include(${CMAKE_DIR}/lib3rd.cmake)
include(${CMAKE_DIR}/libfftw3.cmake)
include(${CMAKE_DIR}/sdk_loggingservice.cmake)

#file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
#file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)

set(SRCS_H 
    ${CMAKE_CURRENT_SOURCE_DIR}/SARCore.h
    ${CMAKE_CURRENT_SOURCE_DIR}/SARParameters.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Utilities.h
    ${CMAKE_CURRENT_SOURCE_DIR}/sar_export_globals.h)

set(SRCS_CPP 
    ${CMAKE_CURRENT_SOURCE_DIR}/SARCore.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/SARParameters.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Utilities.cpp)

add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES}                        
                        ${LIB3RD_LIBRARIES}
                        ${libfftw3}
                        ${sdk_loggingservice})

target_compile_definitions(${PROJECT_NAME} PRIVATE SAR_LIBRARY UNICODE _UNICODE QT_DEPRECATED_WARNINGS)

# install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/dyniel/${PROJECT_NAME}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")
