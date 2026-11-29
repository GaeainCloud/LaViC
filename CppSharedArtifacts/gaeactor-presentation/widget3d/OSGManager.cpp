 #include "OSGManager.h"


#include <osgGA/TrackballManipulator>
#include <osgGA/StateSetManipulator>
#include <osgGA/KeySwitchMatrixManipulator>
#include <osgGA/CameraManipulator>
#include <osgViewer/ViewerEventHandlers>
#include <osgDB/ReadFile> 

#include <QTimer>
#include <osg/StateSet>
#include <osg/Multisample>
#include <osgGA/EventQueue>
#include <QApplication>
#include <osg/OcclusionQueryNode>

#include <OpenThreads/Thread>


#include "SceneData.h"
#include "MapSceneData.h"
#include "ModelSceneData.h"
#include "TravelManipulator.h"
#include "TravelManipulatorEx.h"

#include "UserPickEventHandler.h"
#include "UserCustomEventHandler.h"
#include "NodeStateCallBack.h"
#include "CommFunc.h"


OSGManager::OSGManager(E_OSG_TYPE show_type, QtOSGWidget *pQtOSGWidget)
	: m_pOSGHandler(nullptr) ,
    m_loadModelFinished(false),
    m_show_type(show_type)
{
    m_pOSGHandler = &OSGHandler::getInstance();

    switch (show_type) {
    case E_OSG_TYPE_MAP:
    {
        m_pOSGHandler->m_pSenceData = new MapSceneData(SceneData::E_SCENEDATA_TYPE_MAP, m_pOSGHandler,pQtOSGWidget);
    }
    break;
    case E_OSG_TYPE_MODEL:
    {
        m_pOSGHandler->m_pSenceData = new ModelSceneData(SceneData::E_SCENEDATA_TYPE_MODEL, m_pOSGHandler,pQtOSGWidget);
    }
    break;
    case E_OSG_TYPE_MODEL2:
    {
        m_pOSGHandler->m_pSenceData = new ModelSceneData(SceneData::E_SCENEDATA_TYPE_MODEL2,m_pOSGHandler,pQtOSGWidget);
    }
    break;
    default:
        break;
    }
	m_pOSGHandler->m_pSenceData->initRootNode();
}

OSGManager::~OSGManager()
{
//    if (m_pOSGHandler)
//    {
//        delete m_pOSGHandler;
//        m_pOSGHandler = nullptr;
//    }
}

ModelSceneData *OSGManager::getModelSenceData()
{
    ModelSceneData * pModelSceneData = nullptr;
    if((m_show_type == E_OSG_TYPE_MODEL) ||
        (m_show_type == E_OSG_TYPE_MODEL2))
    {
        pModelSceneData = dynamic_cast<ModelSceneData*>(m_pOSGHandler->m_pSenceData);
    }
    return pModelSceneData;
}

MapSceneData *OSGManager::getMapSenceData()
{
    MapSceneData * pMapSceneData = nullptr;
    if(m_show_type == E_OSG_TYPE_MAP)
    {
        pMapSceneData = dynamic_cast<MapSceneData*>(m_pOSGHandler->m_pSenceData);
    }
    return pMapSceneData;
}



OSGHandler* OSGManager::getOsgHandler()
{
	return m_pOSGHandler;
}

osg::ref_ptr<osgViewer::GraphicsWindow> OSGManager::getWindow()
{
	return m_pOSGHandler->m_pGraphicsWindow;
}

