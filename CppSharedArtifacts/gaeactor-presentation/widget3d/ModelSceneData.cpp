#include "ModelSceneData.h"

#include <osgFX/Scribe>
#include <osg/Switch>
#include <osgDB/ReadFile>
#include <osg/MatrixTransform>
#include <osg/Multisample>
#include <osgGA/TrackballManipulator>
#include <osgGA/StateSetManipulator>
#include <QCoreApplication>
#include "QtOsgWidget.h"
#include "NodeInstance.h"
#include "CommFunc.h"
#include "../components/function.h"

#include <QJsonArray>

#include <osg/ComputeBoundsVisitor>
#include <osg/BoundingBox>
#include <osg/BoundingSphere>
#include <osgUtil/SmoothingVisitor>
#include <osg/PolygonOffset>
#include <osg/CullFace>
#include <osg/Array>
#include <osgText/Text>
#include "NodeOutLine.h"

#include <osg/ShapeDrawable>

//#include "../uiwidget/agenteditpanel.h"

#include "FieldNode.h"


#define NODEINSTANCE_START_INDEX (3)
ModelSceneData::ModelSceneData(E_SCENEDATA_TYPE _scenedata_type, OSGHandler* _pOSGHandler, QtOSGWidget *pQtOSGWidget)
    :SceneData(_scenedata_type, _pOSGHandler, pQtOSGWidget),
	m_pQtModelWidget(nullptr)
{
	qRegisterMetaType<osg::Vec3f>("osg::Vec3f");
}

ModelSceneData::~ModelSceneData()
{

}

void ModelSceneData::addModelNode(const QString &modelpath, const QModelIndex& index, bool bLoad)
{
	QPair<uint64_t, QString> retlist;
	//	QMutexLocker lock(m_pQtOSGWidget->getRendererMutex());
	QString path = modelpath;

	NodeInstance* pNodeInstance = new NodeInstance(this, DrawFunc::gettoStdStringName(modelpath), getTransRoot()->getStateSet());
	if (pNodeInstance && pNodeInstance->getNumChildren() > 0)
	{
		addNode(pNodeInstance);
		uint64_t instanceId = pNodeInstance->getSwitchModelId();
		m_agentsdata.insert(std::make_pair(instanceId, pNodeInstance));
		//resetGround();
		retlist = qMakePair(instanceId, pNodeInstance->getModelName());



		if (!m_pois.empty())
		{
			for (auto _pois_itor = m_pois.begin(); _pois_itor != m_pois.end(); _pois_itor++)
			{
				pNodeInstance->addPoi(_pois_itor->first, std::get<0>(_pois_itor->second), std::get<1>(_pois_itor->second), std::get<2>(_pois_itor->second), std::get<3>(_pois_itor->second));
			}
			m_pois.clear();
		}
	}

	if (m_pQtModelWidget)
	{
		m_pQtModelWidget->addModelFinished(retlist, index, bLoad);
	}
}

void ModelSceneData::initDiplayNode()
{
	initOrCreateRootChildNode();

	addCoordiante();

    m_groundScene = new osg::Switch;

	//m_groundScene->addChild(createGround(m_root->getChild(0)->asNode()));
	osg::ref_ptr<osg::StateSet> stateset = m_groundScene->getOrCreateStateSet();
    stateset->setMode(GL_LIGHTING, osg::StateAttribute::ON);
    m_noderoot->addChild(m_groundScene);

    if(m_scenedata_type == E_SCENEDATA_TYPE_MODEL)
    {
        m_groundScene->addChild(DrawFunc::createGroundGrid(100,100));
    }
    else if(m_scenedata_type == E_SCENEDATA_TYPE_MODEL2)
    {
        m_groundScene->addChild(DrawFunc::createGroundGrid(4 * USING_SCALE_1000,40));
    }

	m_boundingBox = new osg::Group;

	//m_groundScene->addChild(createGround(m_root->getChild(0)->asNode()));
	osg::ref_ptr<osg::StateSet> stateset2 = m_boundingBox->getOrCreateStateSet();
	stateset2->setMode(GL_LIGHTING, osg::StateAttribute::ON);
    m_noderoot->addChild(m_boundingBox);
    if(m_scenedata_type == E_SCENEDATA_TYPE_MODEL2)
    {
        QString nodepath = QCoreApplication::applicationDirPath() + QString::fromStdString("/res/osgearth/Star/");
        //加入天空盒
        m_noderoot->addChild(DrawFunc::createSkyBox(nodepath.toStdString()));
    }
}

void ModelSceneData::resetGround()
{
    m_groundScene->removeChildren(0, m_groundScene->getNumChildren());
    m_groundScene->addChild(DrawFunc::createGround(m_noderoot->getChild(0)->asNode()));
	//	m_groundScene->addChild(DrawFunc::createGroundGrid());
}



void ModelSceneData::initOrCreateRootChildNode()
{
    if (this->getNodeRoot()->getNumChildren() != 0)
	{
		return;
    }
    this->getNodeRoot()->removeChildren(0, this->getNodeRoot()->getNumChildren());
	osg::ref_ptr<osg::MatrixTransform> pParentTrans = new osg::MatrixTransform;
	pParentTrans->setName(ROOTNODE_TRANS_NAME);
    //// 设置变换矩阵，将 Z 轴指向上方
    if(m_scenedata_type == E_SCENEDATA_TYPE_MODEL)
    {
        osg::Matrix worldMatrix = osg::Matrix::identity();
        worldMatrix *= osg::Matrix::rotate(osg::DegreesToRadians(90.0), osg::Z_AXIS);
        pParentTrans->setMatrix(worldMatrix);
    }
    else if(m_scenedata_type == E_SCENEDATA_TYPE_MODEL2)
    {
        osg::Matrix worldMatrix = osg::Matrix::identity();
#ifdef USING_Z_AXIS_ROTATE
        worldMatrix *= osg::Matrix::rotate(osg::DegreesToRadians(90.0), osg::Z_AXIS);
#endif
        pParentTrans->setMatrix(worldMatrix);
    }

    m_noderoot->addChild(pParentTrans);
	this->setSwitchNodeVisiable(true);

	osg::ref_ptr<osg::Group> textGroup = new osg::Group();
	textGroup->setName(ROOTNODE_TEXT_NAME);
	getTransRoot()->addChild(textGroup);

#if 0
	osg::ref_ptr<osg::MatrixTransform> coordianteGroup = new osg::MatrixTransform();
	pParentTrans->addChild(coordianteGroup);
#else
	osg::ref_ptr<osg::Switch> coordianteGroup = new osg::Switch();
	getTransRoot()->addChild(coordianteGroup);
#endif

	osg::ref_ptr<osg::MatrixTransform> fieldGroup = new osg::MatrixTransform();
	getTransRoot()->addChild(fieldGroup);

	//osg::ref_ptr<osg::Vec4Array> color = new osg::Vec4Array();
	//color->push_back(osg::Vec4(0, 1, 1, 1));
	////osg::ref_ptr<NodeInstance> pNodeInstance = dynamic_cast<NodeInstance*>(child->asNode());
	////if (pNodeInstance)
	//{
	//	//		osg::ref_ptr<osg::Vec3Array>  projection_vertices = pNodeInstance->getProjectionCoordinate();
	//	osg::ref_ptr<osg::Vec3Array>  projection_vertices = new osg::Vec3Array();
	//	projection_vertices->push_back(osg::Vec3f(0, 0, 0));
	//	projection_vertices->push_back(osg::Vec3f(0, 1, 0));
	//	projection_vertices->push_back(osg::Vec3f(1, 1, 0));
	//	projection_vertices->push_back(osg::Vec3f(1, 0, 0));
	//	//projection_vertices->push_back(osg::Vec3d(0, 0, 0));
	//	//projection_vertices->push_back(osg::Vec3d(0, 0, 0.5));
	//	//projection_vertices->push_back(osg::Vec3d(-0.5, 0, 0.5));
	//	//projection_vertices->push_back(osg::Vec3d(-0.5, 0, 0));


	//	osg::Matrix MVP = this->m_pOSGHandler->m_pCamera->getViewMatrix() * this->m_pOSGHandler->m_pCamera->getProjectionMatrix();

	//	auto geo = DrawFunc::createGraphical(E_MODEL_TYPE_PROJECTION, "PROJECTION", projection_vertices, color, MVP);
	//	projectGroup->addChild(geo);
	//}

	//// 步骤五：创建光照对象
	//osg::ref_ptr<osg::Light> pLight = new osg::Light();
	//// 设置光照对应的光照点，对应GL_LIGHT0
	//pLight->setLightNum(lightInfo.m_lightNum);
	//// 设置光照方向
	//pLight->setDirection(lightInfo.m_direction);
	//// 设置光照位置，最后一个参数0-平行光，1-点光源
	//pLight->setPosition(lightInfo.m_position);
	////设置环境光的颜色
	//pLight->setAmbient(osg::Vec4(lightInfo.m_ambient.x(), lightInfo.m_ambient.y(), lightInfo.m_ambient.z(), 0.2));
	//// 设置散射光颜色: 红光/白光
	//pLight->setDiffuse(osg::Vec4(lightInfo.m_diffuse.x(), lightInfo.m_diffuse.y(), lightInfo.m_diffuse.z(), 0.2));
	//pLight->setSpecular(osg::Vec4(0.1, 0.1, 0.1, 0.2));

	//  pLight->setSpotCutoff(20.0f);
	//  pLight->setSpotExponent(10.0f);
//      // 设置常量衰减指数
//  pLight->setConstantAttenuation(lightInfo.m_constantAttenuation);
//  // 设置线行衰减指数
//  pLight->setLinearAttenuation(lightInfo.m_linearAttenuation);
//  // 设置二次衰减指数
//  pLight->setQuadraticAttenuation(lightInfo.m_quadraticAttenuation);

	//initLight();
}

