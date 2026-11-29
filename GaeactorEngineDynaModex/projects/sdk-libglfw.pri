win32: {
    INCLUDEPATH += $$PWD/../../3rd/win64/glfw/include
    CONFIG(debug, debug|release): {
        LIBS += -L$$PWD/../../3rd/win64/glfw/lib/ -lglfw3
    }
    CONFIG(release, debug|release): {
        LIBS += -L$$PWD/../../3rd/win64/glfw/lib/ -lglfw3
    }
}
