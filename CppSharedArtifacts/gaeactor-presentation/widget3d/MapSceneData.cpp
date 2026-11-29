#include "MapSceneData.h"
#include <QtCore/QDebug>
#include <QtCore/QMap>
#include <QtCore/QFileInfo>
#include <QtCore/QDir>
#include <osgFX/Scribe>
#include <osg/Switch>
#include <osgDB/ReadFile>
#include <osg/MatrixTransform>
#include <osg/Multisample>


#include <osgEarth/MapNode>

#include <osgEarth/ElevationQuery>

#include <osgEarthUtil/EarthManipulator>
#include <osgEarthAnnotation/PlaceNode>
#include <osgEarthUtil/RTTPicker>
#include <osgEarthUtil/AutoClipPlaneHandler>

#include <osgEarthUtil/Controls>
#include <osgEarthUtil/Sky>

#include <osgEarth/GLUtils>
#include <QCoreApplication>


#include "LoadLocalMBTiles.h"

#include "QtOsgWidget.h"
#include "CacheTargetAreaMBTiles.h"
#include "CommDef.h"
//#include "../components/configmanager.h"
#include "MapModelNode.h"
#include "graphicelements/PolygonCube.h"
#include "graphicelements/PolygonCubeEx.h"
#include "graphicelements/PolygonCubeEx2.h"
#include "graphicelements/PolygonCubeEx3.h"


#include "graphicelements/PointExCube.h"
#include "graphicelements/PointExCube2.h"
#include "graphicelements/Cone.h"
#include "graphicelements/Cylinder.h"

#include "graphicelements/Pyramid.h"
#include "graphicelements/PyramidEx.h"
#include "graphicelements/Sphere.h"
#include "graphicelements/TrackingPath.h"
#include "graphicelements/TrackingPathCube.h"
#include "graphicelements/TrackingPathEx.h"
#include "ShpLoader.h"

#include <osgEarth/TerrainEngineNode>
#include <osgEarth/SpatialReference>
#include <osgEarthUtil/VerticalScale>
#include <random>
#include <osg/State>
MapSceneData::MapSceneData(E_SCENEDATA_TYPE _scenedata_type, OSGHandler* _pOSGHandler, QtOSGWidget* pQtOSGWidget)
    :SceneData(_scenedata_type, _pOSGHandler, pQtOSGWidget),
    _localImageLayer(nullptr),
    _localElevationLayer(nullptr),
    _cacheTargetAreaMBTilesWorkerThreadImage(nullptr),
    _cacheTargetAreaMBTilesWorkerThreadElevation(nullptr)
{
    osg::setNotifyLevel(osg::NotifySeverity::ALWAYS);
    m_center.lng = 104.058;
    m_center.lat = 30.66;
    qRegisterMetaType<QVector<osg::Vec2d>>("QVector<osg::Vec2d>");
    qRegisterMetaType<E_MODEL_TYPE>("E_MODEL_TYPE");
    qRegisterMetaType<osg::Vec3d>("osg::Vec3d");
    qRegisterMetaType<osgEarth::Bounds>("osgEarth::Bounds");
    qRegisterMetaType<osgEarth::TileKey>("osgEarth::TileKey");
    qRegisterMetaType<CacheTargetAreaMBTilesOption>("CacheTargetAreaMBTilesOption");
}

MapSceneData::~MapSceneData()
{

}

void MapSceneData::initDiplayNode()
{
    initMapNode();
}

void MapSceneData::updateOpreateNodeInfo(osg::ref_ptr<osg::Node> node, int mode, const osg::Matrix& matrixResultComplate)
{

}

void MapSceneData::updateViewPoint(const double &lon, const double &lat, const double &z, const double &heading, const double &pitch, const double &range)
{
    osgEarth::Viewpoint viewpoint("ChengDu", lon, lat, z, heading, pitch, range);
    _em->setViewpoint(viewpoint);
}

osgEarth::Viewpoint MapSceneData::getViewpoint()
{
    return _em->getViewpoint();
}

//#define USING_DB

void MapSceneData::initMapNode()
{

    m_root_entity = new osg::Switch;
    osg::StateSet* rootStateSet = new osg::StateSet;
    m_root_entity->setStateSet(rootStateSet);
    m_root_entity->setName(MAP_ENTITY_ROOTNODE_NAME);
    m_root_entity->setDataVariance(osg::Object::DYNAMIC);
    
    this->getNodeRoot()->addChild(m_root_entity);

#ifdef USING_DB
    QString path = QCoreApplication::applicationDirPath() + QString::fromStdString("/res/osgearth/earth/world.earth");
#else

//    QString path = QCoreApplication::applicationDirPath() + QString::fromStdString("/res/osgearth/earth/world_light.earth");
    QString path = QCoreApplication::applicationDirPath() + QString::fromStdString("/res/osgearth/earth/world_nolight.earth");
#endif

    osg::ref_ptr<osg::Node> earthFileNode = osgDB::readNodeFile(path.toStdString());
    if (earthFileNode)
    {
        _mapNode = osgEarth::MapNode::findMapNode(earthFileNode);
        if (!_mapNode.valid())
            return;
        _map = _mapNode->getMap();
        ///////////////////////////////////////////////////////////////////////
#if 0
        osg::ref_ptr<osgEarth::Util::VerticalScale>  scale = new osgEarth::Util::VerticalScale();
        scale->setScale(1.0);
        // 获取地形引擎节点 设置地形高程的放大系数，比如我们要增大高程一倍
        _mapNode->getTerrainEngine()->addEffect(scale);
#endif
        ///////////////////////////////////////////////////////////////////////

        _srs = const_cast<osgEarth::SpatialReference*>(_map->getSRS());
#ifdef USING_DB
        //本地影像高程数据
        initLocalTerrainLayerDataSource();
        //整个从.earth读取的节点添加到根节点，里面可能包含天空
        m_pOSGHandler->m_pSenceData->addNode(earthFileNode);
#endif

        //解决Lines or Annotations (FeatureNode, etc.) 不被渲染的问题
        osgEarth::GLUtils::setGlobalDefaults(m_pOSGHandler->m_pViewer->getCamera()->getOrCreateStateSet());
        // 近地面自动裁剪，这样可使地面的模型不被裁剪
        //m_pOSGHandler->m_pViewer->getCamera()->getOrCreateStateSet()->setMode(GL_LIGHTING, osg::StateAttribute::OFF | osg::StateAttribute::OVERRIDE);
        m_pOSGHandler->m_pViewer->getCamera()->addCullCallback(new osgEarth::Util::AutoClipPlaneCullCallback(_mapNode));
        m_pOSGHandler->m_pViewer->getCamera()->setCullingMode(m_pOSGHandler->m_pViewer->getCamera()->getCullingMode() & ~osg::CullSettings::SMALL_FEATURE_CULLING);
        _em = new osgEarth::Util::EarthManipulator();
//        m_pOSGHandler->m_pViewer->setCameraManipulator(_em);
        osgEarth::Viewpoint viewpoint("ChengDu", m_center.lng, m_center.lat, 2, 0, -60.0, 1e6);
        _em->setHomeViewpoint(viewpoint);
        //_em->getSettings()->setArcViewpointTransitions(true);
        osgEarth::Util::EarthManipulator::Settings* _settings = _em->getSettings();
        //打开throw动作
        _settings->setThrowingEnabled(true);
        //鼠标左键+Ctrl控制旋转
        _settings->bindMouse(osgEarth::Util::EarthManipulator::ACTION_ROTATE, osgGA::GUIEventAdapter::LEFT_MOUSE_BUTTON, osgGA::GUIEventAdapter::MODKEY_CTRL);
        //修改默认的滚轮缩放控制
        _settings->bindScroll(osgEarth::Util::EarthManipulator::ACTION_ZOOM_IN, osgGA::GUIEventAdapter::SCROLL_DOWN);
        _settings->bindScroll(osgEarth::Util::EarthManipulator::ACTION_ZOOM_OUT, osgGA::GUIEventAdapter::SCROLL_UP);
        _em->applySettings(_settings);
        m_pOSGHandler->m_pViewer->setCameraManipulator(_em);
    }
    osgEarth::Util::Ephemeris* ephemeris		= new osgEarth::Util::Ephemeris;
    osgEarth::Util::SkyOptions sp;
    sp.ambient() = 0.3;
    osgEarth::Util::SkyNode* skyNode = osgEarth::Util::SkyNode::create(sp, _mapNode);
    skyNode->setDateTime(osgEarth::DateTime(2021, 12, 15, 12 - 8));
    skyNode->setEphemeris(ephemeris);
    skyNode->setLighting(true);
    skyNode->attach(m_pOSGHandler->m_pViewer);
    skyNode->addChild(_mapNode);
    this->getNodeRoot()->addChild(skyNode);
}


