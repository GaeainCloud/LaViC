#pragma execution_character_set("utf-8")
#include "TravelManipulator.h"
#include <QString>
#include "UserCustomEventHandler.h"

TravelManipulator::TravelManipulator(const bool& _bEnableCustomZoom)
    :m_bCtrlPressed(false),
    m_bShiftPressed(false),
    m_bEnableCustomManipulator(_bEnableCustomZoom)
{
    if(_bEnableCustomZoom)
    {
        setMinimumDistance(0.000000000000001);
    }
}

TravelManipulator::~TravelManipulator()
{
}

bool TravelManipulator::handle(const osgGA::GUIEventAdapter& ea, osgGA::GUIActionAdapter& us)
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
    }
    break;
    case osgGA::GUIEventAdapter::PUSH:
    {
        if(m_bEnableCustomManipulator)
        {
            switch (ea.getButton())
            {
            case osgGA::GUIEventAdapter::LEFT_MOUSE_BUTTON:
            {
                m_lbuttonDown = true;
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
    case osgGA::GUIEventAdapter::MOVE:
    {
    }
    break;
	case osgGA::GUIEventAdapter::DRAG:
    {
        if(m_bEnableCustomManipulator)
        {
            if(m_lbuttonDown)
            {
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
        else
        {
            if (m_bCtrlPressed)
            {
                return false;
            }
        }
	}
    break;
	default:
		break;
	}
	return osgGA::TrackballManipulator::handle(ea,us);
}
