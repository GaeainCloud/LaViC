#pragma execution_character_set("utf-8")
#include "NodeInstance.h"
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

#include <osgUtil/IntersectionVisitor>
#include <osgUtil/LineSegmentIntersector>
#include <osg/LineSegment>

#include <QQueue>

#include <osg/ComputeBoundsVisitor>
#include <osgGA/TrackballManipulator>

#include <QtCore/QDebug>
#include <QtCore/QMutexLocker>
#include <QtCore/QString>
#include <QtCore/QDir>
#include "NodeStateCallBack.h"
#include "CommFunc.h"
#include "SceneData.h"
#include "../components/function.h"


NodeInstance::NodeInstance(SceneData* pSensceData, const std::string& pFile, osg::StateSet* rootStateSet)
	:m_node(nullptr),
	m_pSensceData(pSensceData)
{
	m_projection_vertices = new osg::Vec3Array();

	m_instanceId = FunctionAssistant::generate_random_positive_uint64();
	//this->setStateSet(rootStateSet);

	std::string nodeFileName = pFile.substr(pFile.find_last_of("/") + 1, pFile.size() - pFile.find_last_of("/") - 1);
	this->setName(nodeFileName);
	this->addChild(createModel(pFile));

	addProjectionRoot();

	changeCoordate();

	uniformSize();
}


NodeInstance::NodeInstance(SceneData *pSensceData, osg::ref_ptr<osg::Node> pNode, osg::StateSet* rootStateSet)
	:m_node(nullptr),
	m_pSensceData(pSensceData)
{
	m_projection_vertices = new osg::Vec3Array();

	m_instanceId = FunctionAssistant::generate_random_positive_uint64();

	this->setStateSet(rootStateSet);

	QString switchName = DrawFunc::getfromStdStringName(DrawFunc::getNodeName(pNode));

	this->setName(switchName.toStdString());

	m_node = pNode;
	pNode->setUpdateCallback(new NodeStateCallBack(this));

	//osg::ref_ptr<osg::Switch> switchNode = addNodeSwitch(pNode, modelName, true);

	pNode->setUserValue(DISPLAY_INSTANCE_ID, QString::number(m_instanceId).toStdString());
	this->addChild(pNode);

	addProjectionRoot();

	appendNodeCtrl(pNode);
}

NodeInstance::~NodeInstance()
{
	//    qDebug()<<"delete"<<QString::fromStdString(this->getName());
	//    if(m_node)
	//        releaseNode(m_node);
}

//
osg::ref_ptr<osg::Texture2D> NodeInstance::createTexture2DState(const osg::ref_ptr<osg::Image> &image)
{
	osg::ref_ptr<osg::Texture2D> texture = new osg::Texture2D();
	texture->setDataVariance(osg::Object::DYNAMIC);
	texture->setImage(image.get());
	texture->setFilter(osg::Texture::MIN_FILTER, osg::Texture::LINEAR_MIPMAP_LINEAR);
	texture->setFilter(osg::Texture::MAG_FILTER, osg::Texture::LINEAR);
	texture->setWrap(osg::Texture::WRAP_S, osg::Texture::REPEAT);
	texture->setWrap(osg::Texture::WRAP_T, osg::Texture::REPEAT);

	return texture;
}



osg::ref_ptr<osg::Image> NodeInstance::getImage(const std::string& filepath)
{
	// 	int width, height, nrComponents;
	// 	unsigned char *data = stbi_load(filepath.c_str(), &width, &height, &nrComponents, 0);
	//
	// 	GLenum format;
	// 	if (nrComponents == 1)
	// 		format = GL_RED;
	// 	else if (nrComponents == 3)
	// 		format = GL_RGB;
	// 	else if (nrComponents == 4)
	// 		format = GL_RGBA;
	// 	osg::ref_ptr<osg::Image> image = new osg::Image();
	// 	image->setImage(width, height, 1, 4, format, GL_UNSIGNED_BYTE,data,osg::Image::USE_NEW_DELETE,1);
	// 	if (!image.valid())
	// 	{
	// 		osg::notify(osg::FATAL) << "Unable to load data file Exiting." << std::endl;
	// 		return nullptr;
	// 	}
	//	stbi_image_free(data);

	osg::ref_ptr<osg::Image> image = osgDB::readImageFile(filepath);
	if (!image.valid())
	{
		osg::notify(osg::FATAL) << "Unable to load data file Exiting." << std::endl;
		return nullptr;
	}
	return image;
}

osg::ref_ptr<osg::Program> NodeInstance::createProgramShader()
{
	osg::ref_ptr<osg::Program> program = new osg::Program;
	osg::ref_ptr<osg::Shader> vertShader = osgDB::readRefShaderFile("./vs/model_loading.vs");
	//	osg::ref_ptr<osg::Shader> vertShader = new osg::Shader(osg::Shader::VERTEX, vertSource); //

	osg::ref_ptr<osg::Shader> fragShader = osgDB::readRefShaderFile("./vs/model_loading.fs");//
	//	osg::ref_ptr<osg::Shader> fragShader = new osg::Shader(osg::Shader::FRAGMENT, fragSource);//

	program->addShader(vertShader.get());

	program->addShader(fragShader.get());

	return program;
}

osg::ref_ptr<osg::Node> NodeInstance::createModel(const std::string& pFile)
{
	osg::ref_ptr<osg::Node> node = osgDB::readNodeFile(pFile);
	//    osg::ref_ptr<osg::Node> node = osgDB::readRefNodeFile(pFile);
	if (!node)
	{
		return nullptr;
	}
	m_node = node;

	QString modelName = DrawFunc::getfromStdStringName(DrawFunc::getNodeName(this));
	osg::ref_ptr<osg::Switch> switchNode = DrawFunc::addNodeSwitch(node, modelName, true);
	//DrawFunc::addLight(switchNode, osg::Vec4(1.0, 1.0, 1.0, 0.2), osg::Vec4(1.0, 1.0, 1.0, 0.2),true);
	switchNode->setUserValue(DISPLAY_INSTANCE_ID, QString::number(m_instanceId).toStdString());
	switchNode->setUserValue(DISPLAY_MODEL_NAME, DISPLAY_MODEL_LEVEL_ROOT);
	node->setUpdateCallback(new NodeStateCallBack(this));

	//	appendNodeCtrl(getModelId(switchNode));

	dealNode(node, modelName);
	return switchNode;
}





void NodeInstance::dealNode(osg::ref_ptr<osg::Node> node, const QString& modelName)
{
	osg::ref_ptr<osg::Geode> nodeGeode = node->asGeode();
	if (nodeGeode)
	{
		std::string childName = DrawFunc::getNodeName(node);
		osg::ref_ptr<osg::Group> pParentTransGroup = dynamic_cast<osg::Group*>(nodeGeode->getParent(0));
		if (pParentTransGroup)
		{
			if (pParentTransGroup->asTransform() && pParentTransGroup->asTransform()->asMatrixTransform())
			{
				osg::ref_ptr<osg::MatrixTransform> pParentTrans = dynamic_cast<osg::MatrixTransform*>(pParentTransGroup->asTransform()->asMatrixTransform());

				//osg::Matrix worldMatrix = pParentTrans->getMatrix();// osg::Matrix::identity();
				//worldMatrix *= osg::Matrix::rotate(osg::DegreesToRadians(90.0), osg::Vec3(1, 0, 0));
				//pParentTrans->setMatrix(worldMatrix);
			}
			osg::ref_ptr<osg::Switch> switchNode = DrawFunc::addNodeSwitch(node, modelName, true);

			DrawFunc::enableNodeMaterial(switchNode->getChild(0), true, osg::Vec4(1.0, 1.0, 1.0, 0.2));
			switchNode->setUserValue(DISPLAY_MODEL_NAME, DISPLAY_MODEL_LEVEL_SUB);
			switchNode->setUserValue(DISPLAY_INSTANCE_ID, QString::number(m_instanceId).toStdString());
			osg::ref_ptr<osg::Node> Nodeswitch = dynamic_cast<osg::Node*>(switchNode->asNode());
			pParentTransGroup->replaceChild(node, switchNode);
			appendNodeCtrl(switchNode);
		}
	}

	osg::ref_ptr<osg::Group> nodeGroup = node->asGroup();
	if (nodeGroup)
	{
		std::string strname = DrawFunc::getNodeName(node);
		unsigned int childNum = nodeGroup->getNumChildren();
		for (unsigned int i = 0; i < childNum; i++)
		{
			osg::ref_ptr<osg::Node> pChildNode = nodeGroup->getChild(i);
			dealNode(pChildNode, modelName);
		}
	}
}

