#include "SceneData.h"
#include <QtCore/QDebug>
#include <QtCore/QMap>
#include <QtCore/QFileInfo>
#include <QtCore/QDir>
#include <osgFX/Scribe>
#include <osg/Switch>
#include <osgDB/ReadFile>
#include <osg/MatrixTransform>
#include <osg/Multisample>
#include <QCoreApplication>

#include <osgDB/ReadFile>
#include <osgFX/Outline>
#include <osg/ShapeDrawable>    // osg::ShapeDrawable
#include <osgText/Text>
#include <osg/MatrixTransform>
#include <osg/BlendColor>
#include <osg/BlendFunc>
#include <osg/PolygonMode>
#include <osg/PolygonOffset>
#include <osg/Math>
#include <osgText/Font>

#include "NodeInstance.h"

#ifdef Q_OS_WIN32
#include <windows.h>
#endif

#include <osgEarth/MapNode>
#include <osgEarthUtil/EarthManipulator>
#include <osgEarthAnnotation/PlaceNode>
#include <osgEarthUtil/RTTPicker>
#include <osgEarthUtil/AutoClipPlaneHandler>
#include <osg/ShapeDrawable>
#include <osg/OcclusionQueryNode>

#include "QtOsgWidget.h"
#include "CommFunc.h"

#define MODEL_START_INDEX (3)

#define ROOTNODE_NAME "root"
#define ROOTNODE_TRANS_NAME "root_trans"
#define ROOTNODE_ARROW_NAME "tips_groups"
#define ROOTNODE_TEXT_NAME "texts_groups"

#define DISPLAY_MODEL_TYPE "MODEL_TYPE"
#define DISPLAY_MODEL_NAME "MODEL_NAME"
#define DISPLAY_NODE_NAME "NODE_NAME"

#define DISPLAY_COORDINATE_MODEL_NAME "COORDINATE_MODEL_NAME"
#define DISPLAY_COORDINATE_NODE_NAME "COORDINATE_NODE_NAME"

SceneData::SceneData(E_SCENEDATA_TYPE _scenedata_type, OSGHandler* _pOSGHandler,QtOSGWidget *pQtOSGWidget)
    :m_pOSGHandler(_pOSGHandler),
    m_scenedata_type(_scenedata_type),
    m_pQtOSGWidget(pQtOSGWidget)
{

}

SceneData::~SceneData()
{

}

void SceneData::clearAllModel()
{
    this->getNodeRoot()->removeChildren(0, this->getNodeRoot()->getNumChildren());
}

void SceneData::initRootNode()
{
    m_noderoot = new osg::Switch;
    osg::StateSet* rootStateSet = new osg::StateSet;
    m_noderoot->setStateSet(rootStateSet);
    m_noderoot->setName(ROOTNODE_NAME);
    m_noderoot->setDataVariance(osg::Object::DYNAMIC);

    osg::Multisample* pms=new osg::Multisample;
    pms->setSampleCoverage(1,true);
    m_noderoot->getOrCreateStateSet()->setAttributeAndModes(pms,osg::StateAttribute::ON);

    QString path =  QCoreApplication::applicationDirPath()+QString::fromStdString(fontspath);
    m_font = osgText::readFontFile(path.toStdString());

    switch(m_scenedata_type)
    {
    case E_SCENEDATA_TYPE_MODEL:
    case E_SCENEDATA_TYPE_MODEL2:
    {
#if 1
        m_oqn = new osg::OcclusionQueryNode;
        //    m_oqn->setQueriesEnabled(true);
        //    m_oqn->setQueryFrameCount(10); // 设置查询帧数

        m_oqn->addChild(m_noderoot);
        m_root =  new osg::Switch;
        m_root->addChild(m_oqn);
#else
        auto _oqn = new osg::Group;

        _oqn->addChild(m_noderoot);
        m_root =  new osg::Switch;
        m_root->addChild(_oqn);
#endif
    }break;
    case E_SCENEDATA_TYPE_MAP:
    {
        m_root =  new osg::Switch;
        m_root->addChild(m_noderoot);
    }break;
    default:break;
    }
}


void SceneData::addNode(osg::ref_ptr<osg::Node> child)
{
    switch(m_scenedata_type)
    {
    case E_SCENEDATA_TYPE_MODEL:
    case E_SCENEDATA_TYPE_MODEL2:
    {
        if(m_noderoot && m_noderoot->getChild(0))
        {
            m_noderoot->getChild(0)->asGroup()->addChild(child);
        }
    }break;
    case E_SCENEDATA_TYPE_MAP:
    {
        if(m_noderoot)
        {
            m_noderoot->asGroup()->addChild(child);
        }
    }break;
    default:break;
    }

}

void SceneData::updateCamera()
{

}

osg::Group * SceneData::getNodeRoot()
{
    return m_noderoot->asGroup();
}

