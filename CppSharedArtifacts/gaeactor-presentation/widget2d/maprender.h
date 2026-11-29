#ifndef MAPRENDER_H
#define MAPRENDER_H
#include <unordered_map>
#include "components/function.h"
#include "ProjectionEPSG3857.h"
#include "Shader.h"
#include "framebuffer.hpp"

#include "TextCharacter.h"
#include "TextCharTexture.h"
#include "DrawTextItem.h"
#include "DrawItem.h"
#include <QMutex>

#include "gaeactor_presentation_global.h"


struct FIBITMAP;
class   TileKey
{
public:
	enum E_STATUS
	{
		STATUS_OK,
		STATUS_DOWNLOADING,
		STATUS_DOWNLOADING_PREPARE_NEED_UPDATE,
		STATUS_DOWNLOADING_PREPARE_NEED_UPDATE_OK,
		STATUS_NEED_UPDATE,
	};
public:
	GeoTilePos        key;
	Mercator     start;
	Mercator     end;
    unsigned    textureId;
	E_STATUS         status;
	FIBITMAP * image;

	bool operator==(const TileKey& other) const
	{
		return key == other.key && status == other.status;
	}
};

class   Task
{
public:
	GeoTilePos        key;
	FIBITMAP*   image;
};


typedef std::vector<TileKey>    ArrayKey;
typedef Task*    TASK_PTR;



//#define UNSHOW_MAP

namespace threadpoolutils{
template <typename T>
class ThreadPoolProcessor;
};

namespace stdutils{
class OriMutexLock;
};

class FunctionAssistant;
class IconItem;
class QOpenGLExtraFunctions;
class TileHttpClient;
class QNetworkDiskCache;
class QNetworkAccessManager;

class GAEACTOR_PRESENTATION_EXPORT MapRender
{
public:
    enum E_RENDER_MODE
    {
        E_RENDER_MODE_DISPLAY,
		E_RENDER_MODE_DISPLAY_REVIEW,
		E_RENDER_MODE_SELECT,
		E_RENDER_MODE_SELECT_PATH
    };

    enum E_ICON_FLAG
    {
        E_ICON_FLAG_UNKNOWN,
        E_ICON_FLAG_MOVING,
        E_ICON_FLAG_UNMOVING,
        E_ICON_FLAG_WAYPOINTS,
		E_ICON_FLAG_SENSOR,
		E_ICON_FLAG_ENTITY,
		E_ICON_FLAG_USERDEFINED,
	};
    MapRender(E_RENDER_MODE eRenderMode);
	virtual ~MapRender(void);
	void setInitFlag(bool flag);

	void initOpenglFunc(QOpenGLExtraFunctions* _pQOpenGLExtraFunctions);
	void initTextFonts();
	void initailize(int w, int h);
	void setInitWindowSize(int w, int h);
	void reSize(int w, int h);
	void resize(int w, int h);
    void render(QOpenGLContext *context, Shader *elementshader, Shader *trielementshader, Shader *mapshader, Shader *textshader, GLuint  _ubouniform, GLuint  _triubouniform);
    void updateFrame(QOpenGLContext *context, Shader *mapshader);
    void renderPick(QOpenGLContext* context, Shader* elementshader, Shader* trielementshader, Shader* mapshader, Shader* textshader, GLuint _ubouniform, GLuint _triubouniform, bool bUsinginnerfbo);
    void renderMap(QOpenGLContext *context, Shader *shader);
	void renderElements(QOpenGLContext *context, Shader *elementshader, Shader *trielementshader,Shader *mapshader, GLuint  _ubouniform, GLuint  _triubouniform);
    void renderFBOToWindow(Shader* mapshader);
    void renderPickFBOToWindow(Shader* mapshader);
    void renderMapTextureToFBO(Shader* mapshader, bool bClear);
    void renderIconToFBO(Shader* mapshader, bool bPickMode = false);
    void renderElementsTextureToFBO(Shader* mapshader,Shader* elementshader, GLuint _ubouniform, Shader *trielementshader, GLuint  _triubounifor,bool bPickingMode = false);
    void renderText(Shader *textshader);
	void renderTexture(Shader* shader, TileKey& key);
	void requestTiles();
	void scaleTo(const QRectF& projRect);
	void scaleTo(const projectionmercator::GeoLatLngRect& geoRect);
	void moveTo(const QPointF& projPos,bool bUpdateCenter = true);
    void moveTo(const LAT_LNG& geoPos);
    void setCenter(const LAT_LNG& geoPos);
	int scaleToZoom(double scale) const;
	double zoomToScale(int zoom) const;
	void updateCenter(const QPointF& projPos);
    Mercator screenToWorld(QPoint pos);

