#ifndef SPHERE_H_
#define SPHERE_H_

#include <osg/Node>
#include <osg/ShapeDrawable>
#include <osg/Shape>
#include <osgEarthAnnotation/FeatureNode>
#include <osgEarth/SpatialReference>
#include <osgEarthSymbology/Color>
#include <osgEarth/GeoTransform>


class Sphere : public osg::Group
{
public:
    Sphere(osgEarth::MapNode *mapNode);
    ~Sphere();
	void SetCenter(const osg::Vec3d& vPt);
	void SetRadius(double dRadiusMeter);
	void SetFillColor(const osgEarth::Color& c);
    void SetLineColor(const osgEarth::Symbology::Color &c);
    void updateLineWidth(const float& lineWidth);
    void setVisible(bool b);

private:
    void generateSphere(float radius, int slices, int stacks);
private:
    osgEarth::MapNode* m_mapNode = nullptr;

    const osgEarth::SpatialReference* m_pSRS = nullptr;
    osg::ref_ptr<osg::MatrixTransform> mt;
    osg::ref_ptr<osgEarth::GeoTransform> m_pGeoTransform;

    osg::ref_ptr<osg::Vec3dArray>						  SphereVertexes;
    osg::ref_ptr<osg::Switch>                             SphereGeodeswitch;

    osg::ref_ptr<osg::Switch>                             SphereGeodeswitch_surface;
    osg::ref_ptr<osg::Geometry>							  SphereGeom_surface;
    osg::ref_ptr<osg::Vec4dArray>						  SphereColorArray_surface;
    osg::ref_ptr<osg::DrawElementsUInt> drawElements_surface;

    osg::ref_ptr<osg::Switch>                             SphereGeodeswitch_line;
    osg::ref_ptr<osg::Geometry>							  SphereGeom_line;
    osg::ref_ptr<osg::Vec4dArray>						  SphereColorArray_line;
    osg::ref_ptr<osg::DrawElementsUInt> drawElements_line;
};

#endif // SPHERE_H_
