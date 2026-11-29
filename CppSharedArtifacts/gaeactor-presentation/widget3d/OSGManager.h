#pragma once
#include <QObject>
#include <QThread>

#include <osg/ref_ptr>
#include <osg/vec3>
#include <QColor>
#include <osgViewer/GraphicsWindow>
#include "CommDef.h"
#include "CommFunc.h"
#include "gaeactor_presentation_global.h"
class OSGHandler;
class QtOSGWidget;
class MapSceneData;
class ModelSceneData;
class GAEACTOR_PRESENTATION_EXPORT OSGManager:public QObject
{
	Q_OBJECT
public:
	enum eEventType
	{
		E_EVENT_KEY_PRESS = 0,
		E_EVENT_KEY_RELEASE,
		E_EVENT_MOUSE_MOVE,
		E_EVENT_MOUSE_PRESS,
		E_EVENT_MOUSE_RELEASE,
		E_EVENT_MOUSE_DOUBLECLICK,
		E_EVENT_MOUSE_WHEEL
	};
public:
    enum E_OSG_TYPE
    {
        E_OSG_TYPE_MAP,
        E_OSG_TYPE_MODEL,
        E_OSG_TYPE_MODEL2
    };
    OSGManager(E_OSG_TYPE show_type,QtOSGWidget *pQtOSGWidget);
    ~OSGManager();

    ModelSceneData *getModelSenceData();
    MapSceneData *getMapSenceData();


    OSGHandler* getOsgHandler();
    osg::ref_ptr<osgViewer::GraphicsWindow> getWindow();
    void initOSG(int x, int y, int w, int h, const std::string& name = "", bool windowDecoration = false);
	void updateFrame();
    void resizeGL(int x, int y, int width, int height, int pixelRatio);

	void dealEvent(eEventType eventType,int param = 0, int param2 = 0, int param3 = 0);

    void dispalyModelFocus();
    void dispalyOriginFocus();



    void initNode(const uint64_t& agentid,
                  const QString &name,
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

    void updateLineColor(const uint64_t &agentid,const QColor& lineColor);
    void updateLineWidth(const uint64_t &agentid,const float& lineWidth);

    void updatePosList(const uint64_t &agentid, std::vector<osg::Vec3d> &&poslist,
                       std::vector<double> &&llaList_down = std::vector<double>(),
                       std::vector<std::tuple<osg::Vec4, osg::Vec4> > &&cls = std::vector<std::tuple<osg::Vec4,osg::Vec4>>());

    void updateEntityPos(const uint64_t& agentid, const double &lon, const double &lat, const double &hgt, const double &roll, const double &pitch, const double &yaw);

    void clearEntityTracking(const uint64_t& agentid);

    void clearAll();

    void visibleEntityTracking(const uint64_t& agentid, const uint64_t &evisiable_attr, bool bShow);
	void clearModel();
	void clearField(uint64_t fieldid);
	void clearSensing(uint64_t fieldid, uint64_t sensingid);
	void addModelNode(const QString &modelpath,const QModelIndex& index, bool bLoad);
    void addField(uint64_t fieldid, float yawAngle = 0, float yawFlareAngle = 45, float pitchAngle = 0, float pitchFlareAngle = 45);
	void addSensing(uint64_t fieldid, uint64_t sensingid, float yawAngle = 0, float yawFlareAngle = 45, float pitchAngle = 0, float pitchFlareAngle = 45);

	void addPoi(uint64_t poiid,const QString& poiname, float x = 0, float y = 45, float z = 0);
	void updatePoi(uint64_t poiid, float x = 0, float y = 45, float z = 0);
	void clearPoi(uint64_t poiid);


	void updateField(uint64_t fieldid, osg::Vec3 trans);
	void updateSensing(uint64_t sensingid, float yawAngle, float yawFlareAngle, float pitchAngle, float pitchFlareAngle);
	void updateSensingRadius(uint64_t sensingid, float radius);

	void updateModelMode(E_MODEL_MODE  _eModel_mode);


    void updateViewPoint(const double &lon,
                         const double &lat,
                         const double & z = 2,
                         const double & heading = 0,
                         const double & pitch = -60.0,
                         const double & range = 1e6);


    double getPositionElevation(double lon, double lat);

    void focusNode(const std::string &planetname);
    void focusPoint(const osg::Vec3d &pt, const double &r);


    void nodeUpdateLines(osg::ref_ptr<osg::Node> pNode, std::vector<tagGeodeParams> &&geodeparams);
    void nodeUpdateGrids(osg::ref_ptr<osg::Node> pPremeshNode, osg::ref_ptr<osg::Node> pIndexNode, int e_grid_type, std::vector<tagGenrateGridParams> &&_tagGeodeParams);
    void nodeAppendLines(osg::ref_ptr<osg::Node> pNode, std::vector<tagGeodeParams> &&geodeparams);
    void updateOrbitLines(osg::ref_ptr<osg::Node> pNode,  std::vector<tagGeodeParams> &&geodeparams);
    void nodeAppendLinesGeode(osg::ref_ptr<osg::Node> pNode, std::vector<tagGeodeParams> &&geodeparams);

    void removeLines(osg::ref_ptr<osg::Node> pNode, unsigned int pos, unsigned int numChildrenToRemove);
    void nodeTransformation(osg::ref_ptr<osg::Node> pNode,E_TRANSFORM_TYPE eType, const osg::Vec3d & params);
    void nodeAppendText(osg::ref_ptr<osg::Node> pNode, const std::string &name,const std::string& text, const osg::Vec4& color = osg::Vec4(1.0,1.0,1.0,1.0), float fSize = 32.0f, const osg::Vec3& position = osg::Vec3(0.0,0.0,0.0),bool bOutLine = true, osg::Vec4 outLineColor = osg::Vec4(0.0f, 0.0f, 0.0f, 1.0f),float outLineSize = 0.01f,bool bRenderBin = false, bool bScale = false, bool bTransparent = false);
    void nodeUpdateText(osg::ref_ptr<osg::Node> pNode,const std::string& text, const osg::Vec4& color = osg::Vec4(1.0,1.0,1.0,1.0), float fSize = 32.0f, const osg::Vec3& position = osg::Vec3(0.0,0.0,0.0),bool bOutLine = true, osg::Vec4 outLineColor = osg::Vec4(0.0f, 0.0f, 0.0f, 1.0f),float outLineSize = 0.01f,bool bRenderBin = false, bool bScale = false, bool bTransparent = false);
    void nodeAppendChildNode(osg::ref_ptr<osg::Node> pParentNode,osg::ref_ptr<osg::Node>  pChildNode);
    void nodeRemoveChildNode(osg::ref_ptr<osg::Node>  pParentNode,osg::ref_ptr<osg::Node>  pChildNode);
    void nodeSwitch(osg::ref_ptr<osg::Node> pParentNode, bool bSwitch);
private:
    void moveCameraFocusNode();
    void moveCameraToFocusNode();
    void resetSelectNode();
private slots:
    void selectNodeSlot(uint64_t instanceid, uint64_t nodeid, bool bSelected);
	void selectAxisNodeSlot(uint64_t instanceId, E_MODEL_TYPE  modetype, bool bSelected);

    void resetFocusNodeSlot();
private:
    OSGHandler* m_pOSGHandler;
	qreal m_pixelRatio;
    bool m_loadModelFinished;

    int m_loadFinishedResult = 0;

    E_OSG_TYPE m_show_type;

    QtOSGWidget *m_pQtOSGWidget;

};

