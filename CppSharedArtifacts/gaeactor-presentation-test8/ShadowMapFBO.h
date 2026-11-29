#ifndef SHADOWMAPFBO_H
#define SHADOWMAPFBO_H

#include <osg/Texture2D>
#include <osg/FrameBufferObject>
#include <osg/StateSet>
#include <osg/Node>
#include <osg/Group>
#include <osg/Geode>
#include <osg/Geometry>
#include <osg/MatrixTransform>
#include <osgViewer/Viewer>

class ShadowMapFBO {
public:
    ShadowMapFBO(uint16_t shadowMapWidth, uint16_t shadowMapHeight);

    uint16_t GetShadowMapWidth() const;

    uint16_t GetShadowMapHeight() const;
    osg::ref_ptr<osg::Texture2D> GetShadowMap() const;
    osg::ref_ptr<osg::FrameBufferObject> GetFBO() const;
    void InitFBO();

private:
    uint16_t _shadowMapWidth;
    uint16_t _shadowMapHeight;
    osg::ref_ptr<osg::Texture2D> _shadowMap;
    osg::ref_ptr<osg::FrameBufferObject> _frameBuffer;
};

#endif // MAINWINDOW_H
