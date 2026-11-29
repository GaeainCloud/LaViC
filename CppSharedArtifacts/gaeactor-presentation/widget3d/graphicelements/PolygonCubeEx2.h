#pragma once
#include <osgEarthAnnotation/FeatureNode>
#include <osg/PositionAttitudeTransform>

struct PlaneData;

#define USING_TRACKING_STYLE_1
class PolygonCubeEx2 : public osg::PositionAttitudeTransform
{
public:
    PolygonCubeEx2(osgEarth::MapNode* mapNode, const osg::Vec4d& lineColor, const float& lineWidth=1.0f);

    void addPoints(const std::vector<osg::Vec3d>& llaList,
                   const std::vector<double> &llaList_down = std::vector<double>(),
                   const std::vector<std::tuple<osg::Vec4,osg::Vec4>> &cls = std::vector<std::tuple<osg::Vec4,osg::Vec4>>());


    void updateLineColor(const osg::Vec4d& lineColor);
    void updateLineWidth(const float& lineWidth);

    void clearPath();

    void setVisible(bool b);
    void setLineVisible(bool b);
    void setPlaneVisible(bool b);

private:

    osgEarth::MapNode* mapNode;
    const osgEarth::SpatialReference* geoSRS;

    //第一个点作为基准点，这样做为了防止绘制出来的几何体抖动
    osg::Vec3d basePoint;

    osg::ref_ptr<osg::Vec3dArray>						  lineVertexes;
    osg::ref_ptr<osg::Vec4dArray>						  lineColorArray;
    osg::ref_ptr<osg::Vec4dArray>						  surfaceColorArray;

    osg::ref_ptr<osg::Switch>                             lineGeodeswitch;
    osg::ref_ptr<osg::Geometry>							  lineGeom;
    osg::ref_ptr<osg::DrawElementsUInt>						  lineDrawArrays;

    osg::ref_ptr<osg::Switch>                             lineHeightGeodeswitch;
    osg::ref_ptr<osg::Geometry>							  lineHeightGeom;
    osg::ref_ptr<osg::DrawElementsUInt>						  lineHeightDrawArrays;

    osg::ref_ptr<osg::Switch>                             lineDownGeodeswitch;
    osg::ref_ptr<osg::Geometry>							  lineDownGeom;
    osg::ref_ptr<osg::DrawElementsUInt>						  lineDownDrawArrays;

    osg::ref_ptr<osg::Switch>                             surfaceGeomswitch;
    osg::ref_ptr<osg::Geometry>                           surfaceGeom;
    osg::ref_ptr<osg::DrawElementsUInt>						  surfaceDrawArrays;


    osg::ref_ptr<osg::Switch>                             surfaceUpGeomswitch;
    osg::ref_ptr<osg::Geometry>                           surfaceUpGeom;
    osg::ref_ptr<osg::DrawElementsUInt>						  surfaceUpDrawArrays;


    osg::ref_ptr<osg::Switch>                             surfaceDownGeomswitch;
    osg::ref_ptr<osg::Geometry>                           surfaceDownGeom;
    osg::ref_ptr<osg::DrawElementsUInt>						  surfaceDownDrawArrays;

};

