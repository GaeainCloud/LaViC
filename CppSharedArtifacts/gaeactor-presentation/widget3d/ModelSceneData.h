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
#include<osgManipulator/TabBoxDragger>
#include<osgManipulator/Selection>
#include<osgManipulator/TrackballDragger>
#include<osgManipulator/CommandManager>
#include <osgManipulator/TranslateAxisDragger>

#include "SceneData.h"
#include "CommDef.h"
#include <QWidget>
#include "gaeactor_presentation_global.h"
#define USING_Z_AXIS_ROTATE

class GAEACTOR_PRESENTATION_EXPORT QtModelWidgetBase:public QWidget
{
    Q_OBJECT
public:
    QtModelWidgetBase(QWidget *parent = nullptr);
    virtual ~QtModelWidgetBase();

    virtual void updateOpreateNodeInfo(uint64_t instanceid, uint64_t id, int level, int mode, osg::Vec3f trans, osg::Vec3f rotate, osg::Vec3f scale) = 0;
    virtual void updateOpreateNodeSelect(uint64_t instanceid, uint64_t id) = 0;
    virtual void updateFieldInfo(uint64_t iFieldId, osg::Vec3f trans) = 0;
    virtual void updateSensingInfo(uint64_t iFieldId, uint64_t iSensingId, float yawAngle, float yawFlareAngle, float pitchAngle, float pitchFlareAngle) = 0;
    virtual void updateFieldSelect(uint64_t iFieldId)= 0;
    virtual void updateSensingSelect(uint64_t iFieldId, uint64_t iSensingId)= 0;
    virtual void addModelFinished(QPair<uint64_t, QString> &modelinfo, const  QModelIndex& index, bool bLoad) = 0;
};
class NodeInstance;
class FieldNode;
class QtModelWidget;
class GAEACTOR_PRESENTATION_EXPORT ModelSceneData:public SceneData
{
	Q_OBJECT
public:
    ModelSceneData(E_SCENEDATA_TYPE _scenedata_type,OSGHandler* _pOSGHandler,QtOSGWidget *pQtOSGWidget);
    ~ModelSceneData();

	virtual void addModelNode(const QString &modelpath,const QModelIndex& index, bool bLoad) override;
    virtual void initDiplayNode() override;

    virtual void switchSlot(uint64_t instanceid, uint64_t nodeid, bool bCheck) override;
    virtual void selectSlot(uint64_t instanceid, uint64_t nodeid, bool bCheck,bool bMouseClick = true) override;

	virtual void selectAxisSlot(uint64_t instanceId,E_MODEL_TYPE modetype, bool bCheck) override;

	virtual void selectSectorSlot(uint64_t instanceId, E_MODEL_TYPE modetype) override;
    virtual bool isSelectNode() override;
    virtual void showBoundingBox(osg::ref_ptr<osg::Node> node) override;

	virtual void dealNodeTrans(osg::ref_ptr<osg::Node> node, const osg::Matrixd &matrixTmp, int mode) override;

	virtual void setCoordianteGroupVisiable(bool bVisiable, const osg::Matrix &matrixTmp, osg::ref_ptr<osg::Node> node, E_COORDIANT_TYPE coordiantType = E_COORDIANT_TYPE_ALL) override;
	virtual void updateOpreateNodeInfo(osg::ref_ptr<osg::Node> node, int mode, const osg::Matrix &matrixResultComplate) override;
	virtual void clearModel() override;
	virtual void clearField(uint64_t id) override;
	virtual void clearSensing(uint64_t fieldid, uint64_t sensingid) override;

    virtual void addField(uint64_t id, float yawAngle, float yawFlareAngle, float pitchAngle, float pitchFlareAngle) override;
	virtual void addSensing(uint64_t fieldid, uint64_t sensingid, float yawAngle, float yawFlareAngle, float pitchAngle, float pitchFlareAngle) override;