#define VIEW_ONLY
void OSGManager::initOSG(int x, int y, int w, int h, const std::string& name , bool windowDecoration )
{
    osgDB::Registry::instance()->addFileExtensionAlias("glb", "gltf");
	m_pOSGHandler->m_pViewer = new osgViewer::Viewer;
	m_pOSGHandler->m_pViewer->setKeyEventSetsDone(0);
    m_pOSGHandler->m_pViewer->setThreadingModel(osgViewer::ViewerBase::SingleThreaded);
//    m_pOSGHandler->m_pViewer->setThreadingModel(osgViewer::ViewerBase::CullDrawThreadPerContext);

    m_pOSGHandler->m_pCamera = new osg::Camera;
//    osg::ref_ptr< osg::DisplaySettings > ds = new osg::DisplaySettings;
//    ds->setNumMultiSamples(16);
//    m_pOSGHandler->m_pCamera->setDisplaySettings(ds.get());
//    osg::DisplaySettings* ds = osg::DisplaySettings::instance().get();
//    ds->setNumMultiSamples(16);
    osg::DisplaySettings::instance()->setNumMultiSamples(16);
#if 0
    osg::ref_ptr<osg::GraphicsContext::Traits> traits = new osg::GraphicsContext::Traits;
    traits->x = 0;
    traits->y = 0;
    traits->width = w;
    traits->height = h;

    //支持窗口扩展，默认是不支持的
    traits->windowDecoration = true;
    //支持双缓存，默认不支持
    traits->doubleBuffer = true;
    traits->sharedContext = 0;
    traits->red = 8;
    traits->blue = 8;
    traits->green = 8;
    //支持alpha，默认不支持为0，这里改为支持，使截出来的图片具有alpha值
    traits->alpha = 8;//采样倍数
    traits->samples = 16;
    traits->sampleBuffers = 1;
//    osg::ref_ptr<osg::GraphicsContext> gc = osg::GraphicsContext::createGraphicsContext(traits.get());
    m_pOSGHandler->m_pGraphicsWindow = new osgViewer::GraphicsWindowEmbedded(traits);
#else
	osg::ref_ptr<osg::GraphicsContext::Traits> traits = new osg::GraphicsContext::Traits;
	traits->windowName = name;
	traits->windowDecoration = windowDecoration;
	traits->x = x;
	traits->y = y;
	traits->width = w;
	traits->height = h;
    traits->red = 8;
    traits->green = 8;
    traits->blue = 8;
    traits->alpha = 8;
	traits->doubleBuffer = true;
    traits->samples = 8;
    traits->alpha = osg::DisplaySettings::instance()->getMinimumNumAlphaBits();
    traits->stencil = osg::DisplaySettings::instance()->getMinimumNumStencilBits();
    traits->sampleBuffers = osg::DisplaySettings::instance()->getMultiSamples();
//    traits->sampleBuffers = 1;
//    osg::DisplaySettings::instance()->setNumMultiSamples(16);
    m_pOSGHandler->m_pGraphicsWindow = new osgViewer::GraphicsWindowEmbedded(traits);
#endif

    double zNear = 1.0f; // 近裁剪面距离
    double zFar = 1000.0f; // 远裁剪面距离
    switch (m_show_type) {
    case E_OSG_TYPE_MAP:
    {
        m_pOSGHandler->m_pCamera->setClearColor(osg::Vec4(0, 0, 0, 1.0));
    }
    break;
    case E_OSG_TYPE_MODEL:
    {
        m_pOSGHandler->m_pCamera->setClearColor(osg::Vec4(0.219f, 0.219f, 0.219f, 0.5f));

        zNear = 0.001f; // 近裁剪面距离
        zFar = 2000.0f; // 远裁剪面距离
	}
    break;
    case E_OSG_TYPE_MODEL2:
    {
        m_pOSGHandler->m_pCamera->setClearColor(osg::Vec4(0.0f, 0.0f, 0.0f, 0.5f));

//        zNear = 0.00000000001f; // 近裁剪面距离
//        zFar = 100000000.0f; // 远裁剪面距离

        zNear = 0.1f; // 近裁剪面距离
        zFar = USING_SCALE_1000*100; // 远裁剪面距离


        m_pOSGHandler->m_pCamera->setUpdateCallback(new CameraStateCallBack(m_pOSGHandler));
        m_pOSGHandler->m_pCamera->setComputeNearFarMode(osg::CullSettings::DO_NOT_COMPUTE_NEAR_FAR);
    }
    break;
    default:
        break;
    }

    // 添加统计信息显示
    m_pOSGHandler->m_pViewer->addEventHandler(new osgViewer::StatsHandler());

    m_pOSGHandler->m_pCamera->setViewport(new osg::Viewport(0, 0, traits->width, traits->height));


    m_pOSGHandler->m_pCamera->setProjectionMatrixAsPerspective(30.0f, static_cast<double>(traits->width) / static_cast<double>(traits->height), zNear, zFar);
    m_pOSGHandler->m_pCamera->setGraphicsContext(m_pOSGHandler->m_pGraphicsWindow);


    m_pOSGHandler->m_pViewer->setCamera(m_pOSGHandler->m_pCamera);
    osgUtil::Optimizer optimzer;
    optimzer.optimize(m_pOSGHandler->m_pSenceData->getTopRoot(),osgUtil::Optimizer::MERGE_GEOMETRY | osgUtil::Optimizer::SPATIALIZE_GROUPS | osgUtil::Optimizer::COMBINE_ADJACENT_LODS | osgUtil::Optimizer::SHARE_DUPLICATE_STATE);
    m_pOSGHandler->m_pViewer->setSceneData(m_pOSGHandler->m_pSenceData->getTopRoot());

    //m_pOSGHandler->m_pGraphicsWindow->getEventQueue()->syncWindowRectangleWithGraphicsContext();

    switch (m_show_type) {
    case E_OSG_TYPE_MAP:
    {
        // add the state manipulator
        m_pOSGHandler->m_pViewer->addEventHandler(new osgGA::StateSetManipulator(m_pOSGHandler->m_pCamera->getOrCreateStateSet()));
        // add the thread model handler
        m_pOSGHandler->m_pViewer->addEventHandler(new osgViewer::ThreadingHandler);
        // add the window size toggle handler
        m_pOSGHandler->m_pViewer->addEventHandler(new osgViewer::WindowSizeHandler);
        // add the stats handler
        m_pOSGHandler->m_pViewer->addEventHandler(new osgViewer::StatsHandler);
        // add the help handler
        m_pOSGHandler->m_pViewer->addEventHandler(new osgViewer::HelpHandler);
        // add the record camera path handler
        m_pOSGHandler->m_pViewer->addEventHandler(new osgViewer::RecordCameraPathHandler);
        // add the LOD Scale handler
        m_pOSGHandler->m_pViewer->addEventHandler(new osgViewer::LODScaleHandler);
        // add the screen capture handler
        m_pOSGHandler->m_pViewer->addEventHandler(new osgViewer::ScreenCaptureHandler);

        osg::ref_ptr<UserPickEventHandler> pUserPickEventHandler = new UserPickEventHandler(this);
        m_pOSGHandler->m_pUserPickEventHandler = pUserPickEventHandler.get();
        pUserPickEventHandler->setOSGHandler(m_pOSGHandler);
        connect(pUserPickEventHandler, &UserPickEventHandler::resetFocusNodeSignal, this, &OSGManager::resetFocusNodeSlot);
        m_pOSGHandler->m_pViewer->addEventHandler(pUserPickEventHandler.get());
    }
    break;
    case E_OSG_TYPE_MODEL:
    {
        osg::ref_ptr<TravelManipulator>manipulator = new TravelManipulator(false);

        manipulator->setAllowThrow(false);

        m_pOSGHandler->m_pViewer->setCameraManipulator(manipulator);
        // add the window size toggle handler
        m_pOSGHandler->m_pViewer->addEventHandler(new osgViewer::WindowSizeHandler);
        // add the stats handler
        m_pOSGHandler->m_pViewer->addEventHandler(new osgViewer::StatsHandler);


        osg::ref_ptr<UserPickEventHandler> pUserPickEventHandler = new UserPickEventHandler(this);
        m_pOSGHandler->m_pUserPickEventHandler = pUserPickEventHandler.get();
        pUserPickEventHandler->setOSGHandler(m_pOSGHandler);
        connect(pUserPickEventHandler, &UserPickEventHandler::resetFocusNodeSignal, this, &OSGManager::resetFocusNodeSlot);
        m_pOSGHandler->m_pViewer->addEventHandler(pUserPickEventHandler.get());
    }
    break;

    case E_OSG_TYPE_MODEL2:
    {
        osg::ref_ptr<TravelManipulatorEx>manipulator = new TravelManipulatorEx(m_pOSGHandler);
        manipulator->setAllowThrow(false);

        m_pOSGHandler->m_pViewer->setCameraManipulator(manipulator);

        m_pOSGHandler->m_pViewer->addEventHandler(new osgViewer::WindowSizeHandler);
        m_pOSGHandler->m_pViewer->addEventHandler(new osgViewer::StatsHandler);
        osg::ref_ptr<UserCustomEventHandler> pUserCustomEventHandler = new UserCustomEventHandler(manipulator, this);
        m_pOSGHandler->m_pUserCustomEventHandler = pUserCustomEventHandler.get();
        pUserCustomEventHandler->setOSGHandler(m_pOSGHandler);
        m_pOSGHandler->m_pViewer->addEventHandler(pUserCustomEventHandler.get());
//        stateSet->setMode(GL_CULL_FACE, osg::StateAttribute::ON);
//        stateSet->setMode(GL_CULL_FACE, osg::StateAttribute::ON | osg::StateAttribute::OVERRIDE);

        m_pOSGHandler->m_pSenceData->getTopRoot()->getOrCreateStateSet()->setAttributeAndModes(new osg::CullFace(osg::CullFace::BACK), osg::StateAttribute::ON);
    }
    break;
    default:
        break;
    }
    osg::ref_ptr<osg::Multisample> pms = new osg::Multisample();
    pms->setSampleCoverage(1,true);

    m_pOSGHandler->m_pSenceData->getTopRoot()->getOrCreateStateSet()->setAttributeAndModes(pms, osg::StateAttribute::ON);


    switch (m_show_type) {
    case E_OSG_TYPE_MAP:
    {
    }
    break;
    case E_OSG_TYPE_MODEL:
    case E_OSG_TYPE_MODEL2:
    {
        m_pOSGHandler->m_pSenceData->getTopRoot()->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
    }
    break;
    default:
        break;
    }

    m_pOSGHandler->m_pViewer->realize();

    switch (m_show_type) {
    case E_OSG_TYPE_MAP:
    {
    }
    break;
    case E_OSG_TYPE_MODEL:
    case E_OSG_TYPE_MODEL2:
    {
        m_pOSGHandler->m_pCamera->getGraphicsContext()->getState()->resetVertexAttributeAlias(false);//1
        m_pOSGHandler->m_pCamera->getGraphicsContext()->getState()->setUseModelViewAndProjectionUniforms(true);//2
        m_pOSGHandler->m_pCamera->getGraphicsContext()->getState()->setUseVertexAttributeAliasing(true);//3
    }
    break;
    default:
        break;
    }

    m_pOSGHandler->m_pSenceData->initDiplayNode();


    switch (m_show_type) {
    case E_OSG_TYPE_MAP:
    {
    }
    break;
    case E_OSG_TYPE_MODEL:
    case E_OSG_TYPE_MODEL2:
    {
        dispalyModelFocus();
    }
    break;
    default:
        break;
    }

}

