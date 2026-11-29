#include "CacheTargetAreaMBTiles.h"
#include <osgEarthDrivers/gdal/GDALOptions>
#include <osgEarthDrivers/xyz/XYZOptions>
#include <osgEarthDrivers/tms/TMSOptions>
#include <osgEarthDrivers/mbtiles/MBTilesOptions>
#include <osgEarth/ModelLayer>
#include <osgEarth/ImageLayer>
#include <osgEarth/MapNode>
#include <osgEarthUtil/TMSPackager>
#include <osgDB/WriteFile>
#include <osgEarthUtil/TMS>
#include <osgDB/FileUtils>
#include <osgEarth/ImageToHeightFieldConverter>
#include <osgEarth/StringUtils>
#include <osgEarth/FileUtils>
#include <QCoreApplication>
#include "../components/TaskThreadPoolEx.h"

#include "settingsconfig.h"
CacheTargetAreaMBTilesWorkerThread::CacheTargetAreaMBTilesWorkerThread(bool isImageLayer) 
	:_isImageLayer(isImageLayer),
	m_p_tilekey_Processor(nullptr)
{
    m_p_tilekey_Processor = new threadpoolutils::ThreadPoolProcessor<tagTilekeyProcessItem>(" ctat pool " ,5);
	m_p_tilekey_Processor->set_deal_event_func_callback(std::bind(&CacheTargetAreaMBTilesWorkerThread::deal_tilekey_event_callback, this, std::placeholders::_1));
	
}

CacheTargetAreaMBTilesWorkerThread::~CacheTargetAreaMBTilesWorkerThread()
{
	if (m_p_tilekey_Processor)
	{
		delete m_p_tilekey_Processor;
		m_p_tilekey_Processor = nullptr;
	}
}


void CacheTargetAreaMBTilesWorkerThread::deal_tilekey_event_callback(const tagTilekeyProcessItem& eventdata)
{
	switch (eventdata.m_process_type)
	{
	case E_EVENT_PROCESS_TYPE_TILEKEY:runTileKey(eventdata.m_tilekey);break;
	case E_EVENT_PROCESS_TYPE_TILEKEY_OPT:run(eventdata.m_opt); break;
	}
}

void CacheTargetAreaMBTilesWorkerThread::requestTileKey(osgEarth::TileKey tilekey)
{
	if (m_p_tilekey_Processor)
	{
		tagTilekeyProcessItem _tagEventHttpInputItem;
		_tagEventHttpInputItem.m_process_type = E_EVENT_PROCESS_TYPE_TILEKEY;
		_tagEventHttpInputItem.m_tilekey = std::move(tilekey);
		_tagEventHttpInputItem.isImageLayer = _isImageLayer;
		m_p_tilekey_Processor->appendEvent(std::move(_tagEventHttpInputItem));
	}
}


void CacheTargetAreaMBTilesWorkerThread::requestTileKeyOpt(CacheTargetAreaMBTilesOption opt)
{
	if (m_p_tilekey_Processor)
	{
		tagTilekeyProcessItem _tagEventHttpInputItem;
		_tagEventHttpInputItem.m_process_type = E_EVENT_PROCESS_TYPE_TILEKEY_OPT;
		_tagEventHttpInputItem.m_opt = std::move(opt);
		_tagEventHttpInputItem.isImageLayer = _isImageLayer;
		m_p_tilekey_Processor->appendEvent(std::move(_tagEventHttpInputItem));
	}
}


class LocalTileSourceQuery
{
public:
	LocalTileSourceQuery(bool isImageLayer):
		_newTileCount(0),
		_isImageLayer(isImageLayer)
	{
		searchAndOpenExistDbs();
	}

