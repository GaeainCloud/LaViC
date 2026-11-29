#include "DrawItem.h"
#include<string>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <QColor>


#include <QOpenGLExtraFunctions>
#include "components/function.h"
#include "ProjectionEPSG3857.h"
#include "maprender.h"
#include "Shader.h"
#include "pickidmanager.h"
#include "settingsconfig.h"
#include "src/OriginalThread.h"
#include "src/OriginalDateTime.h"
#include "easy/profiler.h"
#define OFFSET_SIZE (0.001)

#define QCOLOR_TO_FLMVEC4(COLOR) (glm::vec4(COLOR.red()/255.0F, COLOR.green()/255.0F, COLOR.blue()/255.0F, COLOR.alpha()/255.0F))

DrawItem::DrawItem(ENUM_TYPE type, GLenum usage, MapRender* _MapRender)
	:m_usage(usage),
	m_vao(0),
	m_vboVertex(0),
#ifdef USING_PRE_VER_COLOR
	m_vboColor(0),
#endif
	m_QOpenGLExtraFunctions(nullptr),
	m_linewidth(LINE_WIDTH_SIZE),
	m_pMapRender(_MapRender),
	m_dispaly_fbo(nullptr)
{
	//#ifdef USING_QT_OPENGL_FUNCTION
	//    initializeOpenGLFunctions();
	//#endif
	m_type = type;
	m_usingVertexNum = 0;
	m_bInitColor = false;
	m_bInitVertex = false;
	m_bInitIndices = false;
	m_usingIndicesNum = 0;

	m_usingVertexUpdate = false;
	m_usingIndicesUpdate = false;

	m_dispaly_fbo = new FrameBuffer(false);

	drawParam(m_mode, m_bSetLineWidth, m_bSetLineSmooth, m_bSetPointSize);

}

DrawItem::~DrawItem()
{
	clear();
	if (m_dispaly_fbo)
	{
		delete m_dispaly_fbo;
	}
}


void DrawItem::initOpenglFunc(QOpenGLExtraFunctions* _pQOpenGLExtraFunctions)
{
	m_dispaly_fbo->initOpenglFunc(_pQOpenGLExtraFunctions);
	m_QOpenGLExtraFunctions = _pQOpenGLExtraFunctions;
	createVbo();
}

void DrawItem::setLineWidth(double scale)
{
	m_linewidth = scale > 2.04 ? 2.04 : scale;
	//    m_linewidth = 80;
}
#ifdef USING_PRE_VER_COLOR
void DrawItem::setColor(GLfloat r, GLfloat g, GLfloat b, GLfloat a)
{
	for (int index = 0; index < m_usingVertexNum; index++)
	{
		m_pclolorsVector[index] = glm::vec4(r, g, b, a);
	}
	this->updateColor();
}
#endif

void DrawItem::setIndices(const std::vector<tagIndex>& indeslist, bool bSelect, float linewidthScale)
{
	EASY_FUNCTION(profiler::colors::Navy)
		if (m_pIndicesVector.empty() && indeslist.empty())
		{
			return;
		}

	int offset = m_usingVertexNum;

	for (auto it : indeslist)
	{
		tagIndex indextmp = it;
		indextmp.m_a += offset;
		indextmp.m_b += offset;
		indextmp.m_c += offset;

		tagIndex val{ indextmp.m_a, indextmp.m_b, indextmp.m_c };
		if (m_usingIndicesNum < m_pIndicesVector.size())
		{
			m_pIndicesVector[m_usingIndicesNum] = val;
		}
		else
		{
			m_pIndicesVector.push_back(val);
		}
		m_usingIndicesNum++;

		m_usingIndicesUpdate = true;
	}
	setCurrentSegmentVertexIndicesEnd(bSelect, linewidthScale);
}

void DrawItem::setVertex(const std::vector<LAT_LNG>& pots, const glm::vec4& cl, bool bSelect, float linewidthScale, bool bNeedTrans84GC)
{
	EASY_FUNCTION(profiler::colors::Navy)
    for (int index = 0; index < pots.size(); index++)
    {
        LAT_LNG pos{ pots.at(index).lat, pots.at(index).lng };
        if (!SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
        {
            if (bNeedTrans84GC && m_pMapRender->bTransfer())
            {
                auto corretgeo = projectionmercator::ProjectionEPSG3857::wgs84_to_gcj02(pos.lat, pos.lng);
                pos = LAT_LNG{ corretgeo.lat, corretgeo.lng };
            }
        }
        else
        {
            if (m_pMapRender->bTransfer())
            {
                auto corretgeo = projectionmercator::ProjectionEPSG3857::wgs84_to_gcj02(pos.lat, pos.lng);
                pos = LAT_LNG{ corretgeo.lat, corretgeo.lng };
            }
        }
        Mercator mertmp = FunctionAssistant::latLng2WebMercator(pos);
        auto  mer1 = m_pMapRender->worldToScreenF(mertmp);
        this->updatePt(glm::dvec3(mer1.x(), mer1.y(), 0), cl);
    }
    setCurrentSegmentVertexIndexEnd(bSelect, linewidthScale, cl);
}

void DrawItem::setVertex_ex(const std::vector<glm::dvec3> &pots, const glm::vec4 &cl, bool bSelect, float linewidthScale, bool bNeedTrans84GC)
{
    EASY_FUNCTION(profiler::colors::Navy)
    m_pVerticesVector.insert(m_pVerticesVector.begin()+m_usingVertexNum, pots.begin(), pots.end());
    for (int index = 0; index < pots.size(); index++)
    {
#ifdef USING_PRE_VER_COLOR
        if (m_usingVertexNum < m_pclolorsVector.size())
        {
            m_pclolorsVector[m_usingVertexNum] = cl;
        }
        else
        {
            m_pclolorsVector.push_back(cl);
        }
#endif
        m_usingVertexNum++;
    }

    m_usingVertexUpdate = true;

    setCurrentSegmentVertexIndexEnd(bSelect, linewidthScale, cl);
}

void DrawItem::updateVertex()
{
	EASY_FUNCTION(profiler::colors::Navy)
		m_QOpenGLExtraFunctions->glBindBuffer(GL_ARRAY_BUFFER, m_vboVertex); // 绑定顶点数据缓存空间
	if (!m_bInitVertex)
	{
		//		glm::dvec3
		m_QOpenGLExtraFunctions->glBufferData(GL_ARRAY_BUFFER, sizeof(glm::dvec3) * m_usingVertexNum, m_pVerticesVector.data(), m_usage);
		m_QOpenGLExtraFunctions->glVertexAttribPointer(0, sizeof(glm::dvec3) / sizeof(double), GL_DOUBLE, GL_FALSE, sizeof(glm::dvec3) / sizeof(double) * sizeof(double), (void*)0);
		m_bInitVertex = true;
	}
	else
	{
		//m_QOpenGLExtraFunctions->glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(glm::dvec3) * m_usingNum, m_pVerticesVector.data()); // Be sure to use glBufferSubData and not glBufferData
		m_QOpenGLExtraFunctions->glBufferData(GL_ARRAY_BUFFER, sizeof(glm::dvec3) * m_usingVertexNum, m_pVerticesVector.data(), m_usage);
	}
	m_QOpenGLExtraFunctions->glBindBuffer(GL_ARRAY_BUFFER, 0);
}

#ifdef USING_PRE_VER_COLOR
void DrawItem::updateColor()
{
    EASY_FUNCTION(profiler::colors::Navy)
	m_QOpenGLExtraFunctions->glBindBuffer(GL_ARRAY_BUFFER, m_vboColor); // 绑定顶点数据缓存空间
	if (!m_bInitColor)
	{
		m_QOpenGLExtraFunctions->glBufferData(GL_ARRAY_BUFFER, sizeof(glm::vec4) * m_usingVertexNum, m_pclolorsVector.data(), m_usage);
		m_QOpenGLExtraFunctions->glVertexAttribPointer(0, sizeof(glm::vec4) / sizeof(GLfloat), GL_FLOAT, GL_FALSE, sizeof(glm::vec4) / sizeof(GLfloat) * sizeof(GLfloat), (void*)0);
		m_bInitColor = true;
	}
	else
	{
		//		m_QOpenGLExtraFunctions->glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(tagColors) * m_usingNum, m_pclolorsVector.data()); // Be sure to use glBufferSubData and not glBufferData

		m_QOpenGLExtraFunctions->glBufferData(GL_ARRAY_BUFFER, sizeof(glm::vec4) * m_usingVertexNum, m_pclolorsVector.data(), m_usage);
	}
	m_QOpenGLExtraFunctions->glBindBuffer(GL_ARRAY_BUFFER, 0);
}
#endif


void DrawItem::updateIndices()
{
	m_QOpenGLExtraFunctions->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_eboIndices); // 绑定顶点数据缓存空间
	if (!m_bInitIndices)
	{
		m_QOpenGLExtraFunctions->glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(tagIndex) * m_usingIndicesNum, m_pIndicesVector.data(), m_usage);
		m_QOpenGLExtraFunctions->glVertexAttribPointer(0, sizeof(tagIndex) / sizeof(unsigned int), GL_FLOAT, GL_FALSE, sizeof(tagIndex) / sizeof(unsigned int) * sizeof(unsigned int), (void*)0);
		m_bInitIndices = true;
	}
	else
	{
		//		m_QOpenGLExtraFunctions->glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(tagColors) * m_usingNum, m_pclolorsVector.data()); // Be sure to use glBufferSubData and not glBufferData

		m_QOpenGLExtraFunctions->glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(tagIndex) * m_usingIndicesNum, m_pIndicesVector.data(), m_usage);
	}
	m_QOpenGLExtraFunctions->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

void DrawItem::createVbo()
{
	// 创建VBO
	m_QOpenGLExtraFunctions->glGenBuffers(1, &m_vboVertex); // 创建顶点和颜色的VBO
#ifdef USING_PRE_VER_COLOR
	m_QOpenGLExtraFunctions->glGenBuffers(1, &m_vboColor);
#endif
	m_QOpenGLExtraFunctions->glGenBuffers(1, &m_eboIndices);


	// 创建VAO和绑定VAO，这代表解绑这钱所有数据都会存到这个VAO中
	m_QOpenGLExtraFunctions->glGenVertexArrays(1, &m_vao);
	m_QOpenGLExtraFunctions->glBindVertexArray(m_vao);

	// 提交数据
	/* 顶点VBO */
	m_QOpenGLExtraFunctions->glBindBuffer(GL_ARRAY_BUFFER, m_vboVertex); // 绑定顶点数据缓存空间
	m_QOpenGLExtraFunctions->glBufferData(GL_ARRAY_BUFFER, sizeof(glm::dvec3) * m_usingVertexNum, nullptr, m_usage);
	// 解析VBO中的数据
	m_QOpenGLExtraFunctions->glVertexAttribPointer(0, sizeof(glm::dvec3) / sizeof(double), GL_DOUBLE, GL_FALSE, sizeof(glm::dvec3) / sizeof(double) * sizeof(double), (void*)0);
	// 启用顶点属性==>即着色器中(location=0)的顶点属性
	m_QOpenGLExtraFunctions->glEnableVertexAttribArray(0);

#ifdef USING_PRE_VER_COLOR
	//解绑第一个VBO
	m_QOpenGLExtraFunctions->glBindBuffer(GL_ARRAY_BUFFER, 0);
	/* 颜色VBO */
	m_QOpenGLExtraFunctions->glBindBuffer(GL_ARRAY_BUFFER, m_vboColor);// 绑定顶点数据缓存空间
	m_QOpenGLExtraFunctions->glBufferData(GL_ARRAY_BUFFER, sizeof(glm::vec4) * m_usingVertexNum, nullptr, m_usage);

	// 解析VBO中的数据
	m_QOpenGLExtraFunctions->glVertexAttribPointer(1, sizeof(glm::vec4) / sizeof(GLfloat), GL_FLOAT, GL_FALSE, sizeof(glm::vec4) / sizeof(GLfloat) * sizeof(GLfloat), (void*)0);
	// 启用顶点属性==>即着色器中(location=1)的顶点属性
	m_QOpenGLExtraFunctions->glEnableVertexAttribArray(1);
#endif

	// 解绑VBO==>因为已经将数据发送到显卡了，所以可以安全的解绑
	m_QOpenGLExtraFunctions->glBindBuffer(GL_ARRAY_BUFFER, 0);
	/* 索引VBO */
	m_QOpenGLExtraFunctions->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_eboIndices);// 绑定顶点数据缓存空间
	m_QOpenGLExtraFunctions->glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(tagIndex) * m_usingIndicesNum, nullptr, m_usage);

	// 解析VBO中的数据
	m_QOpenGLExtraFunctions->glVertexAttribPointer(2, sizeof(tagIndex) / sizeof(unsigned int), GL_FLOAT, GL_FALSE, sizeof(tagIndex) / sizeof(unsigned int) * sizeof(unsigned int), (void*)0);
	// 启用顶点属性==>即着色器中(location=1)的顶点属性
	m_QOpenGLExtraFunctions->glEnableVertexAttribArray(2);


	m_QOpenGLExtraFunctions->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);// 绑定顶点数据缓存空间
	// 解绑VAO
	m_QOpenGLExtraFunctions->glBindVertexArray(0);
}


