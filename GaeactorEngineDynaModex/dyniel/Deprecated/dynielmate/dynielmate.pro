QT -= gui

TARGET = dynielmate
CONFIG += c++17 console
CONFIG += force_debug_info
CONFIG -= app_bundle

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

include($$_PRO_FILE_PWD_/../../projects/gui-app-install.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-dynielcore.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-matlab.pri)

SOURCES += \
        main.cpp


win32 {

DEFINES  -= UNICODE
DEFINES  += UMBCS

}

unix {

LIBS += -lGL

}

TRANSLATIONS += \
    dynielmate_en_US.ts
CONFIG += lrelease
CONFIG += embed_translations

copyApp(dynielmate)

HEADERS += \
    dynielmate_global.h