	virtual void updateField(uint64_t fieldid, osg::Vec3 trans) override;
	virtual void updateSensing(uint64_t sensingid, float yawAngle, float yawFlareAngle, float pitchAngle, float pitchFlareAngle) override;
	virtual void updateSensingRadius(uint64_t sensingid, float radius) override;

    virtual void addPoi(uint64_t poiid, const QString& poiname, float x = 0, float y = 45, float z = 0) override;
    virtual void updatePoi(uint64_t poiid, float x = 0, float y = 45, float z = 0) override;
    virtual void clearPoi(uint64_t poiid) override;

	virtual void adjustFieldAxis(uint64_t instanceId, E_MODEL_TYPE modetype, E_MODEL_TYPE transmodetype, float ix, float iy) override;
	virtual void updateFieldAxis(uint64_t instanceId, E_MODEL_TYPE modetype) override;
	virtual void updateNodeProjection(osg::ref_ptr<osg::Node> node, int mode) override;
	virtual bool isDraggerActive() override;
	virtual bool isRotateDraggerActive() override;
	virtual bool isTranslateDraggerActive() override;
	virtual void addNode(osg::ref_ptr<osg::Node>child) override;
	virtual void updateCamera() override;
    void setModelInstanceSelect(int datatypeval, uint64_t instanceid, uint64_t id, bool bSelect);
	void setModelInstanceSwitch(uint64_t id, bool bSelect);
	bool getModelProfileData(uint64_t instanceid, QJsonObject & jsondata);


    void setEditWidget(QtModelWidgetBase *pQtModelWidget);
	void setFieldSelect(uint64_t fieldid, bool bSelect);

	void setSensingSelect(uint64_t sensingid, bool bSelect);

	osg::ref_ptr<osg::Group> getTransRoot();

	osg::ref_ptr<osg::Group> getFieldRoot();
	
	osg::ref_ptr<osg::Group> getTipsTextRoot();

	QJsonObject getModelInfos();
	QJsonObject getModelNodeInfos(uint64_t id);

    void HideGroundScene(bool bHide);

    osg::ref_ptr<osg::Switch> showText(const std::string& name,const std::string& text, const osg::Vec4& color = osg::Vec4(1.0,1.0,1.0,1.0), float fSize = 32.0f, const osg::Vec3& position = osg::Vec3(0.0,0.0,0.0),bool bOutLine = true, osg::Vec4 outLineColor = osg::Vec4(0.0f, 0.0f, 0.0f, 1.0f),float outLineSize = 0.01f,bool bRenderBin = false, bool bScale = false, bool bTransparent = false);
private:
    void resetGround();

	void initOrCreateRootChildNode();
	void initLight();

#if 0
	osg::ref_ptr<osg::MatrixTransform> getCoordianteGroup();
#else
	osg::ref_ptr<osg::Switch> getCoordianteGroup();
#endif
	osg::ref_ptr<osg::MatrixTransform> getFieldGroup();
	void addCoordiante();
	void refreshProject();

	void clearAllFied();
	void clearAllSensing();
	void clearAllModel();

	void clearAxisData(FieldNode* pNodefield);
private:
    osg::ref_ptr<osg::Switch> m_groundScene;
    osg::ref_ptr<osg::Group> m_boundingBox;

    std::unordered_map<uint64_t,NodeInstance*> m_agentsdata;

	std::unordered_map<uint64_t, FieldNode*> m_fielddata;

	std::unordered_map<uint64_t, std::tuple<E_MODEL_TYPE, NodeInstance*, osg::ref_ptr<osg::Node>>> m_axisdata;


	std::unordered_map<uint64_t, std::tuple<QString, float, float, float>> m_pois;

	osg::ref_ptr<osgManipulator::Selection> m_selection;
	osg::ref_ptr<osgManipulator::TrackballDragger>  m_dragger;
	osg::ref_ptr<osgManipulator::TranslateAxisDragger>  m_Move3d;
	osg::ref_ptr<osgManipulator::TabBoxDragger>  m_tad;

    QtModelWidgetBase* m_pQtModelWidget;
};

