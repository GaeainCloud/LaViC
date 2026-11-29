win32 {
    INCLUDEPATH += \
        $$_PRO_FILE_PWD_/../bin/win64/sdk/src/mparcore

    CONFIG(debug, debug|release): {
        LIBS += -L$$_PRO_FILE_PWD_/../bin/win64/sdk/lib/debug -lmparcore
    }

    CONFIG(release, debug|release): {
        LIBS += -L$$_PRO_FILE_PWD_/../bin/win64/sdk/lib/release -lmparcore
    }
}

unix {
    INCLUDEPATH += \
        $$_PRO_FILE_PWD_/../bin/lnx/sdk/src/mparcore/



    CONFIG(debug, debug|release): {
        LIBS += -L$$_PRO_FILE_PWD_/../bin/lnx/sdk/lib/debug -lmparcore
    }

    CONFIG(release, debug|release): {
        LIBS += -L$$_PRO_FILE_PWD_/../bin/lnx/sdk/lib/release -lmparcore
    }
}
