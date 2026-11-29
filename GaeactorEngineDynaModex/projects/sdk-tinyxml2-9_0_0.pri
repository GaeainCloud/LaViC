win32: {

}


unix {
    CONFIG(debug, debug|release): {
        INCLUDEPATH +=  $$PWD/../../3rd/lnx/tinyxml2-9.0.0/Debug/include
        LIBS += -L$$PWD/../../3rd/lnx/tinyxml2-9.0.0/Debug/lib -ltinyxml2
    }

    CONFIG(release, debug|release): {
        INCLUDEPATH +=  $$PWD/../../3rd/lnx/tinyxml2-9.0.0/Release/include
        LIBS += -L$$PWD/../../3rd/lnx/tinyxml2-9.0.0/Release/lib -ltinyxml2
    }
}
