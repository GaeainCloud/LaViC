QT += core network
TARGET = dyniel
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
include($$_PRO_FILE_PWD_/../../projects/sdk-tinyxml2-9_0_0.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-fastrtps.pri)

SOURCES += \
        DynielCommon.cpp \
        TimerPubSubTypes.cxx \
        TimerSubscriber.cpp \
        UDPClient.cpp \
        VariableOperation.cxx \
        VariableOperationPubSubTypes.cxx \
        VariableOperationUDP.cpp \
        configs/DynielConfigs.cpp \
        configs/DynielOneVarMapping.cpp \
        configs/PublisherForDynielMate.cpp \
        main.cpp \
        timer.cxx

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

copyApp(dyniel)

HEADERS += \
    DynielCommon.h \
    DynielGlobals.h \
    TimerSubscriber.h \
    UDPClient.h \
    VariableOperation.h \
    VariableOperationPubSubTypes.h \
    VariableOperationUDP.h \
    configs/DynielConfigs.h \
    configs/DynielConfigsGlobals.h \
    configs/DynielOneVarMapping.h \
    configs/PublisherForDynielMate.h
