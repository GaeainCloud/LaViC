

win32: {

CONFIG(debug, debug|release): {
include/aff3ct-3.0.2
    INCLUDEPATH += $$PWD/../../3rd/win64/aff3ct/Debug/include/aff3ct-3.0.2/aff3ct
    INCLUDEPATH += $$PWD/../../3rd/win64/aff3ct/Debug/include/aff3ct-3.0.2/cli
    INCLUDEPATH += $$PWD/../../3rd/win64/aff3ct/Debug/include/aff3ct-3.0.2/MIPP
    INCLUDEPATH += $$PWD/../../3rd/win64/aff3ct/Debug/include/aff3ct-3.0.2/date
    INCLUDEPATH += $$PWD/../../3rd/win64/aff3ct/Debug/include/aff3ct-3.0.2/rang
    LIBS      += -L$$PWD/../../3rd/win64/aff3ct/Debug/lib -laff3ct-3.0.2
}
else: CONFIG(release, debug|release):   {
    INCLUDEPATH += $$PWD/../../3rd/win64/aff3ct/Release/include/aff3ct-3.0.2/aff3ct
    INCLUDEPATH += $$PWD/../../3rd/win64/aff3ct/Release/include/aff3ct-3.0.2/cli
    INCLUDEPATH += $$PWD/../../3rd/win64/aff3ct/Release/include/aff3ct-3.0.2/MIPP
    INCLUDEPATH += $$PWD/../../3rd/win64/aff3ct/Release/include/aff3ct-3.0.2/date
    INCLUDEPATH += $$PWD/../../3rd/win64/aff3ct/Release/include/aff3ct-3.0.2/rang
    LIBS      += -L$$PWD/../../3rd/win64/aff3ct/Release/lib -laff3ct-3.0.2
}

}

unix {

CONFIG(debug, debug|release): {
    INCLUDEPATH += $$PWD/../../3rd/lnx/aff3ct-3.0.2/Debug/include/aff3ct-3.0.2/aff3ct
    INCLUDEPATH += $$PWD/../../3rd/lnx/aff3ct-3.0.2/Debug/include/aff3ct-3.0.2/cli
    INCLUDEPATH += $$PWD/../../3rd/lnx/aff3ct-3.0.2/Debug/include/aff3ct-3.0.2/MIPP
    INCLUDEPATH += $$PWD/../../3rd/lnx/aff3ct-3.0.2/Debug/include/aff3ct-3.0.2/date
    INCLUDEPATH += $$PWD/../../3rd/lnx/aff3ct-3.0.2/Debug/include/aff3ct-3.0.2/rang
    LIBS      += -L$$PWD/../../3rd/lnx/aff3ct-3.0.2/Debug/lib -laff3ct-3.0.2
}

CONFIG(release, debug|release):   {
    INCLUDEPATH += $$PWD/../../3rd/lnx/aff3ct-3.0.2/Release/include/aff3ct-3.0.2/aff3ct
    INCLUDEPATH += $$PWD/../../3rd/lnx/aff3ct-3.0.2/Release/include/aff3ct-3.0.2/cli
    INCLUDEPATH += $$PWD/../../3rd/lnx/aff3ct-3.0.2/Release/include/aff3ct-3.0.2/MIPP
    INCLUDEPATH += $$PWD/../../3rd/lnx/aff3ct-3.0.2/Release/include/aff3ct-3.0.2/date
    INCLUDEPATH += $$PWD/../../3rd/lnx/aff3ct-3.0.2/Release/include/aff3ct-3.0.2/rang
    LIBS      += -L$$PWD/../../3rd/lnx/aff3ct-3.0.2/Release/lib -laff3ct-3.0.2
}
}

