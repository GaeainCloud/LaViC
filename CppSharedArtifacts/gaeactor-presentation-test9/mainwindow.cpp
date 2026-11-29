#if 1
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "widget3d/QtOsgWidget.h"
#include "widget3d/OSGManager.h"
#include "widget3d/ModelSceneData.h"
#include <osg/Group>
#include <osg/LOD>
#include <osg/Geode>
#include <osg/Geometry>
#include <osg/Texture2D>
#include <osg/MatrixTransform>
#include <osgDB/ReadFile>
#include <osgViewer/Viewer>
#include <osgGA/TrackballManipulator>
#include <osg/PagedLOD>
#include <osg/NodeCallback>
#include <osg/Camera>
#include <osg/CullStack>
#include <osg/CullSettings>
#include <osgText/Text>
#include <osg/Material>
#include <osg/Timer>
#include <osg/Point>
#include <osgUtil/CullVisitor>
#include <string>
#include <vector>
#include <map>
#include <mutex>
#include <thread>
#include <queue>
#include <condition_variable>
#include <memory>
#include <algorithm>
#include <cmath>
#include <osg/Math>
#include <osg/ComputeBoundsVisitor>
#include <osg/OcclusionQueryNode>
#include <osg/PolygonMode>
#include <osgEarth/MapNode>
#include <osgEarth/Map>
#include <array>
#include <osgEarth/TileKey>

#include <osgEarth/TerrainEngineNode>

#include <Windows.h>
#include <iostream>
#include <string>
#include <algorithm>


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

#include "widget3d/graphicelements/utils/TextNode.h"


#define AU_M (149597870000.7)
#define AU_KM (AU_M / 1000.0f)
#define SUN_RADIUS_KM (696340.0f)
#define EARTH_RADIUS_KM (6378.1370f)


#define KM_TO_M(KM_VAL) ((KM_VAL) * 1000.0f)

#define M_TO_KM(M_VAL) ((M_VAL) / 1000.0f)

//#define GLOBAL_RADIUS_SCALE (10)
//#define SUN_SACLE   (10)

#define GLOBAL_RADIUS_SCALE (1)
#define SUN_SACLE   (1)

#define SUN_RADIUS_KM_MAPTO_COORDNATE_RADIUS USING_SCALE_1000

#define PRASE_RADIUS_KM_TO_M(RDAIUS_KM) (KM_TO_M(RDAIUS_KM))

#define GRID_MESH_PICK_COLOR (osg::Vec4(0.0, 1.0, 1.0, 1.0))
#define GRID_MESH_PT_COLOR (osg::Vec4(0.0,0.0,1.0,1.0))
#define GRID_MESH_LINE_COLOR (osg::Vec4(0.0, 1.0, 0.0, 1.0))
#define GRID_PICK_COLOR (osg::Vec4(1.0, 0.0, 1.0, 1.0))
#define GRID_ADJUST_PICK_COLOR (osg::Vec4(0.0, 0.0, 1.0, 1.0))
#define SATELLITE_ORBIT_COLOR (osg::Vec4(1, 1, 0, 1.0))

#define PHYSICS_RADIUS_TO_SOLAR_SYSTEM_COORDINATES_RADIUS(PHYSICS_RADIUS) ((PHYSICS_RADIUS)/(SUN_RADIUS_KM/SUN_RADIUS_KM_MAPTO_COORDNATE_RADIUS)*(GLOBAL_RADIUS_SCALE))

#define SOLAR_SYSTEM_COORDINATES_RADIUS_TO_PHYSICS_RADIUS(COORDINATES_RADIUS) ((COORDINATES_RADIUS)*(SUN_RADIUS_KM/SUN_RADIUS_KM_MAPTO_COORDNATE_RADIUS)/(GLOBAL_RADIUS_SCALE))

#define ORBIT_PHYSICS_RADIUS_TO_SOLAR_SYSTEM_COORDINATES_RADIUS(RADIUS) PHYSICS_RADIUS_TO_SOLAR_SYSTEM_COORDINATES_RADIUS(RADIUS)


#define PRASE_M_TO_COORDINATES (1.0 / 1000.0f * PHYSICS_RADIUS_TO_SOLAR_SYSTEM_COORDINATES_RADIUS(1))


// 创建HUD相机
osg::Camera* createHUDCamera(double left, double right, double bottom, double top) {
    osg::Camera* camera = new osg::Camera;
    camera->setReferenceFrame(osg::Transform::ABSOLUTE_RF);
    camera->setProjectionMatrix(osg::Matrix::ortho2D(left, right, bottom, top));
    camera->setViewMatrix(osg::Matrix::identity());
    camera->setClearMask(GL_DEPTH_BUFFER_BIT);
    camera->setRenderOrder(osg::Camera::POST_RENDER);
    camera->setAllowEventFocus(false);
    return camera;
}

// 瓦片加载状态显示器
class TileLoadingStatusCallback : public osg::NodeCallback {
public:
    TileLoadingStatusCallback(){}

    virtual void operator()(osg::Node* node, osg::NodeVisitor* nv) {
        // 更新文本显示
        GraphicUtil::TextNode* pText = dynamic_cast<GraphicUtil::TextNode*>(node);
//        osgText::Text* pText = dynamic_cast<osgText::Text*>(node);
        if (pText) {
            std::stringstream ss;
            osg::Vec3d eye;
            osg::Vec3d center;
            osg::Vec3d up;
            OSGHandler::getInstance().m_pCamera->getViewMatrixAsLookAt(eye, center, up);

            double fovy;
            double aspectRatio;
            double zNear;
            double zFar;
            OSGHandler::getInstance().m_pCamera->getProjectionMatrixAsPerspective(fovy, aspectRatio, zNear,  zFar);
            // 计算与视点的距离
            double distance = (eye - center).length();
            // 根据距离调整缩放比例
            double scale = distance / 11000.0;  // 可以调整这个系数来改变缩放效果

            ss<< std::fixed << std::setprecision(2)<<"distance "<<distance<<" "<<scale;
            ss<< std::fixed << std::setprecision(2)<<"\neye:["<<eye.x()<<","<<eye.y()<<","<<eye.z()<<"]";
            ss<< std::fixed << std::setprecision(2)<<"\ncenter:["<<center.x()<<","<<center.y()<<","<<center.z()<<"]";
            ss<< std::fixed << std::setprecision(2)<<"\nzoom fovY "<<fovy<<" aspectRatio "<<aspectRatio<<" zNear "<<zNear<<" zFar "<<zFar;

            osgGA::OrbitManipulator* manipulator = dynamic_cast<osgGA::OrbitManipulator*>( OSGHandler::getInstance().m_pViewer->getCameraManipulator());
            if(manipulator)
            {
                osg::Vec3d manipulatoreye;
                osg::Vec3d manipulatorcenter;
                osg::Vec3d manipulatorup;
                manipulator->getHomePosition(manipulatoreye, manipulatorcenter, manipulatorup);
                double manipulator_distance = manipulator->getDistance();
                auto _ComputeNearFarMode =  OSGHandler::getInstance().m_pCamera->getComputeNearFarMode();
                ss<< std::fixed << std::setprecision(2)<<"\nmanipulator distance "<<manipulator_distance;
                ss<< std::fixed << std::setprecision(2)<<"\nmanipulator eye ["<<manipulatoreye.x()<<" "<<manipulatoreye.y()<<" "<<manipulatoreye.z()<<"]";
                ss<< std::fixed << std::setprecision(2)<<"\nmanipulator center ["<<manipulatorcenter.x()<<" "<<manipulatorcenter.y()<<" "<<manipulatorcenter.z()<<"]";
                ss<< std::fixed << std::setprecision(2)<<"\nComputeNearFarMode "<<_ComputeNearFarMode;
            }
            pText->setText(ss.str());
        }
        // 继续遍历
        traverse(node, nv);
    }
};


// 创建文本
osgText::Text* createText(const osg::Vec3& pos, const std::string& content, float size) {
    osgText::Text* text = new osgText::Text;
    text->setPosition(pos);
    text->setText(content);
    text->setCharacterSize(size);
    text->setFont("fonts/arial.ttf");
    text->setColor(osg::Vec4(1.0f, 1.0f, 1.0f, 1.0f));
    text->setBackdropType(osgText::Text::OUTLINE);
    text->setBackdropColor(osg::Vec4(0.0f, 0.0f, 0.0f, 1.0f));
    text->setAlignment(osgText::Text::LEFT_TOP);
    text->setDataVariance(osg::Object::DYNAMIC);
    return text;
}


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    this->resize(1400,1200);

    m_pModelWidget = new QtOSGWidget(QtOSGWidget::E_OSG_SHOW_TYPE_MODEL2, this);
    this->setCentralWidget(m_pModelWidget);


    //    m_pModelWidget->pOSGManager()->getOsgHandler()->m_pCamera->setViewMatrixAsLookAt(osg::Vec3d(0.0, 6378137*10, 0.0), osg::Vec3d(0.0, 0.0, 0.0), osg::Vec3d(0.0, 0.0, 1.0));

    osg::ref_ptr<osg::Group> pGroup = new osg::Group;

//    auto appendearth = [](const osg::Vec3f& pos, const osg::Vec3f& scale)
//    {
//        osgEarth::ProfileOptions profileOpts;

//        //地图配置：设置缓存目录
//        osgEarth::Drivers::FileSystemCacheOptions cacheOpts;
//        std::string cacheDir = "D:/Work/OSGNewBuild/tmp2";
//        cacheOpts.rootPath() = cacheDir;

//        osgEarth::MapOptions mapOpts;
//        mapOpts.cache() = cacheOpts;
//        mapOpts.profile() = profileOpts;

//        //创建地图节点
//        osg::ref_ptr<osgEarth::Map> map = new osgEarth::Map(mapOpts);
//        osg::ref_ptr<osgEarth::MapNode> mapNode = new osgEarth::MapNode(map);

//#if 0
//        //        osgEarth::Drivers::GDALOptions gdal;
//        //        gdal.url() = "D:/earth/world.tif";
//        //        osg::ref_ptr<osgEarth::ImageLayer> layer = new osgEarth::ImageLayer("BlueMarble", gdal);
//        //        map->addLayer(layer);
//#else
//        osgEarth::Drivers::XYZOptions tileOptions;
////        tileOptions.url() = "F:/map/sc/Bing/Satellite/{z}/{x}-{y}.jpg";

//        tileOptions.url() = "http://47.241.108.186/googlemap/vt/lyrs=s&hl={lcl}&x={x}&y={y}&z={z}";
//        //                tileOptions.url() = "F:/map/sc/Bing/Satellite/{z}/{x}-{y}.jpg";
//        tileOptions.profile()->namedProfile() = ("spherical-mercator");
//        osgEarth::ImageLayerOptions imageLayeroptions = osgEarth::ImageLayerOptions("map", tileOptions);

//        // 添加一个影像图层（例如，OpenStreetMap）
//        osg::ref_ptr<osgEarth::ImageLayer> layer = new osgEarth::ImageLayer(imageLayeroptions);
//        map->addLayer(layer);
//#endif

//        osg::ref_ptr<osg::MatrixTransform > _MatrixTransform = new osg::MatrixTransform();

//        osg::Matrix matrix;
//        matrix.makeScale(scale);  // 沿 X 轴平移 5
//        _MatrixTransform->setMatrix(matrix);
//        _MatrixTransform->addChild(mapNode);

//        osg::ref_ptr<osg::MatrixTransform > _MatrixTransform2 = new osg::MatrixTransform();
//        osg::Matrix matrix2;
//        matrix2.makeTranslate(pos);
//        _MatrixTransform2->setMatrix(matrix2);
//        _MatrixTransform2->addChild(_MatrixTransform);
//        return _MatrixTransform2;
//    };
//    pGroup->addChild(appendearth(osg::Vec3(10000, 0.0f, 0.0f), osg::Vec3(1.0/6378137.0f*1000, 1.0/6378137.0f*1000, 1.0/6378137.0f*1000)));


    auto appendearth = [&](osg::ref_ptr<osgEarth::MapNode> &mapNode,const osg::Vec3f& pos)
    {
        osgEarth::ProfileOptions profileOpts;

        //地图配置：设置缓存目录
        osgEarth::Drivers::FileSystemCacheOptions cacheOpts;
        std::string cacheDir = "D:/Work/OSGNewBuild/tmp2";
        cacheOpts.rootPath() = cacheDir;

        osgEarth::MapOptions mapOpts;
        mapOpts.cache() = cacheOpts;
        mapOpts.profile() = profileOpts;
        osgEarth::MapNodeOptions options;


        // 获取地形选项
        osgEarth::TerrainOptions terrainOptions;

        // 调整 LOD 范围系数来补偿缩放
        float scale = 0.001; // 假设你的缩放比例是 0.001
        terrainOptions.verticalScale()=(1000.0);



        options.setTerrainOptions(terrainOptions);

        //创建地图节点
        osg::ref_ptr<osgEarth::Map> map = new osgEarth::Map(mapOpts);
        map->setName("_Map");
        mapNode = new osgEarth::MapNode(map,options);
        mapNode->setName("_MapNode");

#if 0 \
    //        osgEarth::Drivers::GDALOptions gdal; \
    //        gdal.url() = "D:/earth/world.tif"; \
    //        osg::ref_ptr<osgEarth::ImageLayer> layer = new osgEarth::ImageLayer("BlueMarble", gdal); \
    //        map->addLayer(layer);
#else
        osgEarth::Drivers::XYZOptions tileOptions;
        tileOptions.url() = "http://47.241.108.186/googlemap/vt/lyrs=s&hl={lcl}&x={x}&y={y}&z={z}";
        //                tileOptions.url() = "F:/map/sc/Bing/Satellite/{z}/{x}-{y}.jpg";
        tileOptions.profile()->namedProfile() = ("spherical-mercator");
        osgEarth::ImageLayerOptions imageLayeroptions = osgEarth::ImageLayerOptions("map", tileOptions);

        // 添加一个影像图层（例如，OpenStreetMap）
        osg::ref_ptr<osgEarth::ImageLayer> layer = new osgEarth::ImageLayer(imageLayeroptions);
        map->addLayer(layer);
#endif
        osg::BoundingSphere bs = mapNode->getBound();
        double radius=bs.radius();
        double diameter_m = (radius*2)/100.0f;
        double diameter_x_coordinates = PRASE_M_TO_COORDINATES * diameter_m;
        std::cout.precision(17);
        double fscale3 = 1.0;//(diameter_x_coordinates)  / diameter_m * 100;
        std::cout<<"++++++++  earth rdaius   "<<radius<<" "<<" "<<fscale3<<std::endl;
        osg::Matrix matrix;
        matrix.makeScale(osg::Vec3d(fscale3,fscale3,fscale3));
        osg::ref_ptr<osg::MatrixTransform > _MatrixTransform = new osg::MatrixTransform();
        _MatrixTransform->setMatrix(matrix);
        _MatrixTransform->addChild(mapNode);
        _MatrixTransform->setName("_MapNode_Transform_scale");


        osg::ref_ptr<osg::MatrixTransform > _MatrixTransform2 = new osg::MatrixTransform();
        osg::Matrix matrix2;
        matrix2.makeTranslate(pos);
        _MatrixTransform2->setMatrix(matrix2);
        _MatrixTransform2->addChild(_MatrixTransform);
        _MatrixTransform2->setName("_MapNode_Transform_pos");
        return _MatrixTransform2;
    };
    //            nodeGroupAppendNode(appendearth(osg::Vec3(this->_planet_coordinates_radius, 0.0f, 0.0f)));

    osg::ref_ptr<osgEarth::MapNode> m_pMapNode;
    pGroup->addChild(appendearth(m_pMapNode, osg::Vec3(0, 0.0f, 0.0f)));

    // 添加瓦片加载状态显示
    osg::Camera* hudCamera = createHUDCamera(0, 1024, 0, 768);
