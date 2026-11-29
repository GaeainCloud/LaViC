QT = core gui

CONFIG += c++17 cmdline

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

include($$_PRO_FILE_PWD_/../projects/mpar-app-install.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-mpar.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../DynaModex/projects/sdk-concurrentqueue.pri)
include($$_PRO_FILE_PWD_/../../DynaModex/projects/sdk-clapack.pri)

include($$_PRO_FILE_PWD_/../../DynaModex/projects/phos-plugin-common.pri)
include($$_PRO_FILE_PWD_/../../DynaModex/projects/sdk-gaeacomm.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-gaeactor-utils.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-libcurl.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-libopenssl.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-redis++1_3_12.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-hiredis103.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-easyprofiler.pri)
include($$_PRO_FILE_PWD_/../../gaeactor/projects/sdk-loggingservice.pri)

SOURCES += \
        MPARMainService.cpp \
        MotionService/MotionDataDriverService.cpp \
        MotionService/UtilitiesServiceEx.cpp \
        RDP/DouglasPeucker.cpp \
        main.cpp

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

HEADERS += \
    MPARMainService.h \
    MotionService/MotionDataDriverService.h \
    MotionService/UtilitiesServiceEx.h \
    RDP/DouglasPeucker.h \
    RDP/Utils.h

copyApp(MPAR-Service)
