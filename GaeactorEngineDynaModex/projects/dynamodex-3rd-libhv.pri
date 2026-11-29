
win32: {

DEFINES += WIN32_LEAN_AND_MEAN
INCLUDEPATH += $$PWD/../../3rd/win64/libhv-1.3.0/build_bin/include
INCLUDEPATH += $$PWD/../../3rd/win64/libhv-1.3.0/build_bin/include/evpp
INCLUDEPATH += $$PWD/../../3rd/win64/libhv-1.3.0/build_bin/include/hv
win32:CONFIG(release, debug|release):    LIBS += -L$$PWD/../../3rd/win64/libhv-1.3.0/build_bin/lib/release -lhv
else:win32:CONFIG(debug, debug|release): LIBS += -L$$PWD/../../3rd/win64/libhv-1.3.0/build_bin/lib/debug -lhv

}

unix {
    CONFIG(debug, debug|release): {
        INCLUDEPATH +=  $$PWD/../../3rd/lnx/libhv-1.3.0/Debug/include
        INCLUDEPATH +=  $$PWD/../../3rd/lnx/libhv-1.3.0/Debug/include/evpp
        INCLUDEPATH +=  $$PWD/../../3rd/lnx/libhv-1.3.0/Debug/include/hv
        LIBS += -L$$PWD/../../3rd/lnx/libhv-1.3.0/Debug/lib -lhv
    }

    CONFIG(release, debug|release): {
        INCLUDEPATH +=  $$PWD/../../3rd/lnx/libhv-1.3.0/Release/include
        INCLUDEPATH +=  $$PWD/../../3rd/lnx/libhv-1.3.0/Release/include/evpp
        INCLUDEPATH +=  $$PWD/../../3rd/lnx/libhv-1.3.0/Release/include/hv
        LIBS += -L$$PWD/../../3rd/lnx/libhv-1.3.0/Release/lib -lhv
    }
}

macx: {

INCLUDEPATH += $$PWD/../../3rd/win64/libhv-master/install/include

}
