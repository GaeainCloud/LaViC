#pragma execution_character_set("utf-8")
#include "FieldNode.h"
#include <osg/Geode>
#include <osg/Geometry>
#include <osg/Material>
#include <osg/Vec3>
#include <osg/MatrixTransform>
#include <osg/PolygonStipple>
#include <osg/TemplatePrimitiveFunctor>
#include <osg/TemplatePrimitiveIndexFunctor>
#include <osg/io_utils>
#include <osg/BlendFunc>
#include <osg/AlphaFunc>
#include <osg/TexEnv>
#include <osg/TexGen>
#include <osg/LightModel>
#include <osg/ShapeDrawable>
#include <osg/CullFace>

#include <osgDB/ReadFile>
#include <osgDB/WriteFile>
#include <osg/Switch>
#include <osg/Group>
#include <osg/MatrixTransform>

#include <osgText/Text>

#include <osgGA/TrackballManipulator>

#include <QtCore/QDebug>
#include <QtCore/QMutexLocker>
#include <QtCore/QString>
#include <QtCore/QDir>
#include "NodeStateCallBack.h"
#include "CommFunc.h"
#include "SceneData.h"
#include "../components/function.h"
#include "ModelSceneData.h"
#include "NodeInstance.h"

FieldNode::FieldNode(E_FIELDNODE_TYPE nodeType, ModelSceneData* _ModelSceneData, float yawAngle, float yawFlareAngle, float pitchAngle, float pitchFlareAngle)
	:FieldNode(FunctionAssistant::generate_random_positive_uint64(), nodeType, _ModelSceneData, yawAngle, yawFlareAngle, pitchAngle, pitchFlareAngle)
{
}

FieldNode::FieldNode(uint64_t id, E_FIELDNODE_TYPE nodeType, ModelSceneData* _ModelSceneData, float yawAngle, float yawFlareAngle, float pitchAngle, float pitchFlareAngle)
	:m_pModelSceneData(_ModelSceneData),
	m_yawAngle(yawAngle),
	m_yawFlareAngle(yawFlareAngle),
	m_pitchAngle(pitchAngle),
	m_pitchFlareAngle(pitchFlareAngle),
	m_selectmodelType(E_MODEL_TYPE_NULL),
	m_instanceId(id),
	m_nodeType(nodeType),
	m_parentFieldNode(nullptr)
{
	m_radius = radius_Sector_len;
	m_trans = new osg::MatrixTransform();
	m_sitch = new osg::Switch();
	m_sitch->addChild(m_trans);

	int modelTypeVal = E_MODEL_TYPE_FIELD;

	switch (m_nodeType)
	{
	case FieldNode::E_FIELDNODE_TYPE_FIELD:
	{
		m_trans->setName("field_trans");
		m_sitch->setName("field_switch");
		m_subSensingNode = new osg::Group;
		m_subSensingNode->setName("subsening_group");
		m_trans->addChild(m_subSensingNode);
	}
	break;
	case FieldNode::E_FIELDNODE_TYPE_SENSING:
	{
		m_trans->setName("sensing_trans");
		m_sitch->setName("sensing_switch");
		modelTypeVal = E_MODEL_TYPE_SENSING;
	}
	break;
	default:
		break;
	}


	m_sitch->setUserValue(DISPLAY_MODEL_TYPE, modelTypeVal);

	m_sitch->setUserValue(DISPLAY_INSTANCE_ID, QString::number(m_instanceId).toStdString());
	this->addChild(m_sitch);
	// 偏航 x
	m_yawAngleStart = m_yawAngle - m_yawFlareAngle / 2;
	m_yawAngleEnd = m_yawAngle + m_yawFlareAngle / 2;

	// 俯仰 y
	m_pitchAngleStart = m_pitchAngle - m_pitchFlareAngle / 2;
	m_pitchAngleEnd = m_pitchAngle + m_pitchFlareAngle / 2;

	initField();
	m_anchorpos = osg::Vec3f(0, 0, 0);


	//auto camera = m_pModelSceneData->m_pOSGHandler->m_pCamera;
	//auto view_matrix = camera->getViewMatrix();
	//auto proj_matrix = camera->getProjectionMatrix();
	//auto vp = camera->getViewport();
	//auto screen_matrix = vp->computeWindowMatrix();
	//auto vps_matrix = view_matrix * proj_matrix * screen_matrix;
	//auto spv_matrix = osg::Matrix::inverse(vps_matrix);

	//auto world_pt = osg::Vec3(vp->width()/2, -vp->height() / 2, 0);
	//world_pt = world_pt * spv_matrix;
	m_lastanchorpos = osg::Vec3f(0, 0, 0);
}

FieldNode::~FieldNode()
{

}


osg::ref_ptr<osg::Switch> FieldNode::getSwitchNode()
{
	return m_sitch;
}

