#include "QtOsgWidget.h"
#include "SceneData.h"
#include <osgGA/EventQueue>
#include <osg/vec3>
#include "OSGManager.h"
#include "renderthread.h"

#include <gdal.h>
#include "texturebuffer.h"
namespace
{
	float vertices[] =
	{
		-1.0f, -1.0f, 0.0f, 0.0f,
		-1.0f, 1.0f, 0.0f, 1.0f,
		1.0f, -1.0f, 1.0f, 0.0f,
		-1.0f, 1.0f, 0.0f, 1.0f,
		1.0f, 1.0f, 1.0f, 1.0f,
		1.0f, -1.0f, 1.0f, 0.0f,
	};
}

class QtKeyboardMouseMap
{
private:
	struct tagKey
	{
		int osgId;
		bool bPressedStatus;
		tagKey()
		{
			osgId = 0;
			bPressedStatus = false;
		}
		tagKey(int id, bool bPressed = false)
		{
			osgId = id;
			bPressedStatus = bPressed;
		}
	};

public:
	QtKeyboardMouseMap()
	{
		mKeyMap[Qt::Key_Escape] = tagKey(osgGA::GUIEventAdapter::KEY_Escape);
		mKeyMap[Qt::Key_Delete] = tagKey(osgGA::GUIEventAdapter::KEY_Delete);
		mKeyMap[Qt::Key_Home] = tagKey(osgGA::GUIEventAdapter::KEY_Home);
		mKeyMap[Qt::Key_Enter] = tagKey(osgGA::GUIEventAdapter::KEY_KP_Enter);
		mKeyMap[Qt::Key_End] = tagKey(osgGA::GUIEventAdapter::KEY_End);
		mKeyMap[Qt::Key_Return] = tagKey(osgGA::GUIEventAdapter::KEY_Return);
		mKeyMap[Qt::Key_PageUp] = tagKey(osgGA::GUIEventAdapter::KEY_Page_Up);
		mKeyMap[Qt::Key_PageDown] = tagKey(osgGA::GUIEventAdapter::KEY_Page_Down);
		mKeyMap[Qt::Key_Left] = tagKey(osgGA::GUIEventAdapter::KEY_Left);
		mKeyMap[Qt::Key_Right] = tagKey(osgGA::GUIEventAdapter::KEY_Right);
		mKeyMap[Qt::Key_Up] = tagKey(osgGA::GUIEventAdapter::KEY_Up);
		mKeyMap[Qt::Key_Down] = tagKey(osgGA::GUIEventAdapter::KEY_Down);
		mKeyMap[Qt::Key_Backspace] = tagKey(osgGA::GUIEventAdapter::KEY_BackSpace);
		mKeyMap[Qt::Key_Tab] = tagKey(osgGA::GUIEventAdapter::KEY_Tab);
		mKeyMap[Qt::Key_Space] = tagKey(osgGA::GUIEventAdapter::KEY_Space);
		mKeyMap[Qt::Key_Delete] = tagKey(osgGA::GUIEventAdapter::KEY_Delete);
		mKeyMap[Qt::Key_Alt] = tagKey(osgGA::GUIEventAdapter::KEY_Alt_L);
		mKeyMap[Qt::Key_Shift] = tagKey(osgGA::GUIEventAdapter::KEY_Shift_L);
		mKeyMap[Qt::Key_Control] = tagKey(osgGA::GUIEventAdapter::KEY_Control_L);
		mKeyMap[Qt::Key_Meta] = tagKey(osgGA::GUIEventAdapter::KEY_Meta_L);

		mKeyMap[Qt::Key_F1] = tagKey(osgGA::GUIEventAdapter::KEY_F1);
		mKeyMap[Qt::Key_F2] = tagKey(osgGA::GUIEventAdapter::KEY_F2);
		mKeyMap[Qt::Key_F3] = tagKey(osgGA::GUIEventAdapter::KEY_F3);
		mKeyMap[Qt::Key_F4] = tagKey(osgGA::GUIEventAdapter::KEY_F4);
		mKeyMap[Qt::Key_F5] = tagKey(osgGA::GUIEventAdapter::KEY_F5);
		mKeyMap[Qt::Key_F6] = tagKey(osgGA::GUIEventAdapter::KEY_F6);
		mKeyMap[Qt::Key_F7] = tagKey(osgGA::GUIEventAdapter::KEY_F7);
		mKeyMap[Qt::Key_F8] = tagKey(osgGA::GUIEventAdapter::KEY_F8);
		mKeyMap[Qt::Key_F9] = tagKey(osgGA::GUIEventAdapter::KEY_F9);
		mKeyMap[Qt::Key_F10] = tagKey(osgGA::GUIEventAdapter::KEY_F10);
		mKeyMap[Qt::Key_F11] = tagKey(osgGA::GUIEventAdapter::KEY_F11);
		mKeyMap[Qt::Key_F12] = tagKey(osgGA::GUIEventAdapter::KEY_F12);
		mKeyMap[Qt::Key_F13] = tagKey(osgGA::GUIEventAdapter::KEY_F13);
		mKeyMap[Qt::Key_F14] = tagKey(osgGA::GUIEventAdapter::KEY_F14);
		mKeyMap[Qt::Key_F15] = tagKey(osgGA::GUIEventAdapter::KEY_F15);
		mKeyMap[Qt::Key_F16] = tagKey(osgGA::GUIEventAdapter::KEY_F16);
		mKeyMap[Qt::Key_F17] = tagKey(osgGA::GUIEventAdapter::KEY_F17);
		mKeyMap[Qt::Key_F18] = tagKey(osgGA::GUIEventAdapter::KEY_F18);
		mKeyMap[Qt::Key_F19] = tagKey(osgGA::GUIEventAdapter::KEY_F19);
		mKeyMap[Qt::Key_F20] = tagKey(osgGA::GUIEventAdapter::KEY_F20);

		mKeyMap[Qt::Key_hyphen] = tagKey('-');
		mKeyMap[Qt::Key_Equal] = tagKey('=');

		mKeyMap[Qt::Key_division] = tagKey(osgGA::GUIEventAdapter::KEY_KP_Divide);
		mKeyMap[Qt::Key_multiply] = tagKey(osgGA::GUIEventAdapter::KEY_KP_Multiply);
		mKeyMap[Qt::Key_Minus] = tagKey('-');
		mKeyMap[Qt::Key_Plus] = tagKey('+');
		mKeyMap[Qt::Key_Insert] = tagKey(osgGA::GUIEventAdapter::KEY_KP_Insert);
		//mKeyMap[Qt::Key_Delete] = tagKey(osgGA::GUIEventAdapter::KEY_KP_Delete);

// 		mMouseMap[Qt::LeftButton] = tagKey(osgGA::GUIEventAdapter::LEFT_MOUSE_BUTTON);
// 		mMouseMap[Qt::MidButton] = tagKey(osgGA::GUIEventAdapter::MIDDLE_MOUSE_BUTTON);
// 		mMouseMap[Qt::RightButton] = tagKey(osgGA::GUIEventAdapter::RIGHT_MOUSE_BUTTON);
		mMouseMap[Qt::LeftButton] = tagKey(1);
		mMouseMap[Qt::MidButton] = tagKey(2);
		mMouseMap[Qt::RightButton] = tagKey(3);
		mMouseMap[Qt::NoButton] = tagKey(0);
	}

