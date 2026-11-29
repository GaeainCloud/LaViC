#ifndef NOTESTATECALLBACK_H
#define NOTESTATECALLBACK_H
#include <QMap>
#include <osg/Callback>
#include <osg/Node>
#include "NodeInstance.h"
class  NodeStateCallBack :public osg::NodeCallback
{
public:
	NodeStateCallBack(NodeInstance* _pNodeInstance);

	~NodeStateCallBack() {};
	virtual void operator()(osg::Node* node, osg::NodeVisitor* nv);
private:
    void dealSwitchNode(osg::Node* node, std::unordered_map<uint64_t, subNodeInfo> &nodeswitch, bool bSelectMode);

private:
	NodeInstance* m_pNodeInstance;
	osg::Matrix matrix;
};

class OSGHandler;
class  CameraStateCallBack :public osg::NodeCallback
{
public:
    CameraStateCallBack(OSGHandler* _pOSGHandler);

	~CameraStateCallBack() {};
    void updateCameraTrackingPath(const osg::Vec3f& _cameraEye,
                                  const osg::Vec3f& _cameraCenter,
                                  const osg::Vec3f& _cameraUp,
                                  const double &_duration,
                                  const double& _targetDistance);
	virtual void operator()(osg::Node* node, osg::NodeVisitor* nv);
private:

    OSGHandler* m_pOSGHandler;
    bool m_trigger = false;
    bool m_bZoomOut = true;
    osg::Timer timer;
    double m_runningDistance;
    double m_targetDistance;
    double m_duration;

    osg::Vec3f m_cameraEye;
    osg::Vec3f m_cameraCenter;
    osg::Vec3f m_cameraUp;
};






#endif // NOTESTATECALLBACK_H
