
win32: {

    INCLUDEPATH += $$PWD/../3rd/concurrentqueue-master

}

unix {
    CONFIG(debug, debug|release): {
        INCLUDEPATH +=  $$PWD/../3rd/concurrentqueue-master
    }

    CONFIG(release, debug|release): {
        INCLUDEPATH +=  $$PWD/../3rd/concurrentqueue-master
    }
}
