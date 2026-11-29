#include "maprender.h"
#include "components/function.h"
#include "Shader.h"

#include <vector>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>
#include <glm/gtx/matrix_decompose.hpp>
#include <glm/gtx/euler_angles.hpp>


#include <glm/gtc/type_ptr.hpp>
#include <QtMath>
#include <iostream>
#include <QDebug>
#include <QColor>
#include <QImage>

#include <FreeImage/FreeImage.h>
#include "../components/mapmath.hpp"
#include "IconItem.hpp"
#include <QOpenGLExtraFunctions>
#include <QCoreApplication>
//#include "../components/configmanager.h"
#include "settingsconfig.h"
//#include "../datamanager/datamanager.hpp"
#include "runningmodeconfig.h"
#include "../components/httpclient/tilehttpclient.hpp"
#include "TaskThreadPool.h"
#include "./src/OriginalMutex.h"

#include <QNetworkAccessManager>
#include <QNetworkDiskCache>
#include <QDir>

#define minvalue(a,b)  (((a)>(b))?(b):(a))
#define maxvalue(a,b)  (((a)<(b))?(b):(a))


#define USING_BIG_TEXTURE

#define USING_BUFFER_CACHE
#define USING_THREAD_CACHE

#define USING_NA

#define INIT_ZOOM_LEVEL (8)

double wheelExponentDown = pow(2, 1.0 / 5.0);
double wheelExponentUp = pow(2, 1.0 / 2.0);

MapRender::MapRender(E_RENDER_MODE eRenderMode)
    : m_taskMutex( new stdutils::OriMutexLock())
    , m_task_processor(nullptr)
    , m_pQOpenGLExtraFunctions(nullptr)
    , m_bTransfer(true)
    , m_eRenderMode(eRenderMode)
    , mCache(nullptr)
    , networkManager(nullptr)
    , m_pHttpClient(nullptr)
{
	_offsetX = 0;
	_offsetY = 0;

	_isInit = false;

	mMinScale = 1e-8;
	mMaxScale = 1e+2;
	mOriginScale = 1.0;
	mAzimuth = 0.0;

	mCurZoomMin = 1;
	mCurZoomMax = 22;


	rtesetZoom();

	_needRedraw = true;
	dispaly_fbo = new FrameBuffer(false);
	pick_fbo = new FrameBuffer(true);

	map_textureId = 0;
	m_draworder.push_back(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI);
	m_draworder.push_back(DrawItem::ENUM_TYPE_TRIANGLE_STRIP_MULTI);
	m_draworder.push_back(DrawItem::ENUM_TYPE_QUADS_MULTI);
	m_draworder.push_back(DrawItem::ENUM_TYPE_POLYGON_MULTI);

	m_draworder.push_back(DrawItem::ENUM_TYPE_POINTS_MULTI);
	m_draworder.push_back(DrawItem::ENUM_TYPE_LINES_MULTI);
	m_draworder.push_back(DrawItem::ENUM_TYPE_LINES_STIPPLE_MULTI);
	m_draworder.push_back(DrawItem::ENUM_TYPE_LINES_STRIP_MULTI);
	m_draworder.push_back(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI);
	m_draworder.push_back(DrawItem::ENUM_TYPE_RADAR);

	m_elementvaos.insert(std::make_pair(DrawItem::ENUM_TYPE_POINTS_MULTI, new DrawElements(DrawItem::ENUM_TYPE_POINTS_MULTI, GL_DYNAMIC_DRAW, this)));
	m_elementvaos.insert(std::make_pair(DrawItem::ENUM_TYPE_QUADS_MULTI, new DrawElements(DrawItem::ENUM_TYPE_QUADS_MULTI, GL_DYNAMIC_DRAW, this)));
	m_elementvaos.insert(std::make_pair(DrawItem::ENUM_TYPE_LINES_MULTI, new DrawElements(DrawItem::ENUM_TYPE_LINES_MULTI, GL_DYNAMIC_DRAW, this)));
	m_elementvaos.insert(std::make_pair(DrawItem::ENUM_TYPE_LINES_STIPPLE_MULTI, new DrawElements(DrawItem::ENUM_TYPE_LINES_STIPPLE_MULTI, GL_DYNAMIC_DRAW, this)));
	m_elementvaos.insert(std::make_pair(DrawItem::ENUM_TYPE_POLYGON_MULTI, new DrawElements(DrawItem::ENUM_TYPE_POLYGON_MULTI, GL_DYNAMIC_DRAW, this)));
	m_elementvaos.insert(std::make_pair(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI, new DrawElements(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI, GL_DYNAMIC_DRAW, this)));
	m_elementvaos.insert(std::make_pair(DrawItem::ENUM_TYPE_TRIANGLE_STRIP_MULTI, new DrawElements(DrawItem::ENUM_TYPE_TRIANGLE_STRIP_MULTI, GL_DYNAMIC_DRAW, this)));
	m_elementvaos.insert(std::make_pair(DrawItem::ENUM_TYPE_LINES_STRIP_MULTI, new DrawElements(DrawItem::ENUM_TYPE_LINES_STRIP_MULTI, GL_DYNAMIC_DRAW, this)));
	m_elementvaos.insert(std::make_pair(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, new DrawElements(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, GL_DYNAMIC_DRAW, this)));
	m_elementvaos.insert(std::make_pair(DrawItem::ENUM_TYPE_RADAR, new DrawElements(DrawItem::ENUM_TYPE_RADAR, GL_DYNAMIC_DRAW, this)));

	m_elementvaosTracking.insert(std::make_pair(DrawItem::ENUM_TYPE_POINTS_MULTI, new DrawElements(DrawItem::ENUM_TYPE_POINTS_MULTI, GL_DYNAMIC_DRAW, this)));
	m_elementvaosTracking.insert(std::make_pair(DrawItem::ENUM_TYPE_QUADS_MULTI, new DrawElements(DrawItem::ENUM_TYPE_QUADS_MULTI, GL_DYNAMIC_DRAW, this)));
	m_elementvaosTracking.insert(std::make_pair(DrawItem::ENUM_TYPE_LINES_MULTI, new DrawElements(DrawItem::ENUM_TYPE_LINES_MULTI, GL_DYNAMIC_DRAW, this)));
	m_elementvaosTracking.insert(std::make_pair(DrawItem::ENUM_TYPE_LINES_STIPPLE_MULTI, new DrawElements(DrawItem::ENUM_TYPE_LINES_STIPPLE_MULTI, GL_DYNAMIC_DRAW, this)));
	m_elementvaosTracking.insert(std::make_pair(DrawItem::ENUM_TYPE_POLYGON_MULTI, new DrawElements(DrawItem::ENUM_TYPE_POLYGON_MULTI, GL_DYNAMIC_DRAW, this)));
	m_elementvaosTracking.insert(std::make_pair(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI, new DrawElements(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI, GL_DYNAMIC_DRAW, this)));
	m_elementvaosTracking.insert(std::make_pair(DrawItem::ENUM_TYPE_TRIANGLE_STRIP_MULTI, new DrawElements(DrawItem::ENUM_TYPE_TRIANGLE_STRIP_MULTI, GL_DYNAMIC_DRAW, this)));
	m_elementvaosTracking.insert(std::make_pair(DrawItem::ENUM_TYPE_LINES_STRIP_MULTI, new DrawElements(DrawItem::ENUM_TYPE_LINES_STRIP_MULTI, GL_DYNAMIC_DRAW, this)));
	m_elementvaosTracking.insert(std::make_pair(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, new DrawElements(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI, GL_DYNAMIC_DRAW, this)));
	m_elementvaosTracking.insert(std::make_pair(DrawItem::ENUM_TYPE_RADAR, new DrawElements(DrawItem::ENUM_TYPE_RADAR, GL_DYNAMIC_DRAW, this)));



	m_CFontManager.initialize();
	initTextFonts();
	m_sDrawTextItem = new DrawTextItem(this);
	m_TransformModelMatrix = glm::mat4(1.0f);//创建一个单位矩阵
	m_TransformViewMatrix = glm::mat4(1.0f);//创建一个单位矩阵

//	m_show_ele_type = DrawElements::E_ELEMENT_TYPE_ALL;
	//	m_show_ele_type = DrawElements::E_ELEMENT_TYPE_ROUTE;

    m_show_ele_type = (DrawElements::E_ELEMENT_TYPES)(/*DrawElements::E_ELEMENT_TYPE_NORMALCONTEXT |*/DrawElements::E_ELEMENT_TYPE_INTERSECTION_SENSOR_ENTITY|DrawElements::E_ELEMENT_TYPE_SCREENCONTEXT |DrawElements::E_ELEMENT_TYPE_SENSOR | DrawElements::E_ELEMENT_TYPE_WAVE | DrawElements::E_ELEMENT_TYPE_TRACKING | DrawElements::E_ELEMENT_TYPE_ROUTE);

    int usingThreads = 10;
    m_task_processor = new threadpoolutils::ThreadPoolProcessor<TASK_PTR>(" gaeactor_hub_http_event_threads ",usingThreads);
    m_task_processor->set_deal_event_func_callback(std::bind(&MapRender::deal_task_callback, this,std::placeholders::_1));
    m_task_processor->set_cancel_deal_event_func_callback(std::bind(&MapRender::deal_cancel_task_callback, this,std::placeholders::_1));

    QString cacheDir = QCoreApplication::applicationDirPath() + "/cacheDir";
    if (mCache == nullptr)
    {
        QDir(cacheDir).removeRecursively();
        mCache = new QNetworkDiskCache(nullptr);
        mCache->setCacheDirectory(cacheDir);
    }
    if (networkManager == nullptr)
    {
        networkManager = new QNetworkAccessManager(nullptr);
        networkManager->setCache(mCache);
    }
    if (m_pHttpClient == nullptr)
    {
        m_pHttpClient = new TileHttpClient(nullptr);

        m_pHttpClient->setTileRequestCallback(this, std::bind(&MapRender::dealTileCallback, this, std::placeholders::_1, std::placeholders::_2));
    }

    m_pHttpClient->setNetworkManager(networkManager);
}

MapRender::~MapRender(void)
{
	if (dispaly_fbo)
	{
		delete dispaly_fbo;
	}

	if (pick_fbo)
	{
		delete pick_fbo;
	}


	for (ArrayKey::iterator itr = _caches.begin(); itr != _caches.end(); )
	{
		bool    bDelete = true;
		if (bDelete)
		{
#ifdef  USING_BUFFER_CACHE
			if ((*itr).image)
			{
				FreeImage_Unload((*itr).image);
			}
#else
			if ((*itr).textureId != 0)
			{
				glDeleteTextures(1, &(*itr).textureId);
			}
#endif
			itr = _caches.erase(itr);
		}
		else
		{
			++itr;
		}
	}


	auto itor = m_elementvaos.begin();
	while (itor != m_elementvaos.end())
	{
		DrawElements* pDrawElements = itor->second;
		if (pDrawElements)
		{
			delete pDrawElements;
		}
		itor++;
	}
	m_elementvaos.clear();

	auto itor2 = m_elementvaosTracking.begin();
	while (itor2 != m_elementvaosTracking.end())
	{
		DrawElements* pDrawElements = itor2->second;
		if (pDrawElements)
		{
			delete pDrawElements;
		}
		itor2++;
	}
	m_elementvaosTracking.clear();

	auto iconitemitor = m_IconItems.begin();
	while (iconitemitor != m_IconItems.end())
	{
		IconItem* pIconItem = std::get<0>(iconitemitor->second);
		if (pIconItem)
		{
			delete pIconItem;
		}
		iconitemitor++;
	}
	m_IconItems.clear();


    if (m_pHttpClient != nullptr)
    {
        m_pHttpClient->deleteLater();
    }
    if (mCache != nullptr)
    {
        mCache->deleteLater();
    }

    if (networkManager != nullptr)
    {
        networkManager->deleteLater();
    }

    if(m_task_processor)
    {
        delete m_task_processor;
        m_task_processor = nullptr;
    }

    if(m_taskMutex)
    {
        delete m_taskMutex;
    }

    if(m_task_processor)
    {
        delete m_task_processor;
        m_task_processor = nullptr;
    }
}
void MapRender::append_task_to_deal(TASK_PTR&& key)
{
    if(m_task_processor)
    {
        m_task_processor->appendEvent(std::move(key));
    }
}


void  MapRender::setInitFlag(bool flag)
{
	_isInit = flag;

}

void MapRender::initOpenglFunc(QOpenGLExtraFunctions* _pQOpenGLExtraFunctions)
{
	m_pQOpenGLExtraFunctions = _pQOpenGLExtraFunctions;
	dispaly_fbo->initOpenglFunc(_pQOpenGLExtraFunctions);
	pick_fbo->initOpenglFunc(_pQOpenGLExtraFunctions);

	auto itor = m_elementvaos.begin();
	while (itor != m_elementvaos.end())
	{
		DrawElements* pDrawElements = itor->second;
		if (pDrawElements)
		{
			pDrawElements->initOpenglFunc(_pQOpenGLExtraFunctions);
		}
		itor++;
	}

	auto itor2 = m_elementvaosTracking.begin();
	while (itor2 != m_elementvaosTracking.end())
	{
		DrawElements* pDrawElements = itor2->second;
		if (pDrawElements)
		{
			pDrawElements->initOpenglFunc(_pQOpenGLExtraFunctions);
		}
		itor2++;
	}
	m_sDrawTextItem->initOpenglFunc(_pQOpenGLExtraFunctions);
	auto iconitemitor = m_IconItems.begin();
	while (iconitemitor != m_IconItems.end())
	{
		IconItem* pIconItem = std::get<0>(iconitemitor->second);
		if (pIconItem)
		{
			pIconItem->initOpenglFunc(_pQOpenGLExtraFunctions);
		}
		iconitemitor++;
	}

}

void MapRender::initTextFonts()
{
	QString ttfpath = QCoreApplication::applicationDirPath() + "/res/fonts/NotoSansSC-Regular.ttf";
	m_fontNormalcode = m_CFontManager.createFontInstance(ttfpath.toStdString().c_str(), DEFAULT_FONT_SIZE, false, false, false);

	if (m_fontNormalcode == 0)
	{
		printf("createFont failed\n");
	}
	m_fontBoldcode = m_CFontManager.createFontInstance(ttfpath.toStdString().c_str(), DEFAULT_FONT_SIZE, true, false, false);

	if (m_fontBoldcode == 0)
	{
		printf("createFont failed\n");
	}
}

void  MapRender::setInitWindowSize(int w, int h)
{
	m_width = w;
    m_height = h;

    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
    {
//        projectionmercator::GeoLatLngRect targetArea(LAT_LNG(30.883642649748126, 103.71660725638884),
//                                                     LAT_LNG(30.48885549823774, 104.40800635357584));
        projectionmercator::GeoLatLngRect targetArea;
        targetArea = projectionmercator::GeoLatLngRect(LAT_LNG{23.412911311706676, 113.10331806730493},
                                                     LAT_LNG{23.327914211269192, 113.26244174918199});

        scaleTo(targetArea);
    }
    else
    {
//        targetArea = projectionmercator::GeoLatLngRect(LAT_LNG{25.6436306575074, 119.06700448708392},
//                                                     LAT_LNG{23.564538007645496, 121.103444625605});
        //    mScale = mOriginScale * 0.8;
        moveTo(mProjCenter);
    }
	//    scaleTo(projectionmercator::ProjectionEPSG3857::targetArea());
}

