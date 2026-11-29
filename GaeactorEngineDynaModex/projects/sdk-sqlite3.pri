win32: {
INCLUDEPATH += $$PWD/../../3rd/win64/sqlite3/include

CONFIG(release, debug|release): {
    LIBS += -L$$PWD/../../3rd/win64/sqlite3/lib/release -lsqlite
}

CONFIG(debug, debug|release): {
    LIBS += -L$$PWD/../../3rd/win64/sqlite3/lib/debug -lsqlite
}
}


unix {
    CONFIG(debug, debug|release): {
    INCLUDEPATH += $$PWD/../../3rd/lnx/sqlite-3430100/debug/include
    LIBS += -L$$PWD/../../3rd/lnx/sqlite-3430100/debug/lib -lsqlite3
    }

    CONFIG(release, debug|release): {
    INCLUDEPATH += $$PWD/../../3rd/lnx/sqlite-3430100/release/include
    LIBS += -L$$PWD/../../3rd/lnx/sqlite-3430100/release/lib -lsqlite3
    }
}
