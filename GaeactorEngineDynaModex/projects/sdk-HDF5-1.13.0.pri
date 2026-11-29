win32: {
INCLUDEPATH += $$PWD/../../3rd/win64/HDF5-1.13.0/include

CONFIG(release, debug|release): {
    LIBS += -L$$PWD/../../3rd/win64/HDF5-1.13.0/lib/release -lhdf5 -lhdf5_cpp -lhdf5_hl -lhdf5_tools  -lhdf5_hl_cpp
}

CONFIG(debug, debug|release): {
    LIBS += -L$$PWD/../../3rd/win64/HDF5-1.13.0/lib/debug -lhdf5_D -lhdf5_cpp_D -lhdf5_hl_D -lhdf5_tools_D  -lhdf5_hl_cpp_D
}
}


unix {

    CONFIG(debug, debug|release): {
    INCLUDEPATH += $$PWD/../../3rd/lnx/hdf5-1.14.4-3/Debug/include
    LIBS += -L$$PWD/../../3rd/lnx/hdf5-1.14.4-3/Debug/lib -lhdf5_D -lhdf5_cpp_D -lhdf5_hl_D -lhdf5_tools_D  -lhdf5_hl_cpp_D
    }

    CONFIG(release, debug|release): {    
        INCLUDEPATH += $$PWD/../../3rd/lnx/hdf5-1.14.4-3/Release/include
        LIBS += -L$$PWD/../../3rd/lnx/hdf5-1.14.4-3/Release/lib -lhdf5 -lhdf5_cpp -lhdf5_hl -lhdf5_tools  -lhdf5_hl_cpp
    }
}
