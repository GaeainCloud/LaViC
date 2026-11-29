#include "Cylinder.h"

CCylinderObject3D::CCylinderObject3D(osgEarth::MapNode* mapNode)
    : m_pSRS(nullptr)
{
    this->m_mapNode = mapNode;
    //    m_geoSRS = mapNode->getMapSRS();
    m_pSRS = mapNode->getMapSRS()->getGeographicSRS();
	// Default
    m_Style.getOrCreate<osgEarth::Symbology::ExtrusionSymbol>()->height() = 1000;
    m_Style.getOrCreate<osgEarth::Symbology::PolygonSymbol>()->outline() = false;
    m_Style.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->technique() = osgEarth::AltitudeSymbol::TECHNIQUE_DRAPE;

    m_pCircleNode = new osgEarth::Annotation::CircleNode();
}

CCylinderObject3D::~CCylinderObject3D()
{
	m_pCircleNode = NULL;
}

osg::ref_ptr<osg::Node> CCylinderObject3D::GetObjectNode() const
{
	return m_pCircleNode;
}

void CCylinderObject3D::SetCenter(const osg::Vec3d& vPt)
{
	m_pCircleNode->setPosition(osgEarth::GeoPoint(m_pSRS, vPt, osgEarth::ALTMODE_RELATIVE));
}

void CCylinderObject3D::SetRadius(double dRadiusMeter)
{
	m_pCircleNode->setRadius(osgEarth::Distance(dRadiusMeter, osgEarth::Units::METERS));
}

void CCylinderObject3D::SetCubeHeight(double dHeightMeter)
{
    m_Style.getOrCreate<osgEarth::Symbology::ExtrusionSymbol>()->height() = dHeightMeter;
	m_pCircleNode->setStyle(m_Style);
}

void CCylinderObject3D::SetFillColor(const osgEarth::Color& c)
{
    m_Style.getOrCreate<osgEarth::Symbology::PolygonSymbol>()->fill()->color() = c;
	m_pCircleNode->setStyle(m_Style);
}

void CCylinderObject3D::SetClampModel(osgEarth::AltitudeSymbol::Clamping eClamping)
{
    m_Style.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->clamping() = eClamping;
	m_pCircleNode->setStyle(m_Style);
}

void CCylinderObject3D::SetLineWidth(float fWidthMeter)
{
	bool bOutline = fWidthMeter > 0.0;

    m_Style.getOrCreate<osgEarth::Symbology::PolygonSymbol>()->outline() = bOutline;
	if (bOutline)
	{
        m_Style.getOrCreate<osgEarth::Symbology::LineSymbol>()->stroke()->width() = fWidthMeter;
        m_Style.getOrCreate<osgEarth::Symbology::LineSymbol>()->stroke()->smooth() = true;
//		m_Style.getOrCreate<osgEarth::Symbology::LineSymbol>()->useGLLines() = true;
	}
	else
	{
        m_Style.remove<osgEarth::Symbology::LineSymbol>();
	}

	m_pCircleNode->setStyle(m_Style);
}

void CCylinderObject3D::SetLineColor(const osgEarth::Color& c)
{
    m_Style.getOrCreate<osgEarth::Symbology::LineSymbol>()->stroke()->color() = c;
    m_pCircleNode->setStyle(m_Style);
}

void CCylinderObject3D::setVisible(bool b)
{
    if(m_pCircleNode)
    {
        m_pCircleNode->setNodeMask(b?~0u:0);
    }
}