void ModelSceneData::initLight()
{
	osg::Group * pGroup = getTransRoot();
	osg::ref_ptr<osg::Switch> pLightSwitch = new osg::Switch;
	pLightSwitch->setName("root_Light");

	osg::ref_ptr<osg::StateSet> pStateSet = pGroup->getOrCreateStateSet();
	//当光照计算结果过于明亮或者暗淡时，允许法线的重缩放
	pStateSet->setMode(GL_RESCALE_NORMAL, osg::StateAttribute::ON);
	//场景中的缩放变换非均匀时，允许法线归一化，以保证法线为单位长度
	pStateSet->setMode(GL_NORMALIZE, osg::StateAttribute::ON);

	pStateSet->setMode(GL_LIGHTING, osg::StateAttribute::ON);
	pStateSet->setMode(GL_LIGHT0, osg::StateAttribute::ON);//朝向(0,0,1)
	pStateSet->setMode(GL_LIGHT1, osg::StateAttribute::OFF);//朝向(0,0,-1)
	pStateSet->setMode(GL_LIGHT2, osg::StateAttribute::OFF);//朝向(0,-1,0)
	pStateSet->setMode(GL_LIGHT3, osg::StateAttribute::OFF);//朝向(0,1,0)
	pStateSet->setMode(GL_LIGHT4, osg::StateAttribute::OFF);//朝向(-1,0,0)
	pStateSet->setMode(GL_LIGHT5, osg::StateAttribute::OFF);//朝向(1,0,0)
// 
	osg::BoundingSphere bs;
	pGroup->computeBound();
	bs = pGroup->getBound();
	//  float lightRadius = 1;// bs.radius();
	float lightRadius = bs.radius();
	// 
	osg::Vec4 posCenter = osg::Vec4(bs.center().x(), bs.center().y(), bs.center().z(), 0);
	//  osg::Vec4 posCenter = osg::Vec4(0, 0, 0, 0);
	osg::Vec4 posMinus_Y = osg::Vec4(posCenter.x(), posCenter.y() - lightRadius, posCenter.z(), 0.0);
	osg::Vec4 posPlus_Y = osg::Vec4(posCenter.x(), posCenter.y() + lightRadius, posCenter.z(), 0.0);
	osg::Vec4 posMinus_Z = osg::Vec4(posCenter.x(), posCenter.y(), posCenter.z() - lightRadius, 0.0);
	osg::Vec4 posPlus_Z = osg::Vec4(posCenter.x(), posCenter.y(), posCenter.z() + lightRadius, 0.0);
	osg::Vec4 posMinus_X = osg::Vec4(posCenter.x() - lightRadius, posCenter.y(), posCenter.z(), 0.0);
	osg::Vec4 posPlus_X = osg::Vec4(posCenter.x() + lightRadius, posCenter.y(), posCenter.z(), 0.0);

#if 1

	osg::ref_ptr<osg::LightSource> pLightSource = new osg::LightSource;
	pLightSource->setName("light source1");
	// 步骤五：创建光照对象
	osg::ref_ptr<osg::Light> pLight = new osg::Light();
	//  // 设置光照对应的光照点，对应GL_LIGHT0
	pLight->setLightNum(1);
	//  // 设置光照方向
	pLight->setDirection(osg::Vec3(0.0, 0.0, -1.0));
	//  // 设置光照位置，最后一个参数0-平行光，1-点光源
	pLight->setPosition(posPlus_Z);
	//  //设置环境光的颜色
	pLight->setAmbient(osg::Vec4(1.0, 1.0, 1.0, 1.0));
	//  // 设置散射光颜色: 红光/白光
	pLight->setDiffuse(osg::Vec4(1.0, 1.0, 1.0, 1.0));
	pLight->setSpecular(osg::Vec4(1.0, 1.0, 1.0, 1.0));

	//  pLight->setSpotCutoff(20.0f);
	//  pLight->setSpotExponent(10.0f);
//      // 设置常量衰减指数
//  pLight->setConstantAttenuation(lightInfo.m_constantAttenuation);
//  // 设置线行衰减指数
//  pLight->setLinearAttenuation(lightInfo.m_linearAttenuation);
//  // 设置二次衰减指数
//  pLight->setQuadraticAttenuation(lightInfo.m_quadraticAttenuation);
	// 创建光源
	pLightSource->setLight(pLight.get());

	//  osg::LightModel* lightModel = new osg::LightModel;
	//  lightModel->setAmbientIntensity(osg::Vec4(1.0f, 0.0f, 0.0f, 1.0f));
	//  pLightSource->getOrCreateStateSet()->setAttribute(lightModel);
	pLightSwitch->addChild(pLightSource.get());


#else

	osg::ref_ptr<osg::Light> pLight = new osg::Light();
	//  // 设置光照对应的光照点，对应GL_LIGHT0
	pLight->setLightNum(1);
	//  // 设置光照方向
	pLight->setDirection(osg::Vec3(0.0, 0.0, -1.0));
	//  // 设置光照位置，最后一个参数0-平行光，1-点光源
	pLight->setPosition(posPlus_Z);
	//  //设置环境光的颜色
	pLight->setAmbient(osg::Vec4(1.0, 1.0, 1.0, 1.0));
	//  // 设置散射光颜色: 红光/白光
	pLight->setDiffuse(osg::Vec4(1.0, 1.0, 1.0, 1.0));
	pLight->setSpecular(osg::Vec4(1.0, 1.0, 1.0, 1.0));

	osg::ref_ptr<osg::LightSource> pLightSource0 = DrawFunc::creteOneLight(tagLightInfo(0, posMinus_Z, osg::Vec3(0.0, 0.0, 1.0), pLight->getAmbient(), pLight->getDiffuse()));
	osg::ref_ptr<osg::LightSource> pLightSource1 = DrawFunc::creteOneLight(tagLightInfo(1, posPlus_Z, osg::Vec3(0.0, 0.0, -1.0), pLight->getAmbient(), pLight->getDiffuse()));
	osg::ref_ptr<osg::LightSource> pLightSource2 = DrawFunc::creteOneLight(tagLightInfo(2, posPlus_Y, osg::Vec3(0.0, -1.0, 0.0), pLight->getAmbient(), pLight->getDiffuse()));
	osg::ref_ptr<osg::LightSource> pLightSource3 = DrawFunc::creteOneLight(tagLightInfo(3, posMinus_Y, osg::Vec3(0.0, 1.0, 0.0), pLight->getAmbient(), pLight->getDiffuse()));
	osg::ref_ptr<osg::LightSource> pLightSource4 = DrawFunc::creteOneLight(tagLightInfo(4, posPlus_X, osg::Vec3(-1.0, 0.0, 0.0), pLight->getAmbient(), pLight->getDiffuse()));
	osg::ref_ptr<osg::LightSource> pLightSource5 = DrawFunc::creteOneLight(tagLightInfo(5, posMinus_X, osg::Vec3(1.0, 0.0, 0.0), pLight->getAmbient(), pLight->getDiffuse()));


	osg::LightModel* lightModel = new osg::LightModel;
	lightModel->setAmbientIntensity(osg::Vec4(1.0f, 0.0f, 0.0f, 1.0f));
	pLightSource0->getOrCreateStateSet()->setAttribute(lightModel);
	pLightSource1->getOrCreateStateSet()->setAttribute(lightModel);
	pLightSource2->getOrCreateStateSet()->setAttribute(lightModel);
	pLightSource3->getOrCreateStateSet()->setAttribute(lightModel);
	pLightSource4->getOrCreateStateSet()->setAttribute(lightModel);
	pLightSource5->getOrCreateStateSet()->setAttribute(lightModel);

	pLightSwitch->addChild(pLightSource0.get());
	pLightSwitch->addChild(pLightSource1.get());
	pLightSwitch->addChild(pLightSource2.get());
	pLightSwitch->addChild(pLightSource3.get());
	pLightSwitch->addChild(pLightSource4.get());
	pLightSwitch->addChild(pLightSource5.get());
#endif

	DrawFunc::enableNodeLight(pLightSwitch, true);

	pGroup->addChild(pLightSwitch.get());
}


osg::ref_ptr<osg::Group> ModelSceneData::getTransRoot()
{
    return m_noderoot->getChild(0)->asGroup();
}


osg::ref_ptr<osg::Group> ModelSceneData::getFieldRoot()
{

    return m_noderoot->getChild(0)->asGroup()->getChild(2)->asGroup();
}

