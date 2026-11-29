#if 1
#include "mainwindow.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MainWindow w;
    w.show();
    return a.exec();
}

#else
#include <Windows.h>
#include <iostream>
#include <string>

#include <osgViewer/Viewer>
#include <osgDB/ReadFile>

#include <osgEarth/MapNode>
#include <osgEarth/ImageLayer>
#include <osgEarth/GLUtils>

#include <osgEarthDrivers/gdal/GDALOptions>
#include <osgEarthDrivers/cache_filesystem/FileSystemCache>
#include <osgEarthDrivers/feature_ogr/OGRFeatureOptions>

#include <osgEarthFeatures/FeatureSourceLayer>
#include <osgEarthFeatures/FeatureModelLayer>

#include <osgEarthUtil/EarthManipulator>

#include <osgGA/TrackballManipulator>

#include <osg/MatrixTransform>


#include <osgEarthDrivers/xyz/XYZOptions>

int main()
{

    auto appendearth = [](const osg::Vec3f& pos, const osg::Vec3f& scale)
    {

        osgEarth::ProfileOptions profileOpts;

        //地图配置：设置缓存目录
        osgEarth::Drivers::FileSystemCacheOptions cacheOpts;
        std::string cacheDir = "D:/Work/OSGNewBuild/tmp";
        cacheOpts.rootPath() = cacheDir;

        //
        osgEarth::MapOptions mapOpts;
        mapOpts.cache() = cacheOpts;
        mapOpts.profile() = profileOpts;

        //创建地图节点
        osg::ref_ptr<osgEarth::Map> map = new osgEarth::Map(mapOpts);
        osg::ref_ptr<osgEarth::MapNode> mapNode = new osgEarth::MapNode(map);

        //        osgEarth::Drivers::GDALOptions gdal;
        //        gdal.url() = "D:/earth/world.tif";
        //        osg::ref_ptr<osgEarth::ImageLayer> layer = new osgEarth::ImageLayer("BlueMarble", gdal);
        //        map->addLayer(layer);

        osgEarth::Drivers::XYZOptions tileOptions;
        //tileOptions.url() = SettingsConfig::getInstance().lavic_desktop_cfg().m_map_web_url.toStdString();

        tileOptions.url() = "F:/Cache/SaveMapTiles/Bing/Satellite/{z}/{x}-{y}.png";
        //        tileOptions.url() = "http://47.241.108.186/googlemap/vt/lyrs=shl=zh-CNx={x}y={y}z={z}";
        //        tileOptions.url() = "http://192.168.2.61:32696/SaveMapTiles/Bing/Satellite/{z}/{x}-{y}.jpg";


        tileOptions.profile()->namedProfile() = ("spherical-mercator");
        osgEarth::ImageLayerOptions imageLayeroptions = osgEarth::ImageLayerOptions("map", tileOptions);

        // 添加一个影像图层（例如，OpenStreetMap）
        osg::ref_ptr<osgEarth::ImageLayer> layer = new osgEarth::ImageLayer(imageLayeroptions);
        map->addLayer(layer);
        //        AddVector(map);

        osg::ref_ptr<osg::MatrixTransform > _MatrixTransform = new osg::MatrixTransform();

        osg::Matrix matrix;
        matrix.makeScale(scale);  // 沿 X 轴平移 5
        matrix.makeTranslate(pos);  // 沿 X 轴平移 5 个单位
        _MatrixTransform->setMatrix(matrix);
        _MatrixTransform->addChild(mapNode);
        return _MatrixTransform;
    };
    osg::ref_ptr<osg::Group > _Group = new osg::Group();
    _Group->addChild(appendearth(osg::Vec3(6378137, 0.0f, 0.0f), osg::Vec3(0.025f, 0.025f, 0.025f)));
    _Group->addChild(appendearth(osg::Vec3(-6378137*2, 0.0f, 0.0f), osg::Vec3(.001f, 0.001f, 0.001f)));
    osgViewer::Viewer viewer;
    viewer.setSceneData(_Group);

    //    osg::ref_ptr< osgEarth::Util::EarthManipulator> mainManipulator = new osgEarth::Util::EarthManipulator;
    //    viewer.setCameraManipulator(mainManipulator);


    osg::ref_ptr<osgGA::TrackballManipulator>manipulator = new osgGA::TrackballManipulator;
    viewer.setCameraManipulator(manipulator);

    //解决Lines or Annotations (FeatureNode, etc.) 不被渲染的问题
    osgEarth::GLUtils::setGlobalDefaults(viewer.getCamera()->getOrCreateStateSet());

    viewer.setUpViewInWindow(100, 100, 800, 600);
    return viewer.run();



}
#endif
