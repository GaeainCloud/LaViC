#include "TrackingPathEx.h"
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

TrackingPathEx::TrackingPathEx(osgEarth::MapNode* mapNode, const osg::Vec4d &lineColor, const float &lineWidth/*=1.0f*/)
{
	this->mapNode = mapNode;
	geoSRS = mapNode->getMapSRS()->getGeographicSRS();

    // 创建路径样式
    osgEarth::Symbology::Color _cl(lineColor);
    pathStyle.getOrCreate<osgEarth::Symbology::LineSymbol>()->stroke()->color() = _cl;
    pathStyle.getOrCreate<osgEarth::Symbology::LineSymbol>()->stroke()->width() = lineWidth*3;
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
    _pathStyleBaseline.getOrCreate<osgEarth::Symbology::LineSymbol>()->stroke()->width() = lineWidth*3/2;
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


}

void TrackingPathEx::addPoint(const osg::Vec3d &lla)
{
    updateTrackingPathEx(lla);
}

void TrackingPathEx::addPoints(const std::vector<osg::Vec3d> &llaList_up,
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
            updateTrackingPathEx(lla, bRefresh);
        }
    }
}

void TrackingPathEx::updateLineColor(const osg::Vec4d &lineColor)
{
    osgEarth::Symbology::Color _cl2(lineColor);
    pathStyle.getOrCreate<osgEarth::Symbology::LineSymbol>()->stroke()->color() = _cl2;
    featureNode->setStyle(pathStyle);
}

void TrackingPathEx::updateLineWidth(const float &lineWidth)
{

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

void TrackingPathEx::clearPath()
{
    if(pFeature)
    {
        pFeature->getGeometry()->clear();
    }
    if(featureNode)
    {
        featureNode->dirty();
    }
}

void TrackingPathEx::setLineVisible(bool b)
{
    if(featureNode)
    {
        featureNode->setNodeMask(b?~0u:0);
    }
}

void TrackingPathEx::setPlaneVisible(bool b)
{
    if(_featureBaseline)
    {
        _featureBaseline->setNodeMask(b?~0u:0);
    }
}

void TrackingPathEx::updateTrackingPathEx(const osg::Vec3& lla, bool bRefresh)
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
