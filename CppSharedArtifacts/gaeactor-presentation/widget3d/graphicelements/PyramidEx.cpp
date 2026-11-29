#include "PyramidEx.h"

#include <osg/LineWidth>
#include <osg/Switch>
#include <osg/CullFace>
#include <osg/FrontFace>
#include <osg/BlendFunc>
#include <osg/BlendColor>
#include <osg/Material>
#include <osgEarthAnnotation/FeatureNode>
#include <osgEarth/LineDrawable>




PyramidEx::PyramidEx(osgEarth::MapNode *mapNode)
    : m_pSRS(nullptr)
{
    this->m_mapNode = mapNode;
//    m_pSRS = mapNode->getMapSRS();
        m_pSRS = mapNode->getMapSRS()->getGeographicSRS();

    osg::Vec4d lineColor = osg::Vec4d(0.0,1.0,1.0,0.3);
    float lineWidth=1.0f;


    osg::ref_ptr<osg::Geode> lineGeode = new osg::Geode;
    lineGeode->setName("TrackLine");
    PyramidExVertexes = new osg::Vec3dArray();
    PyramidExVertexes->clear();

    {
        PyramidExGeom_surface = new osg::Geometry;
        ///////////////////////////////////////////////////////////////////////////////////////////////////////////
        PyramidExColorArray_surface = new osg::Vec4dArray;
        PyramidExColorArray_surface->clear();
        PyramidExColorArray_surface->push_back(lineColor);
        PyramidExGeom_surface->setUseVertexBufferObjects(true);
        PyramidExGeom_surface->setColorArray(PyramidExColorArray_surface.get());
        PyramidExGeom_surface->setColorBinding(osg::Geometry::BIND_OVERALL);
        PyramidExGeom_surface->setVertexArray(PyramidExVertexes.get());
//        PyramidExGeom_surface->getOrCreateStateSet()->setMode(GL_LIGHTING, osg::StateAttribute::ON|osg::StateAttribute::PROTECTED);
//        PyramidExGeom_surface->getOrCreateStateSet()->setMode(GL_CULL_FACE, osg::StateAttribute::ON);
//        PyramidExGeom_surface->getOrCreateStateSet()->setAttributeAndModes(new osg::CullFace(osg::CullFace::BACK), osg::StateAttribute::ON);

//        // 设置正面为逆时针
//        PyramidExGeom_surface->getOrCreateStateSet()->setMode(GL_FRONT_FACE, osg::StateAttribute::ON);
//        PyramidExGeom_surface->getOrCreateStateSet()->setAttributeAndModes(new osg::FrontFace(osg::FrontFace::COUNTER_CLOCKWISE), osg::StateAttribute::ON);

//        // 或者设置正面为顺时针
//        PyramidExGeom_surface->getOrCreateStateSet()->setMode(GL_FRONT_FACE, osg::StateAttribute::ON);
//        PyramidExGeom_surface->getOrCreateStateSet()->setAttributeAndModes(new osg::FrontFace(osg::FrontFace::CLOCKWISE), osg::StateAttribute::ON);

        PyramidExGeom_surface->getOrCreateStateSet()->setMode(GL_BLEND,osg::StateAttribute::ON);
        PyramidExGeom_surface->getOrCreateStateSet()->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);

        drawElements_surface = new osg::DrawElementsUInt(GL_TRIANGLES,0);
        PyramidExGeom_surface->addPrimitiveSet(drawElements_surface);
        lineGeode->addDrawable(PyramidExGeom_surface.get());

//        PyramidExGeom_surface->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
//        PyramidExGeom_surface->getOrCreateStateSet()->setRenderBinDetails(103, "RenderBin"); // 设置渲染二进制的详细信息
    }
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////

