QT += core network websockets

TARGET = dynielraw
CONFIG += c++17 console
CONFIG += force_debug_info
CONFIG -= app_bundle

DEFINES +=_CRT_SECURE_NO_DEPRECATE
# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

include($$_PRO_FILE_PWD_/../../projects/gui-app-install.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-dynielcore.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-matlab.pri)

SOURCES += \
    DynielModelSandbox.cpp \
    Utilities.cpp \
    main.cpp



HEADERS += \
    DynielModelSandbox.h \
    Utilities.h





win32 {

DEFINES  -= UNICODE
DEFINES  += UMBCS

}

unix {

LIBS += -lGL \
        -lstdc++fs

}

copyApp(dynielraw)

