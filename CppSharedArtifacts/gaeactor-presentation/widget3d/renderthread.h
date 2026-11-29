#ifndef RENDERTHREAD_H
#define RENDERTHREAD_H

#include <QThread>
#include <QImage>
#include <QMutex>
#include <QWaitCondition>
#include <QOpenGLFunctions>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <osg/Timer>

class QtOSGWidget;

class RenderThread : public QThread, public QOpenGLFunctions
{
    Q_OBJECT

public:
    RenderThread(QSurface *surface, QOpenGLContext *mainContext, QtOSGWidget *parent = nullptr);
    ~RenderThread();

    QMutex* getRendererMutex();

    void setNewSize(int width, int height);
	void stop();
signals:
    void imageReady();
public slots:
    void slotSetRendererPause(bool b);
protected:
    void run() override;

private:
    RenderThread(const RenderThread &) = delete;
    RenderThread &operator =(const RenderThread &) = delete;
    RenderThread(const RenderThread &&) = delete;
    RenderThread &operator =(const RenderThread &&) = delete;

private:
    bool m_running = true;

    int m_width = 100;
    int m_height = 100;
    QMutex _resizeMutex;

    QOpenGLContext *m_mainContext;
    QOpenGLContext *m_renderContext = nullptr;
    QSurface *m_surface;

	QtOSGWidget* _glWidget;
	bool _setDefaultFboId;
    osg::Timer _lastFrameStartTime;

    QMutex _renderOSGSceneMutex;

    bool _pause=false;
    QMutex mutex;
    QWaitCondition condition;
};

#endif // RENDERTHREAD_H
