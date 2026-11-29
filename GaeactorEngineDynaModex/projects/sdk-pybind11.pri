
win32: {

INCLUDEPATH += $$PWD/../../3rd/win64/pybind11-master/include
INCLUDEPATH += $$PWD/../../3rd/win64/python_3_12_2/include

CONFIG(debug, debug|release): {
    LIBS +=  -L$$PWD/../../3rd/win64/python_3_12_2/libs -lpython312
}

CONFIG(release, debug|release): {
    LIBS +=  -L$$PWD/../../3rd/win64/python_3_12_2/libs -lpython312
}

}


unix {
    INCLUDEPATH +=  $$PWD/../../3rd/lnx/pybind11-master/include
    CONFIG(debug, debug|release): {
    INCLUDEPATH += $$PWD/../../3rd/lnx/Python-3.12.2/debug/include/python3.12
        LIBS +=  -L$$PWD/../../3rd/lnx/Python-3.12.2/debug/lib -lpython3.12
    }

    CONFIG(release, debug|release): {
    INCLUDEPATH += $$PWD/../../3rd/lnx/Python-3.12.2/release/include/python3.12
        LIBS +=  -L$$PWD/../../3rd/lnx/Python-3.12.2/release/lib -lpython3.12
    }
}
