QT -= gui

TARGET = genginetool
CONFIG += c++17 console
CONFIG += force_debug_info
CONFIG -= app_bundle

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

include($$_PRO_FILE_PWD_/../../projects/phos-plugin-common.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-genginecore.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-exprtk.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-rapidjson.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-phoscore.pri)


SOURCES += \
        main.cpp

include($$_PRO_FILE_PWD_/../../projects/gui-app-install.pri)

copyApp(genginetool)
