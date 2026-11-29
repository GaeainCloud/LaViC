win32: {

    #DEFINES += ARMA_USE_FFTW3
    INCLUDEPATH += \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsDIS \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsDIS/src \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsGenIO \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsGenIO/src \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsGeodata \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsGeodata/src \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsPacketIO \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsPacketIO/src \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsProfiling \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsProfiling/common \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsProfiling/src \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsTrackingFiliters \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsTrackingFiliters/src \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsUtil \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsUtil/src \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsUtilScript \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsUtilScript/src \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfCore \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfCore/src \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfCore/src/comm \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfCore/src/dis \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfCore/src/event_pipe \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfCore/src/ext \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfCore/src/mover \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfCore/src/observer \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfCore/src/processor \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfCore/src/script \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfCore/src/sensor \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfCore/src/traffic \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfCore/src/xio \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfCore/src/xio_sim \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfUtil/src \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsBrawler \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsBrawler/src \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfMil \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfMil/src \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfMil/src/comm \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfMil/src/dis \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfMil/src/ew \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfMil/src/mover \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfMil/src/observer \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfMil/src/processor \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfMil/src/script \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfMil/src/sensor \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfMil/src/weapon \
        $$PWD/../../3rd/win64/afsim-2.9.0/sdk/src/afsWsfMil/src/xio

    CONFIG(debug, debug|release): {
       LIBS += -L$$PWD/../../3rd/win64/afsim-2.9.0/sdk/lib/debug -lafsDIS
       LIBS += -L$$PWD/../../3rd/win64/afsim-2.9.0/sdk/lib/debug -lafsGenIO
       LIBS += -L$$PWD/../../3rd/win64/afsim-2.9.0/sdk/lib/debug -lafsGeodata
       LIBS += -L$$PWD/../../3rd/win64/afsim-2.9.0/sdk/lib/debug -lafsPacketIO
       LIBS += -L$$PWD/../../3rd/win64/afsim-2.9.0/sdk/lib/debug -lafsProfiling
       LIBS += -L$$PWD/../../3rd/win64/afsim-2.9.0/sdk/lib/debug -lafsTrackingFiliters
       LIBS += -L$$PWD/../../3rd/win64/afsim-2.9.0/sdk/lib/debug -lafsUtil
       LIBS += -L$$PWD/../../3rd/win64/afsim-2.9.0/sdk/lib/debug -lafsUtilScript
       LIBS += -L$$PWD/../../3rd/win64/afsim-2.9.0/sdk/lib/debug -lafsWsfCore
       LIBS += -L$$PWD/../../3rd/win64/afsim-2.9.0/sdk/lib/debug -lafsWsfUtil
       LIBS += -L$$PWD/../../3rd/win64/afsim-2.9.0/sdk/lib/debug -lafsBrawler
       LIBS += -L$$PWD/../../3rd/win64/afsim-2.9.0/sdk/lib/debug -lafsWsfMil
    }

    CONFIG(release, debug|release): {
        LIBS += -L$$PWD/../../3rd/win64/afsim-2.9.0/sdk/lib/release -lafsDIS
        LIBS += -L$$PWD/../../3rd/win64/afsim-2.9.0/sdk/lib/release -lafsGenIO
        LIBS += -L$$PWD/../../3rd/win64/afsim-2.9.0/sdk/lib/release -lafsGeodata
        LIBS += -L$$PWD/../../3rd/win64/afsim-2.9.0/sdk/lib/release -lafsPacketIO
        LIBS += -L$$PWD/../../3rd/win64/afsim-2.9.0/sdk/lib/release -lafsProfiling
        LIBS += -L$$PWD/../../3rd/win64/afsim-2.9.0/sdk/lib/release -lafsTrackingFiliters
        LIBS += -L$$PWD/../../3rd/win64/afsim-2.9.0/sdk/lib/release -lafsUtil
        LIBS += -L$$PWD/../../3rd/win64/afsim-2.9.0/sdk/lib/release -lafsUtilScript
        LIBS += -L$$PWD/../../3rd/win64/afsim-2.9.0/sdk/lib/release -lafsWsfCore
        LIBS += -L$$PWD/../../3rd/win64/afsim-2.9.0/sdk/lib/release -lafsWsfUtil
        LIBS += -L$$PWD/../../3rd/win64/afsim-2.9.0/sdk/lib/release -lafsBrawler
        LIBS += -L$$PWD/../../3rd/win64/afsim-2.9.0/sdk/lib/release -lafsWsfMil
    }

}

