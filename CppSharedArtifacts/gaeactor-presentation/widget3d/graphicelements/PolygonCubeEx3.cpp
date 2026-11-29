#include "PolygonCubeEx3.h"
#include <osg/LineWidth>
#include <osg/Stencil>
#include <osg/Multisample>
#include <osg/PolygonOffset>
#include <osg/Switch>
#include <osg/CullFace>
#include <osg/FrontFace>

#include <cmath>
#include <QString>

//两个点之间的最小距离
#define DistaceBetweenTwoPoint 10

#define USING_BASEPOINT

PolygonCubeEx3::PolygonCubeEx3(osgEarth::MapNode* mapNode, const osg::Vec4d &lineColor, const float &lineWidth/*=1.0f*/)
#ifdef USING_TRACKING_STYLE_1
#endif
{
	this->mapNode = mapNode;
	geoSRS = mapNode->getMapSRS()->getGeographicSRS();

    // 航迹线
	osg::ref_ptr<osg::Geode> lineGeode = new osg::Geode;
    lineGeode->setName("TrackLine");
    lineGeom = new osg::Geometry;
    lineVertexes = new osg::Vec3dArray;
    lineVertexes->clear();
    lineColorArray = new osg::Vec4dArray;
    lineColorArray->clear();
    lineColorArray->push_back(lineColor);
	lineGeom->setDataVariance(osg::Object::DYNAMIC);
	lineGeom->setUseDisplayList(false);
	lineGeom->setUseVertexBufferObjects(true);
    lineGeom->setColorArray(lineColorArray.get());
    //lineGeom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
	lineGeom->setColorBinding(osg::Geometry::BIND_OVERALL);
	lineGeom->setVertexArray(lineVertexes.get());
	lineGeom->setNormalArray(lineVertexes.get());
    lineGeom->setNormalBinding(osg::Geometry::BIND_PER_VERTEX);
    lineDrawArrays = new osg::DrawArrayLengths(GL_LINE_STRIP);
    lineGeom->addPrimitiveSet(lineDrawArrays);
    lineGeom->getOrCreateStateSet()->setMode(GL_LIGHTING, osg::StateAttribute::OFF);
    lineGeom->getOrCreateStateSet()->setMode(GL_BLEND, osg::StateAttribute::ON);
    lineGeom->getOrCreateStateSet()->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);
    osg::ref_ptr<osg::LineWidth> rpLineWidth = new osg::LineWidth(lineWidth);
    lineGeom->getOrCreateStateSet()->setAttributeAndModes(rpLineWidth, osg::StateAttribute::ON);
	//osg::Multisample* pms= new osg::Multisample;
	//pms->setSampleCoverage(16,true);
	//pStateSet->setAttributeAndModes(pms,osg::StateAttribute::ON);
	lineGeode->addDrawable(lineGeom.get());
    lineGeom->getOrCreateStateSet()->setMode(GL_LINE_SMOOTH, osg::StateAttribute::ON);
    //lineGeode->getOrCreateStateSet()->setMode(GL_POINT_SMOOTH, osg::StateAttribute::ON);
    //osg::ref_ptr<osg::Stencil> lineStripStencil = new osg::Stencil;
    //lineStripStencil->setFunction(osg::Stencil::ALWAYS, 0x0, 0x0);
    //lineStripStencil->setOperation(osg::Stencil::INCR, osg::Stencil::INCR, osg::Stencil::INCR);
    //lineGeode->getOrCreateStateSet()->setAttributeAndModes(lineStripStencil, osg::StateAttribute::ON);

    ///////////////////////////////////////////////////////////////////////////////////////////////////////////
    lineGeodeswitch = new osg::Switch;
    // 设置粒子系统的 StateSet 以调整渲染顺序
    ////设置开启深度测试
    lineGeodeswitch->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
    lineGeodeswitch->getOrCreateStateSet()->setRenderBinDetails(102, "RenderBin"); // 设置渲染二进制的详细信息
    lineGeodeswitch->addChild(lineGeode.get());
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////

    osg::ref_ptr<osg::Geode> lineHeightGeode = new osg::Geode;
    lineHeightGeode->setName("TracklineHeight");
    lineHeightGeom = new osg::Geometry;
    lineHeightVertexes = new osg::Vec3dArray;
    lineHeightVertexes->clear();
    lineHeightColorArray = new osg::Vec4dArray;
    lineHeightColorArray->clear();
    lineHeightColorArray->push_back(lineColor);
    lineHeightGeom->setDataVariance(osg::Object::DYNAMIC);
    lineHeightGeom->setUseDisplayList(false);
    lineHeightGeom->setUseVertexBufferObjects(true);
    lineHeightGeom->setColorArray(lineHeightColorArray.get());
    //lineHeightGeom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
    lineHeightGeom->setColorBinding(osg::Geometry::BIND_OVERALL);
    lineHeightGeom->setVertexArray(lineHeightVertexes.get());
    lineHeightGeom->setNormalArray(lineHeightVertexes.get());
    lineHeightGeom->setNormalBinding(osg::Geometry::BIND_PER_VERTEX);
    lineHeightDrawArrays = new osg::DrawArrayLengths(GL_LINES);
    lineHeightGeom->addPrimitiveSet(lineHeightDrawArrays);
    lineHeightGeom->getOrCreateStateSet()->setMode(GL_LIGHTING, osg::StateAttribute::OFF);
    lineHeightGeom->getOrCreateStateSet()->setMode(GL_BLEND, osg::StateAttribute::ON);
    lineHeightGeom->getOrCreateStateSet()->setMode(GL_CULL_FACE, osg::StateAttribute::ON);
    lineHeightGeom->getOrCreateStateSet()->setAttributeAndModes(new osg::CullFace(osg::CullFace::BACK), osg::StateAttribute::ON);
    lineHeightGeom->getOrCreateStateSet()->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);
    osg::ref_ptr<osg::LineWidth> rplineHeightWidth = new osg::LineWidth(lineWidth);
    lineHeightGeom->getOrCreateStateSet()->setAttributeAndModes(rplineHeightWidth, osg::StateAttribute::ON);
    lineHeightGeode->addDrawable(lineHeightGeom.get());
    lineHeightGeom->getOrCreateStateSet()->setMode(GL_LINE_SMOOTH, osg::StateAttribute::ON);

    ///////////////////////////////////////////////////////////////////////////////////////////////////////////
    lineHeightGeodeswitch = new osg::Switch;
    // 设置粒子系统的 StateSet 以调整渲染顺序
    ////设置开启深度测试
    lineHeightGeodeswitch->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
    lineHeightGeodeswitch->getOrCreateStateSet()->setRenderBinDetails(102, "RenderBin"); // 设置渲染二进制的详细信息
    lineHeightGeodeswitch->addChild(lineHeightGeode.get());

    ///////////////////////////////////////////////////////////////////////////////////////////////////////////
    osg::ref_ptr<osg::Geode> lineDownGeode = new osg::Geode;
    lineDownGeode->setName("TracklineDown");
    lineDownGeom = new osg::Geometry;
    lineDownVertexes = new osg::Vec3dArray;
    lineDownVertexes->clear();
    lineDownColorArray = new osg::Vec4dArray;
    lineDownColorArray->clear();
    lineDownColorArray->push_back(lineColor);
    lineDownGeom->setDataVariance(osg::Object::DYNAMIC);
    lineDownGeom->setUseDisplayList(false);
    lineDownGeom->setUseVertexBufferObjects(true);
    lineDownGeom->setColorArray(lineDownColorArray.get());
    //lineDownGeom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
    lineDownGeom->setColorBinding(osg::Geometry::BIND_OVERALL);
    lineDownGeom->setVertexArray(lineDownVertexes.get());
    lineDownGeom->setNormalArray(lineDownVertexes.get());
    lineDownGeom->setNormalBinding(osg::Geometry::BIND_PER_VERTEX);
    lineDownDrawArrays = new osg::DrawArrayLengths(GL_LINE_STRIP);
    lineDownGeom->addPrimitiveSet(lineDownDrawArrays);
    lineDownGeom->getOrCreateStateSet()->setMode(GL_LIGHTING, osg::StateAttribute::OFF);
    lineDownGeom->getOrCreateStateSet()->setMode(GL_BLEND, osg::StateAttribute::ON);
    lineDownGeom->getOrCreateStateSet()->setMode(GL_CULL_FACE, osg::StateAttribute::ON);
    lineDownGeom->getOrCreateStateSet()->setAttributeAndModes(new osg::CullFace(osg::CullFace::BACK), osg::StateAttribute::ON);
    lineDownGeom->getOrCreateStateSet()->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);
    osg::ref_ptr<osg::LineWidth> rplineDownWidth = new osg::LineWidth(lineWidth);
    lineDownGeom->getOrCreateStateSet()->setAttributeAndModes(rplineDownWidth, osg::StateAttribute::ON);
    lineDownGeode->addDrawable(lineDownGeom.get());
    lineDownGeom->getOrCreateStateSet()->setMode(GL_LINE_SMOOTH, osg::StateAttribute::ON);

    ///////////////////////////////////////////////////////////////////////////////////////////////////////////
    lineDownGeodeswitch = new osg::Switch;
    // 设置粒子系统的 StateSet 以调整渲染顺序
    ////设置开启深度测试
    lineDownGeodeswitch->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
    lineDownGeodeswitch->getOrCreateStateSet()->setRenderBinDetails(102, "RenderBin"); // 设置渲染二进制的详细信息
    lineDownGeodeswitch->addChild(lineDownGeode.get());

    ///////////////////////////////////////////////////////////////////////////////////////////////////////////
    //高度面几何体
    osg::ref_ptr<osg::Geode> surfaceGeode = new osg::Geode;
    surfaceGeode->setName("Elevation");
    surfaceGeom = new osg::Geometry;
    surfaceVertexes = new osg::Vec3dArray;
    surfaceVertexes->clear();
    surfaceColor = new osg::Vec4dArray;
    surfaceColor->clear();
    surfaceGeom->setDataVariance(osg::Object::DYNAMIC);
    surfaceGeom->setUseDisplayList(false);
    surfaceGeom->setUseVertexBufferObjects(true);
    surfaceGeom->getOrCreateStateSet()->setMode(GL_BLEND, osg::StateAttribute::ON);
    surfaceGeom->getOrCreateStateSet()->setMode(GL_CULL_FACE, osg::StateAttribute::ON);
    surfaceGeom->getOrCreateStateSet()->setAttributeAndModes(new osg::CullFace(osg::CullFace::BACK), osg::StateAttribute::ON);
    surfaceGeom->getOrCreateStateSet()->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);
    surfaceGeom->setColorArray(surfaceColor.get());
    surfaceGeom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
    surfaceGeom->setVertexArray(surfaceVertexes.get());
    surfaceDrawArrays = new osg::DrawArrayLengths(osg::PrimitiveSet::QUAD_STRIP);
	surfaceGeom->addPrimitiveSet(surfaceDrawArrays);
	surfaceGeode->addDrawable(surfaceGeom.get());
	surfaceGeom->getOrCreateStateSet()->setAttributeAndModes(new osg::PolygonOffset(1, 1), osg::StateAttribute::ON);
	surfaceGeom->getOrCreateStateSet()->setMode(GL_LIGHTING, osg::StateAttribute::OFF | osg::StateAttribute::PROTECTED | osg::StateAttribute::OVERRIDE);
	//撤销Blend，启用ALPHA_TO_COVERAGE，这样可以解决面重叠引起的闪烁问题
	surfaceGeom->getOrCreateStateSet()->setMode(GL_BLEND,osg::StateAttribute::ON | osg::StateAttribute::PROTECTED | osg::StateAttribute::OVERRIDE);
    //m_rpElevaGeom->getOrCreateStateSet()->setMode(GL_SAMPLE_ALPHA_TO_COVERAGE_ARB, osg::StateAttribute::ON | osg::StateAttribute::PROTECTED | osg::StateAttribute::OVERRIDE);

    ///////////////////////////////////////////////////////////////////////////////////////////////////////////
    surfaceGeomswitch = new osg::Switch;
    // 设置粒子系统的 StateSet 以调整渲染顺序
    ////设置开启深度测试
    surfaceGeomswitch->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
    surfaceGeomswitch->getOrCreateStateSet()->setRenderBinDetails(103, "RenderBin"); // 设置渲染二进制的详细信息
    surfaceGeomswitch->addChild(surfaceGeode.get());
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////

    //高度面几何体
    osg::ref_ptr<osg::Geode> surfaceUpGeode = new osg::Geode;
    surfaceUpGeode->setName("Up");
    surfaceUpGeom = new osg::Geometry;
    surfaceUpVertexes = new osg::Vec3dArray;
    surfaceUpVertexes->clear();
    surfaceUpColor = new osg::Vec4dArray;
    surfaceUpColor->clear();
    surfaceUpGeom->setDataVariance(osg::Object::DYNAMIC);
    surfaceUpGeom->setUseDisplayList(false);
    surfaceUpGeom->setUseVertexBufferObjects(true);
    surfaceUpGeom->getOrCreateStateSet()->setMode(GL_BLEND, osg::StateAttribute::ON);
    surfaceUpGeom->getOrCreateStateSet()->setMode(GL_CULL_FACE, osg::StateAttribute::ON);
    surfaceUpGeom->getOrCreateStateSet()->setAttributeAndModes(new osg::CullFace(osg::CullFace::BACK), osg::StateAttribute::ON);
    surfaceUpGeom->getOrCreateStateSet()->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);
    surfaceUpGeom->setColorArray(surfaceUpColor.get());
    surfaceUpGeom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
    surfaceUpGeom->setVertexArray(surfaceUpVertexes.get());
    surfaceUpDrawArrays = new osg::DrawArrayLengths(osg::PrimitiveSet::POLYGON);
    surfaceUpGeom->addPrimitiveSet(surfaceUpDrawArrays);
    surfaceUpGeode->addDrawable(surfaceUpGeom.get());
    surfaceUpGeom->getOrCreateStateSet()->setAttributeAndModes(new osg::PolygonOffset(1, 1), osg::StateAttribute::ON);
    surfaceUpGeom->getOrCreateStateSet()->setMode(GL_LIGHTING, osg::StateAttribute::OFF | osg::StateAttribute::PROTECTED | osg::StateAttribute::OVERRIDE);
    //撤销Blend，启用ALPHA_TO_COVERAGE，这样可以解决面重叠引起的闪烁问题
    surfaceUpGeom->getOrCreateStateSet()->setMode(GL_BLEND,osg::StateAttribute::ON | osg::StateAttribute::PROTECTED | osg::StateAttribute::OVERRIDE);
    //m_rpElevaGeom->getOrCreateStateSet()->setMode(GL_SAMPLE_ALPHA_TO_COVERAGE_ARB, osg::StateAttribute::ON | osg::StateAttribute::PROTECTED | osg::StateAttribute::OVERRIDE);

    ///////////////////////////////////////////////////////////////////////////////////////////////////////////
    surfaceUpGeomswitch = new osg::Switch;
    // 设置粒子系统的 StateSet 以调整渲染顺序
    ////设置开启深度测试
    surfaceUpGeomswitch->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
    surfaceUpGeomswitch->getOrCreateStateSet()->setRenderBinDetails(103, "RenderBin"); // 设置渲染二进制的详细信息
    surfaceUpGeomswitch->addChild(surfaceUpGeode.get());
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////

    //高度面几何体
    osg::ref_ptr<osg::Geode> surfaceDownGeode = new osg::Geode;
    surfaceDownGeode->setName("Down");
    surfaceDownGeom = new osg::Geometry;
    surfaceDownVertexes = new osg::Vec3dArray;
    surfaceDownVertexes->clear();
    surfaceDownColor = new osg::Vec4dArray;
    surfaceDownColor->clear();
    surfaceDownGeom->setDataVariance(osg::Object::DYNAMIC);
    surfaceDownGeom->setUseDisplayList(false);
    surfaceDownGeom->setUseVertexBufferObjects(true);
    surfaceDownGeom->getOrCreateStateSet()->setMode(GL_BLEND, osg::StateAttribute::ON);
    surfaceDownGeom->getOrCreateStateSet()->setMode(GL_CULL_FACE, osg::StateAttribute::ON);
    surfaceDownGeom->getOrCreateStateSet()->setAttributeAndModes(new osg::CullFace(osg::CullFace::BACK), osg::StateAttribute::ON);
    surfaceDownGeom->getOrCreateStateSet()->setMode(GL_FRONT_FACE, osg::StateAttribute::ON);
    surfaceDownGeom->getOrCreateStateSet()->setAttributeAndModes(new osg::FrontFace(osg::FrontFace::CLOCKWISE), osg::StateAttribute::ON);
    surfaceDownGeom->getOrCreateStateSet()->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);
    surfaceDownGeom->setColorArray(surfaceDownColor.get());
    surfaceDownGeom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
    surfaceDownGeom->setVertexArray(surfaceDownVertexes.get());
    surfaceDownDrawArrays = new osg::DrawArrayLengths(osg::PrimitiveSet::POLYGON);
    surfaceDownGeom->addPrimitiveSet(surfaceDownDrawArrays);
    surfaceDownGeode->addDrawable(surfaceDownGeom.get());
    surfaceDownGeom->getOrCreateStateSet()->setAttributeAndModes(new osg::PolygonOffset(1, 1), osg::StateAttribute::ON);
    surfaceDownGeom->getOrCreateStateSet()->setMode(GL_LIGHTING, osg::StateAttribute::OFF | osg::StateAttribute::PROTECTED | osg::StateAttribute::OVERRIDE);
    //撤销Blend，启用ALPHA_TO_COVERAGE，这样可以解决面重叠引起的闪烁问题
    surfaceDownGeom->getOrCreateStateSet()->setMode(GL_BLEND,osg::StateAttribute::ON | osg::StateAttribute::PROTECTED | osg::StateAttribute::OVERRIDE);
    //m_rpElevaGeom->getOrCreateStateSet()->setMode(GL_SAMPLE_ALPHA_TO_COVERAGE_ARB, osg::StateAttribute::ON | osg::StateAttribute::PROTECTED | osg::StateAttribute::OVERRIDE);

    ///////////////////////////////////////////////////////////////////////////////////////////////////////////
    surfaceDownGeomswitch = new osg::Switch;
    // 设置粒子系统的 StateSet 以调整渲染顺序
    ////设置开启深度测试
    surfaceDownGeomswitch->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
    surfaceDownGeomswitch->getOrCreateStateSet()->setRenderBinDetails(103, "RenderBin"); // 设置渲染二进制的详细信息
    surfaceDownGeomswitch->addChild(surfaceDownGeode.get());
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifdef USING_BASEPOINT
    this->addChild(lineGeodeswitch.get());
    this->addChild(lineHeightGeodeswitch.get());
    this->addChild(lineDownGeodeswitch.get());
    this->addChild(surfaceGeomswitch.get());
    this->addChild(surfaceUpGeomswitch.get());
    this->addChild(surfaceDownGeomswitch.get());
