#include "Pyramid.h"
#include "osg/LineWidth"
#include "osg/CullFace"
#include "osg/Switch"

using namespace osgEarth;

Pyramid::Pyramid(osgEarth::MapNode *mapNode)
    : m_pSRS(nullptr)
	, m_dX(100000)
	, m_dY(100000)
	, m_dH(100000)
{

    this->m_mapNode = mapNode;
    //    m_geoSRS = mapNode->getMapSRS();
    m_pSRS = mapNode->getMapSRS()->getGeographicSRS();
	m_pGeomSurface = new osg::Geometry;
	m_pGeomOutline = new osg::Geometry;

    osg::Vec4d lineColor = osg::Vec4d(0.0,1.0,1.0,0.5);
    float lineWidth=1.0f;

	// Geom Point set
	m_vcGeom = new osg::Vec3Array;
	Rebuild();
	{
		osg::ref_ptr<osg::DrawElementsUInt> quad = new osg::DrawElementsUInt(osg::PrimitiveSet::TRIANGLE_STRIP, 0);//指定绘图基元为绘制多段三角形
//		quad->push_back(0); quad->push_back(1); quad->push_back(2);
		quad->push_back(3); quad->push_back(0); quad->push_back(4); 
        quad->push_back(1); quad->push_back(4); quad->push_back(2); quad->push_back(3);
		m_pGeomSurface->addPrimitiveSet(quad);//添加到几何体
	}

	{
		osg::ref_ptr<osg::DrawElementsUInt> quad = new osg::DrawElementsUInt(osg::PrimitiveSet::LINE_LOOP, 0);//指定绘图基元为绘制闭合线
		quad->push_back(0); quad->push_back(1); quad->push_back(2);
		quad->push_back(3); quad->push_back(4); quad->push_back(0); 
		quad->push_back(4); quad->push_back(1); quad->push_back(2); quad->push_back(4); quad->push_back(3);
        m_pGeomOutline->addPrimitiveSet(quad);//添加到几何体
	}

	// Color
	m_vcColorSurface = new osg::Vec4Array;
	m_vcColorOutline = new osg::Vec4Array;


	Color c = Color::White;
	Color l = Color::Yellow; 

	m_vcColorSurface->push_back(c);
	m_vcColorSurface->push_back(c);
	m_vcColorSurface->push_back(c);
	m_vcColorSurface->push_back(c);
	m_vcColorSurface->push_back(c);
	m_pGeomSurface->setColorArray(m_vcColorSurface);
    m_pGeomSurface->setColorBinding(osg::Geometry::BIND_PER_VERTEX);//设置颜色绑定模式
    m_pGeomSurface->getOrCreateStateSet()->setMode(GL_BLEND, osg::StateAttribute::ON);
	m_pGeomSurface->getOrCreateStateSet()->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);

	m_vcColorOutline->push_back(l);
	m_vcColorOutline->push_back(l);
	m_vcColorOutline->push_back(l);
	m_vcColorOutline->push_back(l);
	m_vcColorOutline->push_back(l);
	m_pGeomOutline->setColorArray(m_vcColorOutline);
	m_pGeomOutline->setColorBinding(osg::Geometry::BIND_PER_VERTEX);//设置颜色绑定模式
	m_pGeomOutline->getOrCreateStateSet()->setMode(GL_BLEND, osg::StateAttribute::ON);
	m_pGeomOutline->getOrCreateStateSet()->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);

    m_pLineWidth = new osg::LineWidth(lineWidth);
	m_pGeomOutline->getOrCreateStateSet()->setAttribute(m_pLineWidth, osg::StateAttribute::OFF);

	m_pMatrix = new osg::MatrixTransform;
	m_pMatrix->addChild(m_pGeomSurface);
	m_pMatrix->addChild(m_pGeomOutline);