//    osgText::Text* statusText = createText(osg::Vec3(10, 80, 0), "Loading tiles...", 15);
//    statusText->setUpdateCallback(new TileLoadingStatusCallback());

    GraphicUtil::TextNode *pText = new GraphicUtil::TextNode("",osg::Vec4(1.0,1.0,1.0,1.0),15,osg::Vec3(10, 80, 0));
    pText->setUpdateCallback(new TileLoadingStatusCallback());
//    osg::Geode* hudGeode = new osg::Geode;
//    hudGeode->addDrawable(statusText);
    hudCamera->addChild(pText);
    pGroup->addChild(hudCamera);
//    // 设置默认的光照
//    osg::Light* light = new osg::Light;
//    light->setPosition(osg::Vec4(5.0f, 5.0f, 5.0f, 1.0f));
//    light->setAmbient(osg::Vec4(0.2f, 0.2f, 0.2f, 1.0f));
//    light->setDiffuse(osg::Vec4(0.8f, 0.8f, 0.8f, 1.0f));
//    light->setSpecular(osg::Vec4(1.0f, 1.0f, 1.0f, 1.0f));

//    osg::LightSource* lightSource = new osg::LightSource;
//    lightSource->setLight(light);
//    pGroup->addChild(lightSource);



    //解决Lines or Annotations (FeatureNode, etc.) 不被渲染的问题
    osgEarth::GLUtils::setGlobalDefaults(m_pModelWidget->pOSGManager()->getOsgHandler()->m_pCamera->getOrCreateStateSet());

//    m_pModelWidget->pOSGManager()->getModelSenceData()->HideGroundScene(false);
    m_pModelWidget->pOSGManager()->getOsgHandler()->m_pCamera->setClearColor(osg::Vec4(0.0, 0.0, 0.0, 0.5f));
    m_pModelWidget->pOSGManager()->getModelSenceData()->addNode(pGroup);

}

MainWindow::~MainWindow()
{
    delete ui;
}
#else




#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "widget3d/QtOsgWidget.h"
#include "widget3d/OSGManager.h"
#include "widget3d/ModelSceneData.h"
#include <osg/Group>
#include <osg/LOD>
#include <osg/Geode>
#include <osg/Geometry>
#include <osg/Texture2D>
#include <osg/MatrixTransform>
#include <osgDB/ReadFile>
#include <osgViewer/Viewer>
#include <osgGA/TrackballManipulator>
#include <osg/PagedLOD>
#include <osg/NodeCallback>
#include <osg/Camera>
#include <osg/CullStack>
#include <osg/CullSettings>
#include <osgText/Text>
#include <osg/Material>
#include <osg/Timer>
#include <osg/Point>
#include <osgUtil/CullVisitor>
#include <string>
#include <vector>
#include <map>
#include <mutex>
#include <thread>
#include <queue>
#include <condition_variable>
#include <memory>
#include <algorithm>
#include <cmath>
#include <osg/ComputeBoundsVisitor>
#include <osg/OcclusionQueryNode>
#include <osg/PolygonMode>
#include <osgEarth/MapNode>
#include <osgEarth/Map>
#include <array>
#include <osgEarth/TileKey>

#define EARTH_RADIUS_PHYSICS_M (6378137.0f)

#define EARTH_RADIUS_COORDNATE (10)

#define PARSE_COORDNATE_TO_PHYSICS_M(COORDNATE_RADIUS)   ((COORDNATE_RADIUS) * (EARTH_RADIUS_PHYSICS_M / EARTH_RADIUS_COORDNATE))

#define PARSE_PHYSICS_M_TO_COORDNATE(PHYSICS_M_RADIUS)   ((PHYSICS_M_RADIUS) * (EARTH_RADIUS_COORDNATE / EARTH_RADIUS_PHYSICS_M))

#define MERCATOR_MAX (85.0511)

#define SHOW_DEBUG_GRID_MODE
//#define SHOW_DEBUG_SHOW_TEXT
#define SHOW_DEBUG_SHOW_LONLAT_LINE
#define SHOW_DEBUG_SHOW_LONLAT_LINE_EX

#define ZOOM_MAX (50.0)
#define ZOOM_MIN (0.001)
//const osgEarth::Profile *_Profile = osgEarth::Profile::create(osgEarth::ProfileOptions("spherical-mercator"));
const osgEarth::Profile *_Profile = osgEarth::Profile::create(osgEarth::ProfileOptions("global-geodetic"));

// 前向声明
class SphereTile;
class TileManager;
class EarthModel;
class IntersectionMarker;
// 瓦片坐标结构
struct TileKey {
    osgEarth::TileKey m_tileKey;
    bool operator<(const TileKey& other) const
    {
        return m_tileKey < other.m_tileKey;
    }

    bool operator==(const TileKey& other) const {
        return m_tileKey == other.m_tileKey;
    }

    // 获取父瓦片的坐标
    TileKey getParent() const {
        if (m_tileKey.getLOD() == 0) return *this;  // 已经是最顶层
        return TileKey{m_tileKey.createParentKey()};
    }

    // 获取子瓦片的坐标
    std::vector<TileKey> getChildren() const {
        return {TileKey{m_tileKey.createChildKey(0)},
            TileKey{m_tileKey.createChildKey(1)},
            TileKey{m_tileKey.createChildKey(2)},
            TileKey{m_tileKey.createChildKey(3)}
        };
    }

    // 获取瓦片的四个角点经纬度坐标
    std::vector<std::pair<double, double>> getCornerCoordinates() const {
        double minLon, maxLon, minLat, maxLat;
        getExtent(minLon, maxLon, minLat, maxLat);

        return {
            std::make_pair(minLon, maxLat),  // 左上角
            std::make_pair(maxLon, maxLat),  // 右上角
            std::make_pair(minLon, minLat),  // 左下角
            std::make_pair(maxLon, minLat)   // 右下角
        };
    }

    // 获取瓦片的经纬度范围
    void getExtent(double& minLon, double& maxLon, double& minLat, double& maxLat) const {
        // 使用 osgEarth::TileKey 的 getExtent() 方法获取瓦片范围
        //        const osgEarth::GeoExtent& extent = m_tileKey.getExtent();

        //        // 获取经度范围 (通常是 -180 到 180)
        //        minLon = extent.xMin();
        //        maxLon = extent.xMax();

        //        // 获取纬度范围
        //        // 注意：osgEarth 中 y 坐标可能是反向的，所以需要确保 minLat < maxLat
        //        minLat = std::min(extent.yMin(), extent.yMax());
        //        maxLat = std::max(extent.yMin(), extent.yMax());

        int numTilesAtLevel = 1 << m_tileKey.getLOD();

        // 经度范围 (-180 到 180)
        minLon = -180.0 + (m_tileKey.getTileX() * 360.0 / numTilesAtLevel);
        maxLon = -180.0 + ((m_tileKey.getTileX() + 1) * 360.0 / numTilesAtLevel);

        // 将瓦片的y坐标转换为归一化的墨卡托坐标 (0到1)
        double minY = static_cast<double>(m_tileKey.getTileY()) / numTilesAtLevel;
        double maxY = static_cast<double>(m_tileKey.getTileY() + 1) / numTilesAtLevel;

        // 将归一化的墨卡托坐标转换为纬度
        // 使用墨卡托反投影公式: lat = arctan(sinh(π * (1 - 2y))) * 180/π
        minLat = atan(sinh(M_PI * (1.0 - 2.0 * maxY))) * 180.0 / M_PI;  // 注意：y坐标是反的
        maxLat = atan(sinh(M_PI * (1.0 - 2.0 * minY))) * 180.0 / M_PI;

        // 限制在有效范围内
        minLat = std::max(minLat, -MERCATOR_MAX);
        maxLat = std::min(maxLat, MERCATOR_MAX);
    }

    // 获取瓦片的中心经纬度
    void getCenter(double& lon, double& lat) const {
        double minLon, maxLon, minLat, maxLat;
        getExtent(minLon, maxLon, minLat, maxLat);
        lon = (minLon + maxLon) * 0.5;
        lat = (minLat + maxLat) * 0.5;
    }

    std::string toString() const {
        return "L" + std::to_string(m_tileKey.getLOD()) + "_X" + std::to_string(m_tileKey.getTileX()) + "_Y" + std::to_string(m_tileKey.getTileY());
    }


    std::string toString_ex() const {
        double minLon; double maxLon; double minLat; double maxLat;
        double lon; double lat;
        getExtent(minLon, maxLon, minLat, maxLat);
        getCenter(lon,lat);
        QString str = QString("%1_%2_%3\nlonlat:[%4,%5]\nLon_Range:[%6~%7]\nLat_Range:[%8~%9]").arg(m_tileKey.getLOD())
                          .arg(m_tileKey.getTileX())
                          .arg(m_tileKey.getTileY())
                          .arg(lon)
                          .arg(lat)
                          .arg(minLon)
                          .arg(maxLon)
                          .arg(minLat)
                          .arg(maxLat);
        return str.toStdString();
    }

    void printf() const
    {
        std::cout<<toString()<<std::endl;
    }

    // 经纬度转瓦片坐标
    static TileKey fromLonLat(double lon, double lat, int level) {
        // 确保经度在 -180 到 180 之间
        lon = fmod(lon + 180.0, 360.0);
        if (lon < 0) lon += 360.0;

        // 确保纬度在有效范围内
        lat = std::max(-MERCATOR_MAX, std::min(MERCATOR_MAX, lat));

        // 计算瓦片总数
        int n = 1 << level;

        // 计算x坐标
        int x = static_cast<int>((lon / 360.0) * n);

        // 计算y坐标（使用Web墨卡托投影）
        double latRad = lat * M_PI / 180.0;
        double y = 0.5 - log(tan(M_PI/4 + latRad/2)) / (2 * M_PI);
        int tileY = static_cast<int>(y * n);

        // 确保坐标在有效范围内
        x = std::max(0, std::min(n - 1, x));
        tileY = std::max(0, std::min(n - 1, tileY));

        return TileKey{osgEarth::TileKey(level, x, tileY,_Profile)};
    }
};

// 瓦片优先级结构
struct TilePriority {
    TileKey key;
    float priority;  // 优先级值，越小越优先

    bool operator<(const TilePriority& other) const {
        return priority < other.priority;
    }
};

// 瓦片缓存项
struct TileCacheEntry {
    osg::ref_ptr<osg::Texture2D> texture;
    osg::Timer_t lastUsed;  // 最后使用时间
    TileCacheEntry(){};
    TileCacheEntry(osg::Texture2D* tex) : texture(tex), lastUsed(osg::Timer::instance()->tick()) {}

    void updateLastUsed() {
        lastUsed = osg::Timer::instance()->tick();
    }
};

// 瓦片管理器类
class TileManager : public osg::Referenced {
public:
    TileManager(const std::string& tilesetPath, size_t maxCacheSize = 1000)
        : _tilesetPath(tilesetPath), _maxCacheSize(maxCacheSize), _running(true),
        _viewLon(0.0),_viewLat(0.0), _viewDistance(1.0), _viewLevel(0) {
        // 启动瓦片加载线程
        _loadThread = std::thread(&TileManager::loadThreadFunc, this);
    }

    ~TileManager() {
        // 停止加载线程
        {
            std::lock_guard<std::mutex> lock(_mutex);
            _running = false;
        }
        _condition.notify_all();
        if (_loadThread.joinable()) {
            _loadThread.join();
        }
    }

    // 请求加载瓦片
    void requestTile(const TileKey& key)
    {
#ifndef SHOW_DEBUG_GRID_MODE
        std::lock_guard<std::mutex> lock(_mutex);

        // 检查瓦片是否已经在队列中或已加载
        if (_pendingTiles.find(key) != _pendingTiles.end() ||
            _tileCache.find(key) != _tileCache.end()) {
            return;
        }

        _pendingTiles.insert(key);
        _priorityQueue.push_back(TilePriority{key, 10.0f});  // 默认低优先级
        std::sort(_priorityQueue.begin(), _priorityQueue.end());  // 按优先级排序
        _condition.notify_one();
#endif
    }