	int getNewTileCount()
	{
		return _newTileCount;
	}
protected:
	//搜索并打开已存在的数据源，以备查询之用
	void searchAndOpenExistDbs()
	{
        QString LocalImageLayerDataSourceDir =  SettingsConfig::getInstance().lavic_desktop_cfg().m_map_image_cache_dir;
        QString LocalElevationLayerDataSourceDir =  SettingsConfig::getInstance().lavic_desktop_cfg().m_map_elevation_cache_dir;

		std::string dbFiles = _isImageLayer ? LocalImageLayerDataSourceDir.toStdString() :
			LocalElevationLayerDataSourceDir.toStdString();
		dbFiles += "/*.db";
		auto dc = osgDB::expandWildcardsInFilename(dbFiles);
		for (osgDB::DirectoryContents::iterator itr = dc.begin(); itr != dc.end(); ++itr)
		{
			auto dbFile = *itr;
			osgEarth::Drivers::MBTilesTileSourceOptions mbtOpt;
			mbtOpt.filename() = dbFile;
			mbtOpt.computeLevels() = false;//这个很重要，特别是在db文件动态变化的时候
			// open the output tile source:
			auto source = osgEarth::TileSourceFactory::create(mbtOpt);
			if (!source)
			{
				OE_WARN << "Failed to open source:" << dbFile << std::endl;
				continue;
			}
			auto status = source->open(osgEarth::TileSource::MODE_READ);
			if (status.isError())
			{
				OE_WARN << "Error initializing source: " << status.message() << std::endl;
				continue;
			}
			_localTileSourceList.push_back(source);
		}
	}
	//检测瓦片是否存在数据库
	bool checkTileInDb(const osgEarth::TileKey& key)
	{
		for (const auto& ts : _localTileSourceList)
		{
			//TODO这里可以优化，只需要判断数据库中是否存在key，而不需要其Image数据
			auto img = ts->createImage(key);
			if (img)
			{
				//OE_WARN << "checkTileInDb: true.|  " << key.str() <<"  |."<<(_isImageLayer?"image":"elevation")<< std::endl;
				return true;
			}
		}
		return false;
	}
protected:
	int _newTileCount;
private:
	bool _isImageLayer;
	std::vector<osg::ref_ptr<osgEarth::TileSource>> _localTileSourceList;
};

// TileHandler that copies images from an ImageLayer to a TileSource.
// This will automatically handle any mosaicing and reprojection that is
// necessary to translate from one Profile/SRS to another.
struct ImageLayerToTileSource : public osgEarth::TileHandler, public LocalTileSourceQuery
{
	ImageLayerToTileSource(osgEarth::ImageLayer* source, osgEarth::TileSource* dest)
		: LocalTileSourceQuery(true), _source(source), _dest(dest)
	{
		//nop
	}

	bool handleTile(const osgEarth::TileKey& key, const osgEarth::TileVisitor& tv)
	{
		bool ok = false;
		//先检查是否存在数据库。如果已存在数据库，无需再次从数据源请求
		if (checkTileInDb(key))
		{
			return true;
		}
		osgEarth::GeoImage image = _source->createImage(key);
		if (image.valid())
		{
			OE_INFO << "Read " << key.str() << ", image size = " << image.getImage()->s() << std::endl;
            ok = _dest->storeImage(key, image.getImage(), 0L);
			if (ok)
			{
				_newTileCount++;
			}
		}

		return ok;
	}

	bool hasData(const osgEarth::TileKey& key) const
	{
		return _source->mayHaveData(key);
	}

	osg::ref_ptr<osgEarth::ImageLayer> _source;
	osgEarth::TileSource* _dest;
};
// TileHandler that copies images from an ElevationLayer to a TileSource.
// This will automatically handle any mosaicing and reprojection that is
// necessary to translate from one Profile/SRS to another.
struct ElevationLayerToTileSource : public osgEarth::TileHandler, public LocalTileSourceQuery
{
	ElevationLayerToTileSource(osgEarth::ElevationLayer* source, osgEarth::TileSource* dest)
		: LocalTileSourceQuery(false), _source(source), _dest(dest)
	{
		//nop
	}

