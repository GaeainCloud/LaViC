#pragma once
#include <osg/Light>
#include <osg/LightSource>
#include <osg/Group>
#include <osg/Node>
#include <osg/Material>
#include <osg/Texture2D>
#include <osg/Program>
#include <QtCore/QString>
#include <QtCore/QMap>
#include <QtCore/QMutex>
#include <osg/Matrix>
#include <QHash>
#include "./src/../head_define.h"
#include "CommDef.h"
class ModelSceneData;
class NodeInstance;
class FieldNode : public osg::Group
{
public:
	enum E_FIELDNODE_TYPE
	{
		E_FIELDNODE_TYPE_FIELD,
		E_FIELDNODE_TYPE_SENSING
	};
    FieldNode(E_FIELDNODE_TYPE nodeType, ModelSceneData* _ModelSceneData, float yawAngle, float yawFlareAngle, float pitchAngle, float pitchFlareAngle);
	FieldNode(uint64_t id, E_FIELDNODE_TYPE nodeType, ModelSceneData* _ModelSceneData, float yawAngle, float yawFlareAngle, float pitchAngle, float pitchFlareAngle);
	~FieldNode();

	osg::ref_ptr<osg::Switch> getSwitchNode();
	void initField();

	void updateTrans(osg::Vec3f trans);
	void updateRadius(float fradius);
	void updateField(float yawAngle, float yawFlareAngle, float pitchAngle, float pitchFlareAngle);

	void getFieldAngle(float& yawAngle, float& yawFlareAngle, float& pitchAngle, float& pitchFlareAngle);
	void setNodeSelect(E_MODEL_TYPE modelType, bool bSelect);
	uint64_t getInstanceid();
	
	osg::ref_ptr<osg::Switch> getAxisSwitchNode(E_MODEL_TYPE modetype);
	void adjusField();
	void adjusFieldSector(bool bMainYaw = true);
	void adjustFieldAxis(E_MODEL_TYPE modetype, E_MODEL_TYPE transmodetype, float ix, float iy);
	std::unordered_map<uint64_t, std::tuple<E_MODEL_TYPE, NodeInstance*>>& getFieldAxis();

	void setAxisShow(bool bShow);

	void appendSubSensingNode(FieldNode * parentFieldNode);
	void removeSubSensingNode(FieldNode * parentFieldNode);
	FieldNode * getSubSensingNode(uint64_t sensingid);
	osg::ref_ptr<osg::Group> getSubSensingNodeGroup();

	void setParentFieldNode(FieldNode * parentFieldNode);
	FieldNode * getParentFieldNode();
	E_FIELDNODE_TYPE getNodeType();

	osg::Matrix getTransformMatrix();
private:
	void updateMatrix(osg::ref_ptr<osg::Switch> switchnode, float ywaeularangle, float pitcheularangle);
private:
	ModelSceneData *m_pModelSceneData;
	uint64_t m_instanceId;
	   	 
	// Æ«º½ x
	float m_yawAngleStart = 0;
	float m_yawAngleEnd = 45;

	// ¸©Ñö y
	float m_pitchAngleStart = 0;
	float m_pitchAngleEnd = 45;

	// Æ«º½ x
	float m_yawAngle = 0;
	float m_yawFlareAngle= 45;

	// ¸©Ñö y
	float m_pitchAngle = 0;
	float m_pitchFlareAngle = 45;


	float m_radius;
	E_MODEL_TYPE m_selectmodelType;

	std::unordered_map<uint64_t, std::tuple<E_MODEL_TYPE, NodeInstance*>> m_fieldAxis;

	std::tuple<osg::ref_ptr<osg::Node>, osg::ref_ptr<osg::Node>, osg::ref_ptr<osg::Node>> m_sector;


	osg::ref_ptr<osg::Node> m_sector2;

	osg::ref_ptr<osg::Node> m_anchor;

	osg::Vec3f m_anchorpos;

	osg::Vec3f m_lastanchorpos;
	osg::ref_ptr<osg::MatrixTransform> m_trans;
	osg::ref_ptr<osg::Switch> m_sitch;

	bool m_bSelected = false;

	E_FIELDNODE_TYPE m_nodeType;
	FieldNode * m_parentFieldNode;

	osg::ref_ptr<osg::Group> m_subSensingNode;
};



