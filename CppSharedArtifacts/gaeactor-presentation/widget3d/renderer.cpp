#include "renderer.h"

#include <QDebug>
#include <QElapsedTimer>
#include <QtMath>
#include <QMatrix4x4>

#include <iostream>

#include "QtOsgWidget.h"


Renderer::Renderer(QObject *parent)
    : QObject(parent)
	, m_width(512)
	, m_height(512)
	, _firstInit(true)
{
    init();
}

Renderer::~Renderer()
{
    uninit();
}

void Renderer::render(int width, int height, QtOSGWidget* glWidget)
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

    glWidget->updateFrame();

	//测试用尝试
	//glBlitFramebuffer(0, 0, m_width, m_width, 0, 0, m_width, m_width, GL_COLOR_BUFFER_BIT, GL_NEAREST);
}

unsigned Renderer::getFbo()
{
	return m_fbo;
}


void Renderer::init()
{
    initializeOpenGLFunctions();

    // 获取显卡信息
    std::cout << "GPU Supplier: " << glGetString(GL_VENDOR) << std::endl;
    std::cout << "GPU: " << glGetString(GL_RENDERER) << std::endl;

    std::cout << "GLSL Version: " <<  glGetString(GL_SHADING_LANGUAGE_VERSION) << std::endl;
    GLint majorVersion, minorVersion;
    glGetIntegerv(GL_MAJOR_VERSION, &majorVersion);
    glGetIntegerv(GL_MINOR_VERSION, &minorVersion);
    std::cout <<  " OpenGL Version: " << majorVersion << '.' << minorVersion <<" Driver: " << glGetString(GL_VERSION)<< std::endl;

    GLint totalMemoryKb;
    glGetIntegerv(GL_GPU_MEMORY_INFO_TOTAL_AVAILABLE_MEMORY_NVX, &totalMemoryKb);

    GLint currentMemoryKb;
    glGetIntegerv(GL_GPU_MEMORY_INFO_CURRENT_AVAILABLE_VIDMEM_NVX, &currentMemoryKb);
    std::cout << "Total GPU Memory: " << totalMemoryKb << " kb\nFree GPU Memory: " << currentMemoryKb << " kb" << std::endl;

    GLint maxTextureSize;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTextureSize);
    std::cout << "Max texture size in the system: "<< maxTextureSize << "x" << maxTextureSize << std::endl;

    //glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    glGenFramebuffers(1, &m_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);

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

void Renderer::uninit()
{
    glDeleteRenderbuffers(1, &m_rbo);
    glDeleteTextures(1, &m_texture);
    glDeleteFramebuffers(1, &m_fbo);
}

void Renderer::adjustSize()
{
	if (_firstInit)
	{
		_firstInit = false;
	}
	else
	{
		glDeleteTextures(1, &m_texture);
		glBindTexture(GL_TEXTURE_2D, 0);
		glDeleteRenderbuffers(1, &m_rbo);
		glBindRenderbuffer(GL_RENDERBUFFER, 0);
	}
	glGenTextures(1, &m_texture);
	glBindTexture(GL_TEXTURE_2D, m_texture);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, m_width, m_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
	glBindTexture(GL_TEXTURE_2D, 0);

	glGenRenderbuffers(1, &m_rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, m_rbo);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, m_width, m_height);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);

	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_texture, 0);
	//必须使用rbo，它来处理深度和模板，否则模型会出现黑色区域
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, m_rbo);
}
