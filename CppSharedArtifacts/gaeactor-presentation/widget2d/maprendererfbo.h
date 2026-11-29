#ifndef MAPRENDERERFBO_H
#define MAPRENDERERFBO_H


#include <QObject>
#include <QOpenGLFunctions_4_5_Core>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QImage>
#include <memory>

class MapRendererFbo : public QObject, public QOpenGLFunctions_3_3_Core
{
    Q_OBJECT
public:

    typedef std::function<void (void)> render_callback;
    explicit MapRendererFbo(QOpenGLContext *context, QObject *parent = nullptr);
    ~MapRendererFbo();

    void render(int width, int height);
	unsigned getFbo();
    void begin();
    void end();
    uint32_t readPixel(unsigned int x, unsigned int y);
    void setRender_callback(render_callback newRender_callback);

private:
    void init();
    void uninit();
    void adjustSize();

private:
    MapRendererFbo(const MapRendererFbo &) = delete;
    MapRendererFbo &operator =(const MapRendererFbo &) = delete;
    MapRendererFbo(const MapRendererFbo &&) = delete;
    MapRendererFbo &operator =(const MapRendererFbo &&) = delete;

private:
    int m_width = 0;
    int m_height = 0;
    int m_viewportX = 0;
    int m_viewportY = 0;
    int m_viewportWidth = 0;
    int m_viewportHeight = 0;
    bool m_sizeChanged = true;

    unsigned m_fbo = 0;
    unsigned m_rbo = 0;
    unsigned m_texture = 0;

	bool _firstInit;
    QOpenGLContext *m_pcontext;

    render_callback m_render_callback;
};

#endif // RENDERER_H
