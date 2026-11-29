#ifndef CONE_H_
#define CONE_H_

#include <osg/Node>
#include <osg/ShapeDrawable>
#include <osg/Shape>
#include <osgEarthAnnotation/FeatureNode>
#include <osgEarth/SpatialReference>
#include <osgEarthSymbology/Color>
#include <osgEarth/GeoTransform>


//#define USING_DRAW_OUTLINE

class Cone : public osg::Group
{
public:
    Cone(osgEarth::MapNode *mapNode);
    ~Cone();
    void SetCenter(const osg::Vec3d& vPt);
    void SetRadius(double dRadiusMeter);
    void SetHeight(double height);
    void SetFillColor(const osgEarth::Color& c);
    void SetLineColor(const osgEarth::Symbology::Color &c);
    void updateLineWidth(const float& lineWidth);
    void setVisible(bool b);

private:
    void generateCone(float radius, float height, int tessellation);
    void rebuild();
    void rebuild_map_line();
private:
    osgEarth::MapNode* m_mapNode = nullptr;

    const osgEarth::SpatialReference* m_pSRS = nullptr;
    osg::ref_ptr<osg::MatrixTransform> mt;
    osg::ref_ptr<osgEarth::GeoTransform> m_pGeoTransform;

    osg::ref_ptr<osg::Vec3dArray>						  ConeVertexes;
    osg::ref_ptr<osg::Switch>                             ConeGeodeswitch;

    osg::ref_ptr<osg::Switch>                             ConeGeodeswitch_surface;
    osg::ref_ptr<osg::Geometry>							  ConeGeom_surface;
    osg::ref_ptr<osg::Vec4dArray>						  ConeColorArray_surface;
    osg::ref_ptr<osg::DrawElementsUInt> drawElements_surface;

#ifdef USING_DRAW_OUTLINE
    osg::ref_ptr<osg::Switch>                             ConeGeodeswitch_line;
    osg::ref_ptr<osg::Geometry>							  ConeGeom_line;
    osg::ref_ptr<osg::Vec4dArray>						  ConeColorArray_line;
    osg::ref_ptr<osg::DrawElementsUInt> drawElements_line;
#endif
    double m_dRadiusMeter=100;
    double m_height=100;

    osg::ref_ptr<osgEarth::Features::Feature> pFeature = nullptr;
    osg::ref_ptr<osgEarth::Annotation::FeatureNode> featureNode = nullptr;


    osgEarth::Symbology::Style pathStyle;
};

#endif // Cone_H_