void DrawItem::drawItems(Shader* pshader, GLuint  ubouniform, glm::mat4 ProjectionMatrix, glm::mat4 ViewMatrix)
{
	if (pshader)
	{
		pshader->use();
	}
	if (m_usingVertexUpdate)
	{
		m_usingVertexUpdate = false;
		updateVertex();
#ifdef USING_PRE_VER_COLOR
		updateColor();
#endif
	}

	if (m_usingIndicesUpdate)
	{
		m_usingIndicesUpdate = false;
		updateIndices();
	}

	for (auto itemIndex : m_modelMatrixListVertex.keys())
	{
		const glm::mat4& ModelMatrix = m_modelMatrixList.at(itemIndex);
		m_QOpenGLExtraFunctions->glBindBuffer(GL_UNIFORM_BUFFER, ubouniform);
		m_QOpenGLExtraFunctions->glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(glm::mat4), &ProjectionMatrix[0][0]);
		m_QOpenGLExtraFunctions->glBufferSubData(GL_UNIFORM_BUFFER, sizeof(glm::mat4), sizeof(glm::mat4), &ViewMatrix[0][0]);
		m_QOpenGLExtraFunctions->glBufferSubData(GL_UNIFORM_BUFFER, 2 * sizeof(glm::mat4), sizeof(glm::mat4), &ModelMatrix[0][0]);
		m_QOpenGLExtraFunctions->glBindBuffer(GL_UNIFORM_BUFFER, 0);

		if (!m_pIndicesVector.empty())
		{
			drawEleIndices(pshader, m_modelMatrixListVertex.value(itemIndex).s_i_index, m_modelMatrixListVertex.value(itemIndex).i_count, m_modelMatrixListVertex.value(itemIndex).bSelect, m_modelMatrixListVertex.value(itemIndex).linewidthscale);
		}
		else
		{
			drawEle(pshader, m_modelMatrixListVertex.value(itemIndex).s_v_index, m_modelMatrixListVertex.value(itemIndex).v_count, m_modelMatrixListVertex.value(itemIndex).bSelect, m_modelMatrixListVertex.value(itemIndex).linewidthscale);
		}
	}
	if (pshader)
	{
        pshader->unuse();
    }
}

void DrawItem::updateProjRect(Shader* pshader,const QRectF &_projRect, const int &_width, const int &_height)
{

    pshader->use();
    pshader->setVec4("projRect",glm::vec4(_projRect.left(), _projRect.top(), _projRect.width(), _projRect.height()));
    pshader->setVec2("screenSize",glm::vec2(_width, _height));
    pshader->setVec2("pixel",glm::vec2((double)_projRect.width() / (double)_width, (double)_projRect.height() / (double)_height));

    pshader->unuse();
//    std::cout<<"---------------------"<< _projRect.left()<<" "<< _projRect.top()<<" "<< _projRect.width()<<" "<< _projRect.height()<<" "<<_width<<" "<<_height<<" \n";
}

void DrawItem::drawMatrix(Shader* pshader,GLuint ubouniform, glm::mat4 ProjectionMatrix, glm::mat4 ViewMatrix, glm::mat4 ModelMatrix)
{
    pshader->use();
    EASY_FUNCTION(profiler::colors::Navy)
    m_QOpenGLExtraFunctions->glBindBuffer(GL_UNIFORM_BUFFER, ubouniform);
    m_QOpenGLExtraFunctions->glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(glm::mat4), &ProjectionMatrix[0][0]);
    m_QOpenGLExtraFunctions->glBufferSubData(GL_UNIFORM_BUFFER, sizeof(glm::mat4), sizeof(glm::mat4), &ViewMatrix[0][0]);
    m_QOpenGLExtraFunctions->glBufferSubData(GL_UNIFORM_BUFFER, 2 * sizeof(glm::mat4), sizeof(glm::mat4), &ModelMatrix[0][0]);
    m_QOpenGLExtraFunctions->glBindBuffer(GL_UNIFORM_BUFFER, 0);
    pshader->unuse();
}

void DrawItem::drawItems(Shader* pshader, GLuint ubouniform, glm::mat4 ProjectionMatrix, glm::mat4 ViewMatrix, glm::mat4 ModelMatrix)
{
	EASY_FUNCTION(profiler::colors::Navy)
		//if (m_dispaly_fbo)
		//{
		//	m_dispaly_fbo->begin();
		//	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT); //清除屏幕和深度缓存
		//}

    if (pshader)
    {
        pshader->use();
    }
	if (m_usingVertexUpdate)
	{
		m_usingVertexUpdate = false;
		updateVertex();
#ifdef USING_PRE_VER_COLOR
		updateColor();
#endif
	}

	if (m_usingIndicesUpdate)
    {
        m_usingIndicesUpdate = false;
		updateIndices();
	}
//    drawMatrix(ubouniform, ProjectionMatrix, ViewMatrix, ModelMatrix);

	if (!m_pIndicesVector.empty())
	{
		for (auto itemIndex : m_modelMatrixListVertex.keys())
		{
#ifndef USING_PRE_VER_COLOR
			const auto& cl = m_modelMatrixListVertex.value(itemIndex).cl;
			if (pshader)
			{
				m_QOpenGLExtraFunctions->glUniform4f(m_QOpenGLExtraFunctions->glGetUniformLocation(pshader->program(), "veccolor"), cl.r, cl.g, cl.b, cl.a);
			}
#endif
			drawEleIndices(pshader, m_modelMatrixListVertex.value(itemIndex).s_i_index, m_modelMatrixListVertex.value(itemIndex).i_count, m_modelMatrixListVertex.value(itemIndex).bSelect, m_modelMatrixListVertex.value(itemIndex).linewidthscale);
		}
	}
	else
	{
		for (auto itemIndex : m_modelMatrixListVertex.keys())
		{
#ifndef USING_PRE_VER_COLOR
			const auto& cl = m_modelMatrixListVertex.value(itemIndex).cl;
			if (pshader)
			{
				m_QOpenGLExtraFunctions->glUniform4f(m_QOpenGLExtraFunctions->glGetUniformLocation(pshader->program(), "veccolor"), cl.r, cl.g, cl.b, cl.a);
			}
#endif
			if (pshader)
			{
				switch (m_type)
				{
				case DrawItem::ENUM_TYPE_LINES_MULTI:
				case DrawItem::ENUM_TYPE_LINES_STIPPLE_MULTI:
				case DrawItem::ENUM_TYPE_LINES_STRIP_MULTI:
				case DrawItem::ENUM_TYPE_LINES_LOOP_MULTI:
				{
					//pshader->use();

					float arrowsize = m_linewidth * m_modelMatrixListVertex.value(itemIndex).linewidthscale * 200;

					if (arrowsize > 0.001)
					{
						arrowsize = 0.001;
					}
					if (arrowsize < 0.0005)
					{
						arrowsize = 0.0005;
					}
					if (m_modelMatrixListVertex.value(itemIndex).bSelect)
					{
						arrowsize = 0.0005 * 10;
					}
					else
					{
						//                arrowsize = 0.0005*5;
						arrowsize = 0.0005 * 2;
					}
					m_QOpenGLExtraFunctions->glUniform1f(m_QOpenGLExtraFunctions->glGetUniformLocation(pshader->program(), "arrowSize"), arrowsize);

					//pshader->unuse();
				}
				break;
				default:break;
				}
			}
			drawEle(pshader, m_modelMatrixListVertex.value(itemIndex).s_v_index, m_modelMatrixListVertex.value(itemIndex).v_count, m_modelMatrixListVertex.value(itemIndex).bSelect, m_modelMatrixListVertex.value(itemIndex).linewidthscale);

		}
	}
	if (pshader)
	{
		pshader->unuse();
	}
	//if (m_dispaly_fbo)
	//{
    //	m_dispaly_fbo->end();
    //}
}

void DrawItem::renderFBOToWindow(Shader* mapshader, GLuint ubouniform, glm::mat4 ProjectionMatrix, glm::mat4 ViewMatrix, glm::mat4 ModelMatrix)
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
	m_QOpenGLExtraFunctions->glBindTexture(GL_TEXTURE_2D, m_dispaly_fbo->getTextureid());
	mapshader->setVertexAttribPointer("_position", vertex);
	mapshader->setVertexAttribPointer("_uv", uv);
	m_QOpenGLExtraFunctions->glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

	mapshader->disableVertexAttribArray("_position");
	mapshader->disableVertexAttribArray("_uv");
	mapshader->unuse();
}

void DrawItem::updateDrawInfo(const QHash<uint64_t, drawInfo>& _modelMatrixListVertex,
                              std::vector<glm::dvec3>&& _pVerticesVector,
                              std::vector<glm::vec4>&& _pclolorsVector,
                              std::vector<tagIndex>&& _pIndicesVector)
{
    EASY_FUNCTION(profiler::colors::Navy)
    m_modelMatrixListVertex = _modelMatrixListVertex;

    m_pVerticesVector = std::move(_pVerticesVector);
#ifdef USING_PRE_VER_COLOR
    m_pclolorsVector = std::move(_pclolorsVector);
#endif
    m_pIndicesVector = std::move(_pIndicesVector);

	m_usingVertexNum = m_pVerticesVector.size();
	if (m_usingVertexNum != 0)
	{
		m_usingVertexUpdate = true;
	}

	m_usingIndicesNum = m_pIndicesVector.size();
	if (m_usingIndicesNum != 0)
	{
		m_usingIndicesUpdate = true;
	}
}

void DrawItem::setMapRender(MapRender* _MapRender)
{
	m_pMapRender = _MapRender;
}

void DrawItem::redrawDataWinSize(int w, int h)
{
	m_width = w;
	m_height = h;
	m_dispaly_fbo->resize(w, h);
}

void DrawItem::initdrawDataWinSize(int w, int h)
{
	m_width = w;
	m_height = h;
	m_dispaly_fbo->createFrameBuffer(w, h);
}