	~QtKeyboardMouseMap()
	{
	}

	int remapKey(QKeyEvent* event)
	{
		KeyMouseMap::iterator itr = mKeyMap.find(event->key());
		if (itr == mKeyMap.end())
		{
			return int(*(event->text().toLatin1().data()));
		}
		else
			return itr->second.osgId;
	}

	void setKeyPressed(QKeyEvent* event, bool bPressed)
	{
		KeyMouseMap::iterator itr = mKeyMap.find(event->key());
		if (itr != mKeyMap.end())
		{
			itr->second.bPressedStatus = bPressed;
		}
	}

	int getKeyPressed(Qt::Key key)
	{
		KeyMouseMap::iterator itr = mKeyMap.find(key);
		if (itr != mKeyMap.end())
		{
			return itr->second.bPressedStatus;
		}
		return false;
	}
	int remapMouse(QMouseEvent* event)
	{
		KeyMouseMap::iterator itr = mMouseMap.find(event->button());
		if (itr != mMouseMap.end())
		{
			return itr->second.osgId;
		}
		return 0;
	}
	void setMousePressed(QMouseEvent* event, bool bPressed)
	{
		KeyMouseMap::iterator itr = mMouseMap.find(event->button());
		if (itr != mMouseMap.end())
		{
			itr->second.bPressedStatus = bPressed;
		}
	}

