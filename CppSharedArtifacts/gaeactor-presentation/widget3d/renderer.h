#ifndef RENDERER_H
#define RENDERER_H


#include <QObject>
#include <QOpenGLFunctions_4_5_Core>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QImage>
#include <memory>

class QtOSGWidget;

class Renderer : public QObject, public QOpenGLFunctions_3_3_Core
{
    Q_OBJECT
public:
    explicit Renderer(QObject *parent = nullptr);
    ~Renderer();

    void render(int width, int height, QtOSGWidget* glWidget);
    unsigned getFbo();
private:
    void init();
    void uninit();
    void adjustSize();

private:
    Renderer(const Renderer &) = delete;
    Renderer &operator =(const Renderer &) = delete;
    Renderer(const Renderer &&) = delete;
    Renderer &operator =(const Renderer &&) = delete;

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
};

#endif // RENDERER_H
