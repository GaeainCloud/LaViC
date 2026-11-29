QT       += core gui opengl

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = gaeactor-presentation-test9
CONFIG += c++17

CONFIG += console
CONFIG += force_debug_info
# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

win32 {
QMAKE_CXXFLAGS += /bigobj

}
include($$_PRO_FILE_PWD_/../projects/gui-app-install.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-gaeactor-presentation.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-gaeactor-utils.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-gaeactor-utils-location.pri)

include($$_PRO_FILE_PWD_/../projects/sdk-libassimp.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-libgl.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-libglfw.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-libglm.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-libglew_2.1.0.pri)



SOURCES += \
    main.cpp \
    mainwindow.cpp \
#    src/engine_rex/DrawState_ex.cpp \
#    src/engine_rex/DrawTileCommand_ex.cpp \
#    src/engine_rex/ElevationTextureUtils_ex.cpp \
#    src/engine_rex/EngineContext_ex.cpp \
#    src/engine_rex/GeometryPool_ex.cpp \
#    src/engine_rex/LayerDrawable_ex.cpp \
#    src/engine_rex/LoadTileData_ex.cpp \
#    src/engine_rex/Loader_ex.cpp \
#    src/engine_rex/MaskGenerator_ex.cpp \
#    src/engine_rex/RexTerrainEngineDriver_ex.cpp \
#    src/engine_rex/RexTerrainEngineNode_ex.cpp \
#    src/engine_rex/SelectionInfo_ex.cpp \
#    src/engine_rex/SurfaceNode_ex.cpp \
#    src/engine_rex/TerrainCuller_ex.cpp \
#    src/engine_rex/TerrainRenderData_ex.cpp \
#    src/engine_rex/TileDrawable_ex.cpp \
#    src/engine_rex/TileNodeRegistry_ex.cpp \
#    src/engine_rex/TileNode_ex.cpp \
#    src/engine_rex/Shaders_ex.cpp \
#    src/engine_rex/Unloader_ex.cpp

HEADERS += \
    mainwindow.h \
#    src/engine_rex/Common_ex.h \
#    src/engine_rex/DrawState_ex.h \
#    src/engine_rex/DrawTileCommand_ex.h \
#    src/engine_rex/ElevationTextureUtils_ex.h \
#    src/engine_rex/EngineContext_ex.h \
#    src/engine_rex/GeometryPool_ex.h \
#    src/engine_rex/LayerDrawable_ex.h \
#    src/engine_rex/LoadTileData_ex.h \
#    src/engine_rex/Loader_ex.h \
#    src/engine_rex/MaskGenerator_ex.h \
#    src/engine_rex/RenderBindings_ex.h \
#    src/engine_rex/RexTerrainEngineNode_ex.h \
#    src/engine_rex/RexTerrainEngineOptions_ex.h \
#    src/engine_rex/SelectionInfo_ex.h \
#    src/engine_rex/Shaders_ex.h \
#    src/engine_rex/SurfaceNode_ex.h \
#    src/engine_rex/TerrainCuller_ex.h \
#    src/engine_rex/TerrainRenderData_ex.h \
#    src/engine_rex/TileDrawable_ex.h \
#    src/engine_rex/TileNodeRegistry_ex.h \
#    src/engine_rex/TileNode_ex.h \
#    src/engine_rex/TileRenderModel_ex.h \
#    src/engine_rex/Unloader_ex.h

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

copyApp(gaeactor-presentation-test9)