void NodeInstance::releaseNode(osg::ref_ptr<osg::Node> &node)
{
	osg::ref_ptr<osg::Geode> nodeGeode = node->asGeode();
	if (nodeGeode)
	{
		std::string strname = DrawFunc::getNodeName(node);
		qDebug() << "remove Drawables" << QString::fromStdString(strname) << nodeGeode->getNumDrawables();

		if (nodeGeode->getNumDrawables() > 0)
		{
			for (unsigned int iChildIndex = 0; iChildIndex < nodeGeode->getNumDrawables(); iChildIndex++)
			{
				osg::Geometry *drawable = dynamic_cast<osg::Geometry *>(nodeGeode->getDrawable(iChildIndex));
				if (drawable)
				{
					int iRefCount = 0;
					osg::Array *pVertexArray = drawable->getVertexArray();
					if (pVertexArray)
					{
						iRefCount = pVertexArray->referenceCount();
						while (iRefCount > 0)
						{
							qDebug() << QString::fromStdString(strname) << QString::number(iChildIndex) << "release VertexArray" << iRefCount;
							pVertexArray->unref();
							iRefCount = pVertexArray->referenceCount();
						}
					}
					for (unsigned int i = 0; i < drawable->getNumTexCoordArrays(); i++)
					{
						osg::Array* pTexArray = drawable->getTexCoordArray(i);
						if (pTexArray)
						{
							iRefCount = pTexArray->referenceCount();
							while (iRefCount > 0)
							{
								qDebug() << QString::fromStdString(strname) << QString::number(iChildIndex) << "release TexCoordArray" << iRefCount;
								pTexArray->unref();
								iRefCount = pTexArray->referenceCount();
							}
						}
					}

					osg::Array *pNormalArray = drawable->getNormalArray();
					if (pNormalArray)
					{
						iRefCount = pNormalArray->referenceCount();
						while (iRefCount > 0)
						{
							qDebug() << QString::fromStdString(strname) << QString::number(iChildIndex) << "release NormalArray" << iRefCount;
							pNormalArray->unref();
							iRefCount = pNormalArray->referenceCount();
						}
					}
					osg::Array *pColorArray = drawable->getColorArray();

					if (pColorArray)
					{
						iRefCount = pColorArray->referenceCount();
						while (iRefCount > 0)
						{
							qDebug() << QString::fromStdString(strname) << QString::number(iChildIndex) << "release pColorArray" << iRefCount;
							pColorArray->unref();
							iRefCount = pColorArray->referenceCount();
						}
					}

					osg::Array *pSecondaryColorArray = drawable->getSecondaryColorArray();

					if (pSecondaryColorArray)
					{
						iRefCount = pSecondaryColorArray->referenceCount();
						while (iRefCount > 0)
						{
							qDebug() << QString::fromStdString(strname) << QString::number(iChildIndex) << "release pSecondaryColorArray" << iRefCount;
							pSecondaryColorArray->unref();
							iRefCount = pSecondaryColorArray->referenceCount();
						}
					}

					osg::Array *pFogCoordArray = drawable->getFogCoordArray();

					if (pFogCoordArray)
					{
						iRefCount = pFogCoordArray->referenceCount();
						while (iRefCount > 0)
						{
							qDebug() << QString::fromStdString(strname) << QString::number(iChildIndex) << "release pFogCoordArray" << iRefCount;
							pFogCoordArray->unref();
							iRefCount = pFogCoordArray->referenceCount();
						}
					}
				}
			}
			nodeGeode->removeDrawables(0, nodeGeode->getNumDrawables());
		}
	}
	osg::ref_ptr<osg::Group> nodeGroup = node->asGroup();
	if (nodeGroup)
	{
		std::string strname = DrawFunc::getNodeName(node);
		unsigned int childNum = nodeGroup->getNumChildren();

		int ii = node->referenceCount();
		//qDebug()<<"pp"<<QString::fromStdString(strname)<<ii;
		for (unsigned int i = 0; i < childNum; i++)
		{
			osg::ref_ptr<osg::Node> pChildNode = nodeGroup->getChild(i);
			releaseNode(pChildNode);
		}
	}
}
void NodeInstance::appendNodeCtrl(osg::ref_ptr<osg::Node> node)
{
	QMutexLocker locker(&m_switchMutex);
	m_nodeSwitch.insert(std::make_pair(DrawFunc::getModelId(node), subNodeInfo{ true,false,node }));
}



std::unordered_map<uint64_t, subNodeInfo> &NodeInstance::getNodeSwitch()
{
	QMutexLocker locker(&m_switchMutex);
	return m_nodeSwitch;
}

void NodeInstance::setNodeSwitch(const uint64_t& nodeName, bool bSwitch)
{
	if (nodeName == getSwitchModelId())
	{
		QMutexLocker locker(&m_switchMutex);
		auto nodeSelect_itor = m_nodeSwitch.begin();
		while (nodeSelect_itor != m_nodeSwitch.end())
		{
			nodeSelect_itor->second.bShowSwitch = bSwitch;
			nodeSelect_itor++;
		}
	}
	else
	{
		QMutexLocker locker(&m_switchMutex);
		auto nodeSelect_itor = std::find_if(m_nodeSwitch.begin(),
			m_nodeSwitch.end(), [&](const std::unordered_map<uint64_t, subNodeInfo>::value_type & vt) {
			return vt.first == nodeName;
		});
		if (nodeSelect_itor != m_nodeSwitch.end())
		{
			m_nodeSwitch[nodeName].bShowSwitch = bSwitch;
		}
	}
}

void NodeInstance::setNodeSelect(const uint64_t& nodeName, bool bSelect)
{
	if (nodeName == getSwitchModelId())
	{
		QMutexLocker locker(&m_switchMutex);

		auto nodeSelect_itor = m_nodeSwitch.begin();
		while (nodeSelect_itor != m_nodeSwitch.end())
		{
			nodeSelect_itor->second.bSelect = bSelect;
			nodeSelect_itor++;
		}
	}
	else
	{
		QMutexLocker locker(&m_switchMutex);

		auto nodeSelect_itor = std::find_if(m_nodeSwitch.begin(),
			m_nodeSwitch.end(), [&](const std::unordered_map<uint64_t, subNodeInfo>::value_type & vt) {
			return vt.first == nodeName;
		});
		if (nodeSelect_itor != m_nodeSwitch.end())
		{
			m_nodeSwitch[nodeName].bSelect = bSelect;
		}
	}
}

void NodeInstance::setInstanceSelect(bool bSelect)
{
	setNodeSelect(getSwitchModelId(), bSelect);
}

void NodeInstance::setInstanceSwitch(bool bSwitch)
{
	setNodeSwitch(getSwitchModelId(), bSwitch);
}

bool NodeInstance::isInstanceSelect()
{
	uint64_t nodeName = getSwitchModelId();
	QMutexLocker locker(&m_switchMutex);

	bool bSelect = false;
	auto nodeSelect_itor = std::find_if(m_nodeSwitch.begin(),
		m_nodeSwitch.end(), [&](const std::unordered_map<uint64_t, subNodeInfo>::value_type & vt) {
		return vt.first == nodeName;
	});
	if (nodeSelect_itor != m_nodeSwitch.end())
	{
		bSelect = m_nodeSwitch[nodeName].bShowSwitch;
	}
	return bSelect;
}

bool NodeInstance::isInstanceSwitch()
{
	uint64_t nodeName = getSwitchModelId();
	QMutexLocker locker(&m_switchMutex);
	bool bSwitch = true;
	auto nodeSelect_itor = std::find_if(m_nodeSwitch.begin(),
		m_nodeSwitch.end(), [&](const std::unordered_map<uint64_t, subNodeInfo>::value_type & vt) {
		return vt.first == nodeName;
	});
	if (nodeSelect_itor != m_nodeSwitch.end())
	{
		bSwitch = m_nodeSwitch[nodeName].bShowSwitch;
	}
	return bSwitch;
}

bool NodeInstance::isSceneNodeSelect()
{
	return m_pSensceData->isSelectNode();
}

bool NodeInstance::isSelectNode()
{
	bool bSelectMode = false;
	QMutexLocker locker(&m_switchMutex);
	auto nodeSelect_itor = std::find_if(m_nodeSwitch.begin(),
		m_nodeSwitch.end(), [](const std::unordered_map<uint64_t, subNodeInfo>::value_type & vt) {
		return vt.second.bSelect;
	});
	if (nodeSelect_itor != m_nodeSwitch.end())
	{
		bSelectMode = true;
	}
	return bSelectMode;
}

void NodeInstance::translateNode(const osg::Vec3f &transPos)
{
	if (this->getNumChildren() > 0)
	{
		osg::ref_ptr<osg::Switch> switchNode = dynamic_cast<osg::Switch*>(this->getChild(0)->asSwitch());

		if (switchNode)
		{
			osg::ref_ptr<osg::MatrixTransform> nodeTrans = dynamic_cast<osg::MatrixTransform*>(switchNode->getChild(0)->asTransform());
			if (nodeTrans)
			{
				osg::Matrix matrixTmp = nodeTrans->getMatrix();
				matrixTmp *= osg::Matrix::translate(osg::Vec3f(transPos));
				osg::Matrix reslutMatrix = matrixTmp;
				nodeTrans->setMatrix(reslutMatrix);
			}
		}
	}
}

void NodeInstance::rotateNode(const osg::Vec3f &eulerAngles)
{
	osg::ref_ptr<osg::Switch> switchNode = dynamic_cast<osg::Switch*>(this->getChild(0)->asSwitch());

	if (switchNode)
	{
		osg::ref_ptr<osg::MatrixTransform> nodeTrans = dynamic_cast<osg::MatrixTransform*>(switchNode->getChild(0)->asTransform());
		if (nodeTrans)
		{
			osg::Vec3f center = nodeTrans->getBound().center();


			osg::Matrix matrixTmp = nodeTrans->getMatrix();
			//先平移到原点
			matrixTmp *= osg::Matrix::translate(-center);

			//根据欧拉角计算四元数
			auto quat = DrawFunc::getquat(glm::vec3(osg::DegreesToRadians(eulerAngles.x()), osg::DegreesToRadians(eulerAngles.y()), osg::DegreesToRadians(eulerAngles.z())));


#ifdef ROTATE_QUAT
			//            osg::Quat osgquat;
			//            osgquat.makeRotate(osg::DegreesToRadians(eulerAngles.x()), osg::X_AXIS,
			//                               osg::DegreesToRadians(eulerAngles.y()), osg::Y_AXIS,
			//                               osg::DegreesToRadians(eulerAngles.z()), osg::Z_AXIS);
			auto osgquat = osg::Quat(quat.x, quat.y, quat.z, quat.w);
			matrixTmp *= osg::Matrix::rotate(osgquat);
#else
			matrixTmp *= osg::Matrix::rotate(osg::DegreesToRadians(eulerAngles.x()), osg::X_AXIS);
			matrixTmp *= osg::Matrix::rotate(osg::DegreesToRadians(eulerAngles.y()), osg::Y_AXIS);
			matrixTmp *= osg::Matrix::rotate(osg::DegreesToRadians(eulerAngles.z()), osg::Z_AXIS);
#endif
			//从原点平移到原来的位置
			matrixTmp *= osg::Matrix::translate(center);
			nodeTrans->setMatrix(matrixTmp);
		}
	}

}

void NodeInstance::scaleNode(const osg::Vec3f &fscalef)
{
	if (this->getNumChildren() > 0)
	{
		osg::ref_ptr<osg::Switch> switchNode = dynamic_cast<osg::Switch*>(this->getChild(0)->asSwitch());

		if (switchNode)
		{
			osg::ref_ptr<osg::MatrixTransform> nodeTrans = dynamic_cast<osg::MatrixTransform*>(switchNode->getChild(0)->asTransform());
			if (nodeTrans)
			{
				osg::Matrix matrixTmp = nodeTrans->getMatrix();
				matrixTmp *= osg::Matrix::scale(fscalef);
				nodeTrans->setMatrix(matrixTmp);
			}
		}
	}
}

