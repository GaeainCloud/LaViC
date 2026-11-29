#ifndef POLYGONCUBE_H_
#define POLYGONCUBE_H_
#include <osg/Node>
#include <osg/Vec3d>
#include <osgEarthAnnotation/FeatureNode>
#include <osgEarth/SpatialReference>
#include <osgEarthSymbology/Color>
#include <osgEarthSymbology/Style>
#include <osgEarthSymbology/AltitudeSymbol>

class PolygonCube : public osg::Group
{
public:
    PolygonCube(osgEarth::MapNode *mapNode);
    ~PolygonCube();

	osg::ref_ptr<osg::Node> GetObjectNode() const;


	void SetData(const std::vector<osg::Vec3d>& vecData);

	void SetData(int nIdx, const osg::Vec3d& vPt);

	void Append(const osg::Vec3d& vPt);

	void Insert(int nIdx, const osg::Vec3d& vPt);

	osg::Vec3d Remove(int nIdx);

	osg::Vec3d PopFront();

	osg::Vec3d PopBack();

	int GetSize() const;

	void Rebuild();


	void SetHeight(double dHeightMeter);

    void SetFillColor(const osgEarth::Symbology::Color& c);

    void SetClampModel(osgEarth::Symbology::AltitudeSymbol::Clamping eClamping);

	void SetLineWidth(float fWidthMeter);

    void SetLineColor(const osgEarth::Symbology::Color &c);

    void setVisible(bool b);

private:
    osgEarth::MapNode* m_mapNode = nullptr;

    const osgEarth::SpatialReference* m_geoSRS = nullptr;
    osg::ref_ptr<osgEarth::Annotation::FeatureNode> m_pFeatureNode;

	osgEarth::Style m_Style;

	std::vector<osg::Vec3d> m_vecData;
	osgEarth::Geometry* m_pGeom;
};

#endif // POLYGONCUBE_H_