void FieldNode::initField()
{
	auto createAxis = [&](E_MODEL_TYPE modelType, float ywaeularangle, float pitcheularangle, std::string name, osg::Vec4 &color,float len) {

		float radius = radius_Sector_axix_radius;
		float descsize = text_size;
        osg::ref_ptr<osg::Switch> _axis = DrawFunc::creatFieldLineArrow(modelType, ywaeularangle, pitcheularangle, name, name, color, len, radius, descsize);

		NodeInstance* pAxis = new NodeInstance(m_pModelSceneData, _axis->asNode(), m_pModelSceneData->getTransRoot()->getStateSet());
		//		_axis->setUserValue(DISPLAY_INSTANCE_ID, QString::number(m_instanceId).toStdString());

		m_trans->addChild(pAxis);
		m_fieldAxis.insert(std::make_pair(pAxis->getInstanceId(), std::make_tuple(modelType, pAxis)));
	};


	osg::Vec4 axiscl = osg::Vec4(1.0f, 0.0f, 1.0f, 1.0f);
	osg::Vec4 sector = osg::Vec4(1.0f, 0.0f, 1.0f, 1.0f);
	float len = radius_Sector_len + 5;
	std::string nodetype;
	switch (m_nodeType)
	{
	case FieldNode::E_FIELDNODE_TYPE_FIELD:
	{
		axiscl = osg::Vec4(1.0f, 0.0f, 1.0f, 1.0f);
		sector = osg::Vec4(0.0f, 1.0f, 1.0f, 1.0f);
		nodetype = "field";
		len += 5;
	}
		break;
	case FieldNode::E_FIELDNODE_TYPE_SENSING:
	{
		axiscl = osg::Vec4(0.0f, 1.0f, 1.0f, 1.0f);
		sector = osg::Vec4(1.0f, 0.0f, 1.0f, 1.0f);
		nodetype = "sensing";
	}
	break;
	default:
		break;
	}

	createAxis(E_MODEL_TYPE_FIELD_YAW_START, m_yawAngleStart, m_pitchAngle, nodetype+"_yawstart", axiscl, len);
	createAxis(E_MODEL_TYPE_FIELD_YAW_END, m_yawAngleEnd, m_pitchAngle, nodetype + "_yawend", axiscl, len);
	createAxis(E_MODEL_TYPE_FIELD_PITCH_START, m_yawAngle, m_pitchAngleStart, nodetype + "_pitchstart", axiscl, len);
	createAxis(E_MODEL_TYPE_FIELD_PITCH_END, m_yawAngle, m_pitchAngleEnd, nodetype + "_pitchend", axiscl, len);

	createAxis(E_MODEL_TYPE_FIELD_ADJUST, m_yawAngle, m_pitchAngle, nodetype + "_pitch_yaw", axiscl, len);

	m_sector = DrawFunc::CreateSector(m_yawAngleStart, m_yawAngleEnd, m_pitchAngleStart, m_pitchAngleEnd, sector, nodetype);
	NodeInstance* pNodefieldyaw = new NodeInstance(m_pModelSceneData, std::get<0>(m_sector)->asNode(), m_pModelSceneData->getTransRoot()->getStateSet());
	m_trans->addChild(pNodefieldyaw);
	m_fieldAxis.insert(std::make_pair(pNodefieldyaw->getInstanceId(), std::make_tuple(E_MODEL_TYPE_FIELD_SECTOR_YAW, pNodefieldyaw)));

	NodeInstance* pNodefieldpitch = new NodeInstance(m_pModelSceneData, std::get<1>(m_sector)->asNode(), m_pModelSceneData->getTransRoot()->getStateSet());
	m_trans->addChild(pNodefieldpitch);
	m_fieldAxis.insert(std::make_pair(pNodefieldpitch->getInstanceId(), std::make_tuple(E_MODEL_TYPE_FIELD_SECTOR_PITCH, pNodefieldpitch)));

	NodeInstance* pNodefield = new NodeInstance(m_pModelSceneData, std::get<2>(m_sector)->asNode(), m_pModelSceneData->getTransRoot()->getStateSet());
	m_trans->addChild(pNodefield);
	m_fieldAxis.insert(std::make_pair(pNodefield->getInstanceId(), std::make_tuple(E_MODEL_TYPE_FIELD_SECTOR, pNodefield)));

	m_anchor = DrawFunc::CreateSphere(E_MODEL_TYPE_FIELD_ANCHOR,osg::Vec3f(0,0,0),"CENTOR", 0.06,axiscl);
	NodeInstance* pNodeanchor = new NodeInstance(m_pModelSceneData, m_anchor->asNode(), m_pModelSceneData->getTransRoot()->getStateSet());
	m_trans->addChild(pNodeanchor);

	m_fieldAxis.insert(std::make_pair(pNodeanchor->getInstanceId(), std::make_tuple(E_MODEL_TYPE_FIELD_ANCHOR, pNodeanchor)));
	//m_sector2 = DrawFunc::CreateSector(m_yawAngleStart, m_yawAngleEnd, m_pitchAngleStart, m_pitchAngleEnd,false);
	//NodeInstance* pNodefield2 = new NodeInstance(m_pModelSceneData, m_sector2->asNode(), m_pModelSceneData->getTransRoot()->getStateSet());
	//this->addChild(pNodefield2);

	setAxisShow(false);
}

