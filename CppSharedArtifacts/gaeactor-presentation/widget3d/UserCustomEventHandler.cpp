#pragma execution_character_set("utf-8")
#include "UserCustomEventHandler.h"
#include <osg/MatrixTransform>
#include <QtMath>
#include <osgFX/Outline>
#include <osgFX/SpecularHighlights>
#include <osgGA/TrackballManipulator>
#include <osgGA/AnimationPathManipulator>
#include <osg/Viewport>
#include <osg/LineWidth>
#include <osg/Point>
#include <string>
#include <QString>
#include <QDebug>
#include <osg/ComputeBoundsVisitor>
#include <osgEarth/MapNode>
#include <osgText/Text>
#include "SceneData.h"

#include "CommFunc.h"
#include "NodeAnimatCallBack.h"
#include "NodeStateCallBack.h"
#include "MapSceneData.h"
#include "ModelSceneData.h"
#include "CommDef.h"

#include "./graphicelements/utils/GeoNode.h"
#include "./graphicelements/utils/TextNode.h"


static osg::Vec3d _cameraUp = osg::Vec3d(0.0, 0.0, 1.0);


#define REFOCUS_BY_MANIPULATOR_TRANSFORMATION 0


extern osg::Vec3d  RotateAngleAxis(const float AngleDeg, osg::Vec3d & direction, const osg::Vec3d & Axis);


UserCustomEventHandler::UserCustomEventHandler(osg::ref_ptr<osgGA::OrbitManipulator> manipulator, QObject *parent /*= nullptr*/)
    : QObject(parent),m_pCameraManipulator(manipulator),
    osgGA::GUIEventHandler(),
    m_pOSGHandler(nullptr),
    m_pViewer(nullptr),
    m_pOrbitManipulator(manipulator),
    m_currentSelectNode(nullptr)
{
#if 1
    _em = new osgEarth::Util::EarthManipulator();
    //    //        m_pOSGHandler->m_pViewer->setCameraManipulator(_em);
    //    osgEarth::Viewpoint viewpoint("ChengDu", 104.058, 30.66, 2, 0, -60.0, 1e6);
    //    _em->setHomeViewpoint(viewpoint);
    //    //_em->getSettings()->setArcViewpointTransitions(true);

    osgEarth::Util::EarthManipulator::Settings* _settings = _em->getSettings();
    //打开throw动作
    _settings->setThrowingEnabled(true);
    //鼠标左键+Ctrl控制旋转
    _settings->bindMouse(osgEarth::Util::EarthManipulator::ACTION_ROTATE, osgGA::GUIEventAdapter::LEFT_MOUSE_BUTTON, osgGA::GUIEventAdapter::MODKEY_CTRL);
    //修改默认的滚轮缩放控制
    _settings->bindScroll(osgEarth::Util::EarthManipulator::ACTION_ZOOM_IN, osgGA::GUIEventAdapter::SCROLL_DOWN);
    _settings->bindScroll(osgEarth::Util::EarthManipulator::ACTION_ZOOM_OUT, osgGA::GUIEventAdapter::SCROLL_UP);
//    _settings->setMinMaxPitch(-90, 90);
//    _settings->setMinMaxDistance(1.0, 10000000.0); // 调整合适的远近值
    _em->applySettings(_settings);
#endif
    setCurrentousNodeRadius((10 + 1) * USING_SCALE_1000);
}

void UserCustomEventHandler::setOSGHandler(OSGHandler* pOSGHandler)
{
    m_pOSGHandler = pOSGHandler;
}

void UserCustomEventHandler::foucsOriginAppendModel()
{
    osg::ref_ptr<osg::Node> rootNodeP = m_pViewer->getSceneData();
    osg::ref_ptr<osg::Node> rootNode = rootNodeP->asGroup()->getChild(0)->asNode();

    osg::BoundingSphere bs = rootNode->getBound();
    resetCameraPoint(osg::Vec3d(0,0,0)/*bs.center()*/);
}

bool UserCustomEventHandler::setCurrentSelectNode(osg::ref_ptr<osg::Node> selectNode)
{
    bool bSelect = false;
    std::vector<osg::ref_ptr<osg::MatrixTransform> > matrixTransforms;
    bSelect = isElementNode(selectNode);
    if(bSelect)
    {
        getRecursionParentMatrixTransforms(selectNode, matrixTransforms);
//        std::cout<<" select "<<matrixTransforms.size()<<std::endl;
        auto pt = getChildCoordinatesToParentCoordinates(osg::Vec3d(0,0,0), matrixTransforms);

        setCameraFocusType(E_CAMERA_FOCUS_PLANET_CENTER);
        setCurrentFocusNode(selectNode);
        focusPoint(pt, getCurrentousNodeRadius());
        if(m_pOSGHandler)
        {
            tagCallBackParams _tagCallBackParams;

            _tagCallBackParams.e_pick_type = tagCallBackParams::E_PICK_TYPE_FOUCS_NODE;
            _tagCallBackParams.m_focus_node = m_currentSelectNode;
            m_pOSGHandler->m_pSenceData->PickNodePointCallBack(_tagCallBackParams);
        }

        std::string groupName = selectNode->getName();
        if(m_pOSGHandler)
        {
            tagCallBackParams _tagCallBackParams{tagCallBackParams::E_PICK_TYPE_SELECT_TO_FOUCS,
                                                 0,
                                                 0,
                                                 osg::Vec3d(),
                                                 osg::Vec3d(),
                                                 groupName,
                                                 osg::Vec3d()};
            m_pOSGHandler->m_pSenceData->PickNodePointCallBack(_tagCallBackParams);
        }
    }
    return bSelect;
}

void UserCustomEventHandler::setCenterFocusNode(const osg::Vec3d &cameraCenter, const double& _planet_coordinate_radius, const double& _distance, const osg::Vec3d &cameraEye)
{
#if 1
    double fovy;
    double aspectRatio;
    double zNear;
    double zFar;
    m_pCamera->getProjectionMatrixAsPerspective(fovy, aspectRatio, zNear,  zFar);
    double distance = _distance-0.5;//(cameraEye - cameraCenter).length();
    double newFovY = 2.0 * atan(_planet_coordinate_radius / distance) * (180.0 / M_PI);

    zNear = g_zNear;
    zFar = g_zFar;
    aspectRatio = static_cast<double>(m_pCamera->getViewport()->width()) / static_cast<double>(m_pCamera->getViewport()->height());

    if(m_pOrbitManipulator )
    {
        if(newFovY < 0.05)
        {
            m_pOrbitManipulator->setAllowThrow(false);
        }
        else
        {
            m_pOrbitManipulator->setAllowThrow(true);
        }
    }
    m_pCamera->setProjectionMatrix(osg::Matrixd::perspective(newFovY, aspectRatio, g_min_zNear, zFar));

    tagCameraViewInfo cameraView;
    cameraView.m_cameraEye = getPlanetCoordinatesToBaseCoordinates(cameraEye);
    cameraView.m_cameraCenter = getPlanetCoordinatesToBaseCoordinates(cameraCenter);
    cameraView.m_cameraUp = _cameraUp;

    setCameraFocus(cameraView);
#else

    {
        CameraStateCallBack * pCameraStateCallBack = dynamic_cast<CameraStateCallBack*>(m_pCamera->getUpdateCallback());
        if(pCameraStateCallBack)
        {
            pCameraStateCallBack->updateCameraTrackingPath(cameraEye,
                                                           cameraCenter,
                                                           _cameraUp,
                                                           10,
                                                           _planet_coordinate_radius);
        }
    }
#endif
}

void UserCustomEventHandler::setCameraFocusType(E_CAMERA_FOCUS_TYPE _camera_focus_type)
{
    m_camera_focus_type = _camera_focus_type;
}

E_CAMERA_FOCUS_TYPE UserCustomEventHandler::getCameraFocusType()
{
    return m_camera_focus_type;
}