    LAT_LNG screenToLatLng(QPointF pos);
	LAT_LNG screenCenterToLatLng();

    uint32_t pickingPhase(int x, int y);

	int getWidth();
	int getHeight();

	QRectF getProjRect();

	QPoint worldToScreen(const Mercator& world);
	QPointF worldToScreenF(const Mercator& world);
	QPointF worldToScreenFH(const Mercator& world);
	Mercator mercatorworldTomecatorScreen(const Mercator& world);

	Mercator getScreenMercatorLeftTop();
	void moveDrag(QPoint curpt, QPoint lastpt);
	void resetOffset();
	void move(QPoint curpt, QPoint lastpt);
	void dealScale(bool bSacleFlag);
	bool dealZoomByScale();
	bool dealZoom();
	double getScale();

	void updateTranfer();
	void dealElementsScale();
	void zoom(bool flag);
	void movetoScreenpos(QPoint pos, Mercator world);
	void zoomByPosition(bool flag, QPoint pos);
	int getZoom();
	void setZoom(int newzoom, bool recalcscale = true);
	void rtesetZoom();
	double getResolution();
	bool qFuzzyCompare(double p1, double p2);

	void releaseInvalidKey();
	bool getKeyFromCache(GeoTilePos key, TileKey& res);
	void releaseTask();
	FIBITMAP* getFromCache(GeoTilePos key, TileKey::E_STATUS &status);
	std::string getImagePath(int zoom, int x, int y);
	BYTE* subImage(int x, int y, int w, int h, BYTE* src);

	FIBITMAP* createTextureFromImage(const char* fileName, TileKey key);
    FIBITMAP* createImage(const char* fileName);
    FIBITMAP* createImageWeb(const GeoTilePos &key);
    FIBITMAP* getImage(const GeoTilePos &key);
    void updateToTexture();
    bool onTaskExe(TASK_PTR task);
    bool onTaskFinish(TASK_PTR task);


	void dealTileCallback(const GeoTilePos& srckey, const QByteArray& imgarray);

	void setShowProperty(DrawElements::E_ELEMENT_TYPES _show_ele_type, bool bShow);

	void clear_draws();


	void updateVisiable(const std::vector<uint64_t>& ids, bool bVisiable);

	void updateEntiyIconVisiable(const uint64_t& id, bool bVisiable);
	void updateTrackingLineVisiable(const uint64_t& id, bool bVisiable);
	void updateElementVisiable(const uint64_t& id, bool bVisiable);
	void updateTextVisiable(const uint64_t& id, bool bVisiable);

    void appendWaypointsItem(const uint64_t& id, const LAT_LNG& pos, float fsize = 1.0, bool bNeedTrans84GC = true, bool bEnableScale = true);
	void appendIconItem(const uint64_t& id, const QString& iconPatah, const LAT_LNG& pos, float fsize = 1.0, bool bNeedTrans84GC = true, bool bAnchorTop = true,bool bEnableScale = true);
	void appendEntityIconPathItem(const uint64_t& id,const QString &iconPatah, const LAT_LNG& pos, float pitch, float roll, float yaw, E_ENTITY_PROPERTY entityProperty, float fsize = 1.0, bool bNeedTrans84GC = true, bool bEnableScale = true);
	void appendEntityItem(const uint64_t& id, const LAT_LNG& pos, float pitch, float roll, float yaw, E_ENTITY_PROPERTY entityProperty, float fsize = 1.0, bool bNeedTrans84GC = true, bool bEnableScale = true);

