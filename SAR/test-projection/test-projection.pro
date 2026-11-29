
TARGET = test-projection
CONFIG += c++17 console
CONFIG += force_debug_info
CONFIG -= app_bundle
QT += sql

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

include($$_PRO_FILE_PWD_/../projects/sar-app-install.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-sar.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-clapack.pri)

SOURCES += \
        ContextData.cpp \
        Projector.cpp \
        hilbert.cpp \
        main.cpp


HEADERS += \
    ContextData.h \
    Projector.h \
    hilbert.h \
    stl_reader.h


copyApp(test-projection)
