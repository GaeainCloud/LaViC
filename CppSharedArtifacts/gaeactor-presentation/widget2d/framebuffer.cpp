#include "framebuffer.hpp"

//#include <gles2/gl2.h>
#include <QDebug>
#include <QOpenGLExtraFunctions>


FrameBuffer::FrameBuffer(bool bPick)
    :m_pQOpenGLExtraFunctions(nullptr)
    ,m_bPick(bPick)
{
	_width = 0;
	_height = 0;
	_FBOID = 0;
	_RBOID = 0;
	_TEXTURID = 0;
}

void FrameBuffer::initOpenglFunc(QOpenGLExtraFunctions* _pQOpenGLExtraFunctions)
{
	m_pQOpenGLExtraFunctions=_pQOpenGLExtraFunctions;
}

void FrameBuffer::createFrameBuffer(int width, int height)
{
	_width = width;
	_height = height;

	m_pQOpenGLExtraFunctions->glGenTextures(1, &_TEXTURID);
	m_pQOpenGLExtraFunctions->glBindTexture(GL_TEXTURE_2D, _TEXTURID);
	//glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	//glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	m_pQOpenGLExtraFunctions->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	m_pQOpenGLExtraFunctions->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	m_pQOpenGLExtraFunctions->glTexImage2D(
		GL_TEXTURE_2D,      //! 指定是二维图片
		0,                  //! 指定为第一级别，纹理可以做mipmap,即lod,离近的就采用级别大的，远则使用较小的纹理
		GL_RGBA,            //! 纹理的使用的存储格式
		_width,
		_height,
		0,                  //! 是否的边
		GL_RGBA,                //! 数据的格式，bmp中，windows,操作系统中存储的数据是bgr格式
		GL_UNSIGNED_BYTE,   //! 数据是8bit数据
		0
	);
	m_pQOpenGLExtraFunctions->glBindTexture(GL_TEXTURE_2D, 0);

	m_pQOpenGLExtraFunctions->glGenFramebuffers(1, &_FBOID);
	m_pQOpenGLExtraFunctions->glBindFramebuffer(GL_FRAMEBUFFER, _FBOID);
#if 1

	m_pQOpenGLExtraFunctions->glGenRenderbuffers(1, &_RBOID);
	m_pQOpenGLExtraFunctions->glBindRenderbuffer(GL_RENDERBUFFER, _RBOID);
	m_pQOpenGLExtraFunctions->glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, _width, _height);

	m_pQOpenGLExtraFunctions->glBindRenderbuffer(GL_RENDERBUFFER, 0);

	m_pQOpenGLExtraFunctions->glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, _RBOID);
#else

	m_pQOpenGLExtraFunctions->glGenRenderbuffers(1, &colorBuffer);
	m_pQOpenGLExtraFunctions->glBindRenderbuffer(GL_RENDERBUFFER, colorBuffer);
	m_pQOpenGLExtraFunctions->glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA, _width, _height);

	m_pQOpenGLExtraFunctions->glBindRenderbuffer(GL_RENDERBUFFER, 0);

	m_pQOpenGLExtraFunctions->glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_RENDERBUFFER, colorBuffer);



	//将缓冲区渲染为深度缓冲区

	m_pQOpenGLExtraFunctions->glGenRenderbuffers(1,& depthBuffer);

	m_pQOpenGLExtraFunctions->glBindRenderbuffer(GL_RENDERBUFFER,depthBuffer);

	m_pQOpenGLExtraFunctions->glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, _width, _height);

	m_pQOpenGLExtraFunctions->glBindRenderbuffer(GL_RENDERBUFFER,0);

	//将渲染缓冲区作为深度缓冲区附加到fbo 

	m_pQOpenGLExtraFunctions->glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_COMPONENT,GL_RENDERBUFFER,depthBuffer);

	m_pQOpenGLExtraFunctions->glGenRenderbuffers(1,& stencilBuffer);

	m_pQOpenGLExtraFunctions->glBindRenderbuffer(GL_RENDERBUFFER, stencilBuffer);

	m_pQOpenGLExtraFunctions->glRenderbufferStorage(GL_RENDERBUFFER, GL_STENCIL_INDEX, width, height);

	m_pQOpenGLExtraFunctions->glBindRenderbuffer(GL_RENDERBUFFER, 0);

	//将渲染缓冲区附加到fbo作为模板缓冲区

	m_pQOpenGLExtraFunctions->glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_RENDERBUFFER, stencilBuffer);