osg::ref_ptr<osg::Group> ModelSceneData::getTipsTextRoot()
{
    return m_noderoot->getChild(0)->asGroup()->getChild(0)->asGroup();
}

#if 0
osg::ref_ptr<osg::MatrixTransform> ModelSceneData::getCoordianteGroup()
{
	return m_root->getChild(0)->asGroup()->getChild(1)->asTransform()->asMatrixTransform();
}
#else
osg::ref_ptr<osg::Switch> ModelSceneData::getCoordianteGroup()
{
    return m_noderoot->getChild(0)->asGroup()->getChild(1)->asSwitch();
}
#endif

osg::ref_ptr<osg::MatrixTransform> ModelSceneData::getFieldGroup()
{
    return m_noderoot->getChild(0)->asGroup()->getChild(2)->asTransform()->asMatrixTransform();
}

void ModelSceneData::setCoordianteGroupVisiable(bool bVisiable, const osg::Matrix &matrixTmp, osg::ref_ptr<osg::Node> node, E_COORDIANT_TYPE coordiantType)
{
	osg::ref_ptr<osg::Switch> coordianteGroup = getCoordianteGroup();
	//for (int i = 0; i < coordianteGroup->asGroup()->getNumChildren(); i++)
	//{
	//	coordianteGroup->setValue(i, bVisiable);
	//}


	if (coordiantType & E_COORDIANT_TYPE_SCALE)
	{
		coordianteGroup->setValue(0, bVisiable);
	}
	coordianteGroup->setValue(0, false);


	if (coordiantType & E_COORDIANT_TYPE_ROTATE)
	{
		coordianteGroup->setValue(1, bVisiable);
	}


	if (coordiantType & E_COORDIANT_TYPE_TRANSLATE)
	{
		coordianteGroup->setValue(2, bVisiable);
	}

	if (!bVisiable && m_selection)
	{
		if (coordiantType & E_COORDIANT_TYPE_SCALE)
		{
			m_tad->removeTransformUpdating(m_selection);
		}

		if (coordiantType & E_COORDIANT_TYPE_ROTATE)
		{
			m_dragger->removeTransformUpdating(m_selection);
		}

		if (coordiantType & E_COORDIANT_TYPE_TRANSLATE)
		{
			m_Move3d->removeTransformUpdating(m_selection);
		}
		m_selection = nullptr;
	}
	else
	{
		float radius = 3.0;
		float scale = 1.0;
		if (node)
		{
			osg::ComputeBoundsVisitor cbbv;
			node->accept(cbbv);
			osg::BoundingBox bb = cbbv.getBoundingBox();
			radius = bb.radius();
			if (radius < 1.0)
			{
				radius = 1.0f;
			}
			scale = radius / 3 * 2;

			//m_selection->removeChildren(0, m_selection->getNumChildren());
			//m_selection->addChild(node);

			osg::Matrix tmp = osg::Matrix::identity();

#if 0
			osg::Vec3f center = node->getBound().center()*matrixTmp;
			tmp *= osg::Matrix::rotate(osg::DegreesToRadians(90.0f), osg::Z_AXIS);
			tmp *= osg::Matrix::translate(center);
			tmp *= osg::Matrix::rotate(osg::DegreesToRadians(-90.0f), osg::Z_AXIS);
#else
			osg::Vec3f trans = matrixTmp.getTrans();
			tmp *= osg::Matrix::scale(osg::Vec3f(scale, scale, scale));
			tmp *= osg::Matrix::rotate(osg::DegreesToRadians(90.0f), osg::Z_AXIS);
			tmp *= osg::Matrix::translate(osg::Vec3f(trans.x(), trans.y(), trans.z()));
			tmp *= osg::Matrix::rotate(osg::DegreesToRadians(-90.0f), osg::Z_AXIS);
#endif
			if (coordiantType & E_COORDIANT_TYPE_SCALE)
			{
				m_tad->setMatrix(tmp);
			}

			if (coordiantType & E_COORDIANT_TYPE_ROTATE)
			{
				//osg::Matrix tmp2 = tmp;
				//tmp2 *= osg::Matrix::rotate(osg::DegreesToRadians(90.0f), osg::Z_AXIS);
				m_dragger->setMatrix(tmp);
			}
			if (!isTranslateDraggerActive())
			{
				if (coordiantType & E_COORDIANT_TYPE_TRANSLATE)
				{
					m_Move3d->setMatrix(tmp);
				}
			}

			if (node->asTransform()->asMatrixTransform() && m_selection != node->asTransform()->asMatrixTransform())
			{
				if (m_selection)
				{
					if (coordiantType & E_COORDIANT_TYPE_SCALE)
					{
						m_tad->removeTransformUpdating(m_selection);
					}

					if (coordiantType & E_COORDIANT_TYPE_ROTATE)
					{
						m_dragger->removeTransformUpdating(m_selection);
					}
					if (!isTranslateDraggerActive())
					{
						if (coordiantType & E_COORDIANT_TYPE_TRANSLATE)
						{
							m_Move3d->removeTransformUpdating(m_selection);
						}
					}
				}

				if (coordiantType & E_COORDIANT_TYPE_SCALE)
				{
					m_tad->addTransformUpdating(node->asTransform()->asMatrixTransform());

					m_tad->setHandleEvents(true);
				}

				if (coordiantType & E_COORDIANT_TYPE_ROTATE)
				{
					m_dragger->addTransformUpdating(node->asTransform()->asMatrixTransform());

					m_dragger->setHandleEvents(true);
				}


				if (coordiantType & E_COORDIANT_TYPE_TRANSLATE)
				{
					if (!isTranslateDraggerActive())
					{
						m_Move3d->addTransformUpdating(node->asTransform()->asMatrixTransform());

						m_Move3d->setHandleEvents(true);
					}
				}

				m_selection = node->asTransform()->asMatrixTransform();
			}
		}
	}
}

void ModelSceneData::addCoordiante()
{
	m_selection = nullptr;

	//盒式拖拽器
	m_tad = new osgManipulator::TabBoxDragger();
	m_tad->setupDefaultGeometry();
	m_tad->setMatrix(osg::Matrix::identity());
	m_tad->addTransformUpdating(m_selection);
	m_tad->setHandleEvents(true);

	//旋转拖拽器
	m_dragger = new osgManipulator::TrackballDragger();
	m_dragger->setupDefaultGeometry();
	m_dragger->setMatrix(osg::Matrix::identity());
	m_dragger->addTransformUpdating(m_selection);
	m_dragger->setHandleEvents(true);
	m_dragger->setAxisLineWidth(5.0f);

	//三维平移拖拽器
	m_Move3d = new osgManipulator::TranslateAxisDragger();
	m_Move3d->setupDefaultGeometry();
	m_Move3d->addTransformUpdating(m_selection);
	m_Move3d->setMatrix(osg::Matrix::identity());
	m_Move3d->addTransformUpdating(m_selection);
	m_Move3d->setHandleEvents(true);

	m_Move3d->setAxisLineWidth(5.0f);
	m_Move3d->setPickCylinderRadius(0.5f);
	m_Move3d->setConeHeight(1.5f);

	osg::ref_ptr<osg::Switch> coordianteGroup = getCoordianteGroup();


	coordianteGroup->addChild(m_tad);
	coordianteGroup->addChild(m_dragger);
	coordianteGroup->addChild(m_Move3d);
	for (int i = 0; i < coordianteGroup->asGroup()->getNumChildren(); i++)
	{
		coordianteGroup->setValue(i, false);
	}
}


void ModelSceneData::refreshProject()
{
	unsigned int childNum = getTransRoot()->getNumChildren();
	for (unsigned int i = NODEINSTANCE_START_INDEX; i < childNum; i++)
	{
		osg::ref_ptr<NodeInstance> pNodeInstance = dynamic_cast<NodeInstance*>(getTransRoot()->getChild(i));
		if (pNodeInstance)
		{
			pNodeInstance->refreshProjection();
		}
	}
}



void ModelSceneData::clearAllFied()
{
	m_fielddata.clear();
	m_axisdata.clear();
	getFieldGroup()->removeChildren(0, this->getFieldGroup()->getNumChildren());
}

void ModelSceneData::clearAllSensing()
{
	setCoordianteGroupVisiable(false, osg::Matrix::identity(), nullptr);
	for (int i = 0; i < this->getFieldGroup()->getNumChildren(); i++)
	{
		FieldNode* pNodefield = dynamic_cast<FieldNode*>(this->getFieldGroup()->getChild(i));
		if (pNodefield)
		{
			auto subgroup = pNodefield->getSubSensingNodeGroup();
			std::vector<uint64_t> _subsensingid;
			//获取field 下面挂载的sensing 的id
			for (int i = 0; i < subgroup->getNumChildren(); i++)
			{
				FieldNode* psubNodefield = dynamic_cast<FieldNode*>(subgroup->getChild(i));
				if (psubNodefield)
				{
					_subsensingid.push_back(psubNodefield->getInstanceid());
				}
			}

			for (int i = 0; i < _subsensingid.size(); i++)
			{
				uint64_t subsensingid = _subsensingid.at(i);
				clearSensing(pNodefield->getInstanceid(), subsensingid);
			}
		}
	}
}