    // 获取已加载的瓦片
    osg::Texture2D* getTile(const TileKey& key) {
        std::lock_guard<std::mutex> lock(_mutex);

        // 尝试获取请求的瓦片
        auto it = _tileCache.find(key);
        if (it != _tileCache.end()) {
            it->second.updateLastUsed();
            return it->second.texture.get();
        }

        // 如果没有找到，尝试获取父瓦片
        TileKey parentKey = key;
        while (parentKey.m_tileKey.getLOD() > 0) {
            parentKey = parentKey.getParent();
            it = _tileCache.find(parentKey);
            if (it != _tileCache.end()) {
                it->second.updateLastUsed();
                return it->second.texture.get();
            }
        }

        return nullptr;
    }



    static osg::Vec3d getBaseCoordinatesToPlanetCoordinates(const osg::Vec3d &src_pt)
    {
        osg::Vec3d dst_pt = src_pt;
        ModelSceneData * pModelSceneData = dynamic_cast<ModelSceneData*>(OSGHandler::getInstance().m_pSenceData);
        if(pModelSceneData)
        {
            osg::ref_ptr<osg::MatrixTransform> pBaseMatrixTransform =  dynamic_cast<osg::MatrixTransform*>(pModelSceneData->getTransRoot()->asTransform());
            if(pBaseMatrixTransform)
            {
                osg::Matrix worldMatrix = pBaseMatrixTransform->getMatrix();
                dst_pt = dst_pt * osg::Matrix::inverse(worldMatrix);
            }
        }
        return dst_pt;
    }

    static osg::Vec3d getPlanetCoordinatesToBaseCoordinates(const osg::Vec3d &src_pt)
    {
        osg::Vec3d dst_pt = src_pt;
        ModelSceneData * pModelSceneData = dynamic_cast<ModelSceneData*>(OSGHandler::getInstance().m_pSenceData);
        if(pModelSceneData)
        {
            osg::ref_ptr<osg::MatrixTransform> pBaseMatrixTransform =  dynamic_cast<osg::MatrixTransform*>(pModelSceneData->getTransRoot()->asTransform());
            if(pBaseMatrixTransform)
            {
                osg::Matrix worldMatrix = pBaseMatrixTransform->getMatrix();
                dst_pt = dst_pt * worldMatrix;
            }
        }
        return dst_pt;
    }

    osg::Vec3d get_intersection_point(osg::Vec3d eye,osg::Vec3d center = osg::Vec3d(0,0,0))
    {
        osg::Vec3d intersection  = eye;
        // 计算视点到地球中心的距离
        double radius = EARTH_RADIUS_COORDNATE;
        double eyeDistance = eye.length();
        // 如果视点在地球内部，直接使用视点坐标
        if (eyeDistance <= radius)
        {
            osg::Vec3d direction = center - eye;
            direction.normalize();
            // Extend the line by a small factor
            eye += direction * (radius - eyeDistance + 0.1);
        }

        // 计算视点到地球中心的单位向量（视线方向）
        osg::Vec3d direction = -eye;
        direction.normalize();

        // 计算视线与球面的交点
        double b = 2.0 * (eye * direction);
        double c = eye * eye - radius * radius;
        double discriminant = b * b - 4.0 * c;

        // 如果判别式小于0，没有交点
        if (discriminant < 0)
        {
            return intersection;
        }

        // 计算交点参数t (选择较小的正值，即第一个交点)
        double t = (-b - sqrt(discriminant)) / 2.0;
        if (t < 0)
        {
            t = (-b + sqrt(discriminant)) / 2.0; // 如果第一个解是负的，使用第二个解
        }

        // 如果t仍然是负的，表示视线背离球体
        if (t < 0)
        {
            return intersection;
        }
        // 计算交点坐标
        intersection = eye + direction * t;

        return getBaseCoordinatesToPlanetCoordinates(intersection);
    }
    // 笛卡尔坐标转球面坐标
    void cartesianToSpherical(osg::Vec3d pt, double& lon, double& lat)
    {
        // 计算交点坐标
        const double& ix = pt.x();
        const double& iy = pt.y();
        const double& iz = pt.z();

        // 计算交点的经纬度
        const double& r = pt.length();
        lat = asin(iz / r) * 180.0 / M_PI;
        lon = atan2(iy, ix) * 180.0 / M_PI;

        // Normalize longitude to be within -180 to 180 degrees
        if (lon > 180.0)
        {
            lon -= 360.0;
        }
        else if (lon < -180.0)
        {
            lon += 360.0;
        }

        // Debug output
        //        std::cout << "Intersection: [" << ix << ", " << iy << ", " << iz << "] "
        //                  << "Lon/Lat: [" << lon << ", " << lat << "]" << std::endl;
    }


    // 更新视点信息
    std::tuple<osg::Vec3d, osg::Vec2d> updateViewpoint(osg::Vec3d eye, double distanceToSurface) {
        std::lock_guard<std::mutex> lock(_mutex);
        m_intersection = this->get_intersection_point(eye);
        double lon, lat;
        this->cartesianToSpherical(m_intersection, lon, lat);

        _viewLon = lon;
        _viewLat = lat;
        _viewDistance = PARSE_COORDNATE_TO_PHYSICS_M(distanceToSurface + EARTH_RADIUS_COORDNATE);

        // 根据距离计算合适的层级
        _viewLevel = calculateViewLevel(distanceToSurface);
        return std::make_tuple(m_intersection,osg::Vec2d(lon,lat));
    }

    // 更新视点信息
    void updateViewpoint(double lon, double lat, double distance) {
        std::lock_guard<std::mutex> lock(_mutex);
        _viewLon = lon;
        _viewLat = lat;
        _viewDistance = PARSE_COORDNATE_TO_PHYSICS_M(distance + EARTH_RADIUS_COORDNATE);

        // 根据距离计算合适的层级
        _viewLevel = calculateViewLevel(distance);
    }

    double getViewLon(){return _viewLon;}
    double getViewLat(){return _viewLat;}

    // 预加载视点周围的瓦片
    void preloadTilesAroundViewpoint()
    {
        std::lock_guard<std::mutex> lock(_mutex);

        // 计算视点所在的瓦片
        int numTilesAtLevel = 1 << _viewLevel;
        int tileX = static_cast<int>(((_viewLon + 180.0) / 360.0) * numTilesAtLevel);

        // 计算纬度的墨卡托投影
        double latRad = _viewLat * M_PI / 180.0;
        double mercY = 0.5 - log(tan(M_PI/4 + latRad/2)) / (2 * M_PI);
        int tileY = static_cast<int>(mercY * numTilesAtLevel);

        // 确保坐标在有效范围内
        tileX = std::max(0, std::min(numTilesAtLevel - 1, tileX));
        tileY = std::max(0, std::min(numTilesAtLevel - 1, tileY));

        TileKey centerTile{osgEarth::TileKey(_viewLevel, tileX, tileY,_Profile)};

        // 预加载中心瓦片及其周围的瓦片
        preloadTileWithPriority(centerTile, 0.0f);  // 中心瓦片优先级最高

        // 预加载周围的瓦片（3x3网格）
        for (int y = -1; y <= 1; ++y)
        {
            for (int x = -1; x <= 1; ++x)
            {
                if (x == 0 && y == 0) continue;  // 跳过中心瓦片

                int nx = tileX + x;
                int ny = tileY + y;

                // 检查边界
                if (nx >= 0 && nx < numTilesAtLevel && ny >= 0 && ny < numTilesAtLevel)
                {
                    TileKey neighborTile{osgEarth::TileKey(_viewLevel, nx, ny,_Profile)};
                    float distance = sqrt(x*x + y*y);  // 到中心的距离
                    preloadTileWithPriority(neighborTile, distance);
                }
            }
        }

        // 预加载父瓦片（用于远处）
        TileKey parentTile = centerTile;
        for (int level = _viewLevel - 1; level >= 0; --level) {
            parentTile = parentTile.getParent();
            preloadTileWithPriority(parentTile, _viewLevel - level);
        }

        // 预加载子瓦片（用于近处）
        if (_viewLevel < 18) {
            std::vector<TileKey> children = centerTile.getChildren();
            for (const auto& child : children) {
                preloadTileWithPriority(child, 1.0f);
            }
        }

        // 通知加载线程
        _condition.notify_one();
    }

    // 根据优先级预加载瓦片
    void preloadTileWithPriority(const TileKey& key, float priority)
    {
#ifndef SHOW_DEBUG_GRID_MODE
        // 检查瓦片是否已经在队列中或已加载
        if (_pendingTiles.find(key) != _pendingTiles.end() ||
            _tileCache.find(key) != _tileCache.end()) {
            return;
        }
        _pendingTiles.insert(key);
        _priorityQueue.push_back(TilePriority{key, priority});
#endif
    }

    // 放大一个层级
    void zoomIn() {
        //        std::lock_guard<std::mutex> lock(_mutex);
        _viewLevel = std::min(18, _viewLevel + 1);
        preloadTilesAroundViewpoint();
    }

    // 缩小一个层级
    void zoomOut() {
        //std::lock_guard<std::mutex> lock(_mutex);
        _viewLevel = std::max(0, _viewLevel - 1);
        preloadTilesAroundViewpoint();
    }

    // 获取当前视图层级
    int getViewLevel() const {
        std::lock_guard<std::mutex> lock(_mutex);
        return _viewLevel;
    }

    double getViewDistance() const {
        std::lock_guard<std::mutex> lock(_mutex);
        return _viewDistance;
    }

    // 获取待加载瓦片数量
    int getPendingTileCount() const {
        std::lock_guard<std::mutex> lock(_mutex);
        return _pendingTiles.size();
    }

    // 获取已缓存瓦片数量
    int getCachedTileCount() const {
        std::lock_guard<std::mutex> lock(_mutex);
        return _tileCache.size();
    }

    void setwireframe(bool bwireframe){wireframe = bwireframe;};
    bool getwireframe(){return wireframe;};

private:
    // 瓦片加载线程函数
    void loadThreadFunc() {
        while (true) {
            TileKey keyToLoad;

            {
                std::unique_lock<std::mutex> lock(_mutex);

                // 等待有瓦片需要加载或线程需要退出
                _condition.wait(lock, [this]() {
                    return !_running || !_priorityQueue.empty();
                });

                if (!_running) {
                    break;  // 线程退出
                }

                // 获取优先级最高的瓦片
                if (!_priorityQueue.empty()) {
                    keyToLoad = _priorityQueue.front().key;
                    _priorityQueue.erase(_priorityQueue.begin());
                }
            }

            // 加载瓦片
            osg::ref_ptr<osg::Texture2D> texture = loadTileTexture(keyToLoad);

            {
                std::lock_guard<std::mutex> lock(_mutex);

                // 从待加载队列中移除
                _pendingTiles.erase(keyToLoad);

                // 如果加载成功，添加到缓存
                if (texture.valid()) {
                    _tileCache[keyToLoad] = TileCacheEntry(texture.get());

                    // 如果缓存超过最大大小，移除最旧的瓦片
                    if (_tileCache.size() > _maxCacheSize) {
                        cleanupCache();
                    }
                }
            }
        }
    }
public:
    // 加载瓦片纹理
    osg::Texture2D* loadTileTexture(const TileKey& key) {
        // 构建瓦片文件路径

        std::string suffix = ".jpg";
        //        std::string suffix = ".png";
        std::string tilePath = _tilesetPath + "/" +
                               std::to_string(key.m_tileKey.getLOD()) + "/" +
                               std::to_string(key.m_tileKey.getTileX()) + "-" +
                               std::to_string(key.m_tileKey.getTileY()) + suffix;

        // 尝试加载图像
        osg::ref_ptr<osg::Image> image = osgDB::readImageFile(tilePath);

        // 如果加载失败，尝试其他扩展名
        if (!image) {
            tilePath = _tilesetPath + "/" +
                       std::to_string(key.m_tileKey.getLOD()) + "/" +
                       std::to_string(key.m_tileKey.getTileX()) + "-" +
                       std::to_string(key.m_tileKey.getTileY()) + suffix;
            image = osgDB::readImageFile(tilePath);
        }

        // 如果仍然失败，返回空
        if (!image) {
            return nullptr;
        }

        // 创建纹理
        osg::Texture2D* texture = new osg::Texture2D(image);
        texture->setWrap(osg::Texture::WRAP_S, osg::Texture::CLAMP_TO_EDGE);
        texture->setWrap(osg::Texture::WRAP_T, osg::Texture::CLAMP_TO_EDGE);
        texture->setFilter(osg::Texture::MIN_FILTER, osg::Texture::LINEAR_MIPMAP_LINEAR);
        texture->setFilter(osg::Texture::MAG_FILTER, osg::Texture::LINEAR);
        texture->setMaxAnisotropy(16.0f);  // 提高倾斜视角的质量

        return texture;
    }
private:
    // 清理缓存，移除最旧的瓦片
    void cleanupCache() {
        // 找到最旧的瓦片
        auto oldest = _tileCache.begin();
        for (auto it = _tileCache.begin(); it != _tileCache.end(); ++it) {
            if (it->second.lastUsed < oldest->second.lastUsed) {
                oldest = it;
            }
        }

        // 移除最旧的瓦片
        if (oldest != _tileCache.end()) {
            _tileCache.erase(oldest);
        }
    }

