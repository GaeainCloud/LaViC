#ifndef USEREVENTHANDLER_H
#define USEREVENTHANDLER_H
#include <osg/Node>
#include <osgViewer/Viewer>
#include <QObject>
#include <QModelIndex>


#include "CommDef.h"
#include "CommFunc.h"
class OSGHandler;


class UserEventBaseInfo : public osg::Referenced
{
public:
    UserEventBaseInfo()
    {

    };
    virtual ~UserEventBaseInfo()
    {

    }
};
class UserEventSelectModelInfo : public UserEventBaseInfo
{
public:
    UserEventSelectModelInfo(){};
    virtual ~UserEventSelectModelInfo(){};
    QString m_nodeName;
    QString m_modelName;
};

class UserEventAddModelInfo : public UserEventBaseInfo
{
public:
    UserEventAddModelInfo(){};
    virtual ~UserEventAddModelInfo(){};
    QString m_modelfilepath;
    QModelIndex m_modelindex;
    bool m_bLoad;
};


class UserEventFieldSensingInfo : public UserEventBaseInfo
{
public:
    UserEventFieldSensingInfo(){};
    virtual ~UserEventFieldSensingInfo(){};


    uint64_t m_fieldid;
    uint64_t m_sensingid;
    float m_radius;

    osg::Vec3 m_trans;

    float m_yawAngle;
    float m_yawFlareAngle;
    float m_pitchAngle;
    float m_pitchFlareAngle;

};


class UserEventPOIInfo : public UserEventBaseInfo
{
public:
    UserEventPOIInfo(){};
    virtual ~UserEventPOIInfo(){};

    uint64_t m_poiid;
    QString m_poiname;
    float m_poix;
    float m_poiy;
    float m_poiz;
};

class UserEventInitNodeInfo : public UserEventBaseInfo
{
public:
    UserEventInitNodeInfo(){};
    virtual ~UserEventInitNodeInfo(){};

    uint64_t agentid;
    QString name;
    float modelsize;
    QString modelPath;
    int itype;
    double lon;
    double lat;
    double hgt;
    double roll;
    double pitch;
    double yaw;
    osg::Vec4d lineColor;
    osg::Vec4d fillColor;
    float lineWidth;
};

class UserEventUpdateTrckingListInfo : public UserEventBaseInfo
{
public:
    UserEventUpdateTrckingListInfo(){};
    virtual ~UserEventUpdateTrckingListInfo(){};

    uint64_t agentid;
    std::vector<osg::Vec3d> poslist;
    std::vector<double> llaList_down;
    std::vector<std::tuple<osg::Vec4,osg::Vec4>> cls;
};


class UserEventUpdateTrckingPosInfo : public UserEventBaseInfo
{
public:
    UserEventUpdateTrckingPosInfo(){};
    virtual ~UserEventUpdateTrckingPosInfo(){};

    uint64_t agentid;
    double lon;
    double lat;
    double hgt;
    double roll;
    double pitch;
    double yaw;
};


class UserEventClearTrckingPosInfo : public UserEventBaseInfo
{
public:
    UserEventClearTrckingPosInfo(){};
    virtual ~UserEventClearTrckingPosInfo(){};

    uint64_t agentid;
};


class UserEventVisiableTrckingPosInfo : public UserEventBaseInfo
{
public:
    UserEventVisiableTrckingPosInfo(){};
    virtual ~UserEventVisiableTrckingPosInfo(){};

    uint64_t agentid;
    bool bvisiable;
    uint64_t evisiable_attr;
};


class UserEventUpdateModelModeInfo : public UserEventBaseInfo
{
public:
    UserEventUpdateModelModeInfo(){};
    virtual ~UserEventUpdateModelModeInfo(){};

    E_MODEL_MODE  m_eModel_mode;
};


class UserEventFocusNode : public UserEventBaseInfo
{
public:
    UserEventFocusNode(){};
    virtual ~UserEventFocusNode(){};

    std::string  m_focusNode;
    osg::Vec3 m_pt;
    double r;
};


class UserEventUpdateLineNode : public UserEventBaseInfo
{
public:
    UserEventUpdateLineNode(){};
    virtual ~UserEventUpdateLineNode(){};
    osg::ref_ptr<osg::Node> pNode;
    osg::ref_ptr<osg::Node> pChildNode;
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





struct UserEventInfo : public osg::Referenced
{
    enum E_EVENT_TYPE
    {
        E_EVENT_TYPE_NULL = 0,
        E_EVENT_TYPE_FOCUSORIGIN,
		E_EVENT_TYPE_FOCUSORIGIN_APPEND,
		E_EVENT_TYPE_FOCUSMODEL,
        E_EVENT_TYPE_SELECTMODEL,
		E_EVENT_TYPE_DOUBLECLICKSELECTMODEL,
		E_EVENT_TYPE_ADDMODEL,
		E_EVENT_TYPE_REMOVEMODEL,
		E_EVENT_TYPE_CLEARMODEL,
		E_EVENT_TYPE_RESETSELECTMODL,
        E_EVENT_TYPE_ADDFIELD,
		E_EVENT_TYPE_CLEARFIELD,
		E_EVENT_TYPE_ADDSENSING,
		E_EVENT_TYPE_CLEARSENSING,
		E_EVENT_TYPE_UPDATEFIELD,
		E_EVENT_TYPE_UPDATESENSING,
		E_EVENT_TYPE_UPDATESENSING_RADIUS,
		E_EVENT_TYPE_CHANGE_MODEL_MODE,
		E_EVENT_TYPE_ADDPOI,
		E_EVENT_TYPE_CLEARPOI,
        E_EVENT_TYPE_UPDATEPOI,
        E_EVENT_TYPE_INITNODE,
        E_EVENT_TYPE_UPDATENODELINECOLOR,
        E_EVENT_TYPE_UPDATENODELINEWIDTH,