void ModelSceneData::clearAllModel()
{
	setCoordianteGroupVisiable(false, osg::Matrix::identity(), nullptr);
	m_agentsdata.clear();
	getTransRoot()->removeChildren(NODEINSTANCE_START_INDEX, this->getTransRoot()->getNumChildren() - NODEINSTANCE_START_INDEX);
}

void ModelSceneData::clearAxisData(FieldNode* pNodefield)
{
	std::unordered_map<uint64_t, std::tuple<E_MODEL_TYPE, NodeInstance*>>& fieldaxis = pNodefield->getFieldAxis();
	auto itor = fieldaxis.begin();
	while (itor != fieldaxis.end())
	{
		auto axisitor = std::find_if(m_axisdata.begin(), m_axisdata.end(), [&](const std::unordered_map<uint64_t, std::tuple<E_MODEL_TYPE, NodeInstance*, osg::ref_ptr<osg::Node>>> ::value_type &vt) {
			return (vt.first == itor->first);
		});
		if (axisitor != m_axisdata.end())
		{
			m_axisdata.erase(axisitor);
		}
		itor++;
	}
}

void ModelSceneData::switchSlot(uint64_t instanceid, uint64_t nodeid, bool bCheck)
{
	unsigned int childNum = getTransRoot()->getNumChildren();
	for (unsigned int i = NODEINSTANCE_START_INDEX; i < childNum; i++)
	{
		osg::ref_ptr<NodeInstance> pNodeInstance = dynamic_cast<NodeInstance*>(getTransRoot()->getChild(i));
		if (pNodeInstance && pNodeInstance->getInstanceId() == instanceid)
		{
			pNodeInstance->setNodeSwitch(nodeid, bCheck);
			break;
		}
	}
}

void ModelSceneData::selectSlot(uint64_t instanceid, uint64_t nodeid, bool bCheck, bool bMouseClick /*= true*/)
{
	unsigned int childNum = getTransRoot()->getNumChildren();
	for (unsigned int i = NODEINSTANCE_START_INDEX; i < childNum; i++)
	{
		osg::ref_ptr<NodeInstance> pNodeInstance = dynamic_cast<NodeInstance*>(getTransRoot()->getChild(i));
		if (pNodeInstance && pNodeInstance->getInstanceId() == instanceid)
		{
			pNodeInstance->setNodeSelect(nodeid, bCheck);
			break;
		}
	}

	if (bMouseClick && bCheck)
	{
		if (m_pQtModelWidget)
		{
			m_pQtModelWidget->updateOpreateNodeSelect(instanceid, nodeid);
		}
	}

}

void ModelSceneData::selectAxisSlot(uint64_t instanceId, E_MODEL_TYPE modetype, bool bCheck)
{
	auto itor = std::find_if(m_axisdata.begin(),
		m_axisdata.end(),
		[&](const std::unordered_map<uint64_t, std::tuple<E_MODEL_TYPE, NodeInstance*, osg::ref_ptr<osg::Node>>>::value_type &vt) {
		return (vt.first == instanceId && std::get<0>(vt.second) == modetype);
	});
	if (itor != m_axisdata.end())
	{
		osg::Vec4 yellow = osg::Vec4(1.0f, 1.0f, 0.0f, 1.0f);
		osg::Vec4 color;
		switch (modetype)
		{
		case E_MODEL_TYPE_FIELD_PITCH_START:
		case E_MODEL_TYPE_FIELD_PITCH_END:
		case E_MODEL_TYPE_FIELD_YAW_START:
		case E_MODEL_TYPE_FIELD_YAW_END:
		case E_MODEL_TYPE_FIELD_ADJUST:
		{
			FieldNode* pFieldNode = dynamic_cast<FieldNode*>(std::get<2>(itor->second).get());
			if (pFieldNode)
			{
				switch (pFieldNode->getNodeType())
				{
				case FieldNode::E_FIELDNODE_TYPE_FIELD:
				{
					color = osg::Vec4(1.0f, 0.0f, 1.0f, 1.0f);
				}
				break;
				case FieldNode::E_FIELDNODE_TYPE_SENSING:
				{
					color = osg::Vec4(0.0f, 1.0f, 1.0f, 1.0f);
				}
				break;
				default:
					break;
				}
			}


			NodeInstance* pAxisInstanceNode = dynamic_cast<NodeInstance*>(std::get<1>(itor->second));
			if (pAxisInstanceNode)
			{
				pAxisInstanceNode->setNodeSelect(DrawFunc::getModelId(pAxisInstanceNode->getNode()), bCheck);
			}
			osg::ref_ptr<osg::Switch> pswitch = std::get<1>(itor->second)->getNode()->asSwitch();
			osg::ref_ptr<osg::Group> axisTransformAll = pswitch->getChild(0)->asGroup();
			osg::ref_ptr<osg::Group> axisgroup = axisTransformAll->getChild(0)->asGroup();
			osg::ref_ptr<NodeOutline> outline = dynamic_cast<NodeOutline*>(axisgroup.get());

			if (outline)
			{
				axisgroup = outline->getChild(0)->asGroup();
			}
			unsigned int inum = axisgroup->getNumChildren();
			for (int j = 0; j < inum; j++)
			{
				osg::ref_ptr<osg::MatrixTransform> axisTransform = dynamic_cast<osg::MatrixTransform*>(axisgroup->getChild(j));
				if (axisTransform && axisTransform->getNumChildren() > 0)
				{
					osg::ref_ptr<osg::ShapeDrawable> coneDrawable = dynamic_cast<osg::ShapeDrawable*>(axisTransform->asGroup()->getChild(0));
					if (coneDrawable)
					{
						coneDrawable->setColor(bCheck ? yellow : color);
					}
				}
			}
		}
		break;

		case E_MODEL_TYPE_FIELD_ANCHOR:
		{
			FieldNode* pFieldNode = dynamic_cast<FieldNode*>(std::get<2>(itor->second).get());
			if (pFieldNode)
			{
				pFieldNode->setNodeSelect(modetype, bCheck);
			}


			NodeInstance* pAxisInstanceNode = dynamic_cast<NodeInstance*>(std::get<1>(itor->second));
			if (pAxisInstanceNode)
			{
				pAxisInstanceNode->setNodeSelect(DrawFunc::getModelId(pAxisInstanceNode->getNode()), bCheck);
			}
			osg::ref_ptr<osg::Switch> pswitch = std::get<1>(itor->second)->getNode()->asSwitch();
			osg::ref_ptr<osg::Group> axisTransformAll = pswitch->getChild(0)->asGroup();
			osg::ref_ptr<osg::Group> axisgroup = axisTransformAll->getChild(0)->asGroup();
			osg::ref_ptr<NodeOutline> outline = dynamic_cast<NodeOutline*>(axisgroup.get());

			if (outline)
			{
				axisgroup = outline->getChild(0)->asGroup();
			}
			unsigned int inum = axisgroup->getNumChildren();
			for (int j = 0; j < inum; j++)
			{
				osg::ref_ptr<osg::Geode> axisTransform = dynamic_cast<osg::Geode*>(axisgroup->asGeode());
				if (axisTransform && axisTransform->getNumChildren() > 0)
				{
					osg::ref_ptr<osg::ShapeDrawable> coneDrawable = dynamic_cast<osg::ShapeDrawable*>(axisTransform->asGroup()->getChild(0));
					if (coneDrawable)
					{
						coneDrawable->setColor(bCheck ? yellow : color);
					}
				}
			}
		}
		break;
		case E_MODEL_TYPE_FIELD_SECTOR:
		case E_MODEL_TYPE_FIELD_SECTOR_YAW:
		case E_MODEL_TYPE_FIELD_SECTOR_PITCH:
		{
			FieldNode* pFieldNode = dynamic_cast<FieldNode*>(std::get<2>(itor->second).get());
			if (pFieldNode)
			{
				pFieldNode->setNodeSelect(modetype, bCheck);
			}
		}
		break;
		default:
			break;
		}
	}
}

void ModelSceneData::selectSectorSlot(uint64_t instanceId, E_MODEL_TYPE modetype)
{
	auto itor = std::find_if(m_axisdata.begin(),
		m_axisdata.end(),
		[&](const std::unordered_map<uint64_t, std::tuple<E_MODEL_TYPE, NodeInstance*, osg::ref_ptr<osg::Node>>>::value_type &vt) {
		return (vt.first == instanceId && std::get<0>(vt.second) == modetype);
	});
	if (itor != m_axisdata.end())
	{
		if ((E_MODEL_TYPE_FIELD_ANCHOR == modetype) ||
			(E_MODEL_TYPE_FIELD_SECTOR == modetype) ||
			(E_MODEL_TYPE_FIELD_SECTOR_YAW == modetype) ||
			(E_MODEL_TYPE_FIELD_SECTOR_PITCH == modetype))
		{
			FieldNode* pFieldNode = dynamic_cast<FieldNode*>(std::get<2>(itor->second)->asNode());
			if (pFieldNode)
			{
				FieldNode::E_FIELDNODE_TYPE fieldnodetype = pFieldNode->getNodeType();
				switch (fieldnodetype)
				{
				case FieldNode::E_FIELDNODE_TYPE_FIELD:
				{
					uint64_t fieldid = pFieldNode->getInstanceid();
					if (m_pQtModelWidget)
					{
						m_pQtModelWidget->updateFieldSelect(fieldid);
					}
				}break;
				case FieldNode::E_FIELDNODE_TYPE_SENSING:
				{
					uint64_t fieldid = pFieldNode->getParentFieldNode()->getInstanceid();
					uint64_t sengsingid = pFieldNode->getInstanceid();
					if (m_pQtModelWidget)
					{
						m_pQtModelWidget->updateSensingSelect(fieldid, sengsingid);
					}
				}break;
				}
			}
		}
	}
}

