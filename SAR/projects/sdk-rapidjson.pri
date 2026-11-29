
win32: {

INCLUDEPATH += $$PWD/../../3rd/win64/rapidjson-1.1.0/include

}


unix {
    CONFIG(debug, debug|release): {
        INCLUDEPATH +=  $$PWD/../../3rd/lnx/rapidjson/Debug/include
    }

    CONFIG(release, debug|release): {
        INCLUDEPATH +=  $$PWD/../../3rd/lnx/rapidjson/Release/include
    }
}