	int getMousePressed(Qt::MouseButton key)
	{
		KeyMouseMap::iterator itr = mMouseMap.find(key);
		if (itr != mMouseMap.end())
		{
			return itr->second.bPressedStatus;
		}
		return false;
	}

private:
	typedef std::map<unsigned int, tagKey> KeyMouseMap;
	KeyMouseMap mKeyMap;
	KeyMouseMap mMouseMap;
};

static QtKeyboardMouseMap s_QtKeyboardMap;
QtOSGWidget::QtOSGWidget(E_OSG_SHOW_TYPE show_type, QWidget *parent /*= 0*/)
    : QOpenGLWidget(parent),
    m_show_type(show_type),
    m_WIDGET_CALLBACK(nullptr)
{
    // 注册所有的OGR驱动
    OGRRegisterAll();
	QSurfaceFormat format;
	format.setSamples(16);
	this->setFormat(format);
	setFocusPolicy(Qt::StrongFocus);
	setMouseTracking(true);
	//this->setWindowFlags(Qt::FramelessWindowHint);
    this->setAttribute(Qt::WA_TranslucentBackground);

	init();
}

QtOSGWidget::~QtOSGWidget()
{
	if (m_thread&&m_thread->isRunning())
	{
		m_thread->slotSetRendererPause(false);
		m_thread->stop();
		m_thread->quit();
		m_thread->wait();
		//��Ϊ�߳��õ���QWaitCondition�������������ﲻ��wait����������޷���ȫ�˳�
		m_thread->terminate();
		//m_thread->wait();
		delete m_thread;
	}
	if (m_pOSGManager)
	{
		delete m_pOSGManager;
		m_pOSGManager = nullptr;
	}    
}

void QtOSGWidget::init()
{
    switch (m_show_type) {
    case E_OSG_SHOW_TYPE_MAP:
    {
        m_pOSGManager = new OSGManager(OSGManager::E_OSG_TYPE_MAP,this);
    }
        break;
    case E_OSG_SHOW_TYPE_MODEL:
    {
        m_pOSGManager = new OSGManager(OSGManager::E_OSG_TYPE_MODEL,this);
    }
        break;
    case E_OSG_SHOW_TYPE_MODEL2:
    {
        m_pOSGManager = new OSGManager(OSGManager::E_OSG_TYPE_MODEL2,this);
    }
    break;
    default:
        break;
    }

    m_pOSGManager->initOSG(this->x(), this->y(), this->width(), this->height());
}



void QtOSGWidget::updateFrame()
{
	if (m_pOSGManager)
	{
		m_pOSGManager->updateFrame();
	}
}

QMutex *QtOSGWidget::getRendererMutex()
{
    return m_thread->getRendererMutex();
}

void QtOSGWidget::updateViewPoint(const double &lon, const double &lat, const double &z, const double &heading, const double &pitch, const double &range)
{
    m_pOSGManager->updateViewPoint(lon, lat, z, heading, pitch, range);
}


