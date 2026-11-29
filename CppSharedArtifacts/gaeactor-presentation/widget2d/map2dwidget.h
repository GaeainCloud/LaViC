#ifndef MAP2DWIDGET_H
#define MAP2DWIDGET_H

#ifdef USING_QT_OPENGL_FUNCTION

#include "components/function.h"
#include <QThread>
#include <QImage>
#include <QMutex>
#include <QWaitCondition>
#include <QOpenGLFunctions>
#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Compatibility>
#include "head_define.h"

#include <glm/matrix.hpp>
#include "gaeactor_presentation_global.h"

class FunctionAssistant;
class Map2dWidget;
class MapRender;
class Shader;
class QOpenGLShaderProgram;
namespace stdutils {
class OriThread;
}

class MapRenderThread : public QThread, public QOpenGLFunctions
{
    Q_OBJECT

public:
    MapRenderThread(QSurface *surface, QOpenGLContext *mainContext, Map2dWidget *parent = nullptr);
    ~MapRenderThread();

    QMutex* getRendererMutex();

    void setNewSize(int width, int height);
    void stop();
    QOpenGLContext *renderContext() const;

signals:
    void imageReady();
protected:
    void run() override;

private:
    MapRenderThread(const MapRenderThread &) = delete;
    MapRenderThread &operator =(const MapRenderThread &) = delete;
    MapRenderThread(const MapRenderThread &&) = delete;
    MapRenderThread &operator =(const MapRenderThread &&) = delete;

private:
    bool m_running = true;

    int m_width = 100;
    int m_height = 100;
    QMutex _resizeMutex;

    QOpenGLContext *m_mainContext;
    QOpenGLContext *m_renderContext = nullptr;
    QSurface *m_surface;

    bool _setDefaultFboId;

    QMutex _renderOSGSceneMutex;

    bool _pause=false;
    QMutex mutex;
    QWaitCondition condition;

    Map2dWidget *m_pMapWidget;
};
class GAEACTOR_PRESENTATION_EXPORT Map2dWidget : public QOpenGLWidget, public QOpenGLFunctions_3_3_Compatibility
{
    Q_OBJECT
public:
    enum E_ELEMENT_TYPE :int32_t
    {
        E_ELEMENT_TYPE_SENSOR = 0x01,
        E_ELEMENT_TYPE_TRACKING = 0x02,
        E_ELEMENT_TYPE_INTERSECTION_SENSOR_SENSOR = 0x04,
        E_ELEMENT_TYPE_INTERSECTION_SENSOR_ENTITY = 0x08,
        E_ELEMENT_TYPE_WAVE = 0x10,
        E_ELEMENT_TYPE_ROUTE = 0x20,
        E_ELEMENT_TYPE_POI_CONTEXT = 0x40,
        E_ELEMENT_TYPE_TRACKING_CONTEXT = 0x80,
        E_ELEMENT_TYPE_ID_CONTEXT = 0x100,
        E_ELEMENT_TYPE_SCREENCONTEXT = 0x200,
        E_ELEMENT_TYPE_NORMALCONTEXT = 0x400,
        E_ELEMENT_TYPE_ALL = 0xFF
    };
    Q_DECLARE_FLAGS(E_ELEMENT_TYPES, E_ELEMENT_TYPE)
    enum ENUM_TYPE:int32_t
    {
        ENUM_TYPE_POINTS_MULTI,
        ENUM_TYPE_LINES_MULTI,
        ENUM_TYPE_LINES_STIPPLE_MULTI,
        ENUM_TYPE_LINES_STRIP_MULTI,
        ENUM_TYPE_LINES_LOOP_MULTI,
        ENUM_TYPE_TRIGAGLES_MULTI,
        ENUM_TYPE_TRIANGLE_STRIP_MULTI,
        ENUM_TYPE_QUADS_MULTI,
        ENUM_TYPE_POLYGON_MULTI,
        ENUM_TYPE_RADAR
    };
    enum E_GEOTYPE
    {
        E_GEOTYPE_POINT,
        E_GEOTYPE_LINE,
        E_GEOTYPE_MULITLINE,
        E_GEOTYPE_POLYGON,
        E_GEOTYPE_MULITPOLYGON
    };
    struct  tagGeoJsonInfo
    {
        QString name;
        QColor m_color;
        E_GEOTYPE type;
        QJsonObject properties;
        std::vector<LATLNGS_VECTOR> coordinates;

