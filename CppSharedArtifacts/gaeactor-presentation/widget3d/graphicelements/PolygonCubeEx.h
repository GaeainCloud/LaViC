#pragma once
#include <osgEarthAnnotation/FeatureNode>
#include <osg/PositionAttitudeTransform>

struct PlaneData;

#define USING_TRACKING_STYLE_1
class PolygonCubeEx : public osg::PositionAttitudeTransform
{
public:
    PolygonCubeEx(osgEarth::MapNode* mapNode, const osg::Vec4d& lineColor, const float& lineWidth=1.0f);

    void addPoint(const osg::Vec3d& lla);
    void addPoints(const std::vector<osg::Vec3d>& llaList,
                   const std::vector<double> &llaList_down = std::vector<double>(),
                   const std::vector<std::tuple<osg::Vec4,osg::Vec4>> &cls = std::vector<std::tuple<osg::Vec4,osg::Vec4>>());

    void updateLineColor(const osg::Vec4d& lineColor);
    void updateLineWidth(const float& lineWidth);

    void clearPath();

    void setVisible(bool b);
    void setLineVisible(bool b);
    void setPlaneVisible(bool b);
protected:

    //更新航迹线
    void updateUpLine(const osg::Vec3d &newLLA, bool bRefresh = true);


    void updatHeightLine(const osg::Vec3d & newLLA,const osg::Vec3d &groundLLA_, bool bRefresh = true);


    void updateDownLine(const osg::Vec3d &newLLA, bool bRefresh = true);

    //更新高度面
    void updateHeightSurface(const osg::Vec3d & newLLA,const osg::Vec3d &groundLLA_,
                       const osg::Vec4& cl_height = osg::Vec4(1, 0, 1, 0.5),//航迹点颜色
                       const osg::Vec4& cl_ground = osg::Vec4(1, 0, 1, 0.5),//对应地面点颜色
                       bool bRefresh = true);

    //更新高度面
    void updateUpDownSurface(const osg::Vec3d & newLLA,const osg::Vec3d &groundLLA_,
                       const osg::Vec4& cl_height = osg::Vec4(1, 0, 1, 0.5),//航迹点颜色
                       const osg::Vec4& cl_ground = osg::Vec4(1, 0, 1, 0.5),//对应地面点颜色
                       bool bRefresh = true);

private:

    osgEarth::MapNode* mapNode;
    const osgEarth::SpatialReference* geoSRS;

    //第一个点作为基准点，这样做为了防止绘制出来的几何体抖动
    osg::Vec3d basePoint;

    osg::ref_ptr<osg::Switch>                             lineGeodeswitch;
    osg::ref_ptr<osg::Geometry>							  lineGeom;//航线
    osg::ref_ptr<osg::Vec3dArray>						  lineVertexes;
    osg::ref_ptr<osg::Vec4dArray>						  lineColorArray;
    osg::ref_ptr<osg::DrawArrays>						  lineDrawArrays;


    osg::ref_ptr<osg::Switch>                             lineHeightGeodeswitch;
    osg::ref_ptr<osg::Geometry>							  lineHeightGeom;//航线
    osg::ref_ptr<osg::Vec3dArray>						  lineHeightVertexes;
    osg::ref_ptr<osg::Vec4dArray>						  lineHeightColorArray;
    osg::ref_ptr<osg::DrawArrays>						  lineHeightDrawArrays;



    osg::ref_ptr<osg::Switch>                             lineDownGeodeswitch;
    osg::ref_ptr<osg::Geometry>							  lineDownGeom;//航线
    osg::ref_ptr<osg::Vec3dArray>						  lineDownVertexes;
    osg::ref_ptr<osg::Vec4dArray>						  lineDownColorArray;
    osg::ref_ptr<osg::DrawArrays>						  lineDownDrawArrays;

    osg::ref_ptr<osg::Switch>                             surfaceGeomswitch;
    osg::ref_ptr<osg::Geometry>                           surfaceGeom;//航线高度面
    osg::ref_ptr<osg::Vec3dArray>                         surfaceVertexes;
    osg::ref_ptr<osg::Vec4dArray>						  surfaceColor;
    osg::ref_ptr<osg::DrawArrays>						  surfaceDrawArrays;


    osg::ref_ptr<osg::Switch>                             surfaceUpGeomswitch;
    osg::ref_ptr<osg::Geometry>                           surfaceUpGeom;//航线高度面
    osg::ref_ptr<osg::Vec3dArray>                         surfaceUpVertexes;
    osg::ref_ptr<osg::Vec4dArray>						  surfaceUpColor;
    osg::ref_ptr<osg::DrawArrays>						  surfaceUpDrawArrays;


    osg::ref_ptr<osg::Switch>                             surfaceDownGeomswitch;
    osg::ref_ptr<osg::Geometry>                           surfaceDownGeom;//航线高度面
    osg::ref_ptr<osg::Vec3dArray>                         surfaceDownVertexes;
    osg::ref_ptr<osg::Vec4dArray>						  surfaceDownColor;
    osg::ref_ptr<osg::DrawArrays>						  surfaceDownDrawArrays;

};

