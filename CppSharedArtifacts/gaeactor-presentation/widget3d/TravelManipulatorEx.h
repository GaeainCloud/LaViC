#ifndef TRAVELMANIPULATOREX_H
#define TRAVELMANIPULATOREX_H
#include <iostream>
#include <osg/Node>
#include <osgViewer/Viewer>
#include <osg/Geode>
#include <osg/Geometry>
#include <osg/Light>
#include <osg/Group>
#include <osg/LightSource>
#include <osg/BoundingSphere>
#include <osg/BoundingBox>
#include <osgDB/ReadFile>
#include <osgDB/WriteFile>
#include <osgUtil/Optimizer>
#include <osg/MatrixTransform>
#include <osg/StateSet>
#include <osgGA/CameraManipulator>
#include <osgGA/GUIEventAdapter>
#include <osgGA/GUIActionAdapter>
#include <osgGA/GUIEventHandler>
#include <osgViewer/ViewerEventHandlers>
#include <osgGA/TrackballManipulator>
class OSGHandler;


class TravelManipulatorEx :public osgGA::OrbitManipulator
{
public:
    TravelManipulatorEx(OSGHandler* _pOSGHandler);
    ~TravelManipulatorEx();

public:
    virtual bool handle(const osgGA::GUIEventAdapter& ea, osgGA::GUIActionAdapter& us);
    virtual void updateCamera(osg::Camera& camera) override;
protected:
    virtual bool handleMouseMove( const osgGA::GUIEventAdapter& ea, osgGA::GUIActionAdapter& us );
    virtual bool handleMouseDrag( const osgGA::GUIEventAdapter& ea, osgGA::GUIActionAdapter& us );
    virtual bool handleMousePush( const osgGA::GUIEventAdapter& ea, osgGA::GUIActionAdapter& us );
    virtual bool handleMouseRelease( const osgGA::GUIEventAdapter& ea, osgGA::GUIActionAdapter& us );
private:
   void zoomIn();
   void zoomOut();
private:
   OSGHandler* m_pOSGHandler;
    bool m_bCtrlPressed = false;
    bool m_bShiftPressed = false;
    bool m_lbuttonDown = false;
    bool m_mButtonDown = false;
    bool m_rButtonDown = false;
    bool m_bDragger = false;

    float m_startX = 0.0;
    float m_startY = 0.0;

    float m_lbtnstartX = 0.0;
    float m_lbtnstartY = 0.0;
    osgViewer::Viewer* m_pViewer;
    osg::Camera *m_pCamera;
};
#endif // TRAVELMANIPULATOR_H