    void appendIconItem(const std::string & iconpath, E_ICON_FLAG bMoving);
	IconItem* findIconItemByIconName(const std::string & iconpath);
	IconItem* findIconItemByEntityId(uint64_t id);
	void clear_EntityItems();
	void clearEntityItem(uint64_t id);
    void updateEntityItemSelect(const uint64_t& id,bool bSelect);
    void updateElementSelect(const uint64_t& id,bool bSelect,bool bClearOld = true);

    void updateElementIndexAndData(DrawItem::ENUM_TYPE type, const uint64_t& id, std::vector<tagIndex> &indices, std::vector<LAT_LNG> &pts, const QColor& cl, DrawElements::E_ELEMENT_TYPE elementType,bool bSelect, bool bNeedTrans84GC = true, float linewidthScale = 1.0f);
	QRectF drawTextScreen(const uint64_t& id, QPoint screenpos, const QColor &cl, const QString& text,float textsize, DrawElements::E_ELEMENT_TYPES eDrawType, bool bBold = false,ENUM_TEXT_ALIGN alignType = (ENUM_TEXT_ALIGN)(ENUM_TEXT_ALIGN_HOR_CENTER | ENUM_TEXT_ALIGN_VER_CENTER));
	QRectF drawTextPos(const uint64_t& id, const LAT_LNG& pos, const QColor& cl, const QString& text, float textsize, DrawElements::E_ELEMENT_TYPES eDrawType, bool bBold = false, ENUM_TEXT_ALIGN alignType = (ENUM_TEXT_ALIGN)(ENUM_TEXT_ALIGN_HOR_CENTER | ENUM_TEXT_ALIGN_VER_CENTER));

	QRectF drawText(const uint64_t& id, const Mercator& worldpos, const LAT_LNG &latlng,bool bTransfer, bool bScreen, const QColor &cl, const QString& text, float textsize, DrawElements::E_ELEMENT_TYPES eDrawType, bool bBold = false, ENUM_TEXT_ALIGN alignType = (ENUM_TEXT_ALIGN)(ENUM_TEXT_ALIGN_HOR_CENTER | ENUM_TEXT_ALIGN_VER_CENTER));
	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void clear_texts();
	void clearText(uint64_t id);

    void appendTrackingLineData(DrawItem::ENUM_TYPE type, const uint64_t& id, std::vector<LAT_LNG> &pts, const QColor& cl, DrawElements::E_ELEMENT_TYPE elementType,bool bSelect, bool bNeedTrans84GC = true, float linewidthScale = 1.0f);
	void clear_trackingLineDatas();
	void clearTrackingLineData(uint64_t id);

	void updateElementDataColor(DrawItem::ENUM_TYPE type, const uint64_t& id, const QColor& cl);
	void updateElementDataSelect(DrawItem::ENUM_TYPE type, const uint64_t& id, bool bSelect, bool bClearOld = true);

	void updateElementData(DrawItem::ENUM_TYPE type, const uint64_t& id, const std::vector<LAT_LNG> &pts, const QColor& cl, DrawElements::E_ELEMENT_TYPE elementType,bool bSelect, bool bNeedTrans84GC = true, float linewidthScale = 1.0f);
	void updateElementDataRadar( const uint64_t& id, const std::vector<LAT_LNG>& pts, const QColor& cl, const double& startangle, const double& spanangle, const double& rotationSpeed, DrawElements::E_ELEMENT_TYPE elementType, bool bSelect, bool bNeedTrans84GC = true, float linewidthScale = 1.0f);
	void clear_elementDatas(DrawItem::ENUM_TYPE type);
	void clearElementData(DrawItem::ENUM_TYPE type, uint64_t id);


