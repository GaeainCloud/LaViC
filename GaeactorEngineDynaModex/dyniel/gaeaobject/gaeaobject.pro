QT += network core
TARGET = gaeaobject
TEMPLATE = lib
CONFIG += c++17 console
CONFIG += force_debug_info
CONFIG -= app_bundle

DEFINES += DEMSERVICESTANDALONE_LIBRARY
DEFINES += GAEAOBJECT_EXPORT_LIBRARY

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0


include($$_PRO_FILE_PWD_/../../projects/dynamic-lib-install.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-rapidjson.pri)

SOURCES += \
    GaeaObjectSerializor.cpp


win32 {

DEFINES  -= UNICODE
DEFINES  += UMBCS

QMAKE_CXXFLAGS += /bigobj

}

unix {

LIBS +=

}


HEADERS += \
    GaeaObjectSerializor.h \
    gaeaobject_export_global.h


copyDynamicLibrary(gaeaobject)