        E_EVENT_TYPE_UPDATETRACKINGLIST,
        E_EVENT_TYPE_UPDATETRACKINGPOS,
        E_EVENT_TYPE_CLEARTRACKINGPOS,
        E_EVENT_TYPE_CLEARALL,
        E_EVENT_TYPE_VISIABLETRACKINGPOS,

        E_EVENT_TYPE_UPDATELINE,
        E_EVENT_TYPE_UPDATEGRID,
        E_EVENT_TYPE_APPENDLINE,
        E_EVENT_TYPE_REMOVELINE,
        E_EVENT_TYPE_APPENDLINEGEODE,
        E_EVENT_TYPE_TRANSFORMNODE,
        E_EVENT_TYPE_FOCUSPOINT,
        E_EVENT_TYPE_UPDATEORBITLINE,
        E_EVENT_TYPE_APPENDTEXT,
        E_EVENT_TYPE_UPDATETEXT,
        E_EVENT_TYPE_NODEAPPENDNODE,
        E_EVENT_TYPE_NODEREMOVENODE,
        E_EVENT_TYPE_NODESWITCH,


	};

    UserEventInfo(E_EVENT_TYPE eType)
        : m_eventType(eType) ,
        peventdata(nullptr)
    {

    }
    E_EVENT_TYPE m_eventType;

    osg::ref_ptr<UserEventBaseInfo> peventdata;
    OSGHandler* m_pOSGHandler;

};

struct tagCameraViewInfo
{
    osg::Vec3f m_cameraEye;
    osg::Vec3f m_cameraCenter;
    osg::Vec3f m_cameraUp;
};


#define     ZOOM_OUT_SCALE      (0.95)      // ??????????
#define     ZOOM_IN_SCALE       (1.05)      // ?????????
#define     MIN_SCALE           (0.5)       // ??????????????????????????????
#define     MAX_SCALE           (2.5)        // ??????????????????????????????
#define     STEP_DISTANCE       (0.005)      // ?????????????????????
class QTimer;
class UserPickEventHandler :public QObject, public osgGA::GUIEventHandler
{
	Q_OBJECT
public:
	UserPickEventHandler(QObject *parent = nullptr);
    void setOSGHandler(OSGHandler* pOSGHandler);
	void setCurrentSelectNode(osg::ref_ptr<osg::Node> selectNode);

	void setCurrentSectorNode(E_MODEL_TYPE modelType, osg::ref_ptr<osg::Node> selectNode,bool bPick = true);
public:
	/** Deprecated, Handle events, return true if handled, false otherwise. */
	virtual bool handle(const osgGA::GUIEventAdapter& guiEventAdapter, osgGA::GUIActionAdapter& guiActionAdapter);

protected:
	bool pick(const double x, const double y, osgViewer::Viewer* pViewer, osg::Vec3dArray* pVec3dArrayOut);
	void PickNode(float x, float y, osgViewer::Viewer* pViewer, bool bMouseClick = false);
	osg::Vec3d screen2Word(osg::Vec3d screenVec3d, osgViewer::Viewer* pViewer);
	osg::Vec3 screen2World(float x, float y, osgViewer::Viewer* pViewer);
	void dealGetTargetNode(const QString & modelName, const QString & nodeName, bool bClearLast);
    void foucsOriginModel();
	void foucsOriginAppendModel();

	void updateCameraManipulatorInfo();
    void foucsTargetModel();

	void dealPickNode();

	osg::Matrixd getSelectNodeMatrix();


signals:
	void resetFocusNodeSignal(void);

	void updateCurrentInfoSignal();

private:
	void setCameraFocus(const tagCameraViewInfo& cameraView);
	void setCameraFocusModelNode(const QString& modelName, const QString& nodeName);
	void updateCurrentNodeInfo(osg::ref_ptr<osg::Node> node, int mode,const osg::Matrix &matrixResultComplate);
	bool getMatrixTransfrom(osg::ref_ptr<osg::Node> node, \
		osg::ref_ptr<osg::MatrixTransform> &pNodeMatrixTrans, \
		osg::ref_ptr<osg::MatrixTransform> &pAxisMatrixTrans);
	void nodeScaleOrRotateOrTranslate(const osg::Matrixd &matrixTmp,int mode);
	void resetDisplay();
private:
    OSGHandler* m_pOSGHandler;
	osgViewer::Viewer* m_pViewer;
	osg::ref_ptr<osg::Node> m_currentSelectNode;
	osg::ref_ptr<osg::Node> m_lastSelectNode;
	osg::Matrixd m_oldmatrix;

	float m_distance;						

	float m_lastMousePos_x;
	float m_lastMousePos_y;

	//???
	osg::Vec3 mPosition;

	bool m_lbuttonDown;
	bool m_rButtonDown;

	float m_transLastX;
	float m_rotateLastY;

	bool m_bCtrlPressed;
    bool m_bShiftPressed;
	int m_bDragger;
    E_MODEL_TYPE m_transOrRotateAxis;
	uint64_t m_instanceId;

	E_MODEL_TYPE m_transOrRotateFieldAxis;
	uint64_t m_instanceFieldId;


	E_MODEL_MODE  m_eModel_mode;


};
#endif // USEREVENTHANDLER_H
