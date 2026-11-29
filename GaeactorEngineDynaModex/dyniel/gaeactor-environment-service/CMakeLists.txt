project(gaeactor-environment-service VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/sdk.cmake)
include(${CMAKE_DIR}/lib3rd.cmake)

IF (MSVC)
    add_compile_options(/bigobj)
ENDIF (MSVC)

find_package(Qt5 COMPONENTS Core REQUIRED)
find_package(Qt5 COMPONENTS Network REQUIRED)

set(QT_INCLUDES
    ${Qt5Core_INCLUDE_DIRS}
    ${Qt5Network_INCLUDE_DIRS})

include_directories(${QT_INCLUDES})
set(QT_LIBRARIES
    Qt5::Core
    Qt5::Network)

set(SRCS_H
    ${CMAKE_CURRENT_SOURCE_DIR}/src/EnvironmentService.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ipc/EnvIpcServer.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/providers/IWeatherProvider.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/providers/WeatherProviderRt.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/providers/WeatherProviderCustom.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/providers/IElevationProvider.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/providers/ElevationProvider.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/providers/IBuildingProvider.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/providers/BuildingProvider.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/providers/GeoJsonBuildingProvider.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/providers/IHydroProvider.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/providers/HydroProvider.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/collision/CollisionEngine.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/adapters/GaeaCommAdapter.h)

set(SRCS_CPP
    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/EnvironmentService.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ipc/EnvIpcServer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/providers/WeatherProviderRt.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/providers/WeatherProviderCustom.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/providers/ElevationProvider.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/providers/BuildingProvider.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/providers/GeoJsonBuildingProvider.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/providers/HydroProvider.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/collision/CollisionEngine.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/adapters/GaeaCommAdapter.cpp)

add_executable(${PROJECT_NAME} ${SRCS_H} ${SRCS_CPP})

target_link_libraries(${PROJECT_NAME}
    ${QT_LIBRARIES}
    ${SDK_LIBRARIES}
    ${LIB3RD_LIBRARIES})

target_compile_definitions(${PROJECT_NAME} PRIVATE HAS_GAEACOMM=0)

install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin)