void QtOSGWidget::updateEntityTracking(const UINT64& agentid,
                                       const double &lon,
                                       const double &lat,
                                       const double &hgt,
                                       const double &roll,
                                       const double &pitch,
                                       const double &yaw)
{
	if (m_pOSGManager)
	{
        m_pOSGManager->updateEntityPos(agentid, lon, lat ,hgt,roll,pitch,yaw);
    }
}

void QtOSGWidget::initNode(const uint64_t &agentid, const QString& name, const int &itype, const QString &modelpath, const double &lon, const double &lat, const double &hgt, const double &roll, const double &pitch, const double &yaw, const float &modelsize, const QColor &lineColor, const QColor &fillColor, const float &lineWidth)
{
    if (m_pOSGManager)
    {
        m_pOSGManager->initNode(agentid,name, itype, modelpath, lon, lat ,hgt,roll,pitch,yaw,modelsize,lineColor,fillColor,lineWidth);
    }
}

void QtOSGWidget::updatePosList(const uint64_t &agentid,
                                const std::vector<std::tuple<double, double, double> > &poslist,
                                std::vector<double>&& llaList_down,
                                const std::vector<std::tuple<QColor,QColor>>& cls)
{
    if (m_pOSGManager)
    {
        std::vector<osg::Vec3d> poslist_;
        poslist_.resize(poslist.size());
        for(int index = 0; index < poslist.size();index ++)
        {
            osg::Vec3d val(std::move(std::get<0>(poslist.at(index))),
                           std::move(std::get<1>(poslist.at(index))),
                           std::move(std::get<2>(poslist.at(index))));
            poslist_[index] = (std::move(val));
        }


        std::vector<std::tuple<osg::Vec4,osg::Vec4>> cls_;
        cls_.resize(cls.size());
        for(int index = 0; index < cls.size();index ++)
        {
            osg::Vec4 cl1 = osg::Vec4(std::get<0>(cls.at(index)).red()/255.0f,
                                     std::get<0>(cls.at(index)).green()/255.0f,
                                     std::get<0>(cls.at(index)).blue()/255.0f,
                                     std::get<0>(cls.at(index)).alpha()/255.0f);


            osg::Vec4 cl2 = osg::Vec4(std::get<1>(cls.at(index)).red()/255.0f,
                                      std::get<1>(cls.at(index)).green()/255.0f,
                                      std::get<1>(cls.at(index)).blue()/255.0f,
                                      std::get<1>(cls.at(index)).alpha()/255.0f);
            cls_[index] = std::make_tuple(cl1,cl2);
        }
        m_pOSGManager->updatePosList(agentid, std::move(poslist_),std::move(llaList_down), std::move(cls_));
    }
}

void QtOSGWidget::updateLineColor(const uint64_t &agentid, const QColor &lineColor)
{
    if (m_pOSGManager)
    {
        m_pOSGManager->updateLineColor(agentid,lineColor);
    }
}

void QtOSGWidget::updateLineWidth(const uint64_t &agentid, const float &lineWidth)
{
    if (m_pOSGManager)
    {
        m_pOSGManager->updateLineWidth(agentid,lineWidth);
    }
}

void QtOSGWidget::clearEntityTracking(const UINT64 &agentid)
{
    if (m_pOSGManager)
    {
        m_pOSGManager->clearEntityTracking(agentid);
    }
}

void QtOSGWidget::clearAll()
{
    if (m_pOSGManager)
    {
        m_pOSGManager->clearAll();
    }
}

void QtOSGWidget::visibleEntityTracking(const UINT64& agentid, bool bShow, const UINT64 &evisiable_attr)
{
    if (m_pOSGManager)
    {
        m_pOSGManager->visibleEntityTracking(agentid, evisiable_attr, bShow);
    }
}

