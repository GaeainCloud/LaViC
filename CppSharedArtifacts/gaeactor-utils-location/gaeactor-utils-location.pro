QT = core

CONFIG += c++17

TARGET = gaeactor-utils-location
DEFINES += GAEACTOR_UTILS_LOCATION_LIBRARY
CONFIG += force_debug_info
#CONFIG += shared

TEMPLATE = lib
CONFIG -= app_bundle

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

DEFINES += BUILD_WITH_EASY_PROFILER
DEFINES += WIN32_LEAN_AND_MEAN

include($$_PRO_FILE_PWD_/../projects/sdk-easyprofiler.pri)
include($$_PRO_FILE_PWD_/../projects/dynamic-lib-install.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-loggingservice.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-gaeactor-utils.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-h3.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-onetbb_2021.13.0.pri)

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

HEADERS += \
    $$PWD/gaeactor_utils_location_global.h \
    $$PWD/LocationHelper.h

SOURCES += \
    $$PWD/LocationHelper.cpp

win32: {
LIBS += -ladvapi32
}


copyDynamicLibrary(gaeactor-utils-location)