void MapRender::reSize(int w, int h)
{
	m_width = w;
	m_height = h;

	moveTo(mProjCenter,false);
}

void MapRender::scaleTo(const QRectF& projRect)
{
	const QRectF oldProjRect = QRectF(0, 0, m_width, m_height);
	const double scaleFactor =
		qMin(qAbs(oldProjRect.width() / projRect.width()), qAbs(oldProjRect.height() / projRect.height()));
	mScale = mOriginScale * scaleFactor;
	moveTo(projRect.center());
}

void MapRender::scaleTo(const projectionmercator::GeoLatLngRect& geoRect)
{
	const QRectF projRect = projectionmercator::ProjectionEPSG3857::geoToProj(geoRect);
	return scaleTo(projRect);
}

void MapRender::moveTo(const QPointF& projPos, bool bUpdateCenter /*= true*/)
{
	if (bUpdateCenter)
	{
		updateCenter(projPos);
	}

	double  res = getResolution();
	double  w = res * m_width;
	double  h = res * m_height;

	m_projRect.setLeft(mProjCenter.x() - w * 0.5);
	m_projRect.setRight(mProjCenter.x() + w * 0.5);
	m_projRect.setTop(mProjCenter.y() - h * 0.5);
	m_projRect.setBottom(mProjCenter.y() + h * 0.5);

	calc_piexl_meters();

	//	m_TransformProjectionMatrix = glm::ortho<float>(m_projRect.left(), m_projRect.right(), m_projRect.top(), m_projRect.bottom(), -100.0f, 100);
	m_TransformProjectionMatrix = glm::ortho<float>(0, m_width, m_height, 0, -100.0f, 100);
	redrawData();
}

void MapRender::moveTo(const LAT_LNG& geoPos)
{
    const QPointF projPos = projectionmercator::ProjectionEPSG3857::geoToProj(geoPos);
    return moveTo(projPos);
}

void MapRender::setCenter(const LAT_LNG &geoPos)
{
    const QPointF projPos = projectionmercator::ProjectionEPSG3857::geoToProj(geoPos);
    return updateCenter(projPos);
}

void MapRender::renderMap(QOpenGLContext* context, Shader* shader)
{
#ifndef USING_BIG_TEXTURE
	if (_needRedraw)
	{
		_needRedraw = false;
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		dispaly_fbo->begin();
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT); //清除屏幕和深度缓存
		glm::mat4 _mat_projection = glm::ortho<float>(m_projRect.left(), m_projRect.right(), m_projRect.bottom(), m_projRect.top(), -100.0f, 100);
		shader.use();
		shader.enableVertexAttribArray("_position");
		shader.enableVertexAttribArray("_uv");
		shader.setInt("_texture", 0);
		shader.setMat4("_MVP", _mat_projection);

		for (size_t i = 0; i < _screenNeed.size(); ++i)
		{
			renderTexture(shader, _screenNeed[i]);
		}
		shader.disableVertexAttribArray("_position");
		shader.disableVertexAttribArray("_uv");
		shader.unuse();
		dispaly_fbo->end();
		glDisable(GL_BLEND);
	}
#endif
	GLuint fb = context->defaultFramebufferObject();
	m_pQOpenGLExtraFunctions->glBindFramebuffer(GL_FRAMEBUFFER, fb);
	m_pQOpenGLExtraFunctions->glEnable(GL_BLEND);
	m_pQOpenGLExtraFunctions->glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
#ifdef USING_THREAD_CACHE
	updateToTexture();
#endif
	renderMapTextureToFBO(shader, true);
	renderFBOToWindow(shader);

	m_pQOpenGLExtraFunctions->glDisable(GL_BLEND);
	m_pQOpenGLExtraFunctions->glBindFramebuffer(GL_FRAMEBUFFER, 0);
}



void MapRender::renderElements(QOpenGLContext* context, Shader* elementshader, Shader* trielementshader, Shader* mapshader, GLuint  _ubouniform, GLuint  _triubouniform)
{
	renderFBOToWindow(mapshader);

	dispaly_fbo->begin();
	m_pQOpenGLExtraFunctions->glEnable(GL_BLEND);
	m_pQOpenGLExtraFunctions->glBlendEquation(GL_FUNC_ADD);
	m_pQOpenGLExtraFunctions->glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	m_pQOpenGLExtraFunctions->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT); //清除屏幕和深度缓存

	renderElementsTextureToFBO(mapshader,elementshader, _ubouniform, trielementshader, _triubouniform);
	renderIconToFBO(mapshader);
	m_pQOpenGLExtraFunctions->glDisable(GL_BLEND);
	dispaly_fbo->end();
}


void MapRender::renderFBOToWindow(Shader* mapshader)
{
	float vertex[] = { 0 ,   0 ,
					  (float)m_width ,     0 ,
					  0 ,  (float)m_height ,
					  (float)m_width ,     (float)m_height };

#ifdef USING_BIG_TEXTURE
	float uv[] = { 0,0,
				  1,0,
				  0,1,
				  1,1 };
#else
	float uv[] = { 0,1,
				  1,1,
				  0,0,
				  1,0 };
#endif
	glm::mat4 screenProj = glm::ortho<float>(0, m_width, m_height, 0, -100.0f, 100);
	mapshader->use();

	mapshader->enableVertexAttribArray("_position");
	mapshader->enableVertexAttribArray("_uv");
	mapshader->setInt("_texture", 0);

	mapshader->setMat4("_MVP", screenProj);
	m_pQOpenGLExtraFunctions->glBindTexture(GL_TEXTURE_2D, dispaly_fbo->getTextureid());
	mapshader->setVertexAttribPointer("_position", vertex);
	mapshader->setVertexAttribPointer("_uv", uv);
	m_pQOpenGLExtraFunctions->glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

	mapshader->disableVertexAttribArray("_position");
	mapshader->disableVertexAttribArray("_uv");
	mapshader->unuse();
}

void MapRender::renderPickFBOToWindow(Shader* mapshader)
{
	float vertex[] = { 0 ,   0 ,
					  (float)m_width ,     0 ,
					  0 ,  (float)m_height ,
					  (float)m_width ,     (float)m_height };

#ifdef USING_BIG_TEXTURE
	float uv[] = { 0,0,
				  1,0,
				  0,1,
				  1,1 };
#else
	float uv[] = { 0,1,
				  1,1,
				  0,0,
				  1,0 };
#endif
	glm::mat4 screenProj = glm::ortho<float>(0, m_width, m_height, 0, -100.0f, 100);
	mapshader->use();

	mapshader->enableVertexAttribArray("_position");
	mapshader->enableVertexAttribArray("_uv");
	mapshader->setInt("_texture", 0);

	mapshader->setMat4("_MVP", screenProj);
	m_pQOpenGLExtraFunctions->glBindTexture(GL_TEXTURE_2D, pick_fbo->getTextureid());
	mapshader->setVertexAttribPointer("_position", vertex);
	mapshader->setVertexAttribPointer("_uv", uv);
	m_pQOpenGLExtraFunctions->glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

	mapshader->disableVertexAttribArray("_position");
	mapshader->disableVertexAttribArray("_uv");
	mapshader->unuse();
}

void MapRender::updateToTexture()
{
    stdutils::OriMutexLocker lk(m_taskMutex);

	for (size_t i = 0; i < _screenNeed.size(); ++i)
	{
		if (_screenNeed[i].status != TileKey::STATUS_NEED_UPDATE &&
			_screenNeed[i].status != TileKey::STATUS_DOWNLOADING_PREPARE_NEED_UPDATE)
		{
			continue;
		}
		FIBITMAP* pxBox = _screenNeed[i].image;
		if (pxBox == 0)
		{
			_screenNeed[i].status = TileKey::STATUS_OK;
			continue;
		}

		BYTE* pixels = (BYTE*)FreeImage_GetBits(pxBox);

		aabb2di aabbWindow;
		aabbWindow.setExtents(0, 0, m_width, m_height);

		aabb2di aabbImage;
		QPoint    pos = worldToScreen(_screenNeed[i].start);
		aabbImage.setExtents(pos.x(), pos.y(), pos.x() + 256, pos.y() + 256);

		aabb2di tmp = aabbWindow.intersection(aabbImage);
		QPoint    sz(tmp.getSize().x, tmp.getSize().y);

		BYTE* img = subImage(tmp._minimum.x - pos.x(), tmp._minimum.y - pos.y(), sz.x(), sz.y(), pixels);
		m_pQOpenGLExtraFunctions->glBindTexture(GL_TEXTURE_2D, map_textureId);
		m_pQOpenGLExtraFunctions->glTexSubImage2D(GL_TEXTURE_2D, 0, tmp._minimum.x, tmp._minimum.y, sz.x(), sz.y(), GL_RGBA, GL_UNSIGNED_BYTE, img);

		if (img != pixels)
		{
			delete[]img;
		}
		if (_screenNeed[i].status == TileKey::STATUS_DOWNLOADING_PREPARE_NEED_UPDATE)
		{
			_screenNeed[i].status = TileKey::STATUS_DOWNLOADING_PREPARE_NEED_UPDATE_OK;
		}
		else
		{
			_screenNeed[i].status = TileKey::STATUS_OK;
		}
	}
}