	bool handleTile(const osgEarth::TileKey& key, const osgEarth::TileVisitor& tv)
	{
		bool ok = false;
		//先检查是否存在数据库。如果已存在数据库，无需再次从数据源请求
		if (checkTileInDb(key))
		{
			return true;
        }
#if 0

        osg::HeightField *hf = 0;
        osg::ref_ptr<osg::Image> image = createImage(key, progress);
        if (image.valid())
        {
            // Allocate the heightfield.
            hf = new osg::HeightField();
            hf->allocate(image->s(), image->t());

            ImageUtils::PixelReader reader(image.get());
            for (unsigned int c = 0; c < image->s(); c++)
            {
                for (unsigned int r = 0; r < image->t(); r++)
                {
                    osg::Vec4 pixel = reader(c, r);
                    pixel.r() *= 255.0;
                    pixel.g() *= 255.0;
                    pixel.b() *= 255.0;
                    float h = -10000.0f + ((pixel.r() * 256.0f * 256.0f + pixel.g() * 256.0f + pixel.b()) * 0.1f);
                    hf->setHeight(c, r, h);
                }
            }
        }
        return hf;
#endif
		osgEarth::GeoHeightField hf = _source->createHeightField(key, 0L);
		if (hf.valid())
		{
            ok = _dest->storeHeightField(key, hf.getHeightField(), 0L);
			if (ok)
			{
				_newTileCount++;
			}
#if 0
    //测试将高程瓦片写入本地 
    // convert the HF to an image
			osgEarth::ImageToHeightFieldConverter conv;
			osg::ref_ptr< osg::Image > image = conv.convert(hf.getHeightField());
			std::string path = "E:/" + key.str() + ".tif";
			// attempt to create the output folder:
			osgEarth::makeDirectoryForFile(path);
			bool b = osgDB::writeImageFile(*image.get(), path);
			int a = 0;
#endif
		}
		return ok;
	}

	bool hasData(const osgEarth::TileKey& key) const
	{
		return _source->mayHaveData(key);
	}

	osg::ref_ptr<osgEarth::ElevationLayer> _source;
	osgEarth::TileSource* _dest;
};

ProgressReporter::ProgressReporter(bool isImageLayer, int currentLevel) :
	_first(true),
	_isImageLayer(isImageLayer),
	_currentLevel(currentLevel)
{

}

bool ProgressReporter::reportProgress(double current, double total, unsigned currentStage, unsigned totalStages, const std::string& msg)
{
	_mutex.lock();

	if (_first)
	{
		_first = false;
		_start = osg::Timer::instance()->tick();
	}
	osg::Timer_t now = osg::Timer::instance()->tick();

	float percentage = current / total;

	double timeSoFar = osg::Timer::instance()->delta_s(_start, now);
	double projectedTotalTime = timeSoFar / percentage;
	double timeToGo = projectedTotalTime - timeSoFar;
	double minsToGo = timeToGo / 60.0;
	double secsToGo = fmod(timeToGo, 60.0);
	double minsTotal = projectedTotalTime / 60.0;
	double secsTotal = fmod(projectedTotalTime, 60.0);

	//    std::cout
	//        << std::fixed
	//        << std::setprecision(1) << "\r"
	//        << (int)current << "/" << (int)total
	//        << " (" << (100.0f*percentage) << "%, "
	//        << (int)minsTotal << "m" << (int)secsTotal << "s projected, "
	//        << (int)minsToGo << "m" << (int)secsToGo << "s remaining)        "
	//        << std::flush;

	if (percentage >= 100.0f)
		std::cout << std::endl;

	ProgressOption opt;
	opt.isImageLayer = _isImageLayer;
	opt.currentLevel = _currentLevel;
	opt.currentTileCount = current;
	opt.totalTileCount = total;
	opt.minsToGo = minsToGo;
	opt.minsTotal = minsTotal;
	opt.secsToGo = secsToGo;
	opt.secsTotal = secsTotal;
	emit signalProgressUpdate(opt);

	_mutex.unlock();

	return false;
}

