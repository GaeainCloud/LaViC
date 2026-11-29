
win32: {

INCLUDEPATH += $$PWD/../../3rd/win64/matplotplusplus-master/install/release/include

win32:CONFIG(release, debug|release):    LIBS += -L$$PWD/../../3rd/win64/matplotplusplus-master/install/release/lib -lmatplot
else:win32:CONFIG(debug, debug|release): LIBS += -L$$PWD/../../3rd/win64/matplotplusplus-master/install/debug/lib -lmatplot

win32:CONFIG(release, debug|release):    LIBS += -L$$PWD/../../3rd/win64/matplotplusplus-master/install/release/lib/Matplot++ -lnodesoup
else:win32:CONFIG(debug, debug|release): LIBS += -L$$PWD/../../3rd/win64/matplotplusplus-master/install/debug/lib/Matplot++ -lnodesoup


LIBS += -luser32 -lgdi32 -lshell32
}


unix {
    CONFIG(debug, debug|release): {
        INCLUDEPATH +=  $$PWD/../../3rd/lnx/matplotplusplus/Debug/include
        LIBS += -L$$PWD/../../3rd/lnx/matplotplusplus/Debug/lib -lmatplot
        LIBS += -L$$PWD/../../3rd/lnx/matplotplusplus/Debug/lib/Matplot++ -lnodesoup
    }

    CONFIG(release, debug|release): {
        INCLUDEPATH +=  $$PWD/../../3rd/lnx/matplotplusplus/Release/include
        LIBS += -L$$PWD/../../3rd/lnx/matplotplusplus/Release/lib -lmatplot
        LIBS += -L$$PWD/../../3rd/lnx/matplotplusplus/Release/lib/Matplot++ -lnodesoup
    }
}
