
win32: {

INCLUDEPATH += $$PWD/../../3rd/win64/ChaiScript-6.1.0
#DEFINES += _UNICODE
#QMAKE_CXXFLAGS += -D_MBCS
#DEFINES += UMBCS
}

unix {
    INCLUDEPATH +=  $$PWD/../../3rd/lnx/ChaiScript-6.1.0
}
