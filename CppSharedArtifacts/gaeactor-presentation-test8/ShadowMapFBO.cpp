#pragma execution_character_set("utf-8")
#include "ShadowMapFBO.h"
#include <osgDB/readFile>

ShadowMapFBO::ShadowMapFBO(uint16_t shadowMapWidth, uint16_t shadowMapHeight)
    : _shadowMapWidth(shadowMapWidth), _shadowMapHeight(shadowMapHeight)
{
    InitFBO();
}

uint16_t ShadowMapFBO::GetShadowMapWidth() const
{
    return _shadowMapWidth;
}

uint16_t ShadowMapFBO::GetShadowMapHeight() const
{
    return _shadowMapHeight;
}

osg::ref_ptr<osg::Texture2D> ShadowMapFBO::GetShadowMap() const
{
    return _shadowMap;
}

osg::ref_ptr<osg::FrameBufferObject> ShadowMapFBO::GetFBO() const
{
    return _frameBuffer;
}

void ShadowMapFBO::InitFBO() {
    // 创建深度纹理
    _shadowMap = new osg::Texture2D;
    _shadowMap->setTextureSize(_shadowMapWidth, _shadowMapHeight);
    _shadowMap->setInternalFormat(GL_DEPTH_COMPONENT32);
    _shadowMap->setSourceFormat(GL_DEPTH_COMPONENT);
    _shadowMap->setSourceType(GL_FLOAT);
    _shadowMap->setFilter(osg::Texture::MIN_FILTER, osg::Texture::LINEAR);
    _shadowMap->setFilter(osg::Texture::MAG_FILTER, osg::Texture::LINEAR);
    _shadowMap->setWrap(osg::Texture::WRAP_S, osg::Texture::CLAMP_TO_BORDER);
    _shadowMap->setWrap(osg::Texture::WRAP_T, osg::Texture::CLAMP_TO_BORDER);

    osg::Vec4 borderColor(1.0f, 1.0f, 1.0f, 1.0f);
    _shadowMap->setBorderColor(borderColor);

    // 创建FBO
    _frameBuffer = new osg::FrameBufferObject;
    _frameBuffer->setAttachment(osg::Camera::DEPTH_BUFFER, osg::FrameBufferAttachment(_shadowMap.get()));
}