void DrawItem::drawEle(Shader* pshader, GLint first, GLsizei count, bool bSelect, float linewidthScale)
{
	EASY_FUNCTION(profiler::colors::Navy)

    m_QOpenGLExtraFunctions->glBindVertexArray(m_vao);


	if (m_bSetLineSmooth)
	{
		glEnable(GL_LINE_SMOOTH);
		glHint(GL_LINE_SMOOTH_HINT, GL_FASTEST);  // Antialias the lines
	}
	if (m_bSetPointSize)
	{
		glPointSize(1.0 * linewidthScale);
	}
	if (m_bSetLineWidth)
	{
		m_QOpenGLExtraFunctions->glLineWidth(bSelect ? m_linewidth * 10 * linewidthScale : m_linewidth * linewidthScale);
	}

	if (ENUM_TYPE_LINES_STIPPLE_MULTI == m_type)
	{
		glEnable(GL_LINE_STIPPLE);						//点画线模式

		int Pattern[7] = {                  //定义了6种线型

			//点线 1000100010001000, 表示实际画线的点，反序后转换成16进制就是0x1111 dotted
			//.  .  .  .  .  .  .  .  .  .  .  .  .  .
			//0x1111,
			0x0101,

			//点划线    1111111111100100  dot dash
			//____ . ____ . _____ . _____. _____
			0x27FF,
			//0x1C47,

			//中心线    1111111111001100  centre line
			//_____ _ _____ _ _____ _ _____ _ _____
			0x33FF,

			//虚线  1111110011111100   dashed
			//____  ____  ____  ____  ____  ____  ____
			0x3F3F,

			//双点划线  1111111100100100  double dot dash
			// ____ . . ____ . . ____ . . ____ . . ____
			0x24FF,

			//三点划线  111111110101010 tri_dot_dash
			// ____ . . ____ . . ____ . . ____ . . ____
			0x55FF,
			0x0F0F
			//
		};
		glLineStipple(1, Pattern[1]);							//dashed（虚线）,type为16位2进制数。0表示实点，1表示虚点
	}
	m_QOpenGLExtraFunctions->glDrawArrays(m_mode, first, count);



	if (ENUM_TYPE_LINES_STIPPLE_MULTI == m_type)
	{
		m_QOpenGLExtraFunctions->glDisable(GL_LINE_STIPPLE);
	}

	if (m_bSetLineSmooth)
	{
		glDisable(GL_LINE_SMOOTH);
	}

	m_QOpenGLExtraFunctions->glBindVertexArray(0);
}

void DrawItem::drawEleIndices(Shader* pshader, GLint first, GLsizei count, bool bSelect, float linewidthScale)
{
	m_QOpenGLExtraFunctions->glBindVertexArray(m_vao);
	drawParam(m_mode, m_bSetLineWidth, m_bSetLineSmooth, m_bSetPointSize);
	if (m_bSetLineSmooth)
	{
		glEnable(GL_LINE_SMOOTH);
		glHint(GL_LINE_SMOOTH_HINT, GL_FASTEST);  // Antialias the lines
	}
	if (m_bSetPointSize)
	{
		glPointSize(1.0 * linewidthScale);
	}
	if (m_bSetLineWidth)
	{
		m_QOpenGLExtraFunctions->glLineWidth(bSelect ? m_linewidth * 10 * linewidthScale : m_linewidth * linewidthScale);
	}


	if (ENUM_TYPE_LINES_STIPPLE_MULTI == m_type)
	{
		glEnable(GL_LINE_STIPPLE);						//点画线模式

		int Pattern[7] = {                  //定义了6种线型

			//点线 1000100010001000, 表示实际画线的点，反序后转换成16进制就是0x1111 dotted
			//.  .  .  .  .  .  .  .  .  .  .  .  .  .
			//0x1111,
			0x0101,

			//点划线    1111111111100100  dot dash
			//____ . ____ . _____ . _____. _____
			0x27FF,
			//0x1C47,

			//中心线    1111111111001100  centre line
			//_____ _ _____ _ _____ _ _____ _ _____
			0x33FF,

			//虚线  1111110011111100   dashed
			//____  ____  ____  ____  ____  ____  ____
			0x3F3F,

			//双点划线  1111111100100100  double dot dash
			// ____ . . ____ . . ____ . . ____ . . ____
			0x24FF,

			//三点划线  111111110101010 tri_dot_dash
			// ____ . . ____ . . ____ . . ____ . . ____
			0x55FF,
			0x0F0F
			//
		};
		glLineStipple(1, Pattern[1]);							//dashed（虚线）,type为16位2进制数。0表示实点，1表示虚点
	}

	m_QOpenGLExtraFunctions->glDrawElements(m_mode, sizeof(tagIndex) / sizeof(unsigned int) * count, GL_UNSIGNED_INT, m_pIndicesVector.data() + first);

	if (ENUM_TYPE_LINES_STIPPLE_MULTI == m_type)
	{
		m_QOpenGLExtraFunctions->glDisable(GL_LINE_STIPPLE);
	}

	if (m_bSetLineSmooth)
	{
		glDisable(GL_LINE_SMOOTH);
	}

	m_QOpenGLExtraFunctions->glBindVertexArray(0);
}

void DrawItem::drawParam(GLenum& mode, bool& bSetLineWidth, bool& bSetLineSmooth, bool& bSetPointSize)
{
	EASY_FUNCTION(profiler::colors::Navy)
		switch (m_type)
		{
		case ENUM_TYPE_POINTS_MULTI:
		{
			bSetPointSize = true;
			bSetLineWidth = true;
			bSetLineSmooth = true;
			mode = GL_POINTS;
		}
		break;
		case ENUM_TYPE_LINES_MULTI:
		{
			bSetLineWidth = true;
			bSetLineSmooth = true;
			mode = GL_LINES;
		}
		break;
		case ENUM_TYPE_LINES_STIPPLE_MULTI:
		{
			bSetLineWidth = true;
			bSetLineSmooth = true;
			mode = GL_LINES;
		}
		break;
		case ENUM_TYPE_LINES_STRIP_MULTI:
		{
			bSetLineWidth = true;
			bSetLineSmooth = true;
			mode = GL_LINE_STRIP;
		}
		break;
		case ENUM_TYPE_LINES_LOOP_MULTI:
		{
			bSetLineWidth = true;
			bSetLineSmooth = true;
			mode = GL_LINE_LOOP;
		}
		break;
		case ENUM_TYPE_TRIGAGLES_MULTI:
		{
			bSetLineWidth = false;
			bSetLineSmooth = false;
			mode = GL_TRIANGLES;
		}
		break;
		case ENUM_TYPE_TRIANGLE_STRIP_MULTI:
		{
			bSetLineWidth = false;
			bSetLineSmooth = false;
			mode = GL_TRIANGLE_STRIP;
		}
		break;

		case ENUM_TYPE_QUADS_MULTI:
		{
			bSetLineWidth = false;
			bSetLineSmooth = false;
			mode = GL_QUADS;
		}
		break;
		case ENUM_TYPE_POLYGON_MULTI:
		{
			bSetLineWidth = false;
			bSetLineSmooth = false;
			mode = GL_TRIANGLE_FAN;
		}
		break;
		case ENUM_TYPE_RADAR:
		{
			bSetLineWidth = true;
			bSetLineSmooth = true;
			mode = GL_TRIANGLE_FAN;
		}
		break;
		}

}

void DrawItem::draw()
{
	drawEle(nullptr, 0, m_usingVertexNum, false, 1.0);
}

void DrawItem::clear()
{
	if (m_vao != 0)
	{
		m_QOpenGLExtraFunctions->glDeleteVertexArrays(1, &m_vao);
	}
	if (m_vboVertex != 0)
	{
		m_QOpenGLExtraFunctions->glDeleteBuffers(1, &m_vboVertex);
	}
#ifdef USING_PRE_VER_COLOR
	if (m_vboColor != 0)
	{
		m_QOpenGLExtraFunctions->glDeleteBuffers(1, &m_vboColor);
	}
#endif
	if (m_eboIndices != 0)
	{
		m_QOpenGLExtraFunctions->glDeleteBuffers(1, &m_eboIndices);
	}
}

void DrawItem::initCount()
{
	m_usingVertexNum = 0;
	m_modelMatrixList.clear();
	m_modelMatrixListVertex.clear();

	//m_pVerticesVector.clear();
	//m_pclolorsVector.clear();
}

uint64_t DrawItem::getCount()
{
	return m_modelMatrixListVertex.size();
}

uint64_t DrawItem::getVertexIndex()
{
	return m_usingVertexNum;
}


uint64_t DrawItem::getIndicesIndex()
{
	EASY_FUNCTION(profiler::colors::Navy)
		return m_usingIndicesNum;
}

void DrawItem::generateSegment()
{
	EASY_FUNCTION(profiler::colors::Navy)
		int matrixIndex = m_modelMatrixList.size() - 1;
	if (matrixIndex == -1)
	{
	}
	if (!m_modelMatrixListVertex.contains(matrixIndex))
	{
		m_modelMatrixListVertex.insert(matrixIndex, drawInfo{ getVertexIndex(), 0, getIndicesIndex(), 0, false, 1.0,glm::vec4(0.0, 0.0, 0.0, 0.0) });
	}
	//	setCurrentSegmentVertexIndexBegin();
	//	setCurrentSegmentVertexIndicesBegin();
}

bool DrawItem::setCurrentSegmentVertexIndexBegin()
{
	int matrixIndex = m_modelMatrixList.size() - 1;
	if (matrixIndex == -1)
	{
		return false;
	}
	if (m_modelMatrixListVertex.contains(matrixIndex))
	{
		auto& vertexIndex = m_modelMatrixListVertex[matrixIndex];
		vertexIndex.s_v_index = getVertexIndex();
		return true;
	}
	return false;
}

bool DrawItem::setCurrentSegmentVertexIndicesBegin()
{
	int matrixIndex = m_modelMatrixList.size() - 1;
	if (matrixIndex == -1)
	{
		return false;
	}
	if (m_modelMatrixListVertex.contains(matrixIndex))
	{
		auto& vertexIndex = m_modelMatrixListVertex[matrixIndex];
		vertexIndex.s_i_index = getIndicesIndex();
		return true;
	}
	return false;
}

bool DrawItem::setCurrentSegmentVertexIndexEnd(bool bSelect, float linewidthScale, const glm::vec4& cl)
{
	EASY_FUNCTION(profiler::colors::Navy)
		int matrixIndex = m_modelMatrixList.size() - 1;
	if (matrixIndex == -1)
	{
		return false;
	}
	if (m_modelMatrixListVertex.contains(matrixIndex))
	{
		auto& vertexIndex = m_modelMatrixListVertex[matrixIndex];
		vertexIndex.v_count = getVertexIndex() - vertexIndex.s_v_index;
		vertexIndex.bSelect = bSelect;
		vertexIndex.linewidthscale = linewidthScale;
		vertexIndex.cl = cl;
		return true;
	}
	return false;
}

bool DrawItem::setCurrentSegmentVertexIndicesEnd(bool bSelect, float linewidthScale)
{
	EASY_FUNCTION(profiler::colors::Navy)
		int matrixIndex = m_modelMatrixList.size() - 1;
	if (matrixIndex == -1)
	{
		return false;
	}
	if (m_modelMatrixListVertex.contains(matrixIndex))
	{
		auto& vertexIndex = m_modelMatrixListVertex[matrixIndex];
		vertexIndex.i_count = getIndicesIndex() - vertexIndex.s_i_index;
		vertexIndex.bSelect = bSelect;
		vertexIndex.linewidthscale = linewidthScale;
		return true;
	}
	return false;
}

void DrawItem::updatePt(const glm::dvec3& pt, const glm::vec4& cl)
{
	if (m_usingVertexNum < m_pVerticesVector.size())
	{
		m_pVerticesVector[m_usingVertexNum] = pt;
	}
	else
	{
		m_pVerticesVector.push_back(pt);
	}
#ifdef USING_PRE_VER_COLOR

	if (m_usingVertexNum < m_pclolorsVector.size())
	{
		m_pclolorsVector[m_usingVertexNum] = cl;
	}
	else
	{
		m_pclolorsVector.push_back(cl);
	}
#endif

	m_usingVertexNum++;
	m_usingVertexUpdate = true;
	//	updateMatrixMap();
}

void DrawItem::addSegmentModelMatrix(glm::mat4 modelMatrix)
{
	EASY_FUNCTION(profiler::colors::Navy)
		m_modelMatrixList.append(modelMatrix);
	generateSegment();
}



DrawElements::DrawElements(DrawItem::ENUM_TYPE drawType, GLenum usage, MapRender* _MapRender)
	:m_pDrawElement(new DrawItem(drawType, usage, _MapRender))
	, m_QOpenGLExtraFunctions(nullptr)
	, m_drawType(drawType)
	, m_pMapRender(_MapRender)
{
    m_pRenderDataDealThread = new stdutils::OriThread(std::bind(&DrawElements::thread_callback_Loop, this, std::placeholders::_1), this);

    if (m_pRenderDataDealThread)
    {
        m_pRenderDataDealThread->start();
    }

}

