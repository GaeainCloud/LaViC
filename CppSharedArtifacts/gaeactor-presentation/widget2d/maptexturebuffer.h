#ifndef MAPTEXTUREBUFFER_H
#define MAPTEXTUREBUFFER_H

#include <QMutex>
#include <QOpenGLContext>

class MapTextureBuffer
{
public:
    static MapTextureBuffer *instance();

    bool ready() const { return m_ready; }

    void createTexture(QOpenGLContext *context);
    void deleteTexture(QOpenGLContext *context);

    void updateTexture(QOpenGLContext *context, int width, int height);
    void drawTexture(QOpenGLContext *context, int vertextCount);

private:
    MapTextureBuffer();
    ~MapTextureBuffer();

private:
    MapTextureBuffer(const MapTextureBuffer &) = delete;
    MapTextureBuffer &operator =(const MapTextureBuffer &) = delete;
    MapTextureBuffer(const MapTextureBuffer &&) = delete;
    MapTextureBuffer &operator =(const MapTextureBuffer &&) = delete;

private:
    mutable QMutex m_mutex;

    bool m_ready;

    unsigned m_texture;

	int m_width;
	int m_height;
};

#endif // TEXTUREBUFFER_H
