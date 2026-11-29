

win32 : {
CONFIG(debug, debug|release):           LIBS += -L$$PWD/../3rd/clapack/win64 -lblasd
else: CONFIG(release, debug|release):   LIBS += -L$$PWD/../3rd/clapack/win64 -lblas
CONFIG(debug, debug|release):           LIBS += -L$$PWD/../3rd/clapack/win64 -llibf2cd
else: CONFIG(release, debug|release):   LIBS += -L$$PWD/../3rd/clapack/win64 -llibf2c
CONFIG(debug, debug|release):           LIBS += -L$$PWD/../3rd/clapack/win64 -llapackd
else: CONFIG(release, debug|release):   LIBS += -L$$PWD/../3rd/clapack/win64 -llapack
}

macx : {

}

unix {
    CONFIG(debug, debug|release): {
        LIBS += -L$$PWD/../3rd/lnx/clapack-3.2.1-CMAKE/Debug -lblasd
        LIBS += -L$$PWD/../3rd/lnx/clapack-3.2.1-CMAKE/Debug -lf2c
        LIBS += -L$$PWD/../3rd/lnx/clapack-3.2.1-CMAKE/Debug -llapackd
    }

    CONFIG(release, debug|release): {
        LIBS += -L$$PWD/../3rd/lnx/clapack-3.2.1-CMAKE/Release -lblas
        LIBS += -L$$PWD/../3rd/lnx/clapack-3.2.1-CMAKE/Release -lf2c
        LIBS += -L$$PWD/../3rd/lnx/clapack-3.2.1-CMAKE/Release -llapack
    }
}
