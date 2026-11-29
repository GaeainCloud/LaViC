QT = core

TARGET = test-gaeacomm
CONFIG += force_debug_info
CONFIG += c++17 cmdline

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

include($$_PRO_FILE_PWD_/../../projects/sdk-gaeaobject.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeacomm.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-fastrtps.pri)
#include($$_PRO_FILE_PWD_/../../projects/sdk-sqlite-orm.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-sqlite3.pri)
include($$_PRO_FILE_PWD_/../../projects/gui-app-install.pri)

SOURCES += \
        main.cpp


copyApp(test-gaeacomm)
