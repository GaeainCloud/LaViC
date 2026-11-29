#include "TrackingPath.h"
#include <osg/LineWidth>
#include <osg/Stencil>
#include <osg/Multisample>
#include <osg/PolygonOffset>
#include <osg/Switch>
#include <cmath>
#include <QString>

//两个点之间的最小距离
#define DistaceBetweenTwoPoint 10

#define USING_BASEPOINT

TrackingPath::TrackingPath(osgEarth::MapNode* mapNode, const osg::Vec4d &lineColor, const float &lineWidth/*=1.0f*/)
#ifdef USING_TRACKING_STYLE_1
#endif
{
	this->mapNode = mapNode;
	geoSRS = mapNode->getMapSRS()->getGeographicSRS();

#ifdef USING_TRACKING_STYLE_1
	// 航迹线
	osg::ref_ptr<osg::Geode> lineGeode = new osg::Geode;
	lineGeode->setName("TrackLine");
	if (!lineGeom.valid())
	{
		lineGeom = new osg::Geometry;
	}
	if (!lineVertexes.valid())
	{
		lineVertexes = new osg::Vec3dArray;
	}
	lineVertexes->clear();
    if (!lineColorArray.valid())
	{
        lineColorArray = new osg::Vec4dArray;
	}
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
	if (!lineDrawArrays.valid())
	{
		lineDrawArrays = new osg::DrawArrays(GL_LINE_STRIP, 0, lineVertexes->size());
	}
	lineGeom->addPrimitiveSet(lineDrawArrays);
	osg::StateSet *pStateSet = lineGeom->getOrCreateStateSet();
	pStateSet->setMode(GL_LIGHTING, osg::StateAttribute::OFF);
    //pStateSet->setMode(GL_BLEND, osg::StateAttribute::ON);
    //pStateSet->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);
    osg::ref_ptr<osg::LineWidth> rpLineWidth = new osg::LineWidth(lineWidth);
	pStateSet->setAttributeAndModes(rpLineWidth, osg::StateAttribute::ON);
    osg::Multisample* pms= new osg::Multisample;
    pms->setSampleCoverage(16,true);
    pStateSet->setAttributeAndModes(pms,osg::StateAttribute::ON);
	lineGeode->addDrawable(lineGeom.get());
    pStateSet->setMode(GL_LINE_SMOOTH, osg::StateAttribute::ON);
    lineGeode->getOrCreateStateSet()->setMode(GL_POINT_SMOOTH, osg::StateAttribute::ON);
    osg::ref_ptr<osg::Stencil> lineStripStencil = new osg::Stencil;
    lineStripStencil->setFunction(osg::Stencil::ALWAYS, 0x0, 0x0);
    lineStripStencil->setOperation(osg::Stencil::INCR, osg::Stencil::INCR, osg::Stencil::INCR);
    lineGeode->getOrCreateStateSet()->setAttributeAndModes(lineStripStencil, osg::StateAttribute::ON);

    ///////////////////////////////////////////////////////////////////////////////////////////////////////////
    lineGeodeswitch = new osg::Switch;
    // 设置粒子系统的 StateSet 以调整渲染顺序
    ////设置开启深度测试
    lineGeodeswitch->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
    lineGeodeswitch->getOrCreateStateSet()->setRenderBinDetails(102, "RenderBin"); // 设置渲染二进制的详细信息
    lineGeodeswitch->addChild(lineGeode.get());
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////

	//高度面几何体
	osg::ref_ptr<osg::Geode> surfaceGeode = new osg::Geode;
	surfaceGeode->setName("Elevation");
	if (!surfaceGeom.valid())
	{
		surfaceGeom = new osg::Geometry;
	}
	if (!surfaceVertexes.valid())
	{
		surfaceVertexes = new osg::Vec3dArray;
	}
	surfaceVertexes->clear();
	if (!surfaceColor.valid())
	{
		surfaceColor = new osg::Vec4dArray;
	}
    surfaceColor->clear();
	surfaceGeom->setDataVariance(osg::Object::DYNAMIC);
	surfaceGeom->setUseDisplayList(false);
	surfaceGeom->setUseVertexBufferObjects(true);
	surfaceGeom->getOrCreateStateSet()->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);
	surfaceGeom->setColorArray(surfaceColor.get());
	surfaceGeom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
	surfaceGeom->setVertexArray(surfaceVertexes.get());
	if (!surfaceDrawArrays.valid())
	{
		surfaceDrawArrays = new osg::DrawArrays(osg::PrimitiveSet::QUAD_STRIP, 0, surfaceVertexes->size());
	}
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
    surfaceGeomswitch->getOrCreateStateSet()->setRenderBinDetails(102, "RenderBin"); // 设置渲染二进制的详细信息
    surfaceGeomswitch->addChild(surfaceGeode.get());
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifdef USING_BASEPOINT
    this->addChild(lineGeodeswitch.get());
    this->addChild(surfaceGeomswitch.get());
