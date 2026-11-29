#include "maprendererfbo.h"

#include <QDebug>
#include <QElapsedTimer>
#include <QtMath>
#include <QMatrix4x4>

#include <QOpenGLExtraFunctions>
#include <iostream>


MapRendererFbo::MapRendererFbo(QOpenGLContext *context,QObject *parent)
    : QObject(parent)
	, m_width(512)
	, m_height(512)
	, _firstInit(true)
    , m_pcontext(context)
    , m_render_callback(nullptr)
{
    init();
}

void MapRendererFbo::setRender_callback(render_callback newRender_callback)
{
    m_render_callback = std::move(newRender_callback);
}

MapRendererFbo::~MapRendererFbo()
{
    uninit();
}

void MapRendererFbo::render(int width, int height)
{
    if (m_width != width || m_height != height)
    {
        m_width = width;
        m_height = height;
        adjustSize();
    }

    /*Vector3a vertices[3];
	vertices[0]=Vector3a(-0.5f, -0.5f, 0.0f);
    vertices[1]=Vector3a(0.5f, -0.5f, 0.0f);
    vertices[2]=Vector3a(0.0f, 0.5f, 0.0f);
    //创建绑定buffer数据
    GLuint vbo;
	glGenBuffers(1, &vbo);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glEnableVertexAttribArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
	glDrawArrays(GL_TRIANGLES, 0, 3);
	glDisableVertexAttribArray(0);*/

    if(m_render_callback)
    {
        //Map2dWidget *glWidget, QOpenGLContext *context
        //glWidget->render(context);
        m_render_callback();
    }

	//测试用尝试
	//glBlitFramebuffer(0, 0, m_width, m_width, 0, 0, m_width, m_width, GL_COLOR_BUFFER_BIT, GL_NEAREST);
}

unsigned MapRendererFbo::getFbo()
{
	return m_fbo;
}

void MapRendererFbo::begin()
{
    m_pcontext->extraFunctions()->glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    m_pcontext->extraFunctions()->glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_texture, 0);
    m_pcontext->extraFunctions()->glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, m_rbo);
}



#define SAVE_IMG

#ifdef SAVE_IMG
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>
#endif

uint32_t MapRendererFbo::readPixel(unsigned int x, unsigned int y)
{
    m_pcontext->extraFunctions()->glBindFramebuffer(GL_READ_FRAMEBUFFER, m_fbo);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    // 从离屏缓冲区中读取像素颜色
    uint32_t color;
    glReadPixels(x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, &color);

#ifdef SAVE_IMG
    // 保存帧缓冲内容到图像
    std::vector<GLubyte> pixels(m_width * m_height * 4);
    glReadPixels(0, 0, m_width, m_height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());

    // 反转图像数据（因为OpenGL的坐标原点在左下角）
    std::vector<GLubyte> flippedPixels(m_width * m_height * 4);
    for (int y = 0; y < m_height; ++y) {
        for (int x = 0; x < m_width; ++x) {
            int srcIndex = (m_height - y - 1) * m_width + x;
            int dstIndex = y * m_width + x;
            flippedPixels[dstIndex * 4 + 0] = pixels[srcIndex * 4 + 0];
            flippedPixels[dstIndex * 4 + 1] = pixels[srcIndex * 4 + 1];
            flippedPixels[dstIndex * 4 + 2] = pixels[srcIndex * 4 + 2];
            flippedPixels[dstIndex * 4 + 3] = pixels[srcIndex * 4 + 3];
        }
    }

    // 保存图像到文件
    stbi_write_png("H:/work/ww/image2.png", m_width, m_height, 4, flippedPixels.data(), m_width * 4);
#endif
    glReadBuffer(GL_NONE);

    m_pcontext->extraFunctions()->glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);

    return color;
}

void MapRendererFbo::end()
{
    m_pcontext->extraFunctions()->glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void MapRendererFbo::init()
{
    initializeOpenGLFunctions();

	const char* pp = reinterpret_cast<const char *>(glGetString(GL_VERSION));
    qDebug() << reinterpret_cast<const char *>(glGetString(GL_VERSION));

    //glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    m_pcontext->extraFunctions()->glGenFramebuffers(1, &m_fbo);
    m_pcontext->extraFunctions()->glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);

    /*glGenTextures(1, &m_texture);
    glBindTexture(GL_TEXTURE_2D, m_texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D, 0);

	glGenRenderbuffers(1, &m_rbo);
	*/
    adjustSize();

    /*glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_texture, 0);
	//必须使用rbo，它来处理深度和模板，否则模型会出现黑色区域
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, m_rbo);
	*/
}

void MapRendererFbo::uninit()
{
    m_pcontext->extraFunctions()->glDeleteRenderbuffers(1, &m_rbo);
    m_pcontext->extraFunctions()->glDeleteTextures(1, &m_texture);
    m_pcontext->extraFunctions()->glDeleteFramebuffers(1, &m_fbo);
}

void MapRendererFbo::adjustSize()
{
	if (_firstInit)
	{
		_firstInit = false;
	}
	else
	{
        m_pcontext->extraFunctions()->glDeleteTextures(1, &m_texture);
        m_pcontext->extraFunctions()->glBindTexture(GL_TEXTURE_2D, 0);
        m_pcontext->extraFunctions()->glDeleteRenderbuffers(1, &m_rbo);
        m_pcontext->extraFunctions()->glBindRenderbuffer(GL_RENDERBUFFER, 0);
	}
    m_pcontext->extraFunctions()->glGenTextures(1, &m_texture);
    m_pcontext->extraFunctions()->glBindTexture(GL_TEXTURE_2D, m_texture);
    m_pcontext->extraFunctions()->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    m_pcontext->extraFunctions()->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    m_pcontext->extraFunctions()->glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, m_width, m_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    m_pcontext->extraFunctions()->glBindTexture(GL_TEXTURE_2D, 0);

    m_pcontext->extraFunctions()->glGenRenderbuffers(1, &m_rbo);
    m_pcontext->extraFunctions()->glBindRenderbuffer(GL_RENDERBUFFER, m_rbo);
    m_pcontext->extraFunctions()->glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, m_width, m_height);
    m_pcontext->extraFunctions()->glBindRenderbuffer(GL_RENDERBUFFER, 0);

    m_pcontext->extraFunctions()->glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_texture, 0);
	//必须使用rbo，它来处理深度和模板，否则模型会出现黑色区域
    m_pcontext->extraFunctions()->glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, m_rbo);
}
