#ifndef DRAWITEM_H
#define DRAWITEM_H

#include "../components/Triangluation.h"
#include <QList>
#include <glm/matrix.hpp>

#include <QOpenGLExtraFunctions>
#include <unordered_map>
#include "LocationHelper.h"
#include "base_define.h"
#include "head_define.h"

#include "framebuffer.hpp"
#include <QColor>
#include <QReadWriteLock>

namespace stdutils {
class OriThread;
};

class Shader;
class MapRender;
#define LINE_WIDTH_SIZE (0.025)
#define USING_DEAL_WORLD_TO_SCREEN

//#define RECORD_MERCATOR_POLYGONGEOLIST

#ifdef RECORD_MERCATOR_POLYGONGEOLIST
#undef USING_DEAL_WORLD_TO_SCREEN
#else
#endif


//#define USING_PRE_VER_COLOR

struct drawInfo
{
	uint64_t s_v_index;
	uint64_t v_count;
	uint64_t s_i_index;
	uint64_t i_count;
	bool bSelect;
	float linewidthscale;
    glm::vec4  cl;
};
class DrawItem
{
public:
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
    DrawItem(ENUM_TYPE type, GLenum usage, MapRender* _MapRender);
    ~DrawItem();

	void initOpenglFunc(QOpenGLExtraFunctions* _pQOpenGLExtraFunctions);
	void setLineWidth(double scale);
    void setIndices(const std::vector<tagIndex> & indeslist, bool bSelect, float linewidthScale);
    void setVertex(const std::vector<LAT_LNG>& pots, const glm::vec4 &cl, bool bSelect, float linewidthScale, bool bNeedTrans84GC);
    void setVertex_ex(const std::vector<glm::dvec3>& pots, const glm::vec4 &cl, bool bSelect, float linewidthScale, bool bNeedTrans84GC);


	void updateVertex();
	void updateIndices();
	void createVbo();
#ifdef USING_PRE_VER_COLOR
	void setColor(GLfloat r, GLfloat g, GLfloat b, GLfloat a);
	void updateColor();
#endif

	void draw();
    void drawEle(Shader *pshader, GLint first, GLsizei count, bool bSelect, float linewidthScale);
    void drawEleIndices(Shader *pshader, GLint first, GLsizei count, bool bSelect, float linewidthScale);
	void drawParam(GLenum &mode, bool &bSetLineWidth, bool &bSetLineSmooth,bool &bSetPointSize);
	void clear();
    void addSegmentModelMatrix(glm::mat4 modelMatrix = glm::mat4(1.0f));
    void initCount();
	uint64_t getCount();
    void drawItems(Shader *pshader, GLuint  ubouniform, glm::mat4 ProjectionMatrix, glm::mat4 ViewMatrix);
    void updateProjRect(Shader *pshader, const QRectF &_projRect, const int &_width, const int &_height);
    void drawMatrix(Shader *pshader, GLuint  ubouniform, glm::mat4 ProjectionMatrix, glm::mat4 ViewMatrix, glm::mat4 ModelMatrix);
    void drawItems(Shader *pshader, GLuint  ubouniform, glm::mat4 ProjectionMatrix, glm::mat4 ViewMatrix, glm::mat4 ModelMatrix);

	void renderFBOToWindow(Shader *pshader, GLuint  ubouniform, glm::mat4 ProjectionMatrix, glm::mat4 ViewMatrix, glm::mat4 ModelMatrix);
    void updateDrawInfo(const QHash<uint64_t, drawInfo>& _modelMatrixListVertex,
                        std::vector<glm::dvec3> &&_pVerticesVector,
                        std::vector<glm::vec4> &&_pclolorsVector,
                        std::vector<tagIndex> &&_pIndicesVector);


	void setMapRender(MapRender* _MapRender);

	void redrawDataWinSize(int w, int h);
	void initdrawDataWinSize(int w, int h);
private:

    void updatePt(const glm::dvec3& pt, const glm::vec4& cl);
	void generateSegment();
	bool setCurrentSegmentVertexIndexBegin();
	bool setCurrentSegmentVertexIndicesBegin();
    bool setCurrentSegmentVertexIndexEnd(bool bSelect, float linewidthScale, const glm::vec4 &cl);
    bool setCurrentSegmentVertexIndicesEnd(bool bSelect, float linewidthScale);