    // 根据距离计算合适的层级
    int calculateViewLevel(double distance)
    {
        // 直接使用传入的距离值，不再转换为物理距离或地球半径的倍数
        // 设置距离范围和对应的层级
        // 距离范围：0.001 (接近地表) 到 50.0 (远离地球)
        // 层级范围：18 (最近) 到 1 (最远)

        // 确保距离在有效范围内
        distance = std::max(ZOOM_MIN, std::min(ZOOM_MAX, distance));

        // 使用简单的分段函数计算层级
        int level;

        if (distance < 0.1)
        {
            // 非常近 (0.001-0.1): 层级 18-16
            level = 18 - static_cast<int>((distance - 0.001) / 0.099 * 2);
        }
        else if (distance < 1.0)
        {
            // 近 (0.1-1.0): 层级 16-13
            level = 16 - static_cast<int>((distance - 0.1) / 0.9 * 3);
        }
        else if (distance < 5.0)
        {
            // 中等 (1.0-5.0): 层级 13-9
            level = 13 - static_cast<int>((distance - 1.0) / 4.0 * 4);
        }
        else if (distance < 10.0)
        {
            // 远 (5.0-10.0): 层级 9-6
            level = 9 - static_cast<int>((distance - 5.0) / 5.0 * 3);
        }
        else if (distance < 20.0)
        {
            // 很远 (10.0-20.0): 层级 6-3
            level = 6 - static_cast<int>((distance - 10.0) / 10.0 * 3);
        }
        else
        {
            // 非常远 (20.0-50.0): 层级 3-1
            level = 3 - static_cast<int>((distance - 20.0) / 30.0 * 2);
        }

        // 使用静态变量记录上一次的层级值，实现平滑过渡
        static int lastLevel = level;

        // 如果层级变化不超过1，直接使用新层级
        // 否则，向上一次的层级靠近1个单位
        if (abs(level - lastLevel) <= 1)
        {
            lastLevel = level;
        }
        else
        {
            lastLevel += (level > lastLevel) ? 1 : -1;
        }

        int nowlevel = std::max(1, std::min(18, lastLevel));
        // 调试输出
        if(_viewLevel != nowlevel)
        {
            std::cout.precision(6);
            std::cout << "Distance: " << distance
                      << " Raw Level: " << level
                      << " Smoothed: " << lastLevel << std::endl;
        }
        return nowlevel;
    }

    std::string _tilesetPath;
    size_t _maxCacheSize;
    bool _running;
    std::thread _loadThread;
    mutable std::mutex _mutex;
    std::condition_variable _condition;
    std::set<TileKey> _pendingTiles;
    std::vector<TilePriority> _priorityQueue;
    std::map<TileKey, TileCacheEntry> _tileCache;

    bool wireframe = false;

    // 视点信息
    double _viewLon;
    double _viewLat;
    double _viewDistance;
    int _viewLevel;
    osg::Vec3d m_intersection;

};

// 球面瓦片类
class SphereTile : public osg::Group {
public:
    SphereTile(osg::ref_ptr<TileManager> tileManager, const TileKey& key, float radius)
        : _tileManager(tileManager), _key(key), _radius(radius),
        _textureReady(false), _childvisible(true), _visible(true),
        _showGrid(true)  // 默认显示经纬线
    {
        // 创建几何体
        _geode = new osg::Geode();

        oqn = new osg::OcclusionQueryNode;
        oqn->setVisibilityThreshold(1); // 设置可见像素数的阈值
        oqn->setQueryFrameCount(1);
        oqn->addChild(_geode);
        this->addChild(oqn);

        _childgeodes = new osg::Group();
        this->addChild(_childgeodes);


        // 创建球面几何体
        createGeometry();

#ifdef SHOW_DEBUG_SHOW_LONLAT_LINE
        // 创建经纬线
        createGridLines();
#endif

#ifdef SHOW_DEBUG_SHOW_TEXT
        // 创建瓦片标签
        createTileLabel();
#endif

#ifndef SHOW_DEBUG_GRID_MODE
        // 请求加载瓦片
        _tileManager->requestTile(_key);

#endif

        // 设置更新回调
        this->setUpdateCallback(new TileUpdateCallback(this));
    }

    // 获取瓦片坐标
    const TileKey& getKey() const { return _key; }

    // 创建子瓦片
    void createChildTiles() {
        if (_childgeodes->getNumChildren() != 0) return;

        // 获取子瓦片坐标
        std::vector<TileKey> children = _key.getChildren();

        // 创建子瓦片
        for (const auto& childKey : children) {
            _childgeodes->addChild(new SphereTile(_tileManager, childKey, _radius));
        }
    }

    // 设置可见性
    void setVisible(bool visible)
    {
        if (_visible != visible)
        {
            _visible = visible;
            _geode->setNodeMask(_visible ? ~0u : 0);
            if (_gridGeode.valid()) {
                _gridGeode->setNodeMask(_visible && _showGrid ? ~0u : 0);
            }
            if (_tileLabel.valid()) {
                _tileLabel->setNodeMask(_visible ? ~0u : 0);
            }
            //            if(!visible)
            //            {
            //                setChildsVisible(visible);
            //            }
        }
    }

    void setChildsVisible(bool visible)
    {
        if (_childvisible != visible)
        {
            _childvisible = visible;
            for(int i = 0; i < _childgeodes->getNumChildren();i++)
            {
                SphereTile* pChildSphereTile = dynamic_cast<SphereTile*>(_childgeodes->getChild(i));
                if(pChildSphereTile)
                {
                    pChildSphereTile->setVisible(_childvisible);
                }
            }
        }
    }

    // 是否可见
    bool isVisible() const {
        return _visible;
    }

    bool isTileVisiable() const
    {
        return oqn->getPassed();
    }

    bool isChildsVisible() const {
        return _childvisible;
    }

    bool isChildsCreate() const {
        return _childgeodes->getNumChildren() ? true : false;
    }

    osg::ref_ptr<osg::Group> getChildgeodes() const
    {
        return _childgeodes;
    }

    // 设置是否显示经纬线
    void setShowGrid(bool show) {
        if (_showGrid != show) {
            _showGrid = show;
            if (_gridGeode.valid()) {
                _gridGeode->setNodeMask(_visible && _showGrid ? ~0u : 0);
            }
        }
    }

    // 是否显示经纬线
    bool isShowGrid() const {
        return _showGrid;
    }

private:
    // 瓦片更新回调
    class TileUpdateCallback : public osg::NodeCallback {
    public:
        TileUpdateCallback(SphereTile* tile) : _tile(tile) {}

        virtual void operator()(osg::Node* node, osg::NodeVisitor* nv) {

#ifndef SHOW_DEBUG_GRID_MODE
            // 检查纹理是否已加载
            if (!_tile->_textureReady) {
                // 尝试获取纹理
                osg::Texture2D* texture = _tile->_tileManager->loadTileTexture(_tile->_key);
                if (texture) {
                    // 应用纹理
                    _tile->applyTexture(texture);
                    _tile->_textureReady = true;
                }
            }
#endif
            if (_tile->_tileManager->getwireframe()) {

                osg::StateSet* stateSet = _tile->getOrCreateStateSet();
                osg::ref_ptr<osg::PolygonMode> polygonMode = new osg::PolygonMode(
                    osg::PolygonMode::FRONT_AND_BACK, osg::PolygonMode::LINE);
                stateSet->setAttributeAndModes(polygonMode, osg::StateAttribute::ON);
            }
            else
            {
                osg::StateSet* stateSet = _tile->getOrCreateStateSet();

                osg::ref_ptr<osg::PolygonMode> polygonMode = new osg::PolygonMode(
                    osg::PolygonMode::FRONT, osg::PolygonMode::FILL);
                stateSet->setAttributeAndModes(polygonMode, osg::StateAttribute::ON);
            }

            // 继续遍历
            traverse(node, nv);
        }

    private:
        SphereTile* _tile;
    };

    // 根据瓦片层级和位置生成颜色
    osg::Vec4 generateTileColor() const {
        // 基础色相值，基于瓦片的x和y坐标
        float hue = fmod((_key.m_tileKey.getTileX() * 0.1f + _key.m_tileKey.getTileY() * 0.15f), 1.0f);

        // 饱和度基于层级，层级越高饱和度越低
        float saturation = 1.0f - (_key.m_tileKey.getLOD() * 0.05f);
        saturation = std::max(0.3f, saturation);

        // 亮度基于层级，层级越高亮度越高
        float value = 0.5f + (_key.m_tileKey.getLOD() * 0.03f);
        value = std::min(0.9f, value);

        // HSV转RGB
        float h = hue * 6.0f;
        float c = value * saturation;
        float x = c * (1.0f - fabs(fmod(h, 2.0f) - 1.0f));
        float m = value - c;

        float r = 0.0f, g = 0.0f, b = 0.0f;
        if(h < 1.0f)      { r = c; g = x; b = 0.0f; }
        else if(h < 2.0f) { r = x; g = c; b = 0.0f; }
        else if(h < 3.0f) { r = 0.0f; g = c; b = x; }
        else if(h < 4.0f) { r = 0.0f; g = x; b = c; }
        else if(h < 5.0f) { r = x; g = 0.0f; b = c; }
        else              { r = c; g = 0.0f; b = x; }

        return osg::Vec4(r + m, g + m, b + m, 0.8f);
    }

    // 创建球面几何体
    void createGeometry() {
        // 获取瓦片的经纬度范围
        double minLon, maxLon, minLat, maxLat;
        _key.getExtent(minLon, maxLon, minLat, maxLat);


        //        osg::Vec3d centerWorld;
        //        osgEarth::GeoPoint centroid;
        //        _key.m_tileKey.getExtent().getCentroid( centroid );
        //        centroid.toWorld( centerWorld );

        //        osg::Matrix world2local, local2world;
        //        centroid.createWorldToLocal( world2local );
        //        local2world.invert( world2local );

        // 转换为弧度
        double minLonRad = minLon * M_PI / 180.0;
        double maxLonRad = maxLon * M_PI / 180.0;
        double minLatRad = minLat * M_PI / 180.0;
        double maxLatRad = maxLat * M_PI / 180.0;

        // 创建几何体
        osg::Geometry* geometry = new osg::Geometry();

        // 设置顶点数组
        int segments = 16;  // 每个瓦片的分段数
        osg::Vec3Array* vertices = new osg::Vec3Array();
        osg::Vec2Array* texCoords = new osg::Vec2Array();
        osg::Vec3Array* normals = new osg::Vec3Array();

        vertices->reserve(segments*segments);
        texCoords->reserve(segments*segments);
        normals->reserve(segments*segments);
        // 生成顶点
        for (int y = 0; y <= segments; ++y) {
            for (int x = 0; x <= segments; ++x) {
                // 计算当前经纬度
                double lon = minLonRad + (maxLonRad - minLonRad) * x / segments;
                double lat = minLatRad + (maxLatRad - minLatRad) * y / segments;

                // 计算球面坐标
                double cosLat = cos(lat);
                double sinLat = sin(lat);
                double cosLon = cos(lon);
                double sinLon = sin(lon);

                // 顶点位置
                osg::Vec3 position(
                    _radius * cosLat * cosLon,
                    _radius * cosLat * sinLon,
                    _radius * sinLat
                    );

                // 添加顶点
                vertices->push_back(position);

                // 纹理坐标 (0,0) 到 (1,1)
                texCoords->push_back(osg::Vec2(
                    static_cast<float>(x) / segments,
                    static_cast<float>(y) / segments
                    ));

                // 法线（从球心指向顶点）
                osg::Vec3 normal = position;
                normal.normalize();
                normals->push_back(normal);
            }
        }

        // 设置顶点数组
        geometry->setVertexArray(vertices);
        geometry->setTexCoordArray(0, texCoords);
        geometry->setNormalArray(normals);
        geometry->setNormalBinding(osg::Geometry::BIND_PER_VERTEX);


        // 启用混合以支持透明度
        // 设置材质
        osg::StateSet* stateSet = geometry->getOrCreateStateSet();
        osg::Material* material = new osg::Material();
        material->setAmbient(osg::Material::FRONT_AND_BACK, osg::Vec4(1.0, 1.0, 1.0, 1.0));
        material->setDiffuse(osg::Material::FRONT_AND_BACK, osg::Vec4(1.0, 1.0, 1.0, 1.0));
        material->setSpecular(osg::Material::FRONT_AND_BACK, osg::Vec4(0.1, 0.1, 0.1, 1.0));
        material->setShininess(osg::Material::FRONT_AND_BACK, 5.0);
        stateSet->setAttribute(material);

        osg::ref_ptr<osg::CullFace> cullface = new osg::CullFace(osg::CullFace::FRONT);
        stateSet->setAttribute(cullface.get());
        stateSet->setMode(GL_CULL_FACE, osg::StateAttribute::ON);

        stateSet->setMode(GL_LIGHTING, osg::StateAttribute::OFF);
        stateSet->setMode(GL_BLEND, osg::StateAttribute::ON);
        stateSet->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);

#ifdef SHOW_DEBUG_GRID_MODE
        // 设置颜色
        osg::Vec4Array* colors = new osg::Vec4Array();
        colors->push_back(generateTileColor());  // 为整个瓦片设置统一的颜色
        geometry->setColorArray(colors);
        geometry->setColorBinding(osg::Geometry::BIND_OVERALL);
#if 1
        //                osg::DrawElementsUShort* drawElements = new osg::DrawElementsUShort(osg::PrimitiveSet::LINE_STRIP);
        osg::DrawElementsUShort* drawElements = new osg::DrawElementsUShort(GL_TRIANGLES);
        osg::LineWidth* lineWidth = new osg::LineWidth();
        lineWidth->setWidth(1.0f);
        stateSet->setAttribute(lineWidth);
#else
        osg::DrawElementsUShort* drawElements = new osg::DrawElementsUShort(osg::PrimitiveSet::POINTS);
        osg::Point* point = new osg::Point();
        point->setSize(1.0f);
        stateSet->setAttribute(point);
#endif

#else
        osg::DrawElementsUShort* drawElements = new osg::DrawElementsUShort(GL_TRIANGLES);
#endif

        // 创建三角形索引
        for (int y = 0; y < segments; ++y) {
            for (int x = 0; x < segments; ++x) {
                // 计算当前网格的四个顶点索引
                int idx00 = y * (segments + 1) + x;
                int idx10 = y * (segments + 1) + (x + 1);
                int idx01 = (y + 1) * (segments + 1) + x;
                int idx11 = (y + 1) * (segments + 1) + (x + 1);

                // 添加两个三角形
                // 第一个三角形
                drawElements->push_back(idx00);
                drawElements->push_back(idx01);
                drawElements->push_back(idx11);

                // 第二个三角形
                drawElements->push_back(idx00);
                drawElements->push_back(idx11);
                drawElements->push_back(idx10);

            }
        }
        // 添加到几何体
        geometry->addPrimitiveSet(drawElements);


