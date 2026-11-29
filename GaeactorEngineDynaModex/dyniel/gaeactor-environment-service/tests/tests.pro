TEMPLATE = app
TARGET = test_collision
CONFIG += console c++17
QT += core

SOURCES += \
    test_collision.cpp \
    test_performance.cpp \
    ../src/collision/CollisionEngine.cpp \
    ../src/providers/GeoJsonBuildingProvider.cpp

HEADERS += \
    ../src/collision/CollisionEngine.h \
    ../src/providers/GeoJsonBuildingProvider.h \
    ../src/providers/IBuildingProvider.h \
    ../src/providers/IElevationProvider.h

INCLUDEPATH += ../src/collision ../src/providers

# Include SDK paths from the main project
include($$_PRO_FILE_PWD_/../../../projects/sdk-geos.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-demservice-standalone.pri)

# Mocking IElevationProvider and IBuildingProvider if needed is not required since we include headers
