#include "Cone.h"

#include <osg/LineWidth>
#include <osg/Switch>
#include <osg/CullFace>
#include <osg/FrontFace>
#include <osg/BlendFunc>
#include <osg/BlendColor>
#include <osg/Material>
#include <osgEarthAnnotation/FeatureNode>
#include <osgEarth/LineDrawable>




Cone::Cone(osgEarth::MapNode *mapNode)
    : m_pSRS(nullptr)
{
    this->m_mapNode = mapNode;
//    m_pSRS = mapNode->getMapSRS();
        m_pSRS = mapNode->getMapSRS()->getGeographicSRS();

    osg::Vec4d lineColor = osg::Vec4d(0.0,1.0,1.0,0.5);
    float lineWidth=1.0f;


    osg::ref_ptr<osg::Geode> lineGeode = new osg::Geode;
    lineGeode->setName("TrackLine");
    ConeVertexes = new osg::Vec3dArray();
    ConeVertexes->clear();

    {
        ConeGeom_surface = new osg::Geometry;
        ///////////////////////////////////////////////////////////////////////////////////////////////////////////
        ConeColorArray_surface = new osg::Vec4dArray;
        ConeColorArray_surface->clear();
        ConeColorArray_surface->push_back(lineColor);


        ConeGeom_surface->setUseVertexBufferObjects(true);
        ConeGeom_surface->setColorArray(ConeColorArray_surface.get());
        //ConeGeom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
        ConeGeom_surface->setColorBinding(osg::Geometry::BIND_OVERALL);
        ConeGeom_surface->setVertexArray(ConeVertexes.get());
        ConeGeom_surface->getOrCreateStateSet()->setMode(GL_LIGHTING, osg::StateAttribute::ON|osg::StateAttribute::PROTECTED);
//        ConeGeom_surface->getOrCreateStateSet()->setMode(GL_CULL_FACE, osg::StateAttribute::ON);
//        ConeGeom_surface->getOrCreateStateSet()->setAttributeAndModes(new osg::CullFace(osg::CullFace::BACK), osg::StateAttribute::ON);

//        // 设置正面为逆时针
//        ConeGeom_surface->getOrCreateStateSet()->setMode(GL_FRONT_FACE, osg::StateAttribute::ON);
//        ConeGeom_surface->getOrCreateStateSet()->setAttributeAndModes(new osg::FrontFace(osg::FrontFace::COUNTER_CLOCKWISE), osg::StateAttribute::ON);

//        // 或者设置正面为顺时针
//        ConeGeom_surface->getOrCreateStateSet()->setMode(GL_FRONT_FACE, osg::StateAttribute::ON);
//        ConeGeom_surface->getOrCreateStateSet()->setAttributeAndModes(new osg::FrontFace(osg::FrontFace::CLOCKWISE), osg::StateAttribute::ON);

        ConeGeom_surface->getOrCreateStateSet()->setMode(GL_BLEND,osg::StateAttribute::ON | osg::StateAttribute::PROTECTED | osg::StateAttribute::OVERRIDE);
        ConeGeom_surface->getOrCreateStateSet()->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);

        drawElements_surface = new osg::DrawElementsUInt(GL_TRIANGLES);
        ConeGeom_surface->addPrimitiveSet(drawElements_surface);
        lineGeode->addDrawable(ConeGeom_surface.get());

//        ConeGeom_surface->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
//        ConeGeom_surface->getOrCreateStateSet()->setRenderBinDetails(103, "RenderBin"); // 设置渲染二进制的详细信息
    }
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////

#ifdef USING_DRAW_OUTLINE
    {
        ConeGeom_line = new osg::Geometry;
        ConeColorArray_line = new osg::Vec4dArray;
        ConeColorArray_line->clear();
        ConeColorArray_line->push_back(lineColor);
        ConeGeom_line->setDataVariance(osg::Object::DYNAMIC);
        ConeGeom_line->setUseDisplayList(false);
        ConeGeom_line->setUseVertexBufferObjects(true);
        ConeGeom_line->setColorArray(ConeColorArray_line.get());
        //ConeGeom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
        ConeGeom_line->setColorBinding(osg::Geometry::BIND_OVERALL);
        ConeGeom_line->setVertexArray(ConeVertexes.get());
        ConeGeom_line->setNormalArray(ConeVertexes.get());
        ConeGeom_line->setNormalBinding(osg::Geometry::BIND_PER_VERTEX);
//        ConeGeom_line->getOrCreateStateSet()->setMode(GL_LIGHTING, osg::StateAttribute::OFF);
        ConeGeom_line->getOrCreateStateSet()->setMode(GL_BLEND, osg::StateAttribute::ON);
        ConeGeom_line->getOrCreateStateSet()->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);
        osg::ref_ptr<osg::LineWidth> rpLineWidth = new osg::LineWidth(lineWidth);
        ConeGeom_line->getOrCreateStateSet()->setAttributeAndModes(rpLineWidth, osg::StateAttribute::ON);
        ConeGeom_line->getOrCreateStateSet()->setMode(GL_LINE_SMOOTH, osg::StateAttribute::ON);

        drawElements_line = new osg::DrawElementsUInt(GL_LINE_STRIP);
        ConeGeom_line->addPrimitiveSet(drawElements_line);
        lineGeode->addDrawable(ConeGeom_line.get());

        ConeGeom_line->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
        ConeGeom_line->getOrCreateStateSet()->setRenderBinDetails(102, "RenderBin"); // 设置渲染二进制的详细信息
    }