#include <osgEarth/Bounds>
#include <osgEarth/TerrainEngineNode>
#include <osgEarth/Registry>
#include <osgEarthDrivers/gdal/GDALOptions>
#include "CacheTargetAreaMBTiles.h"
#include <osgEarth/ElevationLayer>

#include <osgEarthDrivers/xyz/XYZOptions>
#include "settingsconfig.h"
void MapSceneData::initLocalTerrainLayerDataSource()
{
    //if (_homeLLAList.empty())
    //{
    //	_homeLLAList.push_back(osg::Vec3(DefaultHomeLon, DefaultHomeLat, 0));
    //}

    osgEarth::Drivers::XYZOptions tileOptions;
    //tileOptions.url() = SettingsConfig::getInstance().lavic_desktop_cfg().m_map_web_url.toStdString();

    tileOptions.url() = OTHER_IMG_URL;
    tileOptions.profile()->namedProfile() = ("spherical-mercator");
    osgEarth::ImageLayerOptions imageLayeroptions = osgEarth::ImageLayerOptions("map", tileOptions);

#if 1
    _cacheTargetAreaMBTilesWorkerThreadImage = new CacheTargetAreaMBTilesWorkerThread(true);
    connect(_cacheTargetAreaMBTilesWorkerThreadImage, &CacheTargetAreaMBTilesWorkerThread::signalToDoneTile, this, &MapSceneData::signalToAppSlot);

    _localImageLayer = new LoadLocalMBTilesImage(imageLayeroptions);
    _localImageLayer->setRequstCallback(std::bind(&MapSceneData::tiles_request_func_callback, this, std::placeholders::_1, std::placeholders::_2));
    _map->addLayer(_localImageLayer);
    //cacheTargetAreaMBTilesImage();
#else
    osg::ref_ptr<osgEarth::ImageLayer> layer = new osgEarth::ImageLayer(imageLayeroptions);
    _map->addLayer(layer);
#endif

    //	QString path = QCoreApplication::applicationDirPath() + QString::fromStdString("/res/osgearth/earth/Elevation");
    QString path = SettingsConfig::getInstance().lavic_desktop_cfg().m_map_elevation_dir;
    osgEarth::Drivers::GDALOptions demlayerOpt; //使用还是GDALOptions
    //    demlayerOpt.profile() = osgEarth::ProfileOptions("global-geodetic");
    demlayerOpt.url() = osgEarth::URI(path.toStdString());//高程数据路径
    //	demlayerOpt.maxDataLevelOverride() = 15;
    osgEarth::ElevationLayerOptions elevationoptions = osgEarth::ElevationLayerOptions("worlddem", demlayerOpt);//初始数据层

#if 1
    _cacheTargetAreaMBTilesWorkerThreadElevation = new CacheTargetAreaMBTilesWorkerThread(false);
    connect(_cacheTargetAreaMBTilesWorkerThreadElevation, &CacheTargetAreaMBTilesWorkerThread::signalToDoneTile, this, &MapSceneData::signalToAppSlot);

    _localElevationLayer = new LoadLocalMBTilesElevation(elevationoptions);
    _localElevationLayer->setRequstCallback(std::bind(&MapSceneData::tiles_request_func_callback, this, std::placeholders::_1, std::placeholders::_2));

    _map->addLayer(_localElevationLayer);
    //cacheTargetAreaMBTilesElevation();
#else
    osg::ref_ptr<osgEarth::ElevationLayer> demLayer = new osgEarth::ElevationLayer(elevationoptions);//初始数据层
    _map->addLayer(demLayer);
#endif

}

