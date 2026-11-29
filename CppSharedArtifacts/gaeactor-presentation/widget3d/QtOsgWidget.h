#pragma once

#include <stdlib.h>
#include <stdio.h>
#include <iostream>

#include <QApplication>
#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <Qt3DInput/QMouseEvent>
#include <Qt3DInput/QWheelEvent>
#include <QtWidgets/QDesktopWidget>
#include <QtGui/QScreen>
#include <QtCore/QtGlobal>
#include <QtGui/QWindow>
#include <QMutex>
#include <osg/Node>
#include "gaeactor_presentation_global.h"
#include "CommDef.h"

class OSGManager;
class RenderThread;
class GAEACTOR_PRESENTATION_EXPORT QtOSGWidget : public QOpenGLWidget, public QOpenGLFunctions
{
	Q_OBJECT
public:
    enum E_OSG_SHOW_TYPE
    {
        E_OSG_SHOW_TYPE_MAP,
        E_OSG_SHOW_TYPE_MODEL,
        E_OSG_SHOW_TYPE_MODEL2
    };


    QtOSGWidget(E_OSG_SHOW_TYPE show_type, QWidget *parent = nullptr);
    virtual ~QtOSGWidget();
	void updateFrame();

    QMutex* getRendererMutex();

    void updateViewPoint(const double &lon,
                         const double &lat,
                         const double & z = 2,
                         const double & heading = 0,
                         const double & pitch = -60.0,
                         const double & range = 1e6);

    void updateEntityTracking(const UINT64& agentid,
                              const double &lon,
                              const double &lat,
                              const double &hgt,
                              const double &roll,
                              const double &pitch,
                              const double &yaw);


    void initNode(const uint64_t& agentid,
                  const QString& name,
                  const int &itype,
                  const QString &modelpath,
                  const double &lon,
                  const double &lat,
                  const double &hgt,
                  const double &roll,
                  const double &pitch,
                  const double &yaw,
                  const float &modelsize = 1.0f,
                  const QColor &lineColor = QColor(255,255,0,255),
                  const QColor &fillColor = QColor(255,255,0,255),
                  const float &lineWidth = 1.0f);

    void updatePosList(const uint64_t &agentid,
                       const std::vector<std::tuple<double, double, double> > &poslist,
                       std::vector<double>&& llaList_down = std::vector<double>(),
                       const std::vector<std::tuple<QColor,QColor>>& cls = std::vector<std::tuple<QColor,QColor>>());


    void updateLineColor(const uint64_t &agentid,const QColor& lineColor);
    void updateLineWidth(const uint64_t &agentid,const float& lineWidth);

    void clearEntityTracking(const UINT64& agentid);
    void clearAll();

    enum E_VISIABLE_ATTRIBUTE
    {
        E_VISIABLE_ATTRIBUTE_TRACKING_LINE = 0x01,
        E_VISIABLE_ATTRIBUTE_TRACKING_PLANE = 0x02,
        E_VISIABLE_ATTRIBUTE_TRACKING = E_VISIABLE_ATTRIBUTE_TRACKING_LINE | E_VISIABLE_ATTRIBUTE_TRACKING_PLANE,
        E_VISIABLE_ATTRIBUTE_TAIL = 0x04,
        E_VISIABLE_ATTRIBUTE_MODEL = 0x08,
        E_VISIABLE_ATTRIBUTE_LABEL = 0x10,
        E_VISIABLE_ATTRIBUTE_ALL = (E_VISIABLE_ATTRIBUTE_TRACKING_LINE|
                                    E_VISIABLE_ATTRIBUTE_TRACKING_PLANE|
                                    E_VISIABLE_ATTRIBUTE_TAIL|
                                    E_VISIABLE_ATTRIBUTE_MODEL|
                                    E_VISIABLE_ATTRIBUTE_MODEL|
                                    E_VISIABLE_ATTRIBUTE_LABEL)
    };

    void visibleEntityTracking(const UINT64& agentid, bool bShow,const UINT64& evisiable_attr = E_VISIABLE_ATTRIBUTE_ALL);
    E_OSG_SHOW_TYPE show_type() const;

    double getPositionElevation(double lon, double lat);

    void setWidgetCallback(WIDGET_CALLBACK _WIDGET_CALLBACK);

    void PickNodePointCallBack(const tagCallBackParams &_tagCallBackParams);

    void focusNode(const std::string &planetname);
    void focusPoint(const osg::Vec3 &pt, const double &r);

signals:
	void signalInitRenderThreadDone();
public:
	virtual void keyPressEvent(QKeyEvent *event) override;
	virtual void keyReleaseEvent(QKeyEvent *event) override;
	virtual void mouseMoveEvent(QMouseEvent *event) override;
	virtual void mousePressEvent(QMouseEvent *event) override;
	virtual void mouseReleaseEvent(QMouseEvent *event) override;
    virtual void mouseDoubleClickEvent(QMouseEvent *event) override;
    virtual void wheelEvent(QWheelEvent *event) override;
    OSGManager *pOSGManager() const;

protected:
    virtual void paintGL() override;
    virtual void resizeGL(int width, int height) override;
    virtual void initializeGL() override;

	virtual void closeEvent(QCloseEvent *event) override;

	virtual void showEvent(QShowEvent *event) override;
	virtual void hideEvent(QHideEvent *event) override;
private:
	void init();
	void initRenderThread();

private:
	unsigned m_vao = 0;
	unsigned m_vbo = 0;
	std::unique_ptr<QOpenGLShaderProgram> m_program;
private:
	RenderThread *m_thread = nullptr;
    OSGManager *m_pOSGManager;
    E_OSG_SHOW_TYPE m_show_type;

    WIDGET_CALLBACK m_WIDGET_CALLBACK;
};