bool UserCustomEventHandler::handle(const osgGA::GUIEventAdapter& ea, osgGA::GUIActionAdapter& aa)
{
    osgViewer::Viewer* pViewer = dynamic_cast<osgViewer::Viewer*> (&aa);
    if (nullptr == pViewer)
    {
        osgViewer::View* view = dynamic_cast<osgViewer::View*>(&aa);
        if (view)
        {
            pViewer = dynamic_cast<osgViewer::Viewer*>(view->getViewerBase());
            if (pViewer)
            {
                return false;
            }
        }
    }
    m_pViewer = pViewer;
    m_pCamera = m_pViewer->getCamera();
    if(m_pViewer->getCameraManipulator())
    {
        m_pOrbitManipulator = dynamic_cast<osgGA::OrbitManipulator*>(m_pViewer->getCameraManipulator());
    }
    if (nullptr == m_pCamera)
    {
        return false;
    }
    switch (ea.getEventType())
    {
    case osgGA::GUIEventAdapter::SCROLL:
    {
        if(m_pOrbitManipulator )
        {
            getCameraAreaInfo();
            double distance = m_pOrbitManipulator->getDistance();
            double min_distance = getCurrentousNodeRadius()*(1.0+Z_NEAR_SCALE);
            if(getCameraFocusType() == E_CAMERA_FOCUS_PLANET_SURFACE_POINT)
            {
                min_distance = g_min_zNear;
            }
            if(distance<= min_distance)
            {
                if (m_bShiftPressed)
                {
                    float zoomFactor = ea.getScrollingMotion() == osgGA::GUIEventAdapter::SCROLL_UP ? 1.001f : 0.999f;
                    zoom(zoomFactor);
                    return true;
                }
                else if (m_bCtrlPressed)
                {
                }
                else
                {
                    float zoomFactor = ea.getScrollingMotion() == osgGA::GUIEventAdapter::SCROLL_UP ?  1.1f :  0.9f;
                    zoom(zoomFactor);
                    return true;
                }
            }
        }
    }
    break;
    case osgGA::GUIEventAdapter::KEYDOWN:
    {
        switch (ea.getKey())
        {
        case osgGA::GUIEventAdapter::KEY_Control_L:m_bCtrlPressed = true; break;
        case osgGA::GUIEventAdapter::KEY_Shift_L:m_bShiftPressed = true; break;
        case osgGA::GUIEventAdapter::KEY_Space:
        {
            //            setCurrentSelectNode(m_currentSelectNode);
            resetDisplay();
        } break;
        }
    }
    break;
    case osgGA::GUIEventAdapter::KEYUP:
    {
        switch (ea.getKey())
        {
        case osgGA::GUIEventAdapter::KEY_Control_L:m_bCtrlPressed = false; break;
        case osgGA::GUIEventAdapter::KEY_Shift_L:
        {
            m_bShiftPressed = false;
        }break;
        }
    }
    break;
    case osgGA::GUIEventAdapter::MOVE:
    {
        //PickNode(ea.getX(), ea.getY(), pViewer);
    }
    break;
    case osgGA::GUIEventAdapter::PUSH:
    {
        switch (ea.getButton())
        {
        case osgGA::GUIEventAdapter::LEFT_MOUSE_BUTTON:
        {
            m_lbuttonDown = true;
            if (m_bCtrlPressed)
            {
                m_startX = ea.getX();
                m_startY = ea.getY();
            }
        }break;
        case osgGA::GUIEventAdapter::RIGHT_MOUSE_BUTTON:
        {
            m_rButtonDown = true;
        }break;
        case osgGA::GUIEventAdapter::MIDDLE_MOUSE_BUTTON:
        {

            if(m_pOSGHandler->m_pViewer->getCameraManipulator() != _em)
            {
                m_mButtonDown = true;
                m_startX = ea.getX();
                m_startY = ea.getY();
                return true;
            }
        }break;
        }
    }
    break;
    case osgGA::GUIEventAdapter::DRAG:
    {
        //        m_bDragger = true;

        if(m_lbuttonDown)
        {
        }
        if(m_rButtonDown)
        {
            return true;
        }

        if(m_mButtonDown)
        {
            // 计算鼠标移动的距离
            float dx = ea.getX() - m_startX;
            float dy = ea.getY() - m_startY;
#if  1
            osg::Matrixd viewMatrix = m_pCamera->getProjectionMatrix();
            double fovy;
            double aspectRatio;
            double zNear;
            double zFar;
            m_pCamera->getProjectionMatrixAsPerspective(fovy, aspectRatio, zNear,  zFar);
            osg::Vec3d up = viewMatrix.getRotate() * osg::Vec3d(0.0, -1.0, 0.0); // 右向量
            osg::Vec3d right = viewMatrix.getRotate() * osg::Vec3d(-1.0, 0.0, 0.0); // 上向量

            if(m_pOrbitManipulator )
            {
                double distance = m_pOrbitManipulator->getDistance();
                // 将 fov 转换为弧度
                double angleInRadians = osg::DegreesToRadians(fovy/2);

                // 计算 _planet_coordinate_radius
                double planetCoordinateRadius = distance * std::tan(angleInRadians);

                double coeff = planetCoordinateRadius/m_pCamera->getViewport()->height();
//                coeff = coeff>30?30:coeff;
                osg::Vec3d translation = up * dy * coeff + right * dx * coeff;
                osg::Matrixd transformationMatrix;
                transformationMatrix.makeTranslate(translation);

                osg::Matrixd currentMatrix = m_pOrbitManipulator->getMatrix();
                osg::Matrixd newMatrix = transformationMatrix*currentMatrix;
                m_pOrbitManipulator->setByMatrix(newMatrix);
            }
#endif

            // 更新起始位置
            m_startX = ea.getX();
            m_startY = ea.getY();
            return true;
        }
    }
    break;
    case osgGA::GUIEventAdapter::DOUBLECLICK:
    {
        switch (ea.getButton())
        {
        case osgGA::GUIEventAdapter::LEFT_MOUSE_BUTTON:
        {
            if(m_bShiftPressed)
            {
                pickToMouseClick(ea);
            }
            else
            {
//                if (m_bCtrlPressed)
                {                    
                    if(m_pOSGHandler->m_pViewer->getCameraManipulator() != _em)
                    {
                        setCameraCenterToMouseClick(ea,aa);
                    }
                }
            }
        }break;
        case osgGA::GUIEventAdapter::RIGHT_MOUSE_BUTTON:
        {
            if (m_bCtrlPressed)
            {
                adjustCameraCenterToMouseClick(ea,aa);
            }
            m_rButtonDown = false;
        }break;

        case osgGA::GUIEventAdapter::MIDDLE_MOUSE_BUTTON:
        {
            m_mButtonDown = false;
        }break;
        }
    }
    break;
    case osgGA::GUIEventAdapter::RELEASE:
    {
        switch (ea.getButton())
        {
        case osgGA::GUIEventAdapter::LEFT_MOUSE_BUTTON:
        {
            m_lbuttonDown = false;
        }break;
        case osgGA::GUIEventAdapter::RIGHT_MOUSE_BUTTON:
        {
            m_rButtonDown = false;
        }break;

        case osgGA::GUIEventAdapter::MIDDLE_MOUSE_BUTTON:
        {

            m_mButtonDown = false;
        }break;
        }

    }break;

    case osgGA::GUIEventAdapter::USER:
    {
        const UserEventInfo* ti = dynamic_cast<const UserEventInfo*>(ea.getUserData());
        if(ti)
        {
            switch (ti->m_eventType)
            {
            case UserEventInfo::E_EVENT_TYPE_FOCUSORIGIN_APPEND:
            {
                foucsOriginAppendModel();
            }
            break;
            case UserEventInfo::E_EVENT_TYPE_FOCUSMODEL:
            {
                foucsOriginAppendModel();
            }
            break;
            case UserEventInfo::E_EVENT_TYPE_SELECTMODEL:
            {
                if (m_pOSGHandler)
                {
                    UserEventFocusNode* peventdata = dynamic_cast<UserEventFocusNode*>(ti->peventdata.get());
                    if(peventdata)
                    {
                        focusSelectNode(peventdata->m_focusNode);
                    }
                }
            }
            break;
            case UserEventInfo::E_EVENT_TYPE_FOCUSPOINT:
            {
                if (m_pOSGHandler)
                {
                    UserEventFocusNode* peventdata = dynamic_cast<UserEventFocusNode*>(ti->peventdata.get());
                    if(peventdata)
                    {
                        focusPoint(peventdata->m_pt, peventdata->r);
                        setCameraFocusType(E_CAMERA_FOCUS_SPACE_POINT);
                    }
                }
            }
            break;
            case UserEventInfo::E_EVENT_TYPE_UPDATELINE:
            {
                UserEventUpdateLineNode* peventdata = dynamic_cast<UserEventUpdateLineNode*>(ti->peventdata.get());
                if(peventdata)
                {
                    DrawFunc::nodeUpdateLines(peventdata->pNode, peventdata->geodeparams);
                }
            }
            break;

            case UserEventInfo::E_EVENT_TYPE_UPDATEGRID:
            {
                UserEventUpdateLineNode* peventdata = dynamic_cast<UserEventUpdateLineNode*>(ti->peventdata.get());
                if(peventdata)
                {
                    DrawFunc::nodeUpdateGrids(peventdata->pPremeshNode, peventdata->pIndexNode, peventdata->e_grid_type, peventdata->m_tagGeodeParams);
                }
            }
            break;
            case UserEventInfo::E_EVENT_TYPE_APPENDLINE:
            {
                UserEventUpdateLineNode* peventdata = dynamic_cast<UserEventUpdateLineNode*>(ti->peventdata.get());
                if(peventdata)
                {
                    DrawFunc::nodeAppendLines(peventdata->pNode, peventdata->geodeparams);
                }
            }
            break;

            case UserEventInfo::E_EVENT_TYPE_REMOVELINE:
            {
                UserEventUpdateLineNode* peventdata = dynamic_cast<UserEventUpdateLineNode*>(ti->peventdata.get());
                if(peventdata)
                {
                    if(peventdata->pNode)
                    {
                        auto group = peventdata->pNode->asGroup();
                        if(group && group->getNumChildren() >= peventdata->pos + peventdata->numChildrenToRemove)
                        {
                            peventdata->pNode->asGroup()->removeChildren(peventdata->pos,peventdata->numChildrenToRemove);
                        }
                    }
                }
            }
            break;
            case UserEventInfo::E_EVENT_TYPE_APPENDLINEGEODE:
            {
                UserEventUpdateLineNode* peventdata = dynamic_cast<UserEventUpdateLineNode*>(ti->peventdata.get());
                if(peventdata && peventdata->pNode&& !peventdata->geodeparams.empty())
                {
                    auto group = peventdata->pNode->asGroup();
                    if(group)
                    {
                        for(int i = 0; i <peventdata->geodeparams.size(); i++)
                        {
                            osg::ref_ptr<osg::Geode>  pLineGeode = DrawFunc::createGeode(peventdata->geodeparams.at(i));
                            if(pLineGeode)
                            {
                                group->addChild(pLineGeode);
                            }
                        }
                    }
                }
            }
            break;
            case UserEventInfo::E_EVENT_TYPE_APPENDTEXT:
            {
                UserEventUpdateLineNode* peventdata = dynamic_cast<UserEventUpdateLineNode*>(ti->peventdata.get());
                if(peventdata)
                {
                    if(peventdata->pNode)
                    {
                        auto pGeoPtTextSwitch = peventdata->pNode->asSwitch();
                        if(pGeoPtTextSwitch)
                        {
                            ModelSceneData * pModelSceneData = dynamic_cast<ModelSceneData*>(m_pOSGHandler->m_pSenceData);
                            if(pModelSceneData)
                            {
                                osg::ref_ptr<osg::Switch> ptext = pModelSceneData->showText(peventdata->name,
                                                                                            peventdata->textshowContent,
                                                                                            peventdata->textcolor,
                                                                                            peventdata->textDescSize,
                                                                                            peventdata->textposition,
                                                                                            peventdata->bOutLine,
                                                                                            peventdata->outLineColor,
                                                                                            peventdata->outLineSize,
                                                                                            peventdata->textbRenderBin,
                                                                                            peventdata->textbScale,
                                                                                            peventdata->textbTransparent);
                                pGeoPtTextSwitch->addChild(ptext);
                            }
                        }
                    }
                }
            }
            break;
            case UserEventInfo::E_EVENT_TYPE_UPDATETEXT:
            {
                UserEventUpdateLineNode* peventdata = dynamic_cast<UserEventUpdateLineNode*>(ti->peventdata.get());
                if(peventdata)
                {
                    if(peventdata->pNode)
                    {
                        DrawFunc::nodeUpdateText(peventdata->pNode,
                                                 peventdata->textposition,
                                                 peventdata->textshowContent,
                                                 peventdata->textcolor,
                                                 peventdata->bOutLine,
                                                 peventdata->outLineColor,
                                                 peventdata->outLineSize,
                                                 peventdata->textDescSize,
                                                 peventdata->textbRenderBin,
                                                 peventdata->textbScale,
                                                 peventdata->textbTransparent);
                    }
                }
            }
            break;
            case UserEventInfo::E_EVENT_TYPE_NODEAPPENDNODE:
            {
                UserEventUpdateLineNode* peventdata = dynamic_cast<UserEventUpdateLineNode*>(ti->peventdata.get());
                if(peventdata)
                {
                    if(peventdata->pNode && peventdata->pChildNode)
                    {
                        auto group = peventdata->pNode->asGroup();
                        if(group)
                        {
                            group->addChild(peventdata->pChildNode);
                        }
                    }
                }
            }
            break;
            case UserEventInfo::E_EVENT_TYPE_NODEREMOVENODE:
            {
                UserEventUpdateLineNode* peventdata = dynamic_cast<UserEventUpdateLineNode*>(ti->peventdata.get());
                if(peventdata)
                {
                    if(peventdata->pNode && peventdata->pChildNode)
                    {
                        auto group = peventdata->pNode->asGroup();
                        if(group)
                        {
                            group->removeChild(peventdata->pChildNode);
                        }
                    }
                }
            }
            break;
            case UserEventInfo::E_EVENT_TYPE_NODESWITCH:
            {
                UserEventUpdateLineNode* peventdata = dynamic_cast<UserEventUpdateLineNode*>(ti->peventdata.get());
                if(peventdata)
                {
                    if(peventdata->pNode)
                    {
                        auto pswitch = peventdata->pNode->asSwitch();
                        if(pswitch)
                        {
                            if(peventdata->bSwitch)
                            {
                                pswitch->setAllChildrenOn();
                            }
                            else
                            {
                                pswitch->setAllChildrenOff();
                            }
                        }
                    }
                }
            }
            break;

            case UserEventInfo::E_EVENT_TYPE_TRANSFORMNODE:
            {
                UserEventUpdateLineNode* peventdata = dynamic_cast<UserEventUpdateLineNode*>(ti->peventdata.get());
                if(peventdata)
                {
                    switch (peventdata->eType) {
                    case E_TRANSFORM_TYPE_TRANSLATE:
                    {
                        DrawFunc::translatePlanetNode(peventdata->pNode, peventdata->params);
                    }
                    break;
                    case E_TRANSFORM_TYPE_ROTATE:
                    {
                        DrawFunc::rotatePlanetNode(peventdata->pNode, peventdata->params);
                    }
                    break;
                    case E_TRANSFORM_TYPE_SCALE:
                    {
                        DrawFunc::scalePlanetNode(peventdata->pNode, peventdata->params);
                    }
                    break;
                    default:
                        break;
                    }
                }
            }
            break;
            case UserEventInfo::E_EVENT_TYPE_UPDATEORBITLINE:
            {
                UserEventUpdateLineNode* peventdata = dynamic_cast<UserEventUpdateLineNode*>(ti->peventdata.get());
                if(peventdata)
                {
                    DrawFunc::updateOrbitLines(peventdata->pNode, peventdata->geodeparams);
                }
            }
            break;
            default: break;
            }
        }

        const UserCustomEventInfo* _UserCustomEventInfo = dynamic_cast<const UserCustomEventInfo*>(ea.getUserData());
        if(_UserCustomEventInfo)
        {
            switch (_UserCustomEventInfo->m_eventType)
            {
            case UserCustomEventInfo::E_CUSTOM_EVENT_TYPE_UPDATE_GEOMETRY:
            {
                UserCustomEventUpdateGeometry* peventdata = dynamic_cast<UserCustomEventUpdateGeometry*>(_UserCustomEventInfo->peventdata.get());
                if(peventdata && !peventdata->geodeparams.empty())
                {
                    GraphicUtil::GeoNode *pGeoNode = dynamic_cast<GraphicUtil::GeoNode*>(peventdata->pNode.get());
                    if(pGeoNode)
                    {
                        pGeoNode->updateGeometry(pGeoNode->geode(), peventdata->geodeparams.at(0));
                    }
                }
            }break;
            case UserCustomEventInfo::E_CUSTOM_EVENT_TYPE_APPEND_GEOMETRY:
            {
                UserCustomEventUpdateGeometry* peventdata = dynamic_cast<UserCustomEventUpdateGeometry*>(_UserCustomEventInfo->peventdata.get());
                if(peventdata && !peventdata->geodeparams.empty())
                {
                    GraphicUtil::GeoNode *pGeoNode = dynamic_cast<GraphicUtil::GeoNode*>(peventdata->pNode.get());
                    if(pGeoNode)
                    {
                        pGeoNode->appendGeometry(pGeoNode->geode(), peventdata->geodeparams);
                    }
                }
            }break;
            case UserCustomEventInfo::E_CUSTOM_EVENT_TYPE_UPDATE_GRID_GEOMETRY:
            {
                UserCustomEventUpdateGeometry* peventdata = dynamic_cast<UserCustomEventUpdateGeometry*>(_UserCustomEventInfo->peventdata.get());
                if(peventdata && peventdata->pPremeshNode && peventdata->pIndexNode &&!peventdata->m_tagGeodeParams.empty())
                {
                    GraphicUtil::GeoNode *pGeoNode = dynamic_cast<GraphicUtil::GeoNode*>(peventdata->pNode.get());
                    if(pGeoNode)
                    {
                        pGeoNode->updateGridGeometry(peventdata->pPremeshNode, peventdata->pIndexNode, peventdata->e_grid_type,peventdata->m_tagGeodeParams);
                    }
                }
            }break;
            case UserCustomEventInfo::E_CUSTOM_EVENT_TYPE_UPDATE_ORBIT_GEOMETRY:
            {
                UserCustomEventUpdateGeometry* peventdata = dynamic_cast<UserCustomEventUpdateGeometry*>(_UserCustomEventInfo->peventdata.get());
                if(peventdata && !peventdata->geodeparams.empty())
                {
                    GraphicUtil::GeoNode *pGeoNode = dynamic_cast<GraphicUtil::GeoNode*>(peventdata->pNode.get());
                    if(pGeoNode)
                    {
                        pGeoNode->updateOrbitLinesGeometry(pGeoNode->geode(), peventdata->geodeparams.at(0));
                    }
                }
            }break;

            default:
                break;
            }
        }
    }
    break;
    default:
        return false;
    }
    return false;
}