#else
    mapNode->addChild(lineGeodeswitch.get());
    mapNode->addChild(surfaceGeomswitch.get());
#endif

#else
    // 创建路径样式
    osgEarth::Symbology::Style pathStyle;
    osgEarth::Symbology::Color _cl(lineColor);
    pathStyle.getOrCreate<osgEarth::Symbology::LineSymbol>()->stroke()->color() = _cl;
    pathStyle.getOrCreate<osgEarth::Symbology::LineSymbol>()->stroke()->width() = lineWidth;
    pathStyle.getOrCreate<osgEarth::Symbology::LineSymbol>()->tessellation() = 20.0;
    pathStyle.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->clamping() = osgEarth::Symbology::AltitudeSymbol::CLAMP_NONE;
    pathStyle.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->technique() = osgEarth::Symbology::AltitudeSymbol::TECHNIQUE_MAP;
    pathStyle.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->verticalOffset() = 0.1;

    osg::ref_ptr<osgEarth::Annotation::LineString> lineString = new osgEarth::Annotation::LineString();
    //    lineString->push_back(lla); // 添加航迹的第一个点

    // 创建Feature
    pFeature = new osgEarth::Features::Feature(lineString, mapNode->getMapSRS(), pathStyle);

    // 创建FeatureNode并设置为动态
    featureNode = new osgEarth::Annotation::FeatureNode(pFeature);
    featureNode->setMapNode(mapNode);
    featureNode->setDynamic(true);
//    featureNode->init();
//#ifdef USING_BASEPOINT
//    // 添加到场景中
//    this->addChild(featureNode);
//#else
    // 添加到场景中
    mapNode->addChild(featureNode);
//#endif

    featureNode->init();

    _pathStyleBaseline.getOrCreate<osgEarth::Symbology::LineSymbol>()->stroke()->color() = osgEarth::Symbology::Color::Purple;
    _pathStyleBaseline.getOrCreate<osgEarth::Symbology::LineSymbol>()->stroke()->width() = lineWidth/2;
    _pathStyleBaseline.getOrCreate<osgEarth::Symbology::LineSymbol>()->tessellation() = 20.0;
    _pathStyleBaseline.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->clamping() = osgEarth::Symbology::AltitudeSymbol::CLAMP_NONE;
    _pathStyleBaseline.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->technique() = osgEarth::Symbology::AltitudeSymbol::TECHNIQUE_MAP;
    _pathStyleBaseline.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->verticalOffset() = 0.1;
    osgEarth::Features::FeatureList pfeatureBaselineList;
    _featureBaseline = new osgEarth::Annotation::FeatureNode(pfeatureBaselineList);
    _featureBaseline->setMapNode(mapNode);
    _featureBaseline->setDynamic(true);
//#ifdef USING_BASEPOINT
//    // 添加到场景中
//    this->addChild(_featureBaseline);
//#else
    // 添加到场景中
    mapNode->addChild(_featureBaseline);
//#endif
    _featureBaseline->init();


    // 设置粒子系统的 StateSet 以调整渲染顺序
    ////设置开启深度测试
    featureNode->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
    featureNode->getOrCreateStateSet()->setRenderBinDetails(102, "RenderBin"); // 设置渲染二进制的详细信息


    _featureBaseline->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
    _featureBaseline->getOrCreateStateSet()->setRenderBinDetails(102, "RenderBin"); // 设置渲染二进制的详细信息
#endif

}

void TrackingPath::addPoint(const osg::Vec3d &lla)
{
#ifdef USING_TRACKING_STYLE_1

    //转换成弧度
    osg::Vec3d llaRad = osg::Vec3d(osg::DegreesToRadians(lla.x()), osg::DegreesToRadians(lla.y()), lla.z());
    updateLine(llaRad);
    osg::Vec3d groundLLA=llaRad;//新来的航迹点垂直映射地面对应的经纬度高程
    mapNode->getTerrain()->getHeight(geoSRS,  osg::RadiansToDegrees(groundLLA.x()),  osg::RadiansToDegrees(groundLLA.y()), &groundLLA.z());
    updateSurface(llaRad, groundLLA);

#else
    updateTrackingPath(lla);
#endif

}

