#include "LoadLocalMBTiles.h"
#include <osgEarthDrivers/gdal/GDALOptions>
#include <osgEarthDrivers/xyz/XYZOptions>
#include <osgEarthDrivers/tms/TMSOptions>
#include <osgEarthDrivers/mbtiles/MBTilesOptions>
#include <osg/Texture2D>
#include <osgDB/WriteFile>
#include <osgDB/FileUtils>
#include <osgEarth/StringUtils>
#include <osgEarth/FileUtils>
#include <osgEarth/ImageToHeightFieldConverter>
#include <QFile>
#include <QCoreApplication>
#include "settingsconfig.h"

//#include "../widget2d/maprender.h"
#include "../components/function.h"


class TmpLocalTileSourceQuery
{
public:
	TmpLocalTileSourceQuery(bool isImageLayer) :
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
        QString LocalImageLayerDataSourceDir = SettingsConfig::getInstance().lavic_desktop_cfg().m_map_image_cache_dir;
        QString LocalElevationLayerDataSourceDir = SettingsConfig::getInstance().lavic_desktop_cfg().m_map_elevation_cache_dir;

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

LoadLocalMBTiles::LoadLocalMBTiles()
{

}

//确保image.db和elevation.db存在存在
void makeSureDBExsit(std::string dbPath, std::string tileFormat)
{
	if (osgDB::fileExists(dbPath) == false)
	{
		//确保文件夹已经存在
		osgEarth::makeDirectoryForFile(dbPath);
		osgEarth::Drivers::MBTilesTileSourceOptions opt;
		opt.profile() = osgEarth::ProfileOptions("global-geodetic");
		opt.format() = tileFormat;
		opt.filename() = dbPath;
		osg::ref_ptr<osgEarth::TileSource> ts = osgEarth::TileSourceFactory::create(opt);
		if (ts.valid())
		{
			auto status = ts->open(osgEarth::TileSource::MODE_WRITE | osgEarth::TileSource::MODE_CREATE);
			if (status.isError())
			{
				OE_WARN << "Error initializing ts: " << status.message() << std::endl;
			}
			else
			{
				OE_WARN << "Create " << dbPath << " OK!" << std::endl;
			}
		}
		else
		{
			OE_WARN << "Failed to open ts." << std::endl;
		}
	}
}
void LoadLocalMBTiles::searchDBs()
{
    QString LocalImageLayerDataSource = SettingsConfig::getInstance().lavic_desktop_cfg().m_map_image_cache_dir + QString::fromStdString("/Image.db");
    QString LocalElevationLayerDataSource = SettingsConfig::getInstance().lavic_desktop_cfg().m_map_elevation_cache_dir + QString::fromStdString("/Elevation.db");

	makeSureDBExsit(LocalImageLayerDataSource.toStdString(), "jpg");
	makeSureDBExsit(LocalElevationLayerDataSource.toStdString(), "tif"); //这里不能写"png"，否则无法写入数据库

	std::string dbFiles = _localDBDir + "/*.db";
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

osg::Image* LoadLocalMBTiles::getTileFromDB(const osgEarth::TileKey& key)
{
	for (const auto& ts : _localTileSourceList)
	{
		auto img = ts->createImage(key);
		if (img)
		{
			return img;
		}
	}
	return nullptr;
}

LoadLocalMBTilesImage::LoadLocalMBTilesImage(const osgEarth::ImageLayerOptions& options)
	:osgEarth::ImageLayer(options),
	m_request_func_callback(nullptr)
{
	//设置本地影像数据源文件夹
    _localDBDir = SettingsConfig::getInstance().lavic_desktop_cfg().m_map_image_cache_dir.toStdString();

	//不使用tile source插件驱动，这样可以执行createImplementation
	setTileSourceExpected(false);

	//必须明确指定一个profile，否则无法执行到createImplementation
    if (SettingsConfig::getInstance().lavic_desktop_cfg().m_map_using_local)
	{
		setProfile(osgEarth::Profile::create("spherical-mercator"));
	}
	else
	{
		//    setProfile(osgEarth::Profile::create("global-geodetic"));
		setProfile(osgEarth::Profile::create("global-geodetic"));
	}

	searchDBs();

}


osgEarth::GeoImage LoadLocalMBTilesImage::createImageImplementation(const osgEarth::TileKey& key, osgEarth::ProgressCallback* progress)
{
    if (SettingsConfig::getInstance().lavic_desktop_cfg().m_map_using_local)
	{
		GeoTilePos tile;

		unsigned z = key.getLevelOfDetail();
		unsigned x = key.getTileX();
		unsigned y = key.getTileY();
		tile.mZoom = z;
		tile.mPos.x = x;
		tile.mPos.y = y;

        QString imagePath = FunctionAssistant::getMapUrl(tile, SettingsConfig::getInstance().lavic_desktop_cfg().m_map_local_url);

		QFile file(imagePath);
		if (!file.exists())
		{
			imagePath = QCoreApplication::applicationDirPath() + "/res/img/na.png";
		}
		osg::ref_ptr<osg::Image> image = osgDB::readImageFile(imagePath.toStdString());

		//瓦片已经存在本地
		if (image)
		{
//			OE_WARN << "Get Image Tile " << key.str() << " From DB OK!: " << std::endl;
			//emit signalCreatingTile(QString::fromStdString(key.str()+" in db"));
			return osgEarth::GeoImage(image, key.getExtent());
		}
		return osgEarth::GeoImage::INVALID;
	}
	else
	{
		unsigned w, h;
		unsigned z = key.getLevelOfDetail();
		key.getProfile()->getNumTiles(z, w, h);
		unsigned x = key.getTileX();
		unsigned y = h - key.getTileY() - 1;

		osg::Image* image = getTileFromDB(key);
		//瓦片已经存在本地
		if (image)
		{
//			OE_WARN << "Get Image Tile " << key.str() << " From DB OK!: " << std::endl;
			//emit signalCreatingTile(QString::fromStdString(key.str()+" in db"));
			return osgEarth::GeoImage(image, key.getExtent());
		}
		else
		{
			if (m_request_func_callback)
			{
				m_request_func_callback(key, true);
			}
		}
		return osgEarth::GeoImage::INVALID;
	}
}

void LoadLocalMBTilesImage::setRequstCallback(request_func_callback _request_func_callback)
{
	m_request_func_callback = std::move(_request_func_callback);
}

LoadLocalMBTilesElevation::LoadLocalMBTilesElevation(const osgEarth::ElevationLayerOptions& options)
	:osgEarth::ElevationLayer(options)
{
	//设置本地影像数据源文件夹
    _localDBDir = SettingsConfig::getInstance().lavic_desktop_cfg().m_map_elevation_cache_dir.toStdString();

	//不使用tile source插件驱动，这样可以执行createImplementation
	setTileSourceExpected(false);

	//必须明确指定一个profile，否则ElevationLayer::createHeightField执行不到
	//if ( !policy.isCacheOnly() && !getProfile() )就返回了，无法继续执行createImplementation
	setProfile(osgEarth::Profile::create("global-geodetic"));

	searchDBs();
}

void LoadLocalMBTilesElevation::createImplementation(const osgEarth::TileKey& key, osg::ref_ptr<osg::HeightField>& out_hf, osg::ref_ptr<osgEarth::NormalMap>& out_normalMap, osgEarth::ProgressCallback* progress)
{
	unsigned w, h;
	unsigned z = key.getLevelOfDetail();
	key.getProfile()->getNumTiles(z, w, h);
	unsigned x = key.getTileX();
	unsigned y = h - key.getTileY() - 1;

	osg::Image* image = getTileFromDB(key);
	//瓦片已经存在本地
	if (image)
	{
//		OE_WARN << "Get Elevation Tile " << key.str() << " From DB OK!: " << std::endl;
		osgEarth::ImageToHeightFieldConverter conv;
		out_hf = conv.convert(image);
	}
	else
	{
		if (m_request_func_callback)
		{
			m_request_func_callback(key, false);
		}
	}
}

void LoadLocalMBTilesElevation::setRequstCallback(request_func_callback _request_func_callback)
{
	m_request_func_callback = std::move(_request_func_callback);
}
