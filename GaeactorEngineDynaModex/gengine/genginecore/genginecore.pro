
TARGET = genginecore
TEMPLATE = lib
DEFINES += GENGINE_LIBRARY

CONFIG += force_debug_info
CONFIG += c++17

# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    GengineCommon.cpp \
    GengineFuncContext.cpp \
    GengineFuncMIMO.cpp \
    get_frame_2int_vec.cpp \
    get_frame_3int_vec.cpp \
    get_frame_4int_vec.cpp \
    get_frame_5int_vec.cpp \
    get_frame_int.cpp \
    get_frame_str.cpp \
    set_frame_by_hex.cpp \
    set_frame_bytes.cpp \
    set_frame_int32.cpp

HEADERS += \
    GengineCommon.h \
    GengineDefines.h \
    GengineFuncContext.h \
    GengineFuncMIMO.h \
    gengine_global.h \
    get_frame_2int_vec.h \
    get_frame_3int_vec.h \
    get_frame_4int_vec.h \
    get_frame_5int_vec.h \
    get_frame_int.h \
    get_frame_str.h \
    set_frame_by_hex.h \
    set_frame_bytes.h \
    set_frame_int32.h

include($$_PRO_FILE_PWD_/../../projects/dynamic-lib-install.pri)
include($$_PRO_FILE_PWD_/../../projects/phos-plugin-common.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-exprtk.pri)

win32 {

DEFINES  -= UNICODE
QMAKE_CXXFLAGS += /bigobj

}

unix {

LIBS += -lGL

}

copyDynamicLibrary(genginecore)