void MapSceneData::cacheTargetAreaMBTilesImage()
{
    static CacheTargetAreaMBTilesOption optImage;
    optImage.centerLon = m_center.lng;
    optImage.centerLat = m_center.lat;
    optImage.size = 90;//第一层范围宽一些
    optImage.level = 0;
    //缓存指定位置附近影像
    _cacheTargetAreaMBTilesWorkerThreadImage->requestTileKeyOpt(optImage);
    connect(_cacheTargetAreaMBTilesWorkerThreadImage, &CacheTargetAreaMBTilesWorkerThread::signalToApp, this, [&](int newTileCount, osgEarth::Bounds bound)
            {
                //_debugInfo->setText(osgEarth::toString(centerLon)+","+osgEarth::toString(centerLat));
                //窗口已经是3D并且有瓦片更新到数据库
                if (m_pQtOSGWidget->isHidden() == false && newTileCount > 0)
                {
                    QMutexLocker lock(m_pQtOSGWidget->getRendererMutex());
                    //清空blacklist
                    //auto ts = _imgLayer->getTileSource();
                    //if (ts)
                    //{
                    //    ts->getBlacklist()->clear();
                    //}
                    osgEarth::Registry::instance()->clearBlacklist();

                    //重新加载地形数据，会引起一下闪烁
                    //_mapNode->getTerrainEngine()->dirtyTerrain();

                    //重新请求瓦片，以便加载新缓存的瓦片数据
                    //osgEarth::GeoExtent extent(_map->getSRS(), osgEarth::Bounds(103.52, 29.23, 103.72, 29.43));
                    //osgEarth::GeoExtent extent(_map->getSRS(), osgEarth::Bounds(-180, -90, 180, 90));
                    osgEarth::GeoExtent extent(_map->getSRS(), bound);
                    _mapNode->getTerrainEngine()->invalidateRegion(extent, optImage.level, optImage.level);
                }
                //std::cout << "======================ImageLayer:"<<optImage.level<<" newTileCount:" << newTileCount << std::endl;

                //准备下一级影像缓存参数
                optImage.level++;
                double size = 90;
                if (optImage.level < 18)
                {
                    switch (optImage.level)
                    {
                    case 0:size = 70; break;
                    case 1:size = 60; break;
                    case 2:size = 50; break;
                    case 3:size = 40; break;
                    case 4:size = 20.48; break;
                    case 5:size = 10.24; break;
                    case 6:size = 5.12; break;
                    case 7:size = 2.56; break;
                    case 8:size = 1.28; break;
                    case 9:size = 0.64; break;
                    case 10:size = 0.32; break;
                    case 11:size = 0.16; break;
                    case 12:size = 0.08; break;
                    case 13:size = 0.04; break;
                    case 14:size = 0.02; break;
                    case 15:size = 0.01; break;
                    case 16:size = 0.01; break;
                    case 17:size = 0.01; break;
                    case 18:size = 0.01; break;
                    case 19:size = 0.01; break;
                    case 20:size = 0.01; break;
                    default:
                        size = 90;
                        break;
                    }
                    optImage.size = size;
                    //开始启动下一级影像缓存
                    _cacheTargetAreaMBTilesWorkerThreadImage->requestTileKeyOpt(optImage);
                }
                else//当前Home点附近的影像下载完成后，尝试下一个Home点
                {
                    //homeLLAIdx++;
                    cacheTargetAreaMBTilesImage();
                }
            });
}