	uint64_t getVertexIndex();
	uint64_t getIndicesIndex();
public:
    ENUM_TYPE m_type;
	GLenum m_usage;
    GLuint m_vao;
    GLuint  m_vboVertex;

	GLuint  m_eboIndices;
    std::vector<glm::dvec3> m_pVerticesVector;
	std::vector<tagIndex> m_pIndicesVector;
#ifdef USING_PRE_VER_COLOR
	GLuint  m_vboColor;
	std::vector<glm::vec4> m_pclolorsVector;
#endif

	bool m_bInitColor;
	bool m_bInitVertex;
	bool m_bInitIndices;
	uint64_t m_usingVertexNum;
	uint64_t m_usingIndicesNum;
	bool m_usingVertexUpdate;
	bool m_usingIndicesUpdate;


	GLenum m_mode;
	bool m_bSetLineWidth = false;
	bool m_bSetLineSmooth = false;
	bool m_bSetPointSize = false;

	QList<glm::mat4> m_modelMatrixList;

    QHash<uint64_t, drawInfo>m_modelMatrixListVertex;

	QOpenGLExtraFunctions *m_QOpenGLExtraFunctions;

	float m_linewidth;
	MapRender* m_pMapRender;

	FrameBuffer *m_dispaly_fbo;
	int m_width;
	int m_height;
};

namespace std {
	template<> struct hash<std::pair<uint64_t, uint64_t>> {
		size_t operator()(const std::pair<uint64_t, uint64_t>& p)const {
			return hash<uint64_t>()(p.first) + \
				hash<uint64_t>()(p.second);
		}
	};
};

class DrawElements
{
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

	typedef struct tagGemotry
	{
		std::vector<LAT_LNG> _polygongeolist;
		std::vector<tagIndex> _polygongeoindexlist;
		glm::vec4 cl;
		E_ELEMENT_TYPE elementType;
		bool bUpdateRedredraw;
		bool bSelect;
		bool bNeedTrans84GC;
		float linewidthScale;
		int offset;
		bool bVisiable = true;

		double startangle;
		double spanangle;
		double rotationSpeed;
		double rotationAngle;
		bool bPositive;

        bool bReParse;
#ifdef RECORD_MERCATOR_POLYGONGEOLIST
        std::vector<glm::dvec3> m_mercator_polygongeolist;
#endif
	}GEMOTRY_DATD;

	DrawElements(DrawItem::ENUM_TYPE drawType, GLenum usage, MapRender* _MapRender);
	~DrawElements();
	void initOpenglFunc(QOpenGLExtraFunctions* _pQOpenGLExtraFunctions);
    void updateElementIndexAndData(uint64_t id, const  std::vector<tagIndex> &indices, std::vector<LAT_LNG> &pts, const QColor& cl, E_ELEMENT_TYPE elementType,bool bSelect, float linewidthScale = 1.0f, bool bNeedTrans84GC = true);
	void updateItemVisiable(const uint64_t& id, bool bVisiable);
	void updatePairElementVisiable(uint64_t srcid, uint64_t dstid, uint64_t sensingmediaid, bool bVisiable);
	void appendItem(uint64_t id, const std::vector<LAT_LNG>& pots, const QColor &_cl, E_ELEMENT_TYPE elementType,bool bSelect, float linewidthScale = 1.0f,bool bNeedTrans84GC = true);
    void updateItem(uint64_t id, const std::vector<LAT_LNG>& pots, const QColor &_cl, E_ELEMENT_TYPE elementType,bool bSelect, float linewidthScale = 1.0f,bool bNeedTrans84GC = true);
	void updateItemRadar(uint64_t id, const std::vector<LAT_LNG>& pots, const QColor& _cl, const double& startangle, const double& spanangle, const double& rotationSpeed, E_ELEMENT_TYPE elementType, bool bSelect, float linewidthScale = 1.0f, bool bNeedTrans84GC = true);
	void updateItemColor(uint64_t id, const QColor &_cl);
    void updateElementSelect(uint64_t id,bool bSelect, bool bClearOld);

