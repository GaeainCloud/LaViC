QT -= gui


TARGET = loggingservice

TEMPLATE = lib
DEFINES += LOGGINGSERVICE_LIBRARY

CONFIG += c++11
CONFIG += force_debug_info

# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

DEFINES += BUILD_WITH_EASY_PROFILER

include($$_PRO_FILE_PWD_/../projects/sdk-easyprofiler.pri)

include($$_PRO_FILE_PWD_/../projects/dynamic-lib-install.pri)

SOURCES += \
    easylogging++.cpp \
    loghelper.cpp

HEADERS += \
    easylogging++.h \
    loggingservice_global.h \
    loggingservice_global_define.h \
    loghelper.h

# Default rules for deployment.
unix {
    target.path = /usr/lib
}
!isEmpty(target.path): INSTALLS += target

copyDynamicLibrary(loggingservice)