        // 添加到几何体节点
        // 输出瓦片范围信息，用于调试
        _geode->addDrawable(geometry);
    }

    // 创建经纬线
    void createGridLines() {
        // 获取瓦片的经纬度范围
        double minLon, maxLon, minLat, maxLat;
        _key.getExtent(minLon, maxLon, minLat, maxLat);

        // 输出瓦片范围信息，用于调试
        //        std::cout << "Tile " << _key.toString() << " range extent: Lon [" << minLon << ", " << maxLon
        //                  << "], Lat [" << minLat << ", " << maxLat << "]" << std::endl;

        // 创建经纬线几何体节点
        _gridGeode = new osg::Geode();
        this->addChild(_gridGeode);

        // 设置状态属性
        osg::StateSet* stateSet = _gridGeode->getOrCreateStateSet();
        stateSet->setMode(GL_LIGHTING, osg::StateAttribute::OFF);
        stateSet->setMode(GL_BLEND, osg::StateAttribute::ON);
        stateSet->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);

        // 设置线宽
        osg::LineWidth* lineWidth = new osg::LineWidth();
        lineWidth->setWidth(1.0f);
        stateSet->setAttribute(lineWidth);

        // 计算经纬线间隔（根据层级调整）
        int latStep = 1, lonStep = 1;
        if (_key.m_tileKey.getLOD() < 3)
        {
            latStep = lonStep = 10;
        }
        else if (_key.m_tileKey.getLOD() < 5)
        {
            latStep = lonStep = 5;
        }
        else if (_key.m_tileKey.getLOD() < 7)
        {
            latStep = lonStep = 2;
        }
        else
        {
            latStep = lonStep = 1;
        }

        // 计算经线的起始和结束
        int startLon = static_cast<int>(floor(minLon / lonStep)) * lonStep;
        int endLon = static_cast<int>(ceil(maxLon / lonStep)) * lonStep;

        // 创建经线
        for (int lon = startLon; lon <= endLon; lon += lonStep) {
            // 只跳过完全超出边界的线
            if (lon < minLon - 0.1 || lon > maxLon + 0.1)
            {
                continue;
            }
            // 设置颜色（本初子午线为红色，其他为蓝色）
            osg::Vec4 color = (lon == 0) ? osg::Vec4(1.0f, 0.0f, 0.0f, 0.8f) : osg::Vec4(0.0f, 0.5f, 1.0f, 0.6f);
            float width = (lon == 0) ? 2.0f : 1.0f;

#ifdef SHOW_DEBUG_SHOW_LONLAT_LINE_EX
            if(lon == 0)
#endif
            {
                addLongitudeLine(lon, minLat, maxLat, color, width);
            }
        }

        // 计算纬线的起始和结束
        int startLat = static_cast<int>(floor(minLat / latStep)) * latStep;
        int endLat = static_cast<int>(ceil(maxLat / latStep)) * latStep;

        // 创建纬线
        for (int lat = startLat; lat <= endLat; lat += latStep) {
            // 只跳过完全超出边界的线
            if (lat < minLat - 0.1 || lat > maxLat + 0.1)
            {
                continue;
            }
            // 设置颜色（赤道为黄色，其他为橙色）
            osg::Vec4 color = (lat == 0) ? osg::Vec4(1.0f, 1.0f, 0.0f, 0.8f) : osg::Vec4(1.0f, 0.5f, 0.0f, 0.6f);
            float width = (lat == 0) ? 2.0f : 1.0f;

#ifdef SHOW_DEBUG_SHOW_LONLAT_LINE_EX
            if(lat == 0)
#endif
            {
                addLatitudeLine(lat, minLon, maxLon, color, width);
            }
        }

        // 特殊处理：确保赤道和本初子午线总是被绘制（如果在范围内）
        if (minLat <= 0 && 0 <= maxLat)
        {
            addLatitudeLine(0, minLon, maxLon, osg::Vec4(1.0f, 1.0f, 0.0f, 0.8f), 2.0f);
        }

        if (minLon <= 0 && 0 <= maxLon)
        {
            addLongitudeLine(0, minLat, maxLat, osg::Vec4(1.0f, 0.0f, 0.0f, 0.8f), 2.0f);
        }

        // 确保网格节点可见
        _gridGeode->setNodeMask(_visible && _showGrid ? ~0u : 0);
    }

    // 添加经线
    void addLongitudeLine(int longitude, double minLat, double maxLat, const osg::Vec4& color, float width) {
        // 创建经线几何体
        osg::Geometry* geom = new osg::Geometry();

        // 顶点数组
        osg::Vec3Array* vertices = new osg::Vec3Array();

        // 经线从最小纬度到最大纬度
        const int segments = 50;  // 分段数
        double lonRad = longitude * M_PI / 180.0;
        double cosLon = cos(lonRad);
        double sinLon = sin(lonRad);

        for (int i = 0; i <= segments; ++i) {
            double lat = minLat + (maxLat - minLat) * i / segments;
            double latRad = lat * M_PI / 180.0;

            // 计算球面坐标
            double cosLat = cos(latRad);
            double sinLat = sin(latRad);

            // 顶点位置
            osg::Vec3 position(
                _radius * 1.001f * cosLat * cosLon,  // 略微放大半径，避免z-fighting
                _radius * 1.001f * cosLat * sinLon,
                _radius * 1.001f * sinLat
                );

            vertices->push_back(position);
        }

        // 设置顶点数组
        geom->setVertexArray(vertices);

        // 设置颜色
        osg::Vec4Array* colors = new osg::Vec4Array();
        colors->push_back(color);
        geom->setColorArray(colors);
        geom->setColorBinding(osg::Geometry::BIND_OVERALL);

        // 创建线段
        geom->addPrimitiveSet(new osg::DrawArrays(GL_LINE_STRIP, 0, vertices->size()));

        // 设置线宽
        if (longitude == 0)
        {  // 本初子午线
            osg::LineWidth* lineWidth = new osg::LineWidth();
            lineWidth->setWidth(width);
            geom->getOrCreateStateSet()->setAttribute(lineWidth);
        }

        // 添加到几何体节点
        _gridGeode->addDrawable(geom);
    }

    // 添加纬线
    void addLatitudeLine(int latitude, double minLon, double maxLon, const osg::Vec4& color, float width) {
        // 创建纬线几何体
        osg::Geometry* geom = new osg::Geometry();

        // 顶点数组
        osg::Vec3Array* vertices = new osg::Vec3Array();

        // 纬线从最小经度到最大经度
        const int segments = 50;  // 分段数
        double latRad = latitude * M_PI / 180.0;
        double cosLat = cos(latRad);
        double sinLat = sin(latRad);

        for (int i = 0; i <= segments; ++i)
        {
            double lon = minLon + (maxLon - minLon) * i / segments;
            double lonRad = lon * M_PI / 180.0;

            // 计算球面坐标
            double cosLon = cos(lonRad);
            double sinLon = sin(lonRad);

            // 顶点位置
            osg::Vec3 position(
                _radius * cosLat * cosLon,  // 略微放大半径，避免z-fighting
                _radius * cosLat * sinLon,
                _radius * sinLat
                );

            vertices->push_back(position);
        }

        // 设置顶点数组
        geom->setVertexArray(vertices);

        // 设置颜色
        osg::Vec4Array* colors = new osg::Vec4Array();
        colors->push_back(color);
        geom->setColorArray(colors);
        geom->setColorBinding(osg::Geometry::BIND_OVERALL);

        // 创建线段
        geom->addPrimitiveSet(new osg::DrawArrays(GL_LINE_STRIP, 0, vertices->size()));

        // 设置线宽
        if (latitude == 0)
        {  // 赤道
            osg::LineWidth* lineWidth = new osg::LineWidth();
            lineWidth->setWidth(width);
            geom->getOrCreateStateSet()->setAttribute(lineWidth);
        }

        // 添加到几何体节点
        _gridGeode->addDrawable(geom);
    }

    // 应用纹理
    void applyTexture(osg::Texture2D* texture)
    {
#ifdef SHOW_DEBUG_GRID_MODE
        return;
#endif
        if (!texture) return;

        // 获取状态集
        osg::StateSet* stateSet = _geode->getOrCreateStateSet();

        // 设置纹理
        stateSet->setTextureAttributeAndModes(0, texture, osg::StateAttribute::ON);
    }

    // 创建瓦片标签
    void createTileLabel() {
        // 获取瓦片的中心经纬度
        double centerLon, centerLat;
        _key.getCenter(centerLon, centerLat);

        // 将经纬度转换为球面坐标
        double lonRad = centerLon * M_PI / 180.0;
        double latRad = centerLat * M_PI / 180.0;
        double cosLat = cos(latRad);
        double sinLat = sin(latRad);
        double cosLon = cos(lonRad);
        double sinLon = sin(lonRad);

        // 计算标签位置（略微偏移以避免z-fighting）
        osg::Vec3 position(
            _radius * 1.001f * cosLat * cosLon,
            _radius * 1.001f * cosLat * sinLon,
            _radius * 1.001f * sinLat
            );

        // 创建文本节点
        osg::Geode* textGeode = new osg::Geode();
        osgText::Text* text = new osgText::Text();

        // 设置文本内容
        text->setText(_key.toString_ex());

        // 设置文本属性
        //        text->setCharacterSize(_radius * 0.05f);
        text->setCharacterSize(15.0f);
        text->setFont("fonts/arial.ttf");
        text->setColor(osg::Vec4(1.0f, 1.0f, 0.0f, 1.0f));
        text->setBackdropType(osgText::Text::OUTLINE);
        text->setBackdropColor(osg::Vec4(0.0f, 0.0f, 0.0f, 1.0f));
        text->setAlignment(osgText::Text::CENTER_CENTER);
        text->setPosition(position);
        text->setAxisAlignment(osgText::Text::SCREEN);
        text->setCharacterSizeMode(osgText::Text::SCREEN_COORDS);

        // 添加文本到场景
        textGeode->addDrawable(text);

        // 设置状态属性
        osg::StateSet* stateSet = textGeode->getOrCreateStateSet();
        stateSet->setMode(GL_LIGHTING, osg::StateAttribute::OFF);
        stateSet->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
        stateSet->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);

        this->addChild(textGeode);
        _tileLabel = textGeode;
    }

    osg::ref_ptr<TileManager> _tileManager;
    TileKey _key;
    float _radius;
    bool _textureReady;
    bool _childvisible;
    bool _visible;
    bool _showGrid;
    osg::ref_ptr<osg::Geode> _geode;
    osg::ref_ptr<osg::OcclusionQueryNode> oqn;
    osg::ref_ptr<osg::Group> _childgeodes;
    osg::ref_ptr<osg::Geode> _gridGeode;
    osg::ref_ptr<osg::Geode> _tileLabel;  // 新增：瓦片标签节点
};

// 地球模型类
class EarthModel : public osg::Group {
public:
    EarthModel(float radius, const std::string& tilesetPath)
        : _radius(radius), _tileManager(new TileManager(tilesetPath))
    {
        // 创建初始瓦片（从1级开始，共4个瓦片）
        this->addChild(new SphereTile(_tileManager, TileKey{osgEarth::TileKey(1, 0, 0,_Profile)}, radius));
        this->addChild(new SphereTile(_tileManager, TileKey{osgEarth::TileKey(1, 0, 1,_Profile)}, radius));
        this->addChild(new SphereTile(_tileManager, TileKey{osgEarth::TileKey(1, 1, 0,_Profile)}, radius));
        this->addChild(new SphereTile(_tileManager, TileKey{osgEarth::TileKey(1, 1, 1,_Profile)}, radius));

        // 添加LOD控制器
        this->setUpdateCallback(new LODController(this));
    }

    // 获取瓦片管理器
    TileManager* getTileManager() { return _tileManager.get(); }

    // 获取半径
    float getRadius() const { return _radius; }


private:
    // LOD控制器类
    class LODController : public osg::NodeCallback {
    public:
        LODController(EarthModel* earth) : _earth(earth), _lastUpdateTime(0.0) {}

        virtual void operator()(osg::Node* node, osg::NodeVisitor* nv) {
            // 确保是更新访问器
            if (nv->getVisitorType() == osg::NodeVisitor::UPDATE_VISITOR) {
                // 获取当前时间
                double currentTime = nv->getFrameStamp()->getReferenceTime();

                // 每隔一段时间更新一次（避免频繁更新）
                if (currentTime - _lastUpdateTime > 0.5) {  // 500毫秒
                    updateLOD(node, nv);
                    _lastUpdateTime = currentTime;
                }
            }
            // 继续遍历
            traverse(node, nv);
        }

    private:
        void updateLOD(osg::Node* node, osg::NodeVisitor* nv) {
            // 获取相机信息
            osg::Camera* camera = OSGHandler::getInstance().m_pCamera;
            if (!camera)
            {
                return;
            }
            // 获取视点位置
            osg::Vec3d eye, center, up;
            camera->getViewMatrixAsLookAt(eye, center, up);

            // 计算视点到地球中心的距离
            double distanceToCenter = eye.length();
            double distanceToSurface = distanceToCenter - _earth->getRadius();

            // 确保距离在有效范围内
            distanceToSurface = std::max(0.01, distanceToSurface);

            // 计算视点的经纬度
            // 更新瓦片管理器的视点信息
            _earth->getTileManager()->updateViewpoint(eye, distanceToSurface);

            // 预加载视点周围的瓦片
            _earth->getTileManager()->preloadTilesAroundViewpoint();

            // 遍历所有瓦片节点，更新可见性和细分
            traverseAndUpdateTiles(node, eye, distanceToSurface);
        }

