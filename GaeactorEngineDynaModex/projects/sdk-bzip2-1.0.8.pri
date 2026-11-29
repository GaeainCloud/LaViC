win32: {
    INCLUDEPATH += $$PWD/../../3rd/win64/bzip2-1.0.8/include
    CONFIG(debug, debug|release): {
        LIBS += -L$$PWD/../../3rd/win64/bzip2-1.0.8/lib/debug \
            -lbzip2d
    }
    CONFIG(release, debug|release): {
        LIBS += -L$$PWD/../../3rd/win64/bzip2-1.0.8/lib/release \
            -lbzip2 
    }
}