        ////////////////////////////////////////////////////////
        // lines info
        QMap<QString, QString> m_tags;
        double m_width = 1.0f;
        int z_order;
        std::vector<std::tuple<LATLNGS_VECTOR, QColor>> coordinatesExtend;
        ////////////////////////////////////////////////////////
        /// \brief dealPolygonInfo
        ///
        void dealInfo()
        {
            if (type == E_GEOTYPE_LINE || type == E_GEOTYPE_MULITLINE)
            {
                dealLineInfo();
            }
            else if (type == E_GEOTYPE_MULITPOLYGON || type == E_GEOTYPE_POLYGON)
            {
                dealPolygonInfo();
            }

            else if (type == E_GEOTYPE_POINT)
            {
                dealPointInfo();
            }
        }

        void dealPolygonInfo()
        {
           m_color = FunctionAssistant::randColor(128);
        }

        void dealLineInfo()
        {
            m_width = 3.0f;
//            m_color = FunctionAssistant::randColor(255);
            m_color = QColor(0,0,255,255);
            coordinatesExtend.clear();
            for (auto latlnglist : coordinates)
            {
                LATLNGS_VECTOR extentmp = FunctionAssistant::extendLineToPolygonPlane(latlnglist, m_width);
                coordinatesExtend.emplace_back(std::make_tuple(std::move(extentmp), m_color));
            }
        }

        void dealPointInfo()
        {
            m_color = FunctionAssistant::randColor(255);
        }
    };


    struct GeoJsonInfos
    {
        QString name;
        E_GEOTYPE type;
        QHash <QString, tagGeoJsonInfo> subItem;
        GeoJsonInfos()
        {
        }
    };
    enum E_MAP_MODE
    {
        E_MAP_MODE_DISPLAY,
        E_MAP_MODE_DISPLAY_REVIEW,
        E_MAP_MODE_SELECT,
        E_MAP_MODE_SELECT_PATH
    };
    enum E_DRAW_TYPE
    {
        E_DRAW_TYPE_POINTS,
        E_DRAW_TYPE_BOUNDARY_POLYGON,
        E_DRAW_TYPE_HEX_POLYGON
    };
    Map2dWidget(E_MAP_MODE eMapMode, QWidget *parent = nullptr);
    ~Map2dWidget() override;
    void render(QOpenGLContext *_renderContext);
    void updateViewCenter(const double &lon, const double &lat);
    void updateViewCenterRect(const LAT_LNG &a, const LAT_LNG &b);

    int scaleToZoom(double scale) const;
    void resetZoom();
    void clearGeoData();
    void drawGeoData(const GeoJsonInfos& geoinfos,bool bDrawExtendArea, bool bDetail, bool bDrawDynamic);

    void prepare();

    bool bTransfer() const;

    void drawPoint(const UINT64& item_id, const LAT_LNG& pos, const QString& context, float textsize, E_ELEMENT_TYPES eDrawType, bool bClear = false);
    void drawText(const UINT64& item_id, const LAT_LNG& pos, const QString& context, float textsize, E_ELEMENT_TYPES eDrawType, bool bClear = false);
    void updateTextColor(const UINT64& item_id, const LAT_LNG& pos, const QString& context, float textsize, E_ELEMENT_TYPES eDrawType, const QColor& color);
    void drawTrackingLine(const quint64 &trackingid, const  std::vector<LAT_LNG> &waypts, const QColor& color, float linewidthScale = 1.0f);
    void drawRader(const UINT64& item_id,const LAT_LNG& center, const double& startangle, const double& spanangle, const double& radius, const double& rotationSpeed,QColor color= QColor(0, 255, 0, 255));
    void drawTrackingDashedLine(const quint64 &trackingid, const  std::vector<LAT_LNG> &waypts, const QColor& color, float linewidthScale = 1.0f);
    void drawTrackingPoints(const quint64 &trackingid, const  std::vector<LAT_LNG> &waypts, const QColor& color, float linewidthScale = 1.0f);

