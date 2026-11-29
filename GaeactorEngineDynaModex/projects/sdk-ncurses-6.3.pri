
win32: {
}

unix {
    CONFIG(debug, debug|release): {
        INCLUDEPATH +=  $$PWD/../../3rd/lnx/ncurses-6.3/debug/include
        LIBS += -L$$PWD/../../3rd/lnx/ncurses-6.3/debug/lib -lform -lform_g -lmenu -lmenu_g -lncurses++ -lncurses -lncurses++_g -lncurses_g -lpanel -lpanel_g
    }

    CONFIG(release, debug|release): {
        INCLUDEPATH +=  $$PWD/../../3rd/lnx/ncurses-6.3/release/include
        LIBS += -L$$PWD/../../3rd/lnx/ncurses-6.3/release/lib -lform -lform_g -lmenu -lmenu_g -lncurses++ -lncurses -lncurses++_g -lncurses_g -lpanel -lpanel_g
    }
}