//    auto PyramidExGeodeswitch = new osg::Switch;
//    // 设置粒子系统的 StateSet 以调整渲染顺序
//    ////设置开启深度测试
//        PyramidExGeodeswitch->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
//        PyramidExGeodeswitch->getOrCreateStateSet()->setRenderBinDetails(102, "RenderBin"); // 设置渲染二进制的详细信息
//        PyramidExGeodeswitch->addChild(m_pMatrix);

    // GeoTransform
    m_pGeoTransform = new osgEarth::GeoTransform();
    m_pGeoTransform->addChild(m_pMatrix);
//    m_pGeoTransform->addChild(PyramidExGeodeswitch);

    mapNode->addChild(m_pGeoTransform.get());
}

Pyramid::~Pyramid()
{
	m_pGeoTransform = NULL;
}

osg::ref_ptr<osg::Node> Pyramid::GetObjectNode() const
{
	return m_pGeoTransform;
}

void Pyramid::SetCenter(const osg::Vec3d& vPt)
{
	m_pGeoTransform->setPosition(osgEarth::GeoPoint(m_pSRS, vPt, osgEarth::ALTMODE_RELATIVE));
}

void Pyramid::SetRectangleSize(double dW, double dH)
{
	m_dX = dW;
	m_dY = dH;

	Rebuild();

	m_pGeomSurface->dirtyDisplayList();
	m_pGeomOutline->dirtyDisplayList();
	m_pGeoTransform->dirtyBound();
}

void Pyramid::SetHeight(double dHeightMeter)
{
	m_dH = dHeightMeter;

	Rebuild();

	m_pGeomSurface->dirtyDisplayList();
	m_pGeomOutline->dirtyDisplayList();
	m_pGeoTransform->dirtyBound();
}

void Pyramid::SetFillColor(const osgEarth::Color& c)
{
	if (NULL == m_vcColorSurface)
	{
		return;
	}

	m_vcColorSurface->clear();
	m_vcColorSurface->push_back(c);
	m_vcColorSurface->push_back(c);
	m_vcColorSurface->push_back(c);
	m_vcColorSurface->push_back(c);
	m_vcColorSurface->push_back(c);
	m_pGeomSurface->setColorArray(m_vcColorSurface);
}

void Pyramid::SetLineWidth(float fWidthMeter)
{
	if (NULL == m_pLineWidth)
	{
		return;
	}

	if (fWidthMeter > 0.0)
	{
		m_pLineWidth->setWidth(fWidthMeter);
		m_pGeomOutline->setNodeMask(0xff);
	}
	else
	{
		m_pGeomOutline->setNodeMask(0);
	}

	m_pGeomOutline->dirtyDisplayList();
	m_pGeoTransform->dirtyBound();
}

void Pyramid::SetLineColor(const osgEarth::Color& c)
{
	if (NULL == m_vcColorOutline)
	{
		return;
	}

	m_vcColorOutline->clear();
	m_vcColorOutline->push_back(c);
	m_vcColorOutline->push_back(c);
	m_vcColorOutline->push_back(c);
	m_vcColorOutline->push_back(c);
    m_vcColorOutline->push_back(c);
    m_pGeomOutline->setColorArray(m_vcColorOutline);
}

void Pyramid::setVisible(bool b)
{
    m_pGeoTransform->setNodeMask(b?~0u:0);
}

// ===== Private

void Pyramid::Rebuild()
{
	if (NULL == m_vcGeom)
	{
		return;
	}

	m_vcGeom->clear();

	m_vcGeom->push_back(osg::Vec3d(0.0, 0.0, 0.0));
	m_vcGeom->push_back(osg::Vec3d(0.0, -m_dY, 0.0));
	m_vcGeom->push_back(osg::Vec3d(m_dX, -m_dY, 0.0f));
	m_vcGeom->push_back(osg::Vec3d(m_dX, 0.0, 0.0));
	m_vcGeom->push_back(osg::Vec3d(m_dX / 2, -m_dY / 2, m_dH));

	m_pGeomSurface->setVertexArray(m_vcGeom);
	m_pGeomOutline->setVertexArray(m_vcGeom);
}
