win32 {
    
#    DEFINES += USING_SENSORCLUSTERSERVICE_EXPORT_LIB

    INCLUDEPATH += \
        $$PWD/../../bin/win64/sdk/src/dyniel/SensorClusterService

    CONFIG(debug, debug|release): {
        LIBS += -L$$PWD/../../bin/win64/sdk/lib/debug -lSensorClusterService
    }

    CONFIG(release, debug|release): {
        LIBS += -L$$PWD/../../bin/win64/sdk/lib/release -lSensorClusterService
    }
}

unix {

#    DEFINES += USING_SENSORCLUSTERSERVICE_EXPORT_LIB

    INCLUDEPATH += \
        $$(DYNAMODEX_ROOT)/dyniel/SensorClusterService
    
    CONFIG(debug, debug|release): {
        LIBS += -L$$PWD/../../bin/lnx/sdk/lib/debug -lSensorClusterService
    }

    CONFIG(release, debug|release): {
        LIBS += -L$$PWD/../../bin/lnx/sdk/lib/release -lSensorClusterService
    }
}
