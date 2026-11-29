QT = core network concurrent

CONFIG += c++17 cmdline

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
        main.cpp \
        src/EnvironmentService.cpp \
        src/ipc/EnvIpcServer.cpp \
        src/providers/WeatherProviderRt.cpp \
        src/providers/WeatherProviderCustom.cpp \
        src/providers/ElevationProvider.cpp \
        src/providers/BuildingProvider.cpp \
        src/providers/GeoJsonBuildingProvider.cpp \
        src/providers/HydroProvider.cpp \
        src/collision/CollisionEngine.cpp \
        src/adapters/GaeaCommAdapter.cpp

HEADERS += \
        src/EnvironmentService.h \
        src/ipc/EnvIpcServer.h \
        src/providers/IWeatherProvider.h \
        src/providers/WeatherProviderRt.h \
        src/providers/WeatherProviderCustom.h \
        src/providers/IElevationProvider.h \
        src/providers/ElevationProvider.h \
        src/providers/IBuildingProvider.h \
        src/providers/BuildingProvider.h \
        src/providers/GeoJsonBuildingProvider.h \
        src/providers/IHydroProvider.h \
        src/providers/HydroProvider.h \
        src/collision/CollisionEngine.h \
        src/adapters/GaeaCommAdapter.h

DEFINES += HAS_GAEACOMM=0

include($$_PRO_FILE_PWD_/../../projects/sdk-h3.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-geos.pri)

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
