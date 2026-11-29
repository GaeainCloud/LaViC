#pragma once
#include <osg/Group>
#include <osg/Node>
#include <osg/Light>
#include <osg/LightModel> 
#include <osgText/Font>
#include <QtCore/QObject>
#include <osgViewer/GraphicsWindow>
#include <osg/StateSet>
#include <osgGA/EventQueue>
#include <osg/Camera>
#include <osgViewer/Viewer>
#include "SceneData.h"
#include "LocationHelper.h"

#include <osgEarth/TileKey>
#include <osgEarth/Bounds>
#include <osgEarthUtil/Ephemeris>
#include "base_define.h"
#include "transformdata_define.h"
#include "gaeactor_presentation_global.h"

namespace osgEarth
{
	class MapNode;
	class Map;
	class SpatialReference;
	class MapNode;
	namespace Util
	{
		class EarthManipulator;
	}
}
    class MapModelNode;
class LoadLocalMBTilesImage;
class LoadLocalMBTilesElevation;
class CacheTargetAreaMBTilesWorkerThread;

#define USING_LOCAL


class GAEACTOR_PRESENTATION_EXPORT MapSceneData:public SceneData
{
    Q_OBJECT
public:
    MapSceneData(E_SCENEDATA_TYPE _scenedata_type,OSGHandler* _pOSGHandler,QtOSGWidget *pQtOSGWidget);
    ~MapSceneData();
    virtual void initDiplayNode() override;
    virtual void updateOpreateNodeInfo(osg::ref_ptr<osg::Node> node, int mode, const osg::Matrix &matrixResultComplate) override;

    void updateViewPoint(const double &lon,
                         const double &lat,
                         const double & z = 2,
                         const double & heading = 0,
                         const double & pitch = -60.0,
                         const double & range = 1e6) override;


    osgEarth::Viewpoint getViewpoint();


    void initNode(const uint64_t& agentid,
                  const QString &name,
                  const int &itype,
                  const QString &modelpath,
                  const double &lon,
                  const double &lat,
                  const double &hgt,
                  const double &roll,
                  const double &pitch,
                  const double &yaw,
                  const float &modelsize = 1.0f,
                  const osg::Vec4d& lineColor = osg::Vec4d(1,1,0,1),
                  const osg::Vec4d&fillColor = osg::Vec4d(1,1,0,1),
                  const float& lineWidth=1.0f);



    void updateLineColor(const uint64_t &agentid,const osg::Vec4d& lineColor);
    void updateLineWidth(const uint64_t &agentid,const float& lineWidth);

    void updateEntityPos(const UINT64& agentid,
                         const double &lon,
                         const double &lat,
                         const double &hgt,
                         const double &roll,
                         const double &pitch,
                         const double &yaw);

    void updatePosList(const UINT64 &agentid, const std::vector<osg::Vec3d> &llas,
                       const std::vector<double> &llaList_down = std::vector<double>(),
                       const std::vector<std::tuple<osg::Vec4,osg::Vec4>> &cls = std::vector<std::tuple<osg::Vec4,osg::Vec4>>());

    void clearEntityTracking(const uint64_t& agentid);

    void clearAll();

    void visibleEntityTracking(const uint64_t& agentid, const uint64_t &evisiable_attr, bool bShow);

    double getPositionElevation(double lon, double lat);
private:
    void initMapNode();
    void initLocalTerrainLayerDataSource();
    //缓存目标区域瓦片
    void cacheTargetAreaMBTilesImage();
    void cacheTargetAreaMBTilesElevation();

protected:
    void tiles_request_func_callback(osgEarth::TileKey key, bool bImage);
protected slots:
    void signalToAppSlot(int newTileCount, osgEarth::Bounds bound, osgEarth::TileKey key);
private:
    osg::ref_ptr<osgEarth::MapNode> _mapNode;
    osg::ref_ptr<osgEarth::Map> _map;


    osg::ref_ptr<osg::Switch> m_root_entity;

    osg::ref_ptr<osgEarth::Util::EarthManipulator> _em;
    osg::ref_ptr<osgEarth::SpatialReference> _srs;
    LoadLocalMBTilesImage* _localImageLayer;
    LoadLocalMBTilesElevation* _localElevationLayer;
    //缓存指定位置周围的全部瓦片
    CacheTargetAreaMBTilesWorkerThread* _cacheTargetAreaMBTilesWorkerThreadImage;
    CacheTargetAreaMBTilesWorkerThread* _cacheTargetAreaMBTilesWorkerThreadElevation;

    LAT_LNG m_center;

    struct tagEntityInfo {
        osg::Vec3 lla;
        osg::Vec3 hpr;
        uint64_t agentid;
        int itype;
        QString _modelpath;
        osg::ref_ptr<osg::Node> m_MapModelNode;
    };
    std::unordered_map<UINT64, tagEntityInfo>  m_entitys;
};