bool UserCustomEventHandler::pick(const double x, const double y, osgViewer::Viewer *pViewer, osg::Vec3dArray *pVec3dArrayOut)
{
    bool ret = false;
    if (!pViewer->getSceneData())
    {
        return false;
    }
    osgUtil::LineSegmentIntersector::Intersections intersections;
    if (pViewer->computeIntersections(x, y, intersections))
    {
        for (auto iter = intersections.begin();
             iter != intersections.end();
             iter++)
        {
            pVec3dArrayOut->push_back(iter->getWorldIntersectPoint());
            ret = true;
        }
    }
    return ret;
}

bool UserCustomEventHandler::PickNode(float x, float y, osgViewer::Viewer *pViewer)
{
    bool bPickNode = false;
    std::string groupName;
    osgUtil::LineSegmentIntersector::Intersections intersections;
    if (pViewer->computeIntersections(x, y, intersections))
    {
        osg::Vec3d mouseWorldPosition_origin;
        std::vector<osg::ref_ptr<osg::MatrixTransform> > geodeo_matrixTransforms;
        std::string geodeo_groupName;
        double geodeo_planet_coordinate_radius;
        int geodeo_modelTypeVal;
        osg::ref_ptr<osg::Node> selectNode;
        bPickNode = getPickNode(intersections, mouseWorldPosition_origin, geodeo_matrixTransforms, geodeo_groupName, geodeo_planet_coordinate_radius, geodeo_modelTypeVal, selectNode);
        if(bPickNode)
        {
            setCurrentSelectNode(selectNode);
        }
    }
    return bPickNode;
}