void FieldNode::updateTrans(osg::Vec3f trans)
{
	osg::Matrixd matrixnew = osg::Matrix::translate(trans);

	//osg::Matrix oldtmp = m_trans->getMatrix();
	m_trans->setMatrix(matrixnew);

	osg::Matrix matrixTmp = osg::Matrix::translate(m_trans->getMatrix().getTrans());


	if (m_trans->getNumParents() > 0)
	{
		DrawFunc::getRecursionMatrix(m_trans->getParent(0), matrixTmp);
	}
	if (m_nodeType == E_FIELDNODE_TYPE_FIELD)
	{
		m_pModelSceneData->setCoordianteGroupVisiable(true, matrixTmp, m_trans, SceneData::E_COORDIANT_TYPE_TRANSLATE);
	}

	m_pModelSceneData->showBoundingBox(m_trans);
}

void FieldNode::updateRadius(float fradius)
{
	m_radius = fradius;

	osg::Vec4 axiscl = osg::Vec4(1.0f, 0.0f, 1.0f, 1.0f);
	float len = m_radius + 5;
	float descsize = (text_size) * (1+(m_radius - radius_Sector_len)/ radius_Sector_len);
	float radius = radius_Sector_axix_radius*(1 + (m_radius - radius_Sector_len) / radius_Sector_len);

	//if (descsize < (text_size / 5))
	//{
	//	descsize = (text_size / 5);
	//}

	//if (radius < radius_Sector_axix_radius)
	//{
	//	radius = radius_Sector_axix_radius;
	//}
	std::string nodetype;
	switch (m_nodeType)
	{
	case FieldNode::E_FIELDNODE_TYPE_FIELD:
	{
		axiscl = osg::Vec4(1.0f, 0.0f, 1.0f, 1.0f);
		nodetype = "field";
		len += 5;
	}
	break;
	case FieldNode::E_FIELDNODE_TYPE_SENSING:
	{
		axiscl = osg::Vec4(0.0f, 1.0f, 1.0f, 1.0f);
		nodetype = "sensing";
	}
	break;
	default:
		break;
	}
		
	auto updateAxisMatrix = [&](osg::ref_ptr<osg::Switch> switchnode) {
		if (switchnode)
		{
			osg::ref_ptr<osg::MatrixTransform> axisTransformAll = switchnode->asGroup()->getChild(0)->asTransform()->asMatrixTransform();
			if (axisTransformAll)
			{
				osg::ref_ptr<osg::Group> axisgroup = axisTransformAll->getChild(0)->asGroup();
				if (axisgroup)
				{
					osg::Vec3f pos;
					osg::Matrix cylinderMatrix = osg::Matrix::identity();
					osg::Matrix cylinderCone = osg::Matrix::identity();

					pos = osg::Vec3f(len, 0.0, 0.0);
					cylinderMatrix *= osg::Matrix::rotate(osg::inDegrees(90.0), osg::Y_AXIS);
					cylinderMatrix *= osg::Matrix::translate(osg::Vec3f(len / 2, 0.0, 0.0));
					cylinderCone *= osg::Matrix::rotate(osg::inDegrees(90.0), osg::Y_AXIS);
					cylinderCone *= osg::Matrix::translate(pos);

					osg::ref_ptr<osg::MatrixTransform> axisTransformCylinder = axisgroup->getChild(0)->asTransform()->asMatrixTransform();
					osg::ref_ptr<osg::MatrixTransform> axisTransformCone = axisgroup->getChild(1)->asTransform()->asMatrixTransform();

					osg::ref_ptr<osg::Switch> pTextSwitch = axisgroup->getChild(2)->asSwitch();

					if (pTextSwitch)
					{
						osg::ref_ptr<osg::MatrixTransform> texttrans = pTextSwitch->getChild(0)->asTransform()->asMatrixTransform();
						if (texttrans)
						{
							osg::ref_ptr<osg::Geode> text_geode = texttrans->getChild(0)->asGeode();
							if (text_geode)
							{
								osg::ref_ptr<osgText::Text> pTextXAuxis = dynamic_cast<osgText::Text*>(text_geode->getChild(0)->asDrawable());
								if (pTextXAuxis)
								{
									pTextXAuxis->setPosition(pos);
									pTextXAuxis->setCharacterSize(descsize);
								}
							}
						}
					}

					if (axisTransformCylinder)
					{
						osg::ref_ptr<osg::ShapeDrawable> cylinderDrawable = dynamic_cast<osg::ShapeDrawable*>(axisTransformCylinder->getChild(0)->asDrawable());
						osg::ref_ptr<osg::ShapeDrawable> coneDrawable = dynamic_cast<osg::ShapeDrawable*>(axisTransformCone->getChild(0)->asDrawable());
						if (cylinderDrawable && coneDrawable)
						{
#if 0
							//osg::ref_ptr<osg::Cylinder> cylinder = dynamic_cast<osg::Cylinder*>(cylinderDrawable->getShape());
							//if (cylinder)
							//{
							//	cylinder->setHeight(len);
							//}
							//cylinderDrawable->dirtyGLObjects();
#else

							osg::ref_ptr<osg::TessellationHints> hits = new osg::TessellationHints;
							hits->setDetailRatio(10.0f);
							osg::ref_ptr<osg::Cylinder> cylinder = new osg::Cylinder(osg::Vec3f(0.0, 0.0, 0.0), radius / 2, len);
							osg::ref_ptr<osg::ShapeDrawable> cylinderDrawableTmp = new osg::ShapeDrawable(cylinder.get());
							cylinderDrawableTmp->setName(cylinderDrawable->getName());

							osg::ref_ptr<osg::Cone> cone = new osg::Cone(osg::Vec3f(0.0, 0.0, 0.0), radius, radius * 4);
							osg::ref_ptr<osg::ShapeDrawable> coneDrawableTmp = new osg::ShapeDrawable(cone.get());
							coneDrawableTmp->setName(coneDrawable->getName());
		

							cylinderDrawableTmp->setTessellationHints(hits);   
							coneDrawableTmp->setTessellationHints(hits);

							cylinderDrawableTmp->setColor(cylinderDrawable->getColor());
							coneDrawableTmp->setColor(coneDrawable->getColor());
							axisTransformCylinder->removeChildren(0, axisTransformCylinder->getNumChildren());
							axisTransformCylinder->addChild(cylinderDrawableTmp);

							axisTransformCone->removeChildren(0, axisTransformCone->getNumChildren());
							axisTransformCone->addChild(coneDrawableTmp);
#endif
						}
					}
					axisTransformCylinder->setMatrix(cylinderMatrix);
					axisTransformCone->setMatrix(cylinderCone);
				}
			}
		}
	};

	updateAxisMatrix(getAxisSwitchNode(E_MODEL_TYPE_FIELD_PITCH_START));
	updateAxisMatrix(getAxisSwitchNode(E_MODEL_TYPE_FIELD_PITCH_END));
	updateAxisMatrix(getAxisSwitchNode(E_MODEL_TYPE_FIELD_YAW_START));
	updateAxisMatrix(getAxisSwitchNode(E_MODEL_TYPE_FIELD_YAW_END));
	updateAxisMatrix(getAxisSwitchNode(E_MODEL_TYPE_FIELD_ADJUST));

	adjusField();

	osg::Matrix matrixTmp;
	if (m_trans->getNumParents() > 0)
	{
		DrawFunc::getRecursionMatrix(m_trans->getParent(0), matrixTmp);
	}
	if (m_nodeType == E_FIELDNODE_TYPE_FIELD)
	{
		m_pModelSceneData->setCoordianteGroupVisiable(true, matrixTmp, m_trans, SceneData::E_COORDIANT_TYPE_TRANSLATE);
	}

	m_pModelSceneData->showBoundingBox(m_trans);
}