void OSGManager::dispalyModelFocus()
{
    if(m_pOSGHandler)
    {
        moveCameraToFocusNode();
    }
}

void OSGManager::dispalyOriginFocus()
{
    if(m_pOSGHandler)
    {
        m_loadFinishedResult = 2;
        moveCameraFocusNode();
    }
}



void OSGManager::clearModel()
{
	osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_CLEARMODEL);
	m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::clearField(uint64_t fieldid)
{
	osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_CLEARFIELD);
    osg::ref_ptr<UserEventFieldSensingInfo> peventdata = new UserEventFieldSensingInfo();
    peventdata->m_fieldid = fieldid;
    timeInfo->peventdata = peventdata.get();
	m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::clearSensing(uint64_t fieldid, uint64_t sensingid)
{
	osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_CLEARSENSING);
    osg::ref_ptr<UserEventFieldSensingInfo> peventdata = new UserEventFieldSensingInfo();
    peventdata->m_fieldid = fieldid;
    peventdata->m_sensingid = sensingid;
    timeInfo->peventdata = peventdata.get();
	m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::addModelNode(const QString &modelpath,const QModelIndex& index, bool bLoad)
{
	osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_ADDMODEL);
    osg::ref_ptr<UserEventAddModelInfo> peventdata = new UserEventAddModelInfo();
    peventdata->m_modelfilepath = modelpath;
    peventdata->m_modelindex = index;
    peventdata->m_bLoad = bLoad;
    timeInfo->peventdata = peventdata.get();
	m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::addField(uint64_t fieldid, float yawAngle, float yawFlareAngle, float pitchAngle, float pitchFlareAngle)
{
    osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_ADDFIELD);
    osg::ref_ptr<UserEventFieldSensingInfo> peventdata = new UserEventFieldSensingInfo();
    peventdata->m_fieldid = fieldid;
    peventdata->m_yawAngle = yawAngle;
    peventdata->m_yawFlareAngle = yawFlareAngle;
    peventdata->m_pitchAngle = pitchAngle;
    peventdata->m_pitchFlareAngle = pitchFlareAngle;
    timeInfo->peventdata = peventdata.get();
	m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::addSensing(uint64_t fieldid, uint64_t sensingid, float yawAngle, float yawFlareAngle, float pitchAngle, float pitchFlareAngle)
{
	osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_ADDSENSING);
    osg::ref_ptr<UserEventFieldSensingInfo> peventdata = new UserEventFieldSensingInfo();
    peventdata->m_fieldid = fieldid;
    peventdata->m_sensingid = sensingid;
    peventdata->m_yawAngle = yawAngle;
    peventdata->m_yawFlareAngle = yawFlareAngle;
    peventdata->m_pitchAngle = pitchAngle;
    peventdata->m_pitchFlareAngle = pitchFlareAngle;
    timeInfo->peventdata = peventdata.get();
	m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::addPoi(uint64_t poiid, const QString& poiname, float x /*= 0*/, float y /*= 45*/, float z /*= 0*/)
{
	osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_ADDPOI);
    osg::ref_ptr<UserEventPOIInfo> peventdata = new UserEventPOIInfo();
    peventdata->m_poiid = poiid;
    peventdata->m_poiname = poiname;
    peventdata->m_poix = x;
    peventdata->m_poiy = y;
    peventdata->m_poiz = z;
    timeInfo->peventdata = peventdata.get();
	m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::updatePoi(uint64_t poiid, float x /*= 0*/, float y /*= 45*/, float z /*= 0*/)
{
	osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_UPDATEPOI);
    osg::ref_ptr<UserEventPOIInfo> peventdata = new UserEventPOIInfo();
    peventdata->m_poiid = poiid;
    peventdata->m_poix = x;
    peventdata->m_poiy = y;
    peventdata->m_poiz = z;
    timeInfo->peventdata = peventdata.get();
	m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::clearPoi(uint64_t poiid)
{
	osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_CLEARPOI);
    osg::ref_ptr<UserEventPOIInfo> peventdata = new UserEventPOIInfo();
    peventdata->m_poiid = poiid;
    timeInfo->peventdata = peventdata.get();
	m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::updateField(uint64_t fieldid, osg::Vec3 trans)
{
	osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_UPDATEFIELD);
    osg::ref_ptr<UserEventFieldSensingInfo> peventdata = new UserEventFieldSensingInfo();
    peventdata->m_fieldid = fieldid;
    peventdata->m_trans = trans;

    timeInfo->peventdata = peventdata.get();
	m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::updateSensing(uint64_t sensingid, float yawAngle, float yawFlareAngle, float pitchAngle, float pitchFlareAngle)
{
	osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_UPDATESENSING);
    osg::ref_ptr<UserEventFieldSensingInfo> peventdata = new UserEventFieldSensingInfo();
    peventdata->m_sensingid = sensingid;

    peventdata->m_yawAngle = yawAngle;
    peventdata->m_yawFlareAngle = yawFlareAngle;
    peventdata->m_pitchAngle = pitchAngle;
    peventdata->m_pitchFlareAngle = pitchFlareAngle;

    timeInfo->peventdata = peventdata.get();
	m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::updateSensingRadius(uint64_t sensingid, float radius)
{
	osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_UPDATESENSING_RADIUS);

    osg::ref_ptr<UserEventFieldSensingInfo> peventdata = new UserEventFieldSensingInfo();
    peventdata->m_sensingid = sensingid;
    peventdata->m_radius = radius;

    timeInfo->peventdata = peventdata.get();
	m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::updateModelMode(E_MODEL_MODE _eModel_mode)
{
    osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_CHANGE_MODEL_MODE);

    osg::ref_ptr<UserEventUpdateModelModeInfo> peventdata = new UserEventUpdateModelModeInfo();
    peventdata->m_eModel_mode = _eModel_mode;

    timeInfo->peventdata = peventdata.get();
    m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::updateViewPoint(const double &lon, const double &lat, const double &z, const double &heading, const double &pitch, const double &range)
{
    if (m_pOSGHandler && m_pOSGHandler->m_pSenceData)
    {
        m_pOSGHandler->m_pSenceData->updateViewPoint(lon,lat, z, heading, pitch, range);
    }
}