#ifdef USING_DRAW_OUTLINE
    {
        PyramidExGeom_line = new osg::Geometry;
        PyramidExColorArray_line = new osg::Vec4dArray;
        PyramidExColorArray_line->clear();
        PyramidExColorArray_line->push_back(lineColor);
        PyramidExGeom_line->setDataVariance(osg::Object::DYNAMIC);
        PyramidExGeom_line->setUseDisplayList(false);
        PyramidExGeom_line->setUseVertexBufferObjects(true);
        PyramidExGeom_line->setColorArray(PyramidExColorArray_line.get());
        //PyramidExGeom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
        PyramidExGeom_line->setColorBinding(osg::Geometry::BIND_OVERALL);
        PyramidExGeom_line->setVertexArray(PyramidExVertexes.get());
        PyramidExGeom_line->setNormalArray(PyramidExVertexes.get());
        PyramidExGeom_line->setNormalBinding(osg::Geometry::BIND_PER_VERTEX);
//        PyramidExGeom_line->getOrCreateStateSet()->setMode(GL_LIGHTING, osg::StateAttribute::OFF);
        PyramidExGeom_line->getOrCreateStateSet()->setMode(GL_BLEND, osg::StateAttribute::ON);
        PyramidExGeom_line->getOrCreateStateSet()->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);
        osg::ref_ptr<osg::LineWidth> rpLineWidth = new osg::LineWidth(lineWidth);
        PyramidExGeom_line->getOrCreateStateSet()->setAttributeAndModes(rpLineWidth, osg::StateAttribute::ON);
        PyramidExGeom_line->getOrCreateStateSet()->setMode(GL_LINE_SMOOTH, osg::StateAttribute::ON);

        drawElements_line = new osg::DrawElementsUInt(GL_LINE_STRIP);
        PyramidExGeom_line->addPrimitiveSet(drawElements_line);
        lineGeode->addDrawable(PyramidExGeom_line.get());

        PyramidExGeom_line->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
        PyramidExGeom_line->getOrCreateStateSet()->setRenderBinDetails(102, "RenderBin"); // 设置渲染二进制的详细信息
    }
#endif

    {
        osgEarth::Symbology::Color _cl(lineColor);
        pathStyle.getOrCreate<osgEarth::Symbology::LineSymbol>()->stroke()->color() = _cl;
        pathStyle.getOrCreate<osgEarth::Symbology::LineSymbol>()->stroke()->width() = lineWidth*5;
        pathStyle.getOrCreate<osgEarth::Symbology::LineSymbol>()->tessellation() = 120.0;
        pathStyle.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->clamping() = osgEarth::Symbology::AltitudeSymbol::CLAMP_TO_TERRAIN;
        pathStyle.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->technique() = osgEarth::Symbology::AltitudeSymbol::TECHNIQUE_DRAPE;
        pathStyle.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->verticalOffset() = 0.1;

        osg::Vec4d fillColor(1,1,0,1);
        osgEarth::Symbology::Color fill_cl(fillColor);

        pathStyle.getOrCreate<osgEarth::Symbology::PolygonSymbol>()->outline() = true;
        pathStyle.getOrCreate<osgEarth::Symbology::PolygonSymbol>()->fill()->color() = fill_cl;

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


    PyramidExGeodeswitch = new osg::Switch;
    // 设置粒子系统的 StateSet 以调整渲染顺序
    ////设置开启深度测试
//    PyramidExGeodeswitch->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
//    PyramidExGeodeswitch->getOrCreateStateSet()->setRenderBinDetails(102, "RenderBin"); // 设置渲染二进制的详细信息
    PyramidExGeodeswitch->addChild(mt);

    m_pGeoTransform = new osgEarth::GeoTransform();
    m_pGeoTransform->addChild(PyramidExGeodeswitch);


    mapNode->addChild(m_pGeoTransform.get());
}

PyramidEx::~PyramidEx()
{
}


void PyramidEx::SetCenter(const osg::Vec3d& vPt)
{
    m_pGeoTransform->setPosition(osgEarth::GeoPoint(m_pSRS, vPt, osgEarth::ALTMODE_RELATIVE));
    rebuild_map_line();
}

void PyramidEx::SetRectangleSize(double dW, double dH)
{
    m_dW=dW;
    m_dH=dH;
    rebuild();
}

void PyramidEx::generatePyramidEx(double dW, double dH, float height)
{
    PyramidExVertexes->clear();
    // 计算底面圆周上的点
    // 添加顶点
    float defaultheight = 0;
    PyramidExVertexes->push_back(osg::Vec3d(0.0f, 0.0f, defaultheight+height));

    PyramidExVertexes->push_back(osg::Vec3d(-dW/2, -dH/2, defaultheight));
    PyramidExVertexes->push_back(osg::Vec3d(-dW/2, dH/2, defaultheight));
    PyramidExVertexes->push_back(osg::Vec3d(dW/2, dH/2, defaultheight));
    PyramidExVertexes->push_back(osg::Vec3d(dW/2, -dW/2, defaultheight));

    PyramidExVertexes->push_back(osg::Vec3d(0.0f, 0.0f, defaultheight));


#ifdef USING_DRAW_OUTLINE
    drawElements_line->clear();
    drawElements_line->push_back(0);
    for (int i = 0; i <= 4;i++)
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
            drawElements_line->push_back(PyramidExVertexes->size());
        }
        else
        {
            drawElements_line->push_back(i);
            drawElements_line->push_back(0);
        }
    }
