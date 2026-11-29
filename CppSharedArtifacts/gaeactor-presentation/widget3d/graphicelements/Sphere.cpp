#include "Sphere.h"

#include <osg/LineWidth>
#include <osg/Switch>
#include <osg/CullFace>


Sphere::Sphere(osgEarth::MapNode *mapNode)
    : m_pSRS(nullptr)
{
    this->m_mapNode = mapNode;
    m_pSRS = mapNode->getMapSRS();
//    m_pSRS = mapNode->getMapSRS()->getGeographicSRS();

    osg::Vec4d lineColor = osg::Vec4d(0.0,0.0,1.0,0.5);
    float lineWidth=1.0f;

    // 航迹线
    osg::ref_ptr<osg::Geode> lineGeode = new osg::Geode;
    lineGeode->setName("TrackLine");
    SphereVertexes = new osg::Vec3dArray();
    SphereVertexes->clear();

    {
        SphereGeom_surface = new osg::Geometry;
        ///////////////////////////////////////////////////////////////////////////////////////////////////////////
        SphereColorArray_surface = new osg::Vec4dArray;
        SphereColorArray_surface->clear();
        SphereColorArray_surface->push_back(lineColor);
        SphereGeom_surface->setDataVariance(osg::Object::DYNAMIC);
        SphereGeom_surface->setUseDisplayList(false);
        SphereGeom_surface->setUseVertexBufferObjects(true);
        SphereGeom_surface->setColorArray(SphereColorArray_surface.get());
        //SphereGeom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
        SphereGeom_surface->setColorBinding(osg::Geometry::BIND_OVERALL);
        SphereGeom_surface->setVertexArray(SphereVertexes.get());
        SphereGeom_surface->setNormalArray(SphereVertexes.get());
        SphereGeom_surface->setNormalBinding(osg::Geometry::BIND_PER_VERTEX);
        SphereGeom_surface->getOrCreateStateSet()->setMode(GL_LIGHTING, osg::StateAttribute::OFF);
        SphereGeom_surface->getOrCreateStateSet()->setMode(GL_BLEND, osg::StateAttribute::ON);
        SphereGeom_surface->getOrCreateStateSet()->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);
        osg::ref_ptr<osg::LineWidth> rpLineWidth = new osg::LineWidth(lineWidth);
        SphereGeom_surface->getOrCreateStateSet()->setAttributeAndModes(rpLineWidth, osg::StateAttribute::ON);
        SphereGeom_surface->getOrCreateStateSet()->setMode(GL_CULL_FACE, osg::StateAttribute::ON);
        SphereGeom_surface->getOrCreateStateSet()->setAttributeAndModes(new osg::CullFace(osg::CullFace::BACK), osg::StateAttribute::ON);
        SphereGeom_surface->getOrCreateStateSet()->setMode(GL_LINE_SMOOTH, osg::StateAttribute::ON);

        drawElements_surface = new osg::DrawElementsUInt(GL_QUAD_STRIP);
        SphereGeom_surface->addPrimitiveSet(drawElements_surface);
        lineGeode->addDrawable(SphereGeom_surface.get());
    }
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////

    {
        SphereGeom_line = new osg::Geometry;
        SphereColorArray_line = new osg::Vec4dArray;
        SphereColorArray_line->clear();
        SphereColorArray_line->push_back(lineColor);
        SphereGeom_line->setDataVariance(osg::Object::DYNAMIC);
        SphereGeom_line->setUseDisplayList(false);
        SphereGeom_line->setUseVertexBufferObjects(true);
        SphereGeom_line->setColorArray(SphereColorArray_line.get());
        //SphereGeom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
        SphereGeom_line->setColorBinding(osg::Geometry::BIND_OVERALL);
        SphereGeom_line->setVertexArray(SphereVertexes.get());
        SphereGeom_line->setNormalArray(SphereVertexes.get());
        SphereGeom_line->setNormalBinding(osg::Geometry::BIND_PER_VERTEX);
        SphereGeom_line->getOrCreateStateSet()->setMode(GL_LIGHTING, osg::StateAttribute::OFF);
        SphereGeom_line->getOrCreateStateSet()->setMode(GL_BLEND, osg::StateAttribute::ON);
        SphereGeom_line->getOrCreateStateSet()->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);
        osg::ref_ptr<osg::LineWidth> rpLineWidth = new osg::LineWidth(lineWidth);
        SphereGeom_line->getOrCreateStateSet()->setAttributeAndModes(rpLineWidth, osg::StateAttribute::ON);
        SphereGeom_line->getOrCreateStateSet()->setMode(GL_LINE_SMOOTH, osg::StateAttribute::ON);


        drawElements_line = new osg::DrawElementsUInt(GL_LINE_STRIP);
        SphereGeom_line->addPrimitiveSet(drawElements_line);
        lineGeode->addDrawable(SphereGeom_line.get());
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////////////////
    mt = new osg::MatrixTransform;
    mt->addChild(lineGeode.get());

    SphereGeodeswitch = new osg::Switch;
    // 设置粒子系统的 StateSet 以调整渲染顺序
    ////设置开启深度测试
    SphereGeodeswitch->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
    SphereGeodeswitch->getOrCreateStateSet()->setRenderBinDetails(102, "RenderBin"); // 设置渲染二进制的详细信息
    SphereGeodeswitch->addChild(mt);

    m_pGeoTransform = new osgEarth::GeoTransform();
    m_pGeoTransform->addChild(SphereGeodeswitch);

    mapNode->addChild(m_pGeoTransform.get());

}

