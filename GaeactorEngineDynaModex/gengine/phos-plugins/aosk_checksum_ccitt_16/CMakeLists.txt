# aosk_checksum_ccitt_16 配置
project(aosk_checksum_ccitt_16 VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/sdk_phos_core.cmake)

file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)

add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra)
endif()

find_package(Qt5 COMPONENTS Widgets REQUIRED)
find_package(Qt5 COMPONENTS Network REQUIRED)
find_package(Qt5 COMPONENTS Gui REQUIRED)

set(QT_INCLUDES
    ${Qt5Widgets_INCLUDE_DIRS}
    ${Qt5Network_INCLUDE_DIRS}
    ${Qt5Gui_INCLUDE_DIRS})

include_directories(${QT_INCLUDES})
set(QT_LIBRARIES
    Qt5::Widgets
    Qt5::Network
    Qt5::Gui)

target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES}
                        ${sdk_phos_core})

target_compile_definitions(${PROJECT_NAME} PRIVATE QT_PLUGIN UNICODE _UNICODE QT_NO_FLOAT16_OPERATORS )

# install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
if(MSVC)
install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib/gengine/phos-plugins/${PROJECT_NAME} RUNTIME DESTINATION bin/installer/data/plugins) 
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/gengine/phos-plugins/${PROJECT_NAME}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")

install(DIRECTORY ${CMAKE_INSTALL_PREFIX}/lib/gengine/phos-plugins/${PROJECT_NAME}
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/lib/${CMAKE_BUILD_TYPE}/gengine/phos-plugins)
        
install(DIRECTORY ${CMAKE_INSTALL_PREFIX}/bin/installer/data/plugins
    DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/bin/${CMAKE_BUILD_TYPE}/installer/data)

install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
    DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/bin/${CMAKE_BUILD_TYPE}/installer/data/plugins
    FILES_MATCHING PATTERN ${PROJECT_NAME}.json) 
ELSE()
    install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin) 

    install(DIRECTORY ${CMAKE_INSTALL_PREFIX}/lib/
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/lib/installer/data/plugins
        FILES_MATCHING PATTERN *${PROJECT_NAME}.so* )

    install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
            DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/include/gengine/phos/plugins/${PROJECT_NAME}
            FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")

    install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/
        DESTINATION ${DEPLOY_PATH}/${PLATFORM_DIR}/lib/installer/data/plugins
        FILES_MATCHING PATTERN ${PROJECT_NAME}.json) 
    file(REMOVE ${DEPLOY_PATH}/${PLATFORM_DIR}/lib/*${PROJECT_NAME}.so*) 
ENDIF(MSVC)  