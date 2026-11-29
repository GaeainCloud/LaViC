win32 {
    INCLUDEPATH += \
        $$_PRO_FILE_PWD_/../bin/win64/sdk/src/sarcore

    CONFIG(debug, debug|release): {
        LIBS += -L$$_PRO_FILE_PWD_/../bin/win64/sdk/lib/debug -lsarcore
    }

    CONFIG(release, debug|release): {
        LIBS += -L$$_PRO_FILE_PWD_/../bin/win64/sdk/lib/release -lsarcore
    }
}

unix {
    INCLUDEPATH += \
        $$_PRO_FILE_PWD_/../bin/lnx/sdk/src/sarcore/



    CONFIG(debug, debug|release): {
        LIBS += -L$$_PRO_FILE_PWD_/../bin/lnx/sdk/lib/debug -lsarcore
    }

    CONFIG(release, debug|release): {
        LIBS += -L$$_PRO_FILE_PWD_/../bin/lnx/sdk/lib/release -lsarcore
    }
}