void NodeInstance::getModelSize()
{
	osg::BoundingSphere bs;
	this->computeBound();
	bs = this->getBound();
	//	float lightRadius = 1;// bs.radius();
	//    float lightRadius =  bs.radius();
	//    //
	//    osg::Vec4 posCenter = osg::Vec4(bs.center().x(), bs.center().y(), bs.center().z(), 0);
	//    //	osg::Vec4 posCenter = osg::Vec4(0, 0, 0, 0);
	//    osg::Vec4 posMinus_Y = osg::Vec4(posCenter.x(), posCenter.y() - lightRadius, posCenter.z(), 0.0);
	//    osg::Vec4 posPlus_Y = osg::Vec4(posCenter.x(), posCenter.y() + lightRadius, posCenter.z(), 0.0);
	//    osg::Vec4 posMinus_Z = osg::Vec4(posCenter.x(), posCenter.y(), posCenter.z() - lightRadius, 0.0);
	//    osg::Vec4 posPlus_Z = osg::Vec4(posCenter.x(), posCenter.y(), posCenter.z() + lightRadius, 0.0);
	//    osg::Vec4 posMinus_X = osg::Vec4(posCenter.x() - lightRadius, posCenter.y(), posCenter.z(), 0.0);
	//    osg::Vec4 posPlus_X = osg::Vec4(posCenter.x() + lightRadius, posCenter.y(), posCenter.z(), 0.0);

}

float NodeInstance::getModelRadius()
{
	//osg::BoundingSphere bs;
	//this->computeBound();
	//bs = this->getBound();
	//return bs.radius();

	osg::ComputeBoundsVisitor cbbv;
	this->accept(cbbv);

	osg::BoundingBox bb = cbbv.getBoundingBox();
	boundaryInfo bdinfo;
	bdinfo.xMin = bb.xMin() - 1;
	bdinfo.xMax = bb.xMax() + 1;
	bdinfo.yMin = bb.yMin() - 1;
	bdinfo.yMax = bb.yMax() + 1;

	bdinfo.zMin = bb.zMin() - 1;
	bdinfo.zMax = bb.zMax() + 1;

	bdinfo.x_range = bdinfo.xMax - bdinfo.xMin;
	bdinfo.y_range = bdinfo.yMax - bdinfo.yMin;
	bdinfo.z_range = bdinfo.zMax - bdinfo.zMin;

	return bb.radius();
}

boundaryInfo NodeInstance::getModelBoundry()
{
	osg::ComputeBoundsVisitor cbbv;
	this->accept(cbbv);

	osg::BoundingBox bb = cbbv.getBoundingBox();
	boundaryInfo bdinfo;
	bdinfo.xMin = bb.xMin() - 1;
	bdinfo.xMax = bb.xMax() + 1;
	bdinfo.yMin = bb.yMin() - 1;
	bdinfo.yMax = bb.yMax() + 1;

	bdinfo.zMin = bb.zMin() - 1;
	bdinfo.zMax = bb.zMax() + 1;

	bdinfo.x_range = bdinfo.xMax - bdinfo.xMin;
	bdinfo.y_range = bdinfo.yMax - bdinfo.yMin;
	bdinfo.z_range = bdinfo.zMax - bdinfo.zMin;
	return bdinfo;
}

void NodeInstance::changeCoordate()
{
	if (this->getNumChildren() > 0)
	{
		osg::ref_ptr<osg::Switch> switchNode = dynamic_cast<osg::Switch*>(this->getChild(0)->asSwitch());

		if (switchNode)
		{
			osg::ref_ptr<osg::MatrixTransform> nodeTrans = dynamic_cast<osg::MatrixTransform*>(switchNode->getChild(0)->asTransform());
			if (nodeTrans)
			{
				osg::Matrix worldMatrix = osg::Matrix::identity();
				worldMatrix *= osg::Matrix::rotate(osg::DegreesToRadians(90.0), osg::X_AXIS);
				worldMatrix *= osg::Matrix::rotate(osg::DegreesToRadians(180.0), osg::Z_AXIS);
				worldMatrix *= osg::Matrix::rotate(osg::DegreesToRadians(180.0), osg::X_AXIS);
				worldMatrix *= osg::Matrix::rotate(osg::DegreesToRadians(180.0), osg::Y_AXIS);
				//			worldMatrix *= osg::Matrix::rotate(osg::DegreesToRadians(180.0), osg::Z_AXIS);
				//			worldMatrix *= osg::Matrix::rotate(osg::DegreesToRadians(90.0), osg::Z_AXIS);
				nodeTrans->setMatrix(worldMatrix);

				float xMin;
				float xMax;
				float yMin;
				float yMax;
				float zMin;
				float zMax;

				osg::ComputeBoundsVisitor cbbv;
				this->accept(cbbv);

				osg::BoundingBox bb = cbbv.getBoundingBox();

				zMin = bb.zMin() - 1;
				//				zMin = bb.zMin();

				worldMatrix *= osg::Matrix::translate(osg::Vec3f(0, 0, -zMin));
				nodeTrans->setMatrix(worldMatrix);
			}
		}
	}
}

void NodeInstance::uniformSize()
{
	m_originradius = getModelRadius();
//	const float desiredSize = 75.0f; // 假设希望所有模型的大小都是 5.0
	//float scaleFactor = desiredSize / currentradius; // 计算缩放比例
	m_scaleFactor = 1.0f;
	if (m_originradius >= 100)
	{
		m_scaleFactor = 1 / 100.0f; // 计算缩放比例
	}
	else if (m_originradius >= 10)
	{
		m_scaleFactor = 1 / 10.0f; // 计算缩放比例
	}
	else
	{
		m_scaleFactor = 1.0f;
	}

	scaleNode(osg::Vec3f(m_scaleFactor, m_scaleFactor, m_scaleFactor));
}

osg::Vec3f NodeInstance::getModelCenter()
{
	osg::BoundingSphere bs;
	this->computeBound();
	bs = this->getBound();

	osg::Vec3f center = bs.center();
	osg::Vec3 transformedPoint;
	osg::ref_ptr<osg::Switch> switchNode = dynamic_cast<osg::Switch*>(this->getChild(0)->asSwitch());
	if (switchNode)
	{
		osg::ref_ptr<osg::MatrixTransform> nodeTrans = dynamic_cast<osg::MatrixTransform*>(switchNode->getChild(0)->asTransform());
		if (nodeTrans)
		{
			osg::Matrix matrixTmp = nodeTrans->getMatrix();
			transformedPoint = center * matrixTmp;
		}
	}
	return transformedPoint;
}

osg::ref_ptr<osg::Node> NodeInstance::getNode()
{
	return m_node;
}

osg::ref_ptr<osg::Node> NodeInstance::getSwitchNode()
{
	if (this->getNumChildren() > 0)
	{
		osg::ref_ptr<osg::Switch> switchNode = dynamic_cast<osg::Switch*>(this->getChild(0)->asSwitch());

		if (switchNode)
		{
			return switchNode;
		}
	}
	return nullptr;
}

QString NodeInstance::getModelName()
{
	QString modelName = DrawFunc::getfromStdStringName(DrawFunc::getNodeName(this));
	return modelName;
}

uint64_t NodeInstance::getSwitchModelId()
{
	uint64_t id = 0;
	osg::ref_ptr<osg::Switch> switchNode = dynamic_cast<osg::Switch*>(this->getChild(0)->asSwitch());
	if (switchNode)
	{
		std::string idstr;
		//		switchNode->getUserValue(DISPLAY_INSTANCE_ID, idstr);
		switchNode->getUserValue(DISPLAY_MODEL_ID, idstr);
		id = QString::fromStdString(idstr).toULongLong();
	}
	return id;
}

uint64_t NodeInstance::getInstanceId()
{
	return m_instanceId;
}

osg::Vec3f NodeInstance::getTranslate()
{
	osg::Vec3f ret;
	osg::ref_ptr<osg::Switch> switchNode = dynamic_cast<osg::Switch*>(this->getChild(0)->asSwitch());

	if (switchNode)
	{
		osg::ref_ptr<osg::MatrixTransform> nodeTrans = dynamic_cast<osg::MatrixTransform*>(switchNode->getChild(0)->asTransform());
		if (nodeTrans)
		{
			osg::Matrix matrixTmp = nodeTrans->getMatrix();
			ret = matrixTmp.getTrans();
		}
	}
	return ret;
}

osg::Vec3f NodeInstance::getRotate()
{
	osg::Vec3f ret;
	osg::ref_ptr<osg::Switch> switchNode = dynamic_cast<osg::Switch*>(this->getChild(0)->asSwitch());

	if (switchNode)
	{
		osg::ref_ptr<osg::MatrixTransform> nodeTrans = dynamic_cast<osg::MatrixTransform*>(switchNode->getChild(0)->asTransform());
		if (nodeTrans)
		{
			osg::Matrix matrixTmp = nodeTrans->getMatrix();
			osg::Quat quat = matrixTmp.getRotate();

			glm::quat quattmp;
			quattmp.w = quat.w();
			quattmp.x = quat.x();
			quattmp.y = quat.y();
			quattmp.z = quat.z();
			glm::vec3 euler = DrawFunc::geteulerAngles(quattmp);
			ret = osg::Vec3f(euler.x, euler.y, euler.z);
			//#ifdef ROTATE_QUAT
			//			osg::Quat::value_type angle;
			//			osg::Vec3f vec;
			//			osg::Quat q = pNodeMatrixTrans->getMatrix().getRotate();
			//			q.getRotate(angle, vec);
			//			*pModuleRotateAngle = osg::Vec4f(vec, angle);
			//#endif
			//			updateCurrentNodeInfo(m_currentSelectNode);

		}
	}
	return ret;
}

osg::Vec3f NodeInstance::getScale()
{
	osg::Vec3f ret;
	osg::ref_ptr<osg::Switch> switchNode = dynamic_cast<osg::Switch*>(this->getChild(0)->asSwitch());

	if (switchNode)
	{
		osg::ref_ptr<osg::MatrixTransform> nodeTrans = dynamic_cast<osg::MatrixTransform*>(switchNode->getChild(0)->asTransform());
		if (nodeTrans)
		{
			osg::Matrix matrixTmp = nodeTrans->getMatrix();
			ret = matrixTmp.getScale();
		}
	}
	return ret;

}