osg::Vec3d UserCustomEventHandler::screen2Word(osg::Vec3d screenVec3d, osgViewer::Viewer* pViewer)
{
    osg::ref_ptr<osg::Camera> pCamera = pViewer->getCamera();
    osg::Matrix matrix = pCamera->getViewMatrix() *	pCamera->getProjectionMatrix() * pCamera->getViewport()->computeWindowMatrix();
    osg::Matrix intertMatrix = osg::Matrix::inverse(matrix);
    osg::Vec3d worldVec3d = screenVec3d * intertMatrix;
    return worldVec3d;
}

osg::Vec3d UserCustomEventHandler::screen2World(float x, float y, osgViewer::Viewer* pViewer)
{
    osg::Vec3d vec3;
    osg::ref_ptr<osg::Camera> camera = pViewer->getCamera();
    osg::Vec3d vScreen(x, y, 0);
    osg::Matrix mVPW = camera->getViewMatrix() * camera->getProjectionMatrix() * camera->getViewport()->computeWindowMatrix();
    osg::Matrix invertVPW;
    invertVPW.invert(mVPW);
    vec3 = vScreen * invertVPW;
    return vec3;
}

void UserCustomEventHandler::setCameraFocus(const tagCameraViewInfo& cameraView)
{
    const osg::Vec3d& eye = cameraView.m_cameraEye;
    const osg::Vec3d& center = cameraView.m_cameraCenter;
    const osg::Vec3d& up = cameraView.m_cameraUp;
    if(m_pOrbitManipulator )
    {
//        m_pOrbitManipulator->setTransformation(eye, center, up);
        m_pOrbitManipulator->setHomePosition(eye, center, up);
    }

    m_pViewer->home();
//    cameraprintf();
    m_pCamera->setViewMatrixAsLookAt(eye, center, up);
    getCameraAreaInfo();
}

void UserCustomEventHandler::resetDisplay()
{
    if(m_currentSelectNode)
    {
        setCurrentSelectNode(m_currentSelectNode);
    }
}


//#include <osgViewer/Renderer>
//#include <osgManipulator/Projector>
void UserCustomEventHandler::adjustCameraCenterToMouseClick(const osgGA::GUIEventAdapter& ea, osgGA::GUIActionAdapter& us )
{
    float mouseX = ea.getX();
    float mouseY = ea.getY();
    osg::Vec3d mouseWorldPos = screen2World(mouseX, mouseY, m_pViewer);

    //    osgViewer::Renderer *render = dynamic_cast<osgViewer::Renderer*>(m_pViewer->getCamera()->getRenderer());
    //    osgUtil::SceneView *sceneView = render->getSceneView(0);
    //    osg::Vec3d vWindow(mouseX, mouseY, 0.5);
    //    osg::Vec3d vWorld;
    //    sceneView->projectWindowIntoObject(vWindow,vWorld);

    osgUtil::LineSegmentIntersector::Intersections intersections;
    if (m_pViewer->computeIntersections(mouseX, mouseY, intersections))
    {
        osg::Vec3d mouseWorldPosition_origin;
        std::vector<osg::ref_ptr<osg::MatrixTransform> > geodeo_matrixTransforms;
        std::string geodeo_groupName;
        double geodeo_planet_coordinate_radius;
        int geodeo_modelTypeVal;
        osg::ref_ptr<osg::Node> selectNode;
        bool bSelect = getPickNode(intersections, mouseWorldPosition_origin, geodeo_matrixTransforms, geodeo_groupName, geodeo_planet_coordinate_radius, geodeo_modelTypeVal, selectNode);
        if(bSelect)
        {
            setCurrentSelectNode(selectNode);
        }
        if(!bSelect)
        {

            osg::Vec3d mouseWorldPosition = getBaseCoordinatesToPlanetCoordinates(mouseWorldPosition_origin);
            std::cout<<" ---- ["<<mouseWorldPosition.x()<<" "<<mouseWorldPosition.y()<<" "<<mouseWorldPosition.z()<<"]"<<"\n";
            // 获取当前视点到中心的方向向量
            osg::Vec3d eye, center, up;

            if(m_pOrbitManipulator )
            {
                m_pOrbitManipulator->getTransformation(eye, \
                                               center, \
                                               up);
            }

            tagCameraViewInfo cameraView;
            cameraView.m_cameraEye = eye;
            cameraView.m_cameraCenter = mouseWorldPosition_origin;
            cameraView.m_cameraUp = up;

            double distance = 0;
            if(m_pOrbitManipulator )
            {
                distance = m_pOrbitManipulator->getDistance();
            }

            setCameraFocus(cameraView);
            if(m_pOrbitManipulator )
            {
                m_pOrbitManipulator->setDistance(distance);
            }
        }
    }
    else
    {
        // 获取当前视点到中心的方向向量
        osg::Vec3d eye, center, up;

        if(m_pOrbitManipulator )
        {
            m_pOrbitManipulator->getTransformation(eye, \
                                           center, \
                                           up);
        }

        tagCameraViewInfo cameraView;
        cameraView.m_cameraEye = eye;
        cameraView.m_cameraCenter = mouseWorldPos;
        cameraView.m_cameraUp = up;
        setCameraFocus(cameraView);
    }
}

