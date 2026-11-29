win32: {
    INCLUDEPATH += $$PWD/../../3rd/win64/assimp/include
    CONFIG(debug, debug|release): {
        LIBS += -L$$PWD/../../3rd/win64/assimp/lib/debug/assimp-vc141-mtd.lib
        LIBS += -L$$PWD/../../3rd/win64/assimp/lib/debug/zlibstaticd.lib
    }
    CONFIG(release, debug|release): {
        LIBS += -L$$PWD/../../3rd/win64/assimp/lib/releae/assimp-vc141-mt.lib
        LIBS += -L$$PWD/../../3rd/win64/assimp/lib/releae/zlibstatic.lib
    }
}