void FieldNode::updateField(float yawAngle, float yawFlareAngle, float pitchAngle, float pitchFlareAngle)
{
	m_yawAngle = yawAngle;
	m_yawFlareAngle = yawFlareAngle;
	m_pitchAngle = pitchAngle;
	m_pitchFlareAngle = pitchFlareAngle;

	// 偏航 x
	m_yawAngleStart = m_yawAngle - m_yawFlareAngle / 2;
	m_yawAngleEnd = m_yawAngle + m_yawFlareAngle / 2;

	// 俯仰 y
	m_pitchAngleStart = m_pitchAngle - m_pitchFlareAngle / 2;
	m_pitchAngleEnd = m_pitchAngle + m_pitchFlareAngle / 2;
		
	updateMatrix(getAxisSwitchNode(E_MODEL_TYPE_FIELD_PITCH_START), m_yawAngle, m_pitchAngleStart);
	updateMatrix(getAxisSwitchNode(E_MODEL_TYPE_FIELD_PITCH_END), m_yawAngle, m_pitchAngleEnd);
	updateMatrix(getAxisSwitchNode(E_MODEL_TYPE_FIELD_YAW_START), m_yawAngleStart, m_pitchAngle);
	updateMatrix(getAxisSwitchNode(E_MODEL_TYPE_FIELD_YAW_END), m_yawAngleEnd, m_pitchAngle);
	updateMatrix(getAxisSwitchNode(E_MODEL_TYPE_FIELD_ADJUST), m_yawAngle, m_pitchAngle);

	//if (m_bSelected)
	//{
	//	m_pModelSceneData->showBoundingBox(m_trans);
	//}

	adjusField();

	osg::Matrix matrixTmp;
	if (m_trans->getNumParents() > 0)
	{
		DrawFunc::getRecursionMatrix(m_trans->getParent(0), matrixTmp);
	}
	if (m_nodeType == E_FIELDNODE_TYPE_FIELD)
	{
		m_pModelSceneData->setCoordianteGroupVisiable(true, matrixTmp, m_trans, SceneData::E_COORDIANT_TYPE_TRANSLATE);
	}

	m_pModelSceneData->showBoundingBox(m_trans);
}