void QtOSGWidget::paintGL()
{
	glViewport(0, 0, width(), height());

	m_program->bind();

	if (TextureBuffer::instance()->ready())
	{
		TextureBuffer::instance()->drawTexture(QOpenGLContext::currentContext(), sizeof(vertices) / sizeof(float) / 4);
	}

	m_program->release();
}

void QtOSGWidget::resizeGL(int width, int height)
{
	m_thread->setNewSize(width, height);
	auto pixelRatio = QApplication::desktop()->devicePixelRatio();//this->devicePixelRatio();
	m_pOSGManager->resizeGL(this->x(), this->y(), width, height, pixelRatio);
}

void QtOSGWidget::initializeGL()
{

	initRenderThread();

	/*qDebug() << */initializeOpenGLFunctions();

	//    glEnable(GL_DEBUG_OUTPUT);
	//    glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
	//    glDebugMessageCallback(glDebugOutput, nullptr);

	char vertexShaderSource[] =
		"#version 330\n"
		"layout (location = 0) in vec2 vPos;\n"
		"layout (location = 1) in vec2 texCoord;\n"
		"out vec2 TexCoord;\n"
		"void main()\n"
		"{\n"
		"   gl_Position = vec4(vPos, 0.0, 1.0);\n"
		"   TexCoord = texCoord;\n"
		"}\n";
	char fragmentShaderSource[] =
		"#version 330\n"
		"out vec4 FragColor;\n"
		"in vec2 TexCoord;\n"
		"uniform sampler2D ourTexture;\n"
		"void main()\n"
		"{\n"
		"   FragColor = texture(ourTexture, TexCoord);\n"
		"}\n";
	/*char fragmentShaderSource[] =
		"#version 120\n"
		"void main()\n"
		"{\n"
		"   gl_FragColor = vec4(1,0,0,1);\n"
		"}\n";*/

	m_program.reset(new QOpenGLShaderProgram);
	m_program->addShaderFromSourceCode(QOpenGLShader::Vertex, vertexShaderSource);
	m_program->addShaderFromSourceCode(QOpenGLShader::Fragment, fragmentShaderSource);
	bool berr = m_program->link();

	//glGenVertexArrays(1, &m_vao);
	//glBindVertexArray(m_vao);

	glGenBuffers(1, &m_vbo);
	glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), reinterpret_cast<void *>(0));
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), reinterpret_cast<void *>(2 * sizeof(float)));
	glEnableVertexAttribArray(0);
	glEnableVertexAttribArray(1);

	//glBindVertexArray(0);
}

void QtOSGWidget::keyPressEvent(QKeyEvent *event)
{
	int value = s_QtKeyboardMap.remapKey(event);
	s_QtKeyboardMap.setKeyPressed(event, true);
	m_pOSGManager->dealEvent(OSGManager::E_EVENT_KEY_PRESS, value);
    QOpenGLWidget::keyPressEvent(event);
}

void QtOSGWidget::keyReleaseEvent(QKeyEvent *event)
{
	if (event->isAutoRepeat())
	{
		event->ignore();
	}
	else
	{
		if (Qt::Key_Escape != event->key())
		{
			int value = s_QtKeyboardMap.remapKey(event);
			s_QtKeyboardMap.setKeyPressed(event, false);
			m_pOSGManager->dealEvent(OSGManager::E_EVENT_KEY_RELEASE, value);
		}
	}
    QOpenGLWidget::keyReleaseEvent(event);
}

void QtOSGWidget::mouseMoveEvent(QMouseEvent *event)
{
	m_pOSGManager->dealEvent(OSGManager::E_EVENT_MOUSE_MOVE, event->x(), event->y());
    QOpenGLWidget::mouseMoveEvent(event);
}