	void updateElementPairDataColor(DrawItem::ENUM_TYPE type, const uint64_t& srcid, const uint64_t& dstid, const uint64_t& sensingmediaid, const QColor& cl);
	void updateElementPairDataSelect(DrawItem::ENUM_TYPE type, const uint64_t& srcid, const uint64_t& dstid, const uint64_t& sensingmediaid, bool bSelect, bool bClearOld = true);
    void updateElementPairData(DrawItem::ENUM_TYPE type, const uint64_t& srcid, const uint64_t& dstid, const uint64_t& sensingmediaid, std::vector<LAT_LNG> &pts, const QColor& cl, DrawElements::E_ELEMENT_TYPE elementType, bool bentityisSensorProprety ,bool bSelect, bool bNeedTrans84GC = true, float linewidthScale = 1.0f);
	void clear_ElementPairDatas(DrawItem::ENUM_TYPE type);
	void clearElementPairData(DrawItem::ENUM_TYPE type, const uint64_t& srcid, const uint64_t& dstid, const uint64_t& sensingmediaid);
	bool isContainsPair(DrawItem::ENUM_TYPE type,const uint64_t& srcid, uint64_t dstid, uint64_t sensingmediaid);

    void setTransfer(bool bTransfer);
    void redrawData();
	void redrawDataWinSize(int w,int h);
	void initdrawDataWinSize(int w, int h);
	bool bTransfer() const;

    E_RENDER_MODE eRenderMode() const;

    void setUbouniform(GLuint newUbouniform);

    void setTriubouniform(GLuint newTriubouniform);

    void renderMatrix(Shader *newLineelementshader,Shader *newTrielementshader, GLuint  _ubouniform, GLuint  _triubouniform);
    void setLineelementshader(Shader *newLineelementshader);

    void setTrielementshader(Shader *newTrielementshader);

private:
    void deal_task_callback(TASK_PTR&&eventdata);
    void deal_cancel_task_callback(TASK_PTR&&eventdata);
    void append_task_to_deal(TASK_PTR&&key);
	void calc_piexl_meters();
private:
	int     m_width;
	int     m_height;
	double w_pixel_mters;
	double h_pixel_mters;

	QRectF m_projRect;
	QPointF mProjCenter;
	int  _offsetX;
	int  _offsetY;
	bool    _isInit;
	double mMinScale;
	double mMaxScale;
	double mOriginScale;
	double mScale;
	double mAzimuth;
	int mCurZoom;
	int mCurZoomMin;
	int mCurZoomMax;

	ArrayKey _screenNeed;
    ArrayKey _caches;
    stdutils::OriMutexLock* m_taskMutex;

    threadpoolutils::ThreadPoolProcessor<TASK_PTR>* m_task_processor;

	bool _needRedraw;
    FrameBuffer *dispaly_fbo;
    FrameBuffer *pick_fbo;
    unsigned map_textureId;
	glm::mat4 m_TransformProjectionMatrix;
	glm::mat4 m_TransformViewMatrix;
	glm::mat4 m_TransformModelMatrix;

	QList<DrawItem::ENUM_TYPE> m_draworder;
	std::unordered_map<DrawItem::ENUM_TYPE, DrawElements* > m_elementvaos;
	std::unordered_map<DrawItem::ENUM_TYPE, DrawElements* > m_elementvaosTracking;

	std::unordered_map<uint64_t, DrawElements*> m_trackingentity;

    std::unordered_map<uint64_t, std::tuple<LAT_LNG, float, float, float, E_ICON_FLAG,QString>> m_entityItems;
    std::unordered_map<std::string, std::tuple<IconItem*, E_ICON_FLAG>> m_IconItems;

	QOpenGLExtraFunctions* m_pQOpenGLExtraFunctions;

	bool m_bTransfer;

	FontsManager m_CFontManager;
	int m_fontNormalcode;
	int m_fontBoldcode;

	DrawTextItem* m_sDrawTextItem;
	std::unordered_map<uint64_t,std::tuple<tagTextChars, DrawElements::E_ELEMENT_TYPES>> m_textList;


	DrawElements::E_ELEMENT_TYPES m_show_ele_type;

    E_RENDER_MODE m_eRenderMode;


    Shader *m_lineelementshader = nullptr;
    Shader *m_trielementshader = nullptr;
    GLuint  m_ubouniform;
    GLuint  m_triubouniform;



    QNetworkDiskCache* mCache;
    QNetworkAccessManager* networkManager;

    TileHttpClient* m_pHttpClient;
};
#endif
