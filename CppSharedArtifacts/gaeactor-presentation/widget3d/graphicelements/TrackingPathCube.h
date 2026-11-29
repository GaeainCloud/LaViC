#pragma once
#include <osgEarthAnnotation/FeatureNode>
#include <osg/PositionAttitudeTransform>

struct PlaneData;

class TrackingPathCube : public osg::PositionAttitudeTransform
{
public:
    TrackingPathCube(GLenum _mode,osgEarth::MapNode* mapNode, const osg::Vec4d& lineColor, const float& lineWidth=1.0f);

    //添加一个新位置（lon,lat,alt）
    void addPoint(const osg::Vec3d& lla);
    void addPoints(const std::vector<osg::Vec3d>& llaList,
                   const std::vector<double> &llaList_down = std::vector<double>(),
                   const std::vector<std::tuple<osg::Vec4,osg::Vec4>> &cls = std::vector<std::tuple<osg::Vec4,osg::Vec4>>());
	
    void initPath(const std::vector<osg::Vec3d>& llaList);

    void updateLineColor(const osg::Vec4d& lineColor);
    void updateLineWidth(const float& lineWidth);

    void clearPath();

    void SetRadius(double dRadiusMeter);
    void setLineVisible(bool b);
    void setMode(GLenum newMode);

protected:
    void XYZ2LLH(const osgEarth::SpatialReference* geoSRS, const osg::Vec3d& vecXYZ, osg::Vec3d& vecLLH);
    void LLH2XYZ(const osgEarth::SpatialReference* geoSRS, const osg::Vec3d& vecLLH, osg::Vec3d& vecXYZ);
    //更新航迹线
    void updateLine(const osg::Vec3d &newLLA);

    void refresh();
private:

    osgEarth::MapNode* mapNode;
    const osgEarth::SpatialReference* geoSRS;

    //第一个点作为基准点，这样做为了防止绘制出来的几何体抖动
    osg::Vec3d basePoint;
    //osgEarth::Annotation::FeatureNode* pathNode;//轨迹
    //osgEarth::Symbology::Geometry* path;//轨迹

    osg::ref_ptr<osg::Switch>                             lineGeodeswitch;
    osg::ref_ptr<osg::Geometry>							  lineGeom;//航线
    osg::ref_ptr<osg::Vec3dArray>						  lineVertexes;
    osg::ref_ptr<osg::Vec4dArray>						  lineColorArray;
    osg::ref_ptr<osg::DrawArrays>						  lineDrawArrays;

    GLenum m_mode = GL_POINTS;
    double m_dRadiusMeter=100;

    osg::Vec4d m_lineColor;
};

