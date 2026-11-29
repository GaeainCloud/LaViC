#pragma once
//#include "Export.h"
#include <osgEarthAnnotation/FeatureNode>
#include <osg/Group>

#define D2R(d) osg::DegreesToRadians(d)
#define R2D(r) osg::RadiansToDegrees(r)

/************************************************************************/
/* 拍照
/************************************************************************/
class Snapshot : public osg::Group
{
public:
    Snapshot(const osgEarth::SpatialReference* geoSRS);
    //拍照一次
    void actionInteractTerrain(osg::Vec3 lla, osg::Vec3 hpr, osgEarth::MapNode* mapNode);
    void action(osg::Vec2d lonlat, osg::Vec3 hpr, float planeAlt, osgEarth::MapNode* mapNode);
    void clear();
    void toggleVisible();
protected:
    const osgEarth::SpatialReference* _geoSRS;
    //上一个拍照位置
    osg::Vec3 _lastLLA;
    //照相机图标
    osg::ref_ptr<osg::Image> _cameraIconImage;
};