#endif
    drawElements_surface->clear();
    drawElements_surface->push_back(0);
    drawElements_surface->push_back(2);
    drawElements_surface->push_back(1);


    drawElements_surface->push_back(0);
    drawElements_surface->push_back(3);
    drawElements_surface->push_back(2);


    drawElements_surface->push_back(0);
    drawElements_surface->push_back(4);
    drawElements_surface->push_back(3);



    drawElements_surface->push_back(0);
    drawElements_surface->push_back(1);
    drawElements_surface->push_back(4);



//    drawElements_surface->push_back(PyramidExVertexes->size());
//    drawElements_surface->push_back(2);
//    drawElements_surface->push_back(1);


//    drawElements_surface->push_back(PyramidExVertexes->size());
//    drawElements_surface->push_back(3);
//    drawElements_surface->push_back(2);


//    drawElements_surface->push_back(PyramidExVertexes->size());
//    drawElements_surface->push_back(4);
//    drawElements_surface->push_back(3);



//    drawElements_surface->push_back(PyramidExVertexes->size());
//    drawElements_surface->push_back(1);
//    drawElements_surface->push_back(4);

}

void PyramidEx::rebuild()
{
    generatePyramidEx(m_dW, m_dH, m_height);

    PyramidExVertexes->dirty();

    PyramidExGeom_surface->dirtyDisplayList();
    PyramidExGeom_surface->dirtyBound();

#ifdef USING_DRAW_OUTLINE
    PyramidExGeom_line->dirtyDisplayList();
    PyramidExGeom_line->dirtyBound();
#endif
    rebuild_map_line();
}

void PyramidEx::rebuild_map_line()
{
    if(PyramidExVertexes->size() > 0)
    {
        pFeature->getGeometry()->clear();
        for (int i = 1; i <= PyramidExVertexes->size()-2; ++i)
        {
            auto &pt = PyramidExVertexes->at(i);
            osg::Vec3d newpt  =pt*m_pGeoTransform->getMatrix();
            osg::Vec3d vecLLHtmp;
            m_pSRS->getEllipsoid()->convertXYZToLatLongHeight(newpt.x(), newpt.y(), newpt.z(), vecLLHtmp.y(), vecLLHtmp.x(), vecLLHtmp.z());
            osg::Vec3d vecLLHtmp2(osg::RadiansToDegrees(vecLLHtmp.x()),
                                  osg::RadiansToDegrees(vecLLHtmp.y()),
                                  vecLLHtmp.z());
            pFeature->getGeometry()->push_back(vecLLHtmp2);
        }

        auto &pt = PyramidExVertexes->at(1);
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

void PyramidEx::SetHeight(double height)
{
    m_height=height;
    rebuild();
}

void PyramidEx::SetFillColor(const osgEarth::Color& c)
{
    PyramidExColorArray_surface->clear();
    PyramidExColorArray_surface->push_back(c);
    PyramidExColorArray_surface->dirty();

//    pathStyle.getOrCreate<osgEarth::Symbology::PolygonSymbol>()->fill()->color() = c;
//    featureNode->setStyle(pathStyle);
}

void PyramidEx::SetLineColor(const osgEarth::Symbology::Color &c)
{

#ifdef USING_DRAW_OUTLINE
    PyramidExColorArray_line->clear();
    PyramidExColorArray_line->push_back(c);
    PyramidExColorArray_line->dirty();
#endif
    pathStyle.getOrCreate<osgEarth::Symbology::LineSymbol>()->stroke()->color() = c;
    featureNode->setStyle(pathStyle);
}

void PyramidEx::updateLineWidth(const float &lineWidth)
{

#ifdef USING_DRAW_OUTLINE
    osg::LineWidth* linewidth = dynamic_cast<osg::LineWidth*>(PyramidExGeom_line->getOrCreateStateSet()->getAttribute(osg::StateAttribute::LINEWIDTH));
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

void PyramidEx::setVisible(bool b)
{
    PyramidExGeodeswitch_surface->setNodeMask(b?~0u:0);

#ifdef USING_DRAW_OUTLINE
    PyramidExGeodeswitch_line->setNodeMask(b?~0u:0);
#endif

    if(featureNode)
    {
        featureNode->setNodeMask(b?~0u:0);
    }
}


