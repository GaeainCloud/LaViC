#include "DrawTextItem.h"

#include "DrawItem.h"
#include<string>
#include <glm/gtc/type_ptr.hpp>
#include "maprender.h"



DrawTextItem::DrawTextItem(MapRender* _pMapRender)
	:m_vao(0)
	, m_vboVertex(0)
	, m_vboColor(0)
	, m_pVertices(nullptr)
	, m_pclolors(nullptr)
	, m_bufferSize(0)
	, m_QOpenGLExtraFunctions(nullptr)
	, m_pMapRender(_pMapRender)
{
}

DrawTextItem::~DrawTextItem()
{
	clear();
}

void DrawTextItem::initOpenglFunc(QOpenGLExtraFunctions* _pQOpenGLExtraFunctions)
{
	m_QOpenGLExtraFunctions = _pQOpenGLExtraFunctions;
	this->init();
}

void DrawTextItem::init()
{
	create();
	createVbo();
}

#define USING_QUADS

void DrawTextItem::create()
{
#ifdef USING_QUADS
	m_pointsize = 4;
#else
	m_pointsize = 6;
#endif
	m_usingNum = m_pointsize;
	m_pVertices = new GLfloat[4 * m_pointsize];
	m_pclolors = new GLfloat[COLOR_NUM*m_pointsize];
}

void DrawTextItem::updateTexture(const xCharTexture &txtval)
{
	GLuint TextureID = txtval.m_texID;
	GLuint code = txtval.m_chaID;
	GLfloat xpos = txtval.ch_x;
	GLfloat ypos = txtval.ch_y;


	GLfloat w = txtval.show_w;
	GLfloat h = txtval.show_h;



	double  xPixel = 1.0;
	double  yPixel = 1.0;
	QPointF screenpos;
	if (txtval.bScreen)
	{
		qreal xxpos = (xpos > 0) ? xpos : m_pMapRender->getWidth() + xpos;
		qreal yypos = (ypos > 0) ? ypos : m_pMapRender->getHeight() + ypos;
		screenpos = QPointF(xxpos, yypos);
	}
	else
	{
		Mercator world = Mercator{ xpos , ypos };
		screenpos = m_pMapRender->worldToScreenF(world);

		xPixel = m_pMapRender->getProjRect().width() / double(m_pMapRender->getWidth());
		yPixel = m_pMapRender->getProjRect().height() / double(m_pMapRender->getHeight());
	}


	double  ww = w / xPixel;
	double  hh = h / yPixel;


	// Update VBO for each character
	double offsety = ((double)(txtval.m_delta_y)*txtval.m_y) / xPixel;

#ifdef USING_QUADS
	GLfloat vertices[4][4] = {
		{ screenpos.x() ,	screenpos.y() + offsety,		0.0, 0.0 },
		{ screenpos.x() ,	screenpos.y()  + offsety + hh,			0.0, 1.0 },
		{ screenpos.x()  + ww,   screenpos.y() + offsety + hh,			1.0, 1.0 },
		{ screenpos.x()  + ww,	screenpos.y() + offsety ,		1.0, 0.0 },
	};

#else
	GLfloat vertices[6][4] = {
		{ screenpos.x() ,	screenpos.y() + offsety,		0.0, 0.0 },
		{ screenpos.x() ,	screenpos.y() + offsety + hh ,			0.0, 1.0 },
		{ screenpos.x() + ww,   screenpos.y() + offsety + hh ,			1.0, 1.0 },

		{ screenpos.x() ,	screenpos.y() + offsety,		0.0, 0.0 },
		{ screenpos.x() + ww,   screenpos.y() + offsety + hh,			1.0, 1.0 },
		{ screenpos.x() + ww,	screenpos.y() + offsety ,		1.0, 0.0 },

	};
#endif
	memcpy(m_pVertices, vertices, sizeof(GLfloat) * 4 * m_pointsize);

	glBindTexture(GL_TEXTURE_2D, TextureID);

}


