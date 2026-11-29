#include "NodeStateCallBack.h"
#include "NodeInstance.h"
#include <osg/Switch>
#include <osg/Group>
#include "CommFunc.h"
#include "SceneData.h"
#include <unordered_map>

NodeStateCallBack::NodeStateCallBack(NodeInstance* _pNodeInstance)
{
	m_pNodeInstance = _pNodeInstance;
}

void NodeStateCallBack::operator()(osg::Node* node, osg::NodeVisitor* nv)
{
	NodeInstance* pNodeInstance = m_pNodeInstance;// dynamic_cast<NodeInstance*>(node);
    std::unordered_map<uint64_t, subNodeInfo> nodeSwitch = pNodeInstance->getNodeSwitch();

	bool bSelectMode = pNodeInstance->isSceneNodeSelect();

	bool bDealSub = true;

	//osg::ref_ptr<osg::Switch> pChildSwitch = dynamic_cast<osg::Switch*>(pNodeInstance->getChild(0));
	//if (pChildSwitch)
	//{
	//	QString switchName = getfromStdStringName(getNodeName(pChildSwitch));

	//	auto nodeSwitch_itor = std::find_if(nodeSwitch.begin(),
	//		nodeSwitch.end(), [&](const std::unordered_map<QString, bool>::value_type & vt) {
	//		return vt.first == switchName;
	//	});
	//	if (nodeSwitch_itor != nodeSwitch.end())
	//	{
	//		//����
	//		if (pChildSwitch->getValue(0) != nodeSwitch[switchName])
	//		{
	//			pChildSwitch->setValue(0, nodeSwitch[switchName]);
	//		}
	//		bool bSelectedNew = nodeSwitch[switchName] ? (nodeSelect[switchName] ? true : false) : false;
	//		bool bSelectedOld = false;
	//		pChildSwitch->getUserValue("selected", bSelectedOld);
	//		if (bSelectedNew != bSelectedOld)
	//		{
	//			//ѡ�����
	//			pChildSwitch->setUserValue("selected", bSelectedNew);

	//			bool bSelected = false;
	//			pChildSwitch->getUserValue("selected", bSelected);
	//			enableNodeHighLight(pChildSwitch, bSelected, bSelectMode);
	//		}

	//		if (!pChildSwitch->getValue(0))
	//		{
	//			bDealSub = false;
	//		}
	//		bool bSelected = false;
	//		pChildSwitch->getUserValue("selected", bSelected);
	//		if (bSelected)
	//		{
	//			bDealSub = false;
	//		}
	//	}
	//}

	if (bDealSub)
	{
        dealSwitchNode(node, nodeSwitch, bSelectMode);
	}

	matrix = osg::computeWorldToLocal(nv->getNodePath());
	traverse(node, nv);
}

void NodeStateCallBack::dealSwitchNode(osg::Node* node, std::unordered_map<uint64_t, subNodeInfo>& nodeswitch, bool bSelectMode)
{
	osg::ref_ptr<osg::Group> nodeGroup = node->asGroup();
	if (nodeGroup)
	{
		unsigned int childNum = nodeGroup->getNumChildren();
        std::string strname = DrawFunc::getNodeName(nodeGroup);
		for (unsigned int i = 0; i < childNum; i++)
		{
			osg::ref_ptr<osg::Node> pChildNode = nodeGroup->getChild(i);
			osg::ref_ptr<osg::Switch> pChildSwitch = dynamic_cast<osg::Switch*>(nodeGroup->getChild(i));
			if (!pChildSwitch)
			{
				pChildSwitch = nodeGroup->asSwitch();
			}
			if (pChildSwitch)
			{
                uint64_t switchName = DrawFunc::getModelId(pChildSwitch);

				auto nodeSwitch_itor = std::find_if(nodeswitch.begin(),
                    nodeswitch.end(), [&](const std::unordered_map<uint64_t, subNodeInfo>::value_type & vt) {
					return vt.first == switchName;
				});
				if (nodeSwitch_itor != nodeswitch.end())
				{
					//����
                    if (pChildSwitch->getValue(0) != nodeswitch[switchName].bShowSwitch)
					{
                        pChildSwitch->setValue(0, nodeswitch[switchName].bShowSwitch);
					}
					//ѡ�����
                    pChildSwitch->setUserValue("selected", (nodeswitch[switchName].bShowSwitch) ? ((nodeswitch[switchName].bSelect) ? true : false) : false);

					bool bSelected = false;
					pChildSwitch->getUserValue("selected", bSelected);
                    DrawFunc::enableNodeHighLight(pChildSwitch, bSelected, bSelectMode);
				}
			}
            dealSwitchNode(pChildNode.get(), nodeswitch, bSelectMode);
		}
	}
}