bool ModelSceneData::isSelectNode()
{
	bool bSelect = false;
	unsigned int childNum = getTransRoot()->getNumChildren();
	for (unsigned int i = NODEINSTANCE_START_INDEX; i < childNum; i++)
	{
		osg::ref_ptr<NodeInstance> pNodeInstance = dynamic_cast<NodeInstance*>(getTransRoot()->getChild(i));
		if (pNodeInstance)
		{
			bool bret = pNodeInstance->isSelectNode();
			bSelect |= bret;
			if (bret)
			{
				break;
			}
		}
	}
	return bSelect;
}

void ModelSceneData::showBoundingBox(osg::ref_ptr<osg::Node> node)
{
	m_boundingBox->removeChildren(0, m_boundingBox->getNumChildren());
	if (node)
	{
		m_boundingBox->addChild(DrawFunc::createBoundingBox(node));
	}
}

void ModelSceneData::dealNodeTrans(osg::ref_ptr<osg::Node> node, const osg::Matrixd &matrixTmp, int mode)
{
	if (node && \
		node->asGroup()->getChild(0))
	{
		uint64_t nodeinstanceid = DrawFunc::getModelId(node);
		NodeInstance* pNodeInstance = nullptr;
		auto agentdata_itor = std::find_if(m_agentsdata.begin(),
			m_agentsdata.end(), [&](const std::unordered_map<uint64_t, NodeInstance*>::value_type &vt)
		{
			return vt.first == nodeinstanceid;
		});

		if (agentdata_itor != m_agentsdata.end())
		{
			pNodeInstance = agentdata_itor->second;
		}

		osg::Matrix matrixnew = osg::Matrix::identity();
		int modelTypeVal;
		node->getUserValue(DISPLAY_MODEL_TYPE, modelTypeVal);
		E_MODEL_TYPE modelType = (E_MODEL_TYPE)modelTypeVal;
		if (modelType == E_MODEL_TYPE_DISPLAY_MODEL &&
			node->asGroup()->getChild(0) &&
			node->asGroup()->getChild(0)->asTransform() &&
			node->asGroup()->getChild(0)->asTransform()->asMatrixTransform())
		{
			//第一层MatrixTransform 是 gaeadiplay 用户编辑的
			osg::ref_ptr<osg::MatrixTransform> pNodeMatrixTrans = node->asGroup()->getChild(0)->asTransform()->asMatrixTransform();

			//osg::Vec3f center = pNodeMatrixTrans->getBound().center();
			//moveNodeToOrigin(pNodeMatrixTrans);
			//osg::Matrix originMatrix = pNodeMatrixTrans->getMatrix();
			//pNodeMatrixTrans->setMatrix(originMatrix*matrixTmp  * osg::Matrix::translate(center));

			osg::ref_ptr<osg::Node> nodeptr = dynamic_cast<osg::Node*>(pNodeMatrixTrans->asNode());
			osg::Matrix matrixResult = osg::Matrix::translate(pNodeMatrixTrans->getMatrix().getTrans());
			osg::Matrix matrixResultComplate = pNodeMatrixTrans->getMatrix();
			//matrixResult *= osg::Matrix::scale(pNodeMatrixTrans->getMatrix().getScale());
			//第二层MatrixTransform 是 fbx 文件 自带的
			if (node->asGroup()->getParent(0) &&
				node->asGroup()->getParent(0)->asTransform() &&
				node->asGroup()->getParent(0)->asTransform()->asMatrixTransform())
			{
				osg::ref_ptr<osg::MatrixTransform> pNodeMatrixTransParent = node->asGroup()->getParent(0)->asTransform()->asMatrixTransform();
				nodeptr = dynamic_cast<osg::Node*>(pNodeMatrixTransParent->asNode());

				matrixResult *= osg::Matrix::translate(pNodeMatrixTransParent->getMatrix().getTrans());
				//matrixResult *= osg::Matrix::scale(pNodeMatrixTransParent->getMatrix().getScale());
				matrixResultComplate *= pNodeMatrixTransParent->getMatrix();
			}
			//else
			//{
			//	osg::Vec3f center = pNodeMatrixTrans->getBound().center();
			//	DrawFunc::moveNodeToOrigin(pNodeMatrixTrans);
			//	osg::Matrix originMatrix = pNodeMatrixTrans->getMatrix();
			//	pNodeMatrixTrans->setMatrix(originMatrix  *matrixTmp* osg::Matrix::translate(center));

			//	//matrixResult = osg::Matrix::translate(pNodeMatrixTrans->getMatrix().getTrans());
			//	//matrixResult *= osg::Matrix::scale(pNodeMatrixTrans->getMatrix().getScale());
			//	matrixResultComplate *= pNodeMatrixTrans->getMatrix();
			//}

			if (nodeptr->getNumParents() > 0)
			{
				DrawFunc::getRecursionMatrix(nodeptr->getParent(0), matrixResult);
			}
			this->setCoordianteGroupVisiable(true, matrixResult, pNodeMatrixTrans->asNode(), SceneData::E_COORDIANT_TYPE_ALL);
			this->showBoundingBox(pNodeMatrixTrans->asNode());

			this->updateNodeInfo(node, mode, matrixResultComplate);
		}

		if (pNodeInstance && pNodeInstance->getSwitchNode() == node)
		{
			pNodeInstance->dealNodeTrans(node, matrixTmp, mode);
		}
	}
}

void ModelSceneData::updateOpreateNodeInfo(osg::ref_ptr<osg::Node> node, int mode, const osg::Matrix &matrixResultComplate)
{
	osg::Vec3f trans = matrixResultComplate.getTrans();
	osg::Quat quat = matrixResultComplate.getRotate();
	glm::quat quattmp;
	quattmp.w = quat.w();
	quattmp.x = quat.x();
	quattmp.y = quat.y();
	quattmp.z = quat.z();
	glm::vec3 euler = DrawFunc::geteulerAngles(quattmp);
	osg::Vec3f rotate = osg::Vec3f(euler.x, euler.y, euler.z);

	osg::Vec3f scale = matrixResultComplate.getScale();
	int level;
	node->getUserValue(DISPLAY_MODEL_NAME, level);

	uint64_t instanceid = DrawFunc::getInstanceId(node);
	uint64_t id = DrawFunc::getModelId(node);

	if (m_pQtModelWidget)
	{
		m_pQtModelWidget->updateOpreateNodeInfo(instanceid, id, level, mode, trans, rotate, scale);
	}
}

void ModelSceneData::setModelInstanceSelect(int datatypeval, uint64_t instanceid, uint64_t id, bool bSelect)
{
	if (instanceid == 0 && id == 0)
	{
		m_pOSGHandler->m_pUserPickEventHandler->setCurrentSelectNode(nullptr);
	}
	switch (datatypeval)
	{
	case 0:
	{
		auto _itor = std::find_if(m_agentsdata.begin(),
			m_agentsdata.end(), [&](const std::unordered_map<uint64_t, NodeInstance*>::value_type &vt) {
			return instanceid == vt.first;
		});
		if (_itor != m_agentsdata.end())
		{
			m_pOSGHandler->m_pUserPickEventHandler->setCurrentSelectNode(_itor->second->getChild(0));
		}		
	}
	break;
	case 1:
	{
		auto _itor = std::find_if(m_agentsdata.begin(),
			m_agentsdata.end(), [&](const std::unordered_map<uint64_t, NodeInstance*>::value_type &vt) {
			return instanceid == vt.first;
		});
		if (_itor != m_agentsdata.end())
		{
			std::unordered_map<uint64_t, subNodeInfo> nodeSwitch = _itor->second->getNodeSwitch();
			osg::ref_ptr<osg::Node> selectNode = nodeSwitch.at(id).switchNode;
			if (selectNode)
			{
				m_pOSGHandler->m_pUserPickEventHandler->setCurrentSelectNode(selectNode);
			}
		}
	}
	break;
	}
}

void ModelSceneData::setModelInstanceSwitch(uint64_t id, bool bSelect)
{

}