void MapRender::renderTexture(Shader* shader, TileKey& key)
{
	float vertex[] = { (float)key.start.x ,   (float)key.start.y ,
					  (float)key.end.x ,     (float)key.start.y ,
					  (float)key.start.x ,   (float)key.end.y ,
					  (float)key.end.x ,     (float)key.end.y };

	float uv[] = { 0,0,
				  1,0,
				  0,1,
				  1,1 };

	m_pQOpenGLExtraFunctions->glBindTexture(GL_TEXTURE_2D, key.textureId);
	shader->setVertexAttribPointer("_position", vertex);
    shader->setVertexAttribPointer("_uv", uv);
    m_pQOpenGLExtraFunctions->glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

void MapRender::renderMatrix(Shader *newLineelementshader,Shader *newTrielementshader,GLuint _ubouniform, GLuint _triubouniform)
{
    for (auto drawType : m_draworder)
    {
        Shader* pshader = nullptr;
        GLuint tmp_ubouniform;
        switch (drawType)
        {
        case DrawItem::ENUM_TYPE_LINES_MULTI:
        case DrawItem::ENUM_TYPE_LINES_STIPPLE_MULTI:
        case DrawItem::ENUM_TYPE_LINES_STRIP_MULTI:
        case DrawItem::ENUM_TYPE_LINES_LOOP_MULTI:
        {
            pshader = newLineelementshader;
            tmp_ubouniform = _ubouniform;
        }
        break;
        case DrawItem::ENUM_TYPE_POINTS_MULTI:
        case DrawItem::ENUM_TYPE_TRIGAGLES_MULTI:
        case DrawItem::ENUM_TYPE_TRIANGLE_STRIP_MULTI:
        case DrawItem::ENUM_TYPE_QUADS_MULTI:
        case DrawItem::ENUM_TYPE_POLYGON_MULTI:
        {
            pshader = newTrielementshader;
            tmp_ubouniform = _triubouniform;
        }break;
        case DrawItem::ENUM_TYPE_RADAR:
        {
            pshader = newLineelementshader;
            tmp_ubouniform = _ubouniform;
        }break;

        }
        if (pshader && tmp_ubouniform != 0)
        {
            auto itor = m_elementvaos.find(drawType);
            if (itor != m_elementvaos.end())
            {
                itor->second->redrawMatrix(pshader, tmp_ubouniform, m_TransformProjectionMatrix, m_TransformViewMatrix, m_TransformModelMatrix);
                itor->second->updateProjRect(pshader,m_projRect, m_width, m_height);
//                itor->second->redrawData(true);
            }

            auto itor2 = m_elementvaosTracking.find(drawType);
            if (itor2 != m_elementvaosTracking.end())
            {
                itor2->second->redrawMatrix(pshader, tmp_ubouniform, m_TransformProjectionMatrix, m_TransformViewMatrix, m_TransformModelMatrix);
                itor2->second->updateProjRect(pshader,m_projRect, m_width, m_height);
//                itor2->second->redrawData(true);
            }
        }
    }
}

std::string MapRender::getImagePath(int zoom, int x, int y)
{
	int     tmpX = x;
	int     tmpY = y;
#if 1
	int  nTile = 1 << zoom;
	{
		if (x < 0)
		{
			tmpX = (x % nTile + nTile) % nTile;
		}
		else
		{
			tmpX %= nTile;
		}
		if (y < 0)
		{
			tmpY = (y % nTile + nTile) % nTile;
		}
		else
		{
			tmpY %= nTile;
		}
	}
#endif
	   
	GeoTilePos tile;
	tile.mZoom = zoom;
	tile.mPos.x = tmpX;
	tile.mPos.y = tmpY;
    QString imagePath = FunctionAssistant::getMapUrl(tile, SettingsConfig::getInstance().lavic_desktop_cfg().m_map_local_url);
	return imagePath.toStdString();
}

void MapRender::requestTiles()
{
    if (!SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
	{
		return;
	}

	if (!_isInit)
	{
		return;
	}
	if (m_projRect.left() == m_projRect.right() || m_projRect.top() == m_projRect.bottom())
	{
		return;
	}

	_needRedraw = true;

#ifdef USING_THREAD_CACHE

    if (!SettingsConfig::getInstance().lavic_desktop_cfg().m_map_using_local)
	{
        if(m_task_processor)
        {
            m_task_processor->clearEvents();
        }
        if (m_pHttpClient && m_pHttpClient->cancelQNetworkSyncTile(this))
		{
		}
	}
	else
	{
        if(m_task_processor)
        {
            m_task_processor->clearEvents();
        }
	}



	{
		stdutils::OriMutexLocker lk(m_taskMutex);

		releaseTask();

		_screenNeed.clear();
	}


	int     zoom = getZoom();

	Title    key1 = FunctionAssistant::getKeyByMeter(zoom, m_projRect.left(), m_projRect.top());
	Title    key2 = FunctionAssistant::getKeyByMeter(zoom, m_projRect.right(), m_projRect.bottom());

	int     startX = key1.x < key2.x ? key1.x : key2.x;
	int     endX = key1.x > key2.x ? key1.x : key2.x;

	int     startY = key1.y < key2.y ? key1.y : key2.y;
	int     endY = key1.y > key2.y ? key1.y : key2.y;

	for (int x = startX; x <= endX; ++x)
	{
		for (int y = startY; y <= endY; ++y)
		{
			TileKey key;
			key.key = GeoTilePos(zoom, Title{x,y});
			key.image = nullptr;
			key.status = TileKey::STATUS_DOWNLOADING;
			key.start = FunctionAssistant::tileToWorld(Title{ x,y }, zoom);
			key.end = FunctionAssistant::tileToWorld(Title{ x + 1,y + 1 }, zoom);
			TileKey::E_STATUS status;
			FIBITMAP* img = getFromCache(key.key, status);
			if (img)
			{
                if (!SettingsConfig::getInstance().lavic_desktop_cfg().m_map_using_local)
				{
					switch (status)
					{
					case TileKey::STATUS_OK:
						key.status = TileKey::STATUS_NEED_UPDATE;
						break;
					case TileKey::STATUS_DOWNLOADING:
					case TileKey::STATUS_DOWNLOADING_PREPARE_NEED_UPDATE:
					case TileKey::STATUS_DOWNLOADING_PREPARE_NEED_UPDATE_OK:
					case TileKey::STATUS_NEED_UPDATE:
						key.status = status;
						break;
					default:
						break;
					}
				}
				else
				{
					switch (status)
					{
					case TileKey::STATUS_OK:
						key.status = TileKey::STATUS_NEED_UPDATE;
						break;
					case TileKey::STATUS_DOWNLOADING:
					case TileKey::STATUS_NEED_UPDATE:
						key.status = status;
						break;
					default:
						break;
					}
				}
				key.image = img;
				{
					stdutils::OriMutexLocker lk(m_taskMutex);
					_screenNeed.push_back(key);
				}
                //if (!SettingsConfig::getInstance().lavic_desktop_cfg().m_map_using_local)
				//{
				//}
			}
			else
			{
				Task* task = new Task;
				task->key = GeoTilePos(zoom, Title{ x,y });
				task->image = 0;
				{
					stdutils::OriMutexLocker lk(m_taskMutex);
					_screenNeed.push_back(key);
				}

                if (!SettingsConfig::getInstance().lavic_desktop_cfg().m_map_using_local)
                {
                    stdutils::OriMutexLocker lk(m_taskMutex);
                    if(m_pHttpClient)
                    {
                        m_pHttpClient->requestQNetworkSyncTile(this, task->key);
                    }
                    append_task_to_deal(std::move(task));
				}
				else
                {
                    stdutils::OriMutexLocker lk(m_taskMutex);
                    append_task_to_deal(std::move(task));
				}
			}
		}
	}
	releaseInvalidKey();

#else

#ifdef USING_BIG_TEXTURE

	for (size_t i = 0; i < _screenNeed.size(); ++i)
	{
		glDeleteTextures(1, &_screenNeed[i].textureId);
	}
	_screenNeed.clear();
	int     zoom = getZoom();

	Title    key1 = FunctionAssistant::getKeyByMeter(zoom, m_projRect.left(), m_projRect.top());
	Title    key2 = FunctionAssistant::getKeyByMeter(zoom, m_projRect.right(), m_projRect.bottom());

	int     startX = key1.x < key2.x ? key1.x : key2.x;
	int     endX = key1.x > key2.x ? key1.x : key2.x;

	int     startY = key1.y < key2.y ? key1.y : key2.y;
	int     endY = key1.y > key2.y ? key1.y : key2.y;
	int  nTile = 1 << zoom;
	for (int x = startX; x <= endX; ++x)
	{
		for (int y = startY; y <= endY; ++y)
		{
			TileKey key;
			key.key = GeoTilePos{ zoom, Title{x,y} };
			key.start = FunctionAssistant::tileToWorld(Title{ x,y }, zoom);
			key.end = FunctionAssistant::tileToWorld(Title{ x + 1,y + 1 }, zoom);
			createTextureFromImage(getImagePath(zoom, x, y).c_str(), key);
		}
	}
#else
	int     zoom = getZoom();
	_screenNeed.clear();
	Title    key1 = FunctionAssistant::getKeyByMeter(zoom, m_projRect.left(), m_projRect.top());
	Title    key2 = FunctionAssistant::getKeyByMeter(zoom, m_projRect.right(), m_projRect.bottom());

	int     startX = key1.x < key2.x ? key1.x : key2.x;
	int     endX = key1.x > key2.x ? key1.x : key2.x;

	int     startY = key1.y < key2.y ? key1.y : key2.y;
	int     endY = key1.y > key2.y ? key1.y : key2.y;

	for (int x = startX; x <= endX; ++x)
	{
		for (int y = startY; y <= endY; ++y)
		{
			TileKey key;
			GeoTilePos keytitlepos = GeoTilePos{ zoom, Title{x,y} };
			if (getKeyFromCache(keytitlepos, key))
			{
				_screenNeed.push_back(key);
			}
			else
			{
				key.key = keytitlepos;
				key.start = FunctionAssistant::tileToWorld(Title{ x,y }, zoom);
				key.end = FunctionAssistant::tileToWorld(Title{ x + 1,y + 1 }, zoom);
				key.textureId = m_pFunctionAssistant->createTextureFromImage(getImagePath(zoom, x, y).c_str());
				if (key.textureId != 0)
				{
					_screenNeed.push_back(key);
					_caches.push_back(key);
				}
			}
		}
	}
	releaseInvalidKey();
#endif
#endif

}

void MapRender::releaseInvalidKey()
{
	for (ArrayKey::iterator itr = _caches.begin(); itr != _caches.end(); )
	{
		bool    bDelete = true;
		for (size_t j = 0; j < _screenNeed.size(); ++j)
		{
			if ((*itr).key == _screenNeed[j].key)
			{
				bDelete = false;
				break;
			}
		}

		if (bDelete)
		{
			TileKey t = *itr;
#ifdef  USING_BUFFER_CACHE
			if (t.image)
			{
				FreeImage_Unload(t.image);
			}
#else
			if (t.textureId)
			{
				glDeleteTextures(1, &t.textureId);
			}
#endif
			itr = _caches.erase(itr);
		}
		else
		{
			++itr;
		}
	}

}
bool MapRender::getKeyFromCache(GeoTilePos key, TileKey& res)
{
	for (size_t i = 0; i < _caches.size(); ++i)
	{
		if (_caches[i].key == key)
		{
			res = _caches[i];
			return  true;
		}
	}
	return  false;
}

bool MapRender::qFuzzyCompare(double p1, double p2)
{
	return (qAbs(p1 - p2) * 1000000000000. <= qMin(qAbs(p1), qAbs(p2)));
}

int MapRender::scaleToZoom(double scale) const
{
	const double scaleChange = 1 / scale;
	const int newZoom = qRound((17.0 - qLn(scaleChange) * M_LOG2E));
	return newZoom;
}
double MapRender::zoomToScale(int zoom) const
{
	return std::pow(2.0, zoom - 17.0);
}

void MapRender::updateCenter(const QPointF& projPos)
{
//	mProjCenter = projPos;
	double xoffset = -13847.837621197;
	double yoffset = 5284.1682733015;

	double x = projPos.x() + xoffset;
	if (projPos.x() < 0)
	{
		x = projPos.x() - xoffset;
	}
	double y = projPos.y() + yoffset;
	if (projPos.y() > 0)
	{
		y = projPos.y() - yoffset;
	}
	mProjCenter = QPointF(x, y);
}

Mercator MapRender::screenToWorld(QPoint pos)
{
	double  res = getResolution();
	double  x = m_projRect.left() + res * pos.x();
	double  y = m_projRect.top() + res * pos.y();
	return  Mercator{ x, y };
}

LAT_LNG MapRender::screenToLatLng(QPointF pos)
{
	double  res = getResolution();
	double  x = m_projRect.left() + res * pos.x();
	double  y = m_projRect.top() + res * pos.y();

	auto mer = Mercator{ x, y };
	auto latlng = FunctionAssistant::webMercator2LatLng(mer);
	if (m_bTransfer)
	{
		auto corretgeo = projectionmercator::ProjectionEPSG3857::gcj02_to_wgs84(latlng.lat, latlng.lng);
        latlng = corretgeo;
	}
	return latlng;
}

LAT_LNG MapRender::screenCenterToLatLng()
{
	QPointF pos = QPointF(m_width / 2, m_height / 2);
	return screenToLatLng(pos);
}

uint32_t MapRender::pickingPhase(int x, int y)
{
	return pick_fbo->readPixel(x, y);
}


int MapRender::getWidth()
{
	return m_width;
}

int MapRender::getHeight()
{
	return m_height;
}

QRectF MapRender::getProjRect()
{
	return m_projRect;
}


void MapRender::moveDrag(QPoint curpt, QPoint lastpt)
{
	move(curpt, lastpt);
}

void MapRender::resetOffset()
{
	_offsetX = 0;
	_offsetY = 0;
}


void MapRender::move(QPoint curpt, QPoint lastpt)
{
	int xOffset = curpt.x() - lastpt.x();
	int yOffset = curpt.y() - lastpt.y();
	double  res = getResolution();

	m_projRect.setLeft(m_projRect.left() - xOffset * res);
	m_projRect.setRight(m_projRect.right() - xOffset * res);
	m_projRect.setTop(m_projRect.top() - yOffset * res);
	m_projRect.setBottom(m_projRect.bottom() - yOffset * res);	

	calc_piexl_meters();

	//	m_TransformProjectionMatrix = glm::ortho<float>(m_projRect.left(), m_projRect.right(), m_projRect.top(), m_projRect.bottom(), -100.0f, 100);
	m_TransformProjectionMatrix = glm::ortho<float>(0, m_width, m_height, 0, -100.0f, 100);

	updateCenter(m_projRect.center());

	//std::cout << "scale:"<<mScale << " topleft:(" << topleftlatlng.latitude() << "," << topleftlatlng.longitude() << "), bottomright:(" << bottomrightlatlng.latitude() << "," << bottomrightlatlng.longitude() << ")" << std::endl;

	redrawData();
}

bool MapRender::dealZoomByScale()
{
	int originZoom = scaleToZoom(mScale);
	int newZoom = qMin(mCurZoomMax, qMax(mCurZoomMin, originZoom));
	if (newZoom != originZoom) {
		return false;
	}
	bool zoomChanged = (mCurZoom != newZoom);
	setZoom(newZoom, false);
	return zoomChanged;
}


void MapRender::dealScale(bool bSacleFlag)
{
	double newScaletmp = mScale;
	if (bSacleFlag)
	{
		newScaletmp *= wheelExponentDown;
	}
	else
	{
		newScaletmp /= wheelExponentUp;
	}
	const double oldScale = mScale;
	const double newScale = qMax(mMinScale, qMin(mMaxScale, newScaletmp));
	if (qFuzzyCompare(oldScale, newScale)) {
		return;
	}
	mScale = newScale;
}

bool MapRender::dealZoom()
{
	int originZoom = scaleToZoom(mScale);
	int newZoom = qMin(mCurZoomMax, qMax(mCurZoomMin, originZoom));
	if (newZoom != originZoom) {
		return false;
	}
	const bool zoomChanged = (mCurZoom != newZoom);
	mCurZoom = newZoom;

	return zoomChanged;
}


double MapRender::getScale()
{
	return mScale;
}

void MapRender::updateTranfer()
{
	m_bTransfer = mCurZoom > 14 ? true : false;
}

void  MapRender::zoom(bool flag)
{
	dealScale(flag);
	if (dealZoom())
	{
		updateTranfer();
		moveTo(mProjCenter,false);
		dealElementsScale();
		requestTiles();
	}
}

void MapRender::calc_piexl_meters()
{
	auto topleftlatlng = projectionmercator::ProjectionEPSG3857::projToGeo(m_projRect.topLeft());
	auto toprightlatlng = projectionmercator::ProjectionEPSG3857::projToGeo(QPointF(m_projRect.right(), m_projRect.top()));
	auto bottomleftlatlng = projectionmercator::ProjectionEPSG3857::projToGeo(QPointF(m_projRect.left(), m_projRect.bottom()));
	auto bottomrightlatlng = projectionmercator::ProjectionEPSG3857::projToGeo(m_projRect.bottomRight());

    LAT_LNG m_topleftlatlng = topleftlatlng;
    LAT_LNG m_toprightlatlng = toprightlatlng;
    LAT_LNG m_bottomleftlatlng = bottomleftlatlng;
    LAT_LNG m_bottomrightlatlng = bottomrightlatlng;

	LAT_LNG _topleftlatlng = m_topleftlatlng;
	LAT_LNG _toprightlatlng = m_toprightlatlng;
	LAT_LNG _bottomleftlatlng = m_bottomleftlatlng;
	if (this->bTransfer())
	{
		auto _topleftlatlngtmp = projectionmercator::ProjectionEPSG3857::wgs84_to_gcj02(_topleftlatlng.lat, _topleftlatlng.lng);
        _topleftlatlng = LAT_LNG{ _topleftlatlngtmp.lat,_topleftlatlngtmp.lng };

		auto _toprightlatlngtmp = projectionmercator::ProjectionEPSG3857::wgs84_to_gcj02(_toprightlatlng.lat, _toprightlatlng.lng);
        _toprightlatlng = LAT_LNG{ _toprightlatlngtmp.lat,_toprightlatlngtmp.lng };

		auto _bottomleftlatlngtmp = projectionmercator::ProjectionEPSG3857::wgs84_to_gcj02(_bottomleftlatlng.lat, _bottomleftlatlng.lng);
        _bottomleftlatlng = LAT_LNG{ _bottomleftlatlngtmp.lat,_bottomleftlatlngtmp.lng };
	}

	//double w_meters1 = projectionmercator::ProjectionEPSG3857::geodesicMeters(topleftlatlng, toprightlatlng);

	//double w_meters2 = FunctionAssistant::calc_dist(_topleftlatlng, _toprightlatlng);

	//double w_meters4 = projectionmercator::ProjectionEPSG3857::geodesicMeters(LAT_LNG(_topleftlatlng.lat, _topleftlatlng.lng), LAT_LNG(_toprightlatlng.lat, _toprightlatlng.lng));
	//std::cout << " w1: " << w_meters1 << " w2: " << w_meters2 << " w3: " << w_meters << " w4:" << w_meters4 << std::endl;


	double w_meters = FunctionAssistant::calc_dist(_topleftlatlng, _toprightlatlng);

	double h_meters = FunctionAssistant::calc_dist(_topleftlatlng, _bottomleftlatlng);

	w_pixel_mters = w_meters / m_width;
	h_pixel_mters = h_meters / m_height;

    //std::cout << " w: " << w_pixel_mters << " h: " << h_pixel_mters << std::endl;
}

void MapRender::setTrielementshader(Shader *newTrielementshader)
{
    m_trielementshader = newTrielementshader;
}

void MapRender::deal_task_callback(TASK_PTR &&pTask)
{
    onTaskExe(pTask);
    onTaskFinish(pTask);
}

void MapRender::deal_cancel_task_callback(TASK_PTR &&pTask)
{
    if (pTask)
    {
        if (pTask->image)
        {
            FreeImage_Unload(pTask->image);
        }
        delete  pTask;
    }}

void MapRender::setLineelementshader(Shader *newLineelementshader)
{
    m_lineelementshader = newLineelementshader;
}

void MapRender::setTriubouniform(GLuint newTriubouniform)
{
    m_triubouniform = newTriubouniform;
}

void MapRender::setUbouniform(GLuint newUbouniform)
{
    m_ubouniform = newUbouniform;
}

void MapRender::movetoScreenpos(QPoint pos, Mercator world)
{
	double  px = double(pos.x()) / double(m_width);
	double  py = double(pos.y()) / double(m_height);

	double  res = getResolution();
	double  w = res * m_width;
	double  h = res * m_height;

	m_projRect.setLeft(world.x - px * w);
	m_projRect.setRight(world.x + (1 - px) * w);
	m_projRect.setTop(world.y - py * h);
	m_projRect.setBottom(world.y + (1 - py) * h);

	calc_piexl_meters();

	//	m_TransformProjectionMatrix = glm::ortho<float>(m_projRect.left(), m_projRect.right(), m_projRect.top(), m_projRect.bottom(), -100.0f, 100);
	m_TransformProjectionMatrix = glm::ortho<float>(0, m_width, m_height, 0, -100.0f, 100);

	updateCenter(m_projRect.center());

	redrawData();
}

void MapRender::zoomByPosition(bool flag, QPoint pos)
{
	dealScale(flag);
	Mercator world = screenToWorld(pos);
	if (dealZoom())
	{
		updateTranfer();
		movetoScreenpos(pos, world);
		dealElementsScale();
		requestTiles();
	}
}
int MapRender::getZoom()
{
	return mCurZoom;
}

void MapRender::setZoom(int newzoom, bool recalcscale /*= true*/)
{
	mCurZoom = newzoom;
	if (recalcscale)
	{
		mScale = zoomToScale(mCurZoom);
	}
}

void MapRender::rtesetZoom()
{
	setZoom(INIT_ZOOM_LEVEL);
}

double MapRender::getResolution()
{
	int zoom = getZoom();
	double  res = FunctionAssistant::resolution(zoom);
	return res;
}

void MapRender::initailize(int w, int h)
{
	dispaly_fbo->createFrameBuffer(w, h);
	pick_fbo->createFrameBuffer(w, h);

	//! 如果加在,则释放
	if (0 != map_textureId)
	{
		glDeleteTextures(1, &map_textureId);
    }
	m_pQOpenGLExtraFunctions->glGenTextures(1, &map_textureId);
	m_pQOpenGLExtraFunctions->glBindTexture(GL_TEXTURE_2D, map_textureId);
	m_pQOpenGLExtraFunctions->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	m_pQOpenGLExtraFunctions->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	m_pQOpenGLExtraFunctions->glTexImage2D(
		GL_TEXTURE_2D,      //! 指定是二维图片
		0,                  //! 指定为第一级别，纹理可以做mipmap,即lod,离近的就采用级别大的，远则使用较小的纹理
		GL_RGBA,            //! 纹理的使用的存储格式
		m_width,
		m_height,
		0,                  //! 是否的边
		GL_RGBA,                //! 数据的格式，bmp中，windows,操作系统中存储的数据是bgr格式
		GL_UNSIGNED_BYTE,   //! 数据是8bit数据
		0
	);
    m_pQOpenGLExtraFunctions->glBindTexture(GL_TEXTURE_2D, 0);

	initdrawDataWinSize(w, h);
}

void MapRender::resize(int w, int h)
{
	if (_isInit)
	{
		dispaly_fbo->resize(w, h);
		pick_fbo->resize(w, h);
		m_pQOpenGLExtraFunctions->glBindTexture(GL_TEXTURE_2D, map_textureId);
		m_pQOpenGLExtraFunctions->glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0);
		m_pQOpenGLExtraFunctions->glBindTexture(GL_TEXTURE_2D, 0);
	}
}

QPoint MapRender::worldToScreen(const Mercator& world)
{
	double  w = m_projRect.width();
	double  h = m_projRect.height();
	double  xPixel = w / double(m_width);
	double  yPixel = h / double(m_height);
	return  QPoint((world.x - m_projRect.left()) / xPixel, (world.y - m_projRect.top()) / yPixel);
}

QPointF MapRender::worldToScreenF(const Mercator& world)
{
	double  w = m_projRect.width();
	double  h = m_projRect.height();
	double  xPixel = w / double(m_width);
	double  yPixel = h / double(m_height);
	return  QPointF((world.x - m_projRect.left()) / xPixel, m_height - (world.y - m_projRect.top()) / yPixel);
}

QPointF MapRender::worldToScreenFH(const Mercator& world)
{
	double  w = m_projRect.width();
	double  h = m_projRect.height();
	double  xPixel = w / double(m_width);
	double  yPixel = h / double(m_height);
	return  QPointF((world.x - m_projRect.left()) / xPixel, (world.y - m_projRect.top()) / yPixel);
}

Mercator MapRender::mercatorworldTomecatorScreen(const Mercator& world)
{
	return  Mercator{ (world.x - m_projRect.left()), (world.y - m_projRect.top()) };
}

Mercator MapRender::getScreenMercatorLeftTop()
{
	return  Mercator{ m_projRect.left(),m_projRect.top() };
}

BYTE* MapRender::subImage(int x, int y, int w, int h, BYTE* src)
{
	if (w == 256 && h == 256)
	{
		return  src;
	}
	BYTE* dst = new BYTE[w * h * 4];

	BYTE* res = dst;
	BYTE* pitch = src + 1024 * y + x * 4;
	for (int i = 0; i < h; ++i)
	{
		memcpy(dst, pitch, w * 4);
		dst += w * 4;
		pitch += 1024;
	}
	return  res;
}

FIBITMAP* MapRender::createTextureFromImage(const char* fileName, TileKey key)
{
	FREE_IMAGE_FORMAT fifmt = FreeImage_GetFileType(fileName, 0);
	if (fifmt == FIF_UNKNOWN)
	{
		return nullptr;
	}
	FIBITMAP* dib = FreeImage_Load(fifmt, fileName, 0);

	FREE_IMAGE_COLOR_TYPE type = FreeImage_GetColorType(dib);

	FIBITMAP* temp = dib;
	dib = FreeImage_ConvertTo32Bits(dib);
	FreeImage_Unload(temp);

	BYTE* pixels = (BYTE*)FreeImage_GetBits(dib);
	int     width = FreeImage_GetWidth(dib);
	int     height = FreeImage_GetHeight(dib);

	for (int i = 0; i < width * height * 4; i += 4)
	{
		BYTE temp = pixels[i];
		pixels[i] = pixels[i + 2];
		pixels[i + 2] = temp;
	}
	BYTE    row[1024];
	for (int j = 0; j < height / 2; j++)
	{
		memcpy(row, pixels + j * 1024, sizeof(row));
		memcpy(pixels + j * 1024, pixels + (height - j - 1) * 1024, sizeof(row));
		memcpy(pixels + (height - j - 1) * 1024, row, sizeof(row));
	}

	aabb2di aabbWindow;
	aabbWindow.setExtents(0, 0, m_width, m_height);

	aabb2di aabbImage;
	QPoint pos = worldToScreen(key.start);
	aabbImage.setExtents(pos.x(), pos.y(), pos.x() + 256, pos.y() + 256);

	aabb2di tmp = aabbWindow.intersection(aabbImage);
	QPoint sz(tmp.getSize().x, tmp.getSize().y);


	BYTE* img = subImage(tmp._minimum.x - pos.x(), tmp._minimum.y - pos.y(), sz.x(), sz.y(), pixels);

	glBindTexture(GL_TEXTURE_2D, map_textureId);

	glTexSubImage2D(GL_TEXTURE_2D, 0, tmp._minimum.x, tmp._minimum.y, sz.x(), sz.y(), GL_RGBA, GL_UNSIGNED_BYTE, img);

	FreeImage_Unload(dib);
	if (img != pixels)
	{
		delete[]img;
	}
	return nullptr;

}

bool MapRender::onTaskExe(TASK_PTR pTask)
{
    if (pTask)
    {
        pTask->image = getImage(pTask->key);
    }
    return  true;
}


bool MapRender::onTaskFinish(TASK_PTR pTask)
{
    if (pTask == nullptr)
    {
        return  true;
    }
    stdutils::OriMutexLocker lk(m_taskMutex);

    bool bFree = true;

    if (SettingsConfig::getInstance().lavic_desktop_cfg().m_map_using_local)
    {
        for (size_t i = 0; i < _screenNeed.size(); ++i)
        {
            if (_screenNeed[i].key == pTask->key
                && _screenNeed[i].status == TileKey::STATUS_DOWNLOADING)
            {
                _screenNeed[i].image = pTask->image;
                _screenNeed[i].status = TileKey::STATUS_NEED_UPDATE;
                bFree = false;
                break;
            }
        }
    }
    else
    {
        for (size_t i = 0; i < _screenNeed.size(); ++i)
        {
            if (_screenNeed[i].key == pTask->key
                && _screenNeed[i].status == TileKey::STATUS_DOWNLOADING)
            {
                if (_screenNeed[i].image &&
                    _screenNeed[i].image != pTask->image)
                {
                    FreeImage_Unload(_screenNeed[i].image);
                }
                _screenNeed[i].image = pTask->image;
                _screenNeed[i].status = TileKey::STATUS_DOWNLOADING_PREPARE_NEED_UPDATE;
                bFree = false;
                break;
            }
        }
    }

    if (bFree && pTask->image)
    {
        FreeImage_Unload(pTask->image);
    }
    delete  pTask;

    return  true;
}


void MapRender::dealTileCallback(const GeoTilePos& srckey, const QByteArray& imgarray)
{
	auto convertQImageToFreeImage = [](const QImage& image)->FIBITMAP* {
		int width = image.width();
		int height = image.height();

		// 获取图像的字节序和颜色格式
		QImage convertedImage = image.convertToFormat(QImage::Format_RGBA8888);
		const uchar* imageData = convertedImage.constBits();
		int bytesPerLine = convertedImage.bytesPerLine();

		// 创建FreeImage位图
		FIBITMAP* bitmap = FreeImage_Allocate(width, height, 32);
		if (!bitmap) {
			return nullptr;
		}

		// 将QImage数据复制到FreeImage位图中
		for (int y = 0; y < height; ++y) {
			BYTE* bits = FreeImage_GetScanLine(bitmap, y);
			memcpy(bits, imageData + y * bytesPerLine, bytesPerLine);
		}

		return bitmap;
	};

	FIBITMAP* tileimage = nullptr;
	if (!imgarray.isEmpty())
	{
#if 1
		QImage image;
		image.loadFromData(imgarray);

		tileimage = convertQImageToFreeImage(image);
#else


		FIMEMORY* hmem = FreeImage_OpenMemory((BYTE*)buffer.data(), buffer.size());
		FREE_IMAGE_FORMAT fif = FreeImage_GetFileTypeFromMemory(hmem, buffer.size());

		if (fif == FIF_UNKNOWN) {
			// 未知的文件格式，加载失败
		}

		tileimage = FreeImage_LoadFromMemory(fif, hmem);
		if (tileimage == NULL) {
			// 图像加载失败
		}

		FreeImage_CloseMemory(hmem);

#endif
		        //QString name = QString("E:/SaveMapTiles/iitile_%1_%2_%3.png").arg(srckey.mZoom).arg(srckey.mPos.x).arg(srckey.mPos.y);
		        //FreeImage_SaveU(FIF_PNG, tileimage, name.toStdWString().c_str(), 0);
	}
	bool bFree = true;
	for (size_t i = 0; i < _screenNeed.size(); ++i)
	{
		if (_screenNeed[i].key == srckey
			&& (_screenNeed[i].status == TileKey::STATUS_DOWNLOADING || 
				_screenNeed[i].status == TileKey::STATUS_DOWNLOADING_PREPARE_NEED_UPDATE ||
				_screenNeed[i].status == TileKey::STATUS_DOWNLOADING_PREPARE_NEED_UPDATE_OK))
		{
			if (_screenNeed[i].image &&
				_screenNeed[i].image != tileimage)
			{
				FreeImage_Unload(_screenNeed[i].image);
				_screenNeed[i].image = nullptr;
			}
			_screenNeed[i].image = tileimage;
			_screenNeed[i].status = TileKey::STATUS_NEED_UPDATE;
			bFree = false;
			break;
		}
	}

	if (bFree && tileimage)
	{
		FreeImage_Unload(tileimage);
	}
}

void MapRender::setShowProperty(DrawElements::E_ELEMENT_TYPES _show_ele_type, bool bShow)
{
	if (bShow)
	{
		m_show_ele_type |= _show_ele_type;
	}
	else
	{
		m_show_ele_type &= ~static_cast<int32_t>(_show_ele_type);
	}
}

FIBITMAP* MapRender::createImage(const char* fileName)
{
	std::string pName = fileName;
    //if (!SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
	//{
	//	QString napath = QCoreApplication::applicationDirPath() + "/res/img/transparent.png";
	//    pName = napath.toStdString();
	//    FREE_IMAGE_FORMAT fifmt = FreeImage_GetFileType(pName.c_str(), 0);
	//}
	//else
	//{
		QString napath;
		FREE_IMAGE_FORMAT fifmt = FreeImage_GetFileType(fileName, 0);
		if (fifmt == FIF_UNKNOWN)
		{
			napath = QCoreApplication::applicationDirPath() + "/res/img/na.png";
			pName = napath.toStdString();
			fifmt = FreeImage_GetFileType(pName.c_str(), 0);
		}
		if (fifmt == FIF_UNKNOWN)
		{
			return  0;
		}
//	}
	FIBITMAP* dib = FreeImage_Load(fifmt, pName.c_str(), 0);

	FREE_IMAGE_COLOR_TYPE type = FreeImage_GetColorType(dib);

	FIBITMAP* temp = dib;
	dib = FreeImage_ConvertTo32Bits(dib);
	//    FreeImage_ConvertFromRawBits()
	FreeImage_Unload(temp);

	BYTE* pixels = (BYTE*)FreeImage_GetBits(dib);
	int     width = FreeImage_GetWidth(dib);
	int     height = FreeImage_GetHeight(dib);

	for (int i = 0; i < width * height * 4; i += 4)
	{
		BYTE temp = pixels[i];
		pixels[i] = pixels[i + 2];
		pixels[i + 2] = temp;
	}
	BYTE    row[1024];
	for (int j = 0; j < height / 2; j++)
	{
		memcpy(row, pixels + j * 1024, sizeof(row));
		memcpy(pixels + j * 1024, pixels + (height - j - 1) * 1024, sizeof(row));
		memcpy(pixels + (height - j - 1) * 1024, row, sizeof(row));
	}
	return  dib;
}

FIBITMAP* MapRender::createImageWeb(const GeoTilePos& key)
{
	FIBITMAP* dst = nullptr;
	std::vector<char> buffer;
//    if (m_pHttpClient && m_pHttpClient->requestAsyncTile(key, buffer))
    //if (m_pHttpClient && m_pHttpClient->requestQNetworkSyncTile(this,key))
	{
		if (!buffer.empty())
		{
			auto convertQImageToFreeImage = [](const QImage& image)->FIBITMAP* {
				int width = image.width();
				int height = image.height();

				// 获取图像的字节序和颜色格式
				QImage convertedImage = image.convertToFormat(QImage::Format_RGBA8888);
				const uchar* imageData = convertedImage.constBits();
				int bytesPerLine = convertedImage.bytesPerLine();

				// 创建FreeImage位图
				FIBITMAP* bitmap = FreeImage_Allocate(width, height, 32);
				if (!bitmap) {
					return nullptr;
				}

				// 将QImage数据复制到FreeImage位图中
				for (int y = 0; y < height; ++y) {
					BYTE* bits = FreeImage_GetScanLine(bitmap, y);
					memcpy(bits, imageData + y * bytesPerLine, bytesPerLine);
				}

				return bitmap;
			};
#if 1
			QImage image;

			image.loadFromData((const uchar*)buffer.data(), buffer.size());

			dst = convertQImageToFreeImage(image);
			//QImage image;

			//int width = image.width();
			//int height = image.height();
			//int scan_width = width * 4;
			//int depth = image.depth();
			//int bpp = image.bitPlaneCount();

			//BYTE* pixels = (BYTE*)image.bits();
			//std::vector<char> flippedPixels(width * height * 4);
			//memcpy(flippedPixels.data(), pixels, width * height * 4);

			//for (int i = 0; i < width * height * 4; i += 4)
			//{
			//	BYTE temp = flippedPixels[i];
			//	flippedPixels[i] = flippedPixels[i + 2];
			//	flippedPixels[i + 2] = temp;
			//}

			//dst = FreeImage_ConvertFromRawBits((BYTE*)flippedPixels.data(), width, height, scan_width,
			//	depth, FI_RGBA_RED_MASK, FI_RGBA_GREEN_MASK, FI_RGBA_BLUE_MASK, FALSE);
#else


			FIMEMORY* hmem = FreeImage_OpenMemory((BYTE*)buffer.data(), buffer.size());
			FREE_IMAGE_FORMAT fif = FreeImage_GetFileTypeFromMemory(hmem, buffer.size());

			if (fif == FIF_UNKNOWN) {
				// 未知的文件格式，加载失败
			}

			dst = FreeImage_LoadFromMemory(fif, hmem);
			if (dst == NULL) {
				// 图像加载失败
			}

			FreeImage_CloseMemory(hmem);

#endif
			//        QString name = QString("E:/SaveMapTiles/tile_%1_%2_%3.png").arg(key.mZoom).arg(key.mPos.x).arg(key.mPos.y);
			//        FreeImage_SaveU(FIF_PNG, dst, name.toStdWString().c_str(), 0);
			//        FreeImage_Unload(dst);
		}
	}
	if (buffer.size() <= 0)
    {
#ifdef USING_NA
        QString napath = QCoreApplication::applicationDirPath() + "/res/img/na.png";
        dst = createImage(napath.toStdString().c_str());
#endif
	}
	return dst;
}

FIBITMAP* MapRender::getImage(const GeoTilePos& key)
{
	FIBITMAP* image = nullptr;
    if (SettingsConfig::getInstance().lavic_desktop_cfg().m_map_using_local)
	{
		image = createImage(getImagePath(key.mZoom, key.mPos.x, key.mPos.y).c_str());
	}
	else
	{
		image = createImageWeb(key);
	}
	return image;
}

FIBITMAP* MapRender::getFromCache(GeoTilePos key, TileKey::E_STATUS &status)
{
	for (ArrayKey::iterator itr = _caches.begin(); itr != _caches.end(); ++itr)
	{
		if ((*itr).key == key)
		{
			FIBITMAP* image = (*itr).image;
			status = (*itr).status;
			_caches.erase(itr);
			return      image;
		}
	}
	return  0;
}

void MapRender::releaseTask()
{
	for (size_t i = 0; i < _screenNeed.size(); ++i)
	{
		_caches.push_back(_screenNeed[i]);
	}
	_screenNeed.clear();
}


void MapRender::render(QOpenGLContext* context, Shader* elementshader, Shader* trielementshader, Shader* mapshader, Shader* textshader, GLuint  _ubouniform, GLuint  _triubouniform)
{
	glm::mat4 _mat_projection = glm::ortho<float>(m_projRect.left(), m_projRect.right(), m_projRect.top(), m_projRect.bottom(), -100.0f, 100);
	glm::mat4 dst = _mat_projection * m_TransformViewMatrix * m_TransformModelMatrix;
	textshader->use();
	m_pQOpenGLExtraFunctions->glUniformMatrix4fv(m_pQOpenGLExtraFunctions->glGetUniformLocation(textshader->program(), "projection"), 1, GL_FALSE, glm::value_ptr(dst));
	textshader->unuse();

    if (SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
	{
		updateToTexture();
	}

	m_pQOpenGLExtraFunctions->glEnable(GL_BLEND);
	m_pQOpenGLExtraFunctions->glBlendEquation(GL_FUNC_ADD);
	m_pQOpenGLExtraFunctions->glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	//	glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ZERO);

	dispaly_fbo->begin();
	m_pQOpenGLExtraFunctions->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT /*| GL_STENCIL_BUFFER_BIT*/); //清除屏幕和深度缓存
    if (SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
	{
		renderMapTextureToFBO(mapshader, false);
	}

	renderElementsTextureToFBO(mapshader, elementshader, _ubouniform, trielementshader, _triubouniform);

	renderIconToFBO(mapshader);

	renderText(textshader);

	dispaly_fbo->end();
	m_pQOpenGLExtraFunctions->glDisable(GL_BLEND);

	renderFBOToWindow(mapshader);
}

void MapRender::updateFrame(QOpenGLContext* context, Shader* mapshader)
{
	auto f = context->functions();
	float vertex[] = { 0 ,   0 ,
					  (float)m_width ,     0 ,
					  0 ,  (float)m_height ,
					  (float)m_width ,     (float)m_height };

#ifdef USING_BIG_TEXTURE
	float uv[] = { 0,0,
				  1,0,
				  0,1,
				  1,1 };
#else
	float uv[] = { 0,1,
				  1,1,
				  0,0,
				  1,0 };
#endif
	glm::mat4 screenProj = glm::ortho<float>(0, m_width, m_height, 0, -100.0f, 100);
	mapshader->use();

	mapshader->enableVertexAttribArray("_position");
	mapshader->enableVertexAttribArray("_uv");
	mapshader->setInt("_texture", 0);

	mapshader->setMat4("_MVP", screenProj);
	f->glBindTexture(GL_TEXTURE_2D, dispaly_fbo->getTextureid());
	mapshader->setVertexAttribPointer("_position", vertex);
	mapshader->setVertexAttribPointer("_uv", uv);
	f->glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

	mapshader->disableVertexAttribArray("_position");
	mapshader->disableVertexAttribArray("_uv");
	mapshader->unuse();
	//    renderFBOToWindow(mapshader);
}

void MapRender::renderPick(QOpenGLContext* context, Shader* elementshader, Shader* trielementshader, Shader* mapshader, Shader* textshader, GLuint _ubouniform, GLuint _triubouniform, bool bUsinginnerfbo)
{
	glm::mat4 _mat_projection = glm::ortho<float>(m_projRect.left(), m_projRect.right(), m_projRect.top(), m_projRect.bottom(), -100.0f, 100);
	glm::mat4 dst = _mat_projection * m_TransformViewMatrix * m_TransformModelMatrix;
	textshader->use();
	m_pQOpenGLExtraFunctions->glUniformMatrix4fv(m_pQOpenGLExtraFunctions->glGetUniformLocation(textshader->program(), "projection"), 1, GL_FALSE, glm::value_ptr(dst));
	textshader->unuse();

	//updateToTexture();
	if (bUsinginnerfbo)
	{
		//renderPickFBOToWindow(mapshader);
	}
	m_pQOpenGLExtraFunctions->glEnable(GL_BLEND);
	m_pQOpenGLExtraFunctions->glBlendEquation(GL_FUNC_ADD);
	m_pQOpenGLExtraFunctions->glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	//    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ZERO);

	if (bUsinginnerfbo)
	{
		pick_fbo->begin();
	}
	m_pQOpenGLExtraFunctions->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT /*| GL_STENCIL_BUFFER_BIT*/); //清除屏幕和深度缓存

	renderElementsTextureToFBO(mapshader, elementshader, _ubouniform, trielementshader, _triubouniform, true);

	renderIconToFBO(mapshader, true);

	renderText(textshader);
	if (bUsinginnerfbo)
	{
		pick_fbo->end();
	}

	m_pQOpenGLExtraFunctions->glDisable(GL_BLEND);
}

void MapRender::renderMapTextureToFBO(Shader* mapshader, bool bClear)
{
	float vertex[] = { 0 ,   0 ,
					  (float)m_width ,     0 ,
					  0 ,  (float)m_height ,
					  (float)m_width ,     (float)m_height };

	float uv2[] = { 0,1,
				   1,1,
				   0,0,
				   1,0 };

	glm::mat4 screenProj = glm::ortho<float>(0, m_width, m_height, 0, -100.0f, 100);


	if (bClear)
	{
		dispaly_fbo->begin();
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT); //清除屏幕和深度缓存
	}
	mapshader->use();
	mapshader->enableVertexAttribArray("_position");
	mapshader->enableVertexAttribArray("_uv");

	mapshader->setInt("_texture", 0);
	mapshader->setMat4("_MVP", screenProj);
	m_pQOpenGLExtraFunctions->glBindTexture(GL_TEXTURE_2D, map_textureId);
	mapshader->setVertexAttribPointer("_position", vertex);
	mapshader->setVertexAttribPointer("_uv", uv2);
	m_pQOpenGLExtraFunctions->glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

	mapshader->disableVertexAttribArray("_position");
	mapshader->disableVertexAttribArray("_uv");
	mapshader->unuse();
	if (bClear)
	{
		dispaly_fbo->end();
	}
}
#define DRAWITEM_SHADER_USE

