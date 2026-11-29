
win32: {
CONFIG(release, debug|release): {
    INCLUDEPATH += $$PWD/../../3rd/win64/taskflow-3.8.0/debug/include
}

CONFIG(debug, debug|release): {
    INCLUDEPATH += $$PWD/../../3rd/win64/taskflow-3.8.0/release/include
}
}

unix {
CONFIG(debug, debug|release): {
    INCLUDEPATH += $$PWD/../../3rd/lnx/taskflow-3.8.0/Debug/include
}

CONFIG(release, debug|release): {
    INCLUDEPATH += $$PWD/../../3rd/lnx/taskflow-3.8.0/Relase/include
}
}