void FieldNode::getFieldAngle(float& yawAngle, float& yawFlareAngle, float& pitchAngle, float& pitchFlareAngle)
{
	yawAngle = m_yawAngle;
	yawFlareAngle = m_yawFlareAngle;
	pitchAngle = m_pitchAngle;
	pitchFlareAngle = m_pitchFlareAngle;
}

void FieldNode::setNodeSelect(E_MODEL_TYPE modelType, bool bSelect)
{
	m_selectmodelType = bSelect ? modelType : E_MODEL_TYPE_NULL;
	m_bSelected = bSelect;	

	setAxisShow(bSelect);
}

uint64_t FieldNode::getInstanceid()
{
	return m_instanceId;
}

osg::ref_ptr<osg::Switch> FieldNode::getAxisSwitchNode(E_MODEL_TYPE modetype)
{
	auto itor = std::find_if(m_fieldAxis.begin(),
		m_fieldAxis.end(), [&](const std::unordered_map<uint64_t, std::tuple<E_MODEL_TYPE, NodeInstance*>>::value_type &vt) {
		return std::get<0>(vt.second) == modetype;
	});
	if (itor != m_fieldAxis.end())
	{
		return (std::get<1>(itor->second))->getNode()->asSwitch();
	}
	return nullptr;
}

