#ifndef USERCUSTOMEVENTHANDLER_H
#define USERCUSTOMEVENTHANDLER_H
#include <osg/Node>
#include <osgViewer/Viewer>
#include <QObject>
#include <QModelIndex>
#include <osgGA/OrbitManipulator>
#include <osgEarthUtil/EarthManipulator>

#include "UserPickEventHandler.h"


#include "CommDef.h"
class OSGHandler;


class UserCustomEventBaseInfo : public osg::Referenced
{
public:
    UserCustomEventBaseInfo()
        {

        };
    virtual ~UserCustomEventBaseInfo()
    {

    }
};

class UserCustomEventUpdateGeometry : public UserCustomEventBaseInfo
{
public:
    UserCustomEventUpdateGeometry(){};
    virtual ~UserCustomEventUpdateGeometry(){};
    osg::ref_ptr<osg::Node> pNode;
    E_TRANSFORM_TYPE eType;
    osg::Vec3f params;

    unsigned int pos;
    unsigned int numChildrenToRemove;

    std::string name;

    std::vector<tagGeodeParams> geodeparams;
    osg::ref_ptr<osg::Node> pPremeshNode;
    osg::ref_ptr<osg::Node> pIndexNode;
    int e_grid_type;
    std::vector<tagGenrateGridParams> m_tagGeodeParams;
    bool bSwitch;

    osg::Vec3f textposition;
    std::string textshowContent;
    osg::Vec4 textcolor;
    bool bOutLine;
    osg::Vec4 outLineColor;
    float outLineSize;
    float textDescSize;
    bool textbRenderBin;
    bool textbScale;
    bool textbTransparent;
};



struct UserCustomEventInfo : public osg::Referenced
{
    enum E_CUSTOM_EVENT_TYPE
    {
        E_CUSTOM_EVENT_TYPE_NULL = 0,
        E_CUSTOM_EVENT_TYPE_UPDATE_GEOMETRY = 1,
        E_CUSTOM_EVENT_TYPE_APPEND_GEOMETRY = 2,
        E_CUSTOM_EVENT_TYPE_UPDATE_GRID_GEOMETRY = 3,
        E_CUSTOM_EVENT_TYPE_UPDATE_ORBIT_GEOMETRY = 4,
    };

    UserCustomEventInfo(E_CUSTOM_EVENT_TYPE eType)
        : m_eventType(eType) ,
        peventdata(nullptr)
    {

    }
    E_CUSTOM_EVENT_TYPE m_eventType;
    osg::ref_ptr<UserCustomEventBaseInfo> peventdata;

};


#define Z_NEAR_SCALE (0.00001f)
//#define Z_NEAR_SCALE (0.0001f)
//#define Z_NEAR_SCALE (0.001f)


#define _SUN_RADIUS_KM (696340.0f)

#define _KM_TO_M(KM_VAL) ((KM_VAL) * 1000.0f)

#define _M_TO_KM(M_VAL) ((M_VAL) / 1000.0f)

#define _PHYSICS_RADIUS_TO_SOLAR_SYSTEM_COORDINATES_RADIUS(PHYSICS_RADIUS) ((PHYSICS_RADIUS)/(_SUN_RADIUS_KM/USING_SCALE_1000))

#define _PRASE_M_TO_COORDINATES (1.0 / 1000.0f * _PHYSICS_RADIUS_TO_SOLAR_SYSTEM_COORDINATES_RADIUS(1))


//#define g_min_zNear (100 * _PRASE_M_TO_COORDINATES) // 近裁剪面距离
#define g_min_zNear (10 * _PRASE_M_TO_COORDINATES) // 近裁剪面距离
//static double g_zNear = 0.0000001f; // 近裁剪面距离
#define g_zNear (0.1*_PRASE_M_TO_COORDINATES) // 近裁剪面距离
#ifdef NORMAL_RADIUS
//#define g_zFar (std::numeric_limits<double>::max()/2) // 远裁剪面距离
#define AU_M (149597870000.7)
#define g_zFar (AU_M*10) // 远裁剪面距离
#else
#define g_zFar (100000000.0f) // 远裁剪面距离
#endif


enum E_CAMERA_FOCUS_TYPE
{
    E_CAMERA_FOCUS_NULL = 0,
    E_CAMERA_FOCUS_PLANET_CENTER,
    E_CAMERA_FOCUS_PLANET_SURFACE_POINT,
    E_CAMERA_FOCUS_SPACE_POINT
};

class QTimer;
class UserCustomEventHandler :public QObject, public osgGA::GUIEventHandler
{
	Q_OBJECT
public:
    UserCustomEventHandler(osg::ref_ptr<osgGA::OrbitManipulator> manipulator, QObject *parent = nullptr);
    void setOSGHandler(OSGHandler* pOSGHandler);
    bool setCurrentSelectNode(osg::ref_ptr<osg::Node> selectNode);
    void foucsOriginAppendModel();
    void setCenterFocusNode(const osg::Vec3d &cameraCenter, const double &_planet_coordinate_radius, const double &_distance, const osg::Vec3d &cameraEye=osg::Vec3d(10.0, 0.0, 0.0));