void MapRender::renderElementsTextureToFBO(Shader* mapshader, Shader* elementshader, GLuint _ubouniform, Shader* trielementshader, GLuint  _triubounifor, bool bPickingMode)
{
	for (auto drawType : m_draworder)
	{
		Shader* pshader = nullptr;
		GLuint tmp_ubouniform;
		switch (drawType)
		{
		case DrawItem::ENUM_TYPE_LINES_MULTI:
		case DrawItem::ENUM_TYPE_LINES_STIPPLE_MULTI:
		case DrawItem::ENUM_TYPE_LINES_STRIP_MULTI:
		case DrawItem::ENUM_TYPE_LINES_LOOP_MULTI:
		{
#ifndef DRAWITEM_SHADER_USE
			elementshader->use();

			float arrowsize = LINE_WIDTH_SIZE / 1 / mScale / 200;
			if (m_eRenderMode == E_RENDER_MODE_DISPLAY)
			{
				if (arrowsize > 0.001)
				{
					arrowsize = 0.001;
				}
				if (arrowsize < 0.0005)
				{
					arrowsize = 0.0005;
				}
				arrowsize = 0.0005;
			}
			else
			{
				if (arrowsize > 0.001)
				{
					arrowsize = 0.001;
				}
				if (arrowsize < 0.0005)
				{
					arrowsize = 0.0005;
				}
				arrowsize = 0.0005 * 5;
			}

			m_pQOpenGLExtraFunctions->glUniform1f(m_pQOpenGLExtraFunctions->glGetUniformLocation(elementshader->program(), "arrowSize"), arrowsize);

			elementshader->unuse();
#endif
			pshader = elementshader;
			tmp_ubouniform = _ubouniform;
		}
		break;
		case DrawItem::ENUM_TYPE_POINTS_MULTI:
		case DrawItem::ENUM_TYPE_TRIGAGLES_MULTI:
		case DrawItem::ENUM_TYPE_TRIANGLE_STRIP_MULTI:
		case DrawItem::ENUM_TYPE_QUADS_MULTI:
		case DrawItem::ENUM_TYPE_POLYGON_MULTI:
		{
			pshader = trielementshader;
			tmp_ubouniform = _triubounifor;
		}break;
		case DrawItem::ENUM_TYPE_RADAR:
		{
			pshader = elementshader;
			tmp_ubouniform = _ubouniform;
		}break;

		}
		if (pshader && tmp_ubouniform != 0)
		{
#ifndef DRAWITEM_SHADER_USE
			pshader->use();
#endif
			auto itor = m_elementvaos.find(drawType);
			if (itor != m_elementvaos.end() && !itor->second->isEmpty())
            {
                itor->second->setShow_ele_type(m_show_ele_type);
				itor->second->renderItems(mapshader,pshader, tmp_ubouniform, m_TransformProjectionMatrix, m_TransformViewMatrix, m_TransformModelMatrix, m_show_ele_type, bPickingMode);
			}

			auto itor2 = m_elementvaosTracking.find(drawType);
			if (itor2 != m_elementvaosTracking.end() && !itor2->second->isEmpty())
            {
                itor2->second->setShow_ele_type(m_show_ele_type);
                itor2->second->renderItems(mapshader,pshader, tmp_ubouniform, m_TransformProjectionMatrix, m_TransformViewMatrix, m_TransformModelMatrix, m_show_ele_type, bPickingMode);
			}
#ifndef DRAWITEM_SHADER_USE
			//pshader->unuse();
#endif
		}
	}
}