double OSGManager::getPositionElevation(double lon, double lat)
{
    if (m_show_type == OSGManager::E_OSG_TYPE_MAP)
    {
        MapSceneData* pMapSceneData = nullptr;
        pMapSceneData = dynamic_cast<MapSceneData*>(m_pOSGHandler->m_pSenceData);

        if(pMapSceneData)
        {
            return pMapSceneData->getPositionElevation(lon,lat);
        }
    }
    return 0.0;
}

void OSGManager::focusNode(const std::string &planetname)
{
    osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_SELECTMODEL);
    osg::ref_ptr<UserEventFocusNode> peventdata = new UserEventFocusNode();
    peventdata->m_focusNode = planetname;

    timeInfo->peventdata = peventdata.get();
    m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::focusPoint(const osg::Vec3d &pt, const double &r)
{
    osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_FOCUSPOINT);
    osg::ref_ptr<UserEventFocusNode> peventdata = new UserEventFocusNode();
    peventdata->m_pt = pt;
    peventdata->r = r;
    timeInfo->peventdata = peventdata.get();
    m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::nodeUpdateLines(osg::ref_ptr<osg::Node> pNode, std::vector<tagGeodeParams> &&geodeparams)
{
    osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_UPDATELINE);
    osg::ref_ptr<UserEventUpdateLineNode> peventdata = new UserEventUpdateLineNode();
    peventdata->pNode = pNode;
    peventdata->geodeparams = std::move(geodeparams);
    timeInfo->peventdata = peventdata.get();
    m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::nodeUpdateGrids(osg::ref_ptr<osg::Node> pPremeshNode,osg::ref_ptr<osg::Node> pIndexNode, int e_grid_type, std::vector<tagGenrateGridParams> &&_tagGeodeParams)
{
    osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_UPDATEGRID);
    osg::ref_ptr<UserEventUpdateLineNode> peventdata = new UserEventUpdateLineNode();
    peventdata->pPremeshNode = pPremeshNode;
    peventdata->pIndexNode = pIndexNode;
    peventdata->e_grid_type = e_grid_type;
    peventdata->m_tagGeodeParams = std::move(_tagGeodeParams);
    timeInfo->peventdata = peventdata.get();
    m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::nodeAppendLines(osg::ref_ptr<osg::Node> pNode, std::vector<tagGeodeParams> &&geodeparams)
{
    osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_APPENDLINE);
    osg::ref_ptr<UserEventUpdateLineNode> peventdata = new UserEventUpdateLineNode();
    peventdata->pNode = pNode;
    peventdata->geodeparams = std::move(geodeparams);
    timeInfo->peventdata = peventdata.get();
    m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}