osg::Vec3f NodeInstance::dealProjection(osg::Vec3f oript)
{
#if 0
	// 定义一个三维点
	glm::vec3 point3D(oript.x(), oript.y(), oript.z());
	glm::mat4 projectionMatrix = glm::mat4(1.0f);
	projectionMatrix[2][2] = 0.0f;


	// 应用投影矩阵，获取投影后的二维点
	glm::vec3 projectedPoint = glm::vec3(projectionMatrix * glm::vec4(point3D, 1.0f));


	return osg::Vec3f(projectedPoint.x, projectedPoint.y, projectedPoint.z);
#else
	osg::Vec3d point3D(oript.x(), oript.y(), oript.z());
	//osg::Matrix projectionMatrix = this->m_pSensceData->m_pOSGHandler->m_pCamera->getProjectionMatrix() * this->m_pSensceData->m_pOSGHandler->m_pCamera->getViewMatrix();
	osg::Matrix projectionMatrix = osg::Matrix::identity();
	projectionMatrix *= osg::Matrix::scale(osg::Vec3f(1.0, 1.0, 0.0));
	osg::Vec3d projectedPoint = point3D * projectionMatrix;
	return projectedPoint;
#endif
}
void NodeInstance::dealGemNode(osg::ref_ptr<osg::Node> node, osg::ref_ptr<osg::Vec3Array>& verticesresult, float& xMin, float& xMax, float& yMin, float& yMax, float& zMin, float& zMax)
{
	osg::ref_ptr<osg::Geometry> nodeGeode = node->asGeometry();
	if (nodeGeode)
	{
		osg::ref_ptr<osg::Vec3Array> vertices = dynamic_cast<osg::Vec3Array*>(nodeGeode->getVertexArray());
		//qDebug() << QString::fromStdString(nodeGeode->getName()) << "size" << vertices->size();

		osg::Matrix matrixResult;
		DrawFunc::getRecursionMatrix(nodeGeode, matrixResult);
		matrixResult *= osg::Matrix::rotate(osg::DegreesToRadians(-90.0), osg::Z_AXIS);

		for (int j = 0; j < vertices->size(); j++)
		{
			osg::Vec3f pt = vertices->at(j) * matrixResult;

			if (pt.x() < xMin) xMin = pt.x();
			if (pt.x() > xMax) xMax = pt.x();

			if (pt.y() < yMin) yMin = pt.y();
			if (pt.y() > yMax) yMax = pt.y();

			if (pt.z() < zMin) zMin = pt.z();
			if (pt.z() > zMax) zMax = pt.z();
			osg::Vec3f projectpt = dealProjection(pt);
			verticesresult->push_back(projectpt);
		}
	}

	osg::ref_ptr<osg::Group> nodeGroup = node->asGroup();
	if (nodeGroup)
	{
		std::string strname = DrawFunc::getNodeName(node);
		unsigned int childNum = nodeGroup->getNumChildren();
		for (unsigned int i = 0; i < childNum; i++)
		{
			osg::ref_ptr<osg::Node> pChildNode = nodeGroup->getChild(i);
			dealGemNode(pChildNode, verticesresult, xMin, xMax, yMin, yMax, zMin, zMax);
		}
	}
}


osg::ref_ptr<osg::Vec3Array> NodeInstance::getProjectionCoordinate(float& xMin, float& xMax, float& yMin, float& yMax, float& zMin, float& zMax)
{
	m_projection_vertices->clear();

	xMin = 999999999;
	xMax = -999999999;
	yMin = 999999999;
	yMax = -999999999;
	zMin = 999999999;
	zMax = -999999999;
	dealGemNode(m_node, m_projection_vertices, xMin, xMax, yMin, yMax, zMin, zMax);
	return m_projection_vertices;
}

void NodeInstance::dealNodeTrans(osg::ref_ptr<osg::Node> node, const osg::Matrixd &matrixTmp, int mode)
{
	osg::ref_ptr<osg::MatrixTransform> nodeProjectTrans = dynamic_cast<osg::MatrixTransform*>(getProjectionRoot()->asTransform());
	if (nodeProjectTrans)
	{
		osg::Matrix tmp = osg::Matrix::identity();
		osg::Vec3f trans = matrixTmp.getTrans();
		osg::Vec3f scale = matrixTmp.getScale();
		osg::Quat rotate = matrixTmp.getRotate();
		
		tmp *= osg::Matrix::scale(scale);
		tmp *= osg::Matrix::translate(osg::Vec3f(trans.x()*m_scaleFactor, trans.y()*m_scaleFactor, 0));
		tmp *= osg::Matrix::rotate(rotate);
		
		osg::Matrix originMatrix = m_projectMatrix;
		m_projectMatrix.set(originMatrix  *tmp);
		refreshProjection();
	}
}

void NodeInstance::addProjectionRoot()
{
	if (this->getNumChildren() > 0)
	{
		osg::ref_ptr<osg::Switch> switchNode = dynamic_cast<osg::Switch*>(this->getChild(0)->asSwitch());

		if (switchNode)
		{
			osg::ref_ptr<osg::Switch> nodeProjectSwitch = new osg::Switch;
			std::string nodeName = DrawFunc::getNodeName(this);
			osg::ref_ptr<osg::MatrixTransform> nodeProjectTrans = new osg::MatrixTransform;
			nodeProjectTrans->setName(nodeName + "project_Trans");
			nodeProjectSwitch->setName(nodeName + "project_Switch");
			nodeProjectSwitch->addChild(nodeProjectTrans);
			switchNode->addChild(nodeProjectSwitch);
		}
	}
}

osg::ref_ptr<osg::Group> NodeInstance::getProjectionRoot()
{
	if (this->getNumChildren() > 0)
	{
		osg::ref_ptr<osg::Switch> switchNode = dynamic_cast<osg::Switch*>(this->getChild(0)->asSwitch());

		if (switchNode)
		{
			osg::ref_ptr<osg::Switch> nodeProjectSwitch = dynamic_cast<osg::Switch*>(switchNode->getChild(1)->asSwitch());
			if (nodeProjectSwitch)
			{
				osg::ref_ptr<osg::MatrixTransform> nodeProjectTrans = dynamic_cast<osg::MatrixTransform*>(nodeProjectSwitch->getChild(0)->asTransform());
				if (nodeProjectTrans)
				{
					return nodeProjectTrans->asGroup();
				}
			}
		}
	}
	return nullptr;
}

void NodeInstance::addPoi(uint64_t poiid, const QString& poiname, float x /*= 0*/, float y /*= 45*/, float z /*= 0*/)
{

	if (m_pois.find(poiid) == m_pois.end())
	{
		osg::Vec4 axiscl = osg::Vec4(1.0f, 0.0f, 1.0f, 1.0f);
		std::tuple < QString, osg::Vec3f, osg::ref_ptr<osg::Node>> poiitem;
//		std::unordered_map<uint64_t, std::tuple<QString, osg::Vec3f, osg::ref_ptr<osg::Node>>> m_pois;
		std::get<0>(poiitem) = poiname;
		std::get<1>(poiitem) = osg::Vec3f(x, y, z);
		std::get<2>(poiitem) = DrawFunc::CreateSphere(E_MODEL_TYPE_FIELD_ANCHOR, std::get<1>(poiitem), std::get<0>(poiitem).toStdString(), 1.00, axiscl);
		getProjectionRoot()->addChild(std::get<2>(poiitem));
		m_pois.insert(std::make_pair(poiid, std::move(poiitem)));
	}

}

void NodeInstance::updatePoi(uint64_t poiid, float x /*= 0*/, float y /*= 45*/, float z /*= 0*/)
{	
	auto _pois_itor = m_pois.find(poiid);
	if (_pois_itor != m_pois.end())
	{
		std::tuple < QString, osg::Vec3f, osg::ref_ptr<osg::Node>>& poiitem = _pois_itor->second;
		osg::Vec3f &pos = std::get<1>(poiitem);
		osg::ref_ptr<osg::Node> pnode = std::get<2>(poiitem);
		osg::ref_ptr<osg::Switch> pPlaneSwitch = pnode->asSwitch();
		if (pPlaneSwitch && pPlaneSwitch->getNumChildren() > 0)
		{
			osg::ref_ptr<osg::MatrixTransform> axisTransform = pPlaneSwitch->getChild(0)->asTransform()->asMatrixTransform();
			if (axisTransform)
			{
				pos = osg::Vec3f(x, y, z);
				axisTransform->setMatrix(osg::Matrix::translate(pos));
			}
		}
	}
}

void NodeInstance::clearPoi(uint64_t poiid)
{
	auto _pois_itor = m_pois.find(poiid);
	if (_pois_itor != m_pois.end())
	{
		std::tuple < QString, osg::Vec3f, osg::ref_ptr<osg::Node>>& poiitem = _pois_itor->second;
		getProjectionRoot()->removeChild(std::get<2>(poiitem));
		m_pois.erase(_pois_itor);
	}
}

//#define USING_INTERSECTOR_PTS
#define USING_BOUNDARY

