#ifndef PYRAMID_H_
#define PYRAMID_H_

#include <osg/Node>
#include <osgEarthAnnotation/FeatureNode>
#include <osgEarth/SpatialReference>
#include <osgEarthSymbology/Color>
#include <osgEarth/GeoTransform>
#include <osg/Geometry>
#include <osg/LineWidth>

class Pyramid: public osg::Group
{
public:
    Pyramid(osgEarth::MapNode *mapNode);
    ~Pyramid();

	osg::ref_ptr<osg::Node> GetObjectNode() const;

	// ×óÉÏ½Ç
    void SetCenter(const osg::Vec3d& vPt);

	void SetRectangleSize(double dW, double dH);

	void SetHeight(double dHeightMeter);

	void SetFillColor(const osgEarth::Color& c);

	void SetLineWidth(float fWidthMeter);

	void SetLineColor(const osgEarth::Color& c);

    void setVisible(bool b);
private:

	void Rebuild();

private:
    osgEarth::MapNode* m_mapNode = nullptr;
    const osgEarth::SpatialReference* m_pSRS = nullptr;

	osg::ref_ptr<osgEarth::GeoTransform> m_pGeoTransform;
	osg::ref_ptr<osg::MatrixTransform> m_pMatrix;
	osg::Vec3Array* m_vcGeom;

	osg::ref_ptr<osg::Geometry> m_pGeomSurface;
	osg::Vec4Array* m_vcColorSurface;

	osg::ref_ptr<osg::Geometry> m_pGeomOutline;
	osg::Vec4Array* m_vcColorOutline;
	osg::LineWidth* m_pLineWidth;

	double m_dX;
	double m_dY;
	double m_dH;
};

#endif // PyramidObject3D_h__
