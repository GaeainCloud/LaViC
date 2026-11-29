#pragma once
#include <osgEarthAnnotation/FeatureNode>
#include <osg/PositionAttitudeTransform>

struct PlaneData;

#define USING_TRACKING_STYLE_1
class PolygonCubeEx3 : public osg::PositionAttitudeTransform
{
public:
    PolygonCubeEx3(osgEarth::MapNode* mapNode, const osg::Vec4d& lineColor, const float& lineWidth=1.0f);

    //添加一个新位置（lon,lat,alt）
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

    osg::ref_ptr<osg::Switch>                             lineGeodeswitch;
    osg::ref_ptr<osg::Geometry>							  lineGeom;//航线
    osg::ref_ptr<osg::Vec3dArray>						  lineVertexes;
    osg::ref_ptr<osg::Vec4dArray>						  lineColorArray;
    osg::ref_ptr<osg::DrawArrayLengths>						  lineDrawArrays;


    osg::ref_ptr<osg::Switch>                             lineHeightGeodeswitch;
    osg::ref_ptr<osg::Geometry>							  lineHeightGeom;//航线
    osg::ref_ptr<osg::Vec3dArray>						  lineHeightVertexes;
    osg::ref_ptr<osg::Vec4dArray>						  lineHeightColorArray;
    osg::ref_ptr<osg::DrawArrayLengths>						  lineHeightDrawArrays;



    osg::ref_ptr<osg::Switch>                             lineDownGeodeswitch;
    osg::ref_ptr<osg::Geometry>							  lineDownGeom;//航线
    osg::ref_ptr<osg::Vec3dArray>						  lineDownVertexes;
    osg::ref_ptr<osg::Vec4dArray>						  lineDownColorArray;
    osg::ref_ptr<osg::DrawArrayLengths>						  lineDownDrawArrays;

    osg::ref_ptr<osg::Switch>                             surfaceGeomswitch;
    osg::ref_ptr<osg::Geometry>                           surfaceGeom;//航线高度面
    osg::ref_ptr<osg::Vec3dArray>                         surfaceVertexes;
    osg::ref_ptr<osg::Vec4dArray>						  surfaceColor;
    osg::ref_ptr<osg::DrawArrayLengths>						  surfaceDrawArrays;


    osg::ref_ptr<osg::Switch>                             surfaceUpGeomswitch;
    osg::ref_ptr<osg::Geometry>                           surfaceUpGeom;//航线高度面
    osg::ref_ptr<osg::Vec3dArray>                         surfaceUpVertexes;
    osg::ref_ptr<osg::Vec4dArray>						  surfaceUpColor;
    osg::ref_ptr<osg::DrawArrayLengths>						  surfaceUpDrawArrays;


    osg::ref_ptr<osg::Switch>                             surfaceDownGeomswitch;
    osg::ref_ptr<osg::Geometry>                           surfaceDownGeom;//航线高度面
    osg::ref_ptr<osg::Vec3dArray>                         surfaceDownVertexes;
    osg::ref_ptr<osg::Vec4dArray>						  surfaceDownColor;
    osg::ref_ptr<osg::DrawArrayLengths>						  surfaceDownDrawArrays;

};