#endif

    {
        osgEarth::Symbology::Color _cl(lineColor);
        pathStyle.getOrCreate<osgEarth::Symbology::LineSymbol>()->stroke()->color() = _cl;
        pathStyle.getOrCreate<osgEarth::Symbology::LineSymbol>()->stroke()->width() = lineWidth*5;
        pathStyle.getOrCreate<osgEarth::Symbology::LineSymbol>()->tessellation() = 120.0;
        pathStyle.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->clamping() = osgEarth::Symbology::AltitudeSymbol::CLAMP_TO_TERRAIN;
        pathStyle.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->technique() = osgEarth::Symbology::AltitudeSymbol::TECHNIQUE_GPU;
        pathStyle.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->verticalOffset() = 0.1;

        osg::ref_ptr<osgEarth::Annotation::LineString> lineString = new osgEarth::Annotation::LineString();

        // 创建Feature
        pFeature = new osgEarth::Features::Feature(lineString, mapNode->getMapSRS(), pathStyle);

        // 创建FeatureNode并设置为动态
        featureNode = new osgEarth::Annotation::FeatureNode(pFeature);
        featureNode->setMapNode(mapNode);
        featureNode->setDynamic(true);
        featureNode->init();
        // 添加到场景中
        mapNode->addChild(featureNode);

        // 设置粒子系统的 StateSet 以调整渲染顺序
        ////设置开启深度测试
        featureNode->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
        featureNode->getOrCreateStateSet()->setRenderBinDetails(102, "RenderBin"); // 设置渲染二进制的详细信息
    }
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////
    mt = new osg::MatrixTransform;
    mt->addChild(lineGeode.get());

    ConeGeodeswitch = new osg::Switch;
    // 设置粒子系统的 StateSet 以调整渲染顺序
    ////设置开启深度测试
//    ConeGeodeswitch->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
//    ConeGeodeswitch->getOrCreateStateSet()->setRenderBinDetails(102, "RenderBin"); // 设置渲染二进制的详细信息
    ConeGeodeswitch->addChild(mt);

    m_pGeoTransform = new osgEarth::GeoTransform();
    m_pGeoTransform->addChild(ConeGeodeswitch);


    mapNode->addChild(m_pGeoTransform.get());
}

Cone::~Cone()
{
}


void Cone::SetCenter(const osg::Vec3d& vPt)
{
    m_pGeoTransform->setPosition(osgEarth::GeoPoint(m_pSRS, vPt, osgEarth::ALTMODE_RELATIVE));
    rebuild_map_line();
}

void Cone::generateCone(float radius, float height, int tessellation)
{
    ConeVertexes->clear();
    // 计算底面圆周上的点
    // 添加顶点
    float defaultheight = 0;
    ConeVertexes->push_back(osg::Vec3d(0.0f, 0.0f, defaultheight+height));

    for (int i = 0; i <= tessellation; ++i)
    {
        float angle = 2.0f * osg::PI * i / tessellation;
        float x = radius * cos(angle);
        float y = radius * sin(angle);
        float z = defaultheight; // 底面圆周上的点的z坐标为0
        ConeVertexes->push_back(osg::Vec3d(x, y, z));
    }
    ConeVertexes->push_back(osg::Vec3d(0.0f, 0.0f, defaultheight));

#ifdef USING_DRAW_OUTLINE
    drawElements_line->clear();
    drawElements_line->push_back(0);
    for (int i = 0; i <= tessellation;i++)
    {
        if(i%2 == 0)
        {
            if(i == 0)
            {
                drawElements_line->push_back(i+1);
            }
            else
            {
                drawElements_line->push_back(i);
            }
            drawElements_line->push_back(ConeVertexes->size());
        }
        else
        {
            drawElements_line->push_back(i);
            drawElements_line->push_back(0);
        }
    }

    for (int i = 0; i <= tessellation; ++i)
    {
        drawElements_line->push_back(i+1);
    }
#endif
    drawElements_surface->clear();

    for (int i = 0; i <= tessellation-1; i++)
    {
        drawElements_surface->push_back(0);
        drawElements_surface->push_back(i+1);
        drawElements_surface->push_back(i+2);
    }

//    for (int i = 0; i <= tessellation-1; i++)
//    {
//        drawElements_surface->push_back(ConeVertexes->size());
//        drawElements_surface->push_back(i+1);
//        drawElements_surface->push_back(i+2);
//    }
}