void OSGManager::removeLines(osg::ref_ptr<osg::Node> pNode, unsigned int pos, unsigned int numChildrenToRemove)
{
    osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_REMOVELINE);
    osg::ref_ptr<UserEventUpdateLineNode> peventdata = new UserEventUpdateLineNode();
    peventdata->pNode = pNode;
    peventdata->pos = pos;
    peventdata->numChildrenToRemove = numChildrenToRemove;
    timeInfo->peventdata = peventdata.get();
    m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::nodeAppendLinesGeode(osg::ref_ptr<osg::Node> pNode, std::vector<tagGeodeParams> &&geodeparams)
{
    osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_APPENDLINEGEODE);
    osg::ref_ptr<UserEventUpdateLineNode> peventdata = new UserEventUpdateLineNode();
    peventdata->pNode = pNode;
    peventdata->geodeparams = std::move(geodeparams);
    timeInfo->peventdata = peventdata.get();
    m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::nodeTransformation(osg::ref_ptr<osg::Node> pNode, E_TRANSFORM_TYPE eType, const osg::Vec3d &params)
{
    osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_TRANSFORMNODE);
    osg::ref_ptr<UserEventUpdateLineNode> peventdata = new UserEventUpdateLineNode();
    peventdata->pNode = pNode;
    peventdata->eType = eType;
    peventdata->params = params;
    timeInfo->peventdata = peventdata.get();
    m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::updateOrbitLines(osg::ref_ptr<osg::Node> pNode, std::vector<tagGeodeParams> &&geodeparams)
{
    osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_UPDATEORBITLINE);
    osg::ref_ptr<UserEventUpdateLineNode> peventdata = new UserEventUpdateLineNode();
    peventdata->pNode = pNode;
    peventdata->geodeparams = std::move(geodeparams);
    timeInfo->peventdata = peventdata.get();
    m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::nodeAppendText(osg::ref_ptr<osg::Node> pNode, const std::string &name, const std::string &text, const osg::Vec4 &color, float fSize, const osg::Vec3 &position, bool bOutLine, osg::Vec4 outLineColor, float outLineSize, bool bRenderBin, bool bScale, bool bTransparent)
{
    osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_APPENDTEXT);
    osg::ref_ptr<UserEventUpdateLineNode> peventdata = new UserEventUpdateLineNode();
    peventdata->pNode = pNode;
    peventdata->name = name;
    peventdata->textposition = position;
    peventdata->textshowContent = text;
    peventdata->textcolor = color;
    peventdata->bOutLine = bOutLine;
    peventdata->outLineColor = outLineColor;
    peventdata->outLineSize = outLineSize;
    peventdata->textDescSize = fSize;
    peventdata->textbRenderBin = bRenderBin;
    peventdata->textbScale = bScale;
    peventdata->textbTransparent = bTransparent;
    timeInfo->peventdata = peventdata.get();
    m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::nodeUpdateText(osg::ref_ptr<osg::Node> pNode, const std::string &text, const osg::Vec4 &color, float fSize, const osg::Vec3 &position, bool bOutLine, osg::Vec4 outLineColor, float outLineSize, bool bRenderBin, bool bScale, bool bTransparent)
{
    osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_UPDATETEXT);
    osg::ref_ptr<UserEventUpdateLineNode> peventdata = new UserEventUpdateLineNode();
    peventdata->pNode = pNode;
    peventdata->textposition = position;
    peventdata->textshowContent = text;
    peventdata->textcolor = color;
    peventdata->bOutLine = bOutLine;
    peventdata->outLineColor = outLineColor;
    peventdata->outLineSize = outLineSize;
    peventdata->textDescSize = fSize;
    peventdata->textbRenderBin = bRenderBin;
    peventdata->textbScale = bScale;
    peventdata->textbTransparent = bTransparent;
    timeInfo->peventdata = peventdata.get();
    m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}