void UserCustomEventHandler::setCameraCenterToMouseClick(const osgGA::GUIEventAdapter &ea, osgGA::GUIActionAdapter &us)
{
    float mouseX = ea.getX();
    float mouseY = ea.getY();
    osgUtil::LineSegmentIntersector::Intersections intersections;
    if (m_pViewer->computeIntersections(mouseX, mouseY, intersections))
    {
        osg::Vec3d mouseWorldPosition_origin;
        std::vector<osg::ref_ptr<osg::MatrixTransform> > geodeo_matrixTransforms;
        std::string geodeo_groupName;
        double geodeo_planet_coordinate_radius;
        int geodeo_modelTypeVal;
        osg::ref_ptr<osg::Node> selectNode;
        bool bSelect = getPickNode(intersections, mouseWorldPosition_origin, geodeo_matrixTransforms, geodeo_groupName, geodeo_planet_coordinate_radius, geodeo_modelTypeVal, selectNode);

        if(bSelect)
        {
            setCurrentFocusNode(selectNode);
            //点击点在整体坐标系
            osg::Vec3d global_pos = getBaseCoordinatesToPlanetCoordinates(mouseWorldPosition_origin);
            //点击点在本地坐标系
            osg::Vec3d local_pos = getParentCoordinatesToChildCoordinates(global_pos, geodeo_matrixTransforms);

            osg::Vec3d local_pos_nor = local_pos;
            local_pos_nor.normalize();
            osg::Vec3d global_eye;
            osg::Vec3d local_eye;

            osg::Vec3d global_planet_center_pt;

            double dis = getCurrentousNodeRadius()*2;//geodeo_planet_coordinate_radius * 2;
            {
                auto get_position=[&](osg::ref_ptr<osg::Node>pnode)->osg::Vec3d
                {
                    std::vector<osg::ref_ptr<osg::MatrixTransform> > matrixTransforms;
                    if(pnode.valid())
                    {
                        getRecursionParentMatrixTransforms(pnode, matrixTransforms);
                    }

                    osg::Matrix Transformsmatrix = osg::Matrix::identity();
                    if(!matrixTransforms.empty())
                    {
                        for(int ii  = matrixTransforms.size() - 1; ii >= 0; ii--)
                        {
                            osg::Matrix worldMatrix = matrixTransforms.at(ii)->getMatrix();
                            Transformsmatrix = worldMatrix*Transformsmatrix;
                        }
                    }
                    return getPlanetCoordinatesToBaseCoordinates(osg::Vec3d(0,0,0)*Transformsmatrix);
                };

                osg::Vec3d eye;
                osg::Vec3d center;
                osg::Vec3d up;
                m_pCamera->getViewMatrixAsLookAt(eye, center, up);
                global_planet_center_pt = get_position(m_currentSelectNode);
                dis = (eye - global_planet_center_pt).length();
                std::cout<<"dis "<<dis<<std::endl;
            }

            if(!geodeo_matrixTransforms.empty())
            {
                {
                    //设置摄像机视点在本地坐标系中的位置
                    local_eye = local_pos_nor * dis;
                    //本地摄像机视点转换到整体标系中的位置
                    global_eye = getChildCoordinatesToParentCoordinates(local_eye, geodeo_matrixTransforms);
                }
                m_focusPoint = global_pos;
                if(m_pOSGHandler)
                {
                    tagCallBackParams _tagCallBackParams;

                    _tagCallBackParams.e_pick_type = tagCallBackParams::E_PICK_TYPE_FOUCS_POINT;
                    _tagCallBackParams.m_focus_point = getPlanetCoordinatesToBaseCoordinates(m_focusPoint);
                    m_pOSGHandler->m_pSenceData->PickNodePointCallBack(_tagCallBackParams);
                }                
                setCameraFocusType(E_CAMERA_FOCUS_PLANET_SURFACE_POINT);
                double _distance = (dis - getCurrentousNodeRadius());
                {
                    if(_distance<0)
                    {
                        _distance = -_distance;
                    }
                    osg::Vec3d global_lookAtDirect = (global_eye - global_pos);
//                    osg::Vec3d global_lookAtDirect = global_pos - global_planet_center_pt;
//                    if(geodeo_modelTypeVal == 2)
//                    {
//                        global_lookAtDirect = -global_lookAtDirect;
//                    }
                    global_lookAtDirect.normalize();
                    osg::Matrixd eye_transfrom_matrix = osg::Matrixd::identity();
                    eye_transfrom_matrix.makeTranslate(global_lookAtDirect * _distance);

                    osg::Vec3d camera_eye = global_pos + osg::Vec3d(0,0,0) * eye_transfrom_matrix;
                    tagCameraViewInfo cameraView;
                    cameraView.m_cameraEye = getPlanetCoordinatesToBaseCoordinates(camera_eye);
                    cameraView.m_cameraCenter = getPlanetCoordinatesToBaseCoordinates(global_pos);
                    cameraView.m_cameraUp = _cameraUp;

                    setCameraFocus(cameraView);
                }
            }
            if(m_pOSGHandler)
            {
                tagCallBackParams _tagCallBackParams{tagCallBackParams::E_PICK_TYPE_PICK_PIONT_TO_FOUCS,
                                                     mouseX,
                                                     mouseY,
                                                     global_eye,
                                                     local_pos,
                                                     geodeo_groupName,
                                                     local_eye};
                m_pOSGHandler->m_pSenceData->PickNodePointCallBack(_tagCallBackParams);
            }
        }
    }
}
bool UserCustomEventHandler::getPickNode(const osgUtil::LineSegmentIntersector::Intersections &intersections,
                                         osg::Vec3d& mouseWorldPosition_origin,
                                         std::vector<osg::ref_ptr<osg::MatrixTransform> >& geodeo_matrixTransforms,
                                         std::string& geodeo_groupName,
                                         double &_planet_coordinate_radius,
                                         int& geodeo_modelTypeVal,
                                         osg::ref_ptr<osg::Node> &selectNode)
{
    struct tagPickGeode
    {
        std::vector<osg::ref_ptr<osg::MatrixTransform> > geodeo_matrixTransforms;
        double geodeo_planet_coordinate_radius = 1;
        std::string geodeo_groupName;
        int geodeo_modelTypeVal;
        osg::ref_ptr<osg::Node> geodeo_Node;
    };
    std::vector<std::string> pick_stacks;
    std::unordered_map<std::string, tagPickGeode> pickgeodes;
    for (osgUtil::LineSegmentIntersector::Intersections::const_reverse_iterator hitr = intersections.rbegin(); hitr != intersections.rend(); ++hitr)
    {
        if (!hitr->nodePath.empty())
        {
            const osg::NodePath&np = hitr->nodePath;
            for (int i = 0; i < np.size(); i++)
            {
                osg::Node*nd = dynamic_cast<osg::Node*>(np[i]);
                if (nd)
                {
                    osg::ref_ptr<osg::Geode> pGeode = dynamic_cast<osg::Geode*>(nd);
                    if(pGeode.valid())
                    {
                        bool bGeodePickDisable = false;
                        bool bExist = pGeode->getUserValue<bool>(GEODE_PICK_DISABLE, bGeodePickDisable);
                        if(bExist && bGeodePickDisable)
                        {
                           continue;
                        }
                        mouseWorldPosition_origin = hitr->getWorldIntersectPoint();
                        osg::ref_ptr<osg::MatrixTransform> pMatrixTransform = getParentMatrixTransform(nd);
                        if(pMatrixTransform.valid())
                        {
                            std::string nodename = pGeode->getName();
                            auto pickgeodes_itor = pickgeodes.find(nodename);
                            if(pickgeodes_itor == pickgeodes.end())
                            {
                               tagPickGeode _tagPickGeode;
                               _tagPickGeode.geodeo_groupName = nodename;
                               bool bNodeSelect = isNodeSelect(pGeode, _tagPickGeode.geodeo_matrixTransforms, _tagPickGeode.geodeo_planet_coordinate_radius, _tagPickGeode.geodeo_groupName);
                               if(bNodeSelect)
                               {
                                   _tagPickGeode.geodeo_Node = pGeode;
                                   pGeode->getUserValue(DISPLAY_MODEL_TYPE, _tagPickGeode.geodeo_modelTypeVal);
                                   pick_stacks.push_back(nodename);
                                   pickgeodes.insert(std::make_pair(nodename, std::move(_tagPickGeode)));
                               }
                            }
                        }
                    }
                    else
                    {
                        osg::ref_ptr<osgEarth::MapNode> pMapNodeGeode = dynamic_cast<osgEarth::MapNode*>(nd);
                        if(pMapNodeGeode.valid())
                        {
                            bool bGeodePickDisable = false;
                            bool bExist = pMapNodeGeode->getUserValue<bool>(GEODE_PICK_DISABLE, bGeodePickDisable);
                            if(bExist && bGeodePickDisable)
                            {
                               continue;
                            }
                            mouseWorldPosition_origin = hitr->getWorldIntersectPoint();
                            osg::ref_ptr<osg::MatrixTransform> pMatrixTransform = getParentMatrixTransform(nd);
                            if(pMatrixTransform.valid())
                            {
                               std::string nodename = pMapNodeGeode->getName();
                               auto pickgeodes_itor = pickgeodes.find(nodename);
                               if(pickgeodes_itor == pickgeodes.end())
                               {
                                   tagPickGeode _tagPickGeode;
                                   _tagPickGeode.geodeo_groupName = nodename;
                                   bool bNodeSelect = isNodeSelect(pMapNodeGeode, _tagPickGeode.geodeo_matrixTransforms, _tagPickGeode.geodeo_planet_coordinate_radius, _tagPickGeode.geodeo_groupName);
                                   if(bNodeSelect)
                                   {
                                       _tagPickGeode.geodeo_Node = pMapNodeGeode;
                                       pMapNodeGeode->getUserValue(DISPLAY_MODEL_TYPE, _tagPickGeode.geodeo_modelTypeVal);
                                       pick_stacks.push_back(nodename);
                                       pickgeodes.insert(std::make_pair(nodename, std::move(_tagPickGeode)));
                                   }
                               }
                            }
                        }
                    }
                }
            }
        }
    }

    bool  bSelect = false;
    if(!pick_stacks.empty())
    {
        const tagPickGeode& picknode = pickgeodes.at(pick_stacks.at(pick_stacks.size() - 1));
        geodeo_matrixTransforms = picknode.geodeo_matrixTransforms;
        _planet_coordinate_radius = picknode.geodeo_planet_coordinate_radius;
        geodeo_groupName = picknode.geodeo_groupName;
        selectNode = picknode.geodeo_Node;
        bSelect = true;
        std::cout<<" pick node "<<picknode.geodeo_groupName<<" "<<picknode.geodeo_modelTypeVal<<std::endl;
    }
    return bSelect;
}