#endif


	if (m_pQOpenGLExtraFunctions->glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
		qDebug() << "ERROR::FRAMEBUFFER:: Framebuffer is not complete!";
	m_pQOpenGLExtraFunctions->glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void FrameBuffer::begin()
{
	m_pQOpenGLExtraFunctions->glBindFramebuffer(GL_FRAMEBUFFER, _FBOID);
    m_pQOpenGLExtraFunctions->glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, _TEXTURID, 0);
#if 1
    m_pQOpenGLExtraFunctions->glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, _RBOID);
#else
	m_pQOpenGLExtraFunctions->glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_RENDERBUFFER, colorBuffer);
	m_pQOpenGLExtraFunctions->glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depthBuffer);
	m_pQOpenGLExtraFunctions->glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_RENDERBUFFER, stencilBuffer);
#endif
}


void FrameBuffer::end()
{
	m_pQOpenGLExtraFunctions->glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void FrameBuffer::resize(int width, int height)
{
	_width = width;
	_height = height;

#if 1
	m_pQOpenGLExtraFunctions->glBindRenderbuffer(GL_RENDERBUFFER, _RBOID);
    m_pQOpenGLExtraFunctions->glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, _width, _height);
#else
	m_pQOpenGLExtraFunctions->glBindRenderbuffer(GL_RENDERBUFFER, colorBuffer);
	m_pQOpenGLExtraFunctions->glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA, _width, _height);

    m_pQOpenGLExtraFunctions->glBindRenderbuffer(GL_RENDERBUFFER, depthBuffer);
	m_pQOpenGLExtraFunctions->glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, _width, _height);

	m_pQOpenGLExtraFunctions->glBindRenderbuffer(GL_RENDERBUFFER, stencilBuffer);
	m_pQOpenGLExtraFunctions->glRenderbufferStorage(GL_RENDERBUFFER, GL_STENCIL_INDEX, width, height);
#endif
	m_pQOpenGLExtraFunctions->glBindTexture(GL_TEXTURE_2D, _TEXTURID);
	m_pQOpenGLExtraFunctions->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	m_pQOpenGLExtraFunctions->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	m_pQOpenGLExtraFunctions->glTexImage2D(
		GL_TEXTURE_2D,      //! 指定是二维图片
		0,                  //! 指定为第一级别，纹理可以做mipmap,即lod,离近的就采用级别大的，远则使用较小的纹理
		GL_RGBA,            //! 纹理的使用的存储格式
		_width,
		_height,
		0,                  //! 是否的边
		GL_RGBA,                //! 数据的格式，bmp中，windows,操作系统中存储的数据是bgr格式
		GL_UNSIGNED_BYTE,   //! 数据是8bit数据
		0
	);
}

unsigned FrameBuffer::getTextureid()
{
    return _TEXTURID;
}

//#define SAVE_IMG

#ifdef SAVE_IMG
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>
#endif

uint32_t FrameBuffer::readPixel(unsigned int x, unsigned int y)
{
    m_pQOpenGLExtraFunctions->glBindFramebuffer(GL_READ_FRAMEBUFFER, _FBOID);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    // 从离屏缓冲区中读取像素颜色
    uint32_t color;
    glReadPixels(x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, &color);

#ifdef SAVE_IMG
    // 保存帧缓冲内容到图像
    std::vector<GLubyte> pixels(_width * _height * 4);
    glReadPixels(0, 0, _width, _height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());

    // 反转图像数据（因为OpenGL的坐标原点在左下角）
    std::vector<GLubyte> flippedPixels(_width * _height * 4);
    for (int y = 0; y < _height; ++y) {
        for (int x = 0; x < _width; ++x) {
            int srcIndex = (_height - y - 1) * _width + x;
            int dstIndex = y * _width + x;
            flippedPixels[dstIndex * 4 + 0] = pixels[srcIndex * 4 + 0];
            flippedPixels[dstIndex * 4 + 1] = pixels[srcIndex * 4 + 1];
            flippedPixels[dstIndex * 4 + 2] = pixels[srcIndex * 4 + 2];
            flippedPixels[dstIndex * 4 + 3] = pixels[srcIndex * 4 + 3];
        }
    }

    // 保存图像到文件
    stbi_write_png("H:/work/ww/image2.png", _width, _height, 4, flippedPixels.data(), _width * 4);
#endif
    glReadBuffer(GL_NONE);

    m_pQOpenGLExtraFunctions->glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);

    return color;
}