void OSGManager::nodeAppendChildNode(osg::ref_ptr<osg::Node> pParentNode, osg::ref_ptr<osg::Node> pChildNode)
{
    osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_NODEAPPENDNODE);
    osg::ref_ptr<UserEventUpdateLineNode> peventdata = new UserEventUpdateLineNode();
    peventdata->pNode = pParentNode;
    peventdata->pChildNode = pChildNode;
    timeInfo->peventdata = peventdata.get();
    m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::nodeRemoveChildNode(osg::ref_ptr<osg::Node> pParentNode, osg::ref_ptr<osg::Node> pChildNode)
{
    osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_NODEREMOVENODE);
    osg::ref_ptr<UserEventUpdateLineNode> peventdata = new UserEventUpdateLineNode();
    peventdata->pNode = pParentNode;
    peventdata->pChildNode = pChildNode;

    timeInfo->peventdata = peventdata.get();
    m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::nodeSwitch(osg::ref_ptr<osg::Node> pParentNode, bool bSwitch)
{
    osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_NODESWITCH);
    osg::ref_ptr<UserEventUpdateLineNode> peventdata = new UserEventUpdateLineNode();
    peventdata->pNode = pParentNode;
    peventdata->bSwitch = bSwitch;

    timeInfo->peventdata = peventdata.get();
    m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::moveCameraFocusNode()
{
   osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_FOCUSORIGIN);

    if (m_loadFinishedResult == 2)
    {
        timeInfo->m_eventType = UserEventInfo::E_EVENT_TYPE_FOCUSORIGIN;
    }
    else if (m_loadFinishedResult == 4)
    {
        timeInfo->m_eventType = UserEventInfo::E_EVENT_TYPE_FOCUSMODEL;
    }
    else
    {
        timeInfo->m_eventType = UserEventInfo::E_EVENT_TYPE_FOCUSORIGIN_APPEND;
    }

    m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::moveCameraToFocusNode()
{
    osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_FOCUSMODEL);
    m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::resetSelectNode()
{
    osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_RESETSELECTMODL);
    m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
}

void OSGManager::selectNodeSlot(uint64_t instanceid, uint64_t nodeid, bool bSelected)
{
    if(m_pOSGHandler && m_pOSGHandler->m_pSenceData)
    {
        m_pOSGHandler->m_pSenceData->selectSlot(instanceid, nodeid, bSelected,false);
    }
}

void OSGManager::selectAxisNodeSlot(uint64_t instanceId, E_MODEL_TYPE modetype, bool bSelected)
{
	if (m_pOSGHandler && m_pOSGHandler->m_pSenceData)
	{
		m_pOSGHandler->m_pSenceData->selectAxisSlot(instanceId,modetype, bSelected);
	}
}

