
win32: {

INCLUDEPATH += $$PWD/../../3rd/win64/geos-3.11.2/include

CONFIG(release, debug|release): {
    LIBS += -L$$PWD/../../3rd/win64/geos-3.11.2/lib/release -lgeos
}

CONFIG(debug, debug|release): {
    LIBS += -L$$PWD/../../3rd/win64/geos-3.11.2/lib/debug -lgeos
}
}

