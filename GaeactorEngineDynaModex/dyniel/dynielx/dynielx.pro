QT += network
TARGET = dynielx
CONFIG += c++17 console
CONFIG += force_debug_info
CONFIG -= app_bundle

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

include($$_PRO_FILE_PWD_/../../projects/gui-app-install.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-dynielcore.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-dynielmssn.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-matlab.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-rapidjson.pri)
include($$_PRO_FILE_PWD_/../../projects/dynamodex-3rd-libhv.pri)
include($$_PRO_FILE_PWD_/../../projects/dynamodex-3rd-cpptime.pri)
include($$_PRO_FILE_PWD_/../../projects/phos-plugin-common.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-tinyxml2-9_0_0.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-fastrtps.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-phoscore.pri)

SOURCES += \
        main.cpp

win32 {

DEFINES  -= UNICODE
DEFINES  += UMBCS

}

unix {

LIBS += -lGL \
        -lfastrtps \
        -lfastcdr \
        -lstdc++fs

}

copyApp(dynielx)

HEADERS +=
