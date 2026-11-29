#pragma execution_character_set("utf-8")
#include "TravelManipulatorEx.h"
#include <QString>
#include "UserCustomEventHandler.h"
#include "SceneData.h"
TravelManipulatorEx::TravelManipulatorEx(OSGHandler* _pOSGHandler)
    :m_pOSGHandler(_pOSGHandler),
    m_bCtrlPressed(false),
    m_bShiftPressed(false)
{
//        setMinimumDistance(0.000000000000001);
}

TravelManipulatorEx::~TravelManipulatorEx()
{
}

bool TravelManipulatorEx::handle(const osgGA::GUIEventAdapter& ea, osgGA::GUIActionAdapter& us)
{
    m_pViewer = dynamic_cast<osgViewer::Viewer*> (&us);
    if (nullptr == m_pViewer)
    {
        return false;
    }
    m_pCamera = m_pViewer->getCamera();
    if (nullptr == m_pCamera)
    {
        return false;
    }

    switch (ea.getEventType())
    {
    case osgGA::GUIEventAdapter::KEYDOWN:
    {
        switch (ea.getKey())
        {
        case osgGA::GUIEventAdapter::KEY_Control_L:m_bCtrlPressed = true; break;
        case osgGA::GUIEventAdapter::KEY_Shift_L:m_bShiftPressed = true; break;
        case osgGA::GUIEventAdapter::KEY_Space:
        {
        }break;
        }
    }
    break;
    case osgGA::GUIEventAdapter::KEYUP:
    {
        switch (ea.getKey())
        {
        case osgGA::GUIEventAdapter::KEY_Control_L:m_bCtrlPressed = false; break;
        case osgGA::GUIEventAdapter::KEY_Shift_L:m_bShiftPressed = false; break;
        }
    }
    break;
    case osgGA::GUIEventAdapter::SCROLL:
    {
        if(ea.getScrollingMotion() == osgGA::GUIEventAdapter::SCROLL_UP)
        {
            zoomOut();
        }
        else if(ea.getScrollingMotion() == osgGA::GUIEventAdapter::SCROLL_DOWN)
        {
            zoomIn();
        }
        return true;
    }
    break;
    case osgGA::GUIEventAdapter::PUSH:
    {
        switch (ea.getButton())
        {
        case osgGA::GUIEventAdapter::LEFT_MOUSE_BUTTON:
        {
            m_lbuttonDown = true;
            return handleMousePush(ea,us);
        }break;
        case osgGA::GUIEventAdapter::RIGHT_MOUSE_BUTTON:
        {
            m_rButtonDown = true;
        }break;
        case osgGA::GUIEventAdapter::MIDDLE_MOUSE_BUTTON:
        {
            m_mButtonDown = true;
            m_startX = ea.getX();
            m_startY = ea.getY();
            return true;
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
            return handleMouseRelease(ea,us);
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
    case osgGA::GUIEventAdapter::MOVE:
    {
    }
    break;

    case osgGA::GUIEventAdapter::DOUBLECLICK:
    {
        switch (ea.getButton())
        {
        case osgGA::GUIEventAdapter::LEFT_MOUSE_BUTTON:
        {
//            if (m_bCtrlPressed)
//            {
//                this->setCenterByMousePointerIntersection( ea, us );
//            }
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
    }
    break;
    case osgGA::GUIEventAdapter::DRAG:
    {
        if(m_lbuttonDown)
        {
            return handleMouseDrag(ea,us);
        }
        if(m_rButtonDown)
        {
            return true;
        }

        if(m_mButtonDown)
        {
            // 更新起始位置
            m_startX = ea.getX();
            m_startY = ea.getY();
            return true;
        }
    }
    break;
    default:
        break;
    }
    return osgGA::OrbitManipulator::handle(ea,us);
}


void TravelManipulatorEx::updateCamera(osg::Camera &camera)
{
    double fovy;
    double aspectRatio;
    double zNear;
    double zFar;
    camera.getProjectionMatrixAsPerspective(fovy, aspectRatio, zNear,  zFar);
    double min_distance = m_pOSGHandler->m_pUserCustomEventHandler->getCurrentousNodeRadius();
//    if(m_pOSGHandler->m_pUserCustomEventHandler->getCameraFocusType() == E_CAMERA_FOCUS_PLANET_SURFACE_POINT)
//    {
//        zNear = g_min_zNear;
////        if(_distance / min_distance > 0.7)
////        {
////            zNear = min_distance * 0.1;
////        }
//    }
//    else
    {
//        zNear = min_distance * Z_NEAR_SCALE;
//        zNear = _distance - min_distance;
        if(_distance / min_distance > 1.5)
        {
            zNear = min_distance * 0.5;
        }
        else
        {
            zNear = g_min_zNear;
        }
    }

    osg::Matrixd matrix = osg::Matrix::perspective(fovy, aspectRatio, zNear, zFar);
    camera.setProjectionMatrix(matrix);
    osgGA::OrbitManipulator::updateCamera(camera);
}

bool TravelManipulatorEx::handleMouseMove( const osgGA::GUIEventAdapter& ea, osgGA::GUIActionAdapter& us )
{
    m_lbtnstartX = ea.getX();
    m_lbtnstartY = ea.getY();
    return osgGA::OrbitManipulator::handleMouseMove(ea,us);
}

bool TravelManipulatorEx::handleMouseDrag( const osgGA::GUIEventAdapter& ea, osgGA::GUIActionAdapter& us )
{
    float dx = ea.getX() - m_lbtnstartX;
    float dy = ea.getY() - m_lbtnstartY;

    if(m_pOSGHandler->m_pUserCustomEventHandler->getCameraFocusType() == E_CAMERA_FOCUS_PLANET_CENTER)
    {
        double min_distance = m_pOSGHandler->m_pUserCustomEventHandler->getCurrentousNodeRadius() * (1.0 + Z_NEAR_SCALE);
        double distanceRatio = (_distance-min_distance) / min_distance;
        if(distanceRatio < 0.05)
        {
            double rotatecoeff = distanceRatio*0.001;
            osg::Quat rotation = osg::Quat(dx * rotatecoeff, osg::Vec3d(0, -1, 0)) * osg::Quat(dy * rotatecoeff, osg::Vec3d(1, 0, 0));
            const osg::Quat& currentRotation = this->getRotation();
            osg::Quat newRotation = rotation*currentRotation;
            this->setRotation(newRotation);
            m_lbtnstartX = ea.getX();
            m_lbtnstartY = ea.getY();
            //        addMouseEvent(ea);
            _thrown = false;
            this->setAllowThrow(false);
            return false;
        }
        else
        {
            this->setAllowThrow(true);
            return osgGA::OrbitManipulator::handleMouseDrag(ea,us);
        }
    }
    else
    {
        this->setAllowThrow(true);
        return osgGA::OrbitManipulator::handleMouseDrag(ea,us);
    }
}

bool TravelManipulatorEx::handleMousePush( const osgGA::GUIEventAdapter& ea, osgGA::GUIActionAdapter& us )
{
    m_lbtnstartX = ea.getX();
    m_lbtnstartY = ea.getY();
    return osgGA::OrbitManipulator::handleMousePush(ea,us);
}

bool TravelManipulatorEx::handleMouseRelease( const osgGA::GUIEventAdapter& ea, osgGA::GUIActionAdapter& us )
{
    m_lbtnstartX = ea.getX();
    m_lbtnstartY = ea.getY();
    return osgGA::OrbitManipulator::handleMouseRelease(ea,us);
}



void TravelManipulatorEx::zoomIn()
{
    double min_distance = m_pOSGHandler->m_pUserCustomEventHandler->getCurrentousNodeRadius() * (1.0 + Z_NEAR_SCALE);
    if(m_pOSGHandler->m_pUserCustomEventHandler->getCameraFocusType() == E_CAMERA_FOCUS_PLANET_SURFACE_POINT)
    {
        min_distance = g_min_zNear;
    }
    if(_distance >= min_distance)
    {
        // 定义缩放参数
        const double PRECISE_ZOOM = 0.99999;  // 精确缩放因子
        const double BASE_ZOOM = 0.9;         // 基础缩放因子
        const double MIN_RATIO = 1.0;         // 最小距离比率
        const double MAX_RATIO = 2.0;         // 最大距离比率
        // 计算当前距离比率
        double ratio = _distance / min_distance;
        // 计算缩放因子 - 夹在一个范围内的线性插值
        double t = std::clamp((ratio - MIN_RATIO) / (MAX_RATIO - MIN_RATIO), 0.0, 1.0);
        double zoomFactor = PRECISE_ZOOM * (1.0 - t) + BASE_ZOOM * t;

        // 应用缩放
        double newDistance = std::max(min_distance, _distance * zoomFactor);
        setDistance(newDistance);

//        std::cout << "zoom in " << getDistance() << " zoomFactor " << zoomFactor << "\n";
    }
}

void TravelManipulatorEx::zoomOut()
{
   if(m_pCamera)
   {
       double fovy;
       double aspectRatio;
       double zNear;
       double zFar;
       bool bok = m_pCamera->getProjectionMatrixAsPerspective(fovy, aspectRatio, zNear,  zFar);
       if(fovy>30-1)
       {
            double min_distance = m_pOSGHandler->m_pUserCustomEventHandler->getCurrentousNodeRadius() * (1.0 + Z_NEAR_SCALE);
            if(m_pOSGHandler->m_pUserCustomEventHandler->getCameraFocusType() == E_CAMERA_FOCUS_PLANET_SURFACE_POINT)
            {
                min_distance = g_min_zNear;
            }
            const double PRECISE_ZOOM = 0.99999;  // 精确缩放因子
            const double BASE_ZOOM = 0.9;         // 基础缩放因子
            const double MIN_RATIO = 1.0;         // 最小距离比率
            const double MAX_RATIO = 2.0;         // 最大距离比率

            // 计算当前距离比率
            double ratio = _distance / min_distance;

            // 计算缩放因子 - 夹在一个范围内的线性插值
            double t = std::clamp((ratio - MIN_RATIO) / (MAX_RATIO - MIN_RATIO), 0.0, 1.0);
            double zoomFactor = PRECISE_ZOOM * (1.0 - t) + BASE_ZOOM * t;

            // 应用缩放
            double newDistance = _distance / zoomFactor;
            setDistance(newDistance);

//            std::cout << "zoom out " << getDistance() << " zoomFactor " << zoomFactor << "\n";
       }
   }
}