	void updatePairElementColor(uint64_t srcid, uint64_t dstid, uint64_t sensingmediaid, const QColor &_cl);
	void updatePairElementSelect(uint64_t srcid, uint64_t dstid, uint64_t sensingmediaid, bool bSelect, bool bClearOld);
	void clear_Items();
    void clearItem(uint64_t id);
	bool isContainsItem(uint64_t id);
	bool isContainsPair(uint64_t srcid, uint64_t dstid, uint64_t sensingmediaid);
    void updatePairItem(uint64_t srcid, uint64_t dstid, uint64_t sensingmediaid, std::vector<LAT_LNG>& pots, const QColor &_cl, E_ELEMENT_TYPE elementType, bool bentityisSensorProprety,bool bSelect, float linewidthScale = 1.0f,bool bNeedTrans84GC = true);
	void clear_PairItems();
	void clearPairItem(uint64_t srcid, uint64_t dstid, uint64_t sensingmediaid);



    void updateProjRect(Shader *pshader, const QRectF& _projRect, const int&  _width, const int& _height);


    void redrawMatrix(Shader *pshader, GLuint _ubouniform, \
                                   glm::mat4& _TransformProjectionMatrix, \
                                   glm::mat4& _TransformViewMatrix, \
                                   glm::mat4& _TransformModelMatrix);

    void renderItems(Shader* mapshader,Shader *pshader, GLuint _ubouniform, glm::mat4& _TransformProjectionMatrix,
                     glm::mat4 &_TransformViewMatrix,
                     glm::mat4 &_TransformModelMatrix,
                     E_ELEMENT_TYPES _show_ele_type,
                     bool bPickingMode = false);
    void setLineWidth(double scale);
	DrawItem::ENUM_TYPE getDrawType();
	bool isEmpty();
	void setMapRender(MapRender* _MapRender);
    void redrawData(bool bReparse = false);
	void redrawDataWinSize(int w, int h);
	void initdrawDataWinSize(int w, int h);

    void thread_callback_Loop(void* param);
    void setShow_ele_type(const DrawElements::E_ELEMENT_TYPES &newShow_ele_type);

private:
    void drawItem(const std::vector<LAT_LNG>& pots, const std::vector<tagIndex>& _polygongeoindexlist, const glm::vec4 &cl, bool bSelect, float linewidthScale,bool bNeedTrans84GC);
    void drawItem_ex(const std::vector<glm::dvec3>& pots, const std::vector<tagIndex>& _polygongeoindexlist, const glm::vec4 &cl, bool bSelect, float linewidthScale,bool bNeedTrans84GC);


    void updateVectors(std::vector<glm::dvec3>& _pVerticesVector ,std::vector<glm::vec4>& _pclolorsVector, std::vector<tagIndex>& _pIndicesVector,const EVENT_KEY_TYPE& key, GEMOTRY_DATD& geomtry_data);
    void updateVectors_ex(GEMOTRY_DATD & geomtry_data);


    std::vector<glm::dvec3> parseListToMercator(const std::vector<LAT_LNG> &pts, bool bNeedTrans84GC);
    glm::dvec3 parseToMercator(const LAT_LNG& pos, bool bNeedTrans84GC);
private:
	DrawItem * m_pDrawElement;



    QReadWriteLock m_data_mutex;
    std::unordered_map<uint64_t, GEMOTRY_DATD> m_data;
    QReadWriteLock m_pairdata_mutex;
    std::unordered_map<EVENT_KEY_TYPE, GEMOTRY_DATD> m_pairdata;
	QOpenGLExtraFunctions* m_QOpenGLExtraFunctions;
    DrawItem::ENUM_TYPE m_drawType;
	MapRender* m_pMapRender;



    QReadWriteLock m_render_data_mutex;
    QHash<uint64_t, drawInfo> m_modelMatrixListVertex;
    std::vector<glm::dvec3> m_pVerticesVector;
    std::vector<glm::vec4> m_pclolorsVector;
    std::vector<tagIndex> m_pIndicesVector;

    DrawElements::E_ELEMENT_TYPES m_show_ele_type;
    stdutils::OriThread *m_pRenderDataDealThread;
};
#endif // DRAWITEM_H
