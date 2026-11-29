#pragma once
#include <osgEarthAnnotation/FeatureNode>
#include <osg/PositionAttitudeTransform>

class TrackingPathEx : public osg::PositionAttitudeTransform
{
public:
    TrackingPathEx(osgEarth::MapNode* mapNode, const osg::Vec4d& lineColor, const float& lineWidth=1.0f);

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

    void updateTrackingPathEx(const osg::Vec3& lla, bool bRefresh = true);
private:

    osgEarth::MapNode* mapNode;
    const osgEarth::SpatialReference* geoSRS;
    osgEarth::Symbology::Style pathStyle;
    osg::ref_ptr<osgEarth::Features::Feature> pFeature = nullptr;
    // 创建FeatureNode并设置为动态
    osg::ref_ptr<osgEarth::Annotation::FeatureNode> featureNode = nullptr;
    osg::ref_ptr<osgEarth::Annotation::FeatureNode> _featureBaseline = nullptr;
    osgEarth::Symbology::Style _pathStyleBaseline;

};

