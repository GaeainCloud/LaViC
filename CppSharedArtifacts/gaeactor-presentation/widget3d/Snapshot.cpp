#include "Snapshot.h"
#include <osgEarth/GeoMath>
#include <osgEarth/Terrain>
#include <osgEarth/TerrainEngineNode>
#include <osgUtil/RayIntersector>
#include <osgEarthAnnotation/ImageOverlay>
#include <osgEarthAnnotation/PlaceNode>

using namespace osgEarth;
using namespace osgEarth::Annotation;
using namespace osgEarth::Features;
using namespace osgEarth::Symbology;

Snapshot::Snapshot(const osgEarth::SpatialReference *geoSRS)
    :_geoSRS(geoSRS)
    ,_cameraIconImage(nullptr)
{
}

//检测从传感器发射出来的射线与地球是否相交
//如果相交，pointLLA表示交点位置，返回true
//否则，pointLLA表示射线方向与大气层的切点，返回false
bool rayIntersectEarth(osgEarth::MapNode* mapNode, osg::Vec3d sensorWorldPos, osg::Vec3d direction, osg::Vec3d& pointLLA, osg::Vec3d& pointWorld)
{
    bool ret = false;
    //射线求交
    osg::ref_ptr<osgUtil::RayIntersector> ri =
        new osgUtil::RayIntersector(sensorWorldPos, direction);
    ri->setIntersectionLimit(ri->LIMIT_NEAREST);
    osgUtil::IntersectionVisitor iv(ri.get());
    mapNode->getTerrainEngine()->accept(iv);
    //检测视线与地形是否相交
    if (ri->containsIntersections())
    {
        pointWorld = ri->getIntersections().begin()->getWorldIntersectPoint();
        ret = true;
    }
    else//计算切点
    {
        auto lookEarthCenterDir = -sensorWorldPos;
        //传感器位置到地心的长度
        auto L = lookEarthCenterDir.normalize();
        //direction与传感器连接地心方向的夹角
        auto cosAngle = lookEarthCenterDir*direction;
        //如果夹角大于90度，修正一下，否则不能正确绘制四棱锥
        cosAngle = abs(cosAngle);
        //切点到传感器距离
        auto TLength = L*cosAngle;
        //切点位置
        pointWorld = sensorWorldPos + direction*TLength;
        ret = false;
    }
    osgEarth::GeoPoint gp;
    gp.fromWorld(mapNode->getMapSRS(), pointWorld);
    pointLLA = gp.vec3d();
    return ret;
}

//************************************
// Method			计算矩形金字塔传感器覆盖地面区域范围，由四个点组成
//					这个金字塔类似相机视景体，只是不需要近裁剪面
// sensorWorldPos	传感器世界坐标
// lookDir			传感器正摄方向（世界坐标系）
// upDir			传感器上方向（世界坐标系）
// xFovHalf			传感器横截面X方向视场角的一半（角度）
// yFovHalf			传感器横截面Y方向视场角的一半（角度）
// coverArea		覆盖区域，LLA数组
// coverAreaWorld	覆盖区域，XYZ数组
// 返回组成覆盖区域顶点个数
//************************************
int computeRectangularPyramidSensorCoverArea(osgEarth::MapNode* mapNode,
    osg::Vec3d sensorWorldPos, osg::Vec3d lookDir, osg::Vec3d upDir,
    float xFovHalf, float yFovHalf, std::vector<osg::Vec3>& coverArea, std::vector<osg::Vec3d>& coverAreaWorld)
{
    //确保正摄方向单位化
    lookDir.normalize();
    //传感器横截面X方向向量
    osg::Vec3d xDir = lookDir^upDir;
    xDir.normalize();
    //传感器横截面Y方向向量
    osg::Vec3d yDir = xDir^lookDir;

    auto tanX = tan(osg::inDegrees(xFovHalf));
    auto tanY = tan(osg::inDegrees(yFovHalf));

    //四条楞方向
    auto edge1 = lookDir + xDir*tanX + yDir*tanY;
    edge1.normalize();//右上
    auto edge2 = lookDir + xDir*tanX - yDir*tanY;
    edge2.normalize();//右下
    auto edge3 = lookDir - xDir*tanX - yDir*tanY;
    edge3.normalize();//左下
    auto edge4 = lookDir - xDir*tanX + yDir*tanY;
    edge4.normalize();//左上
    std::vector<osg::Vec3d> edges;
    edges.push_back(edge1);
    edges.push_back(edge2);
    edges.push_back(edge3);
    edges.push_back(edge4);
    for (auto i = 0u; i < edges.size();i++)
    {
        osg::Vec3d pointLLA, pointWorld;
        //射线求交
        if (rayIntersectEarth(mapNode, sensorWorldPos, edges[i], pointLLA, pointWorld))
        {
            coverArea.push_back(pointLLA);
            coverAreaWorld.push_back(pointWorld);
        }
    }
    return coverArea.size();
}