void TrackingPath::addPoints(const std::vector<osg::Vec3d> &llaList_up,
                             const std::vector<double> &llaList_down,
                             const std::vector<std::tuple<osg::Vec4,osg::Vec4>> &cls)
{

    if(llaList_up.empty())
    {
        clearPath();
    }
    else
    {
        osg::Vec4 cl_height = osg::Vec4(0, 0.5, 1, 0);
        osg::Vec4 cl_ground = osg::Vec4(128 / 255.0, 42 / 255.0, 42 / 255.0, 1);
        for(int index = 0; index < llaList_up.size(); index ++)
        {
            const auto& lla = llaList_up.at(index);

            bool bRefresh = (index == llaList_up.size() - 1) ? true : false;
#ifdef USING_TRACKING_STYLE_1
            osg::Vec3d llaRad = osg::Vec3d(osg::DegreesToRadians(lla.x()), osg::DegreesToRadians(lla.y()), lla.z());
            updateLine(llaRad, bRefresh);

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
                cl_height = osg::Vec4(0, 0.5, 1, 0);
                cl_ground = osg::Vec4(128 / 255.0, 42 / 255.0, 42 / 255.0, 1);
            }
            updateSurface(llaRad, groundLLA, cl_height, cl_ground, bRefresh);
#else
            updateTrackingPath(lla, bRefresh);
#endif
        }
    }
}

void TrackingPath::updateLineColor(const osg::Vec4d &lineColor)
{
#ifdef USING_TRACKING_STYLE_1
    lineColorArray->clear();
    lineColorArray->push_back(lineColor);
    lineColorArray->dirty();
#endif
}

void TrackingPath::updateLineWidth(const float &lineWidth)
{
#ifdef USING_TRACKING_STYLE_1
    osg::LineWidth* linewidth = dynamic_cast<osg::LineWidth*>(lineGeom->getOrCreateStateSet()->getAttribute(osg::StateAttribute::LINEWIDTH));
    if(linewidth)
    {
        linewidth->setWidth(lineWidth);
    }
#endif
}

void TrackingPath::clearPath()
{
#ifdef USING_TRACKING_STYLE_1
    lineVertexes->clear();
    lineVertexes->dirty();
    if (lineDrawArrays.valid())
    {
        lineDrawArrays->set(GL_LINE_STRIP, 0, 0);
    }
    lineGeom->dirtyDisplayList();
    lineGeom->dirtyBound();

    ///////////////////////////////////////////////////////////////////////////////////

    surfaceVertexes->clear();
    surfaceVertexes->dirty();
    if (surfaceDrawArrays.valid())
    {
        surfaceDrawArrays->set(osg::PrimitiveSet::QUAD_STRIP, 0, 0);
    }
    surfaceGeom->dirtyDisplayList();
    surfaceGeom->dirtyBound();


#else
    if(pFeature)
    {
        pFeature->getGeometry()->clear();
    }
    if(featureNode)
    {
        featureNode->dirty();
    }
#endif
}

void TrackingPath::setLineVisible(bool b)
{
#ifdef USING_TRACKING_STYLE_1
    lineGeodeswitch->setNodeMask(b?~0u:0);
#else
    if(featureNode)
    {
        featureNode->setNodeMask(b?~0u:0);
    }
#endif
}

void TrackingPath::setPlaneVisible(bool b)
{
#ifdef USING_TRACKING_STYLE_1
    surfaceGeomswitch->setNodeMask(b?~0u:0);
#else
    if(_featureBaseline)
    {
        _featureBaseline->setNodeMask(b?~0u:0);
    }
#endif
}

#ifdef USING_TRACKING_STYLE_1
void TrackingPath::initPath(const std::vector<osg::Vec3d> &llaList)
{
    for(auto lla:llaList)
    {
        osg::Vec3d llaRad = osg::Vec3d(osg::DegreesToRadians(lla.x()), osg::DegreesToRadians(lla.y()), lla.z());
        updateLine(llaRad);
        osg::Vec3d groundLLA=llaRad;//新来的航迹点垂直映射地面对应的经纬度高程
        mapNode->getTerrain()->getHeight(geoSRS,  osg::RadiansToDegrees(groundLLA.x()),  osg::RadiansToDegrees(groundLLA.y()), &groundLLA.z());
        updateSurface(llaRad, groundLLA);
    }
}


void XYZ2LLH(const osgEarth::SpatialReference* geoSRS, const osg::Vec3d& vecXYZ, osg::Vec3d& vecLLH)
{
    geoSRS->getEllipsoid()->convertXYZToLatLongHeight(vecXYZ.x(), vecXYZ.y(), vecXYZ.z(), vecLLH.y(), vecLLH.x(), vecLLH.z());
}

void LLH2XYZ(const osgEarth::SpatialReference* geoSRS, const osg::Vec3d& vecLLH, osg::Vec3d& vecXYZ)
{
    geoSRS->getEllipsoid()->convertLatLongHeightToXYZ(vecLLH.y(), vecLLH.x(), vecLLH.z(), vecXYZ.x(), vecXYZ.y(), vecXYZ.z());
}