bool ModelSceneData::getModelProfileData(uint64_t instanceid, QJsonObject & jsondata)
{
	bool bExist = false;
	auto _itor = std::find_if(m_agentsdata.begin(),
		m_agentsdata.end(), [&](const std::unordered_map<uint64_t, NodeInstance*>::value_type &vt) {
		return instanceid == vt.first;
	});
	if (_itor != m_agentsdata.end())
	{
		NodeInstance* pNodeInstance = _itor->second;

		osg::ref_ptr<osg::Vec3Array> vertices = pNodeInstance->getHexCenterVertices();

        int res = pNodeInstance->getHexCenterVerticesRes();

		QJsonArray cartearray;
		for (int i = 0; i < vertices->size(); i++)
		{
			auto pt = vertices->at(i);
			QJsonArray ptarray;
			//0 x --> lng  1 y-->lat
			ptarray.push_back(pt.x());
			ptarray.push_back(pt.y());
			cartearray.push_back(ptarray);
		}
		jsondata.insert("abstProfileKeyword", QString::number(instanceid));
		jsondata.insert("abstProfileFrame", 0);
		jsondata.insert("abstHeights", QJsonArray());
        jsondata.insert("abstHeightResolution", res);
        jsondata.insert("abstProfileResolution", res);
		jsondata.insert("abstProfileLonLat", QJsonArray());
		jsondata.insert("abstProfileCarteXY", cartearray);
		
		bExist = true;
	}

	return bExist;
}

void ModelSceneData::setEditWidget(QtModelWidgetBase* pQtModelWidget)
{
	m_pQtModelWidget = pQtModelWidget;
}

void ModelSceneData::setFieldSelect(uint64_t fieldid, bool bSelect)
{
	auto fielditor = std::find_if(m_fielddata.begin(),
		m_fielddata.end(),
		[&](const std::unordered_map<uint64_t, FieldNode*>::value_type &vt) {
		return (vt.first == fieldid && vt.second->getNodeType() == FieldNode::E_FIELDNODE_TYPE_FIELD);
	});
	if (fielditor != m_fielddata.end())
	{
		FieldNode* pParentNodefield = fielditor->second;
		if (pParentNodefield)
		{
			osg::ref_ptr<osg::Switch> axis = pParentNodefield->getAxisSwitchNode(E_MODEL_TYPE_FIELD_ANCHOR);
			m_pOSGHandler->m_pUserPickEventHandler->setCurrentSectorNode(E_MODEL_TYPE_FIELD_ANCHOR, axis, false);
		}
	}
}

void ModelSceneData::setSensingSelect(uint64_t sensingid, bool bSelect)
{
	auto fielditor = std::find_if(m_fielddata.begin(),
		m_fielddata.end(),
		[&](const std::unordered_map<uint64_t, FieldNode*>::value_type &vt) {
		return (vt.first == sensingid && vt.second->getNodeType() == FieldNode::E_FIELDNODE_TYPE_SENSING);
	});
	if (fielditor != m_fielddata.end())
	{
		FieldNode* pParentNodefield = fielditor->second;
		if (pParentNodefield)
		{
			osg::ref_ptr<osg::Switch> axis = pParentNodefield->getAxisSwitchNode(E_MODEL_TYPE_FIELD_ANCHOR);
			m_pOSGHandler->m_pUserPickEventHandler->setCurrentSectorNode(E_MODEL_TYPE_FIELD_ANCHOR, axis, false);
		}
	}
}

void ModelSceneData::updateField(uint64_t fieldid, osg::Vec3 trans)
{
	auto fielditor = std::find_if(m_fielddata.begin(),
		m_fielddata.end(),
		[&](const std::unordered_map<uint64_t, FieldNode*>::value_type &vt) {
		return (vt.first == fieldid && vt.second->getNodeType() == FieldNode::E_FIELDNODE_TYPE_FIELD);
	});
	if (fielditor != m_fielddata.end())
	{
		FieldNode* pParentNodefield = fielditor->second;
		if (pParentNodefield)
		{
			pParentNodefield->updateTrans(trans);
		}
	}
}

void ModelSceneData::updateSensing(uint64_t sensingid, float yawAngle, float yawFlareAngle, float pitchAngle, float pitchFlareAngle)
{
	auto fielditor = std::find_if(m_fielddata.begin(),
		m_fielddata.end(),
		[&](const std::unordered_map<uint64_t, FieldNode*>::value_type &vt) {
		return (vt.first == sensingid && vt.second->getNodeType() == FieldNode::E_FIELDNODE_TYPE_SENSING);
	});
	if (fielditor != m_fielddata.end())
	{
		FieldNode* pParentNodefield = fielditor->second;
		if (pParentNodefield)
		{
			pParentNodefield->updateField(yawAngle, yawFlareAngle, pitchAngle, pitchFlareAngle);
		}
	}
}

void ModelSceneData::updateSensingRadius(uint64_t sensingid, float radius)
{
	auto fielditor = std::find_if(m_fielddata.begin(),
		m_fielddata.end(),
		[&](const std::unordered_map<uint64_t, FieldNode*>::value_type &vt) {
		return (vt.first == sensingid && vt.second->getNodeType() == FieldNode::E_FIELDNODE_TYPE_SENSING);
	});
	if (fielditor != m_fielddata.end())
	{
		FieldNode* pParentNodefield = fielditor->second;
		if (pParentNodefield)
		{
			pParentNodefield->updateRadius(radius);
		}
	}
}

void ModelSceneData::addPoi(uint64_t poiid, const QString& poiname, float x /*= 0*/, float y /*= 45*/, float z /*= 0*/)
{
	if (m_agentsdata.empty())
	{
		m_pois.insert(std::make_pair(poiid, std::make_tuple(poiname, x, y, z)));
	}
	else
	{
		for (auto _agentsdata_itor = m_agentsdata.begin(); _agentsdata_itor != m_agentsdata.end(); _agentsdata_itor++)
		{
			NodeInstance* pNodeInstance = _agentsdata_itor->second;
			pNodeInstance->addPoi(poiid, poiname, x, y, z);
		}
	}
}

void ModelSceneData::updatePoi(uint64_t poiid, float x /*= 0*/, float y /*= 45*/, float z /*= 0*/)
{
	for (auto _agentsdata_itor = m_agentsdata.begin(); _agentsdata_itor != m_agentsdata.end(); _agentsdata_itor++)
	{
		NodeInstance* pNodeInstance = _agentsdata_itor->second;
		pNodeInstance->updatePoi(poiid, x, y, z);
	}
}

void ModelSceneData::clearPoi(uint64_t poiid)
{
	for (auto _agentsdata_itor = m_agentsdata.begin(); _agentsdata_itor != m_agentsdata.end(); _agentsdata_itor++)
	{
		NodeInstance* pNodeInstance = _agentsdata_itor->second;
		pNodeInstance->clearPoi(poiid);
	}
}

void ModelSceneData::clearModel()
{
	setCoordianteGroupVisiable(false, osg::Matrix::identity(), nullptr);
	m_fielddata.clear();
	m_axisdata.clear();
	m_agentsdata.clear();
	getFieldGroup()->removeChildren(0, this->getFieldGroup()->getNumChildren());

	getTransRoot()->removeChildren(NODEINSTANCE_START_INDEX, this->getTransRoot()->getNumChildren() - NODEINSTANCE_START_INDEX);
}

void ModelSceneData::clearField(uint64_t id)
{
	std::vector<uint64_t> _subsensingid;
	setCoordianteGroupVisiable(false, osg::Matrix::identity(), nullptr);
	auto itor = std::find_if(m_fielddata.begin(), m_fielddata.end(), [&](const std::unordered_map<uint64_t, FieldNode*>::value_type &vt) {
		return (vt.first == id && vt.second->getNodeType() == FieldNode::E_FIELDNODE_TYPE_FIELD);
	});
	if (itor != m_fielddata.end())
	{
		FieldNode* pNodefield = itor->second;
		if (pNodefield)
		{
			auto subgroup = pNodefield->getSubSensingNodeGroup();

			//获取field 下面挂载的sensing 的id
			for (int i = 0; i < subgroup->getNumChildren(); i++)
			{
				auto subSensing = subgroup->getChild(i);
				FieldNode* psubNodefield = dynamic_cast<FieldNode*>(subSensing);
				if (psubNodefield)
				{
					clearAxisData(pNodefield);
					_subsensingid.push_back(psubNodefield->getInstanceid());
				}
			}

			clearAxisData(pNodefield);

			//清理指定的field
			getFieldGroup()->removeChild(pNodefield);
			//清理指定的field
			m_fielddata.erase(itor);
		}
	}
	//依据sensing 的id清理
	for (int i = 0; i < _subsensingid.size(); i++)
	{
		uint64_t subsensingid = _subsensingid.at(i);
		auto subsensingitor = std::find_if(m_fielddata.begin(), m_fielddata.end(), [&](const std::unordered_map<uint64_t, FieldNode*>::value_type &vt) {
			return (vt.first == subsensingid && vt.second->getNodeType() == FieldNode::E_FIELDNODE_TYPE_SENSING);
		});
		if (subsensingitor != m_fielddata.end())
		{
			m_fielddata.erase(subsensingitor);
		}
	}
}

