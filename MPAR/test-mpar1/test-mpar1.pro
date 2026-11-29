
TARGET = test-mpar1
CONFIG += c++17 console
CONFIG += force_debug_info
CONFIG -= app_bundle
QT += sql

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

include($$_PRO_FILE_PWD_/../projects/mpar-app-install.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-mpar.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-clapack.pri)


CONFIG(debug, debug|release): {
    LIBS += -L$$_PRO_FILE_PWD_/libduckdb-windows-amd64 -lduckdb
}

CONFIG(release, debug|release): {
    LIBS += -L$$_PRO_FILE_PWD_/libduckdb-windows-amd64 -lduckdb
}

SOURCES += \
        main.cpp

copyApp(test-mpar1)

