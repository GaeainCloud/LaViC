#include "renderthread.h"
#include "renderer.h"
#include "texturebuffer.h"

#include <QDebug>
#include <QOpenGLContext>
#include <memory>

#include "QtOsgWidget.h"
#include "OSGManager.h"

RenderThread::RenderThread(QSurface *surface, QOpenGLContext *mainContext, QtOSGWidget *parent)
    : QThread(parent)
    , m_mainContext(mainContext)
    , m_surface(surface)
    , _glWidget(parent)
	, _setDefaultFboId(false)
    , _pause(true)//默认暂停渲染，接收到场景准备好信号之后再启动
{
    m_renderContext = new QOpenGLContext;
    m_renderContext->setFormat(m_mainContext->format());
    m_renderContext->setShareContext(m_mainContext);
    m_renderContext->create();
    m_renderContext->moveToThread(this);

	_lastFrameStartTime.setStartTick(0);
}

RenderThread::~RenderThread()
{
    m_running = false;
    wait();
}

QMutex *RenderThread::getRendererMutex()
{
    return &_renderOSGSceneMutex;
}

// called in UI thread
void RenderThread::setNewSize(int width, int height)
{
    QMutexLocker lock(&_resizeMutex);
    m_width = width;
    m_height = height;
}


void RenderThread::stop()
{
    m_running = false;
}

void RenderThread::slotSetRendererPause(bool b)
{
    _pause=b;
    //唤醒线程继续渲染
    if(b==false)
    {
        mutex.lock();
//        qDebug()<<"RenderThread::slotSetRendererPause, condition.wakeAll()\n";
        condition.wakeAll();
        mutex.unlock();
    }
}

// called in render thread
void RenderThread::run()
{
    m_renderContext->makeCurrent(m_surface);

    TextureBuffer::instance()->createTexture(m_renderContext);

    Renderer renderer;

    while (m_running)
    {
        //线程暂停渲染
        if(_pause)
        {
            mutex.lock();
//            qDebug()<<"RenderThread::run(), condition.wait(&mutex)\n";
            condition.wait(&mutex);
            mutex.unlock();
        }

        int width = 512;
        int height = 512;
        {
            QMutexLocker lock(&_resizeMutex);
            width = m_width;
            height = m_height;
        }
		if (!_setDefaultFboId&&_glWidget->isVisible())
		{
			//如果不设置fbo，oe加载shp会直接导致程序卡死
			// set set the default FBO-id. 
			// this id will be used when the rendering-backend is finished with RTT FBOs 
			GLuint defaultFboId = _glWidget->defaultFramebufferObject();
			auto renderFbo = renderer.getFbo();
            //_glWidget->_gw->setDefaultFboId(defaultFboId);//这里不能绑定glwidget的默认fbo
            _glWidget->pOSGManager()->getWindow()->setDefaultFboId(renderFbo);//因为osg是在m_renderContext下绘制的，这个问题困扰了很久才尝试解决掉
			_setDefaultFboId = true;
		}
        {
            QMutexLocker lock(&_renderOSGSceneMutex);
            renderer.render(width, height, _glWidget);
        }
        TextureBuffer::instance()->updateTexture(m_renderContext, width, height);
		//通知GLWidget::update
        emit imageReady();
    }

    TextureBuffer::instance()->deleteTexture(m_renderContext);
}