void ModelSceneData::clearSensing(uint64_t fieldid, uint64_t sensingid)
{
	setCoordianteGroupVisiable(false, osg::Matrix::identity(), nullptr);

	auto itor = std::find_if(m_fielddata.begin(), m_fielddata.end(), [&](const std::unordered_map<uint64_t, FieldNode*>::value_type &vt) {
		return (vt.first == sensingid &&
			vt.second->getNodeType() == FieldNode::E_FIELDNODE_TYPE_SENSING &&
			vt.second->getParentFieldNode()->getInstanceid() == fieldid);
	});
	if (itor != m_fielddata.end())
	{
		FieldNode* psubNodefield = itor->second;
		if (psubNodefield)
		{
			auto parentgroup = psubNodefield->getParentFieldNode();

			if (parentgroup)
			{
				parentgroup->removeSubSensingNode(psubNodefield);
				psubNodefield->setParentFieldNode(nullptr);
			}
			clearAxisData(psubNodefield);
			//清理指定的field
			m_fielddata.erase(itor);
		}
	}
}

void ModelSceneData::addField(uint64_t id, float yawAngle, float yawFlareAngle, float pitchAngle, float pitchFlareAngle)
{
	FieldNode* pNodefield = new FieldNode(id, FieldNode::E_FIELDNODE_TYPE_FIELD, this, yawAngle, yawFlareAngle, pitchAngle, pitchFlareAngle);
	uint64_t instanceid = pNodefield->getInstanceid();
	m_fielddata.insert(std::make_pair(instanceid, pNodefield));
	getFieldGroup()->addChild(pNodefield);

	std::unordered_map<uint64_t, std::tuple<E_MODEL_TYPE, NodeInstance*>>& fieldaxis = pNodefield->getFieldAxis();
	auto itor = fieldaxis.begin();
	while (itor != fieldaxis.end())
	{
		m_axisdata.insert(std::make_pair(itor->first, std::make_tuple(std::get<0>(itor->second), std::get<1>(itor->second), pNodefield->asNode())));
		itor++;
	}
}

void ModelSceneData::addSensing(uint64_t fieldid, uint64_t sensingid, float yawAngle, float yawFlareAngle, float pitchAngle, float pitchFlareAngle)
{
	FieldNode* pSensingNode = new FieldNode(sensingid, FieldNode::E_FIELDNODE_TYPE_SENSING, this, yawAngle, yawFlareAngle, pitchAngle, pitchFlareAngle);
	uint64_t instanceid = pSensingNode->getInstanceid();
	m_fielddata.insert(std::make_pair(instanceid, pSensingNode));


	auto fielditor = std::find_if(m_fielddata.begin(),
		m_fielddata.end(),
		[&](const std::unordered_map<uint64_t, FieldNode*>::value_type &vt) {
		return (vt.first == fieldid && vt.second->getNodeType() == FieldNode::E_FIELDNODE_TYPE_FIELD);
	});
	if (fielditor != m_fielddata.end())
	{
		FieldNode* pParentNodefield = fielditor->second;
		if (pParentNodefield)
		{
			pParentNodefield->appendSubSensingNode(pSensingNode);
			pSensingNode->setParentFieldNode(pParentNodefield);
		}
	}

	std::unordered_map<uint64_t, std::tuple<E_MODEL_TYPE, NodeInstance*>>& fieldaxis = pSensingNode->getFieldAxis();
	auto itor = fieldaxis.begin();
	while (itor != fieldaxis.end())
	{
		m_axisdata.insert(std::make_pair(itor->first, std::make_tuple(std::get<0>(itor->second), std::get<1>(itor->second), pSensingNode->asNode())));
		itor++;
	}
}

void ModelSceneData::adjustFieldAxis(uint64_t instanceId, E_MODEL_TYPE modetype, E_MODEL_TYPE transmodetype, float ix, float iy)
{
	auto itor = std::find_if(m_axisdata.begin(),
		m_axisdata.end(),
		[&](const std::unordered_map<uint64_t, std::tuple<E_MODEL_TYPE, NodeInstance*, osg::ref_ptr<osg::Node>>>::value_type &vt) {
		return (vt.first == instanceId && std::get<0>(vt.second) == modetype);
	});
	if (itor != m_axisdata.end())
	{

		FieldNode* pFieldNode = dynamic_cast<FieldNode*>(std::get<2>(itor->second).get());
		if (pFieldNode)
		{
			pFieldNode->adjustFieldAxis(modetype, transmodetype, ix, iy);

			FieldNode::E_FIELDNODE_TYPE fieldnodetype = pFieldNode->getNodeType();
			switch (fieldnodetype)
			{
			case FieldNode::E_FIELDNODE_TYPE_FIELD:
			{
				uint64_t fieldid = pFieldNode->getInstanceid();
				if (m_pQtModelWidget)
				{
					osg::Matrix transmatrix = pFieldNode->getTransformMatrix();

					osg::Vec3f trans = transmatrix.getTrans();
					//osg::Quat quat = transmatrix.getRotate();
					//glm::quat quattmp;
					//quattmp.w = quat.w();
					//quattmp.x = quat.x();
					//quattmp.y = quat.y();
					//quattmp.z = quat.z();
					//glm::vec3 euler = DrawFunc::geteulerAngles(quattmp);
					//osg::Vec3f rotate = osg::Vec3f(euler.x, euler.y, euler.z);

					//osg::Vec3f scale = matrixResultComplate.getScale();
					m_pQtModelWidget->updateFieldInfo(fieldid, trans);
				}
			}break;
			case FieldNode::E_FIELDNODE_TYPE_SENSING:
			{
				uint64_t fieldid = pFieldNode->getParentFieldNode()->getInstanceid();
				uint64_t sengsingid = pFieldNode->getInstanceid();
				float yawAngle;
				float yawFlareAngle;
				float pitchAngle;
				float pitchFlareAngle;
				pFieldNode->getFieldAngle(yawAngle, yawFlareAngle, pitchAngle, pitchFlareAngle);
				if (m_pQtModelWidget)
				{
					m_pQtModelWidget->updateSensingInfo(fieldid, sengsingid, yawAngle, yawFlareAngle, pitchAngle, pitchFlareAngle);
				}
			}break;
			}

		}
	}

}

void ModelSceneData::updateFieldAxis(uint64_t instanceId, E_MODEL_TYPE modetype)
{
	auto itor = std::find_if(m_axisdata.begin(),
		m_axisdata.end(),
		[&](const std::unordered_map<uint64_t, std::tuple<E_MODEL_TYPE, NodeInstance*, osg::ref_ptr<osg::Node>>>::value_type &vt) {
		return (vt.first == instanceId && std::get<0>(vt.second) == modetype);
	});
	if (itor != m_axisdata.end())
	{
		FieldNode* pFieldNode = dynamic_cast<FieldNode*>(std::get<2>(itor->second).get());
		if (pFieldNode)
		{
			pFieldNode->adjusField();
		}
	}
}

void ModelSceneData::updateNodeProjection(osg::ref_ptr<osg::Node> node, int mode)
{
	uint64_t nodeinstanceid = DrawFunc::getModelId(node);

	auto agentdata_itor = std::find_if(m_agentsdata.begin(),
		m_agentsdata.end(), [&](const std::unordered_map<uint64_t, NodeInstance*>::value_type &vt)
	{
		return vt.first == nodeinstanceid;
	});

	if (agentdata_itor != m_agentsdata.end())
	{
		NodeInstance* pNodeInstance = agentdata_itor->second;

		if (pNodeInstance && pNodeInstance->getSwitchNode() == node)
		{
			pNodeInstance->refreshProjection();
		}
	}
}

bool ModelSceneData::isDraggerActive()
{
	return isRotateDraggerActive() | isTranslateDraggerActive();
}

bool ModelSceneData::isRotateDraggerActive()
{
	return m_dragger->getDraggerActive();
}

bool ModelSceneData::isTranslateDraggerActive()
{
	//	m_Move3d->setUpdateCallback
	return m_Move3d->getDraggerActive();
}

void ModelSceneData::addNode(osg::ref_ptr<osg::Node>child)
{
	SceneData::addNode(child);
    if(m_scenedata_type == E_SCENEDATA_TYPE_MODEL)
    {
//        osg::ref_ptr<osg::Vec4Array> color = new osg::Vec4Array();
//        color->push_back(osg::Vec4(0, 1, 1, 1));

//        osg::ref_ptr<osg::Vec3Array> normals = new osg::Vec3Array();
//        normals->push_back(osg::Vec3(0.0f, 1.0f, 0.0f));
        osg::ref_ptr<NodeInstance> pNodeInstance = dynamic_cast<NodeInstance*>(child->asNode());
        if (pNodeInstance)
        {
            pNodeInstance->buildProjection();
        }
    }
}

void ModelSceneData::updateCamera()
{
	//refreshProject();
	//return;
	//osg::Group * pProjectGroup = getProjectRoot();
	//if (pProjectGroup)
	//{
	//	pProjectGroup->removeChildren(0, pProjectGroup->getNumChildren());

	//	osg::Matrix MVP = this->m_pOSGHandler->m_pCamera->getViewMatrix() * this->m_pOSGHandler->m_pCamera->getProjectionMatrix();
	//	unsigned int childNum = pProjectGroup->getNumChildren();
	//	for (unsigned int i = 0; i < childNum; i++)
	//	{
	//		osg::ref_ptr<osg::Switch> pNodeInstance = dynamic_cast<osg::Switch*>(pProjectGroup->getChild(i));
	//		if (pNodeInstance)
	//		{

	//			osg::ref_ptr<osg::MatrixTransform> axisTransform = pNodeInstance->getChild(0)->asTransform()->asMatrixTransform();
	//			if (axisTransform)
	//			{
	//				osg::ref_ptr<osg::Geode> geode = axisTransform->getChild(0)->asGeode();
	//				if (geode)
	//				{
	//					osg::ref_ptr<osg::StateSet> stateSet = geode->getOrCreateStateSet();
	//					osg::ref_ptr<osg::Uniform> transformUniform = stateSet->getUniform("transform");// -new osg::Uniform("transform", matrix_trans);
	//					transformUniform->set(MVP);
	//				}
	//			}
	//		}
	//	}
	//}
}