void DrawTextItem::updateTexture(const Character &texturepos)
{
	GLuint TextureID = texturepos.TextureID;
	GLuint code = texturepos.m_code;
	GLfloat xpos = texturepos.xpos;
	GLfloat ypos = texturepos.ypos;
	GLfloat w = texturepos.w;
	GLfloat h = texturepos.h;
	int offset = texturepos.yposoffset;

	Mercator world = Mercator{ xpos , ypos };
	auto  screenpos = m_pMapRender->worldToScreenF(world);


	double  xPixel = m_pMapRender->getProjRect().width() / double(m_pMapRender->getWidth());
	double  yPixel = m_pMapRender->getProjRect().height() / double(m_pMapRender->getHeight());

	double  ww = w / xPixel;
	double  hh = h / yPixel;
	double offsetf = offset / yPixel;

	// Update VBO for each character


#ifdef USING_QUADS
	GLfloat vertices[4][4] = {
		{ screenpos.x(),	screenpos.y() - offsetf * hh,		0.0, 0.0 },
		{ screenpos.x(),	screenpos.y() - (offsetf + 1)* hh,			0.0, 1.0 },
		{ screenpos.x() + ww,   screenpos.y() - (offsetf + 1)* hh,			1.0, 1.0 },
		{ screenpos.x() + ww,	screenpos.y() - offsetf * hh,		1.0, 0.0 },
	};

#else
	GLfloat vertices[6][4] = {
		{ screenpos.x(),     screenpos.y() - offsetf * hh,       0.0, 0.0 },
		{ screenpos.x(),     screenpos.y() - (offsetf + 1)* hh,   0.0, 1.0 },
		{ screenpos.x() + ww, screenpos.y() - (offsetf + 1)* hh,   1.0, 1.0 },

		{ screenpos.x(),     screenpos.y() - offsetf * hh,       0.0, 0.0 },
		{ screenpos.x() + ww, screenpos.y() - (offsetf + 1)* hh,   1.0, 1.0 },
		{ screenpos.x() + ww, screenpos.y() - offsetf * hh,       1.0, 0.0 }

	};
#endif
	memcpy(m_pVertices, vertices, sizeof(GLfloat) * 4 * m_pointsize);

	glBindTexture(GL_TEXTURE_2D, TextureID);
}

void DrawTextItem::updateVertex()
{
#if 0
	glBindBuffer(GL_ARRAY_BUFFER, m_vboVertex); // 绑定顶点数据缓存空间
	glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 3 * m_pointsize, m_pVertices, GL_STREAM_DRAW);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
#else
	m_QOpenGLExtraFunctions->glBindBuffer(GL_ARRAY_BUFFER, m_vboVertex);
	//m_QOpenGLExtraFunctions->glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(GLfloat)*4*m_pointsize, m_pVertices); // Be sure to use glBufferSubData and not glBufferData
	m_QOpenGLExtraFunctions->glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat) * 4 * m_pointsize, m_pVertices, GL_DYNAMIC_DRAW);
	m_QOpenGLExtraFunctions->glBindBuffer(GL_ARRAY_BUFFER, 0);
#endif
}

void DrawTextItem::setColor(GLfloat r, GLfloat g, GLfloat b, GLfloat a)
{
	for (int index = 0; index < m_pointsize; index++)
	{
		SET_COLOR_R(m_pclolors, index, r)
			SET_COLOR_G(m_pclolors, index, g)
			SET_COLOR_B(m_pclolors, index, b)
			SET_COLOR_A(m_pclolors, index, a)
	}
	this->updateColor();
}

void DrawTextItem::updateColor()
{
#if 0
	glBindBuffer(GL_ARRAY_BUFFER, m_vboColor); // 绑定顶点数据缓存空间
	glBufferData(GL_ARRAY_BUFFER, sizeof(float)*COLOR_NUM*m_pointsize, m_pclolors, GL_STREAM_DRAW);
	glVertexAttribPointer(0, COLOR_NUM, GL_FLOAT, GL_FALSE, COLOR_NUM * sizeof(float), (void*)0);
#else
	m_QOpenGLExtraFunctions->glBindBuffer(GL_ARRAY_BUFFER, m_vboColor);
	//	m_QOpenGLExtraFunctions->glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(GLfloat)*COLOR_NUM*m_pointsize, m_pclolors); // Be sure to use glBufferSubData and not glBufferData
	m_QOpenGLExtraFunctions->glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat)*COLOR_NUM*m_pointsize, m_pclolors, GL_DYNAMIC_DRAW);
	m_QOpenGLExtraFunctions->glBindBuffer(GL_ARRAY_BUFFER, 0);