DrawElements::~DrawElements()
{
	if (m_pDrawElement)
	{
		delete m_pDrawElement;
	}

    if (m_pRenderDataDealThread)
    {
        delete m_pRenderDataDealThread;
        m_pRenderDataDealThread = nullptr;
    }
}

void DrawElements::initOpenglFunc(QOpenGLExtraFunctions* _pQOpenGLExtraFunctions)
{
	m_QOpenGLExtraFunctions = _pQOpenGLExtraFunctions;
	m_pDrawElement->initOpenglFunc(_pQOpenGLExtraFunctions);
}

void DrawElements::updateElementIndexAndData(uint64_t id, const std::vector<tagIndex>& indices, std::vector<LAT_LNG>& pts, const QColor& _cl, E_ELEMENT_TYPE elementType, bool bSelect, float linewidthScale, bool bNeedTrans84GC)
{
#ifdef RECORD_MERCATOR_POLYGONGEOLIST
    std::vector<glm::dvec3> _mercator_polygongeolist = parseListToMercator(pts, bNeedTrans84GC);
#endif
    {
        QWriteLocker locker(&m_data_mutex);
        auto itor = m_data.find(id);
        if (itor != m_data.end())
        {
            itor->second._polygongeolist =  /*std::move*/(pts);
            itor->second._polygongeoindexlist = indices;
            itor->second.cl = QCOLOR_TO_FLMVEC4(_cl);
            itor->second.elementType = elementType;
            itor->second.bUpdateRedredraw = true;
            itor->second.bSelect = bSelect;
            itor->second.linewidthScale = linewidthScale;
#ifdef RECORD_MERCATOR_POLYGONGEOLIST
            itor->second.m_mercator_polygongeolist = std::move(_mercator_polygongeolist);
#endif
            itor->second.bReParse = false;
        }
        else
        {
            if (m_pMapRender->eRenderMode() == MapRender::E_RENDER_MODE_SELECT || m_pMapRender->eRenderMode() == MapRender::E_RENDER_MODE_SELECT_PATH)
            {
                PickIdManager::getInstance().appendId(EVENT_KEY_TYPE{ id, id, id }, PickIdManager::E_ITEM_TYPE_NORMAL);
            }
            GEMOTRY_DATD newitem{/*std::move*/(pts), indices, QCOLOR_TO_FLMVEC4(_cl), elementType, true, bSelect, bNeedTrans84GC, linewidthScale, 0 ,true};
#ifdef RECORD_MERCATOR_POLYGONGEOLIST
            newitem.m_mercator_polygongeolist = std::move(_mercator_polygongeolist);
#endif
            newitem.bReParse = false;
            m_data.insert(std::make_pair(id, std::move(newitem)));
        }
    }
}
void DrawElements::updateItemVisiable(const uint64_t& id, bool bVisiable)
{
	QWriteLocker locker(&m_data_mutex);
	auto itor = m_data.find(id);
	if (itor != m_data.end())
	{
		itor->second.bVisiable = bVisiable;
	}
}


void DrawElements::updatePairElementVisiable(uint64_t srcid, uint64_t dstid, uint64_t sensingmediaid, bool bVisiable)
{
	QWriteLocker locker(&m_pairdata_mutex);

	EVENT_KEY_TYPE pairkey = EVENT_KEY_TYPE{ srcid, dstid, sensingmediaid };
	auto itor = m_pairdata.find(pairkey);
	if (itor != m_pairdata.end())
	{
		itor->second.bVisiable = bVisiable;
	}
}


void DrawElements::appendItem(uint64_t id, const std::vector<LAT_LNG>& pots, const QColor& _cl, E_ELEMENT_TYPE elementType, bool bSelect, float linewidthScale, bool bNeedTrans84GC)
{
#ifdef RECORD_MERCATOR_POLYGONGEOLIST
    std::vector<glm::dvec3> _mercator_polygongeolist = parseListToMercator(pots, bNeedTrans84GC);
#endif
    {
        QWriteLocker locker(&m_data_mutex);
        auto itor = m_data.find(id);
        if (itor != m_data.end())
        {
            itor->second._polygongeolist.insert(itor->second._polygongeolist.end(),pots.begin(), pots.end());
            itor->second._polygongeoindexlist.clear();
            itor->second.cl = QCOLOR_TO_FLMVEC4(_cl);
            itor->second.elementType = elementType;
            itor->second.bUpdateRedredraw = true;
            itor->second.bSelect = bSelect;
            itor->second.linewidthScale = linewidthScale;
#ifdef RECORD_MERCATOR_POLYGONGEOLIST
            itor->second.m_mercator_polygongeolist.insert(itor->second.m_mercator_polygongeolist.end(), _mercator_polygongeolist.begin(), _mercator_polygongeolist.end());
#endif
            itor->second.bReParse = false;
        }
        else
        {
            if (m_pMapRender->eRenderMode() == MapRender::E_RENDER_MODE_SELECT || m_pMapRender->eRenderMode() == MapRender::E_RENDER_MODE_SELECT_PATH)
            {
                PickIdManager::getInstance().appendId(EVENT_KEY_TYPE{ id, id, id }, PickIdManager::E_ITEM_TYPE_NORMAL);
            }
            GEMOTRY_DATD newitem{/*std::move*/(pots), std::vector<tagIndex>(), QCOLOR_TO_FLMVEC4(_cl), elementType, true, bSelect, bNeedTrans84GC, linewidthScale, 0 };
#ifdef RECORD_MERCATOR_POLYGONGEOLIST
            newitem.m_mercator_polygongeolist = std::move(_mercator_polygongeolist);
#endif
            newitem.bReParse = false;
            m_data.insert(std::make_pair(id, std::move(newitem)));
        }
    }
}

void DrawElements::updateItem(uint64_t id, const std::vector<LAT_LNG>& pots, const QColor& _cl, E_ELEMENT_TYPE elementType, bool bSelect, float linewidthScale, bool bNeedTrans84GC)
{
#ifdef RECORD_MERCATOR_POLYGONGEOLIST
    std::vector<glm::dvec3> _mercator_polygongeolist = parseListToMercator(pots, bNeedTrans84GC);
#endif
    {
        QWriteLocker locker(&m_data_mutex);
        auto itor = m_data.find(id);
        if (itor != m_data.end())
        {
            itor->second._polygongeolist =  /*std::move*/(pots);
            itor->second._polygongeoindexlist.clear();
            itor->second.cl = QCOLOR_TO_FLMVEC4(_cl);
            itor->second.elementType = elementType;
            itor->second.bUpdateRedredraw = true;
            itor->second.bSelect = bSelect;
            itor->second.linewidthScale = linewidthScale;
#ifdef RECORD_MERCATOR_POLYGONGEOLIST
            itor->second.m_mercator_polygongeolist = std::move(_mercator_polygongeolist);
#endif
            itor->second.bReParse = false;
        }
        else
        {
            if (m_pMapRender->eRenderMode() == MapRender::E_RENDER_MODE_SELECT || m_pMapRender->eRenderMode() == MapRender::E_RENDER_MODE_SELECT_PATH)
            {
                PickIdManager::getInstance().appendId(EVENT_KEY_TYPE{ id, id, id }, PickIdManager::E_ITEM_TYPE_NORMAL);
            }
            GEMOTRY_DATD newitem{/*std::move*/(pots), std::vector<tagIndex>(), QCOLOR_TO_FLMVEC4(_cl), elementType, true, bSelect, bNeedTrans84GC, linewidthScale ,0 ,true};
#ifdef RECORD_MERCATOR_POLYGONGEOLIST
            newitem.m_mercator_polygongeolist = std::move(_mercator_polygongeolist);
#endif
            newitem.bReParse = false;
            m_data.insert(std::make_pair(id, std::move(newitem)));
        }
    }
}



void DrawElements::updateItemRadar(uint64_t id, const std::vector<LAT_LNG>& pots, const QColor& _cl, const double& startangle, const double& spanangle, const double& rotationSpeed, E_ELEMENT_TYPE elementType, bool bSelect, float linewidthScale, bool bNeedTrans84GC)
{
#ifdef RECORD_MERCATOR_POLYGONGEOLIST
    std::vector<glm::dvec3> _mercator_polygongeolist = parseListToMercator(pots, bNeedTrans84GC);
#endif
    {
        QWriteLocker locker(&m_data_mutex);
        auto itor = m_data.find(id);
        if (itor != m_data.end())
        {
            itor->second._polygongeolist =  /*std::move*/(pots);
            itor->second._polygongeoindexlist.clear();
            itor->second.cl = QCOLOR_TO_FLMVEC4(_cl);
            itor->second.elementType = elementType;
            itor->second.bUpdateRedredraw = true;
            itor->second.bSelect = bSelect;
            itor->second.linewidthScale = linewidthScale;

            itor->second.startangle = startangle;
            itor->second.spanangle = spanangle;
            itor->second.rotationSpeed = rotationSpeed;
            //		itor->second.rotationAngle = 0;
            //		itor->second.bPositive = true;
#ifdef RECORD_MERCATOR_POLYGONGEOLIST
            itor->second.m_mercator_polygongeolist = std::move(_mercator_polygongeolist);
#endif
            itor->second.bReParse = false;
        }
        else
        {
            if (m_pMapRender->eRenderMode() == MapRender::E_RENDER_MODE_SELECT || m_pMapRender->eRenderMode() == MapRender::E_RENDER_MODE_SELECT_PATH)
            {
                PickIdManager::getInstance().appendId(EVENT_KEY_TYPE{ id, id, id }, PickIdManager::E_ITEM_TYPE_NORMAL);
            }
            GEMOTRY_DATD newitem{/*std::move*/(pots), std::vector<tagIndex>(), QCOLOR_TO_FLMVEC4(_cl), elementType, true, bSelect, bNeedTrans84GC, linewidthScale ,0 ,true };
            newitem.startangle = startangle;
            newitem.spanangle = spanangle;
            newitem.rotationSpeed = rotationSpeed;
            newitem.rotationAngle = 0;
            newitem.bPositive = true;
#ifdef RECORD_MERCATOR_POLYGONGEOLIST
            newitem.m_mercator_polygongeolist = std::move(_mercator_polygongeolist);
#endif
            newitem.bReParse = false;

            m_data.insert(std::make_pair(id, std::move(newitem)));
        }
    }
}


void DrawElements::updateItemColor(uint64_t id, const QColor& _cl)
{
    QWriteLocker locker(&m_data_mutex);
	auto itor = m_data.find(id);
	if (itor != m_data.end())
	{
		itor->second.cl = QCOLOR_TO_FLMVEC4(_cl);
	}
}

void DrawElements::updateElementSelect(uint64_t id, bool bSelect, bool bClearOld)
{
    QWriteLocker locker(&m_data_mutex);
	if (bClearOld)
	{
		auto itor0 = std::find_if(m_data.begin(),
			m_data.end(),
			[&](const std::unordered_map<uint64_t, GEMOTRY_DATD>::value_type& vt) {
			return vt.second.bSelect && vt.first != id;
		});
		if (itor0 != m_data.end())
		{
			itor0->second.bSelect = false;
		}
	}

	auto itor = m_data.find(id);
	if (itor != m_data.end())
	{
		itor->second.bSelect = bSelect;
	}
}

void DrawElements::updatePairElementColor(uint64_t srcid, uint64_t dstid, uint64_t sensingmediaid, const QColor& _cl)
{
    QWriteLocker locker(&m_pairdata_mutex);

	EVENT_KEY_TYPE pairkey = EVENT_KEY_TYPE{ srcid, dstid, sensingmediaid };
	auto itor = m_pairdata.find(pairkey);
	if (itor != m_pairdata.end())
	{
		itor->second.cl = QCOLOR_TO_FLMVEC4(_cl);
	}
}

