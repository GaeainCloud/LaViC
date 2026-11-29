include($$_PRO_FILE_PWD_/../projects/sdk-osg_3.6.5.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-osgearth_2.10.2.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-geos-3.11.2.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-gdal-3.7.0.pri)

include($$_PRO_FILE_PWD_/../projects/sdk-libassimp.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-libfreeimage.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-libfreetype2.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-libstb.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-libgl.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-libglfw.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-libglm.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-libglad.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-libkhr.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-libfbx.pri)
win32 {
    INCLUDEPATH += \
        $$PWD/../../bin/win64/sdk/src/gaeactor-presentation

    CONFIG(debug, debug|release): {
        LIBS += -L$$PWD/../../bin/win64/sdk/lib/debug -lgaeactor-presentation
    }

    CONFIG(release, debug|release): {
        LIBS += -L$$PWD/../../bin/win64/sdk/lib/release -lgaeactor-presentation
    }
}

unix {
    INCLUDEPATH += \
        $$PWD/../../bin/lnx/sdk/src/gaeactor-presentation

    CONFIG(debug, debug|release): {
        LIBS += -L$$PWD/../../bin/lnx/sdk/lib/debug -lgaeactor-presentation
    }

    CONFIG(release, debug|release): {
        LIBS += -L$$PWD/../../bin/lnx/sdk/lib/release -lgaeactor-presentation
    }
}


