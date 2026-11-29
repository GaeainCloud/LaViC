win32 {
    
    DEFINES += USING_COMMCLUSTERSERVICE_EXPORT_LIB

    INCLUDEPATH += \
        $$PWD/../../bin/win64/sdk/src/dyniel/CommClusterService

    CONFIG(debug, debug|release): {
        LIBS += -L$$PWD/../../bin/win64/sdk/lib/debug -lCommClusterService
    }

    CONFIG(release, debug|release): {
        LIBS += -L$$PWD/../../bin/win64/sdk/lib/release -lCommClusterService
    }
}

unix {

    DEFINES += USING_COMMCLUSTERSERVICE_EXPORT_LIB

    INCLUDEPATH += \
        $$PWD/../../bin/lnx/sdk/src/dyniel/CommClusterService
    
    CONFIG(debug, debug|release): {
        LIBS += -L$$PWD/../../bin/lnx/sdk/lib/debug -lCommClusterService
    }

    CONFIG(release, debug|release): {
        LIBS += -L$$PWD/../../bin/lnx/sdk/lib/release -lCommClusterService
    }
}
