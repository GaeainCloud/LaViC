#pragma execution_character_set("utf-8")

#include "map2dwidget.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <QKeyEvent>
#include <QDateTime>
#include <QTimer>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>
#include <glm/gtx/matrix_decompose.hpp>
#include <glm/gtx/euler_angles.hpp>
#include <QOpenGLContext>
#include <QSurface>
#include <QThread>
#include <QImage>
#include <QDir>
#include <QJsonArray>
#include <QJsonObject>
#include <QOffscreenSurface>
#include <QOpenGLShaderProgram>
//#include <QOpenGLContext>

#include "./src/OriginalDateTime.h"
#include "LocationHelper.h"
#include <h3Index.h>
#include "../components/Triangluation.h"
#include <QCoreApplication>
#include <QOpenGLFunctions>
#include <QOpenGLExtraFunctions>
#include <iostream>
#include <glm/fwd.hpp>
#include <QPushButton>
#include <QComboBox>
#include <QLabel>
#include <QRect>
#include "Shader.h"
#include "maprender.h"
#include "maptexturebuffer.h"
#include "maprendererfbo.h"
#include "../components/Triangluation.h"
#include "settingsconfig.h"
#include "widget3d/QtOsgWidget.h"



#include "src/OriginalThread.h"
#include "runningmodeconfig.h"

MapRenderThread::MapRenderThread(QSurface* surface, QOpenGLContext* mainContext, Map2dWidget* parent)
    : QThread(parent)
    , m_mainContext(mainContext)
    , m_surface(surface)
    , _setDefaultFboId(false)
    , _pause(true)//默认暂停渲染，接收到场景准备好信号之后再启动
    , m_pMapWidget(parent)
{
    m_renderContext = new QOpenGLContext;
    m_renderContext->setFormat(m_mainContext->format());
    m_renderContext->setShareContext(m_mainContext);
    m_renderContext->create();
    m_renderContext->moveToThread(this);

}

QOpenGLContext* MapRenderThread::renderContext() const
{
    return m_renderContext;
}

MapRenderThread::~MapRenderThread()
{
    m_running = false;
    wait();
}

QMutex* MapRenderThread::getRendererMutex()
{
    return &_renderOSGSceneMutex;
}

// called in UI thread
void MapRenderThread::setNewSize(int width, int height)
{
    QMutexLocker lock(&_resizeMutex);
    m_width = width;
    m_height = height;
}


void MapRenderThread::stop()
{
    m_running = false;
}


// called in render thread
void MapRenderThread::run()
{
    //    m_renderContext->makeCurrent(m_surface);

    //    TextureBuffer::instance()->createTexture(m_renderContext);

    //    Renderer renderer(m_renderContext);

    while (m_running)
    {
        //        int width = 512;
        //        int height = 512;
        //        {
        //            QMutexLocker lock(&_resizeMutex);
        //            width = m_width;
        //            height = m_height;
        //        }
        //        renderer.begin();
        //        renderer.render(width, height, m_pMapWidget,m_renderContext);
        //        renderer.end();
        //        renderer.readPixel(0,0);
        //        TextureBuffer::instance()->updateTexture(m_renderContext, width, height);
        //通知GLWidget::update
        emit imageReady();
        stdutils::OriDateTime::sleep(16);
    }

    //TextureBuffer::instance()->deleteTexture(m_renderContext);
}

Map2dWidget::Map2dWidget(E_MAP_MODE eMapMode, QWidget* parent)
    : QOpenGLWidget(parent)
    , m_maprender(nullptr)
    , m_eMapMode(eMapMode)
{

    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
    {
        SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap = false;
    }

    MapRender::E_RENDER_MODE eRenderMode = MapRender::E_RENDER_MODE_DISPLAY;
    switch (m_eMapMode)
    {
    case E_MAP_MODE_DISPLAY:eRenderMode = MapRender::E_RENDER_MODE_DISPLAY; break;
    case E_MAP_MODE_DISPLAY_REVIEW:eRenderMode = MapRender::E_RENDER_MODE_DISPLAY_REVIEW; break;
    case E_MAP_MODE_SELECT:eRenderMode = MapRender::E_RENDER_MODE_SELECT; break;
    case E_MAP_MODE_SELECT_PATH:eRenderMode = MapRender::E_RENDER_MODE_SELECT_PATH; break;
    default:
        break;
    }
    m_maprender = new MapRender(eRenderMode);
    //    qRegisterMetaType<LAT_LNG>("LAT_LNG");
    setWindowTitle("Gaeactor-Display");
    setFocusPolicy(Qt::StrongFocus);
    QSurfaceFormat format = this->format();
    format.setSamples(8);
    format.setStencilBufferSize(8);
    format.setSwapBehavior(QSurfaceFormat::DoubleBuffer);
    this->setFormat(format);

    bPressed = false;

    setMouseTracking(true);

//    m_maprender->rtesetZoom();
//    projectionmercator::GeoLatLngRect targetArea(ptagAirPortInfo->topleft,ptagAirPortInfo->bottomright);
//    m_maprender->scaleTo(targetArea);

//    //m_maprender->moveTo(LAT_LNG(ptagAirPortInfo->center.lat, ptagAirPortInfo->center.lng));
//    //auto lat = m_maprender->screenCenterToLatLng();
//    m_maprender->requestTiles();
}

Map2dWidget::~Map2dWidget()
{
    if (mapshader)
    {
        delete mapshader;
    }

    if (m_lineelementshader)
    {
        delete m_lineelementshader;
    }

    if (m_trielementshader)
    {
        delete m_trielementshader;
    }

    //    if (m_thread&&m_thread->isRunning())
    //    {
    //        m_thread->stop();
    //        m_thread->quit();
    //        m_thread->wait();
    //        //因为线程用到了QWaitCondition阻塞，所以这里不能wait，否则程序无法完全退出
    //        m_thread->terminate();
    //        //m_thread->wait();
    //        delete m_thread;
    //    }
}

void Map2dWidget::render(QOpenGLContext* _renderContext)
{
    m_maprender->render(_renderContext, m_lineelementshader, m_trielementshader, mapshader, m_pTextshader, m_lineubouniform, m_triubouniform);
}

void Map2dWidget::clearGeoData()
{
    auto itor = m_geoDrawItems.begin();
    while (itor != m_geoDrawItems.end())
    {
        if (m_maprender)
        {
            m_maprender->clearElementData((DrawItem::ENUM_TYPE)(itor->second), itor->first);
        }
        itor++;
    }
    m_geoDrawItems.clear();

    auto _geoDrawEntityItemsitor = m_geoDrawEntityItems.begin();
    while (_geoDrawEntityItemsitor != m_geoDrawEntityItems.end())
    {
        if (m_maprender)
        {
            m_maprender->clearEntityItem(*_geoDrawEntityItemsitor);
        }
        _geoDrawEntityItemsitor++;
    }
    m_geoDrawEntityItems.clear();
}