void CacheTargetAreaMBTilesWorkerThread::runTileKey(osgEarth::TileKey titlekey)
{
	osgEarth::TileSourceOptions inputOpt;
	osgEarth::Drivers::MBTilesTileSourceOptions outputOpt;
	outputOpt.profile() = osgEarth::ProfileOptions("global-geodetic");
	if (_isImageLayer)//缓存影像
	{
		//xyz驱动的影像源
		osgEarth::Drivers::XYZOptions xyzOpt;
		QString url = SettingsConfig::getInstance().lavic_desktop_cfg().m_map_web_url;

        //QString url = "https://a.tile.openstreetmap.org/{z}/{x}/{y}.png";
//		QString url = "https://mts0.google.com/vt/lyrs=s&x={x}&y={y}&z={z}&s=Galile";
	
//		QString url = OTHER_IMG_URL;
        if (SettingsConfig::getInstance().lavic_desktop_cfg().m_map_using_local)
        {
            url = SettingsConfig::getInstance().lavic_desktop_cfg().m_map_local_url;
        }
        else
        {
            url = SettingsConfig::getInstance().lavic_desktop_cfg().m_map_web_url;
        }
		xyzOpt.url() = url.toStdString();
		xyzOpt.profile() = osgEarth::ProfileOptions("spherical-mercator");
		inputOpt = xyzOpt;

        outputOpt.format() = "png";

//        outputOpt.format() = "tif";
        QString LocalImageLayerDataSource = SettingsConfig::getInstance().lavic_desktop_cfg().m_map_image_cache_dir + QString::fromStdString("/Image.db");
        outputOpt.filename() = LocalImageLayerDataSource.toStdString();
	}
	else//缓存高程
	{
		//gdal驱动的高程源
		osgEarth::Drivers::GDALOptions gdalOpt;

#if 1
		//	QString path = QCoreApplication::applicationDirPath() + QString::fromStdString("/res/osgearth/earth/Elevation");
		QString path = SettingsConfig::getInstance().lavic_desktop_cfg().m_map_elevation_dir;

		//    demlayerOpt.profile() = osgEarth::ProfileOptions("global-geodetic");
		gdalOpt.url() = osgEarth::URI(path.toStdString());//高程数据路径
		//注意HGT数据源需要设置这个参数，否则切到10层就不继续切了
		gdalOpt.maxDataLevelOverride() = 15;
#else
		QString HGTDir = QCoreApplication::applicationDirPath() + QString::fromStdString("/res/osgearth/HGT");
		gdalOpt.url() = HGTDir.toStdString();        //注意HGT数据源需要设置这个参数，否则切到10层就不继续切了
		gdalOpt.maxDataLevelOverride() = 12;
#endif


#if 0
		//mapbox高程数据源
		osgEarth::Drivers::XYZOptions xyzOpt;
		xyzOpt.url() = ELE_URL_MB;
		xyzOpt.profile() = osgEarth::ProfileOptions("spherical-mercator");
		//mapbox的在线高程需要这个标记，否则无法解析png瓦片数据
		xyzOpt.elevationEncoding() = "mapbox";
#endif

		//选择一个输入数据源
		inputOpt = gdalOpt;
		//inputOpt = xyzOpt;

		outputOpt.format() = "tif";//这里不能写"png"，否则无法写入数据库
        QString LocalElevationLayerDataSource = SettingsConfig::getInstance().lavic_desktop_cfg().m_map_elevation_cache_dir + QString::fromStdString("/Elevation.db");
		outputOpt.filename() = LocalElevationLayerDataSource.toStdString();
	}

	// open the input tile source:
	osg::ref_ptr<osgEarth::TileSource> input = osgEarth::TileSourceFactory::create(inputOpt);
	if (!input.valid())
	{
		OE_WARN << "Failed to open input" << std::endl;
		return;
	}
	auto inputStatus = input->open(input->MODE_READ);
	if (inputStatus.isError())
	{
		OE_WARN << "Error initializing input: " << inputStatus.message() << std::endl;
		return;
	}


	// open the output tile source:
	osg::ref_ptr<osgEarth::TileSource> output = osgEarth::TileSourceFactory::create(outputOpt);
	if (!output.valid())
	{
		OE_WARN << "Failed to open output." << std::endl;
		return;
	}
	// Copy over the data extents to the output datasource.
	for (osgEarth::DataExtentList::const_iterator itr = input->getDataExtents().begin(); itr != input->getDataExtents().end(); ++itr)
	{
		// Convert the data extent to the profile that is actually used by the output tile source
		osgEarth::DataExtent dataExtent = *itr;
		osgEarth::GeoExtent ext = dataExtent.transform(output->getProfile()->getSRS());
		unsigned int minLevel = 0;
		unsigned int maxLevel = output->getProfile()->getEquivalentLOD(input->getProfile(), *dataExtent.maxLevel());
		osgEarth::DataExtent outputExtent(ext, minLevel, maxLevel);
		output->getDataExtents().push_back(outputExtent);
	}
	auto outputStatus = output->open(
		osgEarth::TileSource::MODE_WRITE | osgEarth::TileSource::MODE_CREATE);
	if (outputStatus.isError())
	{
		OE_WARN << "Error initializing output: " << outputStatus.message() << std::endl;
		return;
	}

	osg::ref_ptr< osgEarth::TileVisitor > visitor = new osgEarth::MultithreadedTileVisitor();
	visitor->setMinLevel(titlekey.getLevelOfDetail());
	visitor->setMaxLevel(titlekey.getLevelOfDetail());

	//切割区域可以有很多，这里暂时只设置一个
	const osgEarth::GeoExtent& extent = titlekey.getExtent();
	double xmin = 0;
	double ymin = 0;
	double xmax = 0;
	double ymax = 0;
	extent.getBounds(xmin, ymin, xmax, ymax);
	osgEarth::Bounds b(xmin, ymin, xmax, ymax);

	visitor->addExtent(extent);

	LocalTileSourceQuery* localTSQ = nullptr;
	if (_isImageLayer)
	{
		auto layer = new osgEarth::ImageLayer(osgEarth::ImageLayerOptions(), input.get());
		auto layerStatus = layer->open();
		if (layerStatus.isError())
		{
			OE_WARN << "Failed to create input ImageLayer " << layerStatus.message() << std::endl;
			return;
		}
		if (!layer->getProfile() || !layer->getProfile()->isOK())
		{
			OE_WARN << "Input profile is not valid" << std::endl;
			return;
		}
		auto imageLayerToTileSource = new ImageLayerToTileSource(layer, output.get());
		localTSQ = imageLayerToTileSource;
		visitor->setTileHandler(imageLayerToTileSource);
	}
	else
	{
		auto layer = new osgEarth::ElevationLayer(osgEarth::ElevationLayerOptions(), input.get());
		auto layerStatus = layer->open();
		if (layerStatus.isError())
		{
			OE_WARN << "Failed to create input ElevationLayer " << layerStatus.message() << std::endl;
			return;
		}
		if (!layer->getProfile() || !layer->getProfile()->isOK())
		{
			OE_WARN << "Input profile is not valid" << std::endl;
			return;
		}
		auto elevationLayerToTileSource = new ElevationLayerToTileSource(layer, output.get());
		localTSQ = elevationLayerToTileSource;
		visitor->setTileHandler(elevationLayerToTileSource);
	}

	// Ready!!!
	//std::cout << (_isImageLayer ? "ImageLayer" : "ElevationLayer") << " Working... " <<
	//	"Level:" << opt.level << std::endl;

	//auto progress = new ProgressReporter(_isImageLayer, opt.level);
	//visitor->setProgressCallback(progress);

	osg::Timer_t t0 = osg::Timer::instance()->tick();

	visitor->run(output->getProfile());

	osg::Timer_t t1 = osg::Timer::instance()->tick();

	//    std::cout
	//        << "Time = "
	//        << std::fixed
	//        << std::setprecision(1)
	//        << osg::Timer::instance()->delta_s(t0, t1)
	//        << " seconds." << std::endl;

	auto newTileCount = localTSQ->getNewTileCount();
	emit signalToDoneTile(newTileCount, b, titlekey);
}