#endif
}

void DrawTextItem::createVbo()
{
	// 创建VBO
	m_QOpenGLExtraFunctions->glGenBuffers(1, &m_vboVertex); // 创建顶点和颜色的VBO
	m_QOpenGLExtraFunctions->glGenBuffers(1, &m_vboColor);

	// 创建VAO和绑定VAO，这代表解绑这钱所有数据都会存到这个VAO中
	m_QOpenGLExtraFunctions->glGenVertexArrays(1, &m_vao);
	m_QOpenGLExtraFunctions->glBindVertexArray(m_vao);

	// 提交数据
	/* 顶点VBO */
	m_QOpenGLExtraFunctions->glBindBuffer(GL_ARRAY_BUFFER, m_vboVertex); // 绑定顶点数据缓存空间
	m_QOpenGLExtraFunctions->glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 4 * m_pointsize, nullptr, GL_DYNAMIC_DRAW);
	// 解析VBO中的数据
	m_QOpenGLExtraFunctions->glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
	// 启用顶点属性==>即着色器中(location=0)的顶点属性
	m_QOpenGLExtraFunctions->glEnableVertexAttribArray(0);
	//解绑第一个VBO
	m_QOpenGLExtraFunctions->glBindBuffer(GL_ARRAY_BUFFER, 0);
	/* 颜色VBO */
	m_QOpenGLExtraFunctions->glBindBuffer(GL_ARRAY_BUFFER, m_vboColor);// 绑定顶点数据缓存空间
	m_QOpenGLExtraFunctions->glBufferData(GL_ARRAY_BUFFER, sizeof(float)*COLOR_NUM*m_pointsize, nullptr, GL_DYNAMIC_DRAW);
	// 解析VBO中的数据
	m_QOpenGLExtraFunctions->glVertexAttribPointer(1, COLOR_NUM, GL_FLOAT, GL_FALSE, COLOR_NUM * sizeof(float), (void*)0);
	// 启用顶点属性==>即着色器中(location=1)的顶点属性
	m_QOpenGLExtraFunctions->glEnableVertexAttribArray(1);
	// 解绑VBO==>因为已经将数据发送到显卡了，所以可以安全的解绑
	m_QOpenGLExtraFunctions->glBindBuffer(GL_ARRAY_BUFFER, 0);
	// 解绑VAO
	m_QOpenGLExtraFunctions->glBindVertexArray(0);
}

void DrawTextItem::drawEle(GLint first, GLsizei count)
{
	m_QOpenGLExtraFunctions->glBindVertexArray(m_vao);
#ifdef USING_QUADS
	glDrawArrays(GL_QUADS, first, count);
#else
	glDrawArrays(GL_TRIANGLES, first, count);
#endif
	m_QOpenGLExtraFunctions->glBindVertexArray(0);
}

void DrawTextItem::draw()
{
	m_QOpenGLExtraFunctions->glBindVertexArray(m_vao);
#ifdef USING_QUADS
	glDrawArrays(GL_QUADS, 0, m_usingNum);
#else
	glDrawArrays(GL_TRIANGLES, 0, m_usingNum);
#endif
	m_QOpenGLExtraFunctions->glBindVertexArray(0);
}

void DrawTextItem::clear()
{
	if (m_pVertices)
	{
		delete[] m_pVertices;
		m_pVertices = nullptr;
	}
	if (m_pclolors)
	{
		delete[] m_pclolors;
		m_pclolors = nullptr;
	}
	if (m_vao != 0)
	{
		m_QOpenGLExtraFunctions->glDeleteVertexArrays(1, &m_vao);
	}
	if (m_vboVertex != 0)
	{
		m_QOpenGLExtraFunctions->glDeleteBuffers(1, &m_vboVertex);
	}

	if (m_vboColor != 0)
	{
		m_QOpenGLExtraFunctions->glDeleteBuffers(1, &m_vboColor);
	}
}

int DrawTextItem::getIndex()
{
	return m_usingNum;
}