void MapSceneData::initNode(const uint64_t &agentid,
                            const QString& name,
                            const int &itype,
                            const QString &modelpath,
                            const double &lon,
                            const double &lat,
                            const double &hgt,
                            const double &roll,
                            const double &pitch,
                            const double &yaw,
                            const float &modelsize,
                            const osg::Vec4d& lineColor, const osg::Vec4d &fillColor,
                            const float& lineWidth)
{
    auto _entitys_itor = m_entitys.find(agentid);
    if (_entitys_itor == m_entitys.end())
    {
        tagEntityInfo _tagEntityInfo;
        _tagEntityInfo.agentid = agentid;
        _tagEntityInfo.itype = itype;
        _tagEntityInfo._modelpath = modelpath;
        _tagEntityInfo.lla = osg::Vec3(lon, lat, hgt);
        _tagEntityInfo.hpr = osg::Vec3(roll, pitch, yaw);
        switch (_tagEntityInfo.itype)
        {
        case 0:
        case 1:
        {
            MapModelNode * _MapModelNode = new MapModelNode(agentid,name, _mapNode.get(), itype , modelpath, _tagEntityInfo.lla,modelsize,lineColor,lineWidth);
            _MapModelNode->updateCardInfo(QString::number(agentid));

            _MapModelNode->setVisible(MapModelNode::E_ATTRIBUTE_ALL, true);
            if((itype == 0 && !modelpath.isEmpty()))
            {
                _MapModelNode->updatePosAtt(_tagEntityInfo.lla,  _tagEntityInfo.hpr);
            }
            else
            {
                _MapModelNode->setVisible(MapModelNode::E_ATTRIBUTE_MODEL | MapModelNode::E_ATTRIBUTE_TAIL, false);
            }
            _tagEntityInfo.m_MapModelNode = _MapModelNode;
        }
        break;
        case 2:
            {
                PolygonCube *_pPolygonCube = new PolygonCube(_mapNode.get());
                osgEarth::Symbology::Color _cl(fillColor);
                _pPolygonCube->SetFillColor(_cl);
                _pPolygonCube->SetLineWidth(lineWidth);
//                _pPolygonCube->SetClampModel(osgEarth::Symbology::AltitudeSymbol::CLAMP_TO_TERRAIN);
//                _pPolygonCube->SetClampModel(osgEarth::Symbology::AltitudeSymbol::CLAMP_RELATIVE_TO_TERRAIN);
                _pPolygonCube->SetClampModel(osgEarth::Symbology::AltitudeSymbol::CLAMP_ABSOLUTE);
//                _pPolygonCube->SetClampModel(osgEarth::Symbology::AltitudeSymbol::CLAMP_NONE);
                osgEarth::Symbology::Color _cl2(lineColor);
                _pPolygonCube->SetLineColor(_cl2);
                _tagEntityInfo.m_MapModelNode = _pPolygonCube;
            }
        break;
        case 3:
        {
            PolygonCubeEx *_pPolygonCubeEx = new PolygonCubeEx(_mapNode.get(),lineColor,lineWidth);

            _tagEntityInfo.m_MapModelNode = _pPolygonCubeEx;
        }
        break;
        case 4:
        {
            osgEarth::Symbology::Color boundary_cl2(lineColor);
            osgEarth::Symbology::Color fill_cl(fillColor);
            ShpLoader *_pShpLoader = new ShpLoader(_mapNode.get(), modelpath, fill_cl, boundary_cl2, lineWidth);
            _pShpLoader->SetHeight(2000);
            _pShpLoader->SetFillColor(fill_cl);
            _pShpLoader->SetLineWidth(lineWidth);
            _pShpLoader->SetClampModel(osgEarth::Symbology::AltitudeSymbol::CLAMP_TO_TERRAIN);

            _pShpLoader->SetLineColor(boundary_cl2);

            _pShpLoader->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
            _pShpLoader->getOrCreateStateSet()->setRenderBinDetails(102, "RenderBin"); // 设置渲染二进制的详细信息

            _tagEntityInfo.m_MapModelNode = _pShpLoader;
        }
        break;

        case 5:
        {
            PolygonCubeEx2 *_pPolygonCubeEx = new PolygonCubeEx2(_mapNode.get(),lineColor,lineWidth);

            _tagEntityInfo.m_MapModelNode = _pPolygonCubeEx;
        }
        break;
        case 6:
        {
            PolygonCubeEx3 *_pPolygonCubeEx = new PolygonCubeEx3(_mapNode.get(),lineColor,lineWidth);

            _tagEntityInfo.m_MapModelNode = _pPolygonCubeEx;
        }
        break;

        case 7:
        {
            Cone *_pPolygonCube = new Cone(_mapNode.get());
            osgEarth::Symbology::Color _cl(lineColor);
            _pPolygonCube->SetCenter(_tagEntityInfo.lla);
            _pPolygonCube->SetFillColor(_cl);
            _pPolygonCube->SetHeight(modelsize);
            _pPolygonCube->SetRadius(modelsize);
            _tagEntityInfo.m_MapModelNode = _pPolygonCube;
        }
        break;

        case 8:
        {
            Sphere *_pPolygonCube = new Sphere(_mapNode.get());
            osgEarth::Symbology::Color _cl(lineColor);
            _pPolygonCube->SetCenter(_tagEntityInfo.lla);
            _pPolygonCube->SetFillColor(_cl);
            _pPolygonCube->SetRadius(modelsize);
            _tagEntityInfo.m_MapModelNode = _pPolygonCube;
        }
        break;
        case 9:
        {
            osgEarth::Symbology::Color _cl(lineColor);
            PyramidEx *_pPolygonCube = new PyramidEx(_mapNode.get());
//            Pyramid *_pPolygonCube = new Pyramid(_mapNode.get());
            _pPolygonCube->SetCenter(_tagEntityInfo.lla);
            _pPolygonCube->SetFillColor(_cl);
            _pPolygonCube->SetRectangleSize(modelsize,modelsize);
            _pPolygonCube->SetHeight(modelsize);
            _tagEntityInfo.m_MapModelNode = _pPolygonCube;
        }
        break;

        case 10:
        {
            PointExCube2 *_pPolygonCube = new PointExCube2(_mapNode.get(),lineColor,lineWidth);
            _pPolygonCube->SetRadius(modelsize);
            _pPolygonCube->Append(_tagEntityInfo.lla);
            _pPolygonCube->Rebuild();
            _tagEntityInfo.m_MapModelNode = _pPolygonCube;
        }
        break;

        case 13:
        {
            PointExCube *_pPolygonCube = new PointExCube(_mapNode.get(),lineColor,lineWidth);
            _pPolygonCube->SetRadius(modelsize);
            _pPolygonCube->Append(_tagEntityInfo.lla);
            _pPolygonCube->Rebuild();
            _tagEntityInfo.m_MapModelNode = _pPolygonCube;
        }
        break;
        case 11:
        {
            TrackingPath *_pPolygonCube = new TrackingPath(_mapNode.get(),lineColor,lineWidth);
            _tagEntityInfo.m_MapModelNode = _pPolygonCube;
        }
        break;
        case 12:
        {
            TrackingPathEx *_pPolygonCube = new TrackingPathEx(_mapNode.get(),lineColor,lineWidth);
            _tagEntityInfo.m_MapModelNode = _pPolygonCube;
        }
        break;
        case 14:
        {
            TrackingPathCube *_pPolygonCube = new TrackingPathCube(GL_POINTS,_mapNode.get(),lineColor,lineWidth);
            _pPolygonCube->SetRadius(modelsize);
            _tagEntityInfo.m_MapModelNode = _pPolygonCube;
        }
        break;
        case 15:
        {
            TrackingPathCube *_pPolygonCube = new TrackingPathCube(GL_LINES,_mapNode.get(),lineColor,lineWidth);
            _pPolygonCube->SetRadius(modelsize);
            _tagEntityInfo.m_MapModelNode = _pPolygonCube;
        }
        break;
        default:
            break;
        }

        m_entitys.insert(std::make_pair(agentid, std::move(_tagEntityInfo)));
        m_root_entity->addChild(m_entitys.at(agentid).m_MapModelNode);
    }
}

void MapSceneData::updateLineColor(const uint64_t &agentid, const osg::Vec4d &lineColor)
{

    auto _entitys_itor = m_entitys.find(agentid);
    if (_entitys_itor != m_entitys.end())
    {
        switch (_entitys_itor->second.itype)
        {
        case 0:
        case 1:
        {
            MapModelNode * _MapModelNode = dynamic_cast<MapModelNode *>(_entitys_itor->second.m_MapModelNode.get());
            if(_MapModelNode)
            {
                _MapModelNode->updateLineColor(lineColor);
            }
        }
        break;
        case 2:
        {
            PolygonCube * _pPolygonCube = dynamic_cast<PolygonCube *>(_entitys_itor->second.m_MapModelNode.get());
            if(_pPolygonCube)
            {

                osgEarth::Symbology::Color _cl2(lineColor);
                _pPolygonCube->SetLineColor(_cl2);
            }
        }
        break;
        case 3:
        {
            PolygonCubeEx * _PolygonCube = dynamic_cast<PolygonCubeEx *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->updateLineColor(lineColor);
            }
        }
        break;

        case 5:
        {
            PolygonCubeEx2 * _PolygonCube = dynamic_cast<PolygonCubeEx2 *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->updateLineColor(lineColor);
            }
        }
        break;
        case 6:
        {
            PolygonCubeEx3 * _PolygonCube = dynamic_cast<PolygonCubeEx3 *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->updateLineColor(lineColor);
            }
        }
        break;
        case 7:
        {
            Cone * _PolygonCube = dynamic_cast<Cone *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                osgEarth::Symbology::Color _cl2(lineColor);
                _PolygonCube->SetLineColor(_cl2);
            }
        }
        break;
        case 8:
        {
            Sphere * _PolygonCube = dynamic_cast<Sphere *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                osgEarth::Symbology::Color _cl2(lineColor);
                _PolygonCube->SetLineColor(_cl2);
            }
        }
        break;
        case 9:
        {
            PyramidEx * _PolygonCube = dynamic_cast<PyramidEx *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                osgEarth::Symbology::Color _cl2(lineColor);
                _PolygonCube->SetLineColor(_cl2);
            }
        }
        break;
        case 10:
        {
            PointExCube2 * _PolygonCube = dynamic_cast<PointExCube2 *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->updateLineColor(lineColor);
            }
        }
        break;
        case 13:
        {
            PointExCube * _PolygonCube = dynamic_cast<PointExCube *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->updateLineColor(lineColor);
            }
        }
        break;
        case 11:
        {
            TrackingPath * _PolygonCube = dynamic_cast<TrackingPath *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->updateLineColor(lineColor);
            }
        }
        break;
        case 12:
        {
            TrackingPathEx * _PolygonCube = dynamic_cast<TrackingPathEx *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->updateLineColor(lineColor);
            }
        }
        break;
        case 14:
        case 15:
        {
            TrackingPathCube * _PolygonCube = dynamic_cast<TrackingPathCube *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->updateLineColor(lineColor);
            }
        }
        break;
        default:
            break;
        }
    }
}

