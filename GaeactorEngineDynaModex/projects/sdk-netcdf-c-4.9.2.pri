win32: {
    INCLUDEPATH += $$PWD/../../3rd/win64/netcdf-c-4.9.2/include
    CONFIG(debug, debug|release): {
        LIBS += -L$$PWD/../../3rd/win64/netcdf-c-4.9.2/lib/debug \
            -lnetcdf
    }
    CONFIG(release, debug|release): {
        LIBS += -L$$PWD/../../3rd/win64/netcdf-c-4.9.2/lib/release \
            -lnetcdf 
    }
}
