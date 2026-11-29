QT = core

TARGET = test-rcs
CONFIG += force_debug_info
CONFIG += c++17 cmdline

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000
# disables all the APIs deprecated before Qt 6.0.0


# https://doc.qt.io/qt-5/qfloat16.html
DEFINES += QT_NO_FLOAT16_OPERATORS

include($$_PRO_FILE_PWD_/../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-clapack.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-rcs.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-rcs-plugin-install.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeavariable.pri)
include($$_PRO_FILE_PWD_/../../projects/gui-app-install.pri)

SOURCES += \
        main.cpp


copyApp(test-rcs)