void MapSceneData::updateLineWidth(const uint64_t &agentid, const float &lineWidth)
{
    auto _entitys_itor = m_entitys.find(agentid);
    if (_entitys_itor != m_entitys.end())
    {
        switch (_entitys_itor->second.itype)
        {
        case 0:
        case 1:
        {
            MapModelNode * _MapModelNode = dynamic_cast<MapModelNode *>(_entitys_itor->second.m_MapModelNode.get());
            if(_MapModelNode)
            {
                _MapModelNode->updateLineWidth(lineWidth);
            }
        }
        break;
        case 2:
        {
            PolygonCube * _pPolygonCube = dynamic_cast<PolygonCube *>(_entitys_itor->second.m_MapModelNode.get());
            if(_pPolygonCube)
            {
                _pPolygonCube->SetLineWidth(lineWidth);
            }
        }
        break;
        case 3:
        {
            PolygonCubeEx * _PolygonCube = dynamic_cast<PolygonCubeEx *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->updateLineWidth(lineWidth);
            }
        }
        break;

        case 5:
        {
            PolygonCubeEx2 * _PolygonCube = dynamic_cast<PolygonCubeEx2 *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->updateLineWidth(lineWidth);
            }
        }
        break;
        case 6:
        {
            PolygonCubeEx3 * _PolygonCube = dynamic_cast<PolygonCubeEx3 *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->updateLineWidth(lineWidth);
            }
        }
        break;
        case 7:
        {
            Cone * _PolygonCube = dynamic_cast<Cone *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->updateLineWidth(lineWidth);
            }
        }
        break;
        case 8:
        {
            Sphere * _PolygonCube = dynamic_cast<Sphere *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->updateLineWidth(lineWidth);
            }
        }
        break;
        case 9:
        {
            PyramidEx * _PolygonCube = dynamic_cast<PyramidEx *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->updateLineWidth(lineWidth);
            }
        }
        break;
        case 10:
        {
            PointExCube2 * _PolygonCube = dynamic_cast<PointExCube2 *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->updateLineWidth(lineWidth);
            }
        }
        break;
        case 13:
        {
            PointExCube * _PolygonCube = dynamic_cast<PointExCube *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->updateLineWidth(lineWidth);
            }
        }
        break;
        case 11:
        {
            TrackingPath * _PolygonCube = dynamic_cast<TrackingPath *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->updateLineWidth(lineWidth);
            }
        }
        break;
        case 12:
        {
            TrackingPathEx * _PolygonCube = dynamic_cast<TrackingPathEx *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->updateLineWidth(lineWidth);
            }
        }
        break;
        case 14:
        case 15:
        {
            TrackingPathCube * _PolygonCube = dynamic_cast<TrackingPathCube *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->updateLineWidth(lineWidth);
            }
        }
        break;
        default:
            break;
        }
    }
}

void MapSceneData::updateEntityPos(const UINT64& agentid,
                                   const double &lon,
                                   const double &lat,
                                   const double &hgt,
                                   const double &roll,
                                   const double &pitch,
                                   const double &yaw)
{
    auto _entitys_itor = m_entitys.find(agentid);
    if (_entitys_itor != m_entitys.end())
    {
        switch (_entitys_itor->second.itype)
        {
        case 0:
        case 1:
        {
            MapModelNode * _MapModelNode = dynamic_cast<MapModelNode *>(_entitys_itor->second.m_MapModelNode.get());
            if(_MapModelNode)
            {
                _MapModelNode->updatePosAtt(osg::Vec3d(lon, lat, hgt), osg::Vec3d(roll, pitch, yaw));
            }
        }
        break;

        case 7:
        {
            Cone * _PolygonCube = dynamic_cast<Cone *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                osg::Vec3d vPt(lon,lat,hgt);
                _PolygonCube->SetCenter(vPt);
            }
        }
        break;
        case 8:
        {
            Sphere * _PolygonCube = dynamic_cast<Sphere *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                osg::Vec3d vPt(lon,lat,hgt);
                _PolygonCube->SetCenter(vPt);
            }
        }
        break;
        case 9:
        {
            PyramidEx * _PolygonCube = dynamic_cast<PyramidEx *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                osg::Vec3d vPt(lon,lat,hgt);
                _PolygonCube->SetCenter(vPt);
            }
        }
        break;
        case 10:
        {
            PointExCube2 * _PolygonCube = dynamic_cast<PointExCube2 *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                osg::Vec3d vPt(lon,lat,hgt);
                _PolygonCube->Append(vPt);
            }
        }
        break;

        case 13:
        {
            PointExCube * _PolygonCube = dynamic_cast<PointExCube *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                osg::Vec3d vPt(lon,lat,hgt);
                _PolygonCube->Append(vPt);
            }
        }
        break;
        case 11:
        {
            TrackingPath * _MapModelNode = dynamic_cast<TrackingPath *>(_entitys_itor->second.m_MapModelNode.get());
            if(_MapModelNode)
            {
                _MapModelNode->addPoint(osg::Vec3d(lon, lat, hgt));
            }
        }
        break;
        case 12:
        {
            TrackingPathEx * _MapModelNode = dynamic_cast<TrackingPathEx *>(_entitys_itor->second.m_MapModelNode.get());
            if(_MapModelNode)
            {
                _MapModelNode->addPoint(osg::Vec3d(lon, lat, hgt));
            }
        }
        break;
        case 14:
        case 15:
        {
            TrackingPathCube * _MapModelNode = dynamic_cast<TrackingPathCube *>(_entitys_itor->second.m_MapModelNode.get());
            if(_MapModelNode)
            {
                _MapModelNode->addPoint(osg::Vec3d(lon, lat, hgt));
            }
        }
        break;
        default:
            break;
        }
    }
}

