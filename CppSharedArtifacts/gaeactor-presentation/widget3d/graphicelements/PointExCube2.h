#ifndef PointExCube22_H_
#define PointExCube22_H_

#include <osg/Node>
#include <osg/ShapeDrawable>
#include <osg/Shape>
#include <osgEarthAnnotation/FeatureNode>
#include <osgEarth/SpatialReference>
#include <osgEarthSymbology/Color>
#include <osgEarth/GeoTransform>



class PointExCube2 : public osg::Group
{
public:
    PointExCube2(osgEarth::MapNode *mapNode, const osg::Vec4d& lineColor, const float& lineWidth=1.0f);
    ~PointExCube2();

    void SetCenter(const osg::Vec3d& vPt);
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
    void SetRadius_x(double dRadiusMeter);
    void SetRadius_y(double dRadiusMeter);
    void SetRadius_z(double dRadiusMeter);
    void updateLineColor(const osg::Vec4d& linecl);
    void updateLineColors(const std::vector<std::tuple<osg::Vec4, osg::Vec4> > &cls);
    void updateLineWidth(const float& lineWidth);
    void setVisible(bool b);
private:
    osg::Vec3d getpt_ex(const osg::Vec3d& vPt);
private:
    osgEarth::MapNode* m_mapNode = nullptr;

    const osgEarth::SpatialReference* m_pSRS = nullptr;
    osg::ref_ptr<osg::MatrixTransform> mt;
    osg::ref_ptr<osgEarth::GeoTransform> m_pGeoTransform;
    osg::Matrixd mtTemp;

    osg::ref_ptr<osg::Vec3dArray>						  PointExCube2Vertexes;
    osg::ref_ptr<osg::Switch>                             PointExCube2Geodeswitch;

    osg::ref_ptr<osg::Switch>                             PointExCube2Geodeswitch_surface;
    osg::ref_ptr<osg::Geometry>							  PointExCube2Geom_surface;
    osg::ref_ptr<osg::Vec4dArray>						  PointExCube2ColorArray_surface;
    osg::ref_ptr<osg::DrawElementsUInt> drawElements_surface;

    double m_dRadiusMeter=100;
    double m_dRadiusMeter_x=100;
    double m_dRadiusMeter_y=100;
    double m_dRadiusMeter_z=100;
    std::vector<osg::Vec3d> m_vecData;

};

#endif // PointExCube2_H_