#else
    mapNode->addChild(lineGeodeswitch.get());
    mapNode->addChild(lineHeightGeodeswitch.get());
    mapNode->addChild(lineDownGeodeswitch.get());
    mapNode->addChild(surfaceGeomswitch.get());
    mapNode->addChild(surfaceUpGeomswitch.get());
    mapNode->addChild(surfaceDownGeomswitch.get());
#endif
}

void PolygonCubeEx3::addPoints(const std::vector<osg::Vec3d> &llaList_up,
                             const std::vector<double> &llaList_down,
                             const std::vector<std::tuple<osg::Vec4,osg::Vec4>> &cls)
{
    if(llaList_up.empty())
    {
        clearPath();
    }
    else
    {
        osg::Vec4 cl_height = osg::Vec4(1, 0, 1, 0.5);
        osg::Vec4 cl_ground = osg::Vec4(1, 0, 1, 0.5);

        int icount = llaList_up.size();
        for(int index = 0; index < llaList_up.size(); index ++)
        {
            const auto& lla = llaList_up.at(index);
            osg::Vec3d llaRad = osg::Vec3d(osg::DegreesToRadians(lla.x()), osg::DegreesToRadians(lla.y()), lla.z());

            osg::Vec3d groundLLA=llaRad;//新来的航迹点垂直映射地面对应的经纬度高程
            if(index < llaList_down.size()/* == llaList_up.size()*/)
            {
                groundLLA.z() = llaList_down.at(index);
            }
            else
            {
                mapNode->getTerrain()->getHeight(geoSRS,  osg::RadiansToDegrees(groundLLA.x()),  osg::RadiansToDegrees(groundLLA.y()), &groundLLA.z());
            }

            if(index < cls.size()/* == llaList_up.size()*/)
            {
                cl_height = std::get<0>(cls.at(index));
                cl_ground = std::get<1>(cls.at(index));
            }
            else
            {
                cl_height = osg::Vec4(1, 0, 1, 0.5);
                cl_ground = osg::Vec4(1, 0, 1, 0.5);
            }

            osg::Vec3d newXYZ, groundXYZ;
            geoSRS->getEllipsoid()->convertLatLongHeightToXYZ(llaRad.y(), llaRad.x(), llaRad.z(), newXYZ.x(), newXYZ.y(), newXYZ.z());
            geoSRS->getEllipsoid()->convertLatLongHeightToXYZ(groundLLA.y(), groundLLA.x(), groundLLA.z(), groundXYZ.x(), groundXYZ.y(), groundXYZ.z());


            int nSize = lineVertexes->size();
            if (nSize==0)
            {
#ifdef USING_BASEPOINT
                //第一个点作为基准点，这样做为了防止绘制出来的几何体抖动
                basePoint = newXYZ;
                this->setPosition(basePoint);
#else
                basePoint = osg::Vec3d(0.0,0.0,0.0);
#endif
            }
            osg::Vec3d uppointxyz = newXYZ - basePoint;
            osg::Vec3d downpointxyz = groundXYZ - basePoint;
            lineVertexes->push_back(uppointxyz);
            lineDownVertexes->push_back(downpointxyz);

            lineHeightVertexes->push_back(uppointxyz);
            lineHeightVertexes->push_back(downpointxyz);


            surfaceVertexes->push_back(uppointxyz);
            surfaceVertexes->push_back(downpointxyz);

            surfaceColor->push_back(cl_height);//航迹点颜色
            surfaceColor->push_back(cl_ground);//对应地面点颜色


            surfaceUpVertexes->push_back(uppointxyz);
            surfaceUpColor->push_back(cl_height);

            surfaceDownVertexes->push_back(downpointxyz);
            surfaceDownColor->push_back(cl_ground);
        }
        {
            {
                lineVertexes->dirty();
                if (lineDrawArrays.valid())
                {
                    lineDrawArrays->push_back(icount);
                }
                lineGeom->dirtyDisplayList();
                lineGeom->dirtyBound();
            }

            {
                lineDownVertexes->dirty();
                if (lineDownDrawArrays.valid())
                {
                    lineDownDrawArrays->push_back(icount);
                }
                lineDownGeom->dirtyDisplayList();
                lineDownGeom->dirtyBound();
            }

            {
                lineHeightVertexes->dirty();
                if (lineHeightDrawArrays.valid())
                {
                    lineHeightDrawArrays->push_back(icount*2);
                }

                lineHeightGeom->dirtyDisplayList();
                lineHeightGeom->dirtyBound();
            }

            {
                surfaceVertexes->dirty();
                if (surfaceDrawArrays.valid() && surfaceVertexes->size() >= 4)
                {
                    surfaceDrawArrays->push_back(icount*2);
                }
                surfaceGeom->dirtyDisplayList();
                surfaceGeom->dirtyBound();
            }

            {
                surfaceUpVertexes->dirty();
                if (surfaceUpDrawArrays.valid())
                {
                    surfaceUpDrawArrays->push_back(icount);
                }
                surfaceUpGeom->dirtyDisplayList();
                surfaceUpGeom->dirtyBound();
            }


            {
                surfaceDownVertexes->dirty();
                if (surfaceDownDrawArrays.valid())
                {
                    surfaceDownDrawArrays->push_back(icount);
                }
                surfaceDownGeom->dirtyDisplayList();
                surfaceDownGeom->dirtyBound();
            }
        }
    }
}