void NodeInstance::buildProjection()
{	
	m_projectionGeoData.ptsNode._vertices_origin = new osg::Vec3Array;
	m_projectionGeoData.boundaryNode._vertices_origin = new osg::Vec3Array;
	deal_outline(this, m_projectionGeoData.boundaryNode._vertices_origin, m_projectionGeoData.ptsNode._vertices_origin);

	auto lnglat2xy = [&](double loni, double lati, double &x, double &y) {
		double lonref = 0.0f;
		double latref = 0.0f;
		DrawFunc::lonlat2xy(loni, lati, lonref, latref, x, y);
	};

	auto xy2lnglat = [&](double x, double y, double &loni, double &lati) {
		double lonref = 0.0f;
		double latref = 0.0f;
		DrawFunc::xy2lonlat(x, y, lonref, latref, loni, lati);
	};

    std::vector <LatLng> latlngs_boundary;
	for (int i = 0; i < m_projectionGeoData.boundaryNode._vertices_origin->size(); i++)
	{
		osg::Vec3f pt = m_projectionGeoData.boundaryNode._vertices_origin->at(i);
		double lonx = 0.0;
		double latx = 0.0;

		double xs = pt.x();
		double ys = pt.y();

		xy2lnglat(xs, ys, lonx, latx);
        latlngs_boundary.push_back(LatLng{ LocationHelper::degreeToRadian(latx), LocationHelper::degreeToRadian(lonx) });
	}
	m_projectionGeoData.centerNode._vertices_origin = new osg::Vec3Array;
	m_projectionGeoData.centerNode._vertices = new osg::Vec3Array;
	std::vector <LAT_LNG> latlngs;
	for (int i = 0; i < m_projectionGeoData.ptsNode._vertices_origin->size(); i++)
	{
		osg::Vec3f pt = m_projectionGeoData.ptsNode._vertices_origin->at(i);
		double lonx = 0.0;
		double latx = 0.0;

		double xs = pt.x();
		double ys = pt.y();

		xy2lnglat(xs, ys, lonx, latx);
        latlngs.push_back(LAT_LNG{ LocationHelper::degreeToRadian(latx), LocationHelper::degreeToRadian(lonx) });

		//osg::Vec3f center = osg::Vec3f(xs, ys, 0);
		//m_projectionGeoData.centerNode._vertices_origin->push_back(center);
		//m_projectionGeoData.centerNode._vertices->push_back(center);
	}

    HEXIDX_ARRAY h3indexlist;
#ifdef USING_BOUNDARY
    m_projectionGeoData.centerNode.res = LocationHelper::getPolygonIndex(h3indexlist,latlngs_boundary, INDEX_MAX_SIZE);
    //m_projectionGeoData.centerNode.res = INDEX_MAPPING_RESOLUTION_AREA_POS;
    //LocationHelper::getPolygonResulutionIndex(h3indexlist, latlngs_boundary, INDEX_MAPPING_RESOLUTION_AREA_POS);
#endif // USING_BOUNDARY
	
	for (int i = 0; i < latlngs.size(); i++)
	{
        auto latlngitem = latlngs.at(i);
        H3INDEX h3index;
        LocationHelper::getIndexInfo(h3index, LocationHelper::radianToDegree(latlngitem.lat), LocationHelper::radianToDegree(latlngitem.lng),m_projectionGeoData.centerNode.res);
        auto exist_itor = std::find_if(h3indexlist.begin(), h3indexlist.end(), [&](const HEXIDX_ARRAY::value_type &vt) {
			return vt == h3index;
		});
		if (exist_itor == h3indexlist.end())
		{
			h3indexlist.push_back(h3index);
		}
    }

    std::vector<std::tuple<H3INDEX, CellBoundary> > boundarys;
    LocationHelper::getIndexBoundary(boundarys, h3indexlist);
	QVector<H3INDEX> _existindex;

	for (auto boundaryitem : boundarys)
	{
		hexpolygonStruct hexstruct;

		H3INDEX h3index = std::get<0>(boundaryitem);
		if (!_existindex.contains(h3index))
        {
            LatLng cellcenter;
            LocationHelper::doCell(cellcenter, h3index);
            auto latlngval = LAT_LNG{ LocationHelper::radianToDegree(cellcenter.lat), LocationHelper::radianToDegree(cellcenter.lng) };

			double x = 0.0;
			double y = 0.0;
			lnglat2xy(latlngval.lng, latlngval.lat, x, y);

			osg::Vec3f center = osg::Vec3f(x, y, 0);
			m_projectionGeoData.centerNode._vertices_origin->push_back(center);
			m_projectionGeoData.centerNode._vertices->push_back(center);

			hexstruct._vertices_origin = new osg::Vec3Array;
			hexstruct._vertices = new osg::Vec3Array;
			CellBoundary boundary = std::get<1>(boundaryitem);
			for (int v = 0; v < boundary.numVerts; v++)
			{
                auto latlngval = LAT_LNG{ LocationHelper::radianToDegree(boundary.verts[v].lat), LocationHelper::radianToDegree(boundary.verts[v].lng) };

				double xx = 0.0;
				double yy = 0.0;
				lnglat2xy(latlngval.lng, latlngval.lat, xx, yy);
				hexstruct._vertices_origin->push_back(osg::Vec3f(xx, yy, 0));
				hexstruct._vertices->push_back(osg::Vec3f(xx, yy, 0));
			}
			m_projectionGeoData.m_hexNodegeo.push_back(hexstruct);
		}
	}

	////////////////////////////////////////////////////////////////////////////////////////
	m_projectionGeoData.ptsNode._vertices = new osg::Vec3Array;
	for (int j = 0; j < m_projectionGeoData.ptsNode._vertices_origin->size(); j++)
	{
		osg::Vec3f pt = m_projectionGeoData.ptsNode._vertices_origin->at(j);
		osg::Vec3f projectpt = pt;
		m_projectionGeoData.ptsNode._vertices->push_back(projectpt);
	}

	osg::ref_ptr<osg::Vec4Array> color = new osg::Vec4Array();
    color->push_back(osg::Vec4(0, 1, 1, 1));
    m_projectionGeoData.ptsNode._Node = DrawFunc::createGraphical(E_MODEL_TYPE_PROJECTION, std::to_string(DrawFunc::getModelId(this->getNode())) + "PROJECTION", m_projectionGeoData.ptsNode._vertices, color, osg::PrimitiveSet::POINTS);
	getProjectionRoot()->addChild(m_projectionGeoData.ptsNode._Node);

	////////////////////////////////////////////////////////////////////////////////////////
	m_projectionGeoData.boundaryNode._vertices = new osg::Vec3Array;
	for (int j = 0; j < m_projectionGeoData.boundaryNode._vertices_origin->size(); j++)
	{
		osg::Vec3f pt = m_projectionGeoData.boundaryNode._vertices_origin->at(j);
		osg::Vec3f projectpt = pt;
		m_projectionGeoData.boundaryNode._vertices->push_back(projectpt);
	}

	osg::ref_ptr<osg::Vec4Array> boundarycolor = new osg::Vec4Array();
	boundarycolor->push_back(osg::Vec4(0, 1, 1, 1));
    m_projectionGeoData.boundaryNode._Node = DrawFunc::createGraphical(E_MODEL_TYPE_PROJECTION, std::to_string(DrawFunc::getModelId(this->getNode())) + "PROJECTION", m_projectionGeoData.boundaryNode._vertices, boundarycolor, osg::PrimitiveSet::LINE_STRIP);
	getProjectionRoot()->addChild(m_projectionGeoData.boundaryNode._Node);
	////////////////////////////////////////////////////////////////////////////////////////

	osg::ref_ptr<osg::Vec4Array> ccolor = new osg::Vec4Array;
	ccolor->push_back(osg::Vec4(1.0, 0.0, 0.0, 1.0));
    m_projectionGeoData.centerNode._Node = DrawFunc::createGraphical(E_MODEL_TYPE_PROJECTION, std::to_string(DrawFunc::getModelId(this->getNode())) + "PROJECTION", m_projectionGeoData.centerNode._vertices, ccolor, osg::PrimitiveSet::POINTS);
	getProjectionRoot()->addChild(m_projectionGeoData.centerNode._Node);
	/////////////////////////////////////////////////////////////////////////////////////////

	for (int i = 0; i < m_projectionGeoData.m_hexNodegeo.size(); i++)
	{
		hexpolygonStruct & hexstruct = m_projectionGeoData.m_hexNodegeo[i];
		osg::ref_ptr<osg::Vec4Array> ccolor2 = new osg::Vec4Array;
        ccolor2->push_back(osg::Vec4(0.0, 0.0, 1.0, 1.0));
        hexstruct._Node = DrawFunc::createGraphical(E_MODEL_TYPE_PROJECTION, std::to_string(DrawFunc::getModelId(this->getNode())) + "PROJECTION", hexstruct._vertices, ccolor2, osg::PrimitiveSet::POLYGON);
		getProjectionRoot()->addChild(hexstruct._Node);
	}
}

struct outline_vertex
{
	osg::Vec3f pos;
	bool m_bIntersect = false;
	outline_vertex()
	{
	};
	explicit outline_vertex(float x, float y, bool bIntersect)
	{
		m_bIntersect = bIntersect;
		pos = osg::Vec3f(x, y, 0);
	}
};

struct squareIndex
{
	enum E_NEXT_TYPE
	{
		E_NEXT_TYPE_NULL,
		E_NEXT_TYPE_LEFT,
		E_NEXT_TYPE_TOP,
		E_NEXT_TYPE_BOTTOM,
		E_NEXT_TYPE_RIGHT

	};
	int _index_topleft = 0;
	int _index_topright = 0;
	int _index_bottomleft = 0;
	int _index_bottomright = 0;

	int m_rows = 0;
	int m_cols = 0;
	std::vector<outline_vertex> *m_pintersector_vertices;
	QQueue<E_NEXT_TYPE> m_deal_queue;
	int m_type;
	osg::Vec3 pos;