void CacheTargetAreaMBTilesWorkerThread::run(CacheTargetAreaMBTilesOption opt)
{
	osgEarth::TileSourceOptions inputOpt;
	osgEarth::Drivers::MBTilesTileSourceOptions outputOpt;
	outputOpt.profile() = osgEarth::ProfileOptions("global-geodetic");
	if (_isImageLayer)//缓存影像
	{
		//xyz驱动的影像源
		osgEarth::Drivers::XYZOptions xyzOpt;
		QString url = SettingsConfig::getInstance().lavic_desktop_cfg().m_map_web_url;

		xyzOpt.url() = url.toStdString();
		xyzOpt.profile() = osgEarth::ProfileOptions("spherical-mercator");
		inputOpt = xyzOpt;

		//outputOpt.format() = "png";

		outputOpt.format() = "tif";

        QString LocalImageLayerDataSource = SettingsConfig::getInstance().lavic_desktop_cfg().m_map_image_cache_dir + QString::fromStdString("/Image.db");
        outputOpt.filename() = LocalImageLayerDataSource.toStdString();
    }
	else//缓存高程
	{
		//gdal驱动的高程源
		osgEarth::Drivers::GDALOptions gdalOpt;

#if 1
		//	QString path = QCoreApplication::applicationDirPath() + QString::fromStdString("/res/osgearth/earth/Elevation");
		QString path = SettingsConfig::getInstance().lavic_desktop_cfg().m_map_elevation_dir;

		//    demlayerOpt.profile() = osgEarth::ProfileOptions("global-geodetic");
		gdalOpt.url() = osgEarth::URI(path.toStdString());//高程数据路径
		//注意HGT数据源需要设置这个参数，否则切到10层就不继续切了
		gdalOpt.maxDataLevelOverride() = 15;
#else
		QString HGTDir = QCoreApplication::applicationDirPath() + QString::fromStdString("/res/osgearth/HGT");
		gdalOpt.url() = HGTDir.toStdString();        //注意HGT数据源需要设置这个参数，否则切到10层就不继续切了
		gdalOpt.maxDataLevelOverride() = 12;
#endif


#if 0
		//mapbox高程数据源
		osgEarth::Drivers::XYZOptions xyzOpt;
		xyzOpt.url() = ELE_URL_MB;
		xyzOpt.profile() = osgEarth::ProfileOptions("spherical-mercator");
		//mapbox的在线高程需要这个标记，否则无法解析png瓦片数据
		xyzOpt.elevationEncoding() = "mapbox";
#endif

		//选择一个输入数据源
		inputOpt = gdalOpt;
		//inputOpt = xyzOpt;

		outputOpt.format() = "tif";//这里不能写"png"，否则无法写入数据库
        QString LocalElevationLayerDataSource = SettingsConfig::getInstance().lavic_desktop_cfg().m_map_elevation_cache_dir + QString::fromStdString("/Elevation.db");
		outputOpt.filename() = LocalElevationLayerDataSource.toStdString();
	}

	// open the input tile source:
	osg::ref_ptr<osgEarth::TileSource> input = osgEarth::TileSourceFactory::create(inputOpt);
	if (!input.valid())
	{
		OE_WARN << "Failed to open input" << std::endl;
		return;
	}
	auto inputStatus = input->open(input->MODE_READ);
	if (inputStatus.isError())
	{
		OE_WARN << "Error initializing input: " << inputStatus.message() << std::endl;
		return;
	}


	// open the output tile source:
	osg::ref_ptr<osgEarth::TileSource> output = osgEarth::TileSourceFactory::create(outputOpt);
	if (!output.valid())
	{
		OE_WARN << "Failed to open output." << std::endl;
		return;
	}
	// Copy over the data extents to the output datasource.
	for (osgEarth::DataExtentList::const_iterator itr = input->getDataExtents().begin(); itr != input->getDataExtents().end(); ++itr)
	{
		// Convert the data extent to the profile that is actually used by the output tile source
		osgEarth::DataExtent dataExtent = *itr;
		osgEarth::GeoExtent ext = dataExtent.transform(output->getProfile()->getSRS());
		unsigned int minLevel = 0;
		unsigned int maxLevel = output->getProfile()->getEquivalentLOD(input->getProfile(), *dataExtent.maxLevel());
		osgEarth::DataExtent outputExtent(ext, minLevel, maxLevel);
		output->getDataExtents().push_back(outputExtent);
	}
	auto outputStatus = output->open(
		osgEarth::TileSource::MODE_WRITE | osgEarth::TileSource::MODE_CREATE);
	if (outputStatus.isError())
	{
		OE_WARN << "Error initializing output: " << outputStatus.message() << std::endl;
		return;
	}

	osg::ref_ptr< osgEarth::TileVisitor > visitor = new osgEarth::MultithreadedTileVisitor();
	visitor->setMinLevel(opt.level);
	visitor->setMaxLevel(opt.level);

	//切割区域可以有很多，这里暂时只设置一个
	std::vector< osgEarth::Bounds > bounds;
	osgEarth::Bounds b(opt.centerLon - opt.size, opt.centerLat - opt.size, opt.centerLon + opt.size, opt.centerLat + opt.size);
	bounds.push_back(b);
	for (unsigned int i = 0; i < bounds.size(); i++)
	{
		osgEarth::GeoExtent extent(output->getProfile()->getSRS(), bounds[i]);
		//std::cout << "Adding extent " << extent.toString() << std::endl;
		visitor->addExtent(extent);
	}

	LocalTileSourceQuery* localTSQ = nullptr;
	if (_isImageLayer)
	{
		auto layer = new osgEarth::ImageLayer(osgEarth::ImageLayerOptions(), input.get());
		auto layerStatus = layer->open();
		if (layerStatus.isError())
		{
			OE_WARN << "Failed to create input ImageLayer " << layerStatus.message() << std::endl;
			return;
		}
		if (!layer->getProfile() || !layer->getProfile()->isOK())
		{
			OE_WARN << "Input profile is not valid" << std::endl;
			return;
		}
		auto imageLayerToTileSource = new ImageLayerToTileSource(layer, output.get());
		localTSQ = imageLayerToTileSource;
		visitor->setTileHandler(imageLayerToTileSource);
	}
	else
	{
		auto layer = new osgEarth::ElevationLayer(osgEarth::ElevationLayerOptions(), input.get());
		auto layerStatus = layer->open();
		if (layerStatus.isError())
		{
			OE_WARN << "Failed to create input ElevationLayer " << layerStatus.message() << std::endl;
			return;
		}
		if (!layer->getProfile() || !layer->getProfile()->isOK())
		{
			OE_WARN << "Input profile is not valid" << std::endl;
			return;
		}
		auto elevationLayerToTileSource = new ElevationLayerToTileSource(layer, output.get());
		localTSQ = elevationLayerToTileSource;
		visitor->setTileHandler(elevationLayerToTileSource);
	}

	// Ready!!!
	std::cout << (_isImageLayer ? "ImageLayer" : "ElevationLayer") << " Working... " <<
		"Level:" << opt.level << std::endl;

	auto progress = new ProgressReporter(_isImageLayer, opt.level);
	visitor->setProgressCallback(progress);

	osg::Timer_t t0 = osg::Timer::instance()->tick();

	visitor->run(output->getProfile());

	osg::Timer_t t1 = osg::Timer::instance()->tick();

	//    std::cout
	//        << "Time = "
	//        << std::fixed
	//        << std::setprecision(1)
	//        << osg::Timer::instance()->delta_s(t0, t1)
	//        << " seconds." << std::endl;

	auto newTileCount = localTSQ->getNewTileCount();
	emit signalToApp(newTileCount, b);
}
