
TARGET = test-agentdata-validator
CONFIG += c++17 console
CONFIG += force_debug_info
CONFIG -= app_bundle

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
        main.cpp

DEFINES +=

#include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-utils.pri)

#include($$_PRO_FILE_PWD_/../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-instagent.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-rapidjson.pri)
#include($$_PRO_FILE_PWD_/../../projects/sdk-gaeaobject.pri)
#include($$_PRO_FILE_PWD_/../../projects/sdk-gaeacomm.pri)
#include($$_PRO_FILE_PWD_/../../projects/sdk-exprtk.pri)
#include($$_PRO_FILE_PWD_/../../projects/sdk-spline.pri)
include($$_PRO_FILE_PWD_/../../projects/gui-app-install.pri)

copyApp(test-agentdata-validator)
