
win32 : {
    INCLUDEPATH += $$PWD/../../3rd/win64/matlab2022b_sdk/rtw/c/src
    INCLUDEPATH += $$PWD/../../3rd/win64/matlab2022b_sdk/simulink/include
}


unix {
    INCLUDEPATH +=  $$PWD/../../3rd/lnx/matlab2022b_sdk/rtw/c/src
    INCLUDEPATH +=  $$PWD/../../3rd/lnx/matlab2022b_sdk/simulink/include
}
