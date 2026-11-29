

include($$PWD/sdk-rapidjson.pri)
include($$PWD/sdk-armadillo.pri)

win32: {

INCLUDEPATH += $$PWD/../../bin/win64/sdk/src/gengine/genginecore
    CONFIG(debug, debug|release): {
        LIBS += -L$$PWD/../../bin/win64/sdk/lib/debug -lgenginecore
    }

    CONFIG(release, debug|release): {
        LIBS += -L$$PWD/../../bin/win64/sdk/lib/release -lgenginecore
    }

}

unix:{

INCLUDEPATH += $$PWD/../../bin/lnx/sdk/src/gengine/genginecore
    CONFIG(debug, debug|release): {
        LIBS += -L$$PWD/../../bin/lnx/sdk/lib/debug -lgenginecore
    }

    CONFIG(release, debug|release): {
        LIBS += -L$$PWD/../../bin/lnx/sdk/lib/release  -lgenginecore
    }
}
CONFIG += force_debug_info
