#include "PolygonCube.h"

//using namespace osgEarth;

PolygonCube::PolygonCube(osgEarth::MapNode* mapNode)
{

    this->m_mapNode = mapNode;
//    m_geoSRS = mapNode->getMapSRS();
    m_geoSRS = mapNode->getMapSRS()->getGeographicSRS();
    m_pGeom = new osgEarth::Symbology::Polygon();

	// Default
    m_Style.getOrCreate<osgEarth::Symbology::ExtrusionSymbol>()->height() = 1000;

    m_Style.getOrCreate<osgEarth::Symbology::ExtrusionSymbol>()->flatten() = true;
    //底部变黑
    m_Style.getOrCreate<osgEarth::Symbology::ExtrusionSymbol>()->wallGradientPercentage() = 1;
    m_Style.getOrCreate<osgEarth::Symbology::ExtrusionSymbol>()->wallStyleName() = "wallStyle";
    m_Style.getOrCreate<osgEarth::Symbology::ExtrusionSymbol>()->roofStyleName() = "roofStyle";
    m_Style.getOrCreate<osgEarth::Symbology::PolygonSymbol>()->outline() = false;
    m_Style.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->technique() = osgEarth::AltitudeSymbol::TECHNIQUE_GPU;

    osgEarth::Features::Feature* pFeature = new osgEarth::Features::Feature(m_pGeom, m_geoSRS);
    m_pFeatureNode = new osgEarth::Annotation::FeatureNode(pFeature, m_Style);


    m_pFeatureNode->setMapNode(mapNode);

    m_pFeatureNode->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
    m_pFeatureNode->getOrCreateStateSet()->setRenderBinDetails(102, "RenderBin"); // 设置渲染二进制的详细信息
//    m_pFeatureNode->setDynamic(true);
//    m_pFeatureNode->init();


//    // 定义墙体样式
//    osgEarth::Style wallStyle;
//    wallStyle.setName("wallStyle");
//    {
//        osgEarth::PolygonSymbol* polygonSymbol = wallStyle.getOrCreate<osgEarth::PolygonSymbol>();
//        polygonSymbol->fill()->color() = osgEarth::Color::Gray; // 墙体填充颜色
////        polygonSymbol->outline()->color() = osgEarth::Color::Black; // 墙体轮廓颜色
//    }

//    // 定义屋顶样式
//    osgEarth::Style roofStyle;
//    roofStyle.setName("roofStyle");
//    {
//        osgEarth::PolygonSymbol* polygonSymbol = roofStyle.getOrCreate<osgEarth::PolygonSymbol>();
//        polygonSymbol->fill()->color() = osgEarth::Color::Red; // 屋顶填充颜色
//    }

//    // 创建样式表并添加样式
//    osgEarth::StyleSheet* styleSheet = new osgEarth::StyleSheet();
////    styleSheet->addStyle("buildingStyle", buildingStyle);
//    styleSheet->addStyle(wallStyle);
//    styleSheet->addStyle(roofStyle);

//    // 将样式表添加到地图节点
//    mapNode->getMap()(styleSheet);


    mapNode->addChild(m_pFeatureNode);
}

PolygonCube::~PolygonCube()
{
	m_pFeatureNode = NULL;
}

osg::ref_ptr<osg::Node> PolygonCube::GetObjectNode() const
{
	return m_pFeatureNode;
}

void PolygonCube::SetData(const std::vector<osg::Vec3d>& vecData)
{
	m_vecData = vecData;
}

void PolygonCube::SetData(int nIdx, const osg::Vec3d& vPt)
{
	if (nIdx < 0 || nIdx >= m_vecData.size())
	{
		return;
	}
	m_vecData[nIdx] = vPt;
}

void PolygonCube::Append(const osg::Vec3d& vPt)
{
	m_vecData.push_back(vPt);
}

void PolygonCube::Insert(int nIdx, const osg::Vec3d& vPt)
{
	if (nIdx < 0 || nIdx >= m_vecData.size())
	{
		return;
	}
	m_vecData.insert(m_vecData.begin() + nIdx, vPt);
}

osg::Vec3d PolygonCube::Remove(int nIdx)
{
	if (nIdx < 0 || nIdx >= m_vecData.size())
	{
		return osg::Vec3d();
	}

	const std::vector<osg::Vec3d>::const_iterator itr = m_vecData.begin() + nIdx;
	osg::Vec3d v = *itr;

	m_vecData.erase(m_vecData.begin() + nIdx);
	return v;
}

osg::Vec3d PolygonCube::PopFront()
{
	if (m_vecData.empty())
	{
		return osg::Vec3d();
	}
	osg::Vec3d v = m_vecData[0];
	m_vecData.erase(m_vecData.begin());

	return v;
}

osg::Vec3d PolygonCube::PopBack()
{
	if (m_vecData.empty())
	{
		return osg::Vec3d();
	}
	osg::Vec3d v = m_vecData[m_vecData.size() - 1];
	m_vecData.pop_back();

	return v;
}

int PolygonCube::GetSize() const
{
	return m_vecData.size();
}

void PolygonCube::Rebuild()
{
	m_pGeom->clear();
	for (int i = 0; i < m_vecData.size(); i++)
	{
		m_pGeom->push_back(m_vecData[i]);
	}

	m_pFeatureNode->dirty();
}

void PolygonCube::SetHeight(double dHeightMeter)
{
    m_Style.getOrCreate<osgEarth::Symbology::ExtrusionSymbol>()->height() = dHeightMeter;
    m_pFeatureNode->setStyle(m_Style);
}

void PolygonCube::SetFillColor(const osgEarth::Symbology::Color &c)
{
    m_Style.getOrCreate<osgEarth::Symbology::PolygonSymbol>()->fill()->color() = c;
	m_pFeatureNode->setStyle(m_Style);
}

void PolygonCube::SetClampModel(osgEarth::Symbology::AltitudeSymbol::Clamping eClamping)
{
    m_Style.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->clamping() = eClamping;
	m_pFeatureNode->setStyle(m_Style);
}

void PolygonCube::SetLineWidth(float fWidthMeter)
{
	bool bOutline = fWidthMeter > 0.0;

    m_Style.getOrCreate<osgEarth::Symbology::PolygonSymbol>()->outline() = bOutline;
	if (bOutline)
	{
        m_Style.getOrCreate<osgEarth::Symbology::LineSymbol>()->stroke()->width() = fWidthMeter;
        m_Style.getOrCreate<osgEarth::Symbology::LineSymbol>()->stroke()->smooth() = true;
//        m_Style.getOrCreate<osgEarth::Symbology::LineSymbol>()->useGLLines() = true;
	}
	else
	{
        m_Style.remove<osgEarth::Symbology::LineSymbol>();
	}

	m_pFeatureNode->setStyle(m_Style);
}

void PolygonCube::SetLineColor(const osgEarth::Symbology::Color& c)
{
    m_Style.getOrCreate<osgEarth::Symbology::LineSymbol>()->stroke()->color() = c;
    m_pFeatureNode->setStyle(m_Style);
}

void PolygonCube::setVisible(bool b)
{
    if(m_pFeatureNode)
    {
        m_pFeatureNode->setNodeMask(b?~0u:0);
    }
}