void PolygonCubeEx3::clearPath()
{
    lineVertexes->clear();
    lineVertexes->dirty();
    if (lineDrawArrays.valid())
    {
        lineDrawArrays->clear();
    }
    lineGeom->dirtyDisplayList();
    lineGeom->dirtyBound();


    lineHeightVertexes->clear();
    lineHeightVertexes->dirty();
    if (lineHeightDrawArrays.valid())
    {
        lineHeightDrawArrays->clear();
    }
    lineHeightGeom->dirtyDisplayList();
    lineHeightGeom->dirtyBound();


    lineDownVertexes->clear();
    lineDownVertexes->dirty();
    if (lineDownDrawArrays.valid())
    {
        lineDownDrawArrays->clear();
    }
    lineDownGeom->dirtyDisplayList();
    lineDownGeom->dirtyBound();

    ///////////////////////////////////////////////////////////////////////////////////

    surfaceVertexes->clear();
    surfaceColor->clear();
    surfaceVertexes->dirty();
    if (surfaceDrawArrays.valid())
    {
        surfaceDrawArrays->clear();
    }
    surfaceGeom->dirtyDisplayList();
    surfaceGeom->dirtyBound();

    ///////////////////////////////////////////////////////////////////////////////////

    surfaceUpVertexes->clear();
    surfaceUpColor->clear();
    surfaceUpVertexes->dirty();
    if (surfaceUpDrawArrays.valid())
    {
        surfaceUpDrawArrays->clear();
    }
    surfaceUpGeom->dirtyDisplayList();
    surfaceUpGeom->dirtyBound();

    ///////////////////////////////////////////////////////////////////////////////////

    surfaceDownVertexes->clear();
    surfaceDownColor->clear();
    surfaceDownVertexes->dirty();
    if (surfaceDownDrawArrays.valid())
    {
        surfaceDownDrawArrays->clear();
    }
    surfaceDownGeom->dirtyDisplayList();
    surfaceDownGeom->dirtyBound();
}

