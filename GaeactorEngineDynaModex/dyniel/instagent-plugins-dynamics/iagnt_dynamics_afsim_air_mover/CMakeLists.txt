# iagnt_dynamics_afsim_air_mover 配置
project(iagnt_dynamics_afsim_air_mover VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/sdk.cmake)
include(${CMAKE_DIR}/lib3rd.cmake)

# file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
# file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)

set(SRCS_H 
    ${CMAKE_CURRENT_SOURCE_DIR}/iagnt_dynamics_afsim_air_mover.h
    ${CMAKE_CURRENT_SOURCE_DIR}/AFSimAirMover.h
    ${CMAKE_CURRENT_SOURCE_DIR}/AFSimAirMoverV2.h
    ${CMAKE_CURRENT_SOURCE_DIR}/AFSimAirMoverV3.h)

set(SRCS_CPP 
    ${CMAKE_CURRENT_SOURCE_DIR}/iagnt_dynamics_afsim_air_mover.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/AFSimAirMover.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/AFSimAirMoverV2.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/AFSimAirMoverV3.cpp)


add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra)
endif()

find_package(Qt5 COMPONENTS Widgets REQUIRED)
find_package(Qt5 COMPONENTS Network REQUIRED)
find_package(Qt5 COMPONENTS Gui REQUIRED)
find_package(Qt5 COMPONENTS WebSockets)

set(QT_INCLUDES
    ${Qt5Widgets_INCLUDE_DIRS}
    ${Qt5Network_INCLUDE_DIRS}
    ${Qt5Gui_INCLUDE_DIRS}
    ${Qt5WebSockets_INCLUDE_DIRS})

include_directories(${QT_INCLUDES})
set(QT_LIBRARIES
    Qt5::Widgets
    Qt5::Network
    Qt5::Gui
    Qt5::WebSockets)

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES}
                        ${SDK_LIBRARIES}
                        ${LIB3RD_LIBRARIES}
                        ${sdk_instagent})

target_compile_definitions(${PROJECT_NAME} PRIVATE QT_PLUGIN UNICODE _UNICODE QT_NO_FLOAT16_OPERATORS )

# install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
if(MSVC)
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib/apps/DynaModex/dynamics/plugins/${PROJECT_NAME} RUNTIME DESTINATION bin/apps/DynaModex/dynamics/plugins) 
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/dyniel/dynamics-plugins/${PROJECT_NAME}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")

install(DIRECTORY ${CMAKE_INSTALL_PREFIX}/lib/apps/DynaModex/dynamics/plugins/${PROJECT_NAME}
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/lib/${CMAKE_BUILD_TYPE}/dyniel/dynamics-plugins)
        
install(DIRECTORY ${CMAKE_INSTALL_PREFIX}/bin/apps/DynaModex/dynamics/plugins
    DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/bin/${CMAKE_BUILD_TYPE}/apps/DynaModex/dynamics)

install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
    DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/bin/${CMAKE_BUILD_TYPE}/apps/DynaModex/dynamics/plugins
    FILES_MATCHING PATTERN ${PROJECT_NAME}.json) 
ELSE()
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 

install(DIRECTORY ${CMAKE_INSTALL_PREFIX}/lib/
    DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/lib/apps/DynaModex/dynamics/plugins
    FILES_MATCHING PATTERN *${PROJECT_NAME}.so* )

install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
    DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/dyniel/dynamics-plugins/${PROJECT_NAME}
    FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")

install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
    DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/lib/apps/DynaModex/dynamics/plugins
    FILES_MATCHING PATTERN ${PROJECT_NAME}.json) 
    file(REMOVE ${DEPLOY_PATH}/${PLATFORM_DIR}/lib/*${PROJECT_NAME}.so*)
ENDIF(MSVC)  