void OSGManager::resetFocusNodeSlot()
{
	dispalyModelFocus();
}

void OSGManager::initNode(const uint64_t &agentid,
                          const QString& name,
                          const int &itype,
                          const QString &modelpath,
                          const double &lon,
                          const double &lat,
                          const double &hgt,
                          const double &roll,
                          const double &pitch,
                          const double &yaw,
                          const float &modelsize,
                          const QColor &lineColor,
                          const QColor &fillColor,
                          const float &lineWidth)
{

    if (m_show_type == OSGManager::E_OSG_TYPE_MAP)
    {
        MapSceneData* pMapSceneData = nullptr;
        pMapSceneData = dynamic_cast<MapSceneData*>(m_pOSGHandler->m_pSenceData);

        if(pMapSceneData)
        {
            osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_INITNODE);


            osg::ref_ptr<UserEventInitNodeInfo> peventdata = new UserEventInitNodeInfo();
            peventdata->agentid = agentid;
            peventdata->name = name;
            peventdata->modelPath = modelpath;
            peventdata->modelsize = modelsize;
            peventdata->itype = itype;
            peventdata->lon = lon;
            peventdata->lat = lat;
            peventdata->hgt = hgt;
            peventdata->roll = roll;
            peventdata->pitch = pitch;
            peventdata->yaw = yaw;
            peventdata->lineColor = osg::Vec4d(lineColor.red()/255.0f,
                                               lineColor.green()/255.0f,
                                               lineColor.blue()/255.0f,
                                               lineColor.alpha()/255.0f);

            peventdata->fillColor = osg::Vec4d(fillColor.red()/255.0f,
                                               fillColor.green()/255.0f,
                                               fillColor.blue()/255.0f,
                                               fillColor.alpha()/255.0f);
            peventdata->lineWidth = lineWidth;

            timeInfo->peventdata = peventdata.get();
            m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
        }
    }
}

void OSGManager::updateLineColor(const uint64_t &agentid,const QColor& lineColor)
{
    if (m_show_type == OSGManager::E_OSG_TYPE_MAP)
    {
        MapSceneData* pMapSceneData = nullptr;
        pMapSceneData = dynamic_cast<MapSceneData*>(m_pOSGHandler->m_pSenceData);

        if(pMapSceneData)
        {
            osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_UPDATENODELINECOLOR);

            osg::ref_ptr<UserEventInitNodeInfo> peventdata = new UserEventInitNodeInfo();
            peventdata->agentid = agentid;
            peventdata->lineColor = osg::Vec4d(lineColor.red()/255.0f,
                                               lineColor.green()/255.0f,
                                               lineColor.blue()/255.0f,
                                               lineColor.alpha()/255.0f);

            timeInfo->peventdata = peventdata.get();
            m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
        }
    }
}

void OSGManager::updateLineWidth(const uint64_t &agentid,const float& lineWidth)
{
    if (m_show_type == OSGManager::E_OSG_TYPE_MAP)
    {
        MapSceneData* pMapSceneData = nullptr;
        pMapSceneData = dynamic_cast<MapSceneData*>(m_pOSGHandler->m_pSenceData);

        if(pMapSceneData)
        {
            osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_UPDATENODELINEWIDTH);

            osg::ref_ptr<UserEventInitNodeInfo> peventdata = new UserEventInitNodeInfo();
            peventdata->agentid = agentid;
            peventdata->lineWidth = lineWidth;
            timeInfo->peventdata = peventdata.get();
            m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
        }
    }
}


void OSGManager::updatePosList(const uint64_t &agentid,
                               std::vector<osg::Vec3d> &&poslist,
                               std::vector<double> &&llaList_down,
                               std::vector<std::tuple<osg::Vec4, osg::Vec4> > &&cls)
{

    if (m_show_type == OSGManager::E_OSG_TYPE_MAP)
    {
        MapSceneData* pMapSceneData = nullptr;
        pMapSceneData = dynamic_cast<MapSceneData*>(m_pOSGHandler->m_pSenceData);

        if(pMapSceneData)
        {
            osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_UPDATETRACKINGLIST);


            osg::ref_ptr<UserEventUpdateTrckingListInfo> peventdata = new UserEventUpdateTrckingListInfo();
            peventdata->agentid = agentid;
            peventdata->poslist = std::move(poslist);
            peventdata->llaList_down = std::move(llaList_down);
            peventdata->cls = std::move(cls);
            timeInfo->peventdata = peventdata.get();
            m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
        }
    }
}


void OSGManager::updateEntityPos(const uint64_t& agentid,
                                 const double &lon,
                                 const double &lat,
                                 const double &hgt,
                                 const double &roll,
                                 const double &pitch,
                                 const double &yaw)
{
    if (m_show_type == OSGManager::E_OSG_TYPE_MAP)
    {
        MapSceneData* pMapSceneData = nullptr;
        pMapSceneData = dynamic_cast<MapSceneData*>(m_pOSGHandler->m_pSenceData);

        if(pMapSceneData)
        {
            osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_UPDATETRACKINGPOS);


            osg::ref_ptr<UserEventUpdateTrckingPosInfo> peventdata = new UserEventUpdateTrckingPosInfo();
            peventdata->agentid = agentid;
            peventdata->lon = lon;
            peventdata->lat = lat;
            peventdata->hgt = hgt;
            peventdata->roll = roll;
            peventdata->pitch = pitch;
            peventdata->yaw = yaw;

            timeInfo->peventdata = peventdata.get();
            m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
        }
    }
}

