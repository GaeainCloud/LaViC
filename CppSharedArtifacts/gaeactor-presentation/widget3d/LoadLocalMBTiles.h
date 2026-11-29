#pragma once
#include <osgEarth/ImageLayer>
#include <osgEarth/ElevationLayer>
#include <QObject>

//与CacheTargetAreaMBTiles配合使用

//负责加载本地的影像/高程(一般指的是LocalDataSourceDir目录(apps/appcontainers/Equinox3D/earth)下的sqlite3数据库格式的mbtiles瓦片)

/*
osbdb_osgearth_mbtiles插件在存储瓦片的时候有个bug(读取瓦片没有)，就是如果数据库已经存在(例如第二次执行切片命令)，写操作_rw没有被初始化，导致MBTilesTileSource::storeImage使用空指针_rw，需要修改源码
OE\2.10\src\osgEarthDrivers\mbtiles\MBTilesTileSource.cpp
MBTilesTileSource::initialize函数中
...........................
// By this point, we require a valid tile format.
if ( _tileFormat.empty() )
            return Status::Error(Status::ConfigurationError, "Required format not in metadata, nor specified in the options.");

//如果数据库已经存在，需要初始化_rw，否则storeImage函数中_rw为空指针
if(!isNewDatabase)
{
    _rw = getReaderWriter(_tileFormat);
    if (!_rw.valid())
    return Status::Error(Status::ServiceUnavailable, "No plugin to load format \"" + _tileFormat + "\"");
}
...............................
另外注意使用osbdb_osgearth_mbtiles插件，需要sqlite3.dll支持，否则无法创建.db数据库
*/

class LoadLocalMBTiles:public QObject
{
    Q_OBJECT
public:
    LoadLocalMBTiles();

	void searchDBs();

	osg::Image* getTileFromDB(const osgEarth::TileKey& key);

protected:

	std::string _localDBDir;
	std::vector<osg::ref_ptr<osgEarth::TileSource>> _localTileSourceList;
};

typedef std::function<void(osgEarth::TileKey,bool)> request_func_callback;

class LoadLocalMBTilesImage : public LoadLocalMBTiles, public osgEarth::ImageLayer
{
public:
    LoadLocalMBTilesImage(const osgEarth::ImageLayerOptions& options);

	//! Subclass can override this when not using a TileSource
	//! by calling setTileSourceExpected(false).
	virtual osgEarth::GeoImage createImageImplementation(const osgEarth::TileKey&, osgEarth::ProgressCallback* progress);

	void setRequstCallback(request_func_callback _request_func_callback);
private:
	 request_func_callback m_request_func_callback;
};

class LoadLocalMBTilesElevation : public LoadLocalMBTiles, public osgEarth::ElevationLayer
{
public:
    LoadLocalMBTilesElevation(const osgEarth::ElevationLayerOptions& options);

	//! Subclass can override this by calling setTileSourceExpected(false).
	//! You can create your own normal map, but usually ElevationLayer
	//! will do this for you. Only do it if you really need to create
	//! one by hand (for example, if you are compositing elevaition layers).
	virtual void createImplementation(
		const osgEarth::TileKey& key,
		osg::ref_ptr<osg::HeightField>& out_hf,
		osg::ref_ptr<osgEarth::NormalMap>& out_normalMap,
		osgEarth::ProgressCallback* progress) override;

	void setRequstCallback(request_func_callback _request_func_callback);
private:
	request_func_callback m_request_func_callback;
};

