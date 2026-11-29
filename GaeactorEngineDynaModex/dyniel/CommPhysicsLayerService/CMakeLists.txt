# CommPhysicsLayerService 配置
project(CommPhysicsLayerService VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/sdk.cmake)
include(${CMAKE_DIR}/lib3rd.cmake)

#file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
#file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)

option(USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB "Build as shared library" OFF) # 添加可配置选项

set(SRCS_H 
    ${CMAKE_CURRENT_SOURCE_DIR}/CommPhysicsLayerService_global.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CommPhysicalLayerServiceManager.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CommPhysicsLayerService_interface.h
    ${CMAKE_CURRENT_SOURCE_DIR}/eventdriverparamdefine.h)

set(SRCS_CPP     
    ${CMAKE_CURRENT_SOURCE_DIR}/CommPhysicalLayerServiceManager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CommPhysicsLayerService_interface.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp)

if(USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB)
    add_compile_definitions (USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB)
    add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})
else()
    add_executable(${PROJECT_NAME} ${SRCS_H} ${SRCS_CPP})
endif()

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES}
                        ${SDK_LIBRARIES}
                        ${LIB3RD_LIBRARIES}
                        ${sdk_gaeavariable}
                        ${sdk_gaeacomm}
                        ${sdk_gaeactor_comm}
                        ${sdk_propagator}
                        ${sdk_gaingraph}
                        ${sdk_freqdist}
                        ${sdk_commcluster}
                        ${sdk_radionoise}
                        ${sdk_instagent})
                        
if(USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB)
    target_compile_definitions(${PROJECT_NAME} PRIVATE COMMPHYSICALLAYERSERVICELIBRARY UNICODE _UNICODE BUILD_WITH_EASY_PROFILER)

    # install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
    install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
    install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
            DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/dyniel/${PROJECT_NAME}
            FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")
else()
    target_compile_definitions(${PROJECT_NAME} PRIVATE  UNICODE _UNICODE BUILD_WITH_EASY_PROFILER)

    install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 
endif()