void FieldNode::adjusFieldSector(bool bMainYaw /*= true*/)
{
	osg::ref_ptr<osg::Geode> geodeyaw   = std::get<0>(m_sector)->asGroup()->getChild(0)->asGroup()->getChild(0)->asGeode();
	osg::ref_ptr<osg::Geode> geodepitch = std::get<1>(m_sector)->asGroup()->getChild(0)->asGroup()->getChild(0)->asGeode();
	osg::ref_ptr<osg::Geode> geode      = std::get<2>(m_sector)->asGroup()->getChild(0)->asGroup()->getChild(0)->asGeode();
	osg::ref_ptr<osg::Geometry> geomPitch = dynamic_cast<osg::Geometry*>(geodepitch->asGroup()->getChild(0)->asDrawable());
	osg::ref_ptr<osg::Geometry> geomYaw = dynamic_cast<osg::Geometry*>(geodeyaw->asGroup()->getChild(0)->asDrawable());
	osg::ref_ptr<osg::Geometry> geom = dynamic_cast<osg::Geometry*>(geode->asGroup()->getChild(0)->asDrawable());

	osg::Vec3 center(0, 0, 0);

	osg::ref_ptr<osg::Vec3Array> vertices = dynamic_cast<osg::Vec3Array*>(geom->getVertexArray());

	osg::ref_ptr<osg::Vec3Array> verticesYaw = dynamic_cast<osg::Vec3Array*>(geomYaw->getVertexArray());

	////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	osg::ref_ptr<osg::Vec3Array> verticesPitch = dynamic_cast<osg::Vec3Array*>(geomPitch->getVertexArray());
	
	float radius = m_radius;
	float startYawAngle = osg::DegreesToRadians(m_yawAngleStart);
	float endYawAngle = osg::DegreesToRadians(m_yawAngleEnd);

	float startPitchAngle = osg::DegreesToRadians(m_pitchAngleStart);
	float endPitchAngle = osg::DegreesToRadians(m_pitchAngleEnd);

	int numSegments = 360; 
	float angleYawIncrement = (endYawAngle - startYawAngle) / numSegments;
	float anglePitchIncrement = (endPitchAngle - startPitchAngle) / numSegments;
	if (bMainYaw)
	{

		////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		osg::Vec3 startposPitch(center.x(), center.y() + radius, 0);
		for (int j = 0; j <= numSegments; ++j)
		{
			float anglePitch = startPitchAngle + j * anglePitchIncrement;

			osg::Matrix rotatematrix = osg::Matrix::rotate(anglePitch, osg::X_AXIS);
			rotatematrix *= osg::Matrix::rotate(osg::DegreesToRadians(-90.0f), osg::Z_AXIS);
			osg::Vec3  tmp = startposPitch * rotatematrix;
			verticesPitch->at(j + 1) = tmp;
		}

		int count = 0;
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		for (int i = 0; i <= numSegments; ++i)
		{
			float angleYaw = startYawAngle + i * angleYawIncrement;

			auto dealangle = [&](int index)
			{
				osg::Vec3f pt = verticesPitch->at(index);
				osg::Matrix rotatematrix = osg::Matrix::rotate(angleYaw, osg::Z_AXIS);
				osg::Vec3  tmp = pt * rotatematrix;
				vertices->at(count) = tmp;

				if (index == verticesPitch->size() / 2)
				{
					verticesYaw->at(i + 1) = tmp;
				}
			};

#if 0
			for (int j = 0; j < verticesPitch->size(); j++)
			{
				dealangle(j);
			}
#else

			if (i % 2 == 0)
			{
				for (int j = 1; j < verticesPitch->size(); j++)
				{
					dealangle(j);
					count++;
				}
			}
			else
			{
				for (int j = verticesPitch->size() - 1; j > 0; j--)
				{
					dealangle(j);
					count++;
				}
			}
#endif
		}
		///////////////////////////////////////////////////////////////////////////////////////////////////////////////
		float angleYaw = startYawAngle + numSegments / 2 * angleYawIncrement;

		for (int j = 0; j < verticesPitch->size(); j++)
		{
			osg::Vec3f pt = verticesPitch->at(j);
			osg::Matrix rotatematrix = osg::Matrix::rotate(angleYaw, osg::Z_AXIS);
			osg::Vec3  tmp = pt * rotatematrix;
			verticesPitch->at(j) = tmp;
		}
	}
	else
	{
		osg::Vec3 startposYaw(center.x() + radius, center.y(), 0);
		for (int j = 0; j <= numSegments; ++j)
		{
			float angleYaw = startYawAngle + j * angleYawIncrement;

			osg::Matrix rotatematrix = osg::Matrix::rotate(angleYaw, osg::Z_AXIS);
			//rotatematrix *= osg::Matrix::rotate(osg::DegreesToRadians(-90.0f), osg::Z_AXIS);
			osg::Vec3  tmp = startposYaw * rotatematrix;
			verticesYaw->at(j + 1) = tmp;
		}

		////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		int count = 0;
		for (int i = 0; i <= numSegments; ++i)
		{
			float anglePitch = startPitchAngle + i * anglePitchIncrement;

			auto dealangle = [&](int index)
			{
				osg::Vec3f pt = verticesYaw->at(index);
				osg::Matrix rotatematrix = osg::Matrix::rotate(-anglePitch, osg::Y_AXIS);
				osg::Vec3  tmp = pt * rotatematrix;
				vertices->at(count) = tmp;
				if (index == verticesYaw->size() / 2)
				{
					verticesPitch->at(i + 1) = tmp;
				}
			};
#if 0
			for (int j = 0; j < verticesYaw->size(); j++)
			{
				dealangle(j);
			}
#else

			if (i % 2 == 0)
			{
				for (int j = 1; j < verticesYaw->size(); j++)
				{
					dealangle(j);
					count++;
				}
			}
			else
			{
				for (int j = verticesYaw->size() - 1; j > 0; j--)
				{
					dealangle(j);
					count++;
				}
			}
#endif
		}
		///////////////////////////////////////////////////////////////////////////////////////////////////////////////
		float anglePitch = startPitchAngle + numSegments / 2 * anglePitchIncrement;

		for (int j = 0; j < verticesYaw->size(); j++)
		{
			osg::Vec3f pt = verticesYaw->at(j);
			osg::Matrix rotatematrix = osg::Matrix::rotate(-anglePitch, osg::Y_AXIS);
			osg::Vec3  tmp = pt * rotatematrix;
			verticesYaw->at(j) = tmp;
		}
		///////////////////////////////////////////////////////////////////////////////////////////////////////////////
	}
	////// 更新 Geometry 的显示列表
//	geom->dirtyGLObjects();
//  geomPitch->dirtyGLObjects();
//	geomYaw->dirtyGLObjects();

	geom->removePrimitiveSet(0, geom->getNumPrimitiveSets());
	geomPitch->removePrimitiveSet(0, geomPitch->getNumPrimitiveSets());
	geomYaw->removePrimitiveSet(0, geomYaw->getNumPrimitiveSets());
	geom->addPrimitiveSet(new osg::DrawArrays(GL_POINTS, 0, vertices->size()));
	geomPitch->addPrimitiveSet(new osg::DrawArrays(GL_TRIANGLE_FAN, 0, verticesPitch->size()));
	geomYaw->addPrimitiveSet(new osg::DrawArrays(GL_TRIANGLE_FAN, 0, verticesYaw->size()));
}


