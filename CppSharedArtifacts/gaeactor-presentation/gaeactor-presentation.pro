QT = core gui opengl network
CONFIG += c++17

TARGET = gaeactor-presentation
DEFINES += GAEACTOR_PRESENTATION_LIBRARY
CONFIG += force_debug_info

TEMPLATE = lib
CONFIG -= app_bundle

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0



DEFINES += USING_QT_OPENGL_FUNCTION
DEFINES += USING_SHADER


DEFINES += BUILD_WITH_EASY_PROFILER

include($$_PRO_FILE_PWD_/../projects/dynamic-lib-install.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-gaeactor-utils.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-gaeactor-utils-location.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-easyprofiler.pri)

include($$_PRO_FILE_PWD_/../projects/sdk-osg_3.6.5.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-osgearth_2.10.2.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-geos-3.11.2.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-gdal-3.7.0.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-libopenssl.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-libcurl.pri)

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
include($$_PRO_FILE_PWD_/../projects/sdk-triangle.pri)



HEADERS += \
    components/Triangluation.h \
    components/httpclient/tilehttpclient.hpp \
    components/mapmath.hpp \
    gaeactor_presentation_global.h \
    gaeactor_comm_processor.h \
    components/TaskThreadPoolEx.h \
    components/function.h \
    widget2d/DrawItem.h \
    widget2d/DrawTextItem.h \
    widget2d/IconItem.hpp \
    widget2d/Shader.h \
    widget2d/TextCharTexture.h \
    widget2d/TextCharacter.h \
    widget2d/colorbuffer.hpp \
    widget2d/framebuffer.hpp \
    widget2d/map2deditwidget.h \
    widget2d/map2dwidget.h \
    widget2d/maprender.h \
    widget2d/maprendererfbo.h \
    widget2d/maptexturebuffer.h \
    widget2d/pickidmanager.h \
    widget2d/pickingobject.h \
    widget2d/pickingtexture.h \
    widget3d/CacheTargetAreaMBTiles.h \
    widget3d/CommDef.h \
    widget3d/CommFunc.h \
    widget3d/FieldNode.h \
    widget3d/LoadLocalMBTiles.h \
    widget3d/MapModelNode.h \
    widget3d/MapSceneData.h \
    widget3d/ModelSceneData.h \
    widget3d/NodeAnimatCallBack.h \
    widget3d/NodeInstance.h \
    widget3d/NodeOutLine.h \
    widget3d/NodeStateCallBack.h \
    widget3d/OSGManager.h \
    widget3d/TravelManipulatorEx.h \
    widget3d/UserCustomEventHandler.h \
    widget3d/graphicelements/Cone.h \
    widget3d/graphicelements/Cylinder.h \
    widget3d/graphicelements/PointExCube.h \
    widget3d/graphicelements/PointExCube2.h \
    widget3d/graphicelements/PolygonCube.h \
    widget3d/graphicelements/PolygonCubeEx.h \
    widget3d/graphicelements/PolygonCubeEx2.h \
    widget3d/graphicelements/PolygonCubeEx3.h \
    widget3d/QtOsgWidget.h \
    widget3d/SceneData.h \
    widget3d/ShpLoader.h \
    widget3d/graphicelements/Pyramid.h \
    widget3d/graphicelements/PyramidEx.h \
    widget3d/graphicelements/Sphere.h \
    widget3d/graphicelements/TrackingPath.h \
    widget3d/TravelManipulator.h \
    widget3d/UserPickEventHandler.h \
    widget3d/graphicelements/TrackingPathCube.h \
    widget3d/graphicelements/TrackingPathEx.h \
    widget3d/graphicelements/utils/GeoNode.h \
    widget3d/graphicelements/utils/TextNode.h \
    widget3d/renderer.h \
    widget3d/renderthread.h \
    widget3d/texturebuffer.h \

SOURCES += \
    components/Triangluation.cpp \
    components/function.cpp \
    components/httpclient/tilehttpclient.cpp \
    widget2d/DrawItem.cpp \
    widget2d/DrawTextItem.cpp \
    widget2d/IconItem.cpp \
    widget2d/Shader.cpp \
    widget2d/TextCharTexture.cpp \
    widget2d/TextCharacter.cpp \
    widget2d/framebuffer.cpp \
    widget2d/map2deditwidget.cpp \
    widget2d/map2dwidget.cpp \
    widget2d/maprender.cpp \
    widget2d/maprendererfbo.cpp \
    widget2d/maptexturebuffer.cpp \
    widget2d/pickidmanager.cpp \
    widget2d/pickingobject.cpp \
    widget2d/pickingtexture.cpp \
    widget3d/CacheTargetAreaMBTiles.cpp \
    widget3d/CommFunc.cpp \
    widget3d/FieldNode.cpp \
    widget3d/LoadLocalMBTiles.cpp \
    widget3d/MapModelNode.cpp \
    widget3d/MapSceneData.cpp \
    widget3d/ModelSceneData.cpp \
    widget3d/NodeAnimatCallBack.cpp \
    widget3d/NodeInstance.cpp \
    widget3d/NodeOutLine.cpp \
    widget3d/NodeStateCallBack.cpp \
    widget3d/OSGManager.cpp \
    widget3d/TravelManipulatorEx.cpp \
    widget3d/UserCustomEventHandler.cpp \
    widget3d/graphicelements/Cone.cpp \
    widget3d/graphicelements/Cylinder.cpp \
    widget3d/graphicelements/PointExCube.cpp \
    widget3d/graphicelements/PointExCube2.cpp \
    widget3d/graphicelements/PolygonCube.cpp \
    widget3d/graphicelements/PolygonCubeEx.cpp \
    widget3d/graphicelements/PolygonCubeEx2.cpp \
    widget3d/graphicelements/PolygonCubeEx3.cpp \
    widget3d/QtOsgWidget.cpp \
    widget3d/SceneData.cpp \
    widget3d/ShpLoader.cpp \
    widget3d/graphicelements/Pyramid.cpp \
    widget3d/graphicelements/PyramidEx.cpp \
    widget3d/graphicelements/Sphere.cpp \
    widget3d/graphicelements/TrackingPath.cpp \
    widget3d/TravelManipulator.cpp \
    widget3d/UserPickEventHandler.cpp \
    widget3d/graphicelements/TrackingPathCube.cpp \
    widget3d/graphicelements/TrackingPathEx.cpp \
    widget3d/graphicelements/utils/GeoNode.cpp \
    widget3d/graphicelements/utils/TextNode.cpp \
    widget3d/renderer.cpp \
    widget3d/renderthread.cpp \
    widget3d/texturebuffer.cpp \



# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target


copyDynamicLibrary(gaeactor-presentation)
