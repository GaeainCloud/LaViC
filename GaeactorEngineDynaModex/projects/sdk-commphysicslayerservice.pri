win32 {
    
#    DEFINES += USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB

    INCLUDEPATH += \
        $$(DYNAMODEX_ROOT)/../bin/win64/sdk/src/dyniel/CommPhysicsLayerService

    CONFIG(debug, debug|release): {
        LIBS += -L$$(DYNAMODEX_ROOT)/../bin/win64/sdk/lib/debug -lCommPhysicsLayerService
    }

    CONFIG(release, debug|release): {
        LIBS += -L$$(DYNAMODEX_ROOT)/../bin/win64/sdk/lib/release -lCommPhysicsLayerService
    }
}

unix {

#    DEFINES += USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB

    INCLUDEPATH += \
        $$(DYNAMODEX_ROOT)/dyniel/CommPhysicsLayerService
    
    CONFIG(debug, debug|release): {
        LIBS += -L$$(DYNAMODEX_ROOT)/../bin/lnx/sdk/lib/debug -lCommPhysicsLayerService
    }

    CONFIG(release, debug|release): {
        LIBS += -L$$(DYNAMODEX_ROOT)/../bin/lnx/sdk/lib/release -lCommPhysicsLayerService
    }
}