void UserCustomEventHandler::pickToMouseClick(const osgGA::GUIEventAdapter &ea)
{
    float mouseX = ea.getX();
    float mouseY = ea.getY();

    osgUtil::LineSegmentIntersector::Intersections intersections;
    if (m_pViewer->computeIntersections(mouseX, mouseY, intersections))
    {        
        osg::Vec3d mouseWorldPosition_origin;
        std::vector<osg::ref_ptr<osg::MatrixTransform> > geodeo_matrixTransforms;
        std::string geodeo_groupName;
        double geodeo_planet_coordinate_radius;
        int geodeo_modelTypeVal;
        osg::ref_ptr<osg::Node> selectNode;
        bool bSelect = getPickNode(intersections, mouseWorldPosition_origin, geodeo_matrixTransforms, geodeo_groupName, geodeo_planet_coordinate_radius, geodeo_modelTypeVal, selectNode);

        osg::Vec3d mouseWorldPosition = getBaseCoordinatesToPlanetCoordinates(mouseWorldPosition_origin);
        if(!bSelect)
        {
            std::cout<<" unselect ---- ["<<mouseWorldPosition.x()<<" "<<mouseWorldPosition.y()<<" "<<mouseWorldPosition.z()<<"]"<<"\n";

            if(m_pOSGHandler)
            {
                tagCallBackParams _tagCallBackParams{tagCallBackParams::E_PICK_TYPE_MOUSE_CLICK,
                                                     mouseX,
                                                     mouseY,
                                                     osg::Vec3d(),
                                                     osg::Vec3d(),
                                                     "",
                                                     osg::Vec3d()};

                m_pOSGHandler->m_pSenceData->PickNodePointCallBack(_tagCallBackParams);
            }
        }
        else
        {
            osg::Vec3d mouseWorldPosition_sub = getParentCoordinatesToChildCoordinates(mouseWorldPosition, geodeo_matrixTransforms);
            if(m_pOSGHandler)
            {
                tagCallBackParams _tagCallBackParams{tagCallBackParams::E_PICK_TYPE_PICK_PIONT,
                                                     mouseX,
                                                     mouseY,
                                                     mouseWorldPosition,
                                                     mouseWorldPosition_sub,
                                                     geodeo_groupName,
                                                     osg::Vec3d()};

                m_pOSGHandler->m_pSenceData->PickNodePointCallBack(_tagCallBackParams);
            }
        }
    }
    else
    {
        if(m_pOSGHandler)
        {

            tagCallBackParams _tagCallBackParams{tagCallBackParams::E_PICK_TYPE_MOUSE_CLICK,
                                                 mouseX,
                                                 mouseY,
                                                 osg::Vec3d(),
                                                 osg::Vec3d(),
                                                 "",
                                                 osg::Vec3d()};

            m_pOSGHandler->m_pSenceData->PickNodePointCallBack(_tagCallBackParams);
        }
    }
}

bool UserCustomEventHandler::doNodeSelect(osg::ref_ptr<osg::Node> switchParentNode,
                                          std::string &groupName)
{
    bool bSelect = false;
    if (switchParentNode)
    {
        groupName = switchParentNode->getName();
        bSelect = setCurrentSelectNode(switchParentNode);
    }
    return bSelect;
}

bool UserCustomEventHandler::isNodeSelect(osg::ref_ptr<osg::Node> switchParentNode,
                                          std::vector<osg::ref_ptr<osg::MatrixTransform>>& matrixTransforms,
                                          double& _planet_coordinate_radius,
                                          std::string& groupName)
{

    bool bSelect = isElementNode(switchParentNode);
    if(bSelect)
    {
        groupName = switchParentNode->getName();
        switchParentNode->getUserValue<double>(PLANET_RADIUS_COORDINATE, _planet_coordinate_radius);
        getRecursionParentMatrixTransforms(switchParentNode, matrixTransforms);
    }
    return bSelect;
}

osg::Vec3d UserCustomEventHandler::screen2WorldEx(osg::Vec3d screenPoint)//将屏幕坐标转换到世界坐标
{
    osg::Vec3d vec3;
    osg::ref_ptr<osg::Camera> camera = m_pViewer->getCamera();
    //osg::Vec3d vScreen(x,y, 0);
    osg::Matrix mVPW = camera->getViewMatrix() * camera->getProjectionMatrix() * camera->getViewport()->computeWindowMatrix();
    osg::Matrix invertVPW;
    invertVPW.invert(mVPW);
    vec3 = screenPoint * invertVPW;
    return vec3;
}
osg::Vec3d UserCustomEventHandler::world2Screen(osg::Vec3d worldPoint)//世界到屏幕
{
    osg::Vec3d vec3;
    osg::ref_ptr<osg::Camera> camera = m_pViewer->getCamera();
    osg::Matrix mVPW = camera->getViewMatrix() * camera->getProjectionMatrix() * camera->getViewport()->computeWindowMatrix();
    vec3 = worldPoint * mVPW;
    return vec3;
}

osg::Vec3d UserCustomEventHandler::world2Camera(osg::Vec3d worldPoint)//世界转相机
{
    osg::Vec3d vec3;
    osg::ref_ptr<osg::Camera> camera = m_pViewer->getCamera();
    osg::Matrix mV = camera->getViewMatrix();
    vec3 = worldPoint * mV;
    return vec3;
}
osg::Vec3d UserCustomEventHandler::camera2World(osg::Vec3d cameraPoint)//相机转世界
{
    osg::Vec3d vec3;
    osg::ref_ptr<osg::Camera> camera = m_pViewer->getCamera();
    //osg::Vec3d vScreen(x,y, 0);
    osg::Matrix mV = camera->getViewMatrix();
    osg::Matrix invertmV;
    invertmV.invert(mV);
    vec3 = cameraPoint * invertmV ;
    return vec3;
}
osg::Vec3d UserCustomEventHandler::screen2Camera(osg::Vec3d screenPoint)//屏幕转相机
{
    osg::Vec3d vec3;
    osg::ref_ptr<osg::Camera> camera = m_pViewer->getCamera();
    osg::Matrix mPW = camera->getProjectionMatrix() * camera->getViewport()->computeWindowMatrix();
    osg::Matrix invertmPW;
    invertmPW.invert(mPW);
    vec3 = screenPoint * invertmPW;
    return vec3;
}
osg::Vec3d UserCustomEventHandler::camera2Screen(osg::Vec3d cameraPoint)//相机转屏幕
{
    osg::Vec3d vec3;
    osg::ref_ptr<osg::Camera> camera = m_pViewer->getCamera();
    //osg::Vec3d vScreen(x,y, 0);
    osg::Matrix mPW = camera->getProjectionMatrix() * camera->getViewport()->computeWindowMatrix();
    vec3 = cameraPoint * mPW;
    return vec3;
}

void UserCustomEventHandler::resetCameraPoint(const osg::Vec3d &cameraCenter)
{
    osg::Vec3d tmp_cameraEye = osg::Vec3d(0,0,0);
    osg::Matrixd eyetransfrom = osg::Matrixd::identity();
    eyetransfrom.makeTranslate(osg::Vec3d(0.0, -getCurrentousNodeRadius(), 0.0));
    tmp_cameraEye = cameraCenter + tmp_cameraEye * eyetransfrom;

    tagCameraViewInfo cameraView;

    cameraView.m_cameraEye = getPlanetCoordinatesToBaseCoordinates(tmp_cameraEye);
    cameraView.m_cameraCenter = getPlanetCoordinatesToBaseCoordinates(cameraCenter);
    cameraView.m_cameraUp = _cameraUp;

    setCameraFocus(cameraView);
}

void UserCustomEventHandler::focusSelectNode(const std::string &selectnodename)
{
    ModelSceneData *pModelSceneData = dynamic_cast<ModelSceneData *>(m_pOSGHandler->m_pSenceData);
    if(pModelSceneData)
    {
        std::function<void (osg::ref_ptr<osg::Node> parentnode,const std::string& selectnodename, osg::ref_ptr<osg::Node> &selectnode)> findtargetnode=[&](osg::ref_ptr<osg::Node> parentnode,const std::string& selectnodename, osg::ref_ptr<osg::Node> &selectnode)
        {
            if(parentnode)
            {
                osg::ref_ptr<osg::Group> grouproot =  parentnode->asGroup();
                if(grouproot)
                {
                    auto childnum = grouproot->getNumChildren();
                    for(int i = 0; i < childnum; i++)
                    {
                        auto childnode = grouproot->getChild(i);
                        auto nodename = childnode->getName();
                        //compare nodename is same with selectnodename
                        if(nodename == selectnodename)
                        {
                            selectnode = childnode;
                            return;
                        }
                        else
                        {
                            auto childgroup = childnode->asGroup();
                            if(childgroup)
                            {
                                findtargetnode(childgroup, selectnodename, selectnode);
                            }
                        }
                    }
                }
            }
        };

        osg::ref_ptr<osg::Node> selectnode = nullptr;

        osg::ref_ptr<osg::Group> transroot = pModelSceneData->getTransRoot();

        findtargetnode(transroot, selectnodename, selectnode);
        if(selectnode && selectnode.valid())
        {
            setCurrentSelectNode(selectnode);
        }
    }
}

void UserCustomEventHandler::focusPoint(const osg::Vec3d &pt, const double&r)
{
    m_focusPoint = pt;

    if(m_pOSGHandler)
    {
        tagCallBackParams _tagCallBackParams;

        _tagCallBackParams.e_pick_type = tagCallBackParams::E_PICK_TYPE_FOUCS_POINT;
        _tagCallBackParams.m_focus_point = getPlanetCoordinatesToBaseCoordinates(m_focusPoint);
        m_pOSGHandler->m_pSenceData->PickNodePointCallBack(_tagCallBackParams);
    }
    setCurrentousNodeRadius(r);
    const osg::Vec3d &_cameraCenter = m_focusPoint;
    osg::Vec3d tmp_cameraEye = osg::Vec3d(0,0,0);
    osg::Matrixd eyetransfrom = osg::Matrixd::identity();
    eyetransfrom.makeTranslate(osg::Vec3d(0.0, -getCurrentousNodeRadius()*2, 0.0));
    tmp_cameraEye = _cameraCenter + tmp_cameraEye * eyetransfrom;
    setCenterFocusNode(_cameraCenter,r,getCurrentousNodeRadius(),tmp_cameraEye);
}