void PolygonCubeEx3::updateLineColor(const osg::Vec4d &lineColor)
{
    lineColorArray->clear();
    lineColorArray->push_back(lineColor);
    lineColorArray->dirty();

    lineHeightColorArray->clear();
    lineHeightColorArray->push_back(lineColor);
    lineHeightColorArray->dirty();

    lineDownColorArray->clear();
    lineDownColorArray->push_back(lineColor);
    lineDownColorArray->dirty();
}

void PolygonCubeEx3::updateLineWidth(const float &lineWidth)
{
    {
        osg::LineWidth* linewidth = dynamic_cast<osg::LineWidth*>(lineGeom->getOrCreateStateSet()->getAttribute(osg::StateAttribute::LINEWIDTH));
        if(linewidth)
        {
            linewidth->setWidth(lineWidth);
        }
    }

    {
        osg::LineWidth* linewidth = dynamic_cast<osg::LineWidth*>(lineHeightGeom->getOrCreateStateSet()->getAttribute(osg::StateAttribute::LINEWIDTH));
        if(linewidth)
        {
            linewidth->setWidth(lineWidth);
        }
    }

    {
        osg::LineWidth* linewidth = dynamic_cast<osg::LineWidth*>(lineDownGeom->getOrCreateStateSet()->getAttribute(osg::StateAttribute::LINEWIDTH));
        if(linewidth)
        {
            linewidth->setWidth(lineWidth);
        }
    }
}

void PolygonCubeEx3::setVisible(bool b)
{
    this->setLineVisible(b);
    this->setPlaneVisible(b);
}

void PolygonCubeEx3::setLineVisible(bool b)
{
    lineGeodeswitch->setNodeMask(b?~0u:0);
    lineHeightGeodeswitch->setNodeMask(b?~0u:0);
    lineDownGeodeswitch->setNodeMask(b?~0u:0);
}

void PolygonCubeEx3::setPlaneVisible(bool b)
{
    surfaceGeomswitch->setNodeMask(b?~0u:0);
    surfaceUpGeomswitch->setNodeMask(b?~0u:0);
    surfaceDownGeomswitch->setNodeMask(b?~0u:0);

}