        void traverseAndUpdateTiles(osg::Node* node, const osg::Vec3d& eye, double distance)
        {
            SphereTile* tile = dynamic_cast<SphereTile*>(node);
            if (tile)
            {
                // 获取瓦片的层级
                const TileKey& key = tile->getKey();
                int tileLevel = key.m_tileKey.getLOD();

                // 获取当前视图层级
                int viewLevel = _earth->getTileManager()->getViewLevel();

                // 计算显示范围 (类似 engine_rex 的策略)
                int minLevel = std::max(1, viewLevel - 1); // 至少显示第1级
                int maxLevel = viewLevel + 1;              // 最多显示比当前视图高一级的瓦片

                // 检查瓦片是否在视口内可见
                bool isVisible = isTileVisible(tile, eye);

                if (isVisible)
                {
                    // 根据层级范围决定瓦片的显示
                    if (tileLevel >= minLevel && tileLevel <= maxLevel)
                    {
                        // 显示当前层级范围内的瓦片
                        tile->setVisible(true);

                        // 如果是较低层级的瓦片，创建其子瓦片
                        if (tileLevel < maxLevel)
                        {
                            // 创建子瓦片
                            if (!tile->isChildsCreate())
                            {
                                tile->createChildTiles();
                            }

                            // 确保子瓦片可见
                            tile->setChildsVisible(true);

                            // 如果所有子瓦片都已创建并可见，可以考虑隐藏当前瓦片以提高性能
                            // 但需要确保子瓦片已完全加载，避免出现空白
                            osg::ref_ptr<osg::Group> childGeodes = tile->getChildgeodes();
                            if (childGeodes.valid() && childGeodes->getNumChildren() == 4)
                            {
                                // 所有子瓦片都已创建，可以隐藏父瓦片
                                tile->setVisible(false);
                            }
                        }
                        else
                        {
                            // 最高层级的瓦片不需要创建子瓦片
                            tile->setChildsVisible(false);
                        }
                    }
                    else
                    {
                        // 不在显示范围内的瓦片
                        if (tileLevel < minLevel)
                        {
                            // 对于低于最小显示层级的瓦片，保持可见以确保没有空白区域
                            tile->setVisible(true);

                            // 创建子瓦片以便更详细的层级可以显示
                            if (!tile->isChildsCreate())
                            {
                                tile->createChildTiles();
                            }
                            tile->setChildsVisible(true);
                        }
                        else
                        {
                            // 高于最大显示层级的瓦片隐藏
                            tile->setVisible(false);
                            tile->setChildsVisible(false);
                        }
                    }
                }
                else
                {
                    // 不可见的瓦片及其子瓦片都隐藏
                    tile->setVisible(false);
                    tile->setChildsVisible(false);
                }

                // 递归处理子瓦片
                osg::ref_ptr<osg::Group> childGeodes = tile->getChildgeodes();
                if (childGeodes.valid())
                {
                    for (unsigned int i = 0; i < childGeodes->getNumChildren(); ++i)
                    {
                        traverseAndUpdateTiles(childGeodes->getChild(i), eye, distance);
                    }
                }
            }
            else
            {
                // 如果不是 SphereTile，继续遍历其子节点
                osg::Group* group = node->asGroup();
                if (group)
                {
                    for (unsigned int i = 0; i < group->getNumChildren(); ++i)
                    {
                        traverseAndUpdateTiles(group->getChild(i), eye, distance);
                    }
                }
            }
        }

        // 检查瓦片是否在视口内可见
        bool isTileVisible(SphereTile* tile, const osg::Vec3d& eye)
        {
            // 1. 基本检查
            if (!tile) return false;

            osg::Camera* camera = OSGHandler::getInstance().m_pCamera;
            if (!camera) return false;

            // 2. 获取瓦片的包围球
            osg::BoundingSphere bs = tile->getBound();
            if (!bs.valid()) {
                // 如果包围球无效，尝试使用瓦片的位置和一个默认半径
                const TileKey& key = tile->getKey();
                double radius = _earth->getRadius();

                // 获取瓦片中心点
                double minLon, maxLon, minLat, maxLat;
                key.getExtent(minLon, maxLon, minLat, maxLat);

                double centerLon = (minLon + maxLon) * 0.5;
                double centerLat = (minLat + maxLat) * 0.5;
                double centerLatRad = centerLat * M_PI / 180.0;
                double centerLonRad = centerLon * M_PI / 180.0;

                osg::Vec3d center(
                    radius * cos(centerLatRad) * cos(centerLonRad),
                    radius * cos(centerLatRad) * sin(centerLonRad),
                    radius * sin(centerLatRad)
                    );

                // 估算瓦片半径
                double latExtent = maxLat - minLat;
                double lonExtent = maxLon - minLon;
                double angularExtent = std::max(latExtent, lonExtent) * M_PI / 180.0;
                double tileRadius = radius * sin(angularExtent * 0.5) * 1.1; // 增加10%余量

                bs.set(center, tileRadius);
            }

            bs.set(TileManager::getPlanetCoordinatesToBaseCoordinates(bs.center()), bs.radius());
            // 3. 背面剔除检查
            osg::Vec3d tileCenter = bs.center();
            osg::Vec3d tileNormal = tileCenter;
            tileNormal.normalize();

            osg::Vec3d viewDir = eye - tileCenter;
            viewDir.normalize();

            // 如果视线与法线夹角大于90度（加一点容差），则瓦片在背面
            const double backfaceTolerance = -0.05; // 允许约3度的容差
            if (tileNormal * viewDir < backfaceTolerance) {
                return false;
            }

            // 4. 获取视图和投影矩阵
            osg::Matrix viewMatrix = camera->getViewMatrix();
            osg::Matrix projMatrix = camera->getProjectionMatrix();
            osg::Matrix MVP = viewMatrix * projMatrix;

            // 5. 使用OSG的视锥体测试
            osg::Polytope viewFrustum;
            viewFrustum.setToUnitFrustum(true, true);
            viewFrustum.transformProvidingInverse(MVP);

            // 如果包围球完全在视锥体内，则瓦片一定可见
            if (viewFrustum.contains(bs)) {
                return true;
            }

            // 6. 检查包围球是否与视锥体相交
            // 这里使用一个简化的方法：检查包围球上的多个点是否在视锥体内

            // 生成包围球上的测试点
            std::vector<osg::Vec3d> testPoints;
            testPoints.reserve(13); // 中心点 + 6个轴向点 + 6个对角线点

            // 包围球中心
            testPoints.push_back(bs.center());

            // 包围球上的点 - 沿主轴方向
            const double radius = bs.radius();
            testPoints.push_back(bs.center() + osg::Vec3d(radius, 0, 0));
            testPoints.push_back(bs.center() + osg::Vec3d(-radius, 0, 0));
            testPoints.push_back(bs.center() + osg::Vec3d(0, radius, 0));
            testPoints.push_back(bs.center() + osg::Vec3d(0, -radius, 0));
            testPoints.push_back(bs.center() + osg::Vec3d(0, 0, radius));
            testPoints.push_back(bs.center() + osg::Vec3d(0, 0, -radius));

            // 包围球上的点 - 沿对角线方向
            const double diagonalRadius = radius * 0.577; // 1/sqrt(3)
            testPoints.push_back(bs.center() + osg::Vec3d(diagonalRadius, diagonalRadius, diagonalRadius));
            testPoints.push_back(bs.center() + osg::Vec3d(-diagonalRadius, diagonalRadius, diagonalRadius));
            testPoints.push_back(bs.center() + osg::Vec3d(diagonalRadius, -diagonalRadius, diagonalRadius));
            testPoints.push_back(bs.center() + osg::Vec3d(diagonalRadius, diagonalRadius, -diagonalRadius));
            testPoints.push_back(bs.center() + osg::Vec3d(-diagonalRadius, -diagonalRadius, diagonalRadius));
            testPoints.push_back(bs.center() + osg::Vec3d(-diagonalRadius, -diagonalRadius, -diagonalRadius));

            // 检查测试点是否在视锥体内
            const double ndcTolerance = 2; // 归一化设备坐标容差 - 5%的余量

            for (const auto& point : testPoints) {
                osg::Vec4d clip = osg::Vec4d(point, 1.0) * MVP;

                // 跳过相机后方的点
                if (clip.w() <= 0) continue;

                // 执行透视除法
                double nx = clip.x() / clip.w();
                double ny = clip.y() / clip.w();
                double nz = clip.z() / clip.w();

                // 检查点是否在视锥体内（略微扩展边界）
                if (nx >= -ndcTolerance && nx <= ndcTolerance &&
                    ny >= -ndcTolerance && ny <= ndcTolerance &&
                    nz >= -1.0 && nz <= 1.0) {
                    return true;
                }
            }

            // 7. 检查视锥体边缘是否与包围球相交
            // 这一步是为了处理视锥体边缘与包围球相交但没有测试点在视锥体内的情况

            // 视锥体的8个角点（在NDC空间）
            const std::array<osg::Vec4d, 8> frustumCorners = {{
                osg::Vec4d(-1, -1, -1, 1), osg::Vec4d(1, -1, -1, 1),
                osg::Vec4d(-1, 1, -1, 1),  osg::Vec4d(1, 1, -1, 1),
                osg::Vec4d(-1, -1, 1, 1),  osg::Vec4d(1, -1, 1, 1),
                osg::Vec4d(-1, 1, 1, 1),   osg::Vec4d(1, 1, 1, 1)
            }};

            // 视锥体的12条边
            const std::array<std::pair<int, int>, 12> frustumEdges = {{
                {0, 1}, {1, 3}, {3, 2}, {2, 0}, // 近平面
                {4, 5}, {5, 7}, {7, 6}, {6, 4}, // 远平面
                {0, 4}, {1, 5}, {2, 6}, {3, 7}  // 连接近远平面的边
            }};

            osg::Matrix invMVP;
            invMVP.invert(MVP);

            std::array<osg::Vec3d, 8> worldCorners;
            for (int i = 0; i < 8; ++i) {
                osg::Vec4d worldCorner = frustumCorners[i] * invMVP;
                if (worldCorner.w() == 0) continue;

                worldCorners[i] = osg::Vec3d(
                    worldCorner.x() / worldCorner.w(),
                    worldCorner.y() / worldCorner.w(),
                    worldCorner.z() / worldCorner.w()
                    );
            }

            // 检查视锥体的每条边是否与包围球相交
            for (const auto& edge : frustumEdges) {
                osg::Vec3d start = worldCorners[edge.first];
                osg::Vec3d end = worldCorners[edge.second];

                // 计算边的方向向量
                osg::Vec3d dir = end - start;
                double length = dir.length();
                if (length < 1e-6) continue;
                dir /= length;

                // 计算从边起点到包围球中心的向量
                osg::Vec3d toCenter = bs.center() - start;

                // 计算toCenter在dir方向上的投影长度
                double projection = toCenter * dir;

                // 如果投影点在边的范围内
                if (projection >= 0 && projection <= length) {
                    // 计算投影点到包围球中心的距离
                    osg::Vec3d projectionPoint = start + dir * projection;
                    double distance = (projectionPoint - bs.center()).length();

                    // 如果距离小于包围球半径，则边与包围球相交
                    if (distance <= bs.radius()) {
                        return true;
                    }
                }
            }

            return false;
        }

        EarthModel* _earth;
        double _lastUpdateTime;
    };

    float _radius;
    osg::ref_ptr<TileManager> _tileManager;
};
// 交点标记类
class IntersectionMarker : public osg::Group {
public:
    IntersectionMarker(EarthModel* earth, float markerSize = 0.2f)
        : _earth(earth), _markerSize(markerSize), _lastUpdateTime(0.0), _visible(true)
    {
        // 创建标记点几何体
        _markerGeode = new osg::Geode();
        this->addChild(_markerGeode);

        // 创建球体作为标记点
        _marker = new osg::ShapeDrawable(new osg::Sphere(osg::Vec3(0, 0, 0), _markerSize));
        _marker->setColor(osg::Vec4(1.0f, 1.0f, 0.0f, 1.0f)); // 红色
        _markerGeode->addDrawable(_marker);

        // 设置标记点的状态属性

        // 设置十字准星的状态属性
        osg::StateSet* crosshairStateSet = _markerGeode->getOrCreateStateSet();
        crosshairStateSet->setMode(GL_LIGHTING, osg::StateAttribute::OFF);
        crosshairStateSet->setMode(GL_DEPTH_TEST, osg::StateAttribute::OFF);
        crosshairStateSet->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);
        crosshairStateSet->setMode(GL_BLEND, osg::StateAttribute::ON);

        // 创建文本显示节点
        _textGeode = new osg::Geode();
        this->addChild(_textGeode);

        // 创建文本
        _text = new osgText::Text();
#if 1
        _text->setCharacterSize(0.5f);
        //        _text->setCharacterSizeMode(osgText::Text::SCREEN_COORDS);
        //        _text->setCharacterSize(8.0f);
        _text->setFont("fonts/arial.ttf");
        _text->setColor(osg::Vec4(1.0f, 1.0f, 1.0f, 1.0f)); // 白色
        _text->setBackdropType(osgText::Text::OUTLINE);
        _text->setBackdropColor(osg::Vec4(0.0f, 0.0f, 0.0f, 1.0f)); // 黑色边框
        _text->setAlignment(osgText::Text::LEFT_CENTER);
        _text->setAxisAlignment(osgText::Text::SCREEN);
        _text->setPosition(osg::Vec3(0, 0, 0));
        _text->setText("Initializing...");
#else
        _text->setCharacterSize(15.0f);
        _text->setFont("fonts/arial.ttf");
        _text->setColor(osg::Vec4(1.0f, 1.0f, 0.0f, 1.0f));
        _text->setBackdropType(osgText::Text::OUTLINE);
        _text->setBackdropColor(osg::Vec4(0.0f, 0.0f, 0.0f, 1.0f));
        _text->setAlignment(osgText::Text::CENTER_CENTER);
        _text->setAxisAlignment(osgText::Text::SCREEN);
        _text->setCharacterSizeMode(osgText::Text::SCREEN_COORDS);
#endif
        _textGeode->addDrawable(_text);

        // 创建文本背景
        //        _textBackground = new osg::Geometry();
        //        _textGeode->addDrawable(_textBackground);