void DrawElements::updatePairElementSelect(uint64_t srcid, uint64_t dstid, uint64_t sensingmediaid, bool bSelect, bool bClearOld)
{
    QWriteLocker locker(&m_pairdata_mutex);
	EVENT_KEY_TYPE pairkey = EVENT_KEY_TYPE{ srcid, dstid, sensingmediaid };

	if (bClearOld)
	{
		auto itor0 = std::find_if(m_pairdata.begin(),
			m_pairdata.end(),
			[&](const std::unordered_map<EVENT_KEY_TYPE, GEMOTRY_DATD>::value_type& vt) {
			return  vt.second.bSelect &&
				vt.first.sensorid != srcid &&
				vt.first.entityid != dstid &&
				vt.first.sensingmediaid != sensingmediaid;
		});
		if (itor0 != m_pairdata.end())
		{
			itor0->second.bSelect = false;
		}
	}

	auto itor = m_pairdata.find(pairkey);
	if (itor != m_pairdata.end())
	{
		itor->second.bSelect = bSelect;
	}
}

void DrawElements::clear_Items()
{
	QWriteLocker locker(&m_data_mutex);
	m_data.clear();
	if (m_data.empty())
	{
		m_pDrawElement->initCount();
	}
}

void DrawElements::clearItem(uint64_t id)
{
    QWriteLocker locker(&m_data_mutex);
	auto itor = m_data.find(id);
	if (itor != m_data.end())
	{
		m_data.erase(itor);
	}
	if (m_data.empty())
	{
		m_pDrawElement->initCount();
	}
}

bool DrawElements::isContainsItem(uint64_t id)
{
    QWriteLocker locker(&m_data_mutex);
	auto itor = m_data.find(id);
	if (itor != m_data.end())
	{
		return true;
	}
	return false;
}

bool DrawElements::isContainsPair(uint64_t srcid, uint64_t dstid, uint64_t sensingmediaid)
{
    QWriteLocker locker(&m_pairdata_mutex);
	EVENT_KEY_TYPE pairkey = EVENT_KEY_TYPE{ srcid, dstid, sensingmediaid };
	auto itor = m_pairdata.find(pairkey);
	if (itor != m_pairdata.end())
	{
		return true;
	}
	return false;
}

void DrawElements::updatePairItem(uint64_t srcid, uint64_t dstid, uint64_t sensingmediaid, std::vector<LAT_LNG>& pots, const QColor& _cl, E_ELEMENT_TYPE elementType, bool bentityisSensorProprety, bool bSelect, float linewidthScale, bool bNeedTrans84GC)
{
    QWriteLocker locker(&m_pairdata_mutex);
	bentityisSensorProprety = false;
	if (bentityisSensorProprety)
	{
		EVENT_KEY_TYPE srcid_dstid_pairkey = EVENT_KEY_TYPE{ srcid, dstid, sensingmediaid };
		EVENT_KEY_TYPE dstid_srcid_pairkey = EVENT_KEY_TYPE{ dstid, srcid, sensingmediaid };

		int offset = 0;
		auto srcid_dstid_itor = m_pairdata.find(srcid_dstid_pairkey);
		auto dstid_srcid_itor = m_pairdata.find(dstid_srcid_pairkey);
		//自己(正向 a->b) 和 反向(b->a) 均不存在

		if (srcid_dstid_itor == m_pairdata.end() && dstid_srcid_itor == m_pairdata.end())
		{
			offset = -1;
		}
		//自己(正向 a->b)不存在 和 反向(b->a) 存在
		else if ((srcid_dstid_itor == m_pairdata.end() && dstid_srcid_itor != m_pairdata.end()))
		{
			offset = 1;
		}
		else if ((srcid_dstid_itor != m_pairdata.end() && dstid_srcid_itor != m_pairdata.end()))
		{
			srcid_dstid_itor->second.offset = 0xFF;
			dstid_srcid_itor->second.offset = 0xFF;
		}

		auto itor = m_pairdata.find(srcid_dstid_pairkey);
		if (itor != m_pairdata.end())
		{
			int& posoffset = itor->second.offset;

			itor->second._polygongeolist.clear();
			itor->second._polygongeolist.reserve(pots.size() + 2);
			itor->second._polygongeolist.push_back(pots.at(0));
			if ((posoffset == 1) || (posoffset == -1))
			{
				for (int index = 0; index < pots.size(); index++)
				{
					itor->second._polygongeolist.push_back(LAT_LNG{ pots[index].lat + OFFSET_SIZE * posoffset, pots[index].lng + OFFSET_SIZE * posoffset });
				}
			}
			itor->second._polygongeolist.push_back(pots.at(1));
#ifdef RECORD_MERCATOR_POLYGONGEOLIST
            itor->second.m_mercator_polygongeolist = parseListToMercator(itor->second._polygongeolist, bNeedTrans84GC);
#endif
            itor->second.bReParse = false;
			itor->second._polygongeoindexlist.clear();
			QColor cl = _cl;
			if (posoffset == 1)
			{
				cl = QColor(0, 255, 0, 255);
			}
			else if (posoffset == -1)
			{
				cl = QColor(255, 0, 0, 255);
			}
			itor->second.cl = QCOLOR_TO_FLMVEC4(cl);
			itor->second.elementType = elementType;
			itor->second.bUpdateRedredraw = true;
			itor->second.bSelect = bSelect;
			itor->second.bNeedTrans84GC = bNeedTrans84GC;
			itor->second.linewidthScale = linewidthScale;
		}
		else
		{
			std::vector<LAT_LNG> _polygongeolist;
			if (offset != 0xFF)
			{
				_polygongeolist.reserve(pots.size() + 2);
				_polygongeolist.push_back(pots.at(0));
				if ((offset == 1) || (offset == -1))
				{
					for (int index = 0; index < pots.size(); index++)
					{
						_polygongeolist.push_back(LAT_LNG{ pots[index].lat + 0.002 * offset, pots[index].lng + 0.002 * offset });
					}
				}
				_polygongeolist.push_back(pots.at(1));
			}

			QColor cl = _cl;
			if (offset == 1)
			{
				cl = QColor(0, 255, 0, 255);
			}
			else if (offset == -1)
			{
				cl = QColor(255, 0, 0, 255);
			}
			if (m_pMapRender->eRenderMode() == MapRender::E_RENDER_MODE_SELECT || m_pMapRender->eRenderMode() == MapRender::E_RENDER_MODE_SELECT_PATH)
			{
				PickIdManager::getInstance().appendId(srcid_dstid_pairkey, PickIdManager::E_ITEM_TYPE_PAIR);
			}
			GEMOTRY_DATD newitem{ std::move(_polygongeolist), std::vector<tagIndex>(), QCOLOR_TO_FLMVEC4(_cl), elementType, true, bSelect, bNeedTrans84GC, linewidthScale, offset ,true };
			m_pairdata.insert(std::make_pair(srcid_dstid_pairkey, std::move(newitem)));
		}
		//updateVectors(srcid_dstid_pairkey, m_pairdata.at(srcid_dstid_pairkey));
	}
	else
    {
#ifdef RECORD_MERCATOR_POLYGONGEOLIST
        std::vector<glm::dvec3> _mercator_polygongeolist = parseListToMercator(pots, bNeedTrans84GC);
#endif
		EVENT_KEY_TYPE pairkey = EVENT_KEY_TYPE{ srcid, dstid, sensingmediaid };
		auto itor = m_pairdata.find(pairkey);
		if (itor != m_pairdata.end())
		{
			itor->second._polygongeolist = /*std::move*/(pots);
			itor->second._polygongeoindexlist.clear();
			itor->second.cl = QCOLOR_TO_FLMVEC4(_cl);
			itor->second.elementType = elementType;
			itor->second.bUpdateRedredraw = true;
			itor->second.offset = 0;
			itor->second.bSelect = bSelect;
			itor->second.bNeedTrans84GC = bNeedTrans84GC;
			itor->second.linewidthScale = linewidthScale;
#ifdef RECORD_MERCATOR_POLYGONGEOLIST
            itor->second.m_mercator_polygongeolist = std::move(_mercator_polygongeolist);
#endif
            itor->second.bReParse = false;
		}
		else
		{
			if (m_pMapRender->eRenderMode() == MapRender::E_RENDER_MODE_SELECT || m_pMapRender->eRenderMode() == MapRender::E_RENDER_MODE_SELECT_PATH)
			{
				PickIdManager::getInstance().appendId(pairkey, PickIdManager::E_ITEM_TYPE_PAIR);
			}
			GEMOTRY_DATD newitem{/*std::move*/(pots), std::vector<tagIndex>(), QCOLOR_TO_FLMVEC4(_cl), elementType, true, bSelect, bNeedTrans84GC, linewidthScale, 0 ,true };
#ifdef RECORD_MERCATOR_POLYGONGEOLIST
            newitem.m_mercator_polygongeolist = std::move(_mercator_polygongeolist);
#endif
            newitem.bReParse = false;
			m_pairdata.insert(std::make_pair(pairkey, std::move(newitem)));
		}
		//updateVectors(pairkey, m_pairdata.at(pairkey));
	}
}

void DrawElements::clear_PairItems()
{
	QWriteLocker locker(&m_pairdata_mutex);
	m_pairdata.clear();
	if (m_pairdata.empty())
	{
		m_pDrawElement->initCount();
	}
}

void DrawElements::clearPairItem(uint64_t srcid, uint64_t dstid, uint64_t sensingmediaid)
{
    QWriteLocker locker(&m_pairdata_mutex);
	EVENT_KEY_TYPE pairkey = EVENT_KEY_TYPE{ srcid, dstid,sensingmediaid };
	auto itor = m_pairdata.find(pairkey);
	if (itor != m_pairdata.end())
	{
		m_pairdata.erase(itor);
	}
	if (m_pairdata.empty())
	{
		m_pDrawElement->initCount();
	}

}

void DrawElements::updateProjRect(Shader* pshader,const QRectF &_projRect, const int &_width, const int &_height)
{
    m_pDrawElement->updateProjRect(pshader, _projRect, _width, _height);
}

void DrawElements::redrawMatrix(Shader* pshader,GLuint _ubouniform, glm::mat4 &_TransformProjectionMatrix, glm::mat4 &_TransformViewMatrix, glm::mat4 &_TransformModelMatrix)
{
    m_pDrawElement->drawMatrix(pshader,_ubouniform, _TransformProjectionMatrix, _TransformViewMatrix, _TransformModelMatrix);
}

void DrawElements::redrawData(bool bReparse)
{
    {
        QWriteLocker locker(&m_data_mutex);
        auto itor = m_data.begin();
        while (itor != m_data.end())
        {
            if(bReparse)
            {
                itor->second.bReParse = true;
            }
            //updateVectors(EVENT_KEY_TYPE{ itor->first,itor->first,itor->first }, itor->second);

#ifndef   RECORD_MERCATOR_POLYGONGEOLIST
            itor->second.bUpdateRedredraw = true;
#endif
            itor++;
        }
    }
    {
        QWriteLocker locker(&m_pairdata_mutex);
        auto itor2 = m_pairdata.begin();
        while (itor2 != m_pairdata.end())
        {
            if(bReparse)
            {
                itor2->second.bReParse = true;
            }
            //updateVectors(itor2->first, itor2->second);
#ifndef   RECORD_MERCATOR_POLYGONGEOLIST
            itor2->second.bUpdateRedredraw = true;
#endif
            itor2++;
        }
    }
//#endif
}

void DrawElements::redrawDataWinSize(int w, int h)
{
	m_pDrawElement->redrawDataWinSize(w, h);
}

void DrawElements::initdrawDataWinSize(int w, int h)
{
    m_pDrawElement->initdrawDataWinSize(w, h);
}

