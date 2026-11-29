#ifndef CYLINDER_H_
#define CYLINDER_H_

#include <osg/Node>
#include <osgEarthAnnotation/CircleNode>
#include <osgEarthAnnotation/FeatureNode>
#include <osgEarth/SpatialReference>
#include <osgEarthSymbology/Color>
#include <osgEarthSymbology/Style>
#include <osgEarthSymbology/AltitudeSymbol>

class CCylinderObject3D
{
public:
    CCylinderObject3D(osgEarth::MapNode *mapNode);
	~CCylinderObject3D();

	osg::ref_ptr<osg::Node> GetObjectNode() const;

	void SetCenter(const osg::Vec3d& vPt);

	void SetRadius(double dRadiusMeter);

	void SetCubeHeight(double dHeightMeter);

	void SetFillColor(const osgEarth::Color& c);

	void SetClampModel(osgEarth::AltitudeSymbol::Clamping eClamping);

	void SetLineWidth(float fWidthMeter);

	void SetLineColor(const osgEarth::Color& c);

    void setVisible(bool b);
private:
    osgEarth::MapNode* m_mapNode = nullptr;
    const osgEarth::SpatialReference* m_pSRS = nullptr;

    osg::ref_ptr<osgEarth::Annotation::CircleNode> m_pCircleNode;
	osgEarth::Style m_Style;
};

#endif // CylinderObject3D_h__