void UserCustomEventHandler::getRecursionParentMatrixTransforms(osg::ref_ptr<osg::Node> pNode, std::vector<osg::ref_ptr<osg::MatrixTransform> > &matrixTransforms)
{
#if 0
    if (!pNode.valid())
    {
        return;
    }
    if(pNode->getNumParents() > 0)
    {
        osg::ref_ptr<osg::MatrixTransform> pMatrixTransform = dynamic_cast<osg::MatrixTransform*>(pNode->getParent(0));
        if (pMatrixTransform)
        {
            int isPlanetTransform = 0;
            bool bExist = pMatrixTransform->getUserValue(PLANET_TRANSFORM,isPlanetTransform);
            if(bExist && isPlanetTransform == 1)
            {
                matrixTransforms.push_back(pMatrixTransform);
//                std::cout<<" "<<pMatrixTransform->getName()<<std::endl;
                if(pMatrixTransform->getNumParents() > 0)
                {
                    osg::ref_ptr<osg::Group> planetGroup =  dynamic_cast<osg::Group*>(pMatrixTransform->getParent(0));
                    if(planetGroup)
                    {
                        getRecursionParentMatrixTransforms(planetGroup->asNode(), matrixTransforms);
                    }
                }
            }
        }
    }
#else
    if (!pNode.valid())
    {
        return;
    }
    auto pTransform = pNode->asTransform();
    if(pTransform)
    {
        osg::ref_ptr<osg::MatrixTransform> pMatrixTransform = dynamic_cast<osg::MatrixTransform*>(pTransform);
        if(pMatrixTransform)
        {
            int isPlanetTransform = 0;
            bool bExist = pMatrixTransform->getUserValue(PLANET_TRANSFORM,isPlanetTransform);
            if(bExist && isPlanetTransform == 1)
            {
                matrixTransforms.push_back(pMatrixTransform);
//                std::cout<<" "<<pMatrixTransform->getName()<<std::endl;
            }
        }

        if(pTransform->getNumParents() > 0)
        {
            osg::ref_ptr<osg::Group> planetGroup =  dynamic_cast<osg::Group*>(pTransform->getParent(0));
            if(planetGroup)
            {
                getRecursionParentMatrixTransforms(planetGroup->asNode(), matrixTransforms);
            }
        }
    }
    else
    {
        if(pNode->getNumParents() > 0)
        {
            osg::ref_ptr<osg::MatrixTransform> pMatrixTransform = dynamic_cast<osg::MatrixTransform*>(pNode->getParent(0));
            if (pMatrixTransform)
            {
                int isPlanetTransform = 0;
                bool bExist = pMatrixTransform->getUserValue(PLANET_TRANSFORM,isPlanetTransform);
                if(bExist && isPlanetTransform == 1)
                {
                    matrixTransforms.push_back(pMatrixTransform);
//                    std::cout<<" "<<pMatrixTransform->getName()<<std::endl;
                }
            }
            if(pNode->getParent(0)->getNumParents() > 0)
            {
                osg::ref_ptr<osg::Group> planetGroup =  dynamic_cast<osg::Group*>(pNode->getParent(0)->getParent(0));
                if(planetGroup)
                {
                    getRecursionParentMatrixTransforms(planetGroup->asNode(), matrixTransforms);
                }
            }
        }
    }
#endif
}

bool UserCustomEventHandler::isElementNode(osg::ref_ptr<osg::Node> pNode)
{
    bool bSelect = false;
    if (pNode.valid())
    {
        int modelTypeVal;
        bool bExist = pNode->getUserValue(DISPLAY_MODEL_TYPE, modelTypeVal);
        if(bExist)
        {
            switch (modelTypeVal)
            {
            case 0:
            case 1:
            case 2:
            {
                bSelect = true;
            }
            break;
            default:
                break;
            }
        }
    }
    return bSelect;
}

osg::ref_ptr<osg::MatrixTransform> UserCustomEventHandler::getParentMatrixTransform(osg::ref_ptr<osg::Node> pNode)
{
    if (!pNode.valid() || pNode->getNumParents() <= 0)
    {
        return nullptr;
    }
    osg::ref_ptr<osg::MatrixTransform> pMatrixTransform = dynamic_cast<osg::MatrixTransform*>(pNode->getParent(0));
    if (pMatrixTransform)
    {
        int isPlanetTransform = 0;
        bool bExist = pMatrixTransform->getUserValue(PLANET_TRANSFORM,isPlanetTransform);
        if(bExist && isPlanetTransform == 1)
        {
            return pMatrixTransform;
        }
    }
    return getParentMatrixTransform(pNode->getParent(0)->asNode());
}

osg::Vec3d UserCustomEventHandler::getParentCoordinatesToChildCoordinates(const osg::Vec3d &src_pt, const std::vector<osg::ref_ptr<osg::MatrixTransform> >& matrixTransforms, int recursionlevel)
{
    osg::Vec3d dst_pt = src_pt;
    recursionlevel = 0;
    if(!matrixTransforms.empty())
    {
        for(int ii  = matrixTransforms.size() - 1; ii >= recursionlevel; ii--)
        {
            osg::Matrix worldMatrix = matrixTransforms.at(ii)->getMatrix();
            dst_pt = dst_pt * osg::Matrix::inverse(worldMatrix);
        }
    }
    return dst_pt;
}

osg::Vec3d UserCustomEventHandler::getChildCoordinatesToParentCoordinates(const osg::Vec3d &src_pt, const std::vector<osg::ref_ptr<osg::MatrixTransform> >& matrixTransforms, int recursionlevel)
{
    osg::Vec3d dst_pt = src_pt;
    recursionlevel = 0;
    if(!matrixTransforms.empty())
    {
        for(int ii  = matrixTransforms.size() - 1; ii >= recursionlevel; ii--)
        {
            osg::Matrix worldMatrix = matrixTransforms.at(ii)->getMatrix();
            dst_pt = dst_pt * worldMatrix;
        }
    }
    return dst_pt;
}


osg::Vec3d UserCustomEventHandler::getBaseCoordinatesToPlanetCoordinates(const osg::Vec3d &src_pt)
{
    osg::Vec3d dst_pt = src_pt;
    ModelSceneData * pModelSceneData = dynamic_cast<ModelSceneData*>(m_pOSGHandler->m_pSenceData);
    if(pModelSceneData)
    {
        osg::ref_ptr<osg::MatrixTransform> pBaseMatrixTransform =  dynamic_cast<osg::MatrixTransform*>(pModelSceneData->getTransRoot()->asTransform());
        if(pBaseMatrixTransform)
        {
            osg::Matrix worldMatrix = pBaseMatrixTransform->getMatrix();
            dst_pt = dst_pt * osg::Matrix::inverse(worldMatrix);
        }
    }
    return dst_pt;
}

osg::Vec3d UserCustomEventHandler::getPlanetCoordinatesToBaseCoordinates(const osg::Vec3d &src_pt)
{
    osg::Vec3d dst_pt = src_pt;
    ModelSceneData * pModelSceneData = dynamic_cast<ModelSceneData*>(m_pOSGHandler->m_pSenceData);
    if(pModelSceneData)
    {
        osg::ref_ptr<osg::MatrixTransform> pBaseMatrixTransform =  dynamic_cast<osg::MatrixTransform*>(pModelSceneData->getTransRoot()->asTransform());
        if(pBaseMatrixTransform)
        {
            osg::Matrix worldMatrix = pBaseMatrixTransform->getMatrix();
            dst_pt = dst_pt * worldMatrix;
        }
    }
    return dst_pt;
}


void UserCustomEventHandler::zoom(const float &zoomFactor)
{
    double fovy;
    double aspectRatio;
    double zNear;
    double zFar;
    m_pCamera->getProjectionMatrixAsPerspective(fovy, aspectRatio, zNear,  zFar);
    float currentFovY = fovy;
    double newFovY = std::max(0.0000000000001f, std::min(30.0f, currentFovY * zoomFactor));

    zNear = g_zNear;
    zFar = g_zFar;
    aspectRatio = static_cast<double>(m_pCamera->getViewport()->width()) / static_cast<double>(m_pCamera->getViewport()->height());

    if(m_pOrbitManipulator )
    {
        if(newFovY < 0.05)
        {
            m_pOrbitManipulator->setAllowThrow(false);
        }
        else
        {
            m_pOrbitManipulator->setAllowThrow(true);
        }
    }
    osg::Matrixd matrix = osg::Matrix::perspective(newFovY, aspectRatio, zNear, zFar);
    m_pCamera->setProjectionMatrix(matrix);
}