        // 设置文本的状态属性
        osg::StateSet* textStateSet = _textGeode->getOrCreateStateSet();
        textStateSet->setMode(GL_LIGHTING, osg::StateAttribute::OFF);
        textStateSet->setMode(GL_DEPTH_TEST, osg::StateAttribute::OFF);
        textStateSet->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);
        textStateSet->setMode(GL_BLEND, osg::StateAttribute::ON);

        // 设置更新回调
        this->setUpdateCallback(new IntersectionUpdateCallback(this));

        // 初始化显示状态
        updateVisibility();
    }

    // 设置可见性
    void setVisible(bool visible) {
        if (_visible != visible) {
            _visible = visible;
            updateVisibility();
        }
    }

    // 切换可见性
    void toggleVisibility() {
        _visible = !_visible;
        updateVisibility();
    }

    // 是否可见
    bool isVisible() const {
        return _visible;
    }

private:
    // 更新可见性
    void updateVisibility() {
        if (_visible) {
            updatePosition(); // 立即更新位置
        } else {
            _markerGeode->setNodeMask(0);
            _textGeode->setNodeMask(0);
        }
    }

    // 更新文本背景
    void updateTextBackground(const osg::Vec3& position, const std::string& text) {
        // 估计文本尺寸
        float textWidth = text.length() * 0.3f; // 根据字符数估计宽度
        float textHeight = 1.2f; // 两行文本的高度

        // 创建背景矩形
        osg::Vec3Array* vertices = new osg::Vec3Array();
        vertices->push_back(osg::Vec3(position.x(), position.y() - textHeight/2, position.z()));
        vertices->push_back(osg::Vec3(position.x() + textWidth, position.y() - textHeight/2, position.z()));
        vertices->push_back(osg::Vec3(position.x() + textWidth, position.y() + textHeight/2, position.z()));
        vertices->push_back(osg::Vec3(position.x(), position.y() + textHeight/2, position.z()));

        _textBackground->setVertexArray(vertices);

        // 设置颜色
        osg::Vec4Array* colors = new osg::Vec4Array();
        colors->push_back(osg::Vec4(0.0f, 0.0f, 0.0f, 0.5f)); // 半透明黑色
        _textBackground->setColorArray(colors);
        _textBackground->setColorBinding(osg::Geometry::BIND_OVERALL);

        // 创建四边形
        _textBackground->addPrimitiveSet(new osg::DrawArrays(GL_QUADS, 0, 4));
    }

    // 更新回调类
    class IntersectionUpdateCallback : public osg::NodeCallback {
    public:
        IntersectionUpdateCallback(IntersectionMarker* marker) : _marker(marker) {}

        virtual void operator()(osg::Node* node, osg::NodeVisitor* nv) {
            // 确保是更新访问器
            if (nv->getVisitorType() == osg::NodeVisitor::UPDATE_VISITOR) {
                // 获取当前时间
                double currentTime = nv->getFrameStamp()->getReferenceTime();

                // 每隔一段时间更新一次（避免频繁更新）
                if (_marker->_visible && currentTime - _marker->_lastUpdateTime > 0.1) { // 100毫秒
                    _marker->updatePosition();
                    _marker->_lastUpdateTime = currentTime;
                }
            }

            // 继续遍历
            traverse(node, nv);
        }

    private:
        IntersectionMarker* _marker;
    };

    // 更新标记点位置
    void updatePosition() {
        // 获取相机信息
        osg::Camera* camera = OSGHandler::getInstance().m_pCamera;
        if (!camera) {
            return;
        }

        // 获取视点位置
        osg::Vec3d eye, center, up;
        camera->getViewMatrixAsLookAt(eye, center, up);

        double radius = _earth->getRadius();

        // 计算视点到地球中心的距离
        double distanceToCenter = eye.length();
        double distanceToSurface = distanceToCenter - _earth->getRadius();

        // 计算视点的经纬度
        auto ret = _earth->getTileManager()->updateViewpoint(eye,distanceToSurface);
        osg::Vec3d intersection = std::get<0>(ret);
        double lon = std::get<1>(ret).x();
        double lat = std::get<1>(ret).y();
        // 计算标记点大小（根据距离调整）
        double distanceToIntersection = (eye - intersection).length();
        float dynamicSize = _markerSize * (0.05f * distanceToIntersection / radius);
        dynamicSize = std::max(0.05f, std::min(0.5f, dynamicSize)); // 限制大小范围

        // 更新标记点位置和大小
        _marker->setShape(new osg::Sphere(intersection, dynamicSize));


        // 计算十字准星的变换
        osg::MatrixTransform* transform = new osg::MatrixTransform();
        transform->setMatrix(osg::Matrix::translate(intersection));

        // 更新文本位置和内容
        // 将文本放在交点右侧，避免遮挡
        osg::Vec3d textPosition = intersection /*+ osg::Vec3d(dynamicSize * 2.0, 0, 0)*/;
        _text->setPosition(textPosition);

        // 格式化经纬度文本
        std::stringstream ss;
        ss.precision(6);
        TileKey beijingTile = TileKey::fromLonLat(lon, lat, _earth->getTileManager()->getViewLevel());
        ss << "Lon: " << lon << "\nLat: " << lat << "\nl: "<<beijingTile.m_tileKey.getLOD()<< " x: "<<beijingTile.m_tileKey.getTileX()<< " y: "<<beijingTile.m_tileKey.getTileY()<<"\ndistance:"<<_earth->getTileManager()->getViewDistance();
        std::string textStr = ss.str();
        _text->setText(textStr);

        // 更新文本背景
        //        updateTextBackground(textPosition, textStr);

        // 显示标记点、文本和十字准星
        _markerGeode->setNodeMask(~0u);
        _textGeode->setNodeMask(~0u);
    }

    EarthModel* _earth;
    float _markerSize;
    double _lastUpdateTime;
    bool _visible;

    osg::ref_ptr<osg::Geode> _markerGeode;
    osg::ref_ptr<osg::ShapeDrawable> _marker;
    osg::ref_ptr<osg::Geode> _textGeode;
    osg::ref_ptr<osgText::Text> _text;
    osg::ref_ptr<osg::Geometry> _textBackground;
};

// 缩放事件处理器
class ZoomEventHandler : public osgGA::GUIEventHandler {
public:
    ZoomEventHandler(EarthModel* earth)
        : _earth(earth),
        _lastZoomTime(0.0),
        _targetDistance(EARTH_RADIUS_COORDNATE * 2.0), // 初始距离为地球半径的2倍
        _currentDistance(EARTH_RADIUS_COORDNATE * 2.0),
        _smoothingFactor(0.2),
        _zoomSpeed(0.15),
        _minDistance(ZOOM_MIN), // 最小距离为地球半径的0.1%
        _maxDistance(15.0 * EARTH_RADIUS_COORDNATE),    // 最大距离为地球半径的5倍
        _intersectionMarker(nullptr)
    {
    }

    // 设置交点标记
    void setIntersectionMarker(IntersectionMarker* marker) {
        _intersectionMarker = marker;
    }

    virtual bool handle(const osgGA::GUIEventAdapter& ea, osgGA::GUIActionAdapter& aa) {
        osgViewer::View* view = dynamic_cast<osgViewer::View*>(&aa);
        if (!view) return false;

        // 获取当前时间
        double currentTime = view->getFrameStamp()->getReferenceTime();
        double deltaTime = currentTime - _lastZoomTime;
        _lastZoomTime = currentTime;

        // 处理缩放事件
        switch (ea.getEventType())
        {
        case osgGA::GUIEventAdapter::FRAME:
        {
            // 每帧更新缩放
            updateZoom(view, deltaTime);
            return false; // 继续传递事件
        }
        break;
        case osgGA::GUIEventAdapter::SCROLL:
            // 处理滚轮缩放事件
            if (ea.getScrollingMotion() == osgGA::GUIEventAdapter::SCROLL_UP ||
                ea.getScrollingMotion() == osgGA::GUIEventAdapter::SCROLL_DOWN)
            {
                // 获取相机信息
                osg::Camera* camera = view->getCamera();
                osg::Vec3d eye, center, up;
                camera->getViewMatrixAsLookAt(eye, center, up);

                // 计算当前距离
                double distanceToCenter = eye.length();
                double distanceToCenter_2 = (eye-center).length();

                std::cout << "distanceToCenter_2 "
                          << distanceToCenter_2
                          << std::endl;
                double distanceToSurface = distanceToCenter - _earth->getRadius();

                // 确保距离在有效范围内
                distanceToSurface = std::max(_minDistance, distanceToSurface);

                // 更新当前距离
                _currentDistance = distanceToSurface;

                // 计算缩放方向和目标距离
                // 使用非线性缩放，近距离时缩放更精细，远距离时缩放更快
                double zoomFactor;
                if (ea.getScrollingMotion() == osgGA::GUIEventAdapter::SCROLL_DOWN)
                {
                    // 放大 - 距离减小
                    zoomFactor = 1.0 - _zoomSpeed * (0.5 + 0.5 * _currentDistance / _maxDistance);
                }
                else
                {
                    // 缩小 - 距离增加
                    zoomFactor = 1.0 + _zoomSpeed * (0.5 + 0.5 * (_maxDistance - _currentDistance) / _maxDistance);
                }

                // 更新目标距离
                _targetDistance = _currentDistance * zoomFactor;

                // 确保目标距离在有效范围内
                _targetDistance = std::max(_minDistance, std::min(_maxDistance, _targetDistance));

                return true;
            }
            break;

        case osgGA::GUIEventAdapter::KEYDOWN:
            // 处理键盘缩放事件
            if (ea.getKey() == osgGA::GUIEventAdapter::KEY_Plus)
            {
                // 放大 - 距离减小
                _targetDistance *= (1.0 - _zoomSpeed);
                _targetDistance = std::max(_minDistance, _targetDistance);
                return true;
            }
            else if (ea.getKey() == osgGA::GUIEventAdapter::KEY_Minus)
            {
                // 缩小 - 距离增加
                _targetDistance *= (1.0 + _zoomSpeed);
                _targetDistance = std::min(_maxDistance, _targetDistance);
                return true;
            }
            // 处理交点标记显示/隐藏
            else if (ea.getKey() == 'M' || ea.getKey() == 'm')
            {
                if (_intersectionMarker) {
                    _intersectionMarker->toggleVisibility();
                    std::cout << "Intersection marker "
                              << (_intersectionMarker->isVisible() ? "visible" : "hidden")
                              << std::endl;
                }
                return true;
            }
            break;

        default:
            break;
        }

        return false;
    }

private:
    // 更新缩放
    void updateZoom(osgViewer::View* view, double deltaTime)
    {
        // 如果当前距离接近目标距离，不需要更新
        if (std::abs(_currentDistance - _targetDistance) < 0.001)
            return;

        // 获取相机信息
        osg::Camera* camera = view->getCamera();
        osg::Vec3d eye, center, up;
        camera->getViewMatrixAsLookAt(eye, center, up);

        // 平滑过渡到目标距离
        _currentDistance = _currentDistance + (_targetDistance - _currentDistance) * _smoothingFactor;

        // 计算视点的经纬度
        // 更新瓦片管理器的视点信息
        _earth->getTileManager()->updateViewpoint(eye,_currentDistance);

        osgGA::TrackballManipulator* manipulator = dynamic_cast<osgGA::TrackballManipulator*>(OSGHandler::getInstance().m_pViewer->getCameraManipulator());
        if(manipulator)
        {
            // 计算新的到中心的距离
            double newDistanceToCenter = _currentDistance + _earth->getRadius();

            manipulator->setDistance(newDistanceToCenter);
        }


        // 预加载瓦片
        static double lastPreloadTime = 0.0;
        double currentTime = view->getFrameStamp()->getReferenceTime();
        if (currentTime - lastPreloadTime > 0.2)
        { // 每200毫秒预加载一次
            _earth->getTileManager()->preloadTilesAroundViewpoint();
            lastPreloadTime = currentTime;
        }
    }


    EarthModel* _earth;
    double _lastZoomTime;

    // 平滑缩放相关变量
    double _targetDistance;   // 目标距离
    double _currentDistance;  // 当前距离
    double _smoothingFactor;  // 平滑因子 (0-1)，越大越快
    double _zoomSpeed;        // 缩放速度
    double _minDistance;      // 最小距离
    double _maxDistance;      // 最大距离

    // 交点标记
    IntersectionMarker* _intersectionMarker;
};

// 瓦片加载状态显示器
class TileLoadingStatusCallback : public osg::NodeCallback {
public:
    TileLoadingStatusCallback(TileManager* tileManager) : _tileManager(tileManager) {}

    virtual void operator()(osg::Node* node, osg::NodeVisitor* nv) {
        // 获取加载状态
        int cachedCount = _tileManager->getCachedTileCount();

        // 更新文本显示
        osgText::Text* text = dynamic_cast<osgText::Text*>(node);
        if (text) {
            std::stringstream ss;
            ss << "Tiles: " << cachedCount << " loaded, " << _tileManager->getPendingTileCount() << " pending";
            ss << "\nView Level: " << _tileManager->getViewLevel();
            ss << "\nView Distance(m): " << _tileManager->getViewDistance();
            ss << "\nView Distance(km): " << _tileManager->getViewDistance()/1000.0f;
            ss << "\nMemory Usage: " << (cachedCount * 256 * 256 * 4) / (1024 * 1024) << " MB";
            text->setText(ss.str());
        }
        // 继续遍历
        traverse(node, nv);
    }

private:
    TileManager* _tileManager;
};

// 创建HUD相机
osg::Camera* createHUDCamera(double left, double right, double bottom, double top) {
    osg::Camera* camera = new osg::Camera;
    camera->setReferenceFrame(osg::Transform::ABSOLUTE_RF);
    camera->setProjectionMatrix(osg::Matrix::ortho2D(left, right, bottom, top));
    camera->setViewMatrix(osg::Matrix::identity());
    camera->setClearMask(GL_DEPTH_BUFFER_BIT);
    camera->setRenderOrder(osg::Camera::POST_RENDER);
    camera->setAllowEventFocus(false);
    return camera;
}