void FieldNode::adjusField()
{
	adjusFieldSector();
}

void FieldNode::adjustFieldAxis(E_MODEL_TYPE modetype, E_MODEL_TYPE transmodetype, float ix, float iy)
{
	switch (modetype)
	{
	case E_MODEL_TYPE_FIELD_PITCH_START:
	{
		m_pitchAngleStart = m_pitchAngleStart + ix;
		if (abs(m_pitchAngleStart) > 360)
		{
			m_pitchAngleStart = 0;
		}

		m_pitchFlareAngle = m_pitchAngleEnd - m_pitchAngleStart;
		m_pitchAngle = m_pitchAngleStart + m_pitchFlareAngle / 2;
	}
	break;
	case E_MODEL_TYPE_FIELD_PITCH_END:
	{
		m_pitchAngleEnd = m_pitchAngleEnd + ix;
		if (abs(m_pitchAngleEnd) > 360)
		{
			m_pitchAngleEnd = 0;
		}

		m_pitchFlareAngle = m_pitchAngleEnd - m_pitchAngleStart;
		m_pitchAngle = m_pitchAngleEnd - m_pitchFlareAngle / 2;
	}
	break;
	case E_MODEL_TYPE_FIELD_YAW_START:
	{
		m_yawAngleStart = m_yawAngleStart + ix;
		if (abs(m_yawAngleStart) > 360)
		{
			m_yawAngleStart = 0;
		}

		m_yawFlareAngle = m_yawAngleEnd - m_yawAngleStart;
		m_yawAngle = m_yawAngleStart + m_yawFlareAngle / 2;
	}
	break;
	case E_MODEL_TYPE_FIELD_YAW_END:
	{
		m_yawAngleEnd = m_yawAngleEnd + ix;
		if (abs(m_yawAngleEnd) > 360)
		{
			m_yawAngleEnd = 0;
		}
		m_yawFlareAngle = m_yawAngleEnd - m_yawAngleStart;
		m_yawAngle = m_yawAngleEnd - m_yawFlareAngle / 2;
	}
	break;

	case E_MODEL_TYPE_FIELD_ADJUST:
	{
		m_yawAngle = m_yawAngle + ix;
		if (abs(m_yawAngle) > 360)
		{
			m_yawAngle = 0;
		}

		m_pitchAngle = m_pitchAngle + iy;
		if (abs(m_pitchAngle) > 360)
		{
			m_pitchAngle = 0;
		}

		// 偏航 x
		m_yawAngleStart = m_yawAngle - m_yawFlareAngle / 2;
		m_yawAngleEnd = m_yawAngle + m_yawFlareAngle / 2;

		// 俯仰 y
		m_pitchAngleStart = m_pitchAngle - m_pitchFlareAngle / 2;
		m_pitchAngleEnd = m_pitchAngle + m_pitchFlareAngle / 2;
	}
	break;
	case E_MODEL_TYPE_FIELD_ANCHOR:
	case E_MODEL_TYPE_FIELD_SECTOR:
	case E_MODEL_TYPE_FIELD_SECTOR_YAW:
	case E_MODEL_TYPE_FIELD_SECTOR_PITCH:
	{
		m_pModelSceneData->showBoundingBox(m_trans);
	}
	break;	
	default:
		break;
	}			
	if ((modetype != E_MODEL_TYPE_FIELD_ANCHOR) &&
		(modetype != E_MODEL_TYPE_FIELD_SECTOR)	&&
		(modetype != E_MODEL_TYPE_FIELD_SECTOR_YAW) &&
		(modetype != E_MODEL_TYPE_FIELD_SECTOR_PITCH))
	{
		updateMatrix(getAxisSwitchNode(E_MODEL_TYPE_FIELD_PITCH_START), m_yawAngle, m_pitchAngleStart);
		updateMatrix(getAxisSwitchNode(E_MODEL_TYPE_FIELD_PITCH_END), m_yawAngle, m_pitchAngleEnd);
		updateMatrix(getAxisSwitchNode(E_MODEL_TYPE_FIELD_YAW_START), m_yawAngleStart, m_pitchAngle);
		updateMatrix(getAxisSwitchNode(E_MODEL_TYPE_FIELD_YAW_END), m_yawAngleEnd, m_pitchAngle);
		updateMatrix(getAxisSwitchNode(E_MODEL_TYPE_FIELD_ADJUST), m_yawAngle, m_pitchAngle);

		if (m_bSelected)
		{
			m_pModelSceneData->showBoundingBox(m_trans);
		}
    }
}

