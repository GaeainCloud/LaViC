win32 {
    
    DEFINES += USING_DOCTRINESERVICE_EXPORT_LIB

    INCLUDEPATH += \
        $$PWD/../../bin/win64/sdk/src/dyniel/DoctrineClusterService

    CONFIG(debug, debug|release): {
        LIBS += -L$$PWD/../../bin/win64/sdk/lib/debug -lDoctrineClusterService
    }

    CONFIG(release, debug|release): {
        LIBS += -L$$PWD/../../bin/win64/sdk/lib/release -lDoctrineClusterService
    }
}

unix {

    DEFINES += USING_DOCTRINESERVICE_EXPORT_LIB

    INCLUDEPATH += \
        $$PWD/../../bin/lnx/sdk/src/dyniel/DoctrineClusterService
    
    CONFIG(debug, debug|release): {
        LIBS += -L$$PWD/../../bin/lnx/sdk/lib/debug -lDoctrineClusterService
    }

    CONFIG(release, debug|release): {
        LIBS += -L$$PWD/../../bin/lnx/sdk/lib/release -lDoctrineClusterService
    }
}