    void updateEntityItemSelect(UINT64 id, bool bSelect);
    void updateElementSelect(UINT64 id, bool bSelect, bool bClearOld = true);
    bool readGeoJsonData(const std::string & filename, GeoJsonInfos& geoinfos);
    void drawDataToHex(const TYPE_ULID& uildsrc,
                       const TYPE_ULID& agentid,
                       const TYPE_ULID& sensingmediaid,
                       const HEXIDX_HGT_ARRAY& hexidxslist,
                       const POLYGON_LIST& polygonlist,
                       E_DRAW_TYPE drawType,
                       const std::unordered_map<H3INDEX,QColor>& HEXIDX_COLOR_LIST = std::unordered_map<H3INDEX, QColor>(),
                       bool bFiill = true);

private:
    void drawLatLngToHex(const std::vector<LAT_LNG> & originLatLngs, const QColor& color1, bool bDrawDynamic, int32_t res = -1);

protected:
    virtual void paintGL() override;
    virtual void resizeGL(int w, int h) override;
    virtual void initializeGL() override;
    virtual void keyPressEvent(QKeyEvent *event) override;
    virtual void keyReleaseEvent(QKeyEvent *event) override;

    virtual void mouseMoveEvent(QMouseEvent *event) override;
    virtual void mousePressEvent(QMouseEvent *event) override;
    virtual void mouseReleaseEvent(QMouseEvent *event) override;
    virtual void mouseDoubleClickEvent(QMouseEvent *event) override;
    virtual void wheelEvent(QWheelEvent *event) override;
    virtual void showEvent(QShowEvent *event) override;
    virtual void hideEvent(QHideEvent *event) override;
private:

    void initRenderThread();
private:
    void drawDataToUpdateColor(const E_EVENT_MODE& eventmode,const TYPE_ULID& uildsrc, const TYPE_SENSORINFO& sensorinfo, E_DRAW_TYPE drawType);
    void drawDataToHex(const TYPE_ULID& uildsrc, const TYPE_ULID& agentid, const TYPE_ULID& sensingmediaid, const HEXIDX_HGT_ARRAY& hexidxslist, const POLYGON_LIST& polygonlist, const TYPE_SENSORINFO& sensorinfo, E_DRAW_TYPE drawType, const std::unordered_map<H3INDEX,QColor>& HEXIDX_COLOR_LIST = std::unordered_map<H3INDEX, QColor>(), bool bFiill = true);
protected:
    glm::mat4 m_TransformProjectionMatrix;
    glm::mat4 m_TransformViewMatrix;
    glm::mat4 m_TransformModelMatrix;

private:
    unsigned m_vao = 0;
    unsigned m_vbo = 0;
    std::unique_ptr<QOpenGLShaderProgram> m_program;
protected:
    MapRender *m_maprender;
    QOpenGLExtraFunctions  *m_pQOpenGLExtraFunctions;
    bool bPressed;

    QPoint m_lastpt;
    E_MAP_MODE m_eMapMode;

    Shader *mapshader = nullptr;
    Shader *m_lineelementshader = nullptr;
    Shader *m_trielementshader = nullptr;
    Shader *m_pTextshader = nullptr;
    GLuint  m_lineubouniform;
    GLuint  m_triubouniform;
    int m_w;
    int m_h;

    MapRenderThread *m_thread = nullptr;
    std::unordered_map<uint64_t, ENUM_TYPE> m_geoDrawItems;
    std::vector<uint64_t> m_geoDrawEntityItems;
};
#else
#endif

#endif // MAINWINDOW_H
