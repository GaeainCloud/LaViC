
win32: {

#INCLUDEPATH += $$PWD/../../3rd/win64/spline-master/src

# https://github.com/snsinfu/cxx-spline
INCLUDEPATH += $$PWD/../../3rd/win64/cxx-spline-master/include

}

unix {
    INCLUDEPATH +=  $$PWD/../../3rd/lnx/cxx-spline-master/include
}