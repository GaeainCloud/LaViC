QT       += core gui

TARGET = gaeactor-process-viewer
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

CONFIG += console
# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0
DEFINES += H5_BUILT_AS_DYNAMIC_LIB


SOURCES += \
    listviewwgt.cpp \
    main.cpp \
    mainwindow.cpp

HEADERS += \
    listviewwgt.h \
    mainwindow.h

FORMS += \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target


include($$_PRO_FILE_PWD_/../../projects/sdk-tinyxml2-9_0_0.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-fastrtps.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-utils.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-comm.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeacomm.pri)
include($$_PRO_FILE_PWD_/../../projects/gui-app-install.pri)


include($$_PRO_FILE_PWD_/../../projects/sdk-easyprofiler.pri)
include($$_PRO_FILE_PWD_/../../projects/phos-plugin-common.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-ecal_5.12.4.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-redis++1_3_12.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-hiredis103.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-loggingservice.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-libcurl.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-libopenssl.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-onetbb_2021.13.0.pri)
include($$_PRO_FILE_PWD_/qtpropertybrowser/qtpropertybrowser.pri)


copyApp(gaeactor-process-viewer)