QJsonObject ModelSceneData::getModelInfos()
{
	QJsonObject jsonobj;
	jsonobj.insert("datatype", 0);
	QJsonArray modelarray;

	auto agentdata_itor = m_agentsdata.begin();
	while (agentdata_itor != m_agentsdata.end())
	{
		QJsonObject modeljsonobj;
		modeljsonobj.insert("nodeid", QString::number(agentdata_itor->first));
		modeljsonobj.insert("instanceid", QString::number(agentdata_itor->first));
		modeljsonobj.insert("nodename", agentdata_itor->second->getModelName());
		osg::Vec3f trans = agentdata_itor->second->getTranslate();
		modeljsonobj.insert("translat_x", trans.x());
		modeljsonobj.insert("translat_y", trans.y());
		modeljsonobj.insert("translat_z", trans.z());

		osg::Vec3f rotate = agentdata_itor->second->getRotate();
		modeljsonobj.insert("roll", rotate.x());
		modeljsonobj.insert("pitch", rotate.y());
		modeljsonobj.insert("yaw", rotate.z());

		osg::Vec3f scale = agentdata_itor->second->getScale();
		modeljsonobj.insert("scale", scale.x());
		agentdata_itor++;
		modelarray.append(modeljsonobj);
	}
	jsonobj.insert("datacontext", modelarray);
	return jsonobj;
}


void dealSwitchNode(uint64_t instanceid, osg::Node* node, std::unordered_map<uint64_t, subNodeInfo>& nodeswitch, QJsonArray &modelarray)
{
	osg::ref_ptr<osg::Group> nodeGroup = node->asGroup();
	if (nodeGroup)
	{
		unsigned int childNum = nodeGroup->getNumChildren();
		std::string strname = DrawFunc::getNodeName(nodeGroup);
		for (unsigned int i = 0; i < childNum; i++)
		{
			osg::ref_ptr<osg::Node> pChildNode = nodeGroup->getChild(i);
			osg::ref_ptr<osg::Switch> pChildSwitch = dynamic_cast<osg::Switch*>(nodeGroup->getChild(i));
			if (pChildSwitch)
			{
				uint64_t switchName = DrawFunc::getModelId(pChildSwitch);

				auto nodeSwitch_itor = std::find_if(nodeswitch.begin(),
					nodeswitch.end(), [&](const std::unordered_map<uint64_t, subNodeInfo>::value_type & vt) {
					return vt.first == switchName;
				});
				if (nodeSwitch_itor != nodeswitch.end())
				{
					QJsonObject modeljsonobj;
					modeljsonobj.insert("nodeid", QString::number(switchName));
					modeljsonobj.insert("instanceid", QString::number(instanceid));
					modeljsonobj.insert("nodename", DrawFunc::getfromStdStringName(DrawFunc::getNodeName(pChildSwitch)));

					int modelTypeVal;
					pChildSwitch->getUserValue(DISPLAY_MODEL_TYPE, modelTypeVal);
					E_MODEL_TYPE modelType = (E_MODEL_TYPE)modelTypeVal;
					if (modelType == E_MODEL_TYPE_DISPLAY_MODEL &&
						pChildSwitch->asGroup()->getChild(0) &&
						pChildSwitch->asGroup()->getChild(0)->asTransform() &&
						pChildSwitch->asGroup()->getChild(0)->asTransform()->asMatrixTransform())
					{
						//第一层MatrixTransform 是 gaeadiplay 用户编辑的
						osg::ref_ptr<osg::MatrixTransform> pNodeMatrixTrans = pChildSwitch->asGroup()->getChild(0)->asTransform()->asMatrixTransform();

						osg::ref_ptr<osg::Node> nodeptr = dynamic_cast<osg::Node*>(pNodeMatrixTrans->asNode());
						osg::Matrix matrixResult;
						osg::Matrix matrixResultComplate;
						//matrixResult *= osg::Matrix::scale(pNodeMatrixTrans->getMatrix().getScale());
						//第二层MatrixTransform 是 fbx 文件 自带的
						if (pChildSwitch->asGroup()->getParent(0) &&
							pChildSwitch->asGroup()->getParent(0)->asTransform() &&
							pChildSwitch->asGroup()->getParent(0)->asTransform()->asMatrixTransform())
						{
							osg::ref_ptr<osg::MatrixTransform> pNodeMatrixTransParent = pChildSwitch->asGroup()->getParent(0)->asTransform()->asMatrixTransform();
							matrixResultComplate *= pNodeMatrixTransParent->getMatrix();
						}
						else
						{
							matrixResultComplate *= pNodeMatrixTrans->getMatrix();
						}

						osg::Vec3f trans = matrixResultComplate.getTrans();
						osg::Quat quat = matrixResultComplate.getRotate();
						glm::quat quattmp;
						quattmp.w = quat.w();
						quattmp.x = quat.x();
						quattmp.y = quat.y();
						quattmp.z = quat.z();
						glm::vec3 euler = DrawFunc::geteulerAngles(quattmp);
						osg::Vec3f rotate = osg::Vec3f(euler.x, euler.y, euler.z);

						osg::Vec3f scale = matrixResultComplate.getScale();

						modeljsonobj.insert("translat_x", trans.x());
						modeljsonobj.insert("translat_y", trans.y());
						modeljsonobj.insert("translat_z", trans.z());

						modeljsonobj.insert("roll", rotate.x());
						modeljsonobj.insert("pitch", rotate.y());
						modeljsonobj.insert("yaw", rotate.z());

						modeljsonobj.insert("scale", scale.x());
						modelarray.append(modeljsonobj);
					}
				}
			}
			dealSwitchNode(instanceid, pChildNode.get(), nodeswitch, modelarray);
		}
	}
}

QJsonObject ModelSceneData::getModelNodeInfos(uint64_t id)
{
	QJsonObject jsonobj;
	jsonobj.insert("datatype", 1);
	QJsonArray modelarray;

	auto agentdata_itor = std::find_if(m_agentsdata.begin(),
		m_agentsdata.end(), [&](const std::unordered_map<uint64_t, NodeInstance*>::value_type &vt)
	{
		return vt.first == id;
	});

	if (agentdata_itor != m_agentsdata.end())
	{
		NodeInstance* pNodeInstance = agentdata_itor->second;

		std::unordered_map<uint64_t, subNodeInfo> nodeSwitch = pNodeInstance->getNodeSwitch();
		osg::ref_ptr<osg::Node> instancenode = pNodeInstance->getNode();
		if (instancenode)
		{
			dealSwitchNode(agentdata_itor->first, instancenode, nodeSwitch, modelarray);
		}
	}
    jsonobj.insert("datacontext", modelarray);
    return jsonobj;
}

void ModelSceneData::HideGroundScene(bool bHide)
{
    if(m_groundScene)
    {
        m_groundScene->setValue(0,bHide);
    }
}

osg::ref_ptr<osg::Switch> ModelSceneData::showText(const std::string &name, const std::string &text, const osg::Vec4 &color, float fSize, const osg::Vec3 &position, bool bOutLine, osg::Vec4 outLineColor, float outLineSize, bool bRenderBin , bool bScale, bool bTransparent /*= false*/)
{
    osg::ref_ptr<osg::Switch> pTextSwitch = DrawFunc::creatText(E_MODEL_TYPE_TEXT_MODEL, name, text, color, fSize, position, bOutLine, outLineColor,outLineSize, bRenderBin,bScale, bTransparent);
    return pTextSwitch;
}

//void ModelSceneData::setCameraFocus(const tagCameraViewInfo& cameraView)
//{

//    //#ifdef REFOCUS_BY_MANIPULATOR_TRANSFORMATION
//    osg::ref_ptr<osgGA::TrackballManipulator> manipulator = dynamic_cast<osgGA::TrackballManipulator*>(m_pOSGHandler->m_pViewer->getCameraManipulator());

//    if (manipulator)
//    {
//        manipulator->setTransformation(cameraView.m_cameraEye, cameraView.m_cameraCenter, cameraView.m_cameraUp);
//    }
//    //#else
//    m_pOSGHandler->m_pViewer->getCameraManipulator()->setHomePosition(cameraView.m_cameraEye, cameraView.m_cameraCenter, cameraView.m_cameraUp);
//    m_pOSGHandler->m_pViewer->home();
//    //#endif
//}


QtModelWidgetBase::QtModelWidgetBase(QWidget *parent)
    :QWidget(parent)
{

}

QtModelWidgetBase::~QtModelWidgetBase()
{

}
