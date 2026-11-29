



include($$PWD/sdk-rapidjson.pri)
include($$PWD/sdk-armadillo.pri)

win32: {
INCLUDEPATH += $$PWD/../../bin/win64/sdk/src/gengine/phos-core/
INCLUDEPATH += $$PWD/../../bin/win64/sdk/src/gengine/phos-core/plugin-core
INCLUDEPATH += $$PWD/../../bin/win64/sdk/src/gengine/phos-core/core
INCLUDEPATH += $$PWD/../../bin/win64/sdk/src/gengine/phos-core/core/frame
INCLUDEPATH += $$PWD/../../bin/win64/sdk/src/gengine/phos-core/core/frame/definitions
INCLUDEPATH += $$PWD/../../bin/win64/sdk/src/gengine/phos-core/core/frame/instances
INCLUDEPATH += $$PWD/../../bin/win64/sdk/src/gengine/phos-core/common
INCLUDEPATH += $$PWD/../../bin/win64/sdk/src/gengine/phos-core/jsonschema
INCLUDEPATH += $$PWD/../../bin/win64/sdk/src/gengine/phos-core/globals
    CONFIG(debug, debug|release): {
        LIBS += -L$$PWD/../../bin/win64/sdk/lib/debug -lphos-core
    }

    CONFIG(release, debug|release): {
        LIBS += -L$$PWD/../../bin/win64/sdk/lib/release -lphos-core
    }

}

unix:{
INCLUDEPATH += $$PWD/../../bin/lnx/sdk/src/gengine/phos-core/
INCLUDEPATH += $$PWD/../../bin/lnx/sdk/src/gengine/phos-core/plugin-core
INCLUDEPATH += $$PWD/../../bin/lnx/sdk/src/gengine/phos-core/core
INCLUDEPATH += $$PWD/../../bin/lnx/sdk/src/gengine/phos-core/core/frame
INCLUDEPATH += $$PWD/../../bin/lnx/sdk/src/gengine/phos-core/core/frame/definitions
INCLUDEPATH += $$PWD/../../bin/lnx/sdk/src/gengine/phos-core/core/frame/instances
INCLUDEPATH += $$PWD/../../bin/lnx/sdk/src/gengine/phos-core/common
INCLUDEPATH += $$PWD/../../bin/lnx/sdk/src/gengine/phos-core/jsonschema
INCLUDEPATH += $$PWD/../../bin/lnx/sdk/src/gengine/phos-core/globals
CONFIG(debug, debug|release): {
    LIBS += -L$$PWD/../../bin/lnx/sdk/lib/debug -lphos-core
}

CONFIG(release, debug|release): {
    LIBS += -L$$PWD/../../bin/lnx/sdk/lib/release -lphos-core
}
}
CONFIG += force_debug_info