	squareIndex()
	{}
	squareIndex(std::vector<outline_vertex> *_pintersector_vertices, int topleft, int topright, int bottomleft, int bottomright, int rows, int cols)
	{
		m_pintersector_vertices = _pintersector_vertices;
		_index_topleft = topleft;
		_index_topright = topright;
		_index_bottomleft = bottomleft;
		_index_bottomright = bottomright;

		m_rows = rows;
		m_cols = cols;

		// 获取四个顶点的数值
		outline_vertex topLeft = (*m_pintersector_vertices)[_index_topleft];
		outline_vertex topRight = (*m_pintersector_vertices)[_index_topright];
		outline_vertex bottomLeft = (*m_pintersector_vertices)[_index_bottomleft];
		outline_vertex bottomRight = (*m_pintersector_vertices)[_index_bottomright];
		// 对四个顶点进行分类
		m_type = 0;
		if (topLeft.m_bIntersect) m_type |= 1;
		if (topRight.m_bIntersect) m_type |= 2;
		if (bottomLeft.m_bIntersect) m_type |= 4;
		if (bottomRight.m_bIntersect) m_type |= 8;

		switch (m_type) {
		case 0:
		{
			/*
				+---+---+
				|   |   |
				+---+---+
				|   |   |
				+---+---+
			*/
			m_deal_queue.enqueue(E_NEXT_TYPE_LEFT);
			m_deal_queue.enqueue(E_NEXT_TYPE_TOP);
			m_deal_queue.enqueue(E_NEXT_TYPE_BOTTOM);
			m_deal_queue.enqueue(E_NEXT_TYPE_RIGHT);
			pos = osg::Vec3f(topLeft.pos.x() + (topRight.pos.x() - topLeft.pos.x()) / 2,
				topLeft.pos.y() + (bottomLeft.pos.y() - topLeft.pos.y()) / 2,
				0);
		}
		break;
		case 15:
		{
			/*

			   1+---+---+2
				| 1 | 2 |
				+---+---+
				| 4 | 8 |
			   4+---+---+8

			*/

			m_deal_queue.enqueue(E_NEXT_TYPE_LEFT);
			m_deal_queue.enqueue(E_NEXT_TYPE_TOP);
			m_deal_queue.enqueue(E_NEXT_TYPE_BOTTOM);
			m_deal_queue.enqueue(E_NEXT_TYPE_RIGHT);
			pos = (osg::Vec3f(topLeft.pos.x() + (topRight.pos.x() - topLeft.pos.x()) / 2,
				topLeft.pos.y() + (bottomLeft.pos.y() - topLeft.pos.y()) / 2,
				0));
		}
		break;
		case 1:
		{
			/*
			   1+---+---+
				| 1 |   |
				+---+---+
				|   |   |
				+---+---+
			*/
			//首先看满足能否向上扩展，之后优先向左扩展

			m_deal_queue.enqueue(E_NEXT_TYPE_LEFT);
			m_deal_queue.enqueue(E_NEXT_TYPE_TOP);
			pos = (osg::Vec3f(topLeft.pos.x() + (topRight.pos.x() - topLeft.pos.x()) / 2,
				topLeft.pos.y() + (bottomLeft.pos.y() - topLeft.pos.y()) / 2,
				0));
		}
		break;
		case 14:
		{
			/*
				+---+---+2
				|   | 2 |
				+---+---+
				| 4 | 8 |
			   4+---+---+8

			*/

			m_deal_queue.enqueue(E_NEXT_TYPE_LEFT);
			m_deal_queue.enqueue(E_NEXT_TYPE_TOP);
			pos = (osg::Vec3f(topLeft.pos.x(), topLeft.pos.y(), 0));
		}
		break;
		case 2:
		{
			/*
				+---+---+2
				|   | 2 |
				+---+---+
				|   |   |
				+---+---+

			*/

			m_deal_queue.enqueue(E_NEXT_TYPE_RIGHT);
			m_deal_queue.enqueue(E_NEXT_TYPE_TOP);
			pos = (osg::Vec3f(topLeft.pos.x() + (topRight.pos.x() - topLeft.pos.x()) / 2,
				topLeft.pos.y() + (bottomLeft.pos.y() - topLeft.pos.y()) / 2,
				0));
		}
		break;
		case 13:
		{
			/*
			   1+---+---+
				| 1 |   |
				+---+---+
				| 4 | 8 |
			   4+---+---+8

			*/

			m_deal_queue.enqueue(E_NEXT_TYPE_RIGHT);
			m_deal_queue.enqueue(E_NEXT_TYPE_TOP);
			pos = (osg::Vec3f(topRight.pos.x(), topRight.pos.y(), 0));
		}
		break;
		case 4:
		{
			/*
				+---+---+
				|   |   |
				+---+---+
				| 4 |   |
			   4+---+---+

			*/

			m_deal_queue.enqueue(E_NEXT_TYPE_LEFT);
			m_deal_queue.enqueue(E_NEXT_TYPE_BOTTOM);
			pos = (osg::Vec3f(topLeft.pos.x() + (topRight.pos.x() - topLeft.pos.x()) / 2,
				topLeft.pos.y() + (bottomLeft.pos.y() - topLeft.pos.y()) / 2,
				0));
		}
		break;
		case 11:
		{
			/*
			   1+---+---+2
				| 1 | 2 |
				+---+---+
				|   | 8 |
				+---+---+8

			*/
			m_deal_queue.enqueue(E_NEXT_TYPE_LEFT);
			m_deal_queue.enqueue(E_NEXT_TYPE_BOTTOM);
			pos = (osg::Vec3f(bottomLeft.pos.x(), bottomLeft.pos.y(), 0));
		}
		break;
		case 8:
		{
			/*
				+---+---+
				|   |   |
				+---+---+
				|   | 8 |
				+---+---+8

			*/

			m_deal_queue.enqueue(E_NEXT_TYPE_RIGHT);
			m_deal_queue.enqueue(E_NEXT_TYPE_BOTTOM);
			pos = (osg::Vec3f(topLeft.pos.x() + (topRight.pos.x() - topLeft.pos.x()) / 2,
				topLeft.pos.y() + (bottomLeft.pos.y() - topLeft.pos.y()) / 2,
				0));
		}
		break;
		case 7:
		{
			/*

			   1+---+---+2
				| 1 | 2 |
				+---+---+
				| 4 |   |
			   4+---+---+

			*/

			m_deal_queue.enqueue(E_NEXT_TYPE_RIGHT);
			m_deal_queue.enqueue(E_NEXT_TYPE_BOTTOM);
			pos = (osg::Vec3f(bottomRight.pos.x(), bottomRight.pos.y(), 0));
		}
		break;
		case 3:
		{
			/*
			   1+---+---+2
				| 1 | 2 |
				+---+---+
				|   |   |
				+---+---+

			*/
			m_deal_queue.enqueue(E_NEXT_TYPE_LEFT);
			m_deal_queue.enqueue(E_NEXT_TYPE_RIGHT);
			pos = (osg::Vec3f(topLeft.pos.x() + (topRight.pos.x() - topLeft.pos.x()) / 2,
				topLeft.pos.y() + (bottomLeft.pos.y() - topLeft.pos.y()) / 2,
				0));
		}
		break;
		case 12:
		{
			/*
				+---+---+
				|   |   |
				+---+---+
				| 4 | 8 |
			   4+---+---+8

			*/
			m_deal_queue.enqueue(E_NEXT_TYPE_LEFT);
			m_deal_queue.enqueue(E_NEXT_TYPE_RIGHT);
			pos = (osg::Vec3f(topLeft.pos.x() + (topRight.pos.x() - topLeft.pos.x()) / 2,
				topLeft.pos.y() + (bottomLeft.pos.y() - topLeft.pos.y()) / 2,
				0));
		}
		break;
		case 6:
		{
			/*
				+---+---+2
				|   | 2 |
				+---+---+
				| 4 |   |
			   4+---+---+

			*/
			m_deal_queue.enqueue(E_NEXT_TYPE_LEFT);
			m_deal_queue.enqueue(E_NEXT_TYPE_TOP);
			m_deal_queue.enqueue(E_NEXT_TYPE_BOTTOM);
			m_deal_queue.enqueue(E_NEXT_TYPE_RIGHT);
			pos = (osg::Vec3f(topLeft.pos.x() + (topRight.pos.x() - topLeft.pos.x()) / 2,
				topLeft.pos.y() + (bottomLeft.pos.y() - topLeft.pos.y()) / 2,
				0));
		}
		break;
		case 9:
		{
			/*
			   1+---+---+
				| 1 |   |
				+---+---+
				|   | 8 |
				+---+---+8

			*/
			m_deal_queue.enqueue(E_NEXT_TYPE_LEFT);
			m_deal_queue.enqueue(E_NEXT_TYPE_TOP);
			m_deal_queue.enqueue(E_NEXT_TYPE_BOTTOM);
			m_deal_queue.enqueue(E_NEXT_TYPE_RIGHT);
			pos = (osg::Vec3f(topLeft.pos.x() + (topRight.pos.x() - topLeft.pos.x()) / 2,
				topLeft.pos.y() + (bottomLeft.pos.y() - topLeft.pos.y()) / 2,
				0));
		}
		break;
		case 5:
		{
			/*
			   1+---+---+
				| 1 |   |
				+---+---+
				| 4 |   |
			   4+---+---+

			*/
			m_deal_queue.enqueue(E_NEXT_TYPE_TOP);
			m_deal_queue.enqueue(E_NEXT_TYPE_BOTTOM);
			pos = (osg::Vec3f(topLeft.pos.x() + (topRight.pos.x() - topLeft.pos.x()) / 2,
				topLeft.pos.y() + (bottomLeft.pos.y() - topLeft.pos.y()) / 2,
				0));
		}
		break;
		case 10:
		{
			/*
				+---+---+2
				|   | 2 |
				+---+---+
				|   | 8 |
				+---+---+8

			*/
			m_deal_queue.enqueue(E_NEXT_TYPE_TOP);
			m_deal_queue.enqueue(E_NEXT_TYPE_BOTTOM);
			pos = (osg::Vec3f(topLeft.pos.x() + (topRight.pos.x() - topLeft.pos.x()) / 2,
				topLeft.pos.y() + (bottomLeft.pos.y() - topLeft.pos.y()) / 2,
				0));
		}
		break;
		default:
			break;
		}
	}
	bool operator ==(const squareIndex & other)
	{
		return (_index_topleft == other._index_topleft &&
			_index_topright == other._index_topright &&
			_index_bottomleft == other._index_bottomleft &&
			_index_bottomright == other._index_bottomright &&
			m_rows == other.m_rows &&
			m_cols == other.m_cols);
	}
	bool operator !=(const squareIndex & other)
	{
		return (_index_topleft == other._index_topleft &&
			_index_topright == other._index_topright &&
			_index_bottomleft == other._index_bottomleft &&
			_index_bottomright == other._index_bottomright &&
			m_rows == other.m_rows &&
			m_cols == other.m_cols);
	}
	enum DEAL_TYPE
	{
		DEAL_TYPE_FALSE,
		DEAL_TYPE_LOOPBACK,
		DEAL_TYPE_TRUE,

	};

	DEAL_TYPE deal_Intersector(std::vector<squareIndex*> & ret, int &loopbackIndex)
	{
		//if (m_type == 0 && m_type == 15)
		//{
		//	return DEAL_TYPE_FALSE;
		//}
		for (int index = 0; index < ret.size(); index++)
		{
			squareIndex* item = ret[index];
			if (*item == *this)
			{
				loopbackIndex = index;
				return DEAL_TYPE_LOOPBACK;
			}
		}
		return DEAL_TYPE_TRUE;
	}