unix {

    INCLUDEPATH += \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsDIS \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsDIS/src \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsGenIO \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsGenIO/src \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsGeodata \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsGeodata/src \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsPacketIO \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsPacketIO/src \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsProfiling \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsProfiling/common \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsProfiling/src \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsTrackingFiliters \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsTrackingFiliters/src \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsUtil \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsUtil/src \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsUtilScript \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsUtilScript/src \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfCore \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfCore/src \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfCore/src/comm \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfCore/src/dis \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfCore/src/event_pipe \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfCore/src/ext \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfCore/src/mover \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfCore/src/observer \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfCore/src/processor \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfCore/src/script \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfCore/src/sensor \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfCore/src/traffic \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfCore/src/xio \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfCore/src/xio_sim \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfUtil/src \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsBrawler \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsBrawler/src \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfMil \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfMil/src \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfMil/src/comm \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfMil/src/dis \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfMil/src/ew \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfMil/src/mover \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfMil/src/observer \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfMil/src/processor \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfMil/src/script \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfMil/src/sensor \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfMil/src/weapon \
        $$PWD/../../3rd/lnx/afsim-2.9.0/sdk/src/afsWsfMil/src/xio

    CONFIG(debug, debug|release): {
       LIBS += -L$$PWD/../../3rd/lnx/afsim-2.9.0/sdk/lib/debug -lafsDIS
       LIBS += -L$$PWD/../../3rd/lnx/afsim-2.9.0/sdk/lib/debug -lafsGenIO
       LIBS += -L$$PWD/../../3rd/lnx/afsim-2.9.0/sdk/lib/debug -lafsGeodata
       LIBS += -L$$PWD/../../3rd/lnx/afsim-2.9.0/sdk/lib/debug -lafsPacketIO
       LIBS += -L$$PWD/../../3rd/lnx/afsim-2.9.0/sdk/lib/debug -lafsProfiling
       LIBS += -L$$PWD/../../3rd/lnx/afsim-2.9.0/sdk/lib/debug -lafsTrackingFiliters
       LIBS += -L$$PWD/../../3rd/lnx/afsim-2.9.0/sdk/lib/debug -lafsUtil
       LIBS += -L$$PWD/../../3rd/lnx/afsim-2.9.0/sdk/lib/debug -lafsUtilScript
       LIBS += -L$$PWD/../../3rd/lnx/afsim-2.9.0/sdk/lib/debug -lafsWsfCore
       LIBS += -L$$PWD/../../3rd/lnx/afsim-2.9.0/sdk/lib/debug -lafsWsfUtil
       LIBS += -L$$PWD/../../3rd/lnx/afsim-2.9.0/sdk/lib/debug -lafsBrawler
       LIBS += -L$$PWD/../../3rd/lnx/afsim-2.9.0/sdk/lib/debug -lafsWsfMil
    }

    CONFIG(release, debug|release): {
        LIBS += -L$$PWD/../../3rd/lnx/afsim-2.9.0/sdk/lib/release -lafsDIS
        LIBS += -L$$PWD/../../3rd/lnx/afsim-2.9.0/sdk/lib/release -lafsGenIO
        LIBS += -L$$PWD/../../3rd/lnx/afsim-2.9.0/sdk/lib/release -lafsGeodata
        LIBS += -L$$PWD/../../3rd/lnx/afsim-2.9.0/sdk/lib/release -lafsPacketIO
        LIBS += -L$$PWD/../../3rd/lnx/afsim-2.9.0/sdk/lib/release -lafsProfiling
        LIBS += -L$$PWD/../../3rd/lnx/afsim-2.9.0/sdk/lib/release -lafsTrackingFiliters
        LIBS += -L$$PWD/../../3rd/lnx/afsim-2.9.0/sdk/lib/release -lafsUtil
        LIBS += -L$$PWD/../../3rd/lnx/afsim-2.9.0/sdk/lib/release -lafsUtilScript
        LIBS += -L$$PWD/../../3rd/lnx/afsim-2.9.0/sdk/lib/release -lafsWsfCore
        LIBS += -L$$PWD/../../3rd/lnx/afsim-2.9.0/sdk/lib/release -lafsWsfUtil
        LIBS += -L$$PWD/../../3rd/lnx/afsim-2.9.0/sdk/lib/release -lafsBrawler
        LIBS += -L$$PWD/../../3rd/lnx/afsim-2.9.0/sdk/lib/release -lafsWsfMil
    }
}