void Map2dWidget::drawDataToHex(const TYPE_ULID& uildsrc,
                                const TYPE_ULID& agentid,
                                const TYPE_ULID& sensingmediaid,
                                const HEXIDX_HGT_ARRAY& hexidxslistTMP,
                                const POLYGON_LIST& polygonlist,
                                E_DRAW_TYPE drawType,
                                const std::unordered_map<H3INDEX, QColor>& HEXIDX_COLOR_LIST,
                                bool bFiill)
{
    QColor polygon_cl = QColor(0, 255, 255, 64);
    QColor line_cl = QColor(0, 255, 255, 255);
    QColor point_cl = QColor(0, 255, 255, 255);


    bool bNeedTrans84GC = false;
    if (!SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
    {
        bNeedTrans84GC = true;
    }
    else
    {
        bNeedTrans84GC = m_maprender->bTransfer();
    }
    switch (drawType)
    {
    case Map2dWidget::E_DRAW_TYPE_POINTS:
    {
        if (m_maprender)
        {
            if (hexidxslistTMP.empty() && polygonlist.empty())
            {
                m_maprender->clearElementData(DrawItem::ENUM_TYPE_POINTS_MULTI, uildsrc);
            }
            std::vector<LAT_LNG> geoPosList;
            geoPosList.resize(hexidxslistTMP.size());
            for (int i = 0; i < hexidxslistTMP.size(); i++)
            {
                LatLng ptt;
                LocationHelper::doCell(ptt, hexidxslistTMP.at(i).PARAM_seq_hexidx_element);
                geoPosList[i].lat = LocationHelper::radianToDegree(ptt.lat);
                geoPosList[i].lng = LocationHelper::radianToDegree(ptt.lng);
            }
            if (!geoPosList.empty())
            {
                m_maprender->updateElementData(DrawItem::ENUM_TYPE_POINTS_MULTI, uildsrc, geoPosList, point_cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
            }
        }
    }
    break;
    case Map2dWidget::E_DRAW_TYPE_BOUNDARY_POLYGON:
    {
        if (hexidxslistTMP.empty() && polygonlist.empty())
        {
            if (m_maprender)
            {
#if 0
                m_maprender->clearElementData(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI, uildsrc);
#else
                if (bFiill)
                {
#if 1
                    m_maprender->clearElementData(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI, uildsrc);
#else
                    m_maprender->clearElementData(DrawItem::ENUM_TYPE_POLYGON_MULTI, uildsrc);
#endif
                }
#endif
                m_maprender->clearElementData(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, uildsrc);
            }
        }
        else
        {
            if (m_maprender)
            {
#if 0
                QVector<LAT_LNG> geoposlist;
                //LocationHelper::getHexidxsBoundaryConvexHull(geoposlist,hexidxslist);
                LocationHelper::getHexidxsConvexHull(geoposlist, hexidxslist);
                std::vector<LAT_LNG> geoPosList;
                geoPosList.resize(geoposlist.size());
                for (int i = 0; i < geoposlist.size(); i++)
                {
                    geoPosList[i].lat = geoposlist.at(i).latitude();
                    geoPosList[i].lng = geoposlist.at(i).longitude();
                }
                if (bFiill)
                {
                    m_maprender->updateElementData(DrawItem::ENUM_TYPE_POLYGON_MULTI, uildsrc, geoPosList, polygon_cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
                }
                m_maprender->updateElementData(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, uildsrc, geoPosList, line_cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
#else

                std::vector<LAT_LNG> geoPosList;
#if 1
                geoPosList.resize(polygonlist.size());
                for (int i = 0; i < polygonlist.size(); i++)
                {
                    geoPosList[i].lat = ((double)(polygonlist.at(i).PARAM_latitude) / LON_LAT_ACCURACY);
                    geoPosList[i].lng = ((double)(polygonlist.at(i).PARAM_longitude) / LON_LAT_ACCURACY);
                }
                //QColor color(255, 255, 0, 255);
                //m_maprender->updateElementData(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, uildsrc, geoPosList, line_cl,(DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE),false);
                //m_maprender->updateElementData(DrawItem::ENUM_TYPE_LINES_STIPPLE_MULTI, uildsrc, geoPosList, line_cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE),false);

                //bNeedTrans84GC = true;

                if (bFiill)
                {
#if 1
                    std::tuple< std::vector<TRIANGLE>, std::vector<LAT_LNG>> vals;
                    if (geoPosList.size() >= 5)
                    {
                        vals = TriangluationHelper::generateTriangleByTriangle(geoPosList);
                    }

                    std::vector<TRIANGLE>& out_triangles_index = std::get<0>(vals);
                    std::vector<LAT_LNG>& out_points_data = std::get<1>(vals);

#if 0
                    std::vector<LAT_LNG> out_points;
                    out_points.reserve(out_triangles_index.size() * 3);
                    for (size_t i = 0; i < out_triangles_index.size(); i++)
                    {
                        out_points.push_back(out_points_data.at(out_triangles_index.at(i).m_a));
                        out_points.push_back(out_points_data.at(out_triangles_index.at(i).m_b));
                        out_points.push_back(out_points_data.at(out_triangles_index.at(i).m_c));
                        //                    std::vector<LAT_LNG> out_pointsTmp;
                        //                    out_pointsTmp.push_back(out_points_data.at(out_triangles_index.at(i).m_a));
                        //                    out_pointsTmp.push_back(out_points_data.at(out_triangles_index.at(i).m_b));
                        //                    out_pointsTmp.push_back(out_points_data.at(out_triangles_index.at(i).m_c));
                        //                    m_maprender->updateElementData(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, cc++, out_pointsTmp, cl3,(DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE));
                    }
                    m_maprender->updateElementData(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI, uildsrc, out_points, polygon_cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
#else
                    m_maprender->updateElementIndexAndData(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI, uildsrc, out_triangles_index, out_points_data, polygon_cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
#endif
#else
                    m_maprender->updateElementData(DrawItem::ENUM_TYPE_POLYGON_MULTI, uildsrc, geoPosList, polygon_cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
#endif
                }
                m_maprender->updateElementData(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, uildsrc, geoPosList, line_cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
#else
                std::vector<LAT_LNG> geoPosList_points;

                geoPosList_points.resize(polygonlist.size());
                for (int i = 0; i < polygonlist.size(); i++)
                {
                    geoPosList_points[i].lat = ((double)(polygonlist.at(i).PARAM_latitude) / LON_LAT_ACCURACY);
                    geoPosList_points[i].lng = ((double)(polygonlist.at(i).PARAM_longitude) / LON_LAT_ACCURACY);
                }

                //auto vals = TriangluationHelper::generateTriangleByGPC(geoPosList_points);

                //for (auto it : vals)
                //{
                //	for (auto item : it)
                //	{
                //		geoPosList.push_back(item);
                //	}
                //}
                std::tuple< std::vector<TRIANGLE>, std::vector<LAT_LNG>> vals;
                if (geoPosList_points.size() >= 5)
                {
                    vals = TriangluationHelper::generateTriangleByTriangle(geoPosList_points);
                }

                std::vector<TRIANGLE>& out_triangles_index = std::get<0>(vals);
                std::vector<LAT_LNG>& out_points_data = std::get<1>(vals);

#if 0
                std::vector< std::vector<LAT_LNG>> result;
                geoPosList.reserve(out_triangles_index.size() * 3);
                for (size_t i = 0; i < out_triangles_index.size(); i++)
                {
                    geoPosList.push_back(out_points_data.at(out_triangles_index.at(i).m_a));
                    geoPosList.push_back(out_points_data.at(out_triangles_index.at(i).m_b));
                    geoPosList.push_back(out_points_data.at(out_triangles_index.at(i).m_c));
                }
                m_maprender->updateElementData(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI, uildsrc, geoPosList, polygon_cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
                //m_maprender->updateElementData(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, uildsrc, geoPosList, line_cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
#else
                m_maprender->updateElementIndexAndData(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI, uildsrc, out_triangles_index, out_points_data, polygon_cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
#endif
#endif
#endif
            }
        }
    }
    break;
    case Map2dWidget::E_DRAW_TYPE_HEX_POLYGON:
    {
        static std::unordered_map<TYPE_ULID, std::unordered_map<H3INDEX, QColor>> polygonlist_;
        if (hexidxslistTMP.empty() && polygonlist.empty())
        {
            auto polygonlistitor = polygonlist_.find(uildsrc);
            if (polygonlistitor != polygonlist_.end())
            {
                std::unordered_map<H3INDEX, QColor>::iterator itor = polygonlist_[uildsrc].begin();
                while (itor != polygonlist_[uildsrc].end())
                {
                    H3INDEX oldh3index = itor->first;
                    if (m_maprender)
                    {
                        if (bFiill)
                        {
                            m_maprender->clearElementData(DrawItem::ENUM_TYPE_POLYGON_MULTI, uildsrc + oldh3index);
                        }
                        m_maprender->clearElementData(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, uildsrc + oldh3index);
                    }
                    itor++;
                }
                polygonlist_[uildsrc].clear();
                polygonlist_.erase(polygonlistitor);
            }
        }
        else
        {
            if (m_maprender)
            {
                QVector<H3INDEX> _existindex;
                if (polygonlist_.find(uildsrc) != polygonlist_.end())
                {
                    std::unordered_map<H3INDEX, QColor>::iterator itor = polygonlist_[uildsrc].begin();
                    while (itor != polygonlist_[uildsrc].end())
                    {
                        H3INDEX oldh3index = itor->first;
                        QColor oldh3indexcl = itor->second;
                        auto h3itor = std::find_if(hexidxslistTMP.begin(), hexidxslistTMP.end(), [&](const HEXIDX_HGT_ARRAY::value_type& val) {
                            return oldh3index == val.PARAM_seq_hexidx_element;
                        });
                        if (h3itor == hexidxslistTMP.end())
                        {
                            if (bFiill)
                            {
                                m_maprender->clearElementData(DrawItem::ENUM_TYPE_POLYGON_MULTI, uildsrc + oldh3index);
                            }
                            m_maprender->clearElementData(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, uildsrc + oldh3index);

                            itor = polygonlist_[uildsrc].erase(itor);
                            continue;
                        }
                        else
                        {
                            QColor clnew = polygon_cl;

                            auto itor = HEXIDX_COLOR_LIST.find(oldh3index);
                            if (itor != HEXIDX_COLOR_LIST.end())
                            {
                                clnew = itor->second;
                            }

                            if (clnew == oldh3indexcl)
                            {
                                _existindex.push_back(oldh3index);
                            }
                        }
                        itor++;
                    }
                }
                else
                {
                    polygonlist_.insert(std::make_pair(uildsrc, std::unordered_map<H3INDEX, QColor>()));
                }

                HEXIDX_ARRAY hexidxslist;
                hexidxslist.resize(hexidxslistTMP.size());
                for(int index= 0; index < hexidxslistTMP.size(); index++)
                {
                    hexidxslist[index] = hexidxslistTMP.at(index).PARAM_seq_hexidx_element;
                }

                std::vector<std::tuple<H3INDEX, CellBoundary>> boundarys;
                LocationHelper::getIndexBoundary(boundarys, hexidxslist);
                //				for (auto boundaryitem : boundarys)
                for (int m = 0; m < boundarys.size(); m++)
                {
                    auto boundaryitem = boundarys.at(m);

                    H3INDEX h3index = std::get<0>(boundaryitem);

                    auto itor = HEXIDX_COLOR_LIST.find(h3index);
                    if (itor != HEXIDX_COLOR_LIST.end())
                    {
                        polygon_cl = itor->second;
                        line_cl = itor->second;
                    }

                    if (!_existindex.contains(h3index))
                    {
                        auto polygonlist_itor = polygonlist_.find(uildsrc);
                        if (polygonlist_itor != polygonlist_.end())
                        {
                            auto h3index_itor = polygonlist_itor->second.find(h3index);
                            if (h3index_itor != polygonlist_itor->second.end())
                            {
                                h3index_itor->second = polygon_cl;
                            }
                            else
                            {
                                polygonlist_itor->second.insert(std::make_pair(h3index, polygon_cl));
                            }
                        }
                        else
                        {
                            polygonlist_[uildsrc].insert(std::make_pair(h3index, polygon_cl));
                        }
                        CellBoundary boundary = std::get<1>(boundaryitem);
                        std::vector<LAT_LNG> geoPosList;
                        geoPosList.resize(boundary.numVerts);
                        for (int v = 0; v < boundary.numVerts; v++)
                        {
                            geoPosList[v].lat = LocationHelper::radianToDegree(boundary.verts[v].lat);
                            geoPosList[v].lng = LocationHelper::radianToDegree(boundary.verts[v].lng);
                        }
                        if (!geoPosList.empty())
                        {
                            if (bFiill)
                            {
                                m_maprender->updateElementData(DrawItem::ENUM_TYPE_POLYGON_MULTI, uildsrc + h3index, geoPosList, polygon_cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
                            }
                            m_maprender->updateElementData(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, uildsrc + h3index, geoPosList, line_cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
                        }
                    }
                }
            }
        }
    }
    break;
    default:
        break;
    }
}

void Map2dWidget::drawLatLngToHex(const std::vector<LAT_LNG>& originLatLngs, const QColor& color1, bool bDrawDynamic, int32_t res)
{
    uint64_t item_id;
    bool bNeedTrans84GC = true;
    std::vector <LatLng> latlngs_boundary;
    latlngs_boundary.resize(originLatLngs.size());
    for (int i = 0; i < originLatLngs.size(); i++)
    {
        latlngs_boundary[i].lat = LocationHelper::degreeToRadian(originLatLngs.at(i).lat);
        latlngs_boundary[i].lng = LocationHelper::degreeToRadian(originLatLngs.at(i).lng);
    }

    HEXIDX_ARRAY hexidxslist;
    if (res == -1)
    {
        LocationHelper::getPolygonIndex(hexidxslist, latlngs_boundary, INDEX_MAX_SIZE);
    }
    else
    {
        LocationHelper::getPolygonResulutionIndex(hexidxslist, latlngs_boundary, res);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#if 0
    QVector<H3INDEX> _existindex;
    std::vector<std::tuple<H3INDEX, CellBoundary>> boundarys = LocationHelper::getIndexBoundary(hexidxslist);
    for (auto boundaryitem : boundarys)
    {
        H3INDEX h3index = std::get<0>(boundaryitem);
        if (!_existindex.contains(h3index))
        {
            //polygonlist_[uildsrc].push_back(h3index);
            CellBoundary boundary = std::get<1>(boundaryitem);
            std::vector<LAT_LNG> geoPosList;
            for (int v = 0; v < boundary.numVerts; v++)
            {
                geoPosList.push_back(LAT_LNG{ LocationHelper::radianToDegree(boundary.verts[v].lat),LocationHelper::radianToDegree(boundary.verts[v].lng) });
            }
            if (!geoPosList.empty())
            {
                QColor color = color1;
                item_id = FunctionAssistant::generate_random_positive_uint64();
                if (bDrawDynamic)
                {
                    m_geoDrawItems.insert(std::make_pair(item_id, DrawItem::ENUM_TYPE_POLYGON_MULTI));
                }
                m_maprender->updateElementData(DrawItem::ENUM_TYPE_POLYGON_MULTI, item_id, geoPosList, color, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
                color.setAlpha(128);
                item_id = FunctionAssistant::generate_random_positive_uint64();
                if (bDrawDynamic)
                {
                    m_geoDrawItems.insert(std::make_pair(item_id, DrawItem::ENUM_TYPE_LINES_STRIP_MULTI));
                }
                m_maprender->updateElementData(DrawItem::ENUM_TYPE_LINES_STRIP_MULTI, item_id, geoPosList, color, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
            }
        }
    }
#else

    if (hexidxslist.empty())
    {
        if (bDrawDynamic)
        {
            auto itor = m_geoDrawItems.begin();
            while (itor != m_geoDrawItems.end())
            {
                if (m_maprender && (DrawItem::ENUM_TYPE)(itor->second) == DrawItem::ENUM_TYPE_POINTS_MULTI)
                {
                    m_maprender->clearElementData((DrawItem::ENUM_TYPE)(itor->second), itor->first);
                    itor = m_geoDrawItems.erase(itor);
                    continue;
                }
                itor++;
            }
        }
    }
    std::vector<LAT_LNG> geoPosList;
    geoPosList.resize(hexidxslist.size());
    for (int i = 0; i < hexidxslist.size(); i++)
    {
        H3INDEX h3index = hexidxslist.at(i);
        LatLng ptt;
        LocationHelper::doCell(ptt, h3index);
        geoPosList[i].lat = LocationHelper::radianToDegree(ptt.lat);
        geoPosList[i].lng = LocationHelper::radianToDegree(ptt.lng);
    }
    if (!geoPosList.empty())
    {
        QColor color(255, 0, 255, 255);
        item_id = FunctionAssistant::generate_random_positive_uint64();
        if (bDrawDynamic)
        {
            m_geoDrawItems.insert(std::make_pair(item_id, ENUM_TYPE_POINTS_MULTI));
        }
        m_maprender->updateElementData(DrawItem::ENUM_TYPE_POINTS_MULTI, item_id, geoPosList, color, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
    }
#endif
}


void Map2dWidget::drawGeoData(const GeoJsonInfos& geoinfos, bool bDrawExtendArea, bool bDetail, bool bDrawDynamic)
{
    bool bNeedTrans84GC = false;
    if (!SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
    {
        bNeedTrans84GC = true;
    }
    else
    {
        bNeedTrans84GC = m_maprender->bTransfer();
    }

    uint64_t item_id;
    for (auto subcoordinates : geoinfos.subItem)
    {
        switch (geoinfos.type) {
        case E_GEOTYPE_POINT:
        {
            for (auto subcoordinatessub : subcoordinates.coordinates)
            {
                for (auto subcoordinatesitem : subcoordinatessub)
                {
                    item_id = FunctionAssistant::generate_random_positive_uint64();
                    if (bDrawDynamic)
                    {
                        m_geoDrawEntityItems.push_back(item_id);
                    }
                    m_maprender->appendEntityItem(item_id, subcoordinatesitem, 0, 0, 0, AGENT_ENTITY_PROPERTY_SENSOR_SPACE, 10.0, bNeedTrans84GC);
                    //                        std::vector<LAT_LNG> trackinglines;
                    //                        trackinglines.push_back(subcoordinatesitem);
                    //                        m_maprender->updateElementData(DrawItem::ENUM_TYPE_POINTS_MULTI, cc++, trackinglines, subcoordinates.m_color, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE));

                    if (bDetail)
                    {
                        HEXIDX_ARRAY hexidxslist;
                        H3INDEX h3index;
                        LocationHelper::getIndexInfo(h3index, subcoordinatesitem.lat, subcoordinatesitem.lng, INDEX_MAPPING_RESOLUTION_POINT_POS);
                        hexidxslist.push_back(h3index);

                        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                        QVector<H3INDEX> _existindex;
                        std::vector<std::tuple<H3INDEX, CellBoundary>> boundarys;
                        LocationHelper::getIndexBoundary(boundarys, hexidxslist);
                        for (auto boundaryitem : boundarys)
                        {
                            H3INDEX h3index = std::get<0>(boundaryitem);
                            if (!_existindex.contains(h3index))
                            {
                                CellBoundary boundary = std::get<1>(boundaryitem);
                                std::vector<LAT_LNG> geoPosList;
                                geoPosList.resize(boundary.numVerts);
                                for (int v = 0; v < boundary.numVerts; v++)
                                {
                                    geoPosList[v].lat = LocationHelper::radianToDegree(boundary.verts[v].lat);
                                    geoPosList[v].lng = LocationHelper::radianToDegree(boundary.verts[v].lng);
                                }
                                if (!geoPosList.empty())
                                {
                                    QColor color(0, 0, 255, 64);
                                    item_id = FunctionAssistant::generate_random_positive_uint64();
                                    if (bDrawDynamic)
                                    {
                                        m_geoDrawItems.insert(std::make_pair(item_id, ENUM_TYPE_POLYGON_MULTI));
                                    }
                                    m_maprender->updateElementData(DrawItem::ENUM_TYPE_POLYGON_MULTI, item_id, geoPosList, color, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);

                                    color = QColor(0, 0, 255, 128);
                                    item_id = FunctionAssistant::generate_random_positive_uint64();
                                    if (bDrawDynamic)
                                    {
                                        m_geoDrawItems.insert(std::make_pair(item_id, ENUM_TYPE_LINES_STRIP_MULTI));
                                    }
                                    m_maprender->updateElementData(DrawItem::ENUM_TYPE_LINES_STRIP_MULTI, item_id, geoPosList, color, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
                                }
                            }
                        }
                    }
                }
            }
        }
        break;
        case E_GEOTYPE_LINE:
        case E_GEOTYPE_MULITLINE:
        {
            std::vector<LAT_LNG> trackinglines;
            for (auto subcoordinatessub : subcoordinates.coordinates)
            {
                trackinglines.reserve(trackinglines.size() + subcoordinatessub.size());
                for (auto subcoordinatesitem : subcoordinatessub)
                {
                    trackinglines.push_back(subcoordinatesitem);
                }
            }

            if (!trackinglines.empty())
            {
                item_id = FunctionAssistant::generate_random_positive_uint64();
                if (bDrawDynamic)
                {
                    m_geoDrawItems.insert(std::make_pair(item_id, ENUM_TYPE_LINES_STRIP_MULTI));
                }
                m_maprender->updateElementData(DrawItem::ENUM_TYPE_LINES_STRIP_MULTI, item_id, trackinglines, subcoordinates.m_color, DrawElements::E_ELEMENT_TYPE_ROUTE, false, bNeedTrans84GC,subcoordinates.m_width);
            }


            {
                if (bDrawExtendArea)
                {
                    for (auto coordinatesExtenditem : subcoordinates.coordinatesExtend)
                    {
                        std::vector<LAT_LNG>& subcoordinates = std::get<0>(coordinatesExtenditem);

                        if (bDetail)
                        {
                            QColor color1 = FunctionAssistant::randColor(64);
                            drawLatLngToHex(subcoordinates, color1, bDrawDynamic, INDEX_MAPPING_RESOLUTION_AREA_POS);
                        }
                        QColor& clarea = std::get<1>(coordinatesExtenditem);
                        QColor areacl = QColor(clarea.red(), clarea.green(), clarea.blue(), 128);

                        std::tuple< std::vector<TRIANGLE>, std::vector<LAT_LNG>> vals;
                        if (subcoordinates.size() >= 5)
                        {
                            vals = TriangluationHelper::generateTriangleByTriangle(subcoordinates);
                        }

                        std::vector<TRIANGLE>& out_triangles_index = std::get<0>(vals);
                        std::vector<LAT_LNG>& out_points_data = std::get<1>(vals);
                        //                        std::vector< std::vector<LAT_LNG>> result;

#if 0
                        std::vector<LAT_LNG> out_points;
                        out_points.reserve(out_triangles_index.size() * 3);
                        for (size_t i = 0; i < out_triangles_index.size(); i++)
                        {
                            out_points.push_back(out_points_data.at(out_triangles_index.at(i).m_a));
                            out_points.push_back(out_points_data.at(out_triangles_index.at(i).m_b));
                            out_points.push_back(out_points_data.at(out_triangles_index.at(i).m_c));
                            //                    std::vector<LAT_LNG> out_pointsTmp;
                            //                    out_pointsTmp.push_back(out_points_data.at(out_triangles_index.at(i).m_a));
                            //                    out_pointsTmp.push_back(out_points_data.at(out_triangles_index.at(i).m_b));
                            //                    out_pointsTmp.push_back(out_points_data.at(out_triangles_index.at(i).m_c));
                            //                    m_maprender->updateElementData(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, cc++, out_pointsTmp, cl3,(DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE));
                        }
                        //                        result.emplace_back(std::move(out_points));
                        //                        for (auto it : result)
                        {
                            item_id = FunctionAssistant::generate_random_positive_uint64();
                            if (bDrawDynamic)
                            {
                                m_geoDrawItems.insert(std::make_pair(item_id, DrawItem::ENUM_TYPE_TRIGAGLES_MULTI));
                            }
                            //							m_maprender->updateElementData(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI, item_id, it, areacl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
                            m_maprender->updateElementData(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI, item_id, out_points, areacl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
                        }
#else
                        item_id = FunctionAssistant::generate_random_positive_uint64();
                        if (bDrawDynamic)
                        {
                            m_geoDrawItems.insert(std::make_pair(item_id, ENUM_TYPE_TRIGAGLES_MULTI));
                        }
                        m_maprender->updateElementIndexAndData(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI, item_id, out_triangles_index, out_points_data, areacl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);

                        //for (size_t i = 0; i < out_triangles_index.size(); i++)
                        //{
                        //    std::vector<LAT_LNG> out_pointsTmp;
                        //    out_pointsTmp.push_back(out_points_data.at(out_triangles_index.at(i).m_a));
                        //    out_pointsTmp.push_back(out_points_data.at(out_triangles_index.at(i).m_b));
                        //    out_pointsTmp.push_back(out_points_data.at(out_triangles_index.at(i).m_c));
                        //    item_id = FunctionAssistant::generate_random_positive_uint64();
                        //    if (bDrawDynamic)
                        //    {
                        //        m_geoDrawItems.insert(std::make_pair(item_id, DrawItem::ENUM_TYPE_LINES_LOOP_MULTI));
                        //    }
                        //    m_maprender->updateElementData(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, item_id, out_pointsTmp, cl3, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
                        //}
#endif
                        item_id = FunctionAssistant::generate_random_positive_uint64();
                        if (bDrawDynamic)
                        {
                            m_geoDrawItems.insert(std::make_pair(item_id, ENUM_TYPE_LINES_STRIP_MULTI));
                        }
                        m_maprender->updateElementData(DrawItem::ENUM_TYPE_LINES_STRIP_MULTI, item_id, subcoordinates, areacl, DrawElements::E_ELEMENT_TYPE_ROUTE, false, bNeedTrans84GC);
                    }
                }
            }
        }
        break;
        case E_GEOTYPE_POLYGON:
        case E_GEOTYPE_MULITPOLYGON:
        {
            if (!subcoordinates.name.isEmpty())
            {
                //m_maprender->drawText(cc++,subcoordinates.center, QColor(0, 0, 255), subcoordinates.name, 1, false);
            }
            for (auto listitem : subcoordinates.coordinates)
            {
                if (bDetail)
                {
                    //QColor color1 =  QColor(0, 0, 255, 64);
                    QColor color1 = FunctionAssistant::randColor(64);
                    drawLatLngToHex(listitem, color1, bDrawDynamic);
                }
                ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#if 1
                std::tuple< std::vector<TRIANGLE>, std::vector<LAT_LNG>> vals;
                if (listitem.size() >= 5)
                {
                    vals = TriangluationHelper::generateTriangleByTriangle(listitem);
                }

                std::vector<TRIANGLE>& out_triangles_index = std::get<0>(vals);
                std::vector<LAT_LNG>& out_points_data = std::get<1>(vals);
                std::vector< std::vector<LAT_LNG>> result;
                QColor cl = subcoordinates.m_color;
#if 0
                std::vector<LAT_LNG> out_points;
                out_points.reserve(out_triangles_index.size() * 3);
                for (size_t i = 0; i < out_triangles_index.size(); i++)
                {
                    out_points.push_back(out_points_data.at(out_triangles_index.at(i).m_a));
                    out_points.push_back(out_points_data.at(out_triangles_index.at(i).m_b));
                    out_points.push_back(out_points_data.at(out_triangles_index.at(i).m_c));
                    //                    std::vector<LAT_LNG> out_pointsTmp;
                    //                    out_pointsTmp.push_back(out_points_data.at(out_triangles_index.at(i).m_a));
                    //                    out_pointsTmp.push_back(out_points_data.at(out_triangles_index.at(i).m_b));
                    //                    out_pointsTmp.push_back(out_points_data.at(out_triangles_index.at(i).m_c));
                    //                    m_maprender->updateElementData(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, item_id, out_pointsTmp, cl3,(DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE),false,bNeedTrans84GC);
                }
                //result.emplace_back(std::move(out_points));
                //for (auto it : result)
                {
                    item_id = FunctionAssistant::generate_random_positive_uint64();
                    if (bDrawDynamic)
                    {
                        m_geoDrawItems.insert(std::make_pair(item_id, DrawItem::ENUM_TYPE_TRIGAGLES_MULTI));
                    }
                    //m_maprender->updateElementData(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI, item_id, it, cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
                    m_maprender->updateElementData(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI, item_id, out_points, cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
                }
#else
                item_id = FunctionAssistant::generate_random_positive_uint64();
                if (bDrawDynamic)
                {
                    m_geoDrawItems.insert(std::make_pair(item_id, ENUM_TYPE_TRIGAGLES_MULTI));
                }
                m_maprender->updateElementIndexAndData(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI, item_id, out_triangles_index, out_points_data, cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);

                //for (size_t i = 0; i < out_triangles_index.size(); i++)
                //{
                //    std::vector<LAT_LNG> out_pointsTmp;
                //    out_pointsTmp.push_back(out_points_data.at(out_triangles_index.at(i).m_a));
                //    out_pointsTmp.push_back(out_points_data.at(out_triangles_index.at(i).m_b));
                //    out_pointsTmp.push_back(out_points_data.at(out_triangles_index.at(i).m_c));
                //    item_id = FunctionAssistant::generate_random_positive_uint64();
                //    if (bDrawDynamic)
                //    {
                //        m_geoDrawItems.insert(std::make_pair(item_id, DrawItem::ENUM_TYPE_LINES_LOOP_MULTI));
                //    }
                //    m_maprender->updateElementData(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, item_id, out_pointsTmp, cl3, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
                //}
#endif
#else

                auto vals = TriangluationHelper::generateTriangleByGPC(listitem);

                for (auto it : vals)
                {
                    item_id = FunctionAssistant::generate_random_positive_uint64();
                    if (bDrawDynamic)
                    {
                        m_geoDrawItems.insert(std::make_pair(item_id, DrawItem::ENUM_TYPE_TRIANGLE_STRIP_MULTI));
                    }
                    m_maprender->updateElementData(DrawItem::ENUM_TYPE_TRIANGLE_STRIP_MULTI, item_id, it, cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
                    //item_id = FunctionAssistant::generate_random_positive_uint64();
                    //if (bDrawDynamic)
                    //{
                    //	m_geoDrawItems.insert(std::make_pair(item_id, DrawItem::ENUM_TYPE_LINES_LOOP_MULTI));
                    //}
                    //m_maprender->updateElementData(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, item_id, it, cl3,(DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE),false,bNeedTrans84GC);
                }
#endif
                item_id = FunctionAssistant::generate_random_positive_uint64();
                if (bDrawDynamic)
                {
                    m_geoDrawItems.insert(std::make_pair(item_id, ENUM_TYPE_LINES_STRIP_MULTI));
                }
                QColor cl2 = FunctionAssistant::randColor(192);
                m_maprender->updateElementData(DrawItem::ENUM_TYPE_LINES_STRIP_MULTI, item_id, listitem, cl2, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
            }
        }
        break;
        default:
            break;
        }
    }
}

void Map2dWidget::updateViewCenter(const double &lon, const double &lat)
{
    m_maprender->moveTo(LAT_LNG{lat,lon});
    m_maprender->setCenter(LAT_LNG{lat,lon});
    m_maprender->requestTiles();
}

void Map2dWidget::updateViewCenterRect(const LAT_LNG &a, const LAT_LNG &b)
{
    projectionmercator::GeoLatLngRect targetArea(a,b);
    m_maprender->scaleTo(targetArea);
    m_maprender->requestTiles();
}

int Map2dWidget::scaleToZoom(double scale) const
{
    int zoom = m_maprender->scaleToZoom(scale);
    m_maprender->setZoom(zoom);
    return zoom;
}

void Map2dWidget::resetZoom()
{
    m_maprender->rtesetZoom();
}

void Map2dWidget::drawRader(const UINT64& item_id,const LAT_LNG& center, const double& startangle_, const double& spanangle_, const double& radius, const double& rotationSpeed, QColor color)
{
    double startangle_c = int(startangle_) / 360;
    double startangle = startangle_ - startangle_c * 360;

    double x_spanangle = spanangle_;
    if (spanangle_ > 360)
    {
        double spanangle_c = int(spanangle_) / 360;
        x_spanangle = spanangle_ - spanangle_c * 360;
    }
    double spanangle = x_spanangle /2;
    if (fabs(x_spanangle - 360.0) < EPSILON_7)
    {
        spanangle= x_spanangle;
    }

    bool bNeedTrans84GC = false;
    const int numSegments = 360;
    QVector<QPointF> _verts;
    _verts.push_back(QPointF(0, 0));
    float angleStep = spanangle / numSegments;
    for (int i = 0; i < numSegments; ++i)
    {
        float angle = 180-startangle + angleStep * i;
        _verts.push_back(QPointF(sin(angle * M_PI / 180.0f), cos(angle * M_PI / 180.0f)));
    }

    Mercator _centerpt = FunctionAssistant::latLng2WebMercator(center);
    std::vector<LAT_LNG> geoPosList;
    geoPosList.resize(_verts.size());
    for (int i = 0; i < _verts.size(); i++)
    {
        Mercator h3index = Mercator{ _verts[i].x() * radius + _centerpt.x, _verts[i].y() * radius + _centerpt.y };
        geoPosList[i] = FunctionAssistant::webMercator2LatLng(h3index);
    }
    m_maprender->updateElementDataRadar(item_id, geoPosList, color, startangle, spanangle, rotationSpeed, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
}


void Map2dWidget::prepare()
{
    bool bNeedTrans84GC = false;


	//drawRader(FunctionAssistant::generate_random_positive_uint64(), LAT_LNG{ 23.404025554223054 ,113.29410288836715 }, 99, 30, 500000, 1.0);

    //QColor cl = FunctionAssistant::randColor(255);
    //uint64_t item_id;
    //auto itor2 = DataManager::getInstance().getPoiitems().begin();
    //while (itor2 != DataManager::getInstance().getPoiitems().end())
    //{
    //	auto& subcoordinatesitem = itor2->second.poipoint;
    //	item_id = FunctionAssistant::generate_random_positive_uint64();
    //	auto _poisinfo_itor = m_poisinfo.find(itor2->first);
    //	if (_poisinfo_itor != m_poisinfo.end())
    //	{
    //		_poisinfo_itor->second = item_id;
    //	}
    //	else
    //	{
    //		m_poisinfo.insert(std::make_pair(itor2->first, item_id));
    //	}
    //	drawPoint(item_id, subcoordinatesitem, itor2->first);
    //	itor2++;
    //}


//    if (m_pModelWidget2)
//    {
//        m_pModelWidget2->updateEntityTracking(0,
//            109.004610,
//                34.032505,
//                600,
//                0,
//                0,
//                0);

//        m_pModelWidget2->updateEntityTracking(0,
//            104.058,
//                30.66,
//                600,
//            0,
//                0,
//                0);
//    }



//    auto deal_line = [&](const TYPE_ULID& sensorulid, const TYPE_ULID& sensingmediaid, const std::vector<LatLng> & _line)
//    {
//        HEXIDX_ARRAY hexidxslist;
//        LocationHelper::getPathIndex(hexidxslist, _line, 11);
//        std::cout << " size --------------------------------------- " << hexidxslist.size() << "\n";
//        gaeactorenvironment::GaeactorProcessorInterface::getInstance().update_hexindex_sensor_ex(sensorulid, sensingmediaid, hexidxslist);
//    };

//    std::vector<LatLng> _line_latlngs;
//    _line_latlngs.push_back(LatLng{ 23.41060781206609,113.30787954517166 });
//    _line_latlngs.push_back(LatLng{ 23.391249794261242, 113.25178908481467 });
//    _line_latlngs.push_back(LatLng{ 23.380750979362404, 113.2680023235896 });
//    _line_latlngs.push_back(LatLng{ 23.384025928332548, 113.29066937585776 });
//    _line_latlngs.push_back(LatLng{ 23.394042916813305, 113.30425911321225 });
//    _line_latlngs.push_back(LatLng{ 23.39775093677629, 113.31611733962961 });
//    _line_latlngs.push_back(LatLng{ 23.41060781206609,113.30787954517166 });
//    deal_line(0, 0, _line_latlngs);



//    std::vector<LatLng> _line_latlngs2;
//    _line_latlngs2.push_back(LatLng{ 23.412334730622064,113.28307902715665 });
//    _line_latlngs2.push_back(LatLng{ 23.379485815185504, 113.30417859063584 });
//    deal_line(0, 1, _line_latlngs2);

//    //gaeactorenvironment::GaeactorProcessorInterface::getInstance().reset();

//    std::vector<LatLng> _line_latlngs3;
//    _line_latlngs3.push_back(LatLng{ 23.379112655940006, 113.32088803095672 });
//    _line_latlngs3.push_back(LatLng{ 23.35199278340491, 113.26776949555409 });
//    deal_line(0, 2, _line_latlngs3);

//    std::vector<LatLng> _line_latlngs4;
//    _line_latlngs4.push_back(LatLng{ 23.37231713261484,113.28006130442168 });
//    _line_latlngs4.push_back(LatLng{ 23.356150164508662, 113.32103474906694 });
//    deal_line(0, 3, _line_latlngs4);

//    std::vector<LatLng> _line_latlngs5;
//    _line_latlngs5.push_back(LatLng{ 23.38597478830097,113.31154491378896 });
//    _line_latlngs5.push_back(LatLng{ 23.352586638110395, 113.31003623548611 });
//    deal_line(0, 4, _line_latlngs5);

//    std::vector<LatLng> _line_latlngs6;
//    _line_latlngs6.push_back(LatLng{ 23.403212265641386,113.27231214106081 });
//    _line_latlngs6.push_back(LatLng{ 23.34715202009808,113.29155140920045});
//    _line_latlngs6.push_back(LatLng{ 23.364961407312308,113.32404738349999});
//    deal_line(0, 5, _line_latlngs6);

}


bool Map2dWidget::bTransfer() const
{
    if (m_maprender)
    {
        return m_maprender->bTransfer();
    }
    return false;
}


void Map2dWidget::drawPoint(const UINT64& item_id, const LAT_LNG& pos, const QString& context, float textsize, E_ELEMENT_TYPES eDrawType, bool bClear)
{
    bool bNeedTrans84GC = false;
    if (!SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
    {
        bNeedTrans84GC = true;
    }
    else
    {
        bNeedTrans84GC = m_maprender->bTransfer();
    }
    if (bClear)
    {
        m_maprender->clearEntityItem(item_id);
        m_maprender->clearText(item_id);
    }
    else
    {
        m_maprender->appendEntityItem(item_id, pos, 0, 0, 0, AGENT_ENTITY_PROPERTY_SENSOR_SPACE, 10.0, bNeedTrans84GC);

        drawText(item_id, pos, context, textsize, eDrawType, bClear);
    }
}

void Map2dWidget::drawText(const UINT64& item_id, const LAT_LNG& pos, const QString& context, float textsize, E_ELEMENT_TYPES eDrawType, bool bClear)
{
    if (!context.isEmpty() || bClear)
    {
        ENUM_TEXT_ALIGN alignType = (ENUM_TEXT_ALIGN)(ENUM_TEXT_ALIGN_HOR_LEFT | ENUM_TEXT_ALIGN_VER_CENTER);
        QColor txtcl;
        if (SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
        {
            txtcl = QColor(0, 0, 255);
        }
        else
        {
            txtcl = QColor(0, 255, 255);
        }

        int32_t etype = eDrawType;
        m_maprender->drawTextPos(item_id, pos, txtcl, context, textsize, (DrawElements::E_ELEMENT_TYPES)(etype), true, alignType);
    }
    else
    {
        m_maprender->clearText(item_id);
    }
}

void Map2dWidget::updateTextColor(const UINT64& item_id, const LAT_LNG& pos, const QString& context, float textsize, E_ELEMENT_TYPES eDrawType, const QColor& color)
{
    ENUM_TEXT_ALIGN alignType = (ENUM_TEXT_ALIGN)(ENUM_TEXT_ALIGN_HOR_LEFT | ENUM_TEXT_ALIGN_VER_CENTER);
    int32_t etype = eDrawType;
    m_maprender->drawTextPos(item_id, pos, color, context, textsize, (DrawElements::E_ELEMENT_TYPES)(etype), true, alignType);
}

void Map2dWidget::drawTrackingLine(const quint64& trackingid, const  std::vector<LAT_LNG>& waypts, const QColor& color, float linewidthScale)
{
    bool bNeedTrans84GC = false;
    if (!SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
    {
        bNeedTrans84GC = true;
    }
    else
    {
        bNeedTrans84GC = m_maprender->bTransfer();
    }
    if (waypts.empty())
    {
        m_maprender->clearElementData(DrawItem::ENUM_TYPE_LINES_STRIP_MULTI, trackingid);
    }
    else
    {
        m_maprender->updateElementData(DrawItem::ENUM_TYPE_LINES_STRIP_MULTI, trackingid, waypts, color, DrawElements::E_ELEMENT_TYPE_TRACKING, false, bNeedTrans84GC, linewidthScale);
    }
}

void Map2dWidget::drawTrackingDashedLine(const quint64& trackingid, const std::vector<LAT_LNG>& waypts, const QColor& color, float linewidthScale /*= 1.0f*/)
{
    bool bNeedTrans84GC = false;
    if (!SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
    {
        bNeedTrans84GC = true;
    }
    else
    {
        bNeedTrans84GC = m_maprender->bTransfer();
    }
    if (waypts.empty())
    {
        m_maprender->clearElementData(DrawItem::ENUM_TYPE_LINES_STIPPLE_MULTI, trackingid);
    }
    else
    {
        m_maprender->updateElementData(DrawItem::ENUM_TYPE_LINES_STIPPLE_MULTI, trackingid, waypts, color, DrawElements::E_ELEMENT_TYPE_TRACKING, false, bNeedTrans84GC, linewidthScale);
    }
}

void Map2dWidget::drawTrackingPoints(const quint64& trackingid, const  std::vector<LAT_LNG>& waypts, const QColor& color, float linewidthScale /*= 1.0f*/)
{
    bool bNeedTrans84GC = false;
    if (!SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
    {
        bNeedTrans84GC = true;
    }
    else
    {
        bNeedTrans84GC = m_maprender->bTransfer();
    }
    if (waypts.empty())
    {
        m_maprender->clearElementData(DrawItem::ENUM_TYPE_POINTS_MULTI, trackingid);
    }
    else
    {
        m_maprender->updateElementData(DrawItem::ENUM_TYPE_POINTS_MULTI, trackingid, waypts, color, DrawElements::E_ELEMENT_TYPE_TRACKING, false, bNeedTrans84GC, linewidthScale);
    }
}

void Map2dWidget::updateEntityItemSelect(UINT64 id, bool bSelect)
{
    m_maprender->updateEntityItemSelect(id, bSelect);
}

void Map2dWidget::updateElementSelect(UINT64 id, bool bSelect, bool bClearOld)
{
    m_maprender->updateElementSelect(id, bSelect, bClearOld);
}

#define PARSE_STRING_FROM_JSON(DST,SRC,ELE) DST.ELE = SRC.value(#ELE).toString().toStdString();

#define PARSE_DOUBLE_FROM_JSON(DST,SRC,ELE) DST.ELE = SRC.value(#ELE).toDouble();

#define PARSE_LATLNG_FROME_JSON(DST, SRC ) {\
auto array = SRC.toArray();\
    LAT_LNG latlng;\
    latlng.lng = array.at(0).toDouble();\
    latlng.lat = array.at(1).toDouble();\
    DST.emplace_back(std::move(latlng));\
}


bool Map2dWidget::readGeoJsonData(const std::string &filename, GeoJsonInfos &geoinfos)
{
    bool bRet = false;
    QFileInfo fileinfo(filename.c_str());
    if (fileinfo.exists())
    {
        QString namefile = fileinfo.baseName();
        auto jsonobj = FunctionAssistant::read_json_file_object(QString::fromStdString(filename));
        auto featuresarray = jsonobj.value("features").toArray();
        for (auto featuresarrayitem : featuresarray)
        {
            tagGeoJsonInfo geoinfoitem;
            auto properties = featuresarrayitem.toObject().value("properties").toObject();

            geoinfoitem.properties = properties;
            geoinfoitem.name = properties.value("name").toString();

            QString osm_id = properties.value("osm_id").toString();
            if (osm_id.isEmpty())
            {
                osm_id = properties.value("osm_way_id").toString();
                if (osm_id.isEmpty())
                {
                    osm_id = QString::number(FunctionAssistant::generate_random_positive_uint64());
                }
            }

            auto geometry = featuresarrayitem.toObject().value("geometry").toObject();

            auto coordinatestype = geometry.value("type").toString().toLower();

            if (coordinatestype == "multipolygon")
            {
                auto coordinatesarray = geometry.value("coordinates").toArray();
                for (auto coordinatesitem : coordinatesarray)
                {
                    auto subarray = coordinatesitem.toArray();
                    for (auto subarrayitem : subarray)
                    {
                        LATLNGS_VECTOR sublatlnglist;

                        auto subsubarray = subarrayitem.toArray();
                        for (auto subsubarrayitem : subsubarray)
                        {
                            PARSE_LATLNG_FROME_JSON(sublatlnglist, subsubarrayitem);
                        }
                        geoinfoitem.coordinates.emplace_back(std::move(sublatlnglist));
                    }
                }
                geoinfoitem.type = E_GEOTYPE_MULITPOLYGON;
                geoinfos.type = E_GEOTYPE_MULITPOLYGON;
            }
            else if (coordinatestype == "polygon")
            {
                auto coordinatesarray = geometry.value("coordinates").toArray();
                for (auto coordinatesitem : coordinatesarray)
                {
                    LATLNGS_VECTOR sublatlnglist;
                    auto subarray = coordinatesitem.toArray();
                    for (auto subarrayitem : subarray)
                    {
                        PARSE_LATLNG_FROME_JSON(sublatlnglist, subarrayitem);
                    }
                    geoinfoitem.coordinates.emplace_back(std::move(sublatlnglist));
                }
                geoinfoitem.type = E_GEOTYPE_POLYGON;
                geoinfos.type = E_GEOTYPE_POLYGON;
            }
            else if (coordinatestype == "linestring")
            {
                auto coordinatesarray = geometry.value("coordinates").toArray();
                LATLNGS_VECTOR sublatlnglist;
                for (auto coordinatesitem : coordinatesarray)
                {
                    PARSE_LATLNG_FROME_JSON(sublatlnglist, coordinatesitem);
                }
                geoinfoitem.coordinates.emplace_back(std::move(sublatlnglist));
                geoinfoitem.type = E_GEOTYPE_LINE;
                geoinfos.type = E_GEOTYPE_LINE;
            }
            else if (coordinatestype == "multilinestring")
            {
                auto parentcoordinatesarray = geometry.value("coordinates").toArray();
                QString aeroway;
                for(auto parentcoordinatesarrayitem :parentcoordinatesarray)
                {
                    auto coordinatesarray = parentcoordinatesarrayitem.toArray();
                    LATLNGS_VECTOR sublatlnglist;
                    sublatlnglist.reserve(coordinatesarray.size());
                    for (auto coordinatesitem : coordinatesarray)
                    {
                        PARSE_LATLNG_FROME_JSON(sublatlnglist, coordinatesitem);
                    }
                    geoinfoitem.coordinates.emplace_back(std::move(sublatlnglist));
                }
                geoinfoitem.m_tags.insert("aeroway", aeroway);
                geoinfoitem.type = E_GEOTYPE_MULITLINE;
                geoinfos.type = E_GEOTYPE_MULITLINE;
            }
            else if (coordinatestype == "point")
            {
                LATLNGS_VECTOR sublatlnglist;
                PARSE_LATLNG_FROME_JSON(sublatlnglist, geometry.value("coordinates"));
                geoinfoitem.coordinates.emplace_back(std::move(sublatlnglist));

                geoinfoitem.type = E_GEOTYPE_POINT;
                geoinfos.type = E_GEOTYPE_POINT;
            }

            geoinfoitem.dealInfo();
            geoinfos.subItem.insert(osm_id, std::move(geoinfoitem));
        }
        bRet = true;
    }
    return bRet;
}


void Map2dWidget::initializeGL()
{
    m_w = this->width();
    m_h = this->height();
    initRenderThread();

    initializeOpenGLFunctions();
    QOpenGLExtraFunctions* funcs = this->context()->extraFunctions();
    //    QOpenGLExtraFunctions  *funcs = m_thread->renderContext()->extraFunctions();
    mapshader = new Shader(funcs);
    m_lineelementshader = new Shader(funcs);
    m_trielementshader = new Shader(funcs);
    m_pTextshader = new Shader(funcs);

    QString path = QCoreApplication::applicationDirPath();

    mapshader->load((path + "./shaders/map.vs").toStdString().c_str(), (path + "./shaders/map.fs").toStdString().c_str());
#ifdef USING_DEAL_WORLD_TO_SCREEN
    QString vs_path = (path + "./shaders/graph.vs");
#else
    QString vs_path = (path + "./shaders/graph_ex_screen.vs");
#endif

#ifdef DRAW_ARROW
    m_lineelementshader->load(vs_path.toStdString().c_str(), (path + "./shaders/graph.frag").toStdString().c_str(), (path + "./shaders/graph.gs").toStdString().c_str());
#else
    m_lineelementshader->load(vs_path.toStdString().c_str(), (path + "./shaders/graph.frag").toStdString().c_str());
#endif // DRAW_ARROW
    m_trielementshader->load(vs_path.toStdString().c_str(), (path + "./shaders/graph.frag").toStdString().c_str());

    m_pTextshader->load((path + "./shaders/text.vs").toStdString().c_str(), (path + "./shaders/text.frag").toStdString().c_str());



    m_lineelementshader->use();
    GLuint uniformBlockIndex = glGetUniformBlockIndex(m_lineelementshader->program(), "MVPMatrix");
    funcs->glUniformBlockBinding(m_lineelementshader->program(), uniformBlockIndex, 0);
    funcs->glGenBuffers(1, &m_lineubouniform);
    funcs->glBindBuffer(GL_UNIFORM_BUFFER, m_lineubouniform);
    funcs->glBufferData(GL_UNIFORM_BUFFER, 3 * sizeof(glm::mat4), nullptr, GL_STATIC_DRAW);
    funcs->glBindBuffer(GL_UNIFORM_BUFFER, 0);
    //定义绑定点为 0 buffer 的范围
    funcs->glBindBufferRange(GL_UNIFORM_BUFFER, 0, m_lineubouniform, 0, 3 * sizeof(glm::mat4));
    m_lineelementshader->unuse();


    m_trielementshader->use();
    GLuint uniformBlockIndex2 = glGetUniformBlockIndex(m_trielementshader->program(), "MVPMatrix");
    funcs->glUniformBlockBinding(m_trielementshader->program(), uniformBlockIndex2, 0);
    funcs->glGenBuffers(1, &m_triubouniform);
    funcs->glBindBuffer(GL_UNIFORM_BUFFER, m_triubouniform);
    funcs->glBufferData(GL_UNIFORM_BUFFER, 3 * sizeof(glm::mat4), nullptr, GL_STATIC_DRAW);
    funcs->glBindBuffer(GL_UNIFORM_BUFFER, 0);
    //定义绑定点为 0 buffer 的范围
    funcs->glBindBufferRange(GL_UNIFORM_BUFFER, 1, m_triubouniform, 0, 3 * sizeof(glm::mat4));
    m_trielementshader->unuse();

    m_maprender->setLineelementshader(m_lineelementshader);
    m_maprender->setTrielementshader(m_trielementshader);

    m_maprender->setTriubouniform(m_triubouniform);
    m_maprender->setUbouniform(m_lineubouniform);
    m_maprender->initOpenglFunc(funcs);
    m_maprender->initailize(m_w, m_h);
    m_maprender->setInitFlag(true);
    m_maprender->setInitWindowSize(m_w, m_h);
    m_maprender->requestTiles();

    m_maprender->renderMatrix(m_lineelementshader,m_trielementshader,m_lineubouniform, m_triubouniform);

    //m_pUpdateTimer->start(16);


    //    char vertexShaderSource[] =
    //        "#version 330\n"
    //        "layout (location = 0) in vec2 vPos;\n"
    //        "layout (location = 1) in vec2 texCoord;\n"
    //        "out vec2 TexCoord;\n"
    //        "void main()\n"
    //        "{\n"
    //        "   gl_Position = vec4(vPos, 0.0, 1.0);\n"
    //        "   TexCoord = texCoord;\n"
    //        "}\n";
    //    char fragmentShaderSource[] =
    //        "#version 330\n"
    //        "out vec4 FragColor;\n"
    //        "in vec2 TexCoord;\n"
    //        "uniform sampler2D ourTexture;\n"
    //        "void main()\n"
    //        "{\n"
    //        "   FragColor = texture(ourTexture, TexCoord);\n"
    //        "}\n";
    //    /*char fragmentShaderSource[] =
    //        "#version 120\n"
    //        "void main()\n"
    //        "{\n"
    //        "   gl_FragColor = vec4(1,0,0,1);\n"
    //        "}\n";*/

    //    m_program.reset(new QOpenGLShaderProgram);
    //    m_program->addShaderFromSourceCode(QOpenGLShader::Vertex, vertexShaderSource);
    //    m_program->addShaderFromSourceCode(QOpenGLShader::Fragment, fragmentShaderSource);
    //    bool berr = m_program->link();

    ////    glGenVertexArrays(1, &m_vao);
    ////    glBindVertexArray(m_vao);

    //    glGenBuffers(1, &m_vbo);
    //    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    //    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    //    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), reinterpret_cast<void *>(0));
    //    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), reinterpret_cast<void *>(2 * sizeof(float)));
    //    glEnableVertexAttribArray(0);
    //    glEnableVertexAttribArray(1);

    //    glBindVertexArray(0);


    if (m_eMapMode == E_MAP_MODE_DISPLAY ||
        m_eMapMode == E_MAP_MODE_DISPLAY_REVIEW ||
        m_eMapMode == E_MAP_MODE_SELECT ||
        m_eMapMode == E_MAP_MODE_SELECT_PATH)
    {
        prepare();
    }
}

void Map2dWidget::keyPressEvent(QKeyEvent* event)
{
    QOpenGLWidget::keyPressEvent(event);
}


void Map2dWidget::resizeGL(int w, int h)
{
    //m_thread->setNewSize(w, h);
    m_w = w;
    m_h = h;
    glViewport(0, 0, (GLint)w, (GLint)h);               //重置当前的视口
    glMatrixMode(GL_PROJECTION);                        //选择投影矩阵
    glLoadIdentity();                                   //重置投影矩阵


    m_TransformModelMatrix = glm::mat4(1.0f);//创建一个单位矩阵
    m_TransformViewMatrix = glm::mat4(1.0f);//创建一个单位矩阵

    glLoadMatrixf(glm::value_ptr<float>(m_TransformProjectionMatrix));
    glMatrixMode(GL_MODELVIEW);                         //选择模型观察矩阵
    glLoadIdentity();                                   //重置模型观察矩阵

    if (m_maprender)
    {
        auto rc = this->geometry();
        m_maprender->reSize(rc.width(), rc.height());

        m_maprender->resize(rc.width(), rc.height());

        m_maprender->requestTiles();
    }
}


void Map2dWidget::paintGL()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT/* | GL_STENCIL_BUFFER_BIT*/); //清除屏幕和深度缓存
    if (!SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
    {
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    }
    else
    {
        glClearColor(0.5f, 0.5f, 0.5f, 1.0f);
    }
    //glViewport(0, 0, m_w, m_h);

//    auto a = QDateTime::currentMSecsSinceEpoch();

    //    m_maprender->updateFrame(QOpenGLContext::currentContext(), mapshader);
    m_maprender->render(this->context(), m_lineelementshader, m_trielementshader, mapshader, m_pTextshader, m_lineubouniform, m_triubouniform);

    this->context()->swapBuffers(this->context()->surface());
    //auto b = QDateTime::currentMSecsSinceEpoch();
    //std::cout << "cost time " << b - a << std::endl;

    //    glViewport(0, 0, m_w, m_h);


    //    glEnable(GL_TEXTURE_2D);
    //    m_program->bind();
    //    glBindVertexArray(m_vao);

    //    if (TextureBuffer::instance()->ready())
    //    {
    //        TextureBuffer::instance()->drawTexture(QOpenGLContext::currentContext(), sizeof(vertices) / sizeof(float) / 4);
    //    }

    //    glBindVertexArray(0);
    //    m_program->release();
    //    glDisable(GL_TEXTURE_2D);
}

void Map2dWidget::keyReleaseEvent(QKeyEvent* event)
{
    if ((event->modifiers() == Qt::ControlModifier))
    {
        bool bSet = false;
        DrawElements::E_ELEMENT_TYPES _show_ele_type;
        switch (event->key())
        {
        case Qt::Key_Q:
        {
            _show_ele_type = DrawElements::E_ELEMENT_TYPE_INTERSECTION_SENSOR_SENSOR;
            bSet = false;
        }
        break;

        case Qt::Key_W:
        {
            _show_ele_type = DrawElements::E_ELEMENT_TYPE_INTERSECTION_SENSOR_SENSOR;
            bSet = true;
        }
        break;
        ////////////////////////////////////////////////////////////////////////////////////////

        case Qt::Key_E:
        {
            _show_ele_type = DrawElements::E_ELEMENT_TYPE_INTERSECTION_SENSOR_ENTITY;
            bSet = false;
        }
        break;

        case Qt::Key_R:
        {
            _show_ele_type = DrawElements::E_ELEMENT_TYPE_INTERSECTION_SENSOR_ENTITY;
            bSet = true;
        }
        break;
        ////////////////////////////////////////////////////////////////////////////////////////

        case Qt::Key_T:
        {
            _show_ele_type = DrawElements::E_ELEMENT_TYPE_ROUTE;
            bSet = false;
        }
        break;

        case Qt::Key_Y:
        {
            _show_ele_type = DrawElements::E_ELEMENT_TYPE_ROUTE;
            bSet = true;
        }
        break;
        ////////////////////////////////////////////////////////////////////////////////////////

        case Qt::Key_U:
        {
            _show_ele_type = DrawElements::E_ELEMENT_TYPE_TRACKING;
            bSet = false;
        }
        break;

        case Qt::Key_I:
        {
            _show_ele_type = DrawElements::E_ELEMENT_TYPE_TRACKING;
            bSet = true;
        }
        break;
        ////////////////////////////////////////////////////////////////////////////////////////

        case Qt::Key_O:
        {
            _show_ele_type = DrawElements::E_ELEMENT_TYPE_TRACKING_CONTEXT;
            bSet = false;
        }
        break;

        case Qt::Key_P:
        {
            _show_ele_type = DrawElements::E_ELEMENT_TYPE_TRACKING_CONTEXT;
            bSet = true;
        }
        break;
        ////////////////////////////////////////////////////////////////////////////////////////

        case Qt::Key_K:
        {
            _show_ele_type = DrawElements::E_ELEMENT_TYPE_POI_CONTEXT;
            bSet = false;
        }
        break;

        case Qt::Key_L:
        {
            _show_ele_type = DrawElements::E_ELEMENT_TYPE_POI_CONTEXT;
            bSet = true;
        }
        break;
        ////////////////////////////////////////////////////////////////////////////////////////

        case Qt::Key_H:
        {
            _show_ele_type = DrawElements::E_ELEMENT_TYPE_ID_CONTEXT;
            bSet = false;
        }
        break;

        case Qt::Key_J:
        {
            _show_ele_type = DrawElements::E_ELEMENT_TYPE_ID_CONTEXT;
            bSet = true;
        }
        break;
        ////////////////////////////////////////////////////////////////////////////////////////

        case Qt::Key_F:
        {
            _show_ele_type = DrawElements::E_ELEMENT_TYPE_WAVE;
            bSet = false;
        }
        break;

        case Qt::Key_G:
        {
            _show_ele_type = DrawElements::E_ELEMENT_TYPE_WAVE;
            bSet = true;
        }
        break;

        case Qt::Key_S:
        {
            _show_ele_type = DrawElements::E_ELEMENT_TYPE_NORMALCONTEXT;
            bSet = false;
        }
        break;

        case Qt::Key_D:
        {
            _show_ele_type = DrawElements::E_ELEMENT_TYPE_NORMALCONTEXT;
            bSet = true;
        }
        break;
        }

        m_maprender->setShowProperty(_show_ele_type, bSet);
    }

    QOpenGLWidget::keyReleaseEvent(event);
}

void Map2dWidget::mouseMoveEvent(QMouseEvent* event)
{
    QPoint curpt = event->pos();
    if (bPressed)
    {
        m_maprender->moveDrag(curpt, m_lastpt);
        m_lastpt = event->pos();
        m_maprender->requestTiles();
    }
    QOpenGLWidget::mouseMoveEvent(event);
}




void Map2dWidget::mousePressEvent(QMouseEvent* event)
{
    auto localPos = event->pos();

    if (event->button() == Qt::LeftButton)
    {
        bPressed = true;
        m_lastpt = event->pos();
        m_maprender->resetOffset();
    }
    QOpenGLWidget::mousePressEvent(event);
}

void Map2dWidget::mouseReleaseEvent(QMouseEvent* event)
{
    QPoint curpt = event->pos();
    if (event->button() == Qt::LeftButton && bPressed)
    {
        bPressed = false;
        m_maprender->resetOffset();
        if (curpt.x() != m_lastpt.x() || curpt.y() != m_lastpt.y())
        {
            m_maprender->move(curpt, m_lastpt);
            m_maprender->requestTiles();
        }
    }
    QOpenGLWidget::mouseReleaseEvent(event);
}

void Map2dWidget::mouseDoubleClickEvent(QMouseEvent* event)
{
    QOpenGLWidget::mouseDoubleClickEvent(event);
}

//#define BOTH_SHOW
//#define SHOW_HEXIDX

enum WAVE_PTY_USAGE_TYPE :uint8_t {

    WAVE_PTY_USAGE_UNDEFINED = 0x00,
    WAVE_PTY_USAGE_ECHOSENSE = 0x01,
    WAVE_PTY_USAGE_INTFERNCE = 0x02,
    WAVE_PTY_USAGE_SUPRESSOR = 0x03,
    WAVE_PTY_USAGE_LASERBURN = 0x04,
    WAVE_PTY_USAGE_VIBRATION = 0x05,
    WAVE_PTY_USAGE_MCRWVBURN = 0x06,
    WAVE_PTY_USAGE_SHOCKWAVE = 0x07,
    WAVE_PTY_USAGE_DETECTION = 0x08,
    WAVE_PTY_USAGE_EXPLOSION = 0x09,
    WAVE_PTY_USAGE_DETECTION_EX = 0xFB,
    WAVE_PTY_USAGE_SPACEOVLP = 0xFD,
    WAVE_PTY_USAGE___COMM___ = 0xFE,
    WAVE_PTY_USAGE__INFRARED = 0xFF

};

void Map2dWidget::drawDataToUpdateColor(const E_EVENT_MODE& eventmode, const TYPE_ULID& uildsrc, const TYPE_SENSORINFO& sensorinfo, E_DRAW_TYPE drawType)
{
    auto usagetype = (WAVE_PTY_USAGE_TYPE)sensorinfo.PARAM_wave_usage;
    QColor polygon_cl = QColor(0, 255, 255, 92);
    switch (usagetype)
    {
    case WAVE_PTY_USAGE_UNDEFINED:
        break;
    case WAVE_PTY_USAGE_ECHOSENSE:
        break;
    case WAVE_PTY_USAGE_INTFERNCE:
        break;
    case WAVE_PTY_USAGE_SUPRESSOR:
        break;
    case WAVE_PTY_USAGE_LASERBURN:
        break;
    case WAVE_PTY_USAGE_VIBRATION:
        break;
    case WAVE_PTY_USAGE_MCRWVBURN:
        break;
    case WAVE_PTY_USAGE_SHOCKWAVE:
    {
        polygon_cl = QColor(128, 128, 128, 64);
    }
    break;
    case WAVE_PTY_USAGE_DETECTION:
    {
        polygon_cl = QColor(128, 128, 0, 192);
    }
    break;
    case WAVE_PTY_USAGE_EXPLOSION:
        break;
    case WAVE_PTY_USAGE_SPACEOVLP:
    {
        polygon_cl = QColor(255, 255, 0, 64);
    }
    break;
    case WAVE_PTY_USAGE___COMM___:
        break;
    case WAVE_PTY_USAGE__INFRARED:
    {
        polygon_cl = QColor(255, 0, 0, 64);
    }
    break;
    default:
        break;
    }
    switch (eventmode)
    {
    case E_EVENT_MODE_ADD:
    case E_EVENT_MODE_UPDATE:
    {
        polygon_cl = QColor(255, 0, 0, 92);
    }break;
    case E_EVENT_MODE_REMOVE:
    {
        polygon_cl = QColor(0, 255, 0, 92);
    }break;

    default:
    {
    }break;
    }
    switch (drawType)
    {
    case Map2dWidget::E_DRAW_TYPE_POINTS:
    {
        if (m_maprender)
        {
            m_maprender->updateElementDataColor(DrawItem::ENUM_TYPE_POINTS_MULTI, uildsrc, polygon_cl);
        }
    }
    break;
    case Map2dWidget::E_DRAW_TYPE_BOUNDARY_POLYGON:
    {
        if (m_maprender)
        {
            m_maprender->updateElementDataColor(DrawItem::ENUM_TYPE_POLYGON_MULTI, uildsrc, polygon_cl);
            m_maprender->updateElementDataColor(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI, uildsrc, polygon_cl);
            m_maprender->updateElementDataColor(DrawItem::ENUM_TYPE_LINES_STRIP_MULTI, uildsrc, polygon_cl);
        }
    }
    break;
    case Map2dWidget::E_DRAW_TYPE_HEX_POLYGON:
    {
    }
    break;
    default:
        break;
    }
}

void Map2dWidget::drawDataToHex(const TYPE_ULID& uildsrc, const TYPE_ULID& agentid, const TYPE_ULID& sensingmediaid, const HEXIDX_HGT_ARRAY& hexidxslistTMP, const POLYGON_LIST& polygonlist, const TYPE_SENSORINFO& sensorinfo, E_DRAW_TYPE drawType, const std::unordered_map<H3INDEX, QColor>& HEXIDX_COLOR_LIST, bool bFiill)
{
    auto usagetype = (WAVE_PTY_USAGE_TYPE)sensorinfo.PARAM_wave_usage;
    QColor polygon_cl = QColor(0, 255, 255, 64);
    QColor line_cl = QColor(0, 255, 255, 255);
    QColor point_cl = QColor(0, 255, 255, 255);
    switch (usagetype)
    {
    case WAVE_PTY_USAGE_UNDEFINED:
        break;
    case WAVE_PTY_USAGE_ECHOSENSE:
    {
        polygon_cl = QColor(128, 255, 128, 64);
        line_cl = QColor(128, 255, 128, 255);
        point_cl = QColor(128, 255, 128, 255);

        // static std::unordered_map<TYPE_ULID, bool> _sensor_echo;
        // if (!hexidxslist.empty())
        // {
        // 	if (_sensor_echo.find(sensingmediaid) == _sensor_echo.end())
        // 	{
        // 		_sensor_echo.insert(std::make_pair(sensingmediaid, true));
        // 		std::cout << "append echo sensor ++++++++++++ " << sensingmediaid << " size " << _sensor_echo.size() << std::endl;
        // 	}
        // }
        // else
        // {
        // 	auto ittor = _sensor_echo.find(sensingmediaid);
        // 	if (ittor != _sensor_echo.end())
        // 	{
        // 		_sensor_echo.erase(ittor);
        // 		std::cout << "clear echo sensor ------------ " << sensingmediaid << " size " << _sensor_echo.size() << std::endl;
        // 	}
        // }
        // if (!polygonlist.empty())
        // {
        // 	auto pos = LAT_LNG{ polygonlist.at(0).PARAM_latitude / LON_LAT_ACCURACY, polygonlist.at(0).PARAM_longitude / LON_LAT_ACCURACY };
        // 	if (m_maprender)
        // 	{
        // 		ENUM_TEXT_ALIGN alignType = (ENUM_TEXT_ALIGN)(ENUM_TEXT_ALIGN_HOR_LEFT | ENUM_TEXT_ALIGN_VER_CENTER);
        // 		QColor txtcl;
        // 		if (SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
        // 		{
        // 			txtcl = QColor(0, 0, 255);
        // 		}
        // 		else
        // 		{
        // 			txtcl = QColor(0, 255, 255);
        // 		}
        // 		QString txt = (QString::number(sensingmediaid));
        // 		m_maprender->drawTextPos(uildsrc, pos, txtcl, txt, DEFAULT_FONT_SIZE, DrawElements::E_ELEMENT_TYPE_NORMALCONTEXT, false, alignType);
        // 	}
        // }
        // else
        // {
        // 	m_maprender->clearText(uildsrc);
        // }
    }
    break;
    break;
    case WAVE_PTY_USAGE_INTFERNCE:
    {
        polygon_cl = QColor(0, 128, 0, 64);
        line_cl = QColor(0, 128, 0, 255);
        point_cl = QColor(0, 128, 0, 255);
    }
    break;
    case WAVE_PTY_USAGE_SUPRESSOR:
    {
        polygon_cl = QColor(128, 0, 128, 64);
        line_cl = QColor(128, 0, 128, 255);
        point_cl = QColor(128, 0, 128, 255);
    }
    break;
    case WAVE_PTY_USAGE_LASERBURN:
        break;
    case WAVE_PTY_USAGE_VIBRATION:
        break;
    case WAVE_PTY_USAGE_MCRWVBURN:
        break;
    case WAVE_PTY_USAGE_SHOCKWAVE:
    {
        polygon_cl = QColor(128, 128, 128, 64);
        line_cl = QColor(128, 128, 128, 255);
        point_cl = QColor(128, 128, 128, 255);
    }
    break;
    case WAVE_PTY_USAGE_DETECTION:
    {
        polygon_cl = QColor(128, 128, 0, 255);
        line_cl = QColor(128, 128, 0, 255);
        point_cl = QColor(128, 128, 0, 255);

        //if (!polygonlist.empty())
        //{
        //	auto pos = LAT_LNG{ polygonlist.at(0).PARAM_latitude / LON_LAT_ACCURACY, polygonlist.at(0).PARAM_longitude / LON_LAT_ACCURACY };
        //	if (m_maprender)
        //	{
        //		ENUM_TEXT_ALIGN alignType = (ENUM_TEXT_ALIGN)(ENUM_TEXT_ALIGN_HOR_LEFT | ENUM_TEXT_ALIGN_VER_CENTER);
        //		QColor txtcl;
        //		if (SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
        //		{
        //			txtcl = QColor(0, 0, 255);
        //		}
        //		else
        //		{
        //			txtcl = QColor(0, 255, 255);
        //		}
        //		QString txt = (QString::number(sensingmediaid));
        //		m_maprender->drawTextPos(uildsrc, pos, txtcl, txt, DEFAULT_FONT_SIZE, DrawElements::E_ELEMENT_TYPE_NORMALCONTEXT, false, alignType);
        //	}
        //}
        //else
        //{
        //	m_maprender->clearText(uildsrc);
        //}
    }
    break;
    case WAVE_PTY_USAGE_DETECTION_EX:
    {
        polygon_cl = QColor(255, 0, 0, 192);
        line_cl = QColor(255, 0, 0, 255);
        point_cl = QColor(255, 0, 0, 255);

        //if (!polygonlist.empty())
        //{
        //	auto pos = LAT_LNG{ polygonlist.at(0).PARAM_latitude / LON_LAT_ACCURACY, polygonlist.at(0).PARAM_longitude / LON_LAT_ACCURACY };
        //	if (m_maprender)
        //	{
        //		ENUM_TEXT_ALIGN alignType = (ENUM_TEXT_ALIGN)(ENUM_TEXT_ALIGN_HOR_LEFT | ENUM_TEXT_ALIGN_VER_CENTER);
        //		QColor txtcl;
        //		if (SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
        //		{
        //			txtcl = QColor(0, 0, 255);
        //		}
        //		else
        //		{
        //			txtcl = QColor(0, 255, 255);
        //		}
        //		QString txt = (QString::number(sensingmediaid));
        //		m_maprender->drawTextPos(uildsrc, pos, txtcl, txt, DEFAULT_FONT_SIZE, DrawElements::E_ELEMENT_TYPE_NORMALCONTEXT, false, alignType);
        //	}
        //}
        //else
        //{
        //	m_maprender->clearText(uildsrc);
        //}
    }
    break;
    case WAVE_PTY_USAGE_EXPLOSION:
    {
        polygon_cl = QColor(128, 0, 0, 64);
        line_cl = QColor(128, 0, 0, 255);
        point_cl = QColor(128, 0, 0, 255);
    }
    break;
    case WAVE_PTY_USAGE_SPACEOVLP:
    {
        polygon_cl = QColor(255, 255, 0, 64);
        line_cl = QColor(255, 255, 0, 255);
        point_cl = QColor(255, 255, 0, 255);
    }
    break;
    case WAVE_PTY_USAGE___COMM___:
        break;
    case WAVE_PTY_USAGE__INFRARED:
    {
        polygon_cl = QColor(255, 0, 0, 64);
        line_cl = QColor(255, 0, 0, 255);
        point_cl = QColor(255, 0, 0, 255);
    }
    break;
    default:
        break;
    }


    bool bNeedTrans84GC = false;
    if (!SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
    {
        bNeedTrans84GC = true;
    }
    else
    {
        bNeedTrans84GC = m_maprender->bTransfer();
    }
    switch (drawType)
    {
    case Map2dWidget::E_DRAW_TYPE_POINTS:
    {
        if (m_maprender)
        {
            if (hexidxslistTMP.empty() && polygonlist.empty())
            {
                m_maprender->clearElementData(DrawItem::ENUM_TYPE_POINTS_MULTI, uildsrc);
            }
            std::vector<LAT_LNG> geoPosList;
            geoPosList.resize(hexidxslistTMP.size());
            for (int i = 0; i < hexidxslistTMP.size(); i++)
            {
                LatLng ptt;
                LocationHelper::doCell(ptt, hexidxslistTMP.at(i).PARAM_seq_hexidx_element);
                geoPosList[i].lat = LocationHelper::radianToDegree(ptt.lat);
                geoPosList[i].lng = LocationHelper::radianToDegree(ptt.lng);
            }
            if (!geoPosList.empty())
            {
                m_maprender->updateElementData(DrawItem::ENUM_TYPE_POINTS_MULTI, uildsrc, geoPosList, point_cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
            }
        }
    }
    break;
    case Map2dWidget::E_DRAW_TYPE_BOUNDARY_POLYGON:
    {
        if (hexidxslistTMP.empty() && polygonlist.empty())
        {
            if (m_maprender)
            {
#if 0
                m_maprender->clearElementData(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI, uildsrc);
#else
                if (bFiill)
                {
#if 1
                    m_maprender->clearElementData(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI, uildsrc);
#else
                    m_maprender->clearElementData(DrawItem::ENUM_TYPE_POLYGON_MULTI, uildsrc);
#endif
                }
#endif
                m_maprender->clearElementData(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, uildsrc);
            }
        }
        else
        {
            if (m_maprender)
            {
#if 0
                QVector<LAT_LNG> geoposlist;
                //LocationHelper::getHexidxsBoundaryConvexHull(geoposlist,hexidxslist);
                LocationHelper::getHexidxsConvexHull(geoposlist, hexidxslist);
                std::vector<LAT_LNG> geoPosList;
                geoPosList.resize(geoposlist.size());
                for (int i = 0; i < geoposlist.size(); i++)
                {
                    geoPosList[i].lat = geoposlist.at(i).latitude();
                    geoPosList[i].lng = geoposlist.at(i).longitude();
                }
                if (bFiill)
                {
                    m_maprender->updateElementData(DrawItem::ENUM_TYPE_POLYGON_MULTI, uildsrc, geoPosList, polygon_cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
                }
                m_maprender->updateElementData(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, uildsrc, geoPosList, line_cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
#else

                std::vector<LAT_LNG> geoPosList;
#if 1
                geoPosList.resize(polygonlist.size());
                for (int i = 0; i < polygonlist.size(); i++)
                {
                    geoPosList[i].lat = ((double)(polygonlist.at(i).PARAM_latitude) / LON_LAT_ACCURACY);
                    geoPosList[i].lng = ((double)(polygonlist.at(i).PARAM_longitude) / LON_LAT_ACCURACY);
                }
                //QColor color(255, 255, 0, 255);
                //m_maprender->updateElementData(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, uildsrc, geoPosList, line_cl,(DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE),false);
                //m_maprender->updateElementData(DrawItem::ENUM_TYPE_LINES_STIPPLE_MULTI, uildsrc, geoPosList, line_cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE),false);

                //bNeedTrans84GC = true;

                if (bFiill)
                {
#if 1
                    std::tuple< std::vector<TRIANGLE>, std::vector<LAT_LNG>> vals;
                    if (geoPosList.size() >= 5)
                    {
                        vals = TriangluationHelper::generateTriangleByTriangle(geoPosList);
                    }

                    std::vector<TRIANGLE>& out_triangles_index = std::get<0>(vals);
                    std::vector<LAT_LNG>& out_points_data = std::get<1>(vals);

#if 0
                    std::vector<LAT_LNG> out_points;
                    out_points.reserve(out_triangles_index.size() * 3);
                    for (size_t i = 0; i < out_triangles_index.size(); i++)
                    {
                        out_points.push_back(out_points_data.at(out_triangles_index.at(i).m_a));
                        out_points.push_back(out_points_data.at(out_triangles_index.at(i).m_b));
                        out_points.push_back(out_points_data.at(out_triangles_index.at(i).m_c));
                        //                    std::vector<LAT_LNG> out_pointsTmp;
                        //                    out_pointsTmp.push_back(out_points_data.at(out_triangles_index.at(i).m_a));
                        //                    out_pointsTmp.push_back(out_points_data.at(out_triangles_index.at(i).m_b));
                        //                    out_pointsTmp.push_back(out_points_data.at(out_triangles_index.at(i).m_c));
                        //                    m_maprender->updateElementData(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, cc++, out_pointsTmp, cl3,(DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE));
                    }
                    m_maprender->updateElementData(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI, uildsrc, out_points, polygon_cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
#else
                    m_maprender->updateElementIndexAndData(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI, uildsrc, out_triangles_index, out_points_data, polygon_cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
#endif
#else
                    m_maprender->updateElementData(DrawItem::ENUM_TYPE_POLYGON_MULTI, uildsrc, geoPosList, polygon_cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
#endif
                }
                m_maprender->updateElementData(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, uildsrc, geoPosList, line_cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
#else
                std::vector<LAT_LNG> geoPosList_points;

                geoPosList_points.resize(polygonlist.size());
                for (int i = 0; i < polygonlist.size(); i++)
                {
                    geoPosList_points[i].lat = ((double)(polygonlist.at(i).PARAM_latitude) / LON_LAT_ACCURACY);
                    geoPosList_points[i].lng = ((double)(polygonlist.at(i).PARAM_longitude) / LON_LAT_ACCURACY);
                }

                //auto vals = TriangluationHelper::generateTriangleByGPC(geoPosList_points);

                //for (auto it : vals)
                //{
                //	for (auto item : it)
                //	{
                //		geoPosList.push_back(item);
                //	}
                //}
                std::tuple< std::vector<TRIANGLE>, std::vector<LAT_LNG>> vals;
                if (geoPosList_points.size() >= 5)
                {
                    vals = TriangluationHelper::generateTriangleByTriangle(geoPosList_points);
                }

                std::vector<TRIANGLE>& out_triangles_index = std::get<0>(vals);
                std::vector<LAT_LNG>& out_points_data = std::get<1>(vals);

#if 0
                std::vector< std::vector<LAT_LNG>> result;
                geoPosList.reserve(out_triangles_index.size() * 3);
                for (size_t i = 0; i < out_triangles_index.size(); i++)
                {
                    geoPosList.push_back(out_points_data.at(out_triangles_index.at(i).m_a));
                    geoPosList.push_back(out_points_data.at(out_triangles_index.at(i).m_b));
                    geoPosList.push_back(out_points_data.at(out_triangles_index.at(i).m_c));
                }
                m_maprender->updateElementData(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI, uildsrc, geoPosList, polygon_cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
                //m_maprender->updateElementData(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, uildsrc, geoPosList, line_cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
#else
                m_maprender->updateElementIndexAndData(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI, uildsrc, out_triangles_index, out_points_data, polygon_cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
#endif
#endif
#endif
            }
        }
    }
    break;
    case Map2dWidget::E_DRAW_TYPE_HEX_POLYGON:
    {
        static std::unordered_map<TYPE_ULID, std::unordered_map<H3INDEX, QColor>> polygonlist_;
        if (hexidxslistTMP.empty() && polygonlist.empty())
        {
            auto polygonlistitor = polygonlist_.find(uildsrc);
            if (polygonlistitor != polygonlist_.end())
            {
                std::unordered_map<H3INDEX, QColor>::iterator itor = polygonlist_[uildsrc].begin();
                while (itor != polygonlist_[uildsrc].end())
                {
                    H3INDEX oldh3index = itor->first;
                    if (m_maprender)
                    {
                        if (bFiill)
                        {
                            m_maprender->clearElementData(DrawItem::ENUM_TYPE_POLYGON_MULTI, uildsrc + oldh3index);
                        }
                        m_maprender->clearElementData(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, uildsrc + oldh3index);
                    }
                    itor++;
                }
                polygonlist_[uildsrc].clear();
                polygonlist_.erase(polygonlistitor);
            }
        }
        else
        {
            if (m_maprender)
            {
                QVector<H3INDEX> _existindex;
                if (polygonlist_.find(uildsrc) != polygonlist_.end())
                {
                    std::unordered_map<H3INDEX, QColor>::iterator itor = polygonlist_[uildsrc].begin();
                    while (itor != polygonlist_[uildsrc].end())
                    {
                        H3INDEX oldh3index = itor->first;
                        QColor oldh3indexcl = itor->second;
                        auto h3itor = std::find_if(hexidxslistTMP.begin(), hexidxslistTMP.end(), [&](const HEXIDX_HGT_ARRAY::value_type& val) {
                            return oldh3index == val.PARAM_seq_hexidx_element;
                        });
                        if (h3itor == hexidxslistTMP.end())
                        {
                            if (bFiill)
                            {
                                m_maprender->clearElementData(DrawItem::ENUM_TYPE_POLYGON_MULTI, uildsrc + oldh3index);
                            }
                            m_maprender->clearElementData(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, uildsrc + oldh3index);

                            itor = polygonlist_[uildsrc].erase(itor);
                            continue;
                        }
                        else
                        {
                            QColor clnew = polygon_cl;

                            auto itor = HEXIDX_COLOR_LIST.find(oldh3index);
                            if (itor != HEXIDX_COLOR_LIST.end())
                            {
                                clnew = itor->second;
                            }

                            if (clnew == oldh3indexcl)
                            {
                                _existindex.push_back(oldh3index);
                            }
                        }
                        itor++;
                    }
                }
                else
                {
                    polygonlist_.insert(std::make_pair(uildsrc, std::unordered_map<H3INDEX, QColor>()));
                }

                HEXIDX_ARRAY hexidxslist;
                hexidxslist.resize(hexidxslistTMP.size());
                for(int index= 0; index < hexidxslistTMP.size(); index++)
                {
                    hexidxslist[index] = hexidxslistTMP.at(index).PARAM_seq_hexidx_element;
                }

                std::vector<std::tuple<H3INDEX, CellBoundary>> boundarys;
                LocationHelper::getIndexBoundary(boundarys, hexidxslist);
                //				for (auto boundaryitem : boundarys)
                for (int m = 0; m < boundarys.size(); m++)
                {
                    auto boundaryitem = boundarys.at(m);

                    H3INDEX h3index = std::get<0>(boundaryitem);

                    auto itor = HEXIDX_COLOR_LIST.find(h3index);
                    if (itor != HEXIDX_COLOR_LIST.end())
                    {
                        polygon_cl = itor->second;
                        line_cl = itor->second;
                    }

                    if (!_existindex.contains(h3index))
                    {
                        auto polygonlist_itor = polygonlist_.find(uildsrc);
                        if (polygonlist_itor != polygonlist_.end())
                        {
                            auto h3index_itor = polygonlist_itor->second.find(h3index);
                            if (h3index_itor != polygonlist_itor->second.end())
                            {
                                h3index_itor->second = polygon_cl;
                            }
                            else
                            {
                                polygonlist_itor->second.insert(std::make_pair(h3index, polygon_cl));
                            }
                        }
                        else
                        {
                            polygonlist_[uildsrc].insert(std::make_pair(h3index, polygon_cl));
                        }
                        CellBoundary boundary = std::get<1>(boundaryitem);
                        std::vector<LAT_LNG> geoPosList;
                        geoPosList.resize(boundary.numVerts);
                        for (int v = 0; v < boundary.numVerts; v++)
                        {
                            geoPosList[v].lat = LocationHelper::radianToDegree(boundary.verts[v].lat);
                            geoPosList[v].lng = LocationHelper::radianToDegree(boundary.verts[v].lng);
                        }
                        if (!geoPosList.empty())
                        {
                            if (bFiill)
                            {
                                m_maprender->updateElementData(DrawItem::ENUM_TYPE_POLYGON_MULTI, uildsrc + h3index, geoPosList, polygon_cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
                            }
                            m_maprender->updateElementData(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, uildsrc + h3index, geoPosList, line_cl, (DrawElements::E_ELEMENT_TYPE)(DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE), false, bNeedTrans84GC);
                        }
                    }
                }
            }
        }
    }
    break;
    default:
        break;
    }
}

void Map2dWidget::initRenderThread()
{
    auto context = QOpenGLContext::currentContext();
    auto mainSurface = context->surface();

    auto renderSurface = new QOffscreenSurface(nullptr, this);
    renderSurface->setFormat(context->format());
    renderSurface->create();

    context->doneCurrent();
    m_thread = new MapRenderThread(renderSurface, context, this);
    context->makeCurrent(mainSurface);

    connect(m_thread, &MapRenderThread::imageReady, this, [this]() {
        update();
    }, Qt::QueuedConnection);
    m_thread->start();

}

void Map2dWidget::wheelEvent(QWheelEvent* event)
{
    int delta = event->delta();
    QPoint curptv = event->pos();
    bool    flag = delta > 0 ? true : false;
    m_maprender->zoomByPosition(flag, curptv);
    m_maprender->requestTiles();
    QOpenGLWidget::wheelEvent(event);
}

void setsH3Index(H3INDEX* hp, int res, int baseCell, Direction initDigit) {
    H3INDEX h = H3_INIT;
    H3_SET_MODE(h, H3_CELL_MODE);
    H3_SET_RESOLUTION(h, res);
    H3_SET_BASE_CELL(h, baseCell);
    for (int r = 1; r <= res; r++) H3_SET_INDEX_DIGIT(h, r, initDigit);
    *hp = h;
}


void Map2dWidget::showEvent(QShowEvent* event)
{
    QOpenGLWidget::showEvent(event);
}

void Map2dWidget::hideEvent(QHideEvent* event)
{
    QOpenGLWidget::hideEvent(event);
}