	squareIndex* getNext(E_NEXT_TYPE nextType)
	{
		squareIndex* ret = nullptr;
		switch (nextType)
		{
		case squareIndex::E_NEXT_TYPE_LEFT:
		{
			if ((_index_topleft - 1 > 0) && (_index_bottomleft - 1 > 0))
			{
				ret = new squareIndex(m_pintersector_vertices, _index_topleft - 1, _index_topright - 1, _index_bottomleft - 1, _index_bottomright - 1, m_rows, m_cols);
				ret->m_deal_queue.removeAll(squareIndex::E_NEXT_TYPE_RIGHT);
			}
		}
		break;
		case squareIndex::E_NEXT_TYPE_TOP:
		{
			if ((_index_topleft - m_cols > 0) && (_index_topright - m_cols > 0))
			{
				ret = new squareIndex(m_pintersector_vertices, _index_topleft - m_cols, _index_topright - m_cols, _index_bottomleft - m_cols, _index_bottomright - m_cols, m_rows, m_cols);
				ret->m_deal_queue.removeAll(squareIndex::E_NEXT_TYPE_BOTTOM);
			}
		}
		break;
		case squareIndex::E_NEXT_TYPE_BOTTOM:
		{
			if ((_index_bottomleft + m_cols < m_pintersector_vertices->size() - 1) && (_index_bottomright + m_cols < m_pintersector_vertices->size()))
			{
				ret = new squareIndex(m_pintersector_vertices, _index_topleft + m_cols, _index_topright + m_cols, _index_bottomleft + m_cols, _index_bottomright + m_cols, m_rows, m_cols);
				ret->m_deal_queue.removeAll(squareIndex::E_NEXT_TYPE_TOP);
			}
		}
		break;
		case squareIndex::E_NEXT_TYPE_RIGHT:
		{
			if ((_index_topright + 1 < m_pintersector_vertices->size()) && (_index_bottomright + 1 < m_pintersector_vertices->size()))
			{
				ret = new squareIndex(m_pintersector_vertices, _index_topleft + 1, _index_topright + 1, _index_bottomleft + 1, _index_bottomright + 1, m_rows, m_cols);
				ret->m_deal_queue.removeAll(squareIndex::E_NEXT_TYPE_LEFT);
			}
		}
		break;
		default:
			break;
		}
		return ret;
	}

	bool deal_next(std::vector<squareIndex*> & ret, E_NEXT_TYPE lastcurrenttype, E_NEXT_TYPE &parentcurrenttype, squareIndex* &nextnode)
	{
		while (!m_deal_queue.empty())
		{
			E_NEXT_TYPE currenttype = m_deal_queue.dequeue();
			switch (lastcurrenttype)
			{
			case E_NEXT_TYPE_LEFT:
			{
				if (currenttype == E_NEXT_TYPE_RIGHT)
				{
					continue;
				}
			}break;
			case E_NEXT_TYPE_TOP:
			{
				if (currenttype == E_NEXT_TYPE_BOTTOM)
				{
					continue;
				}
			}break;
			case E_NEXT_TYPE_BOTTOM:
			{
				if (currenttype == E_NEXT_TYPE_TOP)
				{
					continue;
				}
			}break;
			case 	E_NEXT_TYPE_RIGHT:
			{
				if (currenttype == E_NEXT_TYPE_LEFT)
				{
					continue;
				}
			}break;
			}

			squareIndex* pNext = getNext(currenttype);
			if (nullptr == pNext)
			{
				continue;
			}

			parentcurrenttype = currenttype;
			int loopbackidnex;
			squareIndex::DEAL_TYPE dealtype = pNext->deal_Intersector(ret, loopbackidnex);
			switch (dealtype)
			{
			case squareIndex::DEAL_TYPE_FALSE:
			{
				delete pNext;
			}
			break;
			case squareIndex::DEAL_TYPE_LOOPBACK:
			{
				ret.push_back(pNext);
				squareIndex* pNext = ret[loopbackidnex];
				nextnode = pNext;
				return true;
			}
			break;
			case squareIndex::DEAL_TYPE_TRUE:
			{
				ret.push_back(pNext);
				nextnode = pNext;
				return true;
			}
			break;
			default:
				break;
			}
		}
		return false;
	}

};

#if 0
#include <geos/geom/GeometryFactory.h>
#include <geos/geom/CoordinateSequenceFactory.h>
#include <geos/geom/DefaultCoordinateSequenceFactory.h>

#include <geos/geom/Point.h>
#include <geos/geom/Polygon.h>
#include <geos/algorithm/ConvexHull.h>
#include <geos/precision/CommonBitsOp.h>
void NodeInstance::addProject(osg::ref_ptr<NodeInstance> pNodeInstance, osg::ref_ptr<osg::Vec4Array> color)
{
	float xMin;
	float xMax;
	float yMin;
	float yMax;
	float zMin;
	float zMax;

	osg::ref_ptr<osg::Vec3Array>  projection_vertices = pNodeInstance->getProjectionCoordinate(xMin, xMax, yMin, yMax, zMin, zMax);

	//osg::Matrix MVP = this->m_pOSGHandler->m_pCamera->getViewMatrix() * this->m_pOSGHandler->m_pCamera->getProjectionMatrix();

#if 0
	auto geo = DrawFunc::createGraphical(E_MODEL_TYPE_PROJECTION, DrawFunc::getModelId(pNodeInstance->getNode()) + "PROJECTION", projection_vertices, color, MVP);

#else
	const geos::geom::GeometryFactory* factory = geos::geom::GeometryFactory::getDefaultInstance();


	std::vector<geos::geom::Coordinate> points;

	for (int j = 0; j < projection_vertices->size(); j++)
	{
		osg::Vec3f pt = projection_vertices->at(j);
		points.push_back((geos::geom::Coordinate(pt.x(), pt.y(), pt.z())));
	}

	osg::Vec3f pt = projection_vertices->at(0);
	points.push_back((geos::geom::Coordinate(pt.x(), pt.y(), pt.z())));

#if 0
	std::unique_ptr<geos::geom::Polygon> polygon = factory->createPolygon(std::move(points));

	geos::algorithm::ConvexHull* convexHull = new geos::algorithm::ConvexHull(polygon.get());
	std::unique_ptr<geos::geom::CoordinateSequence> hullCs = convexHull->getConvexHull()->getCoordinates();

	//geos::algorithm::ConvexHull* convexHull = new geos::algorithm::ConvexHull(polygon.get());
	//std::unique_ptr<geos::geom::CoordinateSequence> hullCs = polygon->getBoundary()->getCoordinates();// convexHull->getConvexHull()->getCoordinates();

#else
	// 创建多边形对象
	std::unique_ptr<geos::geom::Polygon> polygon = factory->createPolygon(std::move(points));
	// 计算凸包
	std::unique_ptr<geos::geom::Geometry> convexHull = polygon->convexHull();
	const std::unique_ptr<geos::geom::CoordinateSequence> hullCs = convexHull->getCoordinates();
#endif
	osg::ref_ptr<osg::Vec3Array>  projection_vertices_ret = new osg::Vec3Array;
	for (size_t i = 0; i < hullCs->size(); ++i) {
		const geos::geom::Coordinate& coord = (*hullCs)[i];
		projection_vertices_ret->push_back(osg::Vec3f(coord.x, coord.y, coord.z));
	}

	//osg::ref_ptr<osg::Vec3Array> ret = deal_outline(projection_vertices_ret);
	//auto geo = DrawFunc::createGraphical(E_MODEL_TYPE_PROJECTION, DrawFunc::getModelId(pNodeInstance->getNode()) + "PROJECTION", projection_vertices_ret, color, MVP);


	osg::ref_ptr<osg::Vec3Array> vertices = new osg::Vec3Array;
	bool ret = deal_outline(pNodeInstance, xMin - 1, xMax + 1, yMin - 1, yMax + 1, zMin - 1, zMax + 1, vertices);
#endif

	auto geo = DrawFunc::createGraphical(E_MODEL_TYPE_PROJECTION, DrawFunc::getModelId(pNodeInstance->getNode()) + "PROJECTION", vertices, color);
	getProjectRoot()->addChild(geo);
	//osg::ref_ptr<osg::Vec4Array> color2 = new osg::Vec4Array;
	//color2->push_back(osg::Vec4f(30 / 255.0f, 30 / 255.0f, 30 / 255.0f, 1));
	//auto geo2 = DrawFunc::createGraphical(E_MODEL_TYPE_PROJECTION, DrawFunc::getModelId(pNodeInstance->getNode()) + "PROJECTION", verticesun, color2, MVP);
	//getProjectRoot()->addChild(geo2);

}
#else