void OSGManager::clearEntityTracking(const uint64_t& agentid)
{
    if (m_show_type == OSGManager::E_OSG_TYPE_MAP)
    {
        MapSceneData* pMapSceneData = nullptr;
        pMapSceneData = dynamic_cast<MapSceneData*>(m_pOSGHandler->m_pSenceData);

        if(pMapSceneData)
        {
            osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_CLEARTRACKINGPOS);

            osg::ref_ptr<UserEventClearTrckingPosInfo> peventdata = new UserEventClearTrckingPosInfo();
            peventdata->agentid = agentid;

            timeInfo->peventdata = peventdata.get();
            m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
        }
    }
}

void OSGManager::clearAll()
{
    if (m_show_type == OSGManager::E_OSG_TYPE_MAP)
    {
        MapSceneData* pMapSceneData = nullptr;
        pMapSceneData = dynamic_cast<MapSceneData*>(m_pOSGHandler->m_pSenceData);

        if(pMapSceneData)
        {
            osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_CLEARALL);

            osg::ref_ptr<UserEventClearTrckingPosInfo> peventdata = new UserEventClearTrckingPosInfo();

            timeInfo->peventdata = peventdata.get();
            m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
        }
    }
}


void OSGManager::visibleEntityTracking(const uint64_t& agentid, const uint64_t& evisiable_attr,bool bShow)
{
    if (m_show_type == OSGManager::E_OSG_TYPE_MAP)
    {
        MapSceneData* pMapSceneData = nullptr;
        pMapSceneData = dynamic_cast<MapSceneData*>(m_pOSGHandler->m_pSenceData);

        if(pMapSceneData)
        {
            osg::ref_ptr<UserEventInfo> timeInfo = new UserEventInfo(UserEventInfo::E_EVENT_TYPE_VISIABLETRACKINGPOS);
            osg::ref_ptr<UserEventVisiableTrckingPosInfo> peventdata = new UserEventVisiableTrckingPosInfo();

            peventdata->agentid = agentid;
            peventdata->bvisiable = bShow;
            peventdata->evisiable_attr = evisiable_attr;
            timeInfo->peventdata = peventdata.get();
            m_pOSGHandler->getEventQueue()->userEvent(timeInfo);
        }
    }
}


void OSGManager::updateFrame()
{
    m_pOSGHandler->m_pSenceData->updateDiplayNode();
    m_pOSGHandler->m_pViewer->frame();
}	 

void OSGManager::resizeGL(int x, int y, int width, int height, int pixelRatio)
{
	m_pixelRatio = pixelRatio;
	m_pOSGHandler->getEventQueue()->windowResize(x*pixelRatio, y * pixelRatio, width * pixelRatio, height * pixelRatio);
	m_pOSGHandler->m_pGraphicsWindow->resized(x*pixelRatio, y * pixelRatio, width * pixelRatio, height * pixelRatio);
	m_pOSGHandler->m_pCamera->setViewport(0, 0, width*pixelRatio, height* pixelRatio);
}

void OSGManager::dealEvent(eEventType eventType,int param, int param2, int param3)
{
	switch (eventType)
	{
	case OSGManager::E_EVENT_KEY_PRESS:
		m_pOSGHandler->getEventQueue()->keyPress(param);
		break;
	case OSGManager::E_EVENT_KEY_RELEASE:
		m_pOSGHandler->getEventQueue()->keyRelease(param);
		break;
	case OSGManager::E_EVENT_MOUSE_MOVE:
		m_pOSGHandler->getEventQueue()->mouseMotion(param*m_pixelRatio, param2*m_pixelRatio);
		break;
	case OSGManager::E_EVENT_MOUSE_PRESS:
		m_pOSGHandler->getEventQueue()->mouseButtonPress(param*m_pixelRatio, param2*m_pixelRatio, param3);
		break;
	case OSGManager::E_EVENT_MOUSE_RELEASE:
		m_pOSGHandler->getEventQueue()->mouseButtonRelease(param*m_pixelRatio, param2*m_pixelRatio, param3);
		break;
	case OSGManager::E_EVENT_MOUSE_DOUBLECLICK:
		m_pOSGHandler->getEventQueue()->mouseDoubleButtonPress(param*m_pixelRatio, param2*m_pixelRatio, param3);
		break;
	case OSGManager::E_EVENT_MOUSE_WHEEL:
		{
		osgGA::GUIEventAdapter::ScrollingMotion motion = param > 0 ?
			osgGA::GUIEventAdapter::SCROLL_DOWN : osgGA::GUIEventAdapter::SCROLL_UP;
		m_pOSGHandler->getEventQueue()->mouseScroll(motion);
		}
		break;
	default:
		break;
    }
}


