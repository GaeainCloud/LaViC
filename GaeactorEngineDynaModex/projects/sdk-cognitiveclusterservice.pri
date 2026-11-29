win32 {
    
    DEFINES += USING_COGNITIVECLUSTERSERVICE_EXPORT_LIB

    INCLUDEPATH += \
        $$PWD/../../bin/win64/sdk/src/dyniel/CognitiveClusterService

    CONFIG(debug, debug|release): {
        LIBS += -L$$PWD/../../bin/win64/sdk/lib/debug -lCognitiveClusterService
    }

    CONFIG(release, debug|release): {
        LIBS += -L$$PWD/../../bin/win64/sdk/lib/release -lCognitiveClusterService
    }
}

unix {

    DEFINES += USING_COGNITIVECLUSTERSERVICE_EXPORT_LIB

    INCLUDEPATH += \
        $$PWD/../../bin/lnx/sdk/src/dyniel/CognitiveClusterService
    
    CONFIG(debug, debug|release): {
        LIBS += -L$$PWD/../../bin/lnx/sdk/lib/debug -lCognitiveClusterService
    }

    CONFIG(release, debug|release): {
        LIBS += -L$$PWD/../../bin/lnx/sdk/lib/release -lCognitiveClusterService
    }
}
