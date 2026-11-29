

win32: {
    INCLUDEPATH += $$PWD/../../bin/win64/sdk/src/gengine/phos-core

    CONFIG(debug, debug|release): {
        LIBS += -L$$PWD/../../bin/win64/sdk/lib/debug -lphos-core
    }

    CONFIG(release, debug|release): {
        LIBS += -L$$PWD/../../bin/win64/sdk/lib/release -lphos-core
    }

}

unix:{
    INCLUDEPATH += $$PWD/../../bin/lnx/sdk/src/gengine/phos-core
    CONFIG(debug, debug|release): {
        LIBS += -L$$PWD/../../bin/lnx/sdk/lib/debug -lphos-core
    }

    CONFIG(release, debug|release): {
        LIBS += -L$$PWD/../../bin/lnx/sdk/lib/release -lphos-core
    }
}
CONFIG += force_debug_info