void MapSceneData::updatePosList(const UINT64& agentid, const std::vector<osg::Vec3d> &llas, const std::vector<double> &llaList_down, const std::vector<std::tuple<osg::Vec4, osg::Vec4> > &cls)
{
    auto _entitys_itor = m_entitys.find(agentid);
    if (_entitys_itor != m_entitys.end())
    {
        switch (_entitys_itor->second.itype)
        {
        case 0:
        case 1:
        {
            MapModelNode * _MapModelNode = dynamic_cast<MapModelNode *>(_entitys_itor->second.m_MapModelNode.get());
            if(_MapModelNode)
            {
                _MapModelNode->updatePosList(llas,llaList_down,cls);
            }
        }
        break;
        case 2:
        {
            PolygonCube * _pPolygonCube = dynamic_cast<PolygonCube *>(_entitys_itor->second.m_MapModelNode.get());
            if(_pPolygonCube)
            {
                if(llaList_down.size() >= 1)
                {
                    _pPolygonCube->SetHeight(llaList_down.at(0));
                }

                if(cls.size() >= 1)
                {
                    osgEarth::Symbology::Color _cl1(std::get<0>(cls.at(0)));
                    _pPolygonCube->SetFillColor(_cl1);

                    osgEarth::Symbology::Color _cl2(std::get<1>(cls.at(0)));
                    _pPolygonCube->SetLineColor(_cl2);
                }
                _pPolygonCube->SetData(llas);
                _pPolygonCube->Rebuild();
            }
        }
        break;
        case 3:
        {
            PolygonCubeEx * _PolygonCube = dynamic_cast<PolygonCubeEx *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->addPoints(llas,llaList_down,cls);
            }
        }
        break;

        case 5:
        {
            PolygonCubeEx2 * _PolygonCube = dynamic_cast<PolygonCubeEx2 *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->addPoints(llas,llaList_down,cls);
            }
        }
        break;
        case 6:
        {
            PolygonCubeEx3 * _PolygonCube = dynamic_cast<PolygonCubeEx3 *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->addPoints(llas,llaList_down,cls);
            }
        }
        break;
        case 7:
        {
            Cone * _PolygonCube = dynamic_cast<Cone *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                if(llas.size() >= 1)
                {
                    _PolygonCube->SetCenter(llas.at(0));
                }

                if(llaList_down.size() >= 2)
                {
                    _PolygonCube->SetHeight(llaList_down.at(0));
                    _PolygonCube->SetRadius(llaList_down.at(1));
                }

                if(cls.size() >= 1)
                {
                    osgEarth::Symbology::Color _cl1(std::get<0>(cls.at(0)));
                    _PolygonCube->SetFillColor(_cl1);

                    osgEarth::Symbology::Color _cl2(std::get<1>(cls.at(0)));
                    _PolygonCube->SetLineColor(_cl2);
                }
            }
        }
        break;

        case 8:
        {
            Sphere * _PolygonCube = dynamic_cast<Sphere *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                if(llas.size() >= 1)
                {
                    _PolygonCube->SetCenter(llas.at(0));
                }

                if(llaList_down.size() >= 1)
                {
                    _PolygonCube->SetRadius(llaList_down.at(0));
                }

                if(cls.size() >= 1)
                {
                    osgEarth::Symbology::Color _cl1(std::get<0>(cls.at(0)));
                    _PolygonCube->SetFillColor(_cl1);

                    osgEarth::Symbology::Color _cl2(std::get<1>(cls.at(0)));
                    _PolygonCube->SetLineColor(_cl2);
                }
            }
        }
        break;
        case 9:
        {
            PyramidEx * _PolygonCube = dynamic_cast<PyramidEx *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                if(llas.size() >= 1)
                {
                    _PolygonCube->SetCenter(llas.at(0));
                }

                if(llaList_down.size() >= 3)
                {
                    _PolygonCube->SetRectangleSize(llaList_down.at(0),llaList_down.at(1));
                    _PolygonCube->SetHeight(llaList_down.at(2));
                }

                if(cls.size() >= 1)
                {
                    osgEarth::Symbology::Color _cl1(std::get<0>(cls.at(0)));
                    _PolygonCube->SetFillColor(_cl1);

                    osgEarth::Symbology::Color _cl2(std::get<1>(cls.at(0)));
                    _PolygonCube->SetLineColor(_cl2);
                }
            }
        }
        break;

        case 10:
        {
            PointExCube2 * _PolygonCube = dynamic_cast<PointExCube2 *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->appendDatas(llas);

                if(llaList_down.size() > 0)
                {
                    _PolygonCube->SetRadius(llaList_down.at(0));
                }

                if(llaList_down.size() > 1)
                {
                    _PolygonCube->updateLineWidth(llaList_down.at(1));
                }

                if(llaList_down.size() > 2)
                {
                    _PolygonCube->SetRadius_x(llaList_down.at(2));
                }

                if(llaList_down.size() > 3)
                {
                    _PolygonCube->SetRadius_y(llaList_down.at(3));
                }

                if(llaList_down.size() > 4)
                {
                    _PolygonCube->SetRadius_z(llaList_down.at(4));
                }

                if(cls.size() > 0)
                {
                    _PolygonCube->updateLineColor(std::get<0>(cls.at(0)));
                }

                if(cls.size() > 1)
                {
                    _PolygonCube->updateLineColors(cls);
                }
                _PolygonCube->Rebuild();
            }
        }
        break;

        case 13:
        {
            PointExCube * _PolygonCube = dynamic_cast<PointExCube *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->appendDatas(llas);

                if(llaList_down.size() > 0)
                {
                    _PolygonCube->SetRadius(llaList_down.at(0));
                }

                if(llaList_down.size() > 1)
                {
                    _PolygonCube->updateLineWidth(llaList_down.at(1));
                }

//                if(llaList_down.size() > 2)
//                {
//                    _PolygonCube->SetRadius_x(llaList_down.at(2));
//                }

//                if(llaList_down.size() > 3)
//                {
//                    _PolygonCube->SetRadius_y(llaList_down.at(3));
//                }

//                if(llaList_down.size() > 4)
//                {
//                    _PolygonCube->SetRadius_z(llaList_down.at(4));
//                }

                if(cls.size() > 0)
                {
                    _PolygonCube->updateLineColor(std::get<0>(cls.at(0)));
                }

//                if(cls.size() > 1)
//                {
//                    _PolygonCube->updateLineColors(cls);
//                }
                _PolygonCube->Rebuild();
            }
        }
        break;

        case 11:
        {
            TrackingPath * _MapModelNode = dynamic_cast<TrackingPath *>(_entitys_itor->second.m_MapModelNode.get());
            if(_MapModelNode)
            {
                _MapModelNode->addPoints(llas,llaList_down,cls);
            }
        }
        break;
        case 12:
        {
            TrackingPathEx * _MapModelNode = dynamic_cast<TrackingPathEx *>(_entitys_itor->second.m_MapModelNode.get());
            if(_MapModelNode)
            {
                _MapModelNode->addPoints(llas,llaList_down,cls);
            }
        }
        break;
        case 14:
        case 15:
        {
            TrackingPathCube * _MapModelNode = dynamic_cast<TrackingPathCube *>(_entitys_itor->second.m_MapModelNode.get());
            if(_MapModelNode)
            {
                _MapModelNode->addPoints(llas,llaList_down,cls);
                if(llaList_down.size() > 0)
                {
                    _MapModelNode->SetRadius(llaList_down.at(0));
                }
            }
        }
        break;
        default:
            break;
        }
    }
}