CameraStateCallBack::CameraStateCallBack(OSGHandler* _pOSGHandler)
    :m_pOSGHandler(_pOSGHandler)
    ,m_trigger(false)
    ,m_bZoomOut(true)
{

}

void CameraStateCallBack::updateCameraTrackingPath(const osg::Vec3f& _cameraEye,
                                                   const osg::Vec3f& _cameraCenter,
                                                   const osg::Vec3f& _cameraUp,
                                                   const double &_duration,
                                                   const double& _targetDistance)
{    
    m_cameraEye = _cameraEye;
    m_cameraCenter = _cameraCenter;
    m_cameraUp = _cameraUp;

    m_duration = _duration;
    m_targetDistance = _targetDistance;
    m_runningDistance = 0;
    m_bZoomOut = true;
    timer.setStartTick();
    m_trigger = true;
}

void CameraStateCallBack::operator()(osg::Node* node, osg::NodeVisitor* nv)
{
    /*
    osg::Camera* camera = dynamic_cast<osg::Camera*>(node);
    if (camera) {
        // ǿ�����ý�Զ�ü����ֵ
//        camera->(_nearPlane, _farPlane);

        double fovy;
        double aspectRatio;
        double zNear;
        double zFar;
        camera->getProjectionMatrixAsPerspective(fovy, aspectRatio, zNear,  zFar);
        float currentFovY = fovy;
        double newFovY = currentFovY;//std::max(0.0000000000001f, std::min(30.0f, currentFovY * zoomFactor));

        static double g_zNear = 0.0000001f; // ���ü������
        static double g_zFar = 10000000.0f; // Զ�ü������
        zNear = g_zNear;
        zFar = g_zFar;
        aspectRatio = static_cast<double>(camera->getViewport()->width()) / static_cast<double>(camera->getViewport()->height());
//        if(newFovY < 0.05)
//        {
//            m_pOrbitManipulator->setAllowThrow(false);
//        }
//        else
//        {
//            m_pOrbitManipulator->setAllowThrow(true);
//        }
        camera->setProjectionMatrix(osg::Matrix::perspective(newFovY, aspectRatio, zNear, zFar));
    }
    */
#if 0
    osg::Camera* pCamera = dynamic_cast<osg::Camera*>(node);
    if(pCamera && m_trigger)
    {
        auto setCameraView=[&]()
        {
            osg::Vec3f _cameraEye(m_cameraEye.x()+m_runningDistance,m_cameraEye.y(),m_cameraEye.z());
            tagCameraViewInfo cameraView;
            cameraView.m_cameraEye = _cameraEye;
            cameraView.m_cameraCenter = m_cameraCenter;
            cameraView.m_cameraUp = m_cameraUp;

            {
                if(m_pOSGHandler && m_pOSGHandler->m_pViewer->getCameraManipulator())
                {
                    m_pOSGHandler->m_pViewer->getCameraManipulator()->setHomePosition(osg::Vec3(m_runningDistance, m_cameraEye.y(),m_cameraEye.z()), m_cameraCenter, m_cameraUp);
                }

                m_pOSGHandler->m_pViewer->home();
            }


            double fovy;
            double aspectRatio;
            double zNear;
            double zFar;
            bool bok = pCamera->getProjectionMatrixAsPerspective(fovy, aspectRatio, zNear,  zFar);

            double distance = _cameraEye_distance-0.5;//(cameraEye - cameraCenter).length();
            double newFovY = 2.0 * atan(m_targetDistance / distance) * (180.0 / M_PI);

            zNear = 0.00000000001f; // ���ü������
            zFar = 100000000000.0f; // Զ�ü������
            std::cout<<" cameraEye ["<<_cameraEye.x()<<" "<<_cameraEye.y()<<" "<<_cameraEye.z()<<"]"
                      <<" cameraCenter ["<<m_cameraCenter.x()<<" "<<m_cameraCenter.y()<<" "<<m_cameraCenter.z()<<"]"
                      <<" _planet_coordinate_radius "<<m_targetDistance
                      <<" camera "<<newFovY<<" "<<aspectRatio<<" "<<zNear<<" "<<zFar<<"\n";
            pCamera->setProjectionMatrixAsPerspective(
                newFovY,
                aspectRatio,
                zNear,
                zFar
                );

            osg::Matrix viewMatrix;
            viewMatrix.makeLookAt(osg::Vec3(m_runningDistance, m_cameraEye.y(),m_cameraEye.z()), m_cameraCenter, m_cameraUp);
            pCamera->setViewMatrixAsLookAt(osg::Vec3(m_runningDistance, m_cameraEye.y(),m_cameraEye.z()), m_cameraCenter, m_cameraUp);
                pCamera->setProjectionMatrixAsPerspective(30.0, static_cast<double>(pCamera->getGraphicsContext()->getTraits()->width) / pCamera->getGraphicsContext()->getTraits()->height, nearDist, farDist);
        };


        if (timer.time_s() > 0.1)
        { // �л��ӽǵ�ʱ����
//            timer.setStartTick();
            if (m_bZoomOut) {
                m_runningDistance += 1.0; // ��Զ
            } else {
                m_runningDistance -= 1.0; // ����
            }

            if(m_runningDistance < 0)
            {
                m_trigger = false;

                std::cout<<" call camera update to target "<<m_targetDistance<<" "<<timer.time_s()<<std::endl;

                setCameraView();


                double fovy;
                double aspectRatio;
                double zNear;
                double zFar;
                bool bok = pCamera->getProjectionMatrixAsPerspective(fovy, aspectRatio, zNear,  zFar);

                double distance = _cameraEye_distance-0.5;//(cameraEye - cameraCenter).length();
                double newFovY = 2.0 * atan(m_targetDistance / distance) * (180.0 / M_PI);

                zNear = 0.00000000001f; // ���ü������
                zFar = 100000000000.0f; // Զ�ü������
//                std::cout<<" cameraEye ["<<_cameraEye.x()<<" "<<_cameraEye.y()<<" "<<_cameraEye.z()<<"]"
//                          <<" cameraCenter ["<<m_cameraCenter.x()<<" "<<m_cameraCenter.y()<<" "<<m_cameraCenter.z()<<"]"
//                          <<" _planet_coordinate_radius "<<m_targetDistance
//                          <<" camera "<<newFovY<<" "<<aspectRatio<<" "<<zNear<<" "<<zFar<<"\n";
                pCamera->setProjectionMatrixAsPerspective(
                    newFovY,
                    aspectRatio,
                    zNear,
                    zFar
                    );

            }
            else
            {
                if(m_bZoomOut)
                {
                    std::cout<<" call camera update ZoomOut "<<m_runningDistance<<" "<<timer.time_s()<<std::endl;
                }
                else
                {
                    std::cout<<" call camera update ZoomIn "<<m_runningDistance<<" "<<timer.time_s()<<std::endl;
                }
                setCameraView();
            }
            if(timer.time_s() > m_duration/2 && m_bZoomOut)
            {
                m_bZoomOut = !m_bZoomOut; // �л�������Զ��״̬
            }
        }
    }
#endif

	traverse(node, nv);
}