// 创建文本
osgText::Text* createText(const osg::Vec3& pos, const std::string& content, float size) {
    osgText::Text* text = new osgText::Text;
    text->setPosition(pos);
    text->setText(content);
    text->setCharacterSize(size);
    text->setFont("fonts/arial.ttf");
    text->setColor(osg::Vec4(1.0f, 1.0f, 1.0f, 1.0f));
    text->setBackdropType(osgText::Text::OUTLINE);
    text->setBackdropColor(osg::Vec4(0.0f, 0.0f, 0.0f, 1.0f));
    text->setAlignment(osgText::Text::LEFT_TOP);
    text->setDataVariance(osg::Object::DYNAMIC);
    return text;
}

// 经纬网格线类
class LatLonGrid : public osg::Geode {
public:
    LatLonGrid(float radius, float lineWidth = 1.0f,
               int latStep = 15, int lonStep = 15,
               const osg::Vec4& latColor = osg::Vec4(1.0f, 0.5f, 0.0f, 0.7f),
               const osg::Vec4& lonColor = osg::Vec4(0.0f, 0.5f, 1.0f, 0.7f),
               const osg::Vec4& equatorColor = osg::Vec4(1.0f, 1.0f, 0.0f, 0.9f),
               const osg::Vec4& primeMeridianColor = osg::Vec4(1.0f, 0.0f, 0.0f, 0.9f))
        : _radius(radius), _lineWidth(lineWidth),
        _latStep(latStep), _lonStep(lonStep),
        _latColor(latColor), _lonColor(lonColor),
        _equatorColor(equatorColor), _primeMeridianColor(primeMeridianColor)
    {
        createGrid();
    }

private:
    void createGrid() {
        // 创建经线（子午线）
        for (int lon = -180; lon <= 180; lon += _lonStep) {
            osg::Vec4 color = (lon == 0) ? _primeMeridianColor : _lonColor;
            float width = (lon == 0) ? _lineWidth * 2.0f : _lineWidth;
            addLongitudeLine(lon, color, width);
        }

        // 创建纬线（平行线）
        for (int lat = -90; lat <= 90; lat += _latStep) {
            osg::Vec4 color = (lat == 0) ? _equatorColor : _latColor;
            float width = (lat == 0) ? _lineWidth * 2.0f : _lineWidth;
            addLatitudeLine(lat, color, width);
        }

        // 设置状态属性
        osg::StateSet* stateSet = this->getOrCreateStateSet();
        stateSet->setMode(GL_LIGHTING, osg::StateAttribute::OFF);
        stateSet->setMode(GL_BLEND, osg::StateAttribute::ON);
        stateSet->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);

        // 设置线宽
        osg::LineWidth* lineWidth = new osg::LineWidth();
        lineWidth->setWidth(_lineWidth);
        stateSet->setAttribute(lineWidth);
    }

    void addLongitudeLine(int longitude, const osg::Vec4& color, float width) {
        // 创建经线几何体
        osg::Geometry* geom = new osg::Geometry();

        // 顶点数组
        osg::Vec3Array* vertices = new osg::Vec3Array();

        // 经线从南极到北极
        const int segments = 100;  // 分段数
        for (int i = 0; i <= segments; ++i) {
            double lat = -90.0 + 180.0 * i / segments;  // 从南极到北极
            double latRad = lat * M_PI / 180.0;
            double lonRad = longitude * M_PI / 180.0;

            // 计算球面坐标
            double cosLat = cos(latRad);
            double sinLat = sin(latRad);
            double cosLon = cos(lonRad);
            double sinLon = sin(lonRad);

            // 顶点位置
            osg::Vec3 position(
                _radius * cosLat * cosLon,
                _radius * cosLat * sinLon,
                _radius * sinLat
                );

            vertices->push_back(position);
        }

        // 设置顶点数组
        geom->setVertexArray(vertices);

        // 设置颜色
        osg::Vec4Array* colors = new osg::Vec4Array();
        colors->push_back(color);
        geom->setColorArray(colors);
        geom->setColorBinding(osg::Geometry::BIND_OVERALL);

        // 创建线段
        geom->addPrimitiveSet(new osg::DrawArrays(GL_LINE_STRIP, 0, vertices->size()));

        // 如果是本初子午线，使用更粗的线
        if (longitude == 0) {
            osg::LineWidth* lineWidth = new osg::LineWidth();
            lineWidth->setWidth(width);
            geom->getOrCreateStateSet()->setAttribute(lineWidth);
        }

        // 添加到几何体节点
        this->addDrawable(geom);
    }

    void addLatitudeLine(int latitude, const osg::Vec4& color, float width) {
        // 创建纬线几何体
        osg::Geometry* geom = new osg::Geometry();

        // 顶点数组
        osg::Vec3Array* vertices = new osg::Vec3Array();

        // 纬线是一个环
        const int segments = 100;  // 分段数
        double latRad = latitude * M_PI / 180.0;
        double cosLat = cos(latRad);
        double sinLat = sin(latRad);

        for (int i = 0; i <= segments; ++i) {
            double lon = -180.0 + 360.0 * i / segments;  // 从-180度到180度
            double lonRad = lon * M_PI / 180.0;

            // 计算球面坐标
            double cosLon = cos(lonRad);
            double sinLon = sin(lonRad);

            // 顶点位置
            osg::Vec3 position(
                _radius * cosLat * cosLon,
                _radius * cosLat * sinLon,
                _radius * sinLat
                );

            vertices->push_back(position);
        }

        // 设置顶点数组
        geom->setVertexArray(vertices);

        // 设置颜色
        osg::Vec4Array* colors = new osg::Vec4Array();
        colors->push_back(color);
        geom->setColorArray(colors);
        geom->setColorBinding(osg::Geometry::BIND_OVERALL);

        // 创建线段
        geom->addPrimitiveSet(new osg::DrawArrays(GL_LINE_STRIP, 0, vertices->size()));

        // 如果是赤道，使用更粗的线
        if (latitude == 0) {
            osg::LineWidth* lineWidth = new osg::LineWidth();
            lineWidth->setWidth(width);
            geom->getOrCreateStateSet()->setAttribute(lineWidth);
        }

        // 添加到几何体节点
        this->addDrawable(geom);
    }

    float _radius;
    float _lineWidth;
    int _latStep;
    int _lonStep;
    osg::Vec4 _latColor;
    osg::Vec4 _lonColor;
    osg::Vec4 _equatorColor;
    osg::Vec4 _primeMeridianColor;
};
// 键盘事件处理器 - 用于切换显示模式
class KeyboardEventHandler : public osgGA::GUIEventHandler {
public:
    KeyboardEventHandler(TileManager* terrain) : _TileManager(terrain) {}

    virtual bool handle(const osgGA::GUIEventAdapter& ea, osgGA::GUIActionAdapter& aa) {
        if (ea.getEventType() == osgGA::GUIEventAdapter::KEYDOWN) {
            switch (ea.getKey()) {
            case 'w': // 切换线框模式
            {
                bool wireframe = !_TileManager->getwireframe();
                _TileManager->setwireframe(wireframe);
                return true;
            }
            }
        }
        return false;
    }

private:
    osg::ref_ptr<TileManager> _TileManager;
};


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

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    this->resize(1400,1200);

#if 0
    m_pModelWidget = new QtOSGWidget(QtOSGWidget::E_OSG_SHOW_TYPE_MODEL2, this);
    this->setCentralWidget(m_pModelWidget);


    //    m_pModelWidget->pOSGManager()->getOsgHandler()->m_pCamera->setViewMatrixAsLookAt(osg::Vec3d(0.0, 6378137*10, 0.0), osg::Vec3d(0.0, 0.0, 0.0), osg::Vec3d(0.0, 0.0, 1.0));

    osg::ref_ptr<osg::Group> pGroup = new osg::Group;

    auto appendearth = [](const osg::Vec3f& pos, const osg::Vec3f& scale)
    {
        osgEarth::ProfileOptions profileOpts;

        //地图配置：设置缓存目录
        osgEarth::Drivers::FileSystemCacheOptions cacheOpts;
        std::string cacheDir = "D:/Work/OSGNewBuild/tmp2";
        cacheOpts.rootPath() = cacheDir;

        osgEarth::MapOptions mapOpts;
        mapOpts.cache() = cacheOpts;
        mapOpts.profile() = profileOpts;

        //创建地图节点
        osg::ref_ptr<osgEarth::Map> map = new osgEarth::Map(mapOpts);
        osg::ref_ptr<osgEarth::MapNode> mapNode = new osgEarth::MapNode(map);

#if 0 \
    //        osgEarth::Drivers::GDALOptions gdal; \
    //        gdal.url() = "D:/earth/world.tif"; \
    //        osg::ref_ptr<osgEarth::ImageLayer> layer = new osgEarth::ImageLayer("BlueMarble", gdal); \
    //        map->addLayer(layer);
#else
        osgEarth::Drivers::XYZOptions tileOptions;
        tileOptions.url() = "F:/map/sc/Bing/Satellite/{z}/{x}-{y}.jpg";
        tileOptions.profile()->namedProfile() = ("spherical-mercator");
        osgEarth::ImageLayerOptions imageLayeroptions = osgEarth::ImageLayerOptions("map", tileOptions);

        // 添加一个影像图层（例如，OpenStreetMap）
        osg::ref_ptr<osgEarth::ImageLayer> layer = new osgEarth::ImageLayer(imageLayeroptions);
        map->addLayer(layer);
#endif

        osg::ref_ptr<osg::MatrixTransform > _MatrixTransform = new osg::MatrixTransform();

        osg::Matrix matrix;
        matrix.makeScale(scale);  // 沿 X 轴平移 5
        _MatrixTransform->setMatrix(matrix);
        _MatrixTransform->addChild(mapNode);

        osg::ref_ptr<osg::MatrixTransform > _MatrixTransform2 = new osg::MatrixTransform();
        osg::Matrix matrix2;
        matrix2.makeTranslate(pos);
        _MatrixTransform2->setMatrix(matrix2);
        _MatrixTransform2->addChild(_MatrixTransform);
        return _MatrixTransform2;
    };
    pGroup->addChild(appendearth(osg::Vec3(10000, 0.0f, 0.0f), osg::Vec3(1.0/6378137.0f*1000, 1.0/6378137.0f*1000, 1.0/6378137.0f*1000)));
#else

    m_pModelWidget = new QtOSGWidget(QtOSGWidget::E_OSG_SHOW_TYPE_MODEL, this);
    this->setCentralWidget(m_pModelWidget);


    m_pModelWidget->pOSGManager()->getOsgHandler()->m_pCamera->setViewMatrixAsLookAt(osg::Vec3d(70.0, 0.0, 0.0), osg::Vec3d(0.0, 0.0, 0.0), osg::Vec3d(0.0, 0.0, 1.0));
    osg::ref_ptr<osg::Group> pGroup = new osg::Group;
    // 创建地球模型
    //    std::string tilesetPath = "D:/project/WorkProject_20240402001152/bin/win64/map";

    //    std::string tilesetPath = "F:/Cache/SaveMapTiles/Google/Satellite";
    std::string tilesetPath = "F:/map/sc/Bing/Satellite";
    EarthModel* earth = new EarthModel(EARTH_RADIUS_COORDNATE, tilesetPath);

    // 不再需要单独添加经纬网格线，因为已经集成到SphereTile中
    // LatLonGrid* grid = new LatLonGrid(EARTH_RADIUS_COORDNATE * 1.001f, 1.5f, 10, 10);
    // pGroup->addChild(grid);

    // 添加交点标记
    IntersectionMarker* marker = new IntersectionMarker(earth, 0.2f);
    pGroup->addChild(marker);


    m_pModelWidget->pOSGManager()->getOsgHandler()->m_pViewer->addEventHandler(new KeyboardEventHandler(earth->getTileManager()));
    // 添加缩放事件处理器
    ZoomEventHandler* zoomHandler = new ZoomEventHandler(earth);
    zoomHandler->setIntersectionMarker(marker);
    m_pModelWidget->pOSGManager()->getOsgHandler()->m_pViewer->addEventHandler(zoomHandler);

    // 添加瓦片加载状态显示
    osg::Camera* hudCamera = createHUDCamera(0, 1024, 0, 768);
    osgText::Text* statusText = createText(osg::Vec3(10, 80, 0), "Loading tiles...", 15);
    statusText->setUpdateCallback(new TileLoadingStatusCallback(earth->getTileManager()));

    osg::Geode* hudGeode = new osg::Geode;
    hudGeode->addDrawable(statusText);
    hudCamera->addChild(hudGeode);

    // 设置默认的光照
    osg::Light* light = new osg::Light;
    light->setPosition(osg::Vec4(5.0f, 5.0f, 5.0f, 1.0f));
    light->setAmbient(osg::Vec4(0.2f, 0.2f, 0.2f, 1.0f));
    light->setDiffuse(osg::Vec4(0.8f, 0.8f, 0.8f, 1.0f));
    light->setSpecular(osg::Vec4(1.0f, 1.0f, 1.0f, 1.0f));

    osg::LightSource* lightSource = new osg::LightSource;
    lightSource->setLight(light);

    // 创建根节点

    osg::ref_ptr<osg::OcclusionQueryNode> m_oqn = new osg::OcclusionQueryNode;
    m_oqn->addChild(earth);
    pGroup->addChild(m_oqn);
    pGroup->addChild(lightSource);
    pGroup->addChild(hudCamera);
#endif

    osgGA::TrackballManipulator* manipulator = dynamic_cast<osgGA::TrackballManipulator*>(m_pModelWidget->pOSGManager()->getOsgHandler()->m_pViewer->getCameraManipulator());

    if(manipulator)
    {
        manipulator->setAllowThrow(true);
    }

    //解决Lines or Annotations (FeatureNode, etc.) 不被渲染的问题
    osgEarth::GLUtils::setGlobalDefaults(m_pModelWidget->pOSGManager()->getOsgHandler()->m_pCamera->getOrCreateStateSet());

    //    m_pModelWidget->pOSGManager()->getModelSenceData()->HideGroundScene(false);
    m_pModelWidget->pOSGManager()->getOsgHandler()->m_pCamera->setClearColor(osg::Vec4(0.0, 0.0, 0.0, 0.5f));
    m_pModelWidget->pOSGManager()->getModelSenceData()->addNode(pGroup);

}

MainWindow::~MainWindow()
{
    delete ui;
}
#endif