void MapSceneData::clearEntityTracking(const uint64_t &agentid)
{
    auto _entitys_itor = m_entitys.find(agentid);
    if (_entitys_itor != m_entitys.end())
    {
        m_root_entity->removeChild(_entitys_itor->second.m_MapModelNode);
        m_entitys.erase(_entitys_itor);
    }
}

void MapSceneData::clearAll()
{
    auto _entitys_itor = m_entitys.begin();
    while(_entitys_itor != m_entitys.end())
    {
        m_root_entity->removeChild(_entitys_itor->second.m_MapModelNode);
        _entitys_itor++;
    }
    m_entitys.clear();
}

void MapSceneData::visibleEntityTracking(const uint64_t &agentid,const uint64_t& evisiable_attr, bool bShow)
{
    auto _entitys_itor = m_entitys.find(agentid);
    if (_entitys_itor != m_entitys.end())
    {
        switch (_entitys_itor->second.itype)
        {
        case 0:
        case 1:
        {
            MapModelNode * _MapModelNode = dynamic_cast<MapModelNode *>(_entitys_itor->second.m_MapModelNode.get());
            if(_MapModelNode)
            {
                _MapModelNode->setVisible(evisiable_attr, bShow);
            }
        }
        break;
        case 2:
        {
            PolygonCube * _PolygonCube = dynamic_cast<PolygonCube *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->setVisible(bShow);
            }
        }
        break;
        case 3:
        {
            PolygonCubeEx * _PolygonCube = dynamic_cast<PolygonCubeEx *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->setVisible(bShow);
            }
        }
        break;
        case 4:
        {
            ShpLoader *_pShpLoader = dynamic_cast<ShpLoader *>(_entitys_itor->second.m_MapModelNode.get());
            if(_pShpLoader)
            {
                _pShpLoader->setVisible(bShow);
            }
        }
        break;
        case 5:
        {
            PolygonCubeEx2 * _PolygonCube = dynamic_cast<PolygonCubeEx2 *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->setVisible(bShow);
            }
        }
        break;
        case 6:
        {
            PolygonCubeEx3 * _PolygonCube = dynamic_cast<PolygonCubeEx3 *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->setVisible(bShow);
            }
        }
        break;
        case 7:
        {
            Cone * _PolygonCube = dynamic_cast<Cone *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->setVisible(bShow);
            }
        }
        break;
        case 8:
        {
            Sphere * _PolygonCube = dynamic_cast<Sphere *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->setVisible(bShow);
            }
        }
        break;
        case 9:
        {
            PyramidEx * _PolygonCube = dynamic_cast<PyramidEx *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->setVisible(bShow);
            }
        }
        break;

        case 10:
        {
            PointExCube2 * _PolygonCube = dynamic_cast<PointExCube2 *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->setVisible(bShow);
            }
        }
        break;

        case 13:
        {
            PointExCube * _PolygonCube = dynamic_cast<PointExCube *>(_entitys_itor->second.m_MapModelNode.get());
            if(_PolygonCube)
            {
                _PolygonCube->setVisible(bShow);
            }
        }
        break;


        case 11:
        {
            TrackingPath * _MapModelNode = dynamic_cast<TrackingPath *>(_entitys_itor->second.m_MapModelNode.get());
            if(_MapModelNode)
            {
                if(evisiable_attr & MapModelNode::E_ATTRIBUTE_TRACKING_LINE)
                {
                    _MapModelNode->setLineVisible(bShow);
                }
                if(evisiable_attr & MapModelNode::E_ATTRIBUTE_TRACKING_PLANE)
                {
                    _MapModelNode->setPlaneVisible(bShow);
                }
            }
        }
        break;
        case 12:
        {
            TrackingPathEx * _MapModelNode = dynamic_cast<TrackingPathEx *>(_entitys_itor->second.m_MapModelNode.get());
            if(_MapModelNode)
            {
                if(evisiable_attr & MapModelNode::E_ATTRIBUTE_TRACKING_LINE)
                {
                    _MapModelNode->setLineVisible(bShow);
                }
                if(evisiable_attr & MapModelNode::E_ATTRIBUTE_TRACKING_PLANE)
                {
                    _MapModelNode->setPlaneVisible(bShow);
                }
            }
        }
        break;
        case 14:
        case 15:
        {
            TrackingPathCube * _MapModelNode = dynamic_cast<TrackingPathCube *>(_entitys_itor->second.m_MapModelNode.get());
            if(_MapModelNode)
            {
                if(evisiable_attr & MapModelNode::E_ATTRIBUTE_TRACKING_LINE)
                {
                    _MapModelNode->setLineVisible(bShow);
                }
            }
        }
        break;
        default:
            break;
        }
    }
}

