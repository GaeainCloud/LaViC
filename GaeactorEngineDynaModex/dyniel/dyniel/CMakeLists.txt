# dyniel 配置
project(dyniel VERSION 1.0 LANGUAGES CXX)

include(${CMAKE_DIR}/sdk_dynielcore.cmake)
include(${CMAKE_DIR}/libmatlab.cmake)
include(${CMAKE_DIR}/libfastrtps.cmake)
include(${CMAKE_DIR}/libtinyxml2.cmake)

#file(GLOB_RECURSE  SRCS_CPP ./*.cpp ./*.c ./*.cxx ./*.pb.cc)
#file(GLOB_RECURSE  SRCS_H ./*.h ./*.hpp ./*.pb.h)

set(SRCS_H 
    ${CMAKE_CURRENT_SOURCE_DIR}/DynielCommon.h
    ${CMAKE_CURRENT_SOURCE_DIR}/DynielGlobals.h
    ${CMAKE_CURRENT_SOURCE_DIR}/TimerSubscriber.h
    ${CMAKE_CURRENT_SOURCE_DIR}/UDPClient.h
    ${CMAKE_CURRENT_SOURCE_DIR}/VariableOperation.h
    ${CMAKE_CURRENT_SOURCE_DIR}/VariableOperationPubSubTypes.h
    ${CMAKE_CURRENT_SOURCE_DIR}/VariableOperationUDP.h
    ${CMAKE_CURRENT_SOURCE_DIR}/configs/DynielConfigs.h
    ${CMAKE_CURRENT_SOURCE_DIR}/configs/DynielConfigsGlobals.h
    ${CMAKE_CURRENT_SOURCE_DIR}/configs/DynielOneVarMapping.h
    ${CMAKE_CURRENT_SOURCE_DIR}/configs/PublisherForDynielMate.h)

set(SRCS_CPP 
    ${CMAKE_CURRENT_SOURCE_DIR}/DynielCommon.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/TimerPubSubTypes.cxx
    ${CMAKE_CURRENT_SOURCE_DIR}/TimerSubscriber.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/UDPClient.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/VariableOperation.cxx
    ${CMAKE_CURRENT_SOURCE_DIR}/VariableOperationPubSubTypes.cxx
    ${CMAKE_CURRENT_SOURCE_DIR}/VariableOperationUDP.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/configs/DynielConfigs.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/configs/DynielOneVarMapping.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/configs/PublisherForDynielMate.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/timer.cxx)

#add_library(${PROJECT_NAME} SHARED ${SRCS_H} ${SRCS_CPP})
add_executable(${PROJECT_NAME} ${SRCS_H} ${SRCS_CPP})

find_package(Qt5 COMPONENTS Network REQUIRED)

set(QT_INCLUDES
    ${Qt5Network_INCLUDE_DIRS})

include_directories(${QT_INCLUDES})
set(QT_LIBRARIES
    Qt5::Network)

if (MSVC)
target_link_libraries(${PROJECT_NAME} 
    ${QT_LIBRARIES}
    ${sdk_dynielcore}
    ${libfastrtps})
else()
target_link_libraries(${PROJECT_NAME} 
                        ${QT_LIBRARIES}
                        ${sdk_dynielcore}
                        ${libfastrtps}
                        ${libtinyxml2})
endif ()

target_compile_definitions(${PROJECT_NAME} PRIVATE UMBCS)

install(TARGETS ${PROJECT_NAME} ARCHIVE DESTINATION lib RUNTIME DESTINATION bin)