osg::Group *SceneData::getTopRoot()
{
    return m_root->asGroup();
}

osg::Switch * SceneData::getNodeSwitchRoot()
{
    return m_noderoot->asSwitch();
}

void SceneData::setSwitchNodeVisiable(bool bVisiable)
{
    if (m_noderoot && m_noderoot->getNumChildren()>0)
    {
        m_noderoot->setValue(0, bVisiable);
	}
}


osg::ref_ptr <osgText::Font>& SceneData::getFont()
{
	return m_font;
}

void SceneData::switchSlot(uint64_t instanceid, uint64_t nodeid, bool bCheck)
{
}

void SceneData::selectSlot(uint64_t instanceid, uint64_t nodeid, bool bCheck,bool bMouseClick)
{
}

void SceneData::selectAxisSlot(uint64_t instanceId,E_MODEL_TYPE modetype, bool bCheck)
{

}

void SceneData::selectSectorSlot(uint64_t instanceId, E_MODEL_TYPE modetype)
{
}

bool SceneData::isSelectNode()
{
    return false;
}

void SceneData::showBoundingBox(osg::ref_ptr<osg::Node> node)
{

}

void SceneData::dealNodeTrans(osg::ref_ptr<osg::Node> node, const osg::Matrixd &matrixTmp, int mode)
{

}

void SceneData::addModelNode(const QString &modelpath,const QModelIndex& index, bool bLoad)
{

}

void SceneData::clearModel()
{
}
void SceneData::clearField(uint64_t id)
{
}
void SceneData::clearSensing(uint64_t fieldid, uint64_t sensingid)
{
}

void SceneData::addField(uint64_t id, float yawAngle, float yawFlareAngle, float pitchAngle, float pitchFlareAngle)
{

}




void SceneData::addSensing(uint64_t fieldid, uint64_t sensingid, float yawAngle, float yawFlareAngle, float pitchAngle, float pitchFlareAngle)
{

}

void SceneData::updateField(uint64_t fieldid, osg::Vec3 trans)
{

}

void SceneData::updateSensing(uint64_t sensingid, float yawAngle, float yawFlareAngle, float pitchAngle, float pitchFlareAngle)
{

}

void SceneData::updateSensingRadius(uint64_t sensingid, float radius)
{

}

void SceneData::setCoordianteGroupVisiable(bool bVisiable, const osg::Matrix &matrixTmp, osg::ref_ptr<osg::Node> node, E_COORDIANT_TYPE coordiantType)
{

}

void SceneData::adjustFieldAxis(uint64_t instanceId, E_MODEL_TYPE modetype, E_MODEL_TYPE transmodetype, float ix, float iy)
{

}

void SceneData::updateFieldAxis(uint64_t instanceId, E_MODEL_TYPE modetype)
{

}

void SceneData::addPoi(uint64_t poiid, const QString& poiname, float x /*= 0*/, float y /*= 45*/, float z /*= 0*/)
{

}

void SceneData::updatePoi(uint64_t poiid, float x /*= 0*/, float y /*= 45*/, float z /*= 0*/)
{

}

void SceneData::clearPoi(uint64_t poiid)
{

}

bool SceneData::isRotateDraggerActive()
{
	return false;
}

bool SceneData::isTranslateDraggerActive()
{
	return false;
}

bool SceneData::isDraggerActive()
{
	return isTranslateDraggerActive() | isRotateDraggerActive();
}

void SceneData::updateNodeProjection(osg::ref_ptr<osg::Node> node, int mode)
{

}

void SceneData::updateNodeInfo(osg::ref_ptr<osg::Node> node, int mode, const osg::Matrix &matrixResultComplate)
{
    updateOpreateNodeInfo(node, mode, matrixResultComplate);
}

void SceneData::updateViewPoint(const double &lon, const double &lat, const double &z, const double &heading, const double &pitch, const double &range)
{

}

void SceneData::PickNodePointCallBack(const tagCallBackParams &_tagCallBackParams)
{
    if(m_pQtOSGWidget)
    {
        m_pQtOSGWidget->PickNodePointCallBack(_tagCallBackParams);
    }
}

//osg::ref_ptr<osg::Node> SceneData::getNode()
//{
//	return m_root->getChild(0)->asNode();
//}
//
//bool SceneData::getInitLoad() const
//{
//    return m_InitLoad;
//}

OSGHandler &OSGHandler::getInstance()
{
    static OSGHandler _OSGHandler;
    return _OSGHandler;
}

OSGHandler::OSGHandler()
{
    m_pSenceData = nullptr;
}

OSGHandler::~OSGHandler()
{
//    if (m_pSenceData)
//    {
//        delete m_pSenceData;
//        m_pSenceData = nullptr;
//    }
}

osgGA::EventQueue* OSGHandler::getEventQueue() const
{
    osgGA::EventQueue* eventQueue = m_pGraphicsWindow->getEventQueue();
    return eventQueue;
}