double MapSceneData::getPositionElevation(double lon, double lat)
{
#if 0
    //此方法当高精度高程数据未载入时，读取会不准确
    double elevation = std::numeric_limits<double>::max();
    _mapNode->getTerrain()->getHeight(_mapNode->getMapSRS(), lon, lat, &elevation);
#else
    //此方法读取会慢一些
    osgEarth::GeoPoint gp(_mapNode->getMapSRS(), lon, lat);
    osgEarth::ElevationQuery query(_mapNode->getMap());
    double query_resolution = 0.00000001;
    double out_resolution   = 0.0;
    double elevation = query.getElevation(gp,query_resolution,&out_resolution);
#endif
    return elevation;
}

void MapSceneData::cacheTargetAreaMBTilesElevation()
{
    static CacheTargetAreaMBTilesOption optElevation;
    optElevation.centerLon = m_center.lng;
    optElevation.centerLat = m_center.lat;
    optElevation.size = 10;//第一层范围宽一些
    optElevation.level = 0;
    //缓存指定位置高程
    _cacheTargetAreaMBTilesWorkerThreadElevation->requestTileKeyOpt(optElevation);
    connect(_cacheTargetAreaMBTilesWorkerThreadElevation, &CacheTargetAreaMBTilesWorkerThread::signalToApp, this, [&](int newTileCount, osgEarth::Bounds bound)
            {
                //窗口已经是3D并且有瓦片更新到数据库
                if (m_pQtOSGWidget->isHidden() == false && newTileCount > 0)
                {
                    QMutexLocker lock(m_pQtOSGWidget->getRendererMutex());
                    //清空blacklist
                    ///auto ts = _eleLayer->getTileSource();
                    //if (ts)
                    //{
                    //    ts->getBlacklist()->clear();
                    //}
                    osgEarth::Registry::instance()->clearBlacklist();

                    //重新加载地形数据，会引起一下闪烁
                    //_mapNode->getTerrainEngine()->dirtyTerrain();

                    //重新请求瓦片，以便加载新缓存的瓦片数据
                    //osgEarth::GeoExtent extent(_map->getSRS(), osgEarth::Bounds(103.52, 29.23, 103.72, 29.43));
                    //osgEarth::GeoExtent extent(_map->getSRS(), osgEarth::Bounds(-180, -90, 180, 90));
                    osgEarth::GeoExtent extent(_map->getSRS(), bound);
                    _mapNode->getTerrainEngine()->invalidateRegion(extent, optElevation.level, optElevation.level);
                }
                //std::cout << "===================ElevationLayer:"<<optElevation.level<<" newTileCount:" << newTileCount << std::endl;

                //准备下一级高程缓存参数
                optElevation.level++;
                float size = 0.01;
                if (optElevation.level < 12)
                {
                    /*switch (levelImage)
    {
    case 0:size = 0.06; break;
    case 1:size = 0.05; break;
    case 2:size = 0.04; break;
    case 3:size = 0.03; break;
    case 4:size = 0.03; break;
    case 5:size = 0.02; break;
    case 6:size = 0.02; break;
    case 7:size = 0.02; break;
    case 8:size = 0.01; break;
    case 9:size = 0.01; break;
    case 10:size = 0.01; break;
    case 11:size = 0.01; break;
    case 12:size = 0.01; break;
    case 13:size = 0.01; break;
    case 14:size = 0.01; break;
    case 15:size = 0.01; break;
    case 16:size = 0.01; break;
    default:
        size = 90;
        break;
    }*/
                    optElevation.size = size;
                    //开始启动下一级高程缓存
                    _cacheTargetAreaMBTilesWorkerThreadElevation->requestTileKeyOpt(optElevation);
                }
                else//当前Home点附近的高程下载(切片)完成后，尝试下一个Home点
                {
                    // homeLLAIdx++;
                    cacheTargetAreaMBTilesElevation();
                }

            });
}

void MapSceneData::tiles_request_func_callback(osgEarth::TileKey key, bool bImage)
{
    if (bImage)
    {
        if (_cacheTargetAreaMBTilesWorkerThreadImage)
        {
            _cacheTargetAreaMBTilesWorkerThreadImage->requestTileKey(key);
        }
    }
    else
    {
        if (_cacheTargetAreaMBTilesWorkerThreadElevation)
        {
            _cacheTargetAreaMBTilesWorkerThreadElevation->requestTileKey(key);
        }
    }
}

void MapSceneData::signalToAppSlot(int newTileCount, osgEarth::Bounds bound, osgEarth::TileKey key)
{
    //窗口已经是3D并且有瓦片更新到数据库
    if (m_pQtOSGWidget->isHidden() == false && newTileCount > 0)
    {
        QMutexLocker lock(m_pQtOSGWidget->getRendererMutex());
        //清空blacklist
        ///auto ts = _eleLayer->getTileSource();
        //if (ts)
        //{
        //    ts->getBlacklist()->clear();
        //}
        osgEarth::Registry::instance()->clearBlacklist();

        //重新加载地形数据，会引起一下闪烁
        //_mapNode->getTerrainEngine()->dirtyTerrain();

        //重新请求瓦片，以便加载新缓存的瓦片数据
        //osgEarth::GeoExtent extent(_map->getSRS(), osgEarth::Bounds(103.52, 29.23, 103.72, 29.43));
        //osgEarth::GeoExtent extent(_map->getSRS(), osgEarth::Bounds(-180, -90, 180, 90));
        osgEarth::GeoExtent extent(_map->getSRS(), bound);
        _mapNode->getTerrainEngine()->invalidateRegion(extent, key.getLevelOfDetail(), key.getLevelOfDetail());
    }
}

#if 0
void SenceData::loadModelFile(const QString& filePath)
{
    getTransRoot()->removeChildren(2, getTransRoot()->getNumChildren() - 2);
    emit resetNode();
    NodeInstance* pNodeInstance = new NodeInstance(filePath.toStdString(), getTransRoot()->getStateSet());

    addNode(pNodeInstance);
    QMap<QString, bool>& nodeswitch = pNodeInstance->getNodeSwitch();
    QMap<QString, bool>::iterator itor = nodeswitch.begin();
    while (itor != nodeswitch.end())
    {
        emit appendNode(itor.key(), QString::fromStdString(pNodeInstance->getName()));
        itor++;
    }
}
#endif