void NodeInstance::refreshProjection()
{
	osg::Matrix matrixResult = m_projectMatrix;
#if 1
	auto refreshHexpolygonProjection = [&](hexpolygonStruct & hexpolygon){		
		if (hexpolygon._vertices_origin)
		{
			for (int j = 0; j < hexpolygon._vertices_origin->size(); j++)
			{
				osg::Vec3f pt = hexpolygon._vertices_origin->at(j);
				pt = pt * matrixResult;
				osg::Vec3f projectpt = pt;
				projectpt = dealProjection(pt);
				hexpolygon._vertices->at(j) = projectpt;
			}
		}

        if(hexpolygon._Node)
        {
            osg::ref_ptr<osg::Geometry> geom = dynamic_cast<osg::Geometry*>(hexpolygon._Node->getChild(0)->asGroup()->getChild(0)->asGroup()->getChild(0)->asDrawable());
            if (geom)
            {
                ////// 更新 Geometry 的显示列表
                geom->dirtyGLObjects();
            }
        }
	};
	refreshHexpolygonProjection(m_projectionGeoData.ptsNode);
	refreshHexpolygonProjection(m_projectionGeoData.boundaryNode);
	refreshHexpolygonProjection(m_projectionGeoData.centerNode);
	for (int i = 0; i < m_projectionGeoData.m_hexNodegeo.size(); i++)
	{
		refreshHexpolygonProjection(m_projectionGeoData.m_hexNodegeo.at(i));
	}
#else
	getProjectionRoot()->removeChild(0, getProjectionRoot()->getNumChildren());

	////////////////////////////////////////////////////////////////////////////////////////
	osg::ref_ptr<osg::Vec3Array> tmp_projection_boundary_vertices = new osg::Vec3Array;
	for (int j = 0; j < m_projectionGeoData.boundaryNode._vertices_origin->size(); j++)
	{
		osg::Vec3f pt = m_projectionGeoData.boundaryNode._vertices_origin->at(j) * matrixResult;
		osg::Vec3f projectpt = pt;
		if (mode == 2)
		{
			projectpt = dealProjection(pt);
		}
		tmp_projection_boundary_vertices->push_back(projectpt);
	}
	osg::ref_ptr<osg::Vec4Array> color = new osg::Vec4Array();
	color->push_back(osg::Vec4(0, 1, 1, 1));
	auto geo = DrawFunc::createGraphical(E_MODEL_TYPE_PROJECTION, DrawFunc::getModelId(this->getNode()) + "PROJECTION", tmp_projection_boundary_vertices, color, osg::PrimitiveSet::LINE_STRIP);
	getProjectionRoot()->addChild(geo);
	////////////////////////////////////////////////////////////////////////////////////////
	osg::ref_ptr<osg::Vec3Array> verticescenter = new osg::Vec3Array;

	for (int j = 0; j < m_projectionGeoData.centerNode._vertices_origin->size(); j++)
	{
		osg::Vec3f pt = m_projectionGeoData.centerNode._vertices_origin->at(j) * matrixResult;
		osg::Vec3f projectpt = pt;
		if (mode == 2)
		{
			projectpt = dealProjection(pt);
		}
		verticescenter->push_back(projectpt);
	}
	osg::ref_ptr<osg::Vec4Array> ccolor = new osg::Vec4Array;
	ccolor->push_back(osg::Vec4(1.0, 0.0, 0.0, 1.0));
	auto geo1 = DrawFunc::createGraphical(E_MODEL_TYPE_PROJECTION, DrawFunc::getModelId(this->getNode()) + "PROJECTION", verticescenter, ccolor, osg::PrimitiveSet::POINTS);
	getProjectionRoot()->addChild(geo1);
	////////////////////////////////////////////////////////////////////////////////////////
	for (int i = 0; i < m_projectionGeoData.m_hexNodegeo.size(); i++)
	{
		hexpolygonStruct & hexstruct = m_projectionGeoData.m_hexNodegeo[i];
		osg::ref_ptr<osg::Vec3Array> verticeshex = new osg::Vec3Array;
		for (int v = 0; v < hexstruct._vertices_origin->size(); v++)
		{
			osg::Vec3f pthex = hexstruct._vertices_origin->at(v);
			pthex = pthex * matrixResult;
			osg::Vec3f projectpthex = pthex;
			if (mode == 2)
			{
				projectpthex = dealProjection(pthex);
			}
			verticeshex->push_back(projectpthex);
		}
		osg::ref_ptr<osg::Vec4Array> ccolor2 = new osg::Vec4Array;
		ccolor2->push_back(osg::Vec4(0.0, 0.0, 1.0, 1.0));
		auto geo3 = DrawFunc::createGraphical(E_MODEL_TYPE_PROJECTION, DrawFunc::getModelId(this->getNode()) + "PROJECTION", verticeshex, ccolor2, osg::PrimitiveSet::POLYGON);
		getProjectionRoot()->addChild(geo3);
	}
#endif
}



#define CALC_NUM (50)
void NodeInstance::deal_outline(osg::ref_ptr<NodeInstance> pNodeInstance, osg::ref_ptr<osg::Vec3Array> vertices_boundary, osg::ref_ptr<osg::Vec3Array> vertices_pts)
{
	boundaryInfo bdinfo = pNodeInstance->getModelBoundry();
	int inum = CALC_NUM;
	float x_Increment = bdinfo.x_range / inum;
	float y_Increment = bdinfo.y_range / inum;
	float x_val = 0.0;
	float y_val = 0.0;
	osgUtil::IntersectionVisitor iv;

	std::vector<outline_vertex> intersector_vertices;
	osg::Vec3f start_pt(x_val, y_val, bdinfo.zMin);
	osg::Vec3f end_pt(x_val, y_val, bdinfo.zMax);

	for (int i = 0; i < inum; i++)
	{
		x_val = bdinfo.xMin + i * x_Increment;
		for (int j = 0; j < inum; j++)
		{
			y_val = bdinfo.yMin + j * y_Increment;

			start_pt = osg::Vec3f(x_val, y_val, bdinfo.zMin);
			end_pt = osg::Vec3f(x_val, y_val, bdinfo.zMax);

			// 创建一个射线相交测试器
			osg::ref_ptr<osgUtil::LineSegmentIntersector> intersector = new osgUtil::LineSegmentIntersector(start_pt, end_pt);
			iv.setIntersector(intersector);
			// 执行相交测试
			pNodeInstance->accept(iv);
			if (intersector->containsIntersections())
			{
				//osgUtil::LineSegmentIntersector::Intersection result = intersector->getFirstIntersection();
				//osg::Vec3 intersectionPoint = result.getWorldIntersectPoint();

				intersector_vertices.push_back(outline_vertex(x_val, y_val, true));
				vertices_pts->push_back(osg::Vec3f(x_val, y_val, 0));
			}
			else
			{
				intersector_vertices.push_back(outline_vertex(x_val, y_val, false));
				//				std::cout << "No intersection detected." << std::endl;
//				verticesun->push_back(osg::Vec3f(x_val, y_val, 0));
			}
		}
	}

#ifndef USING_BOUNDARY
	for (int i = 0; i < inum - 1; i++) {
		for (int j = 0; j < inum - 1; j++) {
			// 获取四个顶点的数值
			outline_vertex topLeft = intersector_vertices[i * inum + j];
			outline_vertex topRight = intersector_vertices[i * inum + j + 1];
			outline_vertex bottomLeft = intersector_vertices[(i + 1) * inum + j];
			outline_vertex bottomRight = intersector_vertices[(i + 1) * inum + j + 1];
			// 对四个顶点进行分类
			int type = 0;
			if (topLeft.m_bIntersect) type |= 1;
			if (topRight.m_bIntersect) type |= 2;
			if (bottomLeft.m_bIntersect) type |= 4;
			if (bottomRight.m_bIntersect) type |= 8;
			// 根据分类情况计算等值线交点
			switch (type) {
			case 1:
			case 14:
				vertices_boundary->push_back(osg::Vec3f(topLeft.pos.x() + (topRight.pos.x() - topLeft.pos.x()) / 2,
					topLeft.pos.y() + (bottomLeft.pos.y() - topLeft.pos.y()) / 2,
					0));
				break;
			case 2:
			case 13:
				vertices_boundary->push_back(osg::Vec3f(topLeft.pos.x() + (topRight.pos.x() - topLeft.pos.x()) / 2,
					topLeft.pos.y() + (bottomLeft.pos.y() - topLeft.pos.y()) / 2,
					0));

				break;
			case 4:
			case 11:
				vertices_boundary->push_back(osg::Vec3f(topLeft.pos.x() + (topRight.pos.x() - topLeft.pos.x()) / 2,
					topLeft.pos.y() + (bottomLeft.pos.y() - topLeft.pos.y()) / 2,
					0));

				break;
			case 8:
			case 7:
				vertices_boundary->push_back(osg::Vec3f(topLeft.pos.x() + (topRight.pos.x() - topLeft.pos.x()) / 2,
					topLeft.pos.y() + (bottomLeft.pos.y() - topLeft.pos.y()) / 2,
					0));

				break;
			case 3:
			case 12:
				vertices_boundary->push_back(osg::Vec3f(topLeft.pos.x() + (topRight.pos.x() - topLeft.pos.x()) / 2,
					topLeft.pos.y() + (bottomLeft.pos.y() - topLeft.pos.y()) / 2,
					0));

				break;
			case 6:
			case 9:
				vertices_boundary->push_back(osg::Vec3f(topLeft.pos.x() + (topRight.pos.x() - topLeft.pos.x()) / 2,
					topLeft.pos.y() + (bottomLeft.pos.y() - topLeft.pos.y()) / 2,
					0));

				break;
			case 5:
			case 10:
				vertices_boundary->push_back(osg::Vec3f(topLeft.pos.x() + (topRight.pos.x() - topLeft.pos.x()) / 2,
					topLeft.pos.y() + (bottomLeft.pos.y() - topLeft.pos.y()) / 2,
					0));

				break;
			default:
				break;
			}
		}
	}
#else
	int rows = inum;
	int cols = inum;
	squareIndex* square;
	bool bFind = false;
	for (int i = 0; i < rows - 1; i++) {
		for (int j = 0; j < cols - 1; j++) {
			// 获取四个顶点的数值
			outline_vertex topLeft = intersector_vertices[i * cols + j];
			outline_vertex topRight = intersector_vertices[i * cols + j + 1];
			outline_vertex bottomLeft = intersector_vertices[(i + 1) * cols + j];
			outline_vertex bottomRight = intersector_vertices[(i + 1) * cols + j + 1];
			// 对四个顶点进行分类
			int type = 0;
			if (topLeft.m_bIntersect) type |= 1;
			if (topRight.m_bIntersect) type |= 2;
			if (bottomLeft.m_bIntersect) type |= 4;
			if (bottomRight.m_bIntersect) type |= 8;

			if (type != 0 && type != 15)
			{
				square = new squareIndex(&intersector_vertices, i * cols + j, i * cols + j + 1, (i + 1) * cols + j, (i + 1) * cols + j + 1, rows, cols);
				bFind = true;
				break;
			}
		}
		if (bFind)
		{
			break;
		}
	}

	std::vector<squareIndex*> ret;

	squareIndex* deal_square = square;
	int loopback;
	squareIndex::DEAL_TYPE dealtype = deal_square->deal_Intersector(ret, loopback);

	bool bRet = dealtype == squareIndex::DEAL_TYPE_TRUE ? true : false;
	squareIndex::E_NEXT_TYPE lastcurrenttype = squareIndex::E_NEXT_TYPE_NULL;
	squareIndex::E_NEXT_TYPE parentcurrenttype;
	squareIndex* nextnode;
	while (bRet)
	{
		bRet = deal_square->deal_next(ret, lastcurrenttype, parentcurrenttype, nextnode);
		if (bRet)
		{
			lastcurrenttype = parentcurrenttype;
			deal_square = nextnode;
			if (deal_square == square)
			{
				bRet = false;
			}
		}
	}

	for (squareIndex*& item : ret)
	{
		vertices_boundary->push_back(item->pos);
		delete item;
	}
#endif

}

float NodeInstance::getOriginRadius()
{
	return m_originradius;
}

float NodeInstance::getScaleFactor()
{
	return m_scaleFactor;
}

osg::ref_ptr<osg::Vec3Array> NodeInstance::getHexCenterVertices()
{
    return m_projectionGeoData.centerNode._vertices;
}

int NodeInstance::getHexCenterVerticesRes()
{
    return m_projectionGeoData.centerNode.res;
}

#endif