    E_CAMERA_FOCUS_TYPE getCameraFocusType();
    void setCameraFocusType(E_CAMERA_FOCUS_TYPE _camera_focus_type);
public:
	/** Deprecated, Handle events, return true if handled, false otherwise. */
	virtual bool handle(const osgGA::GUIEventAdapter& guiEventAdapter, osgGA::GUIActionAdapter& guiActionAdapter);
    double getCurrentousNodeRadius();

protected:
    bool pick(const double x, const double y, osgViewer::Viewer* pViewer, osg::Vec3dArray* pVec3dArrayOut);
    bool PickNode(float x, float y, osgViewer::Viewer* pViewer);
	osg::Vec3d screen2Word(osg::Vec3d screenVec3d, osgViewer::Viewer* pViewer);
    osg::Vec3d screen2World(float x, float y, osgViewer::Viewer* pViewer);
    void setCameraFocus(const tagCameraViewInfo& cameraView);
    void resetDisplay();
    void adjustCameraCenterToMouseClick(const osgGA::GUIEventAdapter& ea, osgGA::GUIActionAdapter& us );

    void setCameraCenterToMouseClick(const osgGA::GUIEventAdapter& ea, osgGA::GUIActionAdapter& us );

    void pickToMouseClick(const osgGA::GUIEventAdapter& ea);

    bool getPickNode(const osgUtil::LineSegmentIntersector::Intersections& intersections,
                     osg::Vec3d& mouseWorldPosition_origin,
                     std::vector<osg::ref_ptr<osg::MatrixTransform> >& geodeo_matrixTransforms,
                     std::string& geodeo_groupName, double &_planet_coordinate_radius,
                     int& geodeo_modelTypeVal,
                     osg::ref_ptr<osg::Node> &selectNode);

    bool doNodeSelect(osg::ref_ptr<osg::Node> switchParentNode, std::string &groupName);


    bool isNodeSelect(osg::ref_ptr<osg::Node> switchParentNode,
                      std::vector<osg::ref_ptr<osg::MatrixTransform> > &matrixTransforms,
                      double &_planet_coordinate_radius,
                      std::string &groupName);


    osg::Vec3d screen2WorldEx(osg::Vec3d screenPoint);//将屏幕坐标转换到世界坐标;
    osg::Vec3d world2Screen(osg::Vec3d worldPoint);//世界到屏幕;
    osg::Vec3d world2Camera(osg::Vec3d worldPoint);//世界转相机;
    osg::Vec3d camera2World(osg::Vec3d cameraPoint);//相机转世界
    osg::Vec3d screen2Camera(osg::Vec3d screenPoint);//屏幕转相机
    osg::Vec3d camera2Screen(osg::Vec3d cameraPoint);//相机转屏幕


    void resetCameraPoint(const osg::Vec3d &pt);
    void focusSelectNode(const std::string& nodename);
    void focusPoint(const osg::Vec3d &pt, const double &r);

    void getRecursionParentMatrixTransforms(osg::ref_ptr<osg::Node>  pNode, std::vector<osg::ref_ptr<osg::MatrixTransform> >& matrixTransforms);
    bool isElementNode(osg::ref_ptr<osg::Node>  pNode);

    osg::ref_ptr<osg::MatrixTransform> getParentMatrixTransform(osg::ref_ptr<osg::Node> pNode);


    osg::Vec3d getParentCoordinatesToChildCoordinates(const osg::Vec3d &src_pt, const std::vector<osg::ref_ptr<osg::MatrixTransform> > &matrixTransforms, int recursionlevel = 0);
    osg::Vec3d getChildCoordinatesToParentCoordinates(const osg::Vec3d &src_pt, const std::vector<osg::ref_ptr<osg::MatrixTransform> > &matrixTransforms, int recursionlevel = 0);



    osg::Vec3d getBaseCoordinatesToPlanetCoordinates(const osg::Vec3d &src_pt);
    osg::Vec3d getPlanetCoordinatesToBaseCoordinates(const osg::Vec3d &src_pt);

private:
    void zoom(const float &zoomFactor);

    void getCameraAreaInfo();
    void cameraprintf();
    void setCurrentousNodeRadius(double _current_focus_radius);
    void setCurrentFocusNode(osg::ref_ptr<osg::Node> _currentSelectNode);
private:
    osg::ref_ptr<osgGA::OrbitManipulator> m_pCameraManipulator;

    osg::ref_ptr<osgEarth::Util::EarthManipulator> _em;
    OSGHandler* m_pOSGHandler;
	osgViewer::Viewer* m_pViewer;
    osg::Camera *m_pCamera;
    osgGA::OrbitManipulator * m_pOrbitManipulator;
    double m_current_focus_radius;


    bool m_lbuttonDown = false;
    bool m_mButtonDown = false;
    bool m_rButtonDown = false;

    float m_startX;
    float m_startY;

    bool m_bCtrlPressed = false;
    bool m_bShiftPressed = false;
    bool m_bDragger = false;

    tagCallBackParams::E_PICK_TYPE e_pick_type;
    osg::Vec3d m_focusPoint;
    osg::ref_ptr<osg::Node> m_currentSelectNode;

    E_CAMERA_FOCUS_TYPE m_camera_focus_type = E_CAMERA_FOCUS_PLANET_CENTER;
};
#endif // USEREVENTHANDLER_H
