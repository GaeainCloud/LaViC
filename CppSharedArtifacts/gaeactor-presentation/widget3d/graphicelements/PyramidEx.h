#ifndef PYRAMIDEX_H_
#define PYRAMIDEX_H_

#include <osg/Node>
#include <osg/ShapeDrawable>
#include <osg/Shape>
#include <osgEarthAnnotation/FeatureNode>
#include <osgEarth/SpatialReference>
#include <osgEarthSymbology/Color>
#include <osgEarth/GeoTransform>


//#define USING_DRAW_OUTLINE

class PyramidEx : public osg::Group
{
public:
    PyramidEx(osgEarth::MapNode *mapNode);
    ~PyramidEx();
    void SetCenter(const osg::Vec3d& vPt);
    void SetRectangleSize(double dW, double dH);
    void SetHeight(double height);
    void SetFillColor(const osgEarth::Color& c);
    void SetLineColor(const osgEarth::Symbology::Color &c);
    void updateLineWidth(const float& lineWidth);
    void setVisible(bool b);

private:
    void generatePyramidEx(double dW, double dH, float height);
    void rebuild();
    void rebuild_map_line();
private:
    osgEarth::MapNode* m_mapNode = nullptr;

    const osgEarth::SpatialReference* m_pSRS = nullptr;
    osg::ref_ptr<osg::MatrixTransform> mt;
    osg::ref_ptr<osgEarth::GeoTransform> m_pGeoTransform;
    osg::Matrixd mtTemp;

    osg::ref_ptr<osg::Vec3dArray>						  PyramidExVertexes;
    osg::ref_ptr<osg::Switch>                             PyramidExGeodeswitch;

    osg::ref_ptr<osg::Switch>                             PyramidExGeodeswitch_surface;
    osg::ref_ptr<osg::Geometry>							  PyramidExGeom_surface;
    osg::ref_ptr<osg::Vec4dArray>						  PyramidExColorArray_surface;
    osg::ref_ptr<osg::DrawElementsUInt> drawElements_surface;

#ifdef USING_DRAW_OUTLINE
    osg::ref_ptr<osg::Switch>                             PyramidExGeodeswitch_line;
    osg::ref_ptr<osg::Geometry>							  PyramidExGeom_line;
    osg::ref_ptr<osg::Vec4dArray>						  PyramidExColorArray_line;
    osg::ref_ptr<osg::DrawElementsUInt> drawElements_line;
#endif
    double m_dW=100;
    double m_dH=100;
    double m_height=100;

    osg::ref_ptr<osgEarth::Features::Feature> pFeature = nullptr;
    osg::ref_ptr<osgEarth::Annotation::FeatureNode> featureNode = nullptr;


    osgEarth::Symbology::Style pathStyle;
};

#endif // PyramidEx_H_
