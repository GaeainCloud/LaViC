#ifndef FRAMEBUFFER_H
#define FRAMEBUFFER_H

#include <stdint.h>
class QOpenGLExtraFunctions;
class FrameBuffer
{

public:
    FrameBuffer(bool bPick);
public:
	void initOpenglFunc(QOpenGLExtraFunctions* _pQOpenGLExtraFunctions);
	void createFrameBuffer(int width, int height);
	void begin();
	void end();
	void resize(int width, int height);

	unsigned getTextureid();

    uint32_t readPixel(unsigned int x, unsigned int y);
private:
	unsigned    _width;
	unsigned    _height;
	unsigned    _FBOID;
	unsigned    _RBOID;
	unsigned    colorBuffer;
	unsigned    depthBuffer;
	unsigned    stencilBuffer;
	unsigned    _TEXTURID;
    bool m_bPick;
	QOpenGLExtraFunctions* m_pQOpenGLExtraFunctions;
};
#endif
