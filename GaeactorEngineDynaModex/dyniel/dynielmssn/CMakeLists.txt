# dynielmssn 配置
project(dynielmssn VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/sdk_dynielcore.cmake)
include(${CMAKE_DIR}/sdk_phos_core.cmake)
include(${CMAKE_DIR}/libhv.cmake)

#file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
#file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)

set(SRCS_H 
    ${CMAKE_CURRENT_SOURCE_DIR}/DynielConfigs.h
    ${CMAKE_CURRENT_SOURCE_DIR}/DynielConfigsConstants.h
    ${CMAKE_CURRENT_SOURCE_DIR}/DynielMssn.h
    ${CMAKE_CURRENT_SOURCE_DIR}/DynielMssnCommon.h
    ${CMAKE_CURRENT_SOURCE_DIR}/DynielStatePool.h
    ${CMAKE_CURRENT_SOURCE_DIR}/dynielmssn_global.h)

set(SRCS_CPP 
    ${CMAKE_CURRENT_SOURCE_DIR}/DynielConfigs.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/DynielMssn.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/DynielMssnCommon.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/DynielStatePool.cpp)

add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES}
                        ${sdk_phos_core}
                        ${sdk_dynielcore}
                        ${libhv})

target_compile_definitions(${PROJECT_NAME} PRIVATE DYNIELMSSN_LIBRARY UMBCS)

# install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/dyniel/${PROJECT_NAME}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")