void TrackingPath::updateLine(const osg::Vec3d& newLLA, bool bRefresh)
{
	int nSize = lineVertexes->size();

	osg::Vec3d newXYZ;//新来的点对应的xyz
	LLH2XYZ(geoSRS, newLLA, newXYZ);
	if (nSize >= 2)
	{
        osg::Vec3d lastFlyPtXYZ = lineVertexes->at(nSize - 2) + basePoint;//倒数第二个存储的航迹点
		osg::Vec3d lastFlyPtLLA;
        XYZ2LLH(geoSRS, lastFlyPtXYZ, lastFlyPtLLA);
		//计算两个航迹点水平距离
        double dLength = osgEarth::GeoMath::distance(lastFlyPtLLA.y(), lastFlyPtLLA.x(), newLLA.y(), (newLLA.x()));
        //空间距离
        dLength = (lastFlyPtXYZ-newXYZ).length();
        if (dLength > DistaceBetweenTwoPoint)
		{
            lineVertexes->push_back(newXYZ - basePoint);
		}
		else
		{
            lineVertexes->at(nSize - 1) = newXYZ - basePoint;
		}
	}
	else
	{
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
        lineVertexes->push_back(newXYZ - basePoint);

	}
    if(bRefresh)
    {
        lineVertexes->dirty();
        if (lineDrawArrays.valid())
        {
            lineDrawArrays->set(GL_LINE_STRIP, 0, lineVertexes->size());
        }

        lineGeom->dirtyDisplayList();
        lineGeom->dirtyBound();
    }
}
void TrackingPath::updateSurface(const osg::Vec3d &newLLA,const osg::Vec3d &groundLLA_,const osg::Vec4& cl_height,const osg::Vec4& cl_ground, bool bRefresh)
{
    osg::Vec3d groundLLA = groundLLA_;
    //如果地面点的海拔太低（由于地形未加载完全）
    if (groundLLA.z()<-10000)
    {
        groundLLA.z() = 0;
    }

    osg::Vec3d newXYZ, groundXYZ;
	LLH2XYZ(geoSRS, newLLA, newXYZ);
	LLH2XYZ(geoSRS, groundLLA, groundXYZ);
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////

	int nSize = surfaceVertexes->size();
	if (nSize >= 4)
	{
		osg::Vec3d lastFlyPtXYZ = surfaceVertexes->at(nSize - 4);//倒数第二个存储的航迹点
		osg::Vec3d lastFlyPtLLA;
        XYZ2LLH(geoSRS, lastFlyPtXYZ + basePoint, lastFlyPtLLA);
		//计算两个航迹点水平距离
        double dLength = osgEarth::GeoMath::distance(lastFlyPtLLA.y(), lastFlyPtLLA.x(), newLLA.y(), newLLA.x());

        if (dLength > DistaceBetweenTwoPoint)
		{
			surfaceVertexes->push_back(newXYZ - basePoint);
			surfaceVertexes->push_back(groundXYZ - basePoint);
            surfaceColor->push_back(cl_height);//航迹点颜色
            surfaceColor->push_back(cl_ground);//对应地面点颜色
		}
		else
		{
            surfaceVertexes->at(nSize - 2) = newXYZ - basePoint;
			surfaceVertexes->at(nSize - 1) = groundXYZ - basePoint;
        }
	}
	else
	{
        surfaceVertexes->push_back(newXYZ - basePoint);
		surfaceVertexes->push_back(groundXYZ - basePoint);

        surfaceColor->push_back(cl_height);//航迹点颜色
        surfaceColor->push_back(cl_ground);//对应地面点颜色
	}

    if(bRefresh)
    {
        surfaceVertexes->dirty();
        if (surfaceDrawArrays.valid() && surfaceVertexes->size() >= 4)
        {
            surfaceDrawArrays->set(osg::PrimitiveSet::QUAD_STRIP, 0, surfaceVertexes->size());
        }

        //surfaceColor->dirty();

        surfaceGeom->dirtyDisplayList();
        surfaceGeom->dirtyBound();
    }
}


#else
void TrackingPath::updateTrackingPath(const osg::Vec3& lla, bool bRefresh)
{
    osg::Vec3d newlla = lla;//新来的点对应的xyz
    pFeature->getGeometry()->push_back(newlla);

    //飞机位置对应的地面高程
    double groundAlt=0;
    bool b=mapNode->getTerrain()->getHeight(mapNode->getMapSRS(), newlla.x(), newlla.y(), &groundAlt);

    osg::Vec3d vPoint = newlla;
    osgEarth::Features::Feature* pfeature = new osgEarth::Features::Feature(new osgEarth::Annotation::LineString, mapNode->getMapSRS(), _pathStyleBaseline);
    pfeature->getGeometry()->push_back(vPoint);
    vPoint.z() = groundAlt;

    pfeature->getGeometry()->push_back(vPoint);
    _featureBaseline->getFeatures().push_back(pfeature);
    if(bRefresh)
    {
        featureNode->dirty();
        _featureBaseline->dirty();

    }
}
#endif