void Cone::rebuild()
{
    generateCone(m_dRadiusMeter, m_height, 50);

    ConeVertexes->dirty();

    ConeGeom_surface->dirtyDisplayList();
    ConeGeom_surface->dirtyBound();

#ifdef USING_DRAW_OUTLINE
    ConeGeom_line->dirtyDisplayList();
    ConeGeom_line->dirtyBound();
#endif
    rebuild_map_line();
}

void Cone::rebuild_map_line()
{
    if(ConeVertexes->size() > 0)
    {
        pFeature->getGeometry()->clear();
        for (int i = 1; i <= ConeVertexes->size()-2; ++i)
        {
            auto &pt = ConeVertexes->at(i);
            osg::Vec3d newpt  =pt*m_pGeoTransform->getMatrix();
            osg::Vec3d vecLLHtmp;
            m_pSRS->getEllipsoid()->convertXYZToLatLongHeight(newpt.x(), newpt.y(), newpt.z(), vecLLHtmp.y(), vecLLHtmp.x(), vecLLHtmp.z());
            osg::Vec3d vecLLHtmp2(osg::RadiansToDegrees(vecLLHtmp.x()),
                                  osg::RadiansToDegrees(vecLLHtmp.y()),
                                  vecLLHtmp.z());
            pFeature->getGeometry()->push_back(vecLLHtmp2);
        }
        auto &pt = ConeVertexes->at(1);
        osg::Vec3d newpt  =pt*m_pGeoTransform->getMatrix();
        osg::Vec3d vecLLHtmp;
        m_pSRS->getEllipsoid()->convertXYZToLatLongHeight(newpt.x(), newpt.y(), newpt.z(), vecLLHtmp.y(), vecLLHtmp.x(), vecLLHtmp.z());
        osg::Vec3d vecLLHtmp2(osg::RadiansToDegrees(vecLLHtmp.x()),
                              osg::RadiansToDegrees(vecLLHtmp.y()),
                              vecLLHtmp.z());
        pFeature->getGeometry()->push_back(vecLLHtmp2);
        featureNode->dirty();
    }
}


void Cone::SetRadius(double dRadiusMeter)
{
    m_dRadiusMeter=dRadiusMeter;
    rebuild();
}

void Cone::SetHeight(double height)
{
    m_height=height;
    rebuild();
}

void Cone::SetFillColor(const osgEarth::Color& c)
{
    ConeColorArray_surface->clear();
    ConeColorArray_surface->push_back(c);
    ConeColorArray_surface->dirty();

//    pathStyle.getOrCreate<osgEarth::Symbology::PolygonSymbol>()->fill()->color() = c;
//    featureNode->setStyle(pathStyle);
}

void Cone::SetLineColor(const osgEarth::Symbology::Color &c)
{

#ifdef USING_DRAW_OUTLINE
    ConeColorArray_line->clear();
    ConeColorArray_line->push_back(c);
    ConeColorArray_line->dirty();
#endif
    pathStyle.getOrCreate<osgEarth::Symbology::LineSymbol>()->stroke()->color() = c;
    featureNode->setStyle(pathStyle);
}

void Cone::updateLineWidth(const float &lineWidth)
{

#ifdef USING_DRAW_OUTLINE
    osg::LineWidth* linewidth = dynamic_cast<osg::LineWidth*>(ConeGeom_line->getOrCreateStateSet()->getAttribute(osg::StateAttribute::LINEWIDTH));
    if(linewidth)
    {
        linewidth->setWidth(lineWidth);
    }
#endif

    bool bOutline = lineWidth > 0.0;
    pathStyle.getOrCreate<osgEarth::Symbology::PolygonSymbol>()->outline() = bOutline;
    if (bOutline)
    {
        pathStyle.getOrCreate<osgEarth::Symbology::LineSymbol>()->stroke()->width() = lineWidth;
        pathStyle.getOrCreate<osgEarth::Symbology::LineSymbol>()->stroke()->smooth() = true;
        //        m_Style.getOrCreate<osgEarth::Symbology::LineSymbol>()->useGLLines() = true;
    }
    else
    {
        pathStyle.remove<osgEarth::Symbology::LineSymbol>();
    }

    featureNode->setStyle(pathStyle);
}

void Cone::setVisible(bool b)
{
    ConeGeodeswitch_surface->setNodeMask(b?~0u:0);

#ifdef USING_DRAW_OUTLINE
    ConeGeodeswitch_line->setNodeMask(b?~0u:0);
#endif

    if(featureNode)
    {
        featureNode->setNodeMask(b?~0u:0);
    }
}


