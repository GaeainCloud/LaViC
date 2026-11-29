#pragma once
#include <osgEarthAnnotation/FeatureNode>
#include <osg/PositionAttitudeTransform>

struct PlaneData;

#define USING_TRACKING_STYLE_1
class TrackingPath : public osg::PositionAttitudeTransform
{
public:
    TrackingPath(osgEarth::MapNode* mapNode, const osg::Vec4d& lineColor, const float& lineWidth=1.0f);

    //添加一个新位置（lon,lat,alt）
    void addPoint(const osg::Vec3d& lla);
    void addPoints(const std::vector<osg::Vec3d>& llaList,
                   const std::vector<double> &llaList_down = std::vector<double>(),
                   const std::vector<std::tuple<osg::Vec4,osg::Vec4>> &cls = std::vector<std::tuple<osg::Vec4,osg::Vec4>>());
	
    void initPath(const std::vector<osg::Vec3d>& llaList);

    void updateLineColor(const osg::Vec4d& lineColor);
    void updateLineWidth(const float& lineWidth);

    void clearPath();

    void setLineVisible(bool b);
    void setPlaneVisible(bool b);
protected:

#ifdef USING_TRACKING_STYLE_1

    //更新航迹线
    void updateLine(const osg::Vec3d &newLLA, bool bRefresh = true);

    //更新高度面
    void updateSurface(const osg::Vec3d & newLLA,const osg::Vec3d &groundLLA_,
                       const osg::Vec4& cl_height = osg::Vec4(0, 0.5, 1, 0),//航迹点颜色
                       const osg::Vec4& cl_ground = osg::Vec4(128 / 255.0, 42 / 255.0, 42 / 255.0, 1),//对应地面点颜色
                       bool bRefresh = true);
#else
    void updateTrackingPath(const osg::Vec3& lla, bool bRefresh = true);
#endif
private:

    osgEarth::MapNode* mapNode;
    const osgEarth::SpatialReference* geoSRS;
#ifdef USING_TRACKING_STYLE_1

    //第一个点作为基准点，这样做为了防止绘制出来的几何体抖动
    osg::Vec3d basePoint;
    //osgEarth::Annotation::FeatureNode* pathNode;//轨迹
    //osgEarth::Symbology::Geometry* path;//轨迹

    osg::ref_ptr<osg::Switch>                             lineGeodeswitch;
    osg::ref_ptr<osg::Geometry>							  lineGeom;//航线
    osg::ref_ptr<osg::Vec3dArray>						  lineVertexes;
    osg::ref_ptr<osg::Vec4dArray>						  lineColorArray;
    osg::ref_ptr<osg::DrawArrays>						  lineDrawArrays;

    osg::ref_ptr<osg::Switch>                             surfaceGeomswitch;
    osg::ref_ptr<osg::Geometry>                           surfaceGeom;//航线高度面
    osg::ref_ptr<osg::Vec3dArray>                         surfaceVertexes;
    osg::ref_ptr<osg::Vec4dArray>						  surfaceColor;
    osg::ref_ptr<osg::DrawArrays>						  surfaceDrawArrays;

#else
    osg::ref_ptr<osgEarth::Features::Feature> pFeature = nullptr;
    // 创建FeatureNode并设置为动态
    osg::ref_ptr<osgEarth::Annotation::FeatureNode> featureNode = nullptr;
    osg::ref_ptr<osgEarth::Annotation::FeatureNode> _featureBaseline = nullptr;
    osgEarth::Symbology::Style _pathStyleBaseline;
#endif

};