void QtOSGWidget::mousePressEvent(QMouseEvent *event)
{
	int button = s_QtKeyboardMap.remapMouse(event);
	s_QtKeyboardMap.setMousePressed(event, true);
	m_pOSGManager->dealEvent(OSGManager::E_EVENT_MOUSE_PRESS, event->x(), event->y(), button);
    //if(event->button() == Qt::RightButton)
    //{
    //    m_pOSGManager->dispalyModelFocus();
    //}
    QOpenGLWidget::mousePressEvent(event);
}

void QtOSGWidget::mouseReleaseEvent(QMouseEvent *event)
{
	int button = s_QtKeyboardMap.remapMouse(event);
	s_QtKeyboardMap.setMousePressed(event, false);
	m_pOSGManager->dealEvent(OSGManager::E_EVENT_MOUSE_RELEASE, event->x(), event->y(), button);
    QOpenGLWidget::mouseReleaseEvent(event);
}

void QtOSGWidget::mouseDoubleClickEvent(QMouseEvent *event)
{
	int button = s_QtKeyboardMap.remapMouse(event);
	m_pOSGManager->dealEvent(OSGManager::E_EVENT_MOUSE_DOUBLECLICK, event->x(), event->y(), button);
    QOpenGLWidget::mouseDoubleClickEvent(event);
}

void QtOSGWidget::wheelEvent(QWheelEvent *event)
{
	int delta = event->delta();
	m_pOSGManager->dealEvent(OSGManager::E_EVENT_MOUSE_WHEEL, delta);
    QOpenGLWidget::wheelEvent(event);
}



void QtOSGWidget::closeEvent(QCloseEvent *event)
{
	m_thread->slotSetRendererPause(false);
	m_thread->stop();
    QOpenGLWidget::closeEvent(event);
}

void QtOSGWidget::showEvent(QShowEvent *event)
{
	m_thread->slotSetRendererPause(false);
    QOpenGLWidget::showEvent(event);
}

void QtOSGWidget::hideEvent(QHideEvent *event)
{
	m_thread->slotSetRendererPause(true);
    QOpenGLWidget::hideEvent(event);
}

void QtOSGWidget::initRenderThread()
{
	auto context = QOpenGLContext::currentContext();
	auto mainSurface = context->surface();
	auto version = context->format().version();

	auto renderSurface = new QOffscreenSurface(nullptr, this);
	renderSurface->setFormat(context->format());
	renderSurface->create();

	context->doneCurrent();
	m_thread = new RenderThread(renderSurface, context, this);
	context->makeCurrent(mainSurface);

	connect(m_thread, &RenderThread::imageReady, this, [this]() {
		update();
	}, Qt::QueuedConnection);
	m_thread->start();

    //֪ͨBaseSceneWidget
    emit signalInitRenderThreadDone();
}

OSGManager *QtOSGWidget::pOSGManager() const
{
    return m_pOSGManager;
}

QtOSGWidget::E_OSG_SHOW_TYPE QtOSGWidget::show_type() const
{
    return m_show_type;
}

double QtOSGWidget::getPositionElevation(double lon, double lat)
{
    if (m_pOSGManager)
    {
        return m_pOSGManager->getPositionElevation(lon,lat);
    }
    return 0.0;
}

void QtOSGWidget::setWidgetCallback(WIDGET_CALLBACK _WIDGET_CALLBACK)
{
    m_WIDGET_CALLBACK = std::move(_WIDGET_CALLBACK);
}

void QtOSGWidget::PickNodePointCallBack(const tagCallBackParams &_tagCallBackParams)
{
    if(m_WIDGET_CALLBACK)
    {
        m_WIDGET_CALLBACK(_tagCallBackParams);
    }
}

void QtOSGWidget::focusNode(const std::string &planetname)
{
    if (m_pOSGManager)
    {
        m_pOSGManager->focusNode(planetname);
    }
}

void QtOSGWidget::focusPoint(const osg::Vec3 &pt, const double &r)
{
    if (m_pOSGManager)
    {
        m_pOSGManager->focusPoint(pt,r);
    }
}


