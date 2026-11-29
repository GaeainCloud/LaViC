win32 {
    INCLUDEPATH += \
        $$(DYNAMODEX_ROOT)/../bin/win64/sdk/src/dyniel/gaeaflux

    CONFIG(debug, debug|release): {
        LIBS += -L$$(DYNAMODEX_ROOT)/../bin/win64/sdk/lib/debug -lgaeaflux
    }

    CONFIG(release, debug|release): {
        LIBS += -L$$(DYNAMODEX_ROOT)/../bin/win64/sdk/lib/release -lgaeaflux
    }
}

unix {
    INCLUDEPATH += \
        $$(DYNAMODEX_ROOT)/dyniel/gaeaflux
    
    CONFIG(debug, debug|release): {
        LIBS += -L$$(DYNAMODEX_ROOT)/../bin/lnx/sdk/lib/debug -lgaeaflux
    }

    CONFIG(release, debug|release): {
        LIBS += -L$$(DYNAMODEX_ROOT)/../bin/lnx/sdk/lib/release -lgaeaflux
    }
}