void Snapshot::actionInteractTerrain(osg::Vec3 lla, osg::Vec3 hpr, osgEarth::MapNode* mapNode)
{
    //计算两个拍照位置的距离
    double dist = osgEarth::GeoMath::distance(lla, _lastLLA, _geoSRS);
    if(dist<100)
    {

    }
    else
    {
        _lastLLA=lla;

        osg::Vec3d sensorWorldPos, lookAtPoint;
        osgEarth::GeoPoint(_geoSRS, lla).toWorld(sensorWorldPos);
        osgEarth::GeoPoint(_geoSRS, lla.x(), lla.y(), 0).toWorld(lookAtPoint);
        osg::Vec3d lookDir = lookAtPoint - sensorWorldPos;
        lookDir.normalize();
        osg::Vec3d upDir = osg::Z_AXIS;
        float xFovHalf=15;
        float yFovHalf=10;
        std::vector<osg::Vec3> coverArea;
        std::vector<osg::Vec3d> coverAreaWorld;
        auto pointCnt = computeRectangularPyramidSensorCoverArea(mapNode, sensorWorldPos, lookDir, upDir, xFovHalf, yFovHalf, coverArea, coverAreaWorld);
        //地球覆盖区域部分
        osgEarth::Symbology::Geometry* polyGround = new osgEarth::Symbology::Polygon();
        for (auto lla : coverArea)
        {
            polyGround->push_back(lla);
        }
        osgEarth::Symbology::Style styleGround;
        styleGround.getOrCreate<osgEarth::Symbology::PolygonSymbol>()->fill()->color() = osgEarth::Symbology::Color(osgEarth::Symbology::Color::Yellow, 0.8);
        styleGround.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->clamping() = osgEarth::Symbology::AltitudeSymbol::CLAMP_TO_TERRAIN;
        styleGround.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->technique() = osgEarth::Symbology::AltitudeSymbol::TECHNIQUE_DRAPE;
        osgEarth::Features::Feature* featureGround = new osgEarth::Features::Feature(polyGround, mapNode->getMapSRS());
        osgEarth::Annotation::FeatureNode* featureNodeGround = new osgEarth::Annotation::FeatureNode(featureGround, styleGround);
        addChild(featureNodeGround);
    }
}

void Snapshot::action(osg::Vec2d lonlat, osg::Vec3 hpr, float planeAlt, osgEarth::MapNode* mapNode)
{
    //地面对应的拍照区域
    osgEarth::Symbology::Geometry* polyGround = new osgEarth::Symbology::Polygon();
    auto lon = lonlat.x();
    auto lat = lonlat.y();
    auto heading=hpr.x();
    double w=100;
    double h=50;
    double angle1=atan(w/h);
    double angle2=osg::PI_2-angle1;
    double distance=w/2/sin(angle1);
    for(int i=0;i<4;i++)
    {
        double delta=0;
        if(i==0)
            delta=angle1;
        else if(i==1)
            delta=angle1+angle2*2;
        else if(i==2)
            delta=angle1*3+angle2*2;
        else
            delta=angle1*3+angle2*4;
        double bearingRad=D2R(heading)+delta;
        if(bearingRad>osg::PI*2)
            bearingRad-=osg::PI*2;
        double out_latRad, out_lonRad;
        osgEarth::GeoMath::destination(D2R(lat), D2R(lon), bearingRad, distance, out_latRad, out_lonRad);
        polyGround->push_back(R2D(out_lonRad), R2D(out_latRad));
    }
    osgEarth::Symbology::Style styleGround;
    styleGround.getOrCreate<osgEarth::Symbology::PolygonSymbol>()->fill()->color() = osgEarth::Symbology::Color(osgEarth::Symbology::Color::White, 0.3);
    styleGround.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->clamping() = osgEarth::Symbology::AltitudeSymbol::CLAMP_TO_TERRAIN;
    styleGround.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->technique() = osgEarth::Symbology::AltitudeSymbol::TECHNIQUE_DRAPE;
    osgEarth::Features::Feature* featureGround = new osgEarth::Features::Feature(polyGround, _geoSRS);
    osgEarth::Annotation::FeatureNode* featureNodeGround = new osgEarth::Annotation::FeatureNode(featureGround, styleGround);
    addChild(featureNodeGround);

    //地面上贴一个照相机图片
    if(_cameraIconImage==nullptr)
        //_cameraIconImage = osgDB::readRefImageFile( eqnx_mapview_qwidget_mapIcon_path + "mark-camera.png" );
    if (_cameraIconImage.valid())
    {
        osgEarth::Annotation::ImageOverlay* imageOverlay = new osgEarth::Annotation::ImageOverlay(mapNode, _cameraIconImage.get());
        double size=0.0002;
        imageOverlay->setBoundsAndRotation(Bounds( lon-size, lat-size, lon+size, lat+size), osgEarth::Angular(heading) );
        addChild( imageOverlay );
    }

    //拍照时飞机的位置添加一个照相机图片
    osgEarth::Symbology::Style styleAir;
    styleAir.getOrCreate<osgEarth::Symbology::IconSymbol>()->setImage(_cameraIconImage);
    auto placeNode = new osgEarth::Annotation::PlaceNode(GeoPoint(_geoSRS, lon,lat, planeAlt), "", styleAir);
    //需要注册一下，否则无法被RTTPicker拾取
    //osgEarth::Registry::objectIndex()->tagNode(placeNode,placeNode);
    addChild(placeNode);
}

void Snapshot::clear()
{
    removeChildren(0, getNumChildren());
}

void Snapshot::toggleVisible()
{
    auto mask=getNodeMask();
    mask=~mask;
    setNodeMask(mask);
}