void MapRender::redrawData()
{
    this->renderMatrix(m_lineelementshader, m_trielementshader, m_ubouniform, m_triubouniform);
    auto itor = m_elementvaos.begin();
	while (itor != m_elementvaos.end())
	{
		if (!itor->second->isEmpty())
		{
            itor->second->redrawData(true);
		}
		itor++;
	}


	auto itor2 = m_elementvaosTracking.begin();
	while (itor2 != m_elementvaosTracking.end())
	{
		if (!itor2->second->isEmpty())
		{
            itor2->second->redrawData(true);
		}
		itor2++;
	}

	auto iconitemitor = m_IconItems.begin();
	while (iconitemitor != m_IconItems.end())
	{
		IconItem* pIconItem = std::get<0>(iconitemitor->second);
		if (pIconItem)
		{
			pIconItem->redrawData();
		}
		iconitemitor++;
    }
}

void MapRender::redrawDataWinSize(int w, int h)
{
	auto itor = m_elementvaos.begin();
	while (itor != m_elementvaos.end())
	{
		if (!itor->second->isEmpty())
		{
			itor->second->redrawDataWinSize(w, h);
	}
		itor++;
	}


	auto itor2 = m_elementvaosTracking.begin();
	while (itor2 != m_elementvaosTracking.end())
	{
		if (!itor2->second->isEmpty())
		{
			itor2->second->redrawDataWinSize(w,h);
		}
		itor2++;
	}

	//auto iconitemitor = m_IconItems.begin();
	//while (iconitemitor != m_IconItems.end())
	//{
	//	IconItem* pIconItem = std::get<0>(iconitemitor->second);
	//	if (pIconItem)
	//	{
	//		pIconItem->redrawData();
	//	}
	//	iconitemitor++;
	//}
}

void MapRender::initdrawDataWinSize(int w, int h)
{
	auto itor = m_elementvaos.begin();
	while (itor != m_elementvaos.end())
	{
		if (!itor->second->isEmpty())
		{
			itor->second->initdrawDataWinSize(w, h);
		}
		itor++;
		}


	auto itor2 = m_elementvaosTracking.begin();
	while (itor2 != m_elementvaosTracking.end())
	{
		if (!itor2->second->isEmpty())
		{
			itor2->second->initdrawDataWinSize(w, h);
		}
		itor2++;
	}
}