void UserCustomEventHandler::cameraprintf()
{
    if(m_pOrbitManipulator )
    {
        osg::Vec3d manipulatoreye;
        osg::Vec3d manipulatorcenter;
        osg::Vec3d manipulatorup;

        m_pOrbitManipulator->getHomePosition(manipulatoreye, manipulatorcenter, manipulatorup);

        double fovy;
        double aspectRatio;
        double zNear;
        double zFar;
        m_pCamera->getProjectionMatrixAsPerspective(fovy, aspectRatio, zNear,  zFar);
        double distance = m_pOrbitManipulator->getDistance();
        osg::Vec3d eye;
        osg::Vec3d center;
        osg::Vec3d up;
        auto _ComputeNearFarMode =  m_pOSGHandler->m_pCamera->getComputeNearFarMode();
        m_pCamera->getViewMatrixAsLookAt(eye, center, up,distance);
        std::cout<<"zoom fovY "<<fovy<<" aspectRatio "<<aspectRatio<<" zNear "<<zNear<<" zFar "<<zFar<<"\n"
                  <<" eye ["<<eye.x()<<" "<<eye.y()<<" "<<eye.z()<<"]\n"
                  <<" center ["<<center.x()<<" "<<center.y()<<" "<<center.z()<<"]"<<" "<<distance<<"\n"
                  <<" m_focusPoint ["<<m_focusPoint.x()<<" "<<m_focusPoint.y()<<" "<<m_focusPoint.z()<<"]\n"
                  <<" _eye ["<<manipulatoreye.x()<<" "<<manipulatoreye.y()<<" "<<manipulatoreye.z()<<"]\n"
                  <<" _center ["<<manipulatorcenter.x()<<" "<<manipulatorcenter.y()<<" "<<manipulatorcenter.z()<<"]\n"
                  <<" ComputeNearFarMode "<<_ComputeNearFarMode<<std::endl;
    }
}

void UserCustomEventHandler::setCurrentousNodeRadius(double _current_focus_radius)
{
    m_current_focus_radius = _current_focus_radius;
    m_current_focus_radius = m_current_focus_radius<1.0?1.0:m_current_focus_radius;
}

void UserCustomEventHandler::setCurrentFocusNode(osg::ref_ptr<osg::Node> _currentSelectNode)
{
    if(m_bCtrlPressed)
    {
        osg::ref_ptr<osgEarth::MapNode> pMapNodeGeode = dynamic_cast<osgEarth::MapNode*>(_currentSelectNode.get());
        if(pMapNodeGeode.valid())
        {
            m_pOSGHandler->m_pViewer->setCameraManipulator(_em);


//            double fovy;
//            double aspectRatio;
//            double zNear;
//            double zFar;
//            m_pCamera->getProjectionMatrixAsPerspective(fovy, aspectRatio, zNear,  zFar);
//            double min_distance = m_pOSGHandler->m_pUserCustomEventHandler->getCurrentousNodeRadius();
//            osg::Matrixd matrix = osg::Matrix::perspective(fovy, aspectRatio, 100, zFar);
//            m_pCamera->setProjectionMatrix(matrix);


//            class TextDepthFixVisitor : public osg::NodeVisitor
//            {
//            public:
//                TextDepthFixVisitor() : osg::NodeVisitor(osg::NodeVisitor::TRAVERSE_ALL_CHILDREN) {}

//                virtual void apply(osg::MatrixTransform& geode)
//                {
//                    GraphicUtil::TextNode* text = dynamic_cast<GraphicUtil::TextNode*>(&geode);
//                    if (text)
//                    {
//                        std::cout<<text->getText()<<"visiable false"<<std::endl;
//                        text->setVisible(false);
//                    }
//                    traverse(geode);
//                }
//            };

//            osg::ref_ptr<osg::MatrixTransform> _MatrixTransform_scale = dynamic_cast<osg::MatrixTransform*>(pMapNodeGeode->getParent(0));
//            if(_MatrixTransform_scale)
//            {
//                osg::ref_ptr<osg::MatrixTransform> _MatrixTransform_pos = dynamic_cast<osg::MatrixTransform*>(_MatrixTransform_scale->getParent(0));
//                if(_MatrixTransform_pos)
//                {
//                    osg::ref_ptr<osg::Switch> _Switch = dynamic_cast<osg::Switch*>(_MatrixTransform_pos->getParent(0));
//                    if(_Switch)
//                    {
//                        osg::ref_ptr<osg::MatrixTransform> _MatrixTransform_root = dynamic_cast<osg::MatrixTransform*>(_Switch->getParent(0));
//                        if(_MatrixTransform_root)
//                        {
//                            // 应用访问器修复所有文本节点
//                            TextDepthFixVisitor depthFixer;
//                            _MatrixTransform_root->accept(depthFixer);
//                        }
//                    }
//                }
//            }
        }
        else
        {
            m_pOSGHandler->m_pViewer->setCameraManipulator(m_pCameraManipulator);
        }
    }
    else
    {
//        osg::ref_ptr<osgEarth::MapNode> pMapNodeGeode = dynamic_cast<osgEarth::MapNode*>(_currentSelectNode.get());
//        if(pMapNodeGeode.valid())
//        {
//            class TextDepthFixVisitor : public osg::NodeVisitor
//            {
//            public:
//                TextDepthFixVisitor() : osg::NodeVisitor(osg::NodeVisitor::TRAVERSE_ALL_CHILDREN) {}

//                virtual void apply(osg::MatrixTransform& geode)
//                {
//                    GraphicUtil::TextNode* text = dynamic_cast<GraphicUtil::TextNode*>(&geode);
//                    if (text)
//                    {
//                        std::cout<<text->getText()<<"visiable true"<<std::endl;
//                        text->setVisible(true);
//                    }
//                    traverse(geode);
//                }
//            };

//            osg::ref_ptr<osg::MatrixTransform> _MatrixTransform_scale = dynamic_cast<osg::MatrixTransform*>(pMapNodeGeode->getParent(0));
//            if(_MatrixTransform_scale)
//            {
//                osg::ref_ptr<osg::MatrixTransform> _MatrixTransform_pos = dynamic_cast<osg::MatrixTransform*>(_MatrixTransform_scale->getParent(0));
//                if(_MatrixTransform_pos)
//                {
//                    osg::ref_ptr<osg::Switch> _Switch = dynamic_cast<osg::Switch*>(_MatrixTransform_pos->getParent(0));
//                    if(_Switch)
//                    {
//                        osg::ref_ptr<osg::MatrixTransform> _MatrixTransform_root = dynamic_cast<osg::MatrixTransform*>(_Switch->getParent(0));
//                        if(_MatrixTransform_root)
//                        {
//                            // 应用访问器修复所有文本节点
//                            TextDepthFixVisitor depthFixer;
//                            _MatrixTransform_root->accept(depthFixer);
//                        }
//                    }
//                }
//            }
//        }
        m_pOSGHandler->m_pViewer->setCameraManipulator(m_pCameraManipulator);
    }

    m_currentSelectNode = _currentSelectNode;
    m_currentSelectNode->getUserValue<double>(PLANET_RADIUS_COORDINATE, m_current_focus_radius);
    if(m_pOSGHandler)
    {
        tagCallBackParams _tagCallBackParams;

        _tagCallBackParams.e_pick_type = tagCallBackParams::E_PICK_TYPE_FOUCS_NODE;
        _tagCallBackParams.m_focus_node = _currentSelectNode;
        m_pOSGHandler->m_pSenceData->PickNodePointCallBack(_tagCallBackParams);
    }
}

void UserCustomEventHandler::getCameraAreaInfo()
{
    if(m_pOrbitManipulator && m_pCamera )
    {
        double distance = m_pOrbitManipulator->getDistance();

        double fovy, aspect, nearPlane, farPlane;
        m_pCamera->getProjectionMatrixAsPerspective(fovy, aspect, nearPlane, farPlane);

        // 将 fov 转换为弧度
        //double fov = 2.0 * atan(_planet_coordinate_radius / distance) * (180.0 / M_PI);
        double angleInRadians = osg::DegreesToRadians(fovy/2);

        // 计算 _planet_coordinate_radius
        double planetCoordinateRadius = distance * std::tan(angleInRadians);

        tagCallBackParams _tagCallBackParams{tagCallBackParams::E_PICK_TYPE_CAMERA_RECT,
                                             0,
                                             0,
                                             osg::Vec3d(planetCoordinateRadius, 0, 0),
                                             osg::Vec3d(),
                                             "",
                                             osg::Vec3d()};

        m_pOSGHandler->m_pSenceData->PickNodePointCallBack(_tagCallBackParams);
    }
}

double UserCustomEventHandler::getCurrentousNodeRadius()
{
    switch (m_pOSGHandler->m_pUserCustomEventHandler->getCameraFocusType())
    {
    case E_CAMERA_FOCUS_PLANET_CENTER:
    {
        return m_current_focus_radius;
    }break;
    case E_CAMERA_FOCUS_PLANET_SURFACE_POINT:
    {
        return m_current_focus_radius;
    }break;
    case E_CAMERA_FOCUS_SPACE_POINT:
    {
        return m_current_focus_radius;
    }break;
    default:
        break;
    }
    return m_current_focus_radius;
}