Sphere::~Sphere()
{
}


void Sphere::SetCenter(const osg::Vec3d& vPt)
{
    m_pGeoTransform->setPosition(osgEarth::GeoPoint(m_pSRS, vPt, osgEarth::ALTMODE_RELATIVE));
}

void Sphere::generateSphere(float radius, int slices, int stacks)
{
    SphereVertexes->clear();
    drawElements_line->clear();

    for (int i = 0; i <= stacks; ++i) {
        for (int j = 0; j <= slices; ++j) {
            float phi = osg::PI * (i / (float)stacks);
            float theta = 2 * osg::PI * (j / (float)slices);
            float x = radius * sin(phi) * cos(theta);
            float y = radius * sin(phi) * sin(theta);
            float z = radius * cos(phi);

            SphereVertexes->push_back(osg::Vec3d(x, y, z));
            drawElements_line->push_back(SphereVertexes->size() - 1);
        }
    }
    ///////////////////////////////////////////////////////////
    // 创建网格的索引
    drawElements_surface->clear();
    for (int i = 0; i < stacks; ++i) {
        for (int j = 0; j < slices; ++j) {
            unsigned int i0 = i * (slices + 1) + j;
            unsigned int i1 = i0 + slices + 1;
            unsigned int i2 = i0 + 1;
            unsigned int i3 = i1 + 1;

            drawElements_surface->push_back(i0);
            drawElements_surface->push_back(i1);
            drawElements_surface->push_back(i2);
            drawElements_surface->push_back(i3);
        }
    }
    ///////////////////////////////////////////////////////////////////////////
    for (int j = 1; j < slices; ++j)
    {
        if(j%2==0)
        {
            for(int m = 0; m < stacks;m++)
            {
                unsigned int i0 = (m) * (slices + 1) + j;
                drawElements_line->push_back(i0);
            }
        }
        else
        {
            for(int m = stacks-1; m >=0 ;m--)
            {
                unsigned int i0 = (m) * (slices + 1) + j;
                drawElements_line->push_back(i0);
            }
        }
    }
}

void Sphere::SetRadius(double dRadiusMeter)
{
    generateSphere(dRadiusMeter, 50, 50);

    SphereVertexes->dirty();

    SphereGeom_surface->dirtyDisplayList();
    SphereGeom_surface->dirtyBound();

    SphereGeom_line->dirtyDisplayList();
    SphereGeom_line->dirtyBound();
}

void Sphere::SetFillColor(const osgEarth::Color& c)
{

    SphereColorArray_surface->clear();
    SphereColorArray_surface->push_back(c);
    SphereColorArray_surface->dirty();
}

void Sphere::SetLineColor(const osgEarth::Symbology::Color &c)
{
    SphereColorArray_line->clear();
    SphereColorArray_line->push_back(c);
    SphereColorArray_line->dirty();
}
void Sphere::updateLineWidth(const float &lineWidth)
{
    osg::LineWidth* linewidth = dynamic_cast<osg::LineWidth*>(SphereGeom_line->getOrCreateStateSet()->getAttribute(osg::StateAttribute::LINEWIDTH));
    if(linewidth)
    {
        linewidth->setWidth(lineWidth);
    }
}

void Sphere::setVisible(bool b)
{
    SphereGeodeswitch_surface->setNodeMask(b?~0u:0);
    SphereGeodeswitch_line->setNodeMask(b?~0u:0);
}


