#ifndef TRAVELMANIPULATOR_H
#define TRAVELMANIPULATOR_H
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

class TravelManipulator :public osgGA::TrackballManipulator
{
public:
    TravelManipulator(const bool& _bEnableCustomZoom);
	~TravelManipulator();

public:
    virtual bool handle(const osgGA::GUIEventAdapter& ea, osgGA::GUIActionAdapter& us);
private:
    bool m_bCtrlPressed = false;
    bool m_bShiftPressed = false;
    bool m_bEnableCustomManipulator = false;
    bool m_lbuttonDown = false;
    bool m_mButtonDown = false;
    bool m_rButtonDown = false;
    bool m_bDragger = false;

    float m_startX;
    float m_startY;
    osgViewer::Viewer* m_pViewer;
    osg::Camera *m_pCamera;
};
#endif // TRAVELMANIPULATOR_H
