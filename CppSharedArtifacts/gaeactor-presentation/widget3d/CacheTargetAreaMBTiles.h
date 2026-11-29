#pragma once
#include <QThread>
#include <QMutex>
#include <QWaitCondition>
#include <osgEarth/Progress>
#include <QMetaType>
#include <osgEarth/Bounds>

#include <osgEarth/TileKey>
#include "base_define.h"

//一定要注册：qRegisterMetaType<osgEarth::Bounds>("osgEarth::Bounds");
Q_DECLARE_METATYPE(osgEarth::Bounds)
Q_DECLARE_METATYPE(osgEarth::TileKey)



//天地图影像数据无偏移
#define OTHER_IMG_URL "http://map.aossci.com:8081/base/map/tdmap/{z}/{x}/{y}"
//mapbox影像数据无偏移
//#define OTHER_IMG_URL "http://map.aossci.com:8081/base/map/mapbox/{z}/{x}/{y}"
//OpenStreetMap影像数据无偏移
//#define OTHER_IMG_URL "http://[abc].tile.openstreetmap.org/{z}/{x}/{y}.png"
//高德影像数据有偏移
//#define OTHER_IMG_URL "http://webst04.is.autonavi.com/appmaptile?style=6&x={x}&y={y}&z={z}"
//ArcGIS影像数据有偏移
//#define OTHER_IMG_URL "http://map.geoq.cn/ArcGIS/rest/services/ChinaOnlineCommunity/MapServer/tile/{z}/{y}/{x}"


//mapbox高程(注意MB高程需要设置elevationEncoding标志)
#define ELE_URL_MB ""


enum E_EVENT_PROCESS_TYPE
{
    E_EVENT_PROCESS_TYPE_TILEKEY,
    E_EVENT_PROCESS_TYPE_TILEKEY_OPT,
};

struct CacheTargetAreaMBTilesOption
{
    int level = 0;//一次只处理一层
    double centerLon = 116;
    double centerLat = 39;
    double size = 0.01;
};
Q_DECLARE_METATYPE(CacheTargetAreaMBTilesOption)

struct tagTilekeyProcessItem
{
    E_EVENT_PROCESS_TYPE m_process_type;
    /////////////////////////////////////////////////////
    osgEarth::TileKey m_tilekey;

    CacheTargetAreaMBTilesOption m_opt;
    bool isImageLayer;
};


struct ProgressOption
{
	bool isImageLayer;
	double currentLevel;
	double currentTileCount;
	double totalTileCount;
	double minsToGo = 0.0;
	double secsToGo = 0.0;
	double minsTotal = 0.0;
	double secsTotal = 0.0;
};
Q_DECLARE_METATYPE(ProgressOption)

// Custom progress reporter
struct ProgressReporter : public QObject, public osgEarth::ProgressCallback
{
	Q_OBJECT
signals:
	void signalProgressUpdate(ProgressOption opt);

public:
	ProgressReporter(bool isImageLayer, int currentLevel);

	bool reportProgress(double             current,
		double             total,
		unsigned           currentStage,
		unsigned           totalStages,
		const std::string& msg);

	osgEarth::Threading::Mutex _mutex;
	bool _first;
	osg::Timer_t _start;

	bool _isImageLayer;
	int _currentLevel;
};
namespace threadpoolutils {

template<typename T>
class ThreadPoolProcessor;

}

class CacheTargetAreaMBTilesWorkerThread :public QObject
{
	Q_OBJECT
public:
	CacheTargetAreaMBTilesWorkerThread(bool isImageLayer);
	~CacheTargetAreaMBTilesWorkerThread();

	void requestTileKey(osgEarth::TileKey titlekey);
	void requestTileKeyOpt(CacheTargetAreaMBTilesOption opt);
signals:
	void signalToApp(int newTileCount, osgEarth::Bounds bound);

	void signalToDoneTile(int newTileCount, osgEarth::Bounds bound, osgEarth::TileKey key);
private:
	void runTileKey(osgEarth::TileKey titlekey);
	void run(CacheTargetAreaMBTilesOption opt);
	void deal_tilekey_event_callback(const tagTilekeyProcessItem& eventdata);
protected:
	bool _isImageLayer;

    threadpoolutils::ThreadPoolProcessor<tagTilekeyProcessItem>* m_p_tilekey_Processor;
};
