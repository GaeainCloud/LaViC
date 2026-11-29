#pragma once
#include <osg/Group>
#include <osg/Node>
#include <osg/Light>
#include <osg/LightModel> 
#include <osgText/Font>
#include <QtCore/QObject>
#include <osgViewer/GraphicsWindow>
#include <osg/StateSet>
#include <osgGA/EventQueue>
#include <osg/Camera>
#include <osgViewer/Viewer>
#include "CommDef.h"

#include "UserPickEventHandler.h"
#include "UserCustomEventHandler.h"
#include "gaeactor_presentation_global.h"
class SceneData;
class GAEACTOR_PRESENTATION_EXPORT OSGHandler
{
public:
    static OSGHandler& getInstance();
    ~OSGHandler();
    osgGA::EventQueue* getEventQueue() const;
public:
    osg::ref_ptr<osgViewer::GraphicsWindow> m_pGraphicsWindow;
    osgViewer::Viewer* m_pViewer;
    osg::Camera* m_pCamera;
    UserPickEventHandler* m_pUserPickEventHandler;
    UserCustomEventHandler* m_pUserCustomEventHandler;
    SceneData* m_pSenceData;
private:
    OSGHandler();
};
class QtOSGWidget;
class SceneData:public QObject
{
	Q_OBJECT
public:
    enum E_SCENEDATA_TYPE
    {
        E_SCENEDATA_TYPE_MODEL,
        E_SCENEDATA_TYPE_MAP,
        E_SCENEDATA_TYPE_MODEL2,
    };
	enum E_COORDIANT_TYPE :int32_t
	{
		E_COORDIANT_TYPE_NULL = 0x00,
		E_COORDIANT_TYPE_SCALE = 0x01,
		E_COORDIANT_TYPE_ROTATE = 0x02,
		E_COORDIANT_TYPE_TRANSLATE = 0x04,
		E_COORDIANT_TYPE_ALL = E_COORDIANT_TYPE_SCALE | E_COORDIANT_TYPE_ROTATE | E_COORDIANT_TYPE_TRANSLATE,
	};
    SceneData(E_SCENEDATA_TYPE _scenedata_type,OSGHandler* _pOSGHandler,QtOSGWidget *pQtOSGWidget);
	~SceneData();

    virtual void initDiplayNode() = 0;
    virtual void updateDiplayNode(){};
    virtual void switchSlot(uint64_t instanceid, uint64_t nodeid, bool bCheck);
    virtual void selectSlot(uint64_t instanceid, uint64_t nodeid, bool bCheck,bool bMouseClick = true);
	virtual void selectAxisSlot(uint64_t instanceId,E_MODEL_TYPE modetype, bool bCheck);
	virtual void selectSectorSlot(uint64_t instanceId, E_MODEL_TYPE modetype);
	virtual bool isSelectNode();
    virtual void showBoundingBox(osg::ref_ptr<osg::Node> node);
	virtual void dealNodeTrans(osg::ref_ptr<osg::Node> node, const osg::Matrixd &matrixTmp, int mode);
	virtual void updateOpreateNodeInfo(osg::ref_ptr<osg::Node> node, int mode, const osg::Matrix &matrixResultComplate) = 0;
	virtual void addModelNode(const QString &modelpath,const QModelIndex& index, bool bLoad);
	virtual void clearModel();
	virtual void clearField(uint64_t id);
	virtual void clearSensing(uint64_t fieldid, uint64_t sensingid);

    virtual void addField(uint64_t id, float yawAngle, float yawFlareAngle, float pitchAngle, float pitchFlareAngle);
	virtual void addSensing(uint64_t fieldid, uint64_t sensingid, float yawAngle, float yawFlareAngle, float pitchAngle, float pitchFlareAngle);

	virtual void updateField(uint64_t fieldid, osg::Vec3 trans);
	virtual void updateSensing(uint64_t sensingid, float yawAngle, float yawFlareAngle, float pitchAngle, float pitchFlareAngle);
	virtual void updateSensingRadius(uint64_t sensingid, float radius);
	virtual void setCoordianteGroupVisiable(bool bVisiable, const osg::Matrix &matrixTmp,osg::ref_ptr<osg::Node> node, E_COORDIANT_TYPE coordiantType = E_COORDIANT_TYPE_ALL);
	virtual void adjustFieldAxis(uint64_t instanceId, E_MODEL_TYPE modetype, E_MODEL_TYPE transmodetype, float ix, float iy);
	virtual void updateFieldAxis(uint64_t instanceId, E_MODEL_TYPE modetype);

	virtual void addPoi(uint64_t poiid, const QString& poiname, float x = 0, float y = 45, float z = 0);
	virtual void updatePoi(uint64_t poiid, float x = 0, float y = 45, float z = 0);
	virtual void clearPoi(uint64_t poiid);

	virtual bool isDraggerActive();
	virtual bool isRotateDraggerActive();
	virtual bool isTranslateDraggerActive();
	virtual void updateNodeProjection(osg::ref_ptr<osg::Node> node, int mode);

	virtual void addNode(osg::ref_ptr<osg::Node>child);

	virtual void updateCamera();
	void updateNodeInfo(osg::ref_ptr<osg::Node> node, int mode, const osg::Matrix &matrixResultComplate);

    virtual void updateViewPoint(const double &lon,
                                 const double &lat,
                                 const double & z = 2,
                                 const double & heading = 0,
                                 const double & pitch = -60.0,
                                 const double & range = 1e6);

    void PickNodePointCallBack(const tagCallBackParams &_tagCallBackParams);

public:
    void clearAllModel();
    void initRootNode();
    osg::Group * getNodeRoot();
    osg::Group * getTopRoot();

    osg::Switch * getNodeSwitchRoot();
    void setSwitchNodeVisiable(bool bVisiable);

	osg::ref_ptr <osgText::Font>& getFont();

public:
    OSGHandler* m_pOSGHandler;
    osg::ref_ptr<osg::Switch> m_noderoot;
    osg::ref_ptr<osg::OcclusionQueryNode> m_oqn;
    osg::ref_ptr<osg::Switch> m_root;
    osg::ref_ptr <osgText::Font> m_font;

    E_SCENEDATA_TYPE m_scenedata_type;

    QtOSGWidget *m_pQtOSGWidget;
};