void DrawElements::thread_callback_Loop(void *param)
{
//    EASY_FUNCTION(profiler::colors::Navy)

    uint64_t _usingIndicesNum = 0;
    uint64_t _usingVertexNum = 0;

    QWriteLocker locker(&m_render_data_mutex);
    QHash<uint64_t, drawInfo>& _modelMatrixListVertex = m_modelMatrixListVertex;
    std::vector<glm::dvec3>& _pVerticesVector = m_pVerticesVector;
    std::vector<glm::vec4>& _pclolorsVector = m_pclolorsVector;
    std::vector<tagIndex>& _pIndicesVector = m_pIndicesVector;

#ifndef   RECORD_MERCATOR_POLYGONGEOLIST
    _modelMatrixListVertex.clear();
    _pVerticesVector.clear();
    _pclolorsVector.clear();
    _pIndicesVector.clear();
#endif
    {
        QWriteLocker locker(&m_data_mutex);
        auto subitor = m_data.begin();
        while (subitor != m_data.end())
        {
			if (!subitor->second.bVisiable)
			{
				subitor++;
				continue;
			}
            auto id = subitor->first;
            const std::vector<LAT_LNG>& _polygongeolist = subitor->second._polygongeolist;
            glm::vec4 cl = subitor->second.cl;
            E_ELEMENT_TYPE elementType = subitor->second.elementType;
            const std::vector<tagIndex>& _polygongeoindexlist = subitor->second._polygongeoindexlist;
            bool& bUpdateRedredraw = subitor->second.bUpdateRedredraw;
            bool& bSelect = subitor->second.bSelect;
            float& linewidthScale = subitor->second.linewidthScale;
            bool& bNeedTrans84GC = subitor->second.bNeedTrans84GC;
            if (m_pDrawElement && !_polygongeolist.empty() && bUpdateRedredraw && (m_show_ele_type & elementType))
            {
                if ((DrawItem::ENUM_TYPE_LINES_MULTI == m_drawType) ||
                    (DrawItem::ENUM_TYPE_LINES_STIPPLE_MULTI == m_drawType) ||
                    (DrawItem::ENUM_TYPE_LINES_STRIP_MULTI == m_drawType) ||
                    (DrawItem::ENUM_TYPE_LINES_LOOP_MULTI == m_drawType))
                {
                    if (_polygongeolist.size() < 2)
                    {
                        subitor++;
                        continue;
                    }
                }
                //                    if (bPickingMode)
                //                    {
                //                        cl = PickIdManager::getInstance().getColor(EVENT_KEY_TYPE{ id,id,id });
                //                    }

                if (bSelect)
                {
                    QColor cltmp = QColor(255, 255, 0, 255);
                    cl = QCOLOR_TO_FLMVEC4(cltmp);
                }
                if(m_drawType == DrawItem::ENUM_TYPE_RADAR)
                {
                    std::vector<glm::dvec3> _pVerticesVector_sub;
                    std::vector<glm::vec4> _pclolorsVector_sub;
                    std::vector<tagIndex> _pIndicesVector_sub;
                    updateVectors(_pVerticesVector_sub,_pclolorsVector_sub, _pIndicesVector_sub,EVENT_KEY_TYPE{ subitor->first,subitor->first,subitor->first }, subitor->second);


                    _modelMatrixListVertex.insert(_modelMatrixListVertex.size(), drawInfo{ _usingVertexNum, _polygongeolist.size(), _usingIndicesNum, _polygongeoindexlist.size(), bSelect, linewidthScale, cl});
                    _usingIndicesNum += _polygongeoindexlist.size();

                    _pVerticesVector.insert(_pVerticesVector.end(), _pVerticesVector_sub.begin(), _pVerticesVector_sub.end());
                    for (auto ii = _pIndicesVector_sub.begin(); ii != _pIndicesVector_sub.end(); ii++)
                    {
                        tagIndex val{ (*ii).m_a + (unsigned int)_usingVertexNum, (*ii).m_b + (unsigned int)_usingVertexNum, (*ii).m_c + (unsigned int)_usingVertexNum };
                        _pIndicesVector.push_back(std::move(val));
                    }
                    _usingVertexNum += _polygongeolist.size();
                }
                else
                {
                    _modelMatrixListVertex.insert(_modelMatrixListVertex.size(), drawInfo{ _usingVertexNum, _polygongeolist.size(), _usingIndicesNum, _polygongeoindexlist.size(), bSelect, linewidthScale, cl});
                    _usingIndicesNum += _polygongeoindexlist.size();
#if 1
#ifdef RECORD_MERCATOR_POLYGONGEOLIST
                    _pVerticesVector.insert(_pVerticesVector.end(), subitor->second.m_mercator_polygongeolist.begin(), subitor->second.m_mercator_polygongeolist.end());
#else
                    _pVerticesVector.reserve(subitor->second._polygongeolist.size());
                    for (int index = 0; index < subitor->second._polygongeolist.size(); index++)
                    {
                        LAT_LNG pos{ subitor->second._polygongeolist.at(index).lat, subitor->second._polygongeolist.at(index).lng };
                        if (!SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
                        {
                            if (bNeedTrans84GC && m_pMapRender->bTransfer())
                            {
                                auto corretgeo = projectionmercator::ProjectionEPSG3857::wgs84_to_gcj02(pos.lat, pos.lng);
                                pos = LAT_LNG{ corretgeo.lat, corretgeo.lng };
                            }
                        }
                        else
                        {
                            if (m_pMapRender->bTransfer())
                            {
                                auto corretgeo = projectionmercator::ProjectionEPSG3857::wgs84_to_gcj02(pos.lat, pos.lng);
                                pos = LAT_LNG{ corretgeo.lat, corretgeo.lng };
                            }
                        }
                        Mercator mertmp = FunctionAssistant::latLng2WebMercator(pos);
#ifdef USING_DEAL_WORLD_TO_SCREEN
                        auto  mer1 = m_pMapRender->worldToScreenF(mertmp);
                        _pVerticesVector.push_back(glm::dvec3(mer1.x(), mer1.y(), 0));
#else
                        _pVerticesVector.push_back(glm::dvec3(mertmp.x, mertmp.y, 0));
#endif
                    }
#endif
                    for (auto ii = subitor->second._polygongeoindexlist.begin(); ii != subitor->second._polygongeoindexlist.end(); ii++)
                    {
                        tagIndex val{ (*ii).m_a + (unsigned int)_usingVertexNum, (*ii).m_b + (unsigned int)_usingVertexNum, (*ii).m_c + (unsigned int)_usingVertexNum };
                        _pIndicesVector.push_back(std::move(val));
                    }
                    _usingVertexNum += _polygongeolist.size();
#endif
                }

#ifdef   RECORD_MERCATOR_POLYGONGEOLIST
                bUpdateRedredraw = false;
#endif
            }
            subitor++;
        }
    }

    {
        QReadLocker locker(&m_pairdata_mutex);
        auto subitor2 = m_pairdata.begin();
        while (subitor2 != m_pairdata.end())
        {
			if (!subitor2->second.bVisiable)
			{
				subitor2++;
				continue;
			}
            auto id = subitor2->first;
            const std::vector<LAT_LNG>& _polygongeolist = subitor2->second._polygongeolist;
            glm::vec4 cl = subitor2->second.cl;
            E_ELEMENT_TYPE elementType = subitor2->second.elementType;
            const std::vector<tagIndex>& _polygongeoindexlist = subitor2->second._polygongeoindexlist;
            bool& bUpdateRedredraw = subitor2->second.bUpdateRedredraw;
            bool& bSelect = subitor2->second.bSelect;
            float& linewidthScale = subitor2->second.linewidthScale;
            bool& bNeedTrans84GC = subitor2->second.bNeedTrans84GC;
            if (m_pDrawElement && !_polygongeolist.empty() && bUpdateRedredraw && (m_show_ele_type & elementType))
            {
                if ((DrawItem::ENUM_TYPE_LINES_MULTI == m_drawType) ||
                    (DrawItem::ENUM_TYPE_LINES_STIPPLE_MULTI == m_drawType) ||
                    (DrawItem::ENUM_TYPE_LINES_STRIP_MULTI == m_drawType) ||
                    (DrawItem::ENUM_TYPE_LINES_LOOP_MULTI == m_drawType))
                {
                    if (_polygongeolist.size() < 2)
                    {
                        subitor2++;
                        continue;
                    }
                }
                //                    if (bPickingMode)
                //                    {
                //                        cl = PickIdManager::getInstance().getColor(id);
                //                    }
                if(m_drawType == DrawItem::ENUM_TYPE_RADAR)
                {
                    std::vector<glm::dvec3> _pVerticesVector_sub;
                    std::vector<glm::vec4> _pclolorsVector_sub;
                    std::vector<tagIndex> _pIndicesVector_sub;
                    updateVectors(_pVerticesVector_sub, _pclolorsVector_sub, _pIndicesVector_sub, subitor2->first, subitor2->second);

                    _modelMatrixListVertex.insert(_modelMatrixListVertex.size(), drawInfo{ _usingVertexNum, _polygongeolist.size(), _usingIndicesNum, _polygongeoindexlist.size(), bSelect, linewidthScale, cl});
                    _usingIndicesNum += _polygongeoindexlist.size();

                    _pVerticesVector.insert(_pVerticesVector.end(), _pVerticesVector_sub.begin(), _pVerticesVector_sub.end());
                    for (auto ii = _pIndicesVector_sub.begin(); ii != _pIndicesVector_sub.end(); ii++)
                    {
                        tagIndex val{ (*ii).m_a + (unsigned int)_usingVertexNum, (*ii).m_b + (unsigned int)_usingVertexNum, (*ii).m_c + (unsigned int)_usingVertexNum };
                        _pIndicesVector.push_back(std::move(val));
                    }
                    _usingVertexNum += _polygongeolist.size();
                }
                else
                {

                    _modelMatrixListVertex.insert(_modelMatrixListVertex.size(), drawInfo{ _usingVertexNum, _polygongeolist.size(), _usingIndicesNum, _polygongeoindexlist.size(), bSelect, linewidthScale, cl});
#if 1
                    _usingIndicesNum += _polygongeoindexlist.size();
#ifdef RECORD_MERCATOR_POLYGONGEOLIST
                    _pVerticesVector.insert(_pVerticesVector.end(), subitor2->second.m_mercator_polygongeolist.begin(), subitor2->second.m_mercator_polygongeolist.end());
#else

                    _pVerticesVector.reserve(subitor2->second._polygongeolist.size());
                    for (int index = 0; index < subitor2->second._polygongeolist.size(); index++)
                    {
                        LAT_LNG pos{ subitor2->second._polygongeolist.at(index).lat, subitor2->second._polygongeolist.at(index).lng };
                        if (!SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
                        {
                            if (bNeedTrans84GC && m_pMapRender->bTransfer())
                            {
                                auto corretgeo = projectionmercator::ProjectionEPSG3857::wgs84_to_gcj02(pos.lat, pos.lng);
                                pos = LAT_LNG{ corretgeo.lat, corretgeo.lng };
                            }
                        }
                        else
                        {
                            if (m_pMapRender->bTransfer())
                            {
                                auto corretgeo = projectionmercator::ProjectionEPSG3857::wgs84_to_gcj02(pos.lat, pos.lng);
                                pos = LAT_LNG{ corretgeo.lat, corretgeo.lng };
                            }
                        }
                        Mercator mertmp = FunctionAssistant::latLng2WebMercator(pos);
#ifdef USING_DEAL_WORLD_TO_SCREEN
                        auto  mer1 = m_pMapRender->worldToScreenF(mertmp);
                        _pVerticesVector.push_back(glm::dvec3(mer1.x(), mer1.y(), 0));
#else
                        _pVerticesVector.push_back(glm::dvec3(mertmp.x, mertmp.y, 0));
#endif
                    }
#endif
                    for (auto ii = subitor2->second._polygongeoindexlist.begin(); ii != subitor2->second._polygongeoindexlist.end(); ii++)
                    {
                        tagIndex val{ (*ii).m_a + (unsigned int)_usingVertexNum, (*ii).m_b + (unsigned int)_usingVertexNum, (*ii).m_c + (unsigned int)_usingVertexNum };
                        _pIndicesVector.push_back(std::move(val));
                    }
                    _usingVertexNum += _polygongeolist.size();
#endif
                }
#ifdef   RECORD_MERCATOR_POLYGONGEOLIST
                bUpdateRedredraw = false;
#endif
            }
            subitor2++;
        }
    }

    stdutils::OriDateTime::sleep(5);
}

#if 1
void DrawElements::renderItems(Shader* mapshader, Shader* pshader, GLuint _ubouniform, \
    glm::mat4& _TransformProjectionMatrix, \
    glm::mat4& _TransformViewMatrix, \
    glm::mat4& _TransformModelMatrix,
    E_ELEMENT_TYPES _show_ele_type,
    bool bPickingMode)
{
    EASY_FUNCTION(profiler::colors::Navy)
#if 1
    {
#ifndef   RECORD_MERCATOR_POLYGONGEOLIST
        if(!m_pVerticesVector.empty())
#else
        if(!m_modelMatrixListVertex.empty())
#endif
        {
            QReadLocker locker(&m_render_data_mutex);
            m_pDrawElement->updateDrawInfo(m_modelMatrixListVertex, std::move(m_pVerticesVector), std::move(m_pclolorsVector), std::move(m_pIndicesVector));

#ifdef   RECORD_MERCATOR_POLYGONGEOLIST
            m_modelMatrixListVertex.clear();
            m_pVerticesVector.clear();
            m_pclolorsVector.clear();
            m_pIndicesVector.clear();
#endif
        }
        if(m_pDrawElement->getCount() != 0)
        {
            m_pDrawElement->drawItems(pshader, _ubouniform, _TransformProjectionMatrix, _TransformViewMatrix, _TransformModelMatrix);
        }
    }
#else

    QHash<uint64_t, drawInfo> _modelMatrixListVertex;
    {
        QReadLocker locker(&m_render_data_mutex);
        _modelMatrixListVertex = m_modelMatrixListVertex;
    }
//    if ( m_pDrawElement->getCount() != 0)
    {
        m_pDrawElement->drawItems_ex(pshader, _modelMatrixListVertex);
    }
#endif
}
#else
void DrawElements::renderItems(Shader* mapshader, Shader* pshader, GLuint _ubouniform, \
	glm::mat4& _TransformProjectionMatrix, \
	glm::mat4& _TransformViewMatrix, \
	glm::mat4& _TransformModelMatrix,
	E_ELEMENT_TYPES _show_ele_type,
	bool bPickingMode)
{
	EASY_FUNCTION(profiler::colors::Navy)
		bool bRedraw = false;
	auto itor = m_data.begin();
	while (itor != m_data.end())
	{
		if (m_pDrawElement && !itor->second._polygongeolist.empty() && itor->second.bUpdateRedredraw)
		{
			bRedraw = true;
		}
		itor++;
	}

	auto itor2 = m_pairdata.begin();
	while (itor2 != m_pairdata.end())
	{
		if (m_pDrawElement && !itor2->second._polygongeolist.empty() && itor2->second.bUpdateRedredraw)
		{
			bRedraw = true;
		}
		itor2++;
	}
	if (bRedraw)
	{
		m_pDrawElement->initCount();
	}
	//auto a = QDateTime::currentMSecsSinceEpoch();
	uint64_t _usingIndicesNum = 0;
	uint64_t _usingVertexNum = 0;
	if (m_pDrawElement->getCount() == 0 && (!m_data.empty() || !m_pairdata.empty()))
    {
#if 1
        auto subitor = m_data.begin();
        while (subitor != m_data.end())
        {
            auto id = subitor->first;
            const std::vector<LAT_LNG>& _polygongeolist = subitor->second._polygongeolist;
            glm::vec4 cl = subitor->second.cl;
            E_ELEMENT_TYPE elementType = subitor->second.elementType;
            const std::vector<tagIndex>& _polygongeoindexlist = subitor->second._polygongeoindexlist;
            bool &bUpdateRedredraw = subitor->second.bUpdateRedredraw;
            bool &bSelect = subitor->second.bSelect;
            float &linewidthScale = subitor->second.linewidthScale;
            bool &bNeedTrans84GC = subitor->second.bNeedTrans84GC;
            if (m_pDrawElement && !_polygongeolist.empty() && bUpdateRedredraw && (_show_ele_type & elementType))
            {
                if ((DrawItem::ENUM_TYPE_LINES_MULTI == m_drawType) ||
                    (DrawItem::ENUM_TYPE_LINES_STIPPLE_MULTI == m_drawType) ||
                    (DrawItem::ENUM_TYPE_LINES_STRIP_MULTI == m_drawType) ||
                    (DrawItem::ENUM_TYPE_LINES_LOOP_MULTI == m_drawType))
                {
                    if (_polygongeolist.size() < 2)
                    {
                        subitor++;
                        continue;
                    }
                }
                if (bPickingMode)
                {
                    cl = PickIdManager::getInstance().getColor(EVENT_KEY_TYPE{ id,id,id });
                }

                if (bSelect)
                {
                    QColor cltmp = QColor(255, 255, 0, 255);
                    cl = QCOLOR_TO_FLMVEC4(cltmp);
                }
//                updateVectors(EVENT_KEY_TYPE{ itor->first,itor->first,itor->first }, itor->second);
                drawItem(_polygongeolist, _polygongeoindexlist, cl,bSelect,linewidthScale, m_pMapRender->bTransfer());
//                std::get<3>(subitor->second) = false;
            }
            subitor++;
        }
        auto subitor2 = m_pairdata.begin();
        while (subitor2 != m_pairdata.end())
        {
            auto id = subitor2->first;
            const std::vector<LAT_LNG>& _polygongeolist = subitor2->second._polygongeolist;
            glm::vec4 cl = subitor2->second.cl;
            E_ELEMENT_TYPE elementType = subitor2->second.elementType;
            const std::vector<tagIndex>& _polygongeoindexlist = subitor2->second._polygongeoindexlist;
            bool &bUpdateRedredraw = subitor2->second.bUpdateRedredraw;
            bool &bSelect = subitor2->second.bSelect;
            float &linewidthScale = subitor2->second.linewidthScale;
            bool &bNeedTrans84GC = subitor2->second.bNeedTrans84GC;
            if (m_pDrawElement && !_polygongeolist.empty() && bUpdateRedredraw && (_show_ele_type & elementType))
            {
                if ((DrawItem::ENUM_TYPE_LINES_MULTI == m_drawType) ||
                    (DrawItem::ENUM_TYPE_LINES_STIPPLE_MULTI == m_drawType) ||
                    (DrawItem::ENUM_TYPE_LINES_STRIP_MULTI == m_drawType) ||
                    (DrawItem::ENUM_TYPE_LINES_LOOP_MULTI == m_drawType))
                {
                    if (_polygongeolist.size() < 2)
                    {
                        subitor2++;
                        continue;
                    }
                }
                if (bPickingMode)
                {
                    cl = PickIdManager::getInstance().getColor(id);
                }
//                updateVectors(itor2->first, itor2->second);
                drawItem(_polygongeolist, _polygongeoindexlist, cl,bSelect,linewidthScale, m_pMapRender->bTransfer());
//                std::get<3>(subitor2->second) = false;
            }
            subitor2++;
        }
#else
		QHash<uint64_t, drawInfo> _modelMatrixListVertex;
		std::vector<glm::dvec3> _pVerticesVector;
		std::vector<glm::vec4> _pclolorsVector;
		std::vector<tagIndex> _pIndicesVector;
		//_pVerticesVector.reserve(_usingVertexNum);
		//_pclolorsVector.reserve(_usingVertexNum);
		//_pIndicesVector.reserve(_usingIndicesNum);
		auto subitor = m_data.begin();
		while (subitor != m_data.end())
		{
			auto id = subitor->first;
			const std::vector<LAT_LNG>& _polygongeolist = subitor->second._polygongeolist;
			glm::vec4 cl = subitor->second.cl;
			E_ELEMENT_TYPE elementType = subitor->second.elementType;
			const std::vector<tagIndex>& _polygongeoindexlist = subitor->second._polygongeoindexlist;
			bool& bUpdateRedredraw = subitor->second.bUpdateRedredraw;
			bool& bSelect = subitor->second.bSelect;
			float& linewidthScale = subitor->second.linewidthScale;
			bool& bNeedTrans84GC = subitor->second.bNeedTrans84GC;
			if (m_pDrawElement && !_polygongeolist.empty() && bUpdateRedredraw && (_show_ele_type & elementType))
			{
				if ((DrawItem::ENUM_TYPE_LINES_MULTI == m_drawType) ||
					(DrawItem::ENUM_TYPE_LINES_STIPPLE_MULTI == m_drawType) ||
					(DrawItem::ENUM_TYPE_LINES_STRIP_MULTI == m_drawType) ||
					(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI == m_drawType))
				{
					if (_polygongeolist.size() < 2)
					{
						subitor++;
						continue;
					}
				}
				if (bPickingMode)
				{
					cl = PickIdManager::getInstance().getColor(EVENT_KEY_TYPE{ id,id,id });
				}

				if (bSelect)
				{
					QColor cltmp = QColor(255, 255, 0, 255);
					cl = QCOLOR_TO_FLMVEC4(cltmp);
				}
				updateVectors(EVENT_KEY_TYPE{ subitor->first,subitor->first,subitor->first }, subitor->second);

				_modelMatrixListVertex.insert(_modelMatrixListVertex.size(), drawInfo{ _usingVertexNum, _polygongeolist.size(), _usingIndicesNum, _polygongeoindexlist.size(), bSelect, linewidthScale, cl });
				_usingIndicesNum += _polygongeoindexlist.size();

				_pVerticesVector.insert(_pVerticesVector.end(), subitor->second._pVerticesVector.begin(), subitor->second._pVerticesVector.end());
				for (auto ii = subitor->second._pIndicesVector.begin(); ii != subitor->second._pIndicesVector.end(); ii++)
				{
					tagIndex val{ (*ii).m_a + (unsigned int)_usingVertexNum, (*ii).m_b + (unsigned int)_usingVertexNum, (*ii).m_c + (unsigned int)_usingVertexNum };
					_pIndicesVector.push_back(std::move(val));
				}
				_usingVertexNum += _polygongeolist.size();
				_pclolorsVector.insert(_pclolorsVector.end(), subitor->second._pclolorsVector.begin(), subitor->second._pclolorsVector.end());
			}
			subitor++;
		}
		auto subitor2 = m_pairdata.begin();
		while (subitor2 != m_pairdata.end())
		{
			auto id = subitor2->first;
			const std::vector<LAT_LNG>& _polygongeolist = subitor2->second._polygongeolist;
			glm::vec4 cl = subitor2->second.cl;
			E_ELEMENT_TYPE elementType = subitor2->second.elementType;
			const std::vector<tagIndex>& _polygongeoindexlist = subitor2->second._polygongeoindexlist;
			bool& bUpdateRedredraw = subitor2->second.bUpdateRedredraw;
			bool& bSelect = subitor2->second.bSelect;
			float& linewidthScale = subitor2->second.linewidthScale;
			bool& bNeedTrans84GC = subitor2->second.bNeedTrans84GC;
			if (m_pDrawElement && !_polygongeolist.empty() && bUpdateRedredraw && (_show_ele_type & elementType))
			{
				if ((DrawItem::ENUM_TYPE_LINES_MULTI == m_drawType) ||
					(DrawItem::ENUM_TYPE_LINES_STIPPLE_MULTI == m_drawType) ||
					(DrawItem::ENUM_TYPE_LINES_STRIP_MULTI == m_drawType) ||
					(DrawItem::ENUM_TYPE_LINES_LOOP_MULTI == m_drawType))
				{
					if (_polygongeolist.size() < 2)
					{
						subitor2++;
						continue;
					}
				}
				if (bPickingMode)
				{
					cl = PickIdManager::getInstance().getColor(id);
				}
				updateVectors(subitor2->first, subitor2->second);
				_modelMatrixListVertex.insert(_modelMatrixListVertex.size(), drawInfo{ _usingVertexNum, _polygongeolist.size(), _usingIndicesNum, _polygongeoindexlist.size(), bSelect, linewidthScale, cl });
				_usingIndicesNum += _polygongeoindexlist.size();

				_pVerticesVector.insert(_pVerticesVector.end(), subitor2->second._pVerticesVector.begin(), subitor2->second._pVerticesVector.end());
				for (auto ii = subitor2->second._pIndicesVector.begin(); ii != subitor2->second._pIndicesVector.end(); ii++)
				{
					tagIndex val{ (*ii).m_a + (unsigned int)_usingVertexNum, (*ii).m_b + (unsigned int)_usingVertexNum, (*ii).m_c + (unsigned int)_usingVertexNum };
					_pIndicesVector.push_back(std::move(val));
				}
				_usingVertexNum += _polygongeolist.size();
				_pclolorsVector.insert(_pclolorsVector.end(), subitor2->second._pclolorsVector.begin(), subitor2->second._pclolorsVector.end());
			}
			subitor2++;
		}
        m_pDrawElement->updateDrawInfo(std::move(_modelMatrixListVertex), std::move(_pVerticesVector), std::move(_pclolorsVector), std::move(_pIndicesVector));
#endif
    }

	if (bRedraw && m_pDrawElement->getCount() != 0)
	{
		m_pDrawElement->drawItems(pshader, _ubouniform, _TransformProjectionMatrix, _TransformViewMatrix, _TransformModelMatrix);
	}
	//m_pDrawElement->renderFBOToWindow(mapshader, _ubouniform, _TransformProjectionMatrix, _TransformViewMatrix, _TransformModelMatrix);
}
#endif

void DrawElements::setLineWidth(double scale)
{
	m_pDrawElement->setLineWidth(scale);
}

DrawItem::ENUM_TYPE DrawElements::getDrawType()
{
	return m_drawType;
}

bool DrawElements::isEmpty()
{
    bool bRet = true;

    {
        QWriteLocker locker(&m_data_mutex);
        bRet &= m_data.empty();
    }
    {
        QWriteLocker locker(&m_pairdata_mutex);
        bRet &= m_pairdata.empty();
    }
    return bRet;
}

void DrawElements::setMapRender(MapRender* _MapRender)
{
	m_pMapRender = _MapRender;
	m_pDrawElement->setMapRender(_MapRender);
}

void DrawElements::drawItem(const std::vector<LAT_LNG>& pots, const std::vector<tagIndex>& _polygongeoindexlist, const glm::vec4& cl, bool bSelect, float linewidthScale, bool bNeedTrans84GC)
{
	EASY_FUNCTION(profiler::colors::Navy)
		glm::vec4 selectcl = cl;
	if (bSelect)
	{
		QColor cl = QColor(255, 255, 0, 255);
		selectcl = QCOLOR_TO_FLMVEC4(cl);
	}
	m_pDrawElement->addSegmentModelMatrix();

	m_pDrawElement->setIndices(_polygongeoindexlist, bSelect, linewidthScale);
	m_pDrawElement->setVertex(pots, selectcl, bSelect, linewidthScale, bNeedTrans84GC);

}

void DrawElements::drawItem_ex(const std::vector<glm::dvec3> &pots, const std::vector<tagIndex> &_polygongeoindexlist, const glm::vec4 &cl, bool bSelect, float linewidthScale, bool bNeedTrans84GC)
{
    EASY_FUNCTION(profiler::colors::Navy)
    glm::vec4 selectcl = cl;
    if (bSelect)
    {
        QColor cl = QColor(255, 255, 0, 255);
        selectcl = QCOLOR_TO_FLMVEC4(cl);
    }
    m_pDrawElement->addSegmentModelMatrix();

    m_pDrawElement->setIndices(_polygongeoindexlist, bSelect, linewidthScale);
    m_pDrawElement->setVertex_ex(pots, selectcl, bSelect, linewidthScale, bNeedTrans84GC);
}


void DrawElements::updateVectors(std::vector<glm::dvec3>& _pVerticesVector ,std::vector<glm::vec4>& _pclolorsVector, std::vector<tagIndex>& _pIndicesVector,const EVENT_KEY_TYPE& key, GEMOTRY_DATD& geomtry_data)
{
	_pVerticesVector.clear();
	_pclolorsVector.clear();
	_pIndicesVector.clear();
	_pVerticesVector.reserve(geomtry_data._polygongeolist.size());
	_pclolorsVector.reserve(geomtry_data._polygongeolist.size());
	_pIndicesVector.reserve(geomtry_data._polygongeoindexlist.size());

	auto appendDrawItem = [&](const std::vector<LAT_LNG>& pots, const std::vector<tagIndex>& _polygongeoindexlist, const glm::vec4& cl, bool bNeedTrans84GC)
	{
		EASY_FUNCTION(profiler::colors::Navy)
			if (!_polygongeoindexlist.empty())
			{
				_pIndicesVector = _polygongeoindexlist;
			}

		if (m_drawType == DrawItem::ENUM_TYPE_RADAR)
		{
			// 计算经纬度点绕另一个点旋转指定角度后的新经纬度点
			auto rotatePoint = [](LAT_LNG center, LAT_LNG p, double angle_deg)->LAT_LNG {
#if 0
				// 将角度转换为弧度
				double angle_rad = glm::radians(angle_deg);

				// 中心点的经纬度转换为弧度
				double lon1_rad = glm::radians(center.lng);
				double lat1_rad = glm::radians(center.lat);

				// 待旋转点的经纬度转换为弧度
				double lon2_rad = glm::radians(p.lng);
				double lat2_rad = glm::radians(p.lat);

				// 计算旋转后的经纬度
				double new_lon_rad = lon1_rad + (lon2_rad - lon1_rad) * cos(angle_rad) - (lat2_rad - lat1_rad) * sin(angle_rad);
				double new_lat_rad = lat1_rad + (lon2_rad - lon1_rad) * sin(angle_rad) + (lat2_rad - lat1_rad) * cos(angle_rad);

				// 将弧度转换为经纬度
				double new_lon = new_lon_rad * 180.0 / M_PI;
				double new_lat = new_lat_rad * 180.0 / M_PI;

				return LAT_LNG{ new_lat, new_lon };
#else
				Mercator _centerpt = FunctionAssistant::latLng2WebMercator(center);
				Mercator _pt = FunctionAssistant::latLng2WebMercator(p);
				// 将角度转换为弧度
				double angle_rad = -glm::radians(angle_deg);

				// 计算相对于中心点的坐标
				double relative_x = _pt.x - _centerpt.x;
				double relative_y = _pt.y - _centerpt.y;

				// 应用二维旋转公式
				double new_x = _centerpt.x + relative_x * cos(angle_rad) - relative_y * sin(angle_rad);
				double new_y = _centerpt.y + relative_x * sin(angle_rad) + relative_y * cos(angle_rad);

				auto ppt = Mercator{ new_x, new_y };
				auto  cc = FunctionAssistant::webMercator2LatLng(ppt);
				return cc;
#endif
			};


			if (geomtry_data.bPositive)
			{
				geomtry_data.rotationAngle += 0.1 * geomtry_data.rotationSpeed;
			}
			else
			{
				geomtry_data.rotationAngle -= 0.1 * geomtry_data.rotationSpeed;
			}

			if (geomtry_data.rotationAngle > geomtry_data.spanangle)
			{
				if (fabs(geomtry_data.spanangle - 360.0) < EPSILON_7 || fabs(geomtry_data.spanangle - 0.0) < EPSILON_7)
				{
					geomtry_data.rotationAngle = 0.0;
				}
				else
				{
					geomtry_data.bPositive = false;
				}
			}
			if (geomtry_data.rotationAngle < 0.0)
			{
				geomtry_data.bPositive = true;
			}
			//    // 扇形半径（米）
			for (int index = 0; index < pots.size(); index++)
			{
				auto ret = rotatePoint(pots[0], pots[index], geomtry_data.rotationAngle);

				LAT_LNG pos{ ret.lat,ret.lng };
				//LAT_LNG pos{ pots[index].lat,pots[index].lng };
				if (!SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
				{
					if (bNeedTrans84GC && m_pMapRender->bTransfer())
					{
						auto corretgeo = projectionmercator::ProjectionEPSG3857::wgs84_to_gcj02(pos.lat, pos.lng);
                        pos = LAT_LNG{ corretgeo.lat, corretgeo.lng };
					}
				}
				else
				{
					if (m_pMapRender->bTransfer())
					{
						auto corretgeo = projectionmercator::ProjectionEPSG3857::wgs84_to_gcj02(pos.lat, pos.lng);
                        pos = LAT_LNG{ corretgeo.lat, corretgeo.lng };
					}
				}
				Mercator mertmp = FunctionAssistant::latLng2WebMercator(pos);
				auto  mer1 = m_pMapRender->worldToScreenF(mertmp);
				_pVerticesVector.push_back(glm::dvec3(mer1.x(), mer1.y(), 0));

				if (index == 0)
				{
					_pclolorsVector.push_back(glm::vec4(cl.r, cl.g, cl.b, 0));
				}
				else
				{
                    double diff = 0.5;
					if (geomtry_data.bPositive)
                    {
                        _pclolorsVector.push_back(glm::vec4(cl.r, cl.g, cl.b, ((float)(index-1) / (float)pots.size())*diff));
					}
					else
                    {
                        _pclolorsVector.push_back(glm::vec4(cl.r, cl.g, cl.b, (1.0 - (float)(index-1) / (float)pots.size())*diff));
					}
				}

			}
		}
		else
		{
			for (int index = 0; index < pots.size(); index++)
			{
				LAT_LNG pos{ pots.at(index).lat, pots.at(index).lng };
				if (!SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
				{
					if (bNeedTrans84GC && m_pMapRender->bTransfer())
					{
						auto corretgeo = projectionmercator::ProjectionEPSG3857::wgs84_to_gcj02(pos.lat, pos.lng);
                        pos = LAT_LNG{ corretgeo.lat, corretgeo.lng };
					}
				}
				else
				{
					if (m_pMapRender->bTransfer())
					{
						auto corretgeo = projectionmercator::ProjectionEPSG3857::wgs84_to_gcj02(pos.lat, pos.lng);
                        pos = LAT_LNG{ corretgeo.lat, corretgeo.lng };
					}
				}
				Mercator mertmp = FunctionAssistant::latLng2WebMercator(pos);
				auto  mer1 = m_pMapRender->worldToScreenF(mertmp);
				_pVerticesVector.push_back(glm::dvec3(mer1.x(), mer1.y(), 0));
				_pclolorsVector.push_back(cl);
			}
		}
	};

	glm::vec4 cl = geomtry_data.cl;

	if (geomtry_data.bSelect)
	{
		QColor cltmp = QColor(255, 255, 0, 255);
		cl = QCOLOR_TO_FLMVEC4(cltmp);
	}

    appendDrawItem(geomtry_data._polygongeolist, geomtry_data._polygongeoindexlist, cl, geomtry_data.bNeedTrans84GC);
}

void DrawElements::updateVectors_ex(GEMOTRY_DATD &geomtry_data)
{
    EASY_FUNCTION(profiler::colors::Navy)

}

std::vector<glm::dvec3> DrawElements::parseListToMercator(const std::vector<LAT_LNG> &pts, bool bNeedTrans84GC)
{
    std::vector<glm::dvec3> rets;
    rets.resize(pts.size());
    for (int index = 0; index < pts.size(); index++)
    {
        LAT_LNG pos{ pts.at(index).lat, pts.at(index).lng };
        rets[index] = parseToMercator(pos, bNeedTrans84GC);
    }
    return rets;
}

glm::dvec3 DrawElements::parseToMercator(const LAT_LNG &pos_,bool bNeedTrans84GC)
{
    LAT_LNG pos = pos_;
    if (!SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
    {
        if (bNeedTrans84GC && m_pMapRender->bTransfer())
        {
            auto corretgeo = projectionmercator::ProjectionEPSG3857::wgs84_to_gcj02(pos.lat, pos.lng);
            pos = LAT_LNG{ corretgeo.lat, corretgeo.lng };
        }
    }
    else
    {
        if (m_pMapRender->bTransfer())
        {
            auto corretgeo = projectionmercator::ProjectionEPSG3857::wgs84_to_gcj02(pos.lat, pos.lng);
            pos = LAT_LNG{ corretgeo.lat, corretgeo.lng };
        }
    }
    Mercator mertmp = FunctionAssistant::latLng2WebMercator(pos);
    return glm::dvec3(mertmp.x, mertmp.y, 0);
}

void DrawElements::setShow_ele_type(const DrawElements::E_ELEMENT_TYPES &newShow_ele_type)
{
    m_show_ele_type = newShow_ele_type;
}
