TEMPLATE = app
TARGET = test_elevation
CONFIG += console c++17
QT += core

SOURCES += \
    test_elevation.cpp \
    ../src/providers/ElevationProvider.cpp

HEADERS += \
    ../src/providers/ElevationProvider.h \
    ../src/providers/IElevationProvider.h

INCLUDEPATH += ../src/providers

include($$_PRO_FILE_PWD_/../../../projects/sdk-h3.pri)
