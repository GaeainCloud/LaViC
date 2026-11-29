#ifndef POINTEXCUBE_H_
#define POINTEXCUBE_H_

#include <osgEarthAnnotation/FeatureNode>
#include <osg/PositionAttitudeTransform>

struct PlaneData;

#define USING_TRACKING_STYLE_1
/************************************************************************/
/* 飞机飞行轨迹
/* 包括航迹线、高度面
/************************************************************************/
class PointExCube : public osg::PositionAttitudeTransform
{
public:
    PointExCube(osgEarth::MapNode* mapNode, const osg::Vec4d& lineColor, const float& lineWidth=1.0f);
    void SetData(const std::vector<osg::Vec3d>& vecData);
    void appendDatas(const std::vector<osg::Vec3d>& vecData);

    void SetData(int nIdx, const osg::Vec3d& vPt);

    void Append(const osg::Vec3d& vPt);

    void Insert(int nIdx, const osg::Vec3d& vPt);

    osg::Vec3d Remove(int nIdx);

    osg::Vec3d PopFront();

    osg::Vec3d PopBack();

    int GetSize() const;

    void Rebuild();

    void SetRadius(double dRadiusMeter);

    void updatepoints(const std::vector<osg::Vec3d>& llaList);

    void updateLineColor(const osg::Vec4d& lineColor);
    void updateLineWidth(const float& lineWidth);

    void clearPath();

    void setVisible(bool b);
protected:


    void addPoint(const osg::Vec3d& lla);
    //更新航迹线
    void updateLine(const osg::Vec3d &newLLA);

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


    double m_dRadiusMeter=100;
    std::vector<osg::Vec3d> m_vecData;

};

#endif // PointExCube_H_