bool MapRender::bTransfer() const
{
#ifdef USING_SATELLITE
	return false;
#else
    if (!SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
	{
		return m_bTransfer;
	}
	else
	{
		return false;
	}
#endif
}

MapRender::E_RENDER_MODE MapRender::eRenderMode() const
{
	return m_eRenderMode;
}


#define  USING_SELF_ROTATE

void MapRender::renderText(Shader* textshader)
{
	//	glm::mat4 _mat_projection = glm::ortho<float>(m_projRect.left(), m_projRect.right(), m_projRect.top(), m_projRect.bottom(), -100.0f, 100);
	glm::mat4 _mat_projection = glm::ortho<float>(0, m_width, m_height, 0, -100.0f, 100);
	glm::mat4 _mat_view = glm::mat4(1.0f);//创建一个单位矩阵
	glm::mat4 _mat_model = glm::mat4(1.0f);//创建一个单位矩阵
#ifndef USING_SELF_ROTATE
	glm::mat4 _mat_mvp = _mat_projection * _mat_view * _mat_model;
#endif
	glEnable(GL_BLEND);
	textshader->use();
	m_pQOpenGLExtraFunctions->glActiveTexture(GL_TEXTURE0);
	std::unordered_map<uint64_t, std::tuple<tagTextChars, DrawElements::E_ELEMENT_TYPES>>::const_iterator itor = m_textList.cbegin();
	while (itor != m_textList.cend())
	{
		const std::tuple<tagTextChars, DrawElements::E_ELEMENT_TYPES> &textinfo = itor->second;
		if (std::get<1>(textinfo)& m_show_ele_type && std::get<0>(textinfo).bVisiable)
		{
			const tagTextChars& txtval = std::get<0>(textinfo);
			m_pQOpenGLExtraFunctions->glUniform3f(m_pQOpenGLExtraFunctions->glGetUniformLocation(textshader->program(), "textColor"), txtval.color.x, txtval.color.y, txtval.color.z);
#ifndef USING_SELF_ROTATE
			m_pQOpenGLExtraFunctions->glUniformMatrix4fv(m_pQOpenGLExtraFunctions->glGetUniformLocation(textshader->program(), "projection"), 1, GL_FALSE, glm::value_ptr(_mat_mvp));
#endif

#ifdef USING_SELF_ROTATE
			QPointF  screenpos;
			GLfloat w = txtval.m_w;
			GLfloat h = txtval.m_h;
			double  xPixel = 1.0;
			double  yPixel = 1.0;
			if (txtval.bScreen)
			{
				qreal xpos = (txtval.xpos_start > 0) ? txtval.xpos_start : m_width + txtval.xpos_start;
				qreal ypos = (txtval.ypos_start > 0) ? txtval.ypos_start : m_height + txtval.ypos_start;
				screenpos = QPointF(xpos, ypos);
			}
			else
			{
				GLfloat xpos = txtval.xpos_start;
				GLfloat ypos = txtval.ypos_start;
				Mercator world = Mercator{ xpos , ypos };
				screenpos = this->worldToScreenF(world);
				xPixel = m_projRect.width() / double(m_width);
				yPixel = m_projRect.height() / double(m_height);
			}


			double  ww = w / xPixel;
			double  hh = h / yPixel;

			//		QRectF rc(QPointF(xpos, ypos), QPointF(xpos + w, ypos + h));
			QRectF rc(QPointF(screenpos.x(), screenpos.y()), QPointF(screenpos.x() + ww, screenpos.y() + hh));
			_mat_model = glm::translate(_mat_model, glm::vec3(rc.center().x(), rc.center().y(), 0));
			//		_mat_model = glm::scale(_mat_model, glm::vec3(32)); // a smaller cube
			//_mat_model = glm::rotate(_mat_model, glm::radians(45.0f), glm::vec3(0, 0, 1));
			_mat_model = glm::translate(_mat_model, glm::vec3(-rc.center().x(), -rc.center().y(), 0));
			//_mat_model = glm::scale();
			//_mat_model = glm::scale(_mat_model, glm::vec3(1.0f, 1.0f, 1.0f));	// it's a bit too big for our scene, so scale it down

			glm::mat4 _mat_mvp = _mat_projection * _mat_view * _mat_model;
			m_pQOpenGLExtraFunctions->glUniformMatrix4fv(m_pQOpenGLExtraFunctions->glGetUniformLocation(textshader->program(), "projection"), 1, GL_FALSE, glm::value_ptr(_mat_mvp));
#endif 
			//        glBindVertexArray(sDrawTextItem.m_vao);
			auto itor2 = txtval.m_texturedList.cbegin();
			while (itor2 != txtval.m_texturedList.cend())
			{
				//#ifdef USING_SELF_ROTATE
				//			GLfloat xpos = std::get<2>(*itor2);
				//			GLfloat ypos = std::get<3>(*itor2);
				//			GLfloat w = std::get<4>(*itor2);
				//			GLfloat h = std::get<5>(*itor2);
				//
				//			QRectF rc(QPointF(xpos, ypos), QPointF(xpos + w, ypos + h));
				//			_mat_model = glm::translate(_mat_model, glm::vec3(rc.center().x(), rc.center().y(), 0));
				//			_mat_model = glm::rotate(_mat_model, glm::radians(45.0f), glm::vec3(0, 0, 1));
				//			_mat_model = glm::translate(_mat_model, glm::vec3(-rc.center().x(), -rc.center().y(), 0));
				//			glm::mat4 _mat_mvp = _mat_projection * _mat_view * _mat_model;
				//			m_pQOpenGLExtraFunctions->glUniformMatrix4fv(m_pQOpenGLExtraFunctions->glGetUniformLocation(textshader->program(), "projection"), 1, GL_FALSE, glm::value_ptr(_mat_mvp));
				//#endif
				m_sDrawTextItem->updateTexture(*itor2);
				m_sDrawTextItem->updateVertex();
				m_sDrawTextItem->draw();
				itor2++;
			}
			//    glBindVertexArray(0);
		}
		itor++;
	}
	glBindTexture(GL_TEXTURE_2D, 0);
	textshader->unuse();
	glDisable(GL_BLEND);
}

void MapRender::dealElementsScale()
{
	setTransfer(mCurZoom > 14 ? true : false);
	auto iconitemitor = m_IconItems.begin();
	while (iconitemitor != m_IconItems.end())
	{
		IconItem* pIconItem = std::get<0>(iconitemitor->second);
		E_ICON_FLAG iconflag = std::get<1>(iconitemitor->second);
		if (pIconItem)
		{
			//double scale = getIconScale(iconflag);
			pIconItem->updateScale(w_pixel_mters,h_pixel_mters);
		}
		iconitemitor++;
	}

#ifdef USING_SCALE_TEXT
	double scale = TEXT_SCALE_SIZE / 1 / mScale;
	auto itor = m_textList.begin();
	while (itor != m_textList.end())
	{
		std::tuple<tagTextChars, DrawElements::E_ELEMENT_TYPES> &textinfo = itor->second;
		tagTextChars& txtval = std::get<0>(textinfo);
		txtval.calcTextInfo(scale, scale);
		itor++;
	}
#else
#endif


	double linewisth = LINE_WIDTH_SIZE / 1 / mScale;

	if (m_eRenderMode == E_RENDER_MODE_DISPLAY || m_eRenderMode == E_RENDER_MODE_DISPLAY_REVIEW)
	{
		if (linewisth > 2.0)
		{
			linewisth = 2.0;
		}
	}
	else
	{
		linewisth = linewisth * 5;
		if (linewisth > 10.0)
		{
			linewisth = 10.0;
		}
	}


	m_elementvaos[DrawItem::ENUM_TYPE_POINTS_MULTI]->setLineWidth(linewisth);
	m_elementvaos[DrawItem::ENUM_TYPE_LINES_MULTI]->setLineWidth(linewisth);
	m_elementvaos[DrawItem::ENUM_TYPE_LINES_STIPPLE_MULTI]->setLineWidth(linewisth);
	m_elementvaos[DrawItem::ENUM_TYPE_LINES_STRIP_MULTI]->setLineWidth(linewisth);
	m_elementvaos[DrawItem::ENUM_TYPE_LINES_LOOP_MULTI]->setLineWidth(linewisth);
	//m_elementvaos[DrawItem::ENUM_TYPE_RADAR]->setLineWidth(linewisth);
	


	auto itor2 = m_trackingentity.begin();
	while (itor2 != m_trackingentity.end())
	{
		bool bRender = true;
		DrawElements* pDrawElements = itor2->second;
		DrawItem::ENUM_TYPE type = pDrawElements->getDrawType();
		if ((type == DrawItem::ENUM_TYPE_LINES_MULTI) ||
			(type == DrawItem::ENUM_TYPE_LINES_STIPPLE_MULTI) ||
			(type == DrawItem::ENUM_TYPE_LINES_STRIP_MULTI) ||
			(type == DrawItem::ENUM_TYPE_LINES_LOOP_MULTI))
		{
			pDrawElements->setLineWidth(linewisth*4);
		}
		itor2++;
	}
}

void MapRender::renderIconToFBO(Shader* mapshader, bool bPickMode)
{
	//glm::mat4 _mat_projection = glm::ortho<float>(m_projRect.left(), m_projRect.right(), m_projRect.top(), m_projRect.bottom(), -100.0f, 100);
	glm::mat4 _mat_projection = glm::ortho<float>(0, m_width, m_height, 0, -100.0f, 100);
	mapshader->use();
	mapshader->enableVertexAttribArray("_position");
	mapshader->enableVertexAttribArray("_uv");
	mapshader->setInt("_texture", 0);

	auto iconitemitor = m_IconItems.begin();
	while (iconitemitor != m_IconItems.end())
	{
		IconItem* pIconItem = std::get<0>(iconitemitor->second);
		if (pIconItem)
		{
			pIconItem->render(mapshader, _mat_projection, bPickMode);
		}
		iconitemitor++;
	}

	mapshader->disableVertexAttribArray("_position");
	mapshader->disableVertexAttribArray("_uv");
	mapshader->unuse();
}
void MapRender::appendIconItem(const uint64_t& id, const QString& iconPatah, const LAT_LNG& pos, float fsize/* = 1.0*/, bool bNeedTrans84GC /*= true*/, bool bAnchorTop /*= true*/, bool bEnableScale /*= true*/)
{
	auto findIconItem = [&](E_ICON_FLAG iconFlag)-> IconItem* {
		IconItem* pIconItemTmp = nullptr;
		auto m_IconItems_itor = std::find_if(m_IconItems.begin(),
			m_IconItems.end(),
			[&](const std::unordered_map<std::string, std::tuple<IconItem*, E_ICON_FLAG>>::value_type& vt) {
			return std::get<1>(vt.second) == iconFlag;
		});
		if (m_IconItems_itor != m_IconItems.end())
		{
			pIconItemTmp = std::get<0>(m_IconItems_itor->second);
		}
		return pIconItemTmp;
	};
	IconItem* pIconItem = nullptr;
	auto itor = m_entityItems.find(id);
	if (itor == m_entityItems.end())
	{
		E_ICON_FLAG iconFlag = E_ICON_FLAG_WAYPOINTS;
		if (!bAnchorTop)
		{
			iconFlag = E_ICON_FLAG_USERDEFINED;
		}
		m_entityItems.insert(std::make_pair(id, std::make_tuple(pos, 0, 0, 0, iconFlag, iconPatah)));

		appendIconItem(iconPatah.toStdString(), iconFlag);

		pIconItem = findIconItem(iconFlag);
	}
	else
	{
		LAT_LNG& _pos = std::get<0>(itor->second);
		float& _pitch = std::get<1>(itor->second);
		float& _roll = std::get<2>(itor->second);
		float& _yaw = std::get<3>(itor->second);
		E_ICON_FLAG& bMoving = std::get<4>(itor->second);

		_pos = pos;
		_pitch = 0;
		_roll = 0;
		_yaw = 0;
		bMoving = E_ICON_FLAG_WAYPOINTS;
		if (!bAnchorTop)
		{
			bMoving = E_ICON_FLAG_USERDEFINED;
		}


		pIconItem = findIconItem(bMoving);
	}
	if (pIconItem)
	{
		pIconItem->appendPos(id, pos, 0, 0, 0, fsize, bNeedTrans84GC, bEnableScale);
	}
}

void MapRender::updateVisiable(const std::vector<uint64_t>& ids, bool bVisiable)
{
	for (auto id : ids)
	{
		updateEntiyIconVisiable(id, bVisiable);
		updateTrackingLineVisiable(id, bVisiable);
		updateTextVisiable(id, bVisiable);
		updateElementVisiable(id, bVisiable);
	}
}

void MapRender::updateEntiyIconVisiable(const uint64_t& id, bool bVisiable)
{
	IconItem* pIconItemOld = findIconItemByEntityId(id);
	if (pIconItemOld)
	{
		pIconItemOld->updateInstanceVisiable(id, bVisiable);
	}
}

void MapRender::updateTrackingLineVisiable(const uint64_t& id, bool bVisiable)
{
	DrawElements* pDrawElements = nullptr;
	auto itor = m_trackingentity.find(id);
	if (itor != m_trackingentity.end())
	{
		pDrawElements = itor->second;
		if (pDrawElements)
		{
			pDrawElements->updateItemVisiable(id, bVisiable);
		}
	}
}

void MapRender::updateTextVisiable(const uint64_t& id, bool bVisiable)
{
	auto itor = m_textList.find(id);
	if (itor != m_textList.end())
	{
		std::get<0>(itor->second).bVisiable = bVisiable;
	}
}

void MapRender::updateElementVisiable(const uint64_t& id, bool bVisiable)
{
		auto update_vaos = [&](DrawItem::ENUM_TYPE type)
	{
		DrawElements* pDrawElements = nullptr;
		auto itor = m_elementvaos.find(type);
		if (itor != m_elementvaos.end())
		{
			pDrawElements = itor->second;
			if (pDrawElements)
			{
				pDrawElements->updateItemVisiable(id, bVisiable);
			}
		}

	};

	update_vaos(DrawItem::ENUM_TYPE_POINTS_MULTI);
	update_vaos(DrawItem::ENUM_TYPE_QUADS_MULTI);
	update_vaos(DrawItem::ENUM_TYPE_LINES_MULTI);
	update_vaos(DrawItem::ENUM_TYPE_LINES_STIPPLE_MULTI);
	update_vaos(DrawItem::ENUM_TYPE_POLYGON_MULTI);
	update_vaos(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI);
	update_vaos(DrawItem::ENUM_TYPE_TRIANGLE_STRIP_MULTI);
	update_vaos(DrawItem::ENUM_TYPE_LINES_STRIP_MULTI);
	update_vaos(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI);
	update_vaos(DrawItem::ENUM_TYPE_RADAR);

}

void MapRender::appendWaypointsItem(const uint64_t& id, const LAT_LNG& pos, float fsize, bool bNeedTrans84GC, bool bEnableScale /*= true*/)
{
	auto findIconItem = [&](E_ICON_FLAG iconFlag)-> IconItem* {
		IconItem* pIconItemTmp = nullptr;
		auto m_IconItems_itor = std::find_if(m_IconItems.begin(),
			m_IconItems.end(),
			[&](const std::unordered_map<std::string, std::tuple<IconItem*, E_ICON_FLAG>>::value_type& vt) {
				return std::get<1>(vt.second) == iconFlag;
			});
		if (m_IconItems_itor != m_IconItems.end())
		{
			pIconItemTmp = std::get<0>(m_IconItems_itor->second);
		}
		return pIconItemTmp;
		};
	IconItem* pIconItem = nullptr;
	auto itor = m_entityItems.find(id);
	if (itor == m_entityItems.end())
	{
		E_ICON_FLAG iconFlag = E_ICON_FLAG_WAYPOINTS;
		QString iconpath = "./res/icon/mark-waypoints.png";
		m_entityItems.insert(std::make_pair(id, std::make_tuple(pos, 0, 0, 0, iconFlag, iconpath)));

		appendIconItem(iconpath.toStdString(), iconFlag);

		pIconItem = findIconItem(iconFlag);
	}
	else
	{
		LAT_LNG& _pos = std::get<0>(itor->second);
		float& _pitch = std::get<1>(itor->second);
		float& _roll = std::get<2>(itor->second);
		float& _yaw = std::get<3>(itor->second);
		E_ICON_FLAG& bMoving = std::get<4>(itor->second);

		_pos = pos;
		_pitch = 0;
		_roll = 0;
		_yaw = 0;
		bMoving = E_ICON_FLAG_WAYPOINTS;

		pIconItem = findIconItem(bMoving);
	}
	if (pIconItem)
	{
		pIconItem->appendPos(id, pos, 0, 0, 0, fsize, bNeedTrans84GC, bEnableScale);
	}
}


void MapRender::appendEntityItem(const uint64_t& id, const LAT_LNG& pos, float pitch, float roll, float yaw, E_ENTITY_PROPERTY entityProperty, float fsize /*= 1.0*/, bool bNeedTrans84GC, bool bEnableScale /*= true*/)
{
	auto findIconItem = [&](E_ICON_FLAG iconFlag)-> IconItem* {
		IconItem* pIconItemTmp = nullptr;
		auto m_IconItems_itor = std::find_if(m_IconItems.begin(),
			m_IconItems.end(),
			[&](const std::unordered_map<std::string, std::tuple<IconItem*, E_ICON_FLAG>>::value_type& vt) {
				return std::get<1>(vt.second) == iconFlag;
			});
		if (m_IconItems_itor != m_IconItems.end())
		{
			pIconItemTmp = std::get<0>(m_IconItems_itor->second);
		}
		return pIconItemTmp;
		};
	IconItem* pIconItem = nullptr;
	auto itor = m_entityItems.find(id);
	if (itor == m_entityItems.end())
	{
		E_ICON_FLAG iconFlag = E_ICON_FLAG_UNMOVING;
		QString iconpath;
        if (SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
		{
			iconpath = "./res/icon/point_blue.png";
		}
		else
		{
			iconpath = "./res/icon/point_green.png";
		}
		m_entityItems.insert(std::make_pair(id, std::make_tuple(pos, pitch, roll, yaw, iconFlag, iconpath)));

		appendIconItem(iconpath.toStdString(), iconFlag);
		
		pIconItem = findIconItem(iconFlag);

	}
	else
	{
		LAT_LNG& _pos = std::get<0>(itor->second);
		float& _pitch = std::get<1>(itor->second);
		float& _roll = std::get<2>(itor->second);
		float& _yaw = std::get<3>(itor->second);
		E_ICON_FLAG& bMoving = std::get<4>(itor->second);

		_pos = pos;
		_pitch = pitch;
		_roll = roll;
		_yaw = yaw;

		std::string iconpath = "./res/icon/tri.png";
		bMoving = E_ICON_FLAG_MOVING;
        UINT16 entityPropertyType = PROPERTY_GET_TYPE(entityProperty);
        switch (entityPropertyType)
		{
        case AGENT_ENTITY_PROPERTY_NORMAL:
		{
			iconpath = "./res/icon/bomm.png";
			bMoving = E_ICON_FLAG_ENTITY;
		}
		break;
        case AGENT_ENTITY_PROPERTY_SENSINGMEDIA_ENITY:
			break;
        case AGENT_ENTITY_PROPERTY_SPACE_ENITY:
			break;
        case AGENT_ENTITY_PROPERTY_SENSOR:
		{
			iconpath = "./res/icon/tank2.png";
			bMoving = E_ICON_FLAG_SENSOR;
		}
		break;
        case AGENT_ENTITY_PROPERTY_SENSOR_SPACE:
		{
			iconpath = "./res/icon/transparent.png";
			bMoving = E_ICON_FLAG_SENSOR;
		}
        break;
        case AGENT_ENTITY_PROPERTY_SENSOR_RES:
        {
            iconpath = "./res/icon/flag_free.png";
            bMoving = E_ICON_FLAG_SENSOR;
        }
        break;

		default:
			break;
		}

		appendIconItem(iconpath, bMoving);
		pIconItem = findIconItem(bMoving);
		IconItem* pIconItemold = findIconItem(E_ICON_FLAG_UNMOVING);
		if (pIconItemold)
		{
			pIconItemold->clearItem(id);
		}
	}
	if (pIconItem)
	{
		pIconItem->appendPos(id, pos, pitch, roll, yaw, fsize, bNeedTrans84GC, bEnableScale);
	}
}

void MapRender::appendEntityIconPathItem(const uint64_t& id, const QString& iconPatah, const LAT_LNG& pos, float pitch, float roll, float yaw, E_ENTITY_PROPERTY entityProperty, float fsize /*= 1.0*/, bool bNeedTrans84GC /*= true*/, bool bEnableScale /*= true*/)
{
	std::string iconpath = iconPatah.toStdString();
	IconItem* pIconItem = nullptr;
	auto itor = m_entityItems.find(id);
	if (itor == m_entityItems.end())
	{
		E_ICON_FLAG iconFlag = E_ICON_FLAG_USERDEFINED;
		m_entityItems.insert(std::make_pair(id, std::make_tuple(pos, pitch, roll, yaw, iconFlag, QString::fromStdString(iconpath))));
		appendIconItem(iconpath, iconFlag);
		pIconItem = findIconItemByIconName(iconpath);
	}
	else
	{
		LAT_LNG& _pos = std::get<0>(itor->second);
		float& _pitch = std::get<1>(itor->second);
		float& _roll = std::get<2>(itor->second);
		float& _yaw = std::get<3>(itor->second);
		E_ICON_FLAG& bMoving = std::get<4>(itor->second);

		_pos = pos;
		_pitch = pitch;
		_roll = roll;
		_yaw = yaw;

		//更正实体使用的图标，查看能否获得指定名称的图标
		pIconItem = findIconItemByIconName(iconpath);

		//能获得指定名称的图标

		if (nullptr == pIconItem)
		{
			//不能获得指定名称的图标，则

			IconItem* pIconItemOld = findIconItemByEntityId(id);
			if (pIconItemOld)
			{
				pIconItemOld->clearItem(id);
			}

			appendIconItem(iconpath, E_ICON_FLAG_USERDEFINED);
			pIconItem = findIconItemByIconName(iconpath);
		}
		else
		{
			IconItem* pIconItemOld = findIconItemByEntityId(id);
			if (pIconItemOld && pIconItemOld != pIconItem)
			{
				pIconItemOld->clearItem(id);
			}
		}
	}
	if (pIconItem)
	{
		pIconItem->appendPos(id, pos, pitch, roll, yaw, fsize, bNeedTrans84GC, bEnableScale);
	}
}

void MapRender::appendIconItem(const std::string& iconpath, E_ICON_FLAG iconflag)
{
	IconItem* pIconItem = nullptr;
	auto itor = m_IconItems.find(iconpath);
	if (itor == m_IconItems.end())
	{
		bool bTop = iconflag == E_ICON_FLAG_WAYPOINTS ? true : false;
		pIconItem = new IconItem(this, bTop);

		//double scale = getIconScale(iconflag);

		if (m_pQOpenGLExtraFunctions)
		{
			pIconItem->initOpenglFunc(m_pQOpenGLExtraFunctions);
		}
		pIconItem->createIcon(w_pixel_mters, h_pixel_mters, iconpath.c_str());
		m_IconItems.insert(std::make_pair(iconpath, std::make_tuple(pIconItem, iconflag)));
	}
}

IconItem* MapRender::findIconItemByIconName(const std::string & iconpath)
{
	IconItem* pIconItem = nullptr;
	auto itor = m_IconItems.find(iconpath);
	if (itor != m_IconItems.end())
	{
		pIconItem = std::get<0>(itor->second);
	}
	return pIconItem;
}

IconItem* MapRender::findIconItemByEntityId(uint64_t id)
{
	IconItem* pIconItem = nullptr;
	auto m_IconItems_itor = std::find_if(m_IconItems.begin(),
		m_IconItems.end(),
		[&](const std::unordered_map<std::string, std::tuple<IconItem*, E_ICON_FLAG>>::value_type& vt) {
		return std::get<0>(vt.second)->isContainsItem(id);
	});
	if (m_IconItems_itor != m_IconItems.end())
	{
		pIconItem = std::get<0>(m_IconItems_itor->second);
	}
	return pIconItem;
}

void MapRender::clear_draws()
{
	auto itor = m_IconItems.begin();
	while (itor != m_IconItems.end())
	{
		std::get<0>(itor->second)->clear_Items();
		delete std::get<0>(itor->second);
		itor++;
	}
	m_IconItems.clear();
	clear_EntityItems();
	clear_trackingLineDatas();
	clear_texts();

	clear_elementDatas(DrawItem::ENUM_TYPE_POINTS_MULTI);
	clear_elementDatas(DrawItem::ENUM_TYPE_QUADS_MULTI);
	clear_elementDatas(DrawItem::ENUM_TYPE_LINES_MULTI);
	clear_elementDatas(DrawItem::ENUM_TYPE_LINES_STIPPLE_MULTI);
	clear_elementDatas(DrawItem::ENUM_TYPE_POLYGON_MULTI);
	clear_elementDatas(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI);
	clear_elementDatas(DrawItem::ENUM_TYPE_TRIANGLE_STRIP_MULTI);
	clear_elementDatas(DrawItem::ENUM_TYPE_LINES_STRIP_MULTI);
	clear_elementDatas(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI);
	clear_elementDatas(DrawItem::ENUM_TYPE_RADAR);


	clear_ElementPairDatas(DrawItem::ENUM_TYPE_POINTS_MULTI);
	clear_ElementPairDatas(DrawItem::ENUM_TYPE_QUADS_MULTI);
	clear_ElementPairDatas(DrawItem::ENUM_TYPE_LINES_MULTI);
	clear_ElementPairDatas(DrawItem::ENUM_TYPE_LINES_STIPPLE_MULTI);
	clear_ElementPairDatas(DrawItem::ENUM_TYPE_POLYGON_MULTI);
	clear_ElementPairDatas(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI);
	clear_ElementPairDatas(DrawItem::ENUM_TYPE_TRIANGLE_STRIP_MULTI);
	clear_ElementPairDatas(DrawItem::ENUM_TYPE_LINES_STRIP_MULTI);
	clear_ElementPairDatas(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI);
	clear_ElementPairDatas(DrawItem::ENUM_TYPE_RADAR);
}

void MapRender::clear_EntityItems()
{
	auto itor = m_entityItems.begin();
	while (itor != m_entityItems.end())
	{
		E_ICON_FLAG bMoving = std::get<4>(itor->second);
		const QString& iconpath = std::get<5>(itor->second);
		auto m_IconItems_itor = std::find_if(m_IconItems.begin(),
			m_IconItems.end(),
			[&](const std::unordered_map<std::string, std::tuple<IconItem*, E_ICON_FLAG>>::value_type& vt) {
			return std::get<1>(vt.second) == bMoving && vt.first == iconpath.toStdString();
		});
		if (m_IconItems_itor != m_IconItems.end())
		{
			IconItem* pIconItem = nullptr;
			pIconItem = std::get<0>(m_IconItems_itor->second);
			if (pIconItem)
			{
				pIconItem->clearItem(itor->first);
			}
		}
		itor++;
	}
	m_entityItems.clear();
}

void MapRender::clearEntityItem(uint64_t id)
{
	IconItem* pIconItem = nullptr;
	auto itor = m_entityItems.find(id);
	if (itor == m_entityItems.end())
	{
		return;
	}
	else
	{
		E_ICON_FLAG bMoving = std::get<4>(itor->second);
		const QString& iconpath = std::get<5>(itor->second);
		auto m_IconItems_itor = std::find_if(m_IconItems.begin(),
			m_IconItems.end(),
			[&](const std::unordered_map<std::string, std::tuple<IconItem*, E_ICON_FLAG>>::value_type& vt) {
				return std::get<1>(vt.second) == bMoving && vt.first == iconpath.toStdString();
			});
		if (m_IconItems_itor != m_IconItems.end())
		{
			pIconItem = std::get<0>(m_IconItems_itor->second);
		}
	}
	if (pIconItem)
	{
		pIconItem->clearItem(id);
	}
}

void MapRender::updateEntityItemSelect(const uint64_t& id, bool bSelect)
{
	auto findIconItem = [&](E_ICON_FLAG iconFlag)-> IconItem* {
		IconItem* pIconItemTmp = nullptr;
		auto m_IconItems_itor = std::find_if(m_IconItems.begin(),
			m_IconItems.end(),
			[&](const std::unordered_map<std::string, std::tuple<IconItem*, E_ICON_FLAG>>::value_type& vt) {
				return std::get<1>(vt.second) == iconFlag;
			});
		if (m_IconItems_itor != m_IconItems.end())
		{
			pIconItemTmp = std::get<0>(m_IconItems_itor->second);
		}
		return pIconItemTmp;
		};

	IconItem* pIconItem = nullptr;
	auto itor = m_entityItems.find(id);
	if (itor == m_entityItems.end())
	{
		IconItem* pIconItemold = findIconItem(E_ICON_FLAG_WAYPOINTS);
		if (pIconItemold)
		{
			pIconItemold->updateIconSelect(id, bSelect);
		}
	}
	else
	{
		E_ICON_FLAG bMoving = std::get<4>(itor->second);
		auto m_IconItems_itor = std::find_if(m_IconItems.begin(),
			m_IconItems.end(),
			[&](const std::unordered_map<std::string, std::tuple<IconItem*, E_ICON_FLAG>>::value_type& vt) {
				return std::get<1>(vt.second) == bMoving;
			});
		if (m_IconItems_itor != m_IconItems.end())
		{
			pIconItem = std::get<0>(m_IconItems_itor->second);
		}
	}
	if (pIconItem)
	{
		pIconItem->updateIconSelect(id, bSelect);
	}
}

void MapRender::updateElementSelect(const uint64_t& id, bool bSelect, bool bClearOld)
{
	auto itor = m_elementvaos.begin();
	while (itor != m_elementvaos.end())
	{
		if(itor->second->isContainsItem(id))
		{
			itor->second->updateElementSelect(id, bSelect, bClearOld);
		}
		itor++;
	}
}

void MapRender::updateElementIndexAndData(DrawItem::ENUM_TYPE type, const uint64_t& id, std::vector<tagIndex>& indices, std::vector<LAT_LNG>& pts, const QColor& cl, DrawElements::E_ELEMENT_TYPE elementType, bool bSelect, bool bNeedTrans84GC, float linewidthScale)
{
	auto itor = m_elementvaos.find(type);
	if (itor != m_elementvaos.end())
	{
		itor->second->updateElementIndexAndData(id, indices, pts, cl, elementType, bSelect, linewidthScale, bNeedTrans84GC);
	}
}


QRectF MapRender::drawTextScreen(const uint64_t& id, QPoint screenpos, const QColor& cl, const QString& text, float textsize, DrawElements::E_ELEMENT_TYPES eDrawType, bool bBold /*= false*/, ENUM_TEXT_ALIGN alignType /*= (ENUM_TEXT_ALIGN)(ENUM_TEXT_ALIGN_HOR_CENTER | ENUM_TEXT_ALIGN_VER_CENTER)*/)
{
//	auto worldpos = screenToWorld(screenpos);
	Mercator worldpos = Mercator{ (double)screenpos.x(),(double)screenpos.y() };
	return drawText(id, worldpos, LAT_LNG{0,0},false,true, cl, text, textsize, eDrawType, bBold, alignType);
}

QRectF MapRender::drawTextPos(const uint64_t& id, const LAT_LNG& pos , const QColor& cl, const QString& text, float textsize, DrawElements::E_ELEMENT_TYPES eDrawType, bool bBold /*= false*/, ENUM_TEXT_ALIGN alignType /*= (ENUM_TEXT_ALIGN)(ENUM_TEXT_ALIGN_HOR_CENTER | ENUM_TEXT_ALIGN_VER_CENTER)*/)
{
	LAT_LNG curpos{ pos.lat, pos.lng };
	if (bTransfer())
	{
		auto corretgeo = projectionmercator::ProjectionEPSG3857::wgs84_to_gcj02(curpos.lat, curpos.lng);
        curpos = corretgeo;
	}
	Mercator worldpos = FunctionAssistant::latLng2WebMercator(curpos);
	return drawText(id, worldpos, pos, true,false, cl, text, textsize, eDrawType, bBold, alignType);
}

QRectF MapRender::drawText(const uint64_t& id, const Mercator& worldpos,const LAT_LNG &latlng, bool bTransferval,bool bScreen, const QColor& cl, const QString& text, float textsize, DrawElements::E_ELEMENT_TYPES eDrawType, bool bBold /*= false*/, ENUM_TEXT_ALIGN alignType /*= (ENUM_TEXT_ALIGN)(ENUM_TEXT_ALIGN_HOR_CENTER | ENUM_TEXT_ALIGN_VER_CENTER)*/)
{
	tagTextChars txt;
	txt.color = glm::vec3(cl.red(), cl.green(), cl.blue());
	txt.projectMatrix = m_TransformProjectionMatrix * m_TransformViewMatrix * m_TransformModelMatrix;
	txt.bTransfer = bTransferval;
	txt.bScreen = bScreen;

    LAT_LNG curpos = LAT_LNG{latlng.lat, latlng.lng};
	//if (!m_bTransfer)
	//{
	//	auto corretgeo = projectionmercator::ProjectionEPSG3857::wgs84_to_gcj02(curpos.lat, curpos.lng);
    //	curpos = corretgeo;
	//}
	txt.latlng = curpos;
	txt.m_x = worldpos.x;
	txt.m_y = worldpos.y;
	txt.alignType = alignType;
	if (bBold)
	{
		m_CFontManager.getTextInfo(m_fontBoldcode, textsize, text.toStdWString(), txt);
	}
	else
	{
		m_CFontManager.getTextInfo(m_fontNormalcode, textsize, text.toStdWString(), txt);
	}
#ifdef USING_SCALE_TEXT
	txt.calcTextInfo(TEXT_SCALE_SIZE / 1 / mScale, TEXT_SCALE_SIZE / 1 / mScale);
#else
	txt.calcTextInfo(TEXT_SCALE_SIZE, TEXT_SCALE_SIZE);
#endif
	auto itor = m_textList.find(id);
	if (itor != m_textList.end())
	{
		std::tuple<tagTextChars, DrawElements::E_ELEMENT_TYPES> & textinfo = itor->second;
		std::get<0>(textinfo) = std::move(txt);
		std::get<1>(textinfo) = eDrawType;
	}
	else
	{
		std::tuple<tagTextChars, DrawElements::E_ELEMENT_TYPES> textinfo = std::make_tuple(std::move(txt), eDrawType);
		m_textList.insert(std::make_pair(id, std::move(textinfo)));
	}
	return  QRect(0, 0, txt.m_w, txt.m_h);

}

void MapRender::clear_texts()
{
	m_textList.clear();
}

void MapRender::clearText(uint64_t id)
{
	auto itor = m_textList.find(id);
	if (itor != m_textList.end())
	{
		m_textList.erase(id);
	}
}

void MapRender::appendTrackingLineData(DrawItem::ENUM_TYPE type, const uint64_t& id, std::vector<LAT_LNG>& pts, const QColor& cl, DrawElements::E_ELEMENT_TYPE elementType, bool bSelect, bool bNeedTrans84GC, float linewidthScale)
{
	E_ICON_FLAG bMoving = E_ICON_FLAG_UNKNOWN;
	auto _entityItemsitor = m_entityItems.find(id);
	if (_entityItemsitor != m_entityItems.end())
	{
		bMoving = std::get<4>(_entityItemsitor->second);
	}
	if ((bMoving == E_ICON_FLAG_MOVING) ||
		(bMoving == E_ICON_FLAG_SENSOR) ||
		(bMoving == E_ICON_FLAG_ENTITY) ||
		(bMoving == E_ICON_FLAG_UNKNOWN) ||
		(bMoving == E_ICON_FLAG_USERDEFINED))
	{
		DrawElements* pDrawElements = nullptr;
		auto itor = m_trackingentity.find(id);
		if (itor != m_trackingentity.end())
		{
			pDrawElements = itor->second;
		}
		else
		{
			auto itor = m_elementvaosTracking.find(type);
			if (itor != m_elementvaosTracking.end())
			{
				pDrawElements = itor->second;
			}
			//pDrawElements = new DrawElements(type, GL_DYNAMIC_DRAW, m_pQOpenGLExtraFunctions);
			m_trackingentity.insert(std::make_pair(id, pDrawElements));
		}
		if (pDrawElements)
		{
			pDrawElements->appendItem(id, pts, cl, elementType, bSelect, linewidthScale, bNeedTrans84GC);
		}
	}
}


void MapRender::clear_trackingLineDatas()
{
	auto itor = m_trackingentity.begin();
	while (itor != m_trackingentity.end())
	{
		itor->second->clearItem(itor->first);
		itor++;
	}


	auto clear_vaos_trcking = [&](DrawItem::ENUM_TYPE type)
	{
		DrawElements* pDrawElements = nullptr;
		auto itor = m_elementvaosTracking.find(type);
		if (itor != m_elementvaosTracking.end())
		{
			pDrawElements = itor->second;
		}

		if (pDrawElements)
		{
			pDrawElements->clear_Items();
			pDrawElements->clear_PairItems();
		}
	};

	clear_vaos_trcking(DrawItem::ENUM_TYPE_POINTS_MULTI);
	clear_vaos_trcking(DrawItem::ENUM_TYPE_QUADS_MULTI);
	clear_vaos_trcking(DrawItem::ENUM_TYPE_LINES_MULTI);
	clear_vaos_trcking(DrawItem::ENUM_TYPE_LINES_STIPPLE_MULTI);
	clear_vaos_trcking(DrawItem::ENUM_TYPE_POLYGON_MULTI);
	clear_vaos_trcking(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI);
	clear_vaos_trcking(DrawItem::ENUM_TYPE_TRIANGLE_STRIP_MULTI);
	clear_vaos_trcking(DrawItem::ENUM_TYPE_LINES_STRIP_MULTI);
	clear_vaos_trcking(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI);
	clear_vaos_trcking(DrawItem::ENUM_TYPE_RADAR);
}

void MapRender::clearTrackingLineData(uint64_t id)
{
	auto itor = m_trackingentity.find(id);
	if (itor != m_trackingentity.end())
	{
		itor->second->clearItem(id);
		m_trackingentity.erase(itor);
	}

	auto clear_vaos_trcking = [&](DrawItem::ENUM_TYPE type)
	{
		DrawElements* pDrawElements = nullptr;
		auto itor = m_elementvaosTracking.find(type);
		if (itor != m_elementvaosTracking.end())
		{
			pDrawElements = itor->second;
		}

		if (pDrawElements)
		{
			pDrawElements->clearItem(id);
		}
	};

	clear_vaos_trcking(DrawItem::ENUM_TYPE_POINTS_MULTI);
	clear_vaos_trcking(DrawItem::ENUM_TYPE_QUADS_MULTI);
	clear_vaos_trcking(DrawItem::ENUM_TYPE_LINES_MULTI);
	clear_vaos_trcking(DrawItem::ENUM_TYPE_LINES_STIPPLE_MULTI);
	clear_vaos_trcking(DrawItem::ENUM_TYPE_POLYGON_MULTI);
	clear_vaos_trcking(DrawItem::ENUM_TYPE_TRIGAGLES_MULTI);
	clear_vaos_trcking(DrawItem::ENUM_TYPE_TRIANGLE_STRIP_MULTI);
	clear_vaos_trcking(DrawItem::ENUM_TYPE_LINES_STRIP_MULTI);
	clear_vaos_trcking(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI);
	clear_vaos_trcking(DrawItem::ENUM_TYPE_RADAR);
}

void MapRender::updateElementDataColor(DrawItem::ENUM_TYPE type, const uint64_t& id, const QColor& cl)
{
	auto itor = m_elementvaos.find(type);
	if (itor != m_elementvaos.end())
	{
		itor->second->updateItemColor(id, cl);
	}

}

void MapRender::updateElementDataSelect(DrawItem::ENUM_TYPE type, const uint64_t& id, bool bSelect, bool bClearOld/* = true*/)
{
	auto itor = m_elementvaos.find(type);
	if (itor != m_elementvaos.end())
	{
		itor->second->updateElementSelect(id,bSelect, bClearOld);
	}
}

void MapRender::updateElementData(DrawItem::ENUM_TYPE type, const uint64_t& id, const  std::vector<LAT_LNG>& pts, const QColor& cl, DrawElements::E_ELEMENT_TYPE elementType, bool bSelect, bool bNeedTrans84GC, float linewidthScale)
{
	auto itor = m_elementvaos.find(type);
	if (itor != m_elementvaos.end())
	{
		itor->second->updateItem(id, pts, cl, elementType, bSelect, linewidthScale, bNeedTrans84GC);
	}
}

void MapRender::updateElementDataRadar(const uint64_t& id, const  std::vector<LAT_LNG>& pts, const QColor& cl, const double& startangle, const double& spanangle, const double& rotationSpeed, DrawElements::E_ELEMENT_TYPE elementType, bool bSelect, bool bNeedTrans84GC, float linewidthScale)
{
	DrawItem::ENUM_TYPE type = DrawItem::ENUM_TYPE_RADAR;
	auto itor = m_elementvaos.find(type);
	if (itor != m_elementvaos.end())
	{
		itor->second->updateItemRadar(id, pts, cl, startangle, spanangle, rotationSpeed, elementType, bSelect, linewidthScale, bNeedTrans84GC);
	}


}


void MapRender::clear_elementDatas(DrawItem::ENUM_TYPE type)
{
	auto itor = m_elementvaos.find(type);
	if (itor != m_elementvaos.end())
	{
		itor->second->clear_Items();
	}
}


void MapRender::clearElementData(DrawItem::ENUM_TYPE type, uint64_t id)
{
	auto itor = m_elementvaos.find(type);
	if (itor != m_elementvaos.end())
	{
		itor->second->clearItem(id);
	}
}

void MapRender::updateElementPairDataColor(DrawItem::ENUM_TYPE type, const uint64_t& srcid, const uint64_t& dstid, const uint64_t& sensingmediaid, const QColor& cl)
{
	auto itor = m_elementvaos.find(type);
	if (itor != m_elementvaos.end())
	{
		itor->second->updatePairElementColor(srcid, dstid, sensingmediaid, cl);
	}
}

void MapRender::updateElementPairDataSelect(DrawItem::ENUM_TYPE type, const uint64_t& srcid, const uint64_t& dstid, const uint64_t& sensingmediaid, bool bSelect, bool bClearOld /*= true*/)
{
	auto itor = m_elementvaos.find(type);
	if (itor != m_elementvaos.end())
	{
		itor->second->updatePairElementSelect(srcid, dstid, sensingmediaid, bSelect, bClearOld);
	}
}

void MapRender::updateElementPairData(DrawItem::ENUM_TYPE type, const uint64_t& srcid, const uint64_t& dstid, const uint64_t& sensingmediaid, std::vector<LAT_LNG>& pts, const QColor& cl, DrawElements::E_ELEMENT_TYPE elementType, bool bentityisSensorProprety, bool bSelect, bool bNeedTrans84GC, float linewidthScale)
{
	auto itor = m_elementvaos.find(type);
	if (itor != m_elementvaos.end())
	{
		itor->second->updatePairItem(srcid, dstid, sensingmediaid, pts, cl, elementType, bentityisSensorProprety, bSelect, linewidthScale, bNeedTrans84GC);
	}
}

void MapRender::clear_ElementPairDatas(DrawItem::ENUM_TYPE type)
{
	auto itor = m_elementvaos.find(type);
	if (itor != m_elementvaos.end())
	{
		itor->second->clear_PairItems();
	}
}


void MapRender::clearElementPairData(DrawItem::ENUM_TYPE type, const uint64_t& srcid, const uint64_t& dstid, const uint64_t& sensingmediaid)
{
	auto itor = m_elementvaos.find(type);
	if (itor != m_elementvaos.end())
	{
		itor->second->clearPairItem(srcid, dstid, sensingmediaid);
	}
}
bool MapRender::isContainsPair(DrawItem::ENUM_TYPE type, const uint64_t& srcid, uint64_t dstid, uint64_t sensingmediaid)
{
	auto itor = m_elementvaos.find(type);
	if (itor != m_elementvaos.end())
	{
		return itor->second->isContainsPair(srcid, dstid, sensingmediaid);
	}
	return false;
}

void MapRender::setTransfer(bool bTransferval)
{
	m_bTransfer = bTransferval;
/*
    auto itor = m_elementvaos.begin();
    while (itor != m_elementvaos.end())
    {
        if (itor->second->isEmpty())
        {
            itor->second->redrawData(true);
        }
        itor++;
    }

    auto itor2 = m_elementvaosTracking.begin();
    while (itor2 != m_elementvaosTracking.end())
    {
        if (itor2->second->isEmpty())
        {
            itor2->second->redrawData(true);
        }
        itor2++;
    }
*/
	auto textitor = m_textList.begin();
	while (textitor != m_textList.end())
	{
		std::tuple<tagTextChars, DrawElements::E_ELEMENT_TYPES> &textinfo = textitor->second;
		tagTextChars& txtval = std::get<0>(textinfo);
        if (!SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
		{
			if (txtval.bTransfer)
			{
				LAT_LNG curpos{ txtval.latlng.lat, txtval.latlng.lng };
				if (m_bTransfer)
				{
					auto corretgeo = projectionmercator::ProjectionEPSG3857::wgs84_to_gcj02(curpos.lat, curpos.lng);
                    curpos = corretgeo;
				}
				Mercator worldpos = FunctionAssistant::latLng2WebMercator(curpos);
				txtval.m_x = worldpos.x;
				txtval.m_y = worldpos.y;
			}
		}
		else
		{
			LAT_LNG curpos{ txtval.latlng.lat, txtval.latlng.lng };
			if (bTransfer())
			{
				auto corretgeo = projectionmercator::ProjectionEPSG3857::wgs84_to_gcj02(curpos.lat, curpos.lng);
                curpos = corretgeo;
			}
			Mercator worldpos = FunctionAssistant::latLng2WebMercator(curpos);
			txtval.m_x = worldpos.x;
			txtval.m_y = worldpos.y;
		}

		textitor++;
	}
}

