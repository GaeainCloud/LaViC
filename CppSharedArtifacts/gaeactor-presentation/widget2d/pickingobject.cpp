/*
        Copyright 2011 Etay Meiri

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/


#include <stdio.h>

#include "pickingobject.h"
#include <QOpenGLExtraFunctions>
#define GLCheckError() (glGetError() == GL_NO_ERROR)

PickingObject::PickingObject(QOpenGLExtraFunctions *_pQOpenGLExtraFunctions)
    :m_pQOpenGLExtraFunctions(_pQOpenGLExtraFunctions)
{
    m_fbo = 0;
    m_pickingcolor = 0;
    m_depthbuffer = 0;

    m_pQOpenGLExtraFunctions->glGenFramebuffers(1, &m_fbo);

    m_pQOpenGLExtraFunctions->glGenRenderbuffers(1, &m_pickingcolor);

    m_pQOpenGLExtraFunctions->glGenRenderbuffers(1, &m_depthbuffer);
}

PickingObject::~PickingObject()
{
    release();
}


bool PickingObject::Init(unsigned int WindowWidth, unsigned int WindowHeight)
{
    if(m_width == WindowWidth && m_height == WindowHeight)
    {
        return true;
    }

    m_width = WindowWidth;
    m_height = WindowHeight;
    // 创建离屏缓冲区并绑定
    m_pQOpenGLExtraFunctions->glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);

    // 创建颜色缓冲区并绑定
    m_pQOpenGLExtraFunctions->glBindRenderbuffer(GL_RENDERBUFFER, m_pickingcolor);
    m_pQOpenGLExtraFunctions->glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, WindowWidth, WindowHeight);
    m_pQOpenGLExtraFunctions->glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, m_pickingcolor);

    // 创建深度缓冲区并绑定
    m_pQOpenGLExtraFunctions->glBindRenderbuffer(GL_RENDERBUFFER, m_depthbuffer);
    m_pQOpenGLExtraFunctions->glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, WindowWidth, WindowHeight);
    m_pQOpenGLExtraFunctions->glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, m_depthbuffer);

////    // Create the texture object for the depth buffer

    glReadBuffer(GL_NONE);
    glDrawBuffer(GL_COLOR_ATTACHMENT0);

    // Verify that the FBO is correct
    GLenum Status = m_pQOpenGLExtraFunctions->glCheckFramebufferStatus(GL_FRAMEBUFFER);

    if (Status != GL_FRAMEBUFFER_COMPLETE) {
        printf("FB error, status: 0x%x\n", Status);
        return false;
    }

////    // Restore the default framebuffer
    m_pQOpenGLExtraFunctions->glBindRenderbuffer(GL_RENDERBUFFER, 0);
    m_pQOpenGLExtraFunctions->glBindFramebuffer(GL_FRAMEBUFFER, 0);

    return GLCheckError();
}


void PickingObject::EnableWriting()
{
    m_pQOpenGLExtraFunctions->glBindFramebuffer(GL_DRAW_FRAMEBUFFER, m_fbo);
//    m_pQOpenGLExtraFunctions->glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, m_pickingcolor);

//    m_pQOpenGLExtraFunctions->glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, m_depthbuffer);
}


void PickingObject::DisableWriting()
{
    m_pQOpenGLExtraFunctions->glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
//    m_pQOpenGLExtraFunctions->glBindRenderbuffer(GL_RENDERBUFFER, 0);
}

//#define SAVE_IMG

#ifdef SAVE_IMG
#include <stb_image_write.h>
#endif

uint32_t PickingObject::ReadPixel(unsigned int x, unsigned int y)
{
    m_pQOpenGLExtraFunctions->glBindFramebuffer(GL_READ_FRAMEBUFFER, m_fbo);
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

    m_pQOpenGLExtraFunctions->glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);

    return color;
}

void PickingObject::release()
{
    if (m_fbo != 0) {
        m_pQOpenGLExtraFunctions->glDeleteFramebuffers(1, &m_fbo);
    }

    if (m_pickingcolor != 0) {
        glDeleteTextures(1, &m_pickingcolor);
    }

    if (m_depthbuffer != 0) {
        glDeleteTextures(1, &m_depthbuffer);
    }
}