std::unordered_map<uint64_t, std::tuple<E_MODEL_TYPE, NodeInstance*>>& FieldNode::getFieldAxis()
{
	return m_fieldAxis;
}


void FieldNode::setAxisShow(bool bShow)
{
	auto getAxis = [&](E_MODEL_TYPE modetype) ->NodeInstance *{
		auto itor = std::find_if(m_fieldAxis.begin(),
			m_fieldAxis.end(), [&](const std::unordered_map<uint64_t, std::tuple<E_MODEL_TYPE, NodeInstance*>>::value_type &vt) {
			return std::get<0>(vt.second) == modetype;
		});
		if (itor != m_fieldAxis.end())
		{
			return (std::get<1>(itor->second));
		}
		return nullptr;
	};

	//getAxis(E_MODEL_TYPE_FIELD_SECTOR_YAW)->setNodeSwitch(DrawFunc::getModelId(getAxis(E_MODEL_TYPE_FIELD_SECTOR_YAW)->getNode()), bShow);
	//getAxis(E_MODEL_TYPE_FIELD_SECTOR_PITCH)->setNodeSwitch(DrawFunc::getModelId(getAxis(E_MODEL_TYPE_FIELD_SECTOR_PITCH)->getNode()), bShow);

	getAxis(E_MODEL_TYPE_FIELD_PITCH_START)->setNodeSwitch(DrawFunc::getModelId(getAxis(E_MODEL_TYPE_FIELD_PITCH_START)->getNode()), bShow);
	getAxis(E_MODEL_TYPE_FIELD_PITCH_END)->setNodeSwitch(DrawFunc::getModelId(getAxis(E_MODEL_TYPE_FIELD_PITCH_END)->getNode()), bShow);
	getAxis(E_MODEL_TYPE_FIELD_YAW_START)->setNodeSwitch(DrawFunc::getModelId(getAxis(E_MODEL_TYPE_FIELD_YAW_START)->getNode()), bShow);
	getAxis(E_MODEL_TYPE_FIELD_YAW_END)->setNodeSwitch(DrawFunc::getModelId(getAxis(E_MODEL_TYPE_FIELD_YAW_END)->getNode()), bShow);

}


void FieldNode::appendSubSensingNode(FieldNode * parentFieldNode)
{
	if (m_subSensingNode)
	{
		m_subSensingNode->addChild(parentFieldNode);
	}
}

void FieldNode::removeSubSensingNode(FieldNode * parentFieldNode)
{
	if (m_subSensingNode)
	{
		m_subSensingNode->removeChild(parentFieldNode);
	}
}


FieldNode * FieldNode::getSubSensingNode(uint64_t sensingid)
{
	FieldNode * subSensingNode = nullptr;
	if (m_subSensingNode)
	{
		for (int i = 0; i < m_subSensingNode->getNumChildren(); i++)
		{
			FieldNode * subSensingNodeTmp = dynamic_cast<FieldNode *>(m_subSensingNode->getChild(i));
			if (subSensingNodeTmp && subSensingNodeTmp->getInstanceid() == sensingid)
			{
				subSensingNode = subSensingNodeTmp;
				break;
			}
		}
	}
	return subSensingNode;
}

osg::ref_ptr<osg::Group> FieldNode::getSubSensingNodeGroup()
{
	return  m_subSensingNode;
}

void FieldNode::setParentFieldNode(FieldNode * parentFieldNode)
{
	m_parentFieldNode = parentFieldNode;
}

FieldNode * FieldNode::getParentFieldNode()
{
	return m_parentFieldNode;
}

FieldNode::E_FIELDNODE_TYPE FieldNode::getNodeType()
{
	return m_nodeType;
}

osg::Matrix FieldNode::getTransformMatrix()
{
	return m_trans->getMatrix();
}

void FieldNode::updateMatrix(osg::ref_ptr<osg::Switch> switchnode, float ywaeularangle, float pitcheularangle)
{
	if (switchnode)
	{
		osg::ref_ptr<osg::MatrixTransform> transmatrix = switchnode->asGroup()->getChild(0)->asTransform()->asMatrixTransform();

		if (transmatrix)
		{
			auto quat = DrawFunc::getquat(glm::vec3(osg::DegreesToRadians(0.0), osg::DegreesToRadians(-pitcheularangle), osg::DegreesToRadians(ywaeularangle)));
			auto osgquat = osg::Quat(quat.x, quat.y, quat.z, quat.w);
			osg::Matrix matrixTmp = osg::Matrix::identity();
			//matrixTmp *= osg::Matrix::scale(transmatrix->getMatrix().getScale());
			matrixTmp *= osg::Matrix::rotate(osgquat);

			transmatrix->setMatrix(matrixTmp);
		}
	}
}
