#pragma execution_character_set("utf-8")
#include "UserPickEventHandler.h"
#include <osg/MatrixTransform>
#include <QtMath>
#include <osgFX/Outline>
#include <osgFX/SpecularHighlights>
#include <osgGA/TrackballManipulator>
#include <osgGA/AnimationPathManipulator>
#include <osg/Viewport>
#include <string>
#include <QString>
#include <QDebug>
#include <osg/ComputeBoundsVisitor>
#include "SceneData.h"

#include "CommFunc.h"
#include "NodeAnimatCallBack.h"
#include "MapSceneData.h"
#include "CommDef.h"

static osg::Vec3f _cameraEye = osg::Vec3f(120.0, 0.0, 0.0);
static osg::Vec3f _cameraUp = osg::Vec3f(0.0, 0.0, 1.0);


#define REFOCUS_BY_MANIPULATOR_TRANSFORMATION 0


osg::Vec3f  RotateAngleAxis(const float AngleDeg, osg::Vec3f & direction, const osg::Vec3d & Axis)
{
	direction.normalize();
	const float S = sin(AngleDeg * M_PI / 180.f);
	const float C = cos(AngleDeg * M_PI / 180.f);

	const float XX = Axis.x() * Axis.x();
	const float YY = Axis.x() * Axis.x();
	const float ZZ = Axis.z() * Axis.z();

	const float XY = Axis.x() * Axis.x();
	const float YZ = Axis.x() * Axis.z();
	const float ZX = Axis.z() * Axis.x();

	const float XS = Axis.x() * S;
	const float YS = Axis.x() * S;
	const float ZS = Axis.z() * S;

	const float OMC = 1.f - C;

	return osg::Vec3f(
		(OMC * XX + C) * direction.x() + (OMC * XY - ZS) * direction.y() + (OMC * ZX + YS) * direction.z(),
		(OMC * XY + ZS) * direction.x() + (OMC * YY + C) * direction.y() + (OMC * YZ - XS) * direction.z(),
		(OMC * ZX - YS) * direction.x() + (OMC * YZ + XS) * direction.y() + (OMC * ZZ + C) * direction.z()
	);
}

UserPickEventHandler::UserPickEventHandler(QObject *parent /*= nullptr*/)
	: QObject(parent),
	osgGA::GUIEventHandler(),
	m_pOSGHandler(nullptr),
	m_pViewer(nullptr),
	m_currentSelectNode(nullptr),
	m_lastSelectNode(nullptr),
	m_lastMousePos_x(0),
	m_lastMousePos_y(0),
	m_eModel_mode(E_MODEL_MODE_DISPLAY)
{
	mPosition = osg::Vec3(0, 0, 50);

	m_rButtonDown = false;
	m_lbuttonDown = false;
	m_transLastX = 0;
	m_rotateLastY = 0;
	m_bCtrlPressed = false;
	m_bShiftPressed = false;
	m_transOrRotateAxis = E_MODEL_TYPE_NULL;
	m_instanceId = 0;
	m_transOrRotateFieldAxis = E_MODEL_TYPE_NULL;
	m_instanceFieldId = 0;
}

void UserPickEventHandler::setOSGHandler(OSGHandler* pOSGHandler)
{
	m_pOSGHandler = pOSGHandler;
}

void UserPickEventHandler::setCurrentSelectNode(osg::ref_ptr<osg::Node> selectNode)
{
	if (m_transOrRotateAxis != E_MODEL_TYPE_NULL && m_instanceId != 0)
	{
		m_pOSGHandler->m_pSenceData->selectAxisSlot(m_instanceId, m_transOrRotateAxis, false);
		m_transOrRotateAxis = E_MODEL_TYPE_NULL;
		m_instanceId = 0;
	}

	if (m_transOrRotateFieldAxis != E_MODEL_TYPE_NULL && m_instanceFieldId != 0)
	{
		m_pOSGHandler->m_pSenceData->selectAxisSlot(m_instanceFieldId, m_transOrRotateFieldAxis, false);
		m_transOrRotateFieldAxis = E_MODEL_TYPE_NULL;
		m_instanceFieldId = 0;
	}
	m_pOSGHandler->m_pSenceData->setCoordianteGroupVisiable(false, osg::Matrix::identity(), nullptr);
	m_pOSGHandler->m_pSenceData->showBoundingBox(nullptr);

	//取消上次选中模型的高亮
	if (m_lastSelectNode && m_lastSelectNode != selectNode)
	{
		uint64_t id = DrawFunc::getModelId(m_lastSelectNode);
		uint64_t instanceid = DrawFunc::getInstanceId(m_lastSelectNode);
		m_pOSGHandler->m_pSenceData->selectSlot(instanceid, id, false);
	}
	m_lastSelectNode = selectNode;
	if (selectNode)
	{
		uint64_t id = DrawFunc::getModelId(selectNode);
		uint64_t instanceid = DrawFunc::getInstanceId(selectNode);
		m_pOSGHandler->m_pSenceData->selectSlot(instanceid, id, true);
		m_currentSelectNode = selectNode;
		dealPickNode();
	}
}

void UserPickEventHandler::setCurrentSectorNode(E_MODEL_TYPE modelType, osg::ref_ptr<osg::Node> switchParentNode, bool bPick/* = true*/)
{
	if (m_lastSelectNode)
	{
		uint64_t id = DrawFunc::getModelId(m_lastSelectNode);
		uint64_t instanceid = DrawFunc::getInstanceId(m_lastSelectNode);
		m_pOSGHandler->m_pSenceData->selectSlot(instanceid, id, false);
		m_lastSelectNode = nullptr;
	}

	if (m_transOrRotateAxis != E_MODEL_TYPE_NULL && m_instanceId != 0)
	{
		m_pOSGHandler->m_pSenceData->selectAxisSlot(m_instanceId, m_transOrRotateAxis, false);
		m_transOrRotateAxis = E_MODEL_TYPE_NULL;
		m_instanceId = 0;
	}

	m_pOSGHandler->m_pSenceData->setCoordianteGroupVisiable(false, osg::Matrix::identity(), nullptr);
	m_pOSGHandler->m_pSenceData->showBoundingBox(nullptr);


	uint64_t instanceid;
	instanceid = DrawFunc::getInstanceId(switchParentNode);

	m_pOSGHandler->m_pSenceData->selectAxisSlot(instanceid, modelType, true);
	if (bPick)
	{
		m_pOSGHandler->m_pSenceData->selectSectorSlot(instanceid, modelType);
	}

	////取消上次选中模型的高亮
	if ((m_transOrRotateFieldAxis != E_MODEL_TYPE_NULL /*&& m_transOrRotateFieldAxis != modelType*/) &&
		(m_instanceFieldId != 0 && m_instanceFieldId != instanceid))
	{
		m_pOSGHandler->m_pSenceData->selectAxisSlot(m_instanceFieldId, m_transOrRotateFieldAxis, false);
	}


	m_transOrRotateFieldAxis = modelType;
	m_instanceFieldId = instanceid;

	int modelTypeVal;
	osg::ref_ptr<osg::Node> parentSwitchNode = switchParentNode->getParent(0)->getParent(0)->getParent(0)->asNode();
		parentSwitchNode->getUserValue(DISPLAY_MODEL_TYPE, modelTypeVal);

	//设置模型节点操作坐标
	if (switchParentNode)
	{
		if (modelTypeVal == E_MODEL_TYPE_FIELD)
		{
			//第一层MatrixTransform 是 gaeadiplay 用户编辑的
			if (switchParentNode->asGroup()->getChild(0) &&
				switchParentNode->asGroup()->getChild(0)->asTransform() &&
				switchParentNode->asGroup()->getChild(0)->asTransform()->asMatrixTransform())
			{
				osg::ref_ptr<osg::MatrixTransform> pNodeMatrixTrans = switchParentNode->asGroup()->getChild(0)->asTransform()->asMatrixTransform();
				if (m_pOSGHandler && m_pOSGHandler->m_pSenceData)
				{
					osg::ref_ptr<osg::Node> nodeptr = dynamic_cast<osg::Node*>(pNodeMatrixTrans->asNode());
					osg::Matrix matrixTmp = osg::Matrix::translate(pNodeMatrixTrans->getMatrix().getTrans());

					if (nodeptr->getNumParents() > 0)
					{
						DrawFunc::getRecursionMatrix(nodeptr->getParent(0), matrixTmp);
					}
					m_pOSGHandler->m_pSenceData->setCoordianteGroupVisiable(true, matrixTmp, switchParentNode->getParent(0)->getParent(0)->asNode(), SceneData::E_COORDIANT_TYPE_TRANSLATE);

				}
			}
		}
		m_pOSGHandler->m_pSenceData->showBoundingBox(switchParentNode->getParent(0)->getParent(0)->asNode());
	}
}

bool UserPickEventHandler::handle(const osgGA::GUIEventAdapter& ea, osgGA::GUIActionAdapter& aa)
{
	osgViewer::Viewer* pViewer = dynamic_cast<osgViewer::Viewer*> (&aa);
	m_pViewer = pViewer;
	switch (ea.getEventType())
	{
	case osgGA::GUIEventAdapter::SCROLL:
	{
		if (m_bShiftPressed)
		{
			float fscalef = 1.0;
			switch (ea.getScrollingMotion())
			{
			case osgGA::GUIEventAdapter::SCROLL_UP:
				fscalef = 1.0 + 0.01;
				m_bDragger = 0;
				break;
			case osgGA::GUIEventAdapter::SCROLL_DOWN:
				fscalef = 1.0 - 0.01;
				m_bDragger = 0;
				break;
			default:
				break;
			}
			osg::Matrixd matrixTmp;
            matrixTmp = osg::Matrix::scale(osg::Vec3f(fscalef, fscalef, fscalef));
            nodeScaleOrRotateOrTranslate(matrixTmp, m_bDragger);
		}
		else
		{
			switch (ea.getScrollingMotion())
			{
			case osgGA::GUIEventAdapter::SCROLL_UP:
			case osgGA::GUIEventAdapter::SCROLL_DOWN:
				updateCameraManipulatorInfo();
				break;
			default:
				break;
			}
		}
	}	break;
	case osgGA::GUIEventAdapter::KEYDOWN:
	{
		switch (ea.getKey())
		{
		case osgGA::GUIEventAdapter::KEY_Control_L:m_bCtrlPressed = true; break;
		case osgGA::GUIEventAdapter::KEY_Shift_L:m_bShiftPressed = true; break;
		case osgGA::GUIEventAdapter::KEY_Space:
		{
//			resetDisplay();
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
			if(m_bDragger != -1)
			{
				m_pOSGHandler->m_pSenceData->updateNodeProjection(m_lastSelectNode, m_bDragger);
				m_bDragger = 0;
			}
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
			if (m_bCtrlPressed)
			{
				m_transLastX = ea.getX();
				m_rotateLastY = ea.getY();
				m_lbuttonDown = true;
			}
			else
			{
				if (m_eModel_mode == E_MODEL_MODE_EDIT)
				{
					PickNode(ea.getX(), ea.getY(), pViewer, true);
				}
			}
		}break;
		case osgGA::GUIEventAdapter::RIGHT_MOUSE_BUTTON:
		{
			if (m_bCtrlPressed)
			{
				m_rotateLastY = ea.getY();
				m_rButtonDown = true;
			}
			else
			{
			}
		}break;

		case osgGA::GUIEventAdapter::MIDDLE_MOUSE_BUTTON:
		{
			updateCameraManipulatorInfo();
		}break;
		}
	}
	break;
	case osgGA::GUIEventAdapter::DRAG:
	{
		if (m_eModel_mode == E_MODEL_MODE_EDIT)
		{
			if (m_pOSGHandler->m_pSenceData->isDraggerActive())
			{				
				int mode = 0;
				if (m_pOSGHandler->m_pSenceData->isTranslateDraggerActive())
				{
					mode = 1;
				}
				if (m_pOSGHandler->m_pSenceData->isRotateDraggerActive())
				{
					mode = 2;
				}

				if ((m_transOrRotateFieldAxis != E_MODEL_TYPE_FIELD_ANCHOR) &&
					(m_transOrRotateFieldAxis != E_MODEL_TYPE_FIELD_SECTOR) &&
					(m_transOrRotateFieldAxis != E_MODEL_TYPE_FIELD_SECTOR_YAW) &&
					(m_transOrRotateFieldAxis != E_MODEL_TYPE_FIELD_SECTOR_PITCH))
				{
					m_bDragger = mode;		

					osg::Matrixd matrixTmp = osg::Matrixd::identity();
					if (m_currentSelectNode)
					{
						osg::Matrixd newmatrix = getSelectNodeMatrix();
						osg::Matrixd deltaMatrix = newmatrix * osg::Matrixd::inverse(m_oldmatrix);
						m_oldmatrix = newmatrix;
						matrixTmp = deltaMatrix;

						// 提取变化矩阵的平移、旋转和缩放分量
						osg::Vec3d translation;
						osg::Quat rotation;
						osg::Vec3d scale;
						osg::Quat so;
						deltaMatrix.decompose(translation, rotation, scale, so);

						osg::Matrixd tmp = osg::Matrixd::identity();
						osg::Vec3d trans = osg::Vec3d(translation.x(), -translation.z(), translation.y());

						osg::Quat::value_type angle;
						osg::Vec3f axis;
						rotation.getRotate(angle, axis);
						float xRotation = osg::RadiansToDegrees(axis.x() * angle);
						float yRotation = osg::RadiansToDegrees(axis.y() * angle);
						float zRotation = osg::RadiansToDegrees(axis.z() * angle);

						osg::Quat rotate(osg::DegreesToRadians(xRotation), osg::X_AXIS,
							osg::DegreesToRadians(zRotation), osg::Y_AXIS,
							osg::DegreesToRadians(yRotation), osg::Z_AXIS);

						tmp *= osg::Matrix::scale(scale);
						tmp *= osg::Matrix::translate(trans);
						tmp *= osg::Matrix::rotate(rotate);
						matrixTmp = tmp;
					}
					nodeScaleOrRotateOrTranslate(matrixTmp, mode);
				}
				else
				{
					m_pOSGHandler->m_pSenceData->adjustFieldAxis(m_instanceFieldId, m_transOrRotateFieldAxis, m_transOrRotateAxis, 0, 0);
				}
			}
			else
			{
				if (m_bCtrlPressed)
				{
					float ix = ea.getX() - m_transLastX;
					m_transLastX = ea.getX();
					float iy = ea.getY() - m_rotateLastY;
					m_rotateLastY = ea.getY();
					switch (m_transOrRotateAxis)
					{
					case E_MODEL_TYPE_FIELD_PITCH_START:
					case E_MODEL_TYPE_FIELD_PITCH_END:
					case E_MODEL_TYPE_FIELD_YAW_START:
					case E_MODEL_TYPE_FIELD_YAW_END:
					case E_MODEL_TYPE_FIELD_ADJUST:
					{
						if (m_lbuttonDown)
						{
							m_pOSGHandler->m_pSenceData->adjustFieldAxis(m_instanceId, m_transOrRotateAxis, m_transOrRotateAxis, ix, iy);
						}
					}
					break;
					default:
						break;
					}
				}
			}
		}
		else
		{
			updateCameraManipulatorInfo();
		}
	}
	break;
	case osgGA::GUIEventAdapter::RELEASE:
	{
		if (ea.getButton() == osgGA::GUIEventAdapter::LEFT_MOUSE_BUTTON)
		{
			m_lbuttonDown = false;
			if (m_bCtrlPressed && (m_eModel_mode == E_MODEL_MODE_EDIT))
			{
				switch (m_transOrRotateAxis)
				{
				case E_MODEL_TYPE_FIELD_PITCH_START:
				case E_MODEL_TYPE_FIELD_PITCH_END:
				case E_MODEL_TYPE_FIELD_YAW_START:
				case E_MODEL_TYPE_FIELD_YAW_END:
				case E_MODEL_TYPE_FIELD_ADJUST:
				{
					m_pOSGHandler->m_pSenceData->updateFieldAxis(m_instanceId, m_transOrRotateAxis);
				}
				break;
				default:break;
				}


			}
			if ((m_transOrRotateFieldAxis != E_MODEL_TYPE_FIELD_ANCHOR) &&
				(m_transOrRotateFieldAxis != E_MODEL_TYPE_FIELD_SECTOR) &&
				(m_transOrRotateFieldAxis != E_MODEL_TYPE_FIELD_SECTOR_YAW) &&
				(m_transOrRotateFieldAxis != E_MODEL_TYPE_FIELD_SECTOR_PITCH))
			{
				if (m_bDragger != -1)
				{
					m_pOSGHandler->m_pSenceData->updateNodeProjection(m_lastSelectNode, m_bDragger);
					m_bDragger = 0;
				}
			}
		}

		if (ea.getButton() == osgGA::GUIEventAdapter::RIGHT_MOUSE_BUTTON)
		{
			m_rButtonDown = false;
		}
		if (ea.getButton() == osgGA::GUIEventAdapter::MIDDLE_MOUSE_BUTTON)
		{
			updateCameraManipulatorInfo();
		}
	}break;

	case osgGA::GUIEventAdapter::USER:
	{
		const UserEventInfo* ti = dynamic_cast<const UserEventInfo*>(ea.getUserData());
        if(ti)
        {
            switch (ti->m_eventType)
            {
                //        case UserEventInfo::E_EVENT_TYPE_SELECTMODEL:
                //			{
                //				if (m_selectParentNode && m_pViewer)
                //				{
                //					if (m_bViewRotate)
                //					{
                //						m_angle += 0.5;

                //						if (m_angle > 360)
                //						{
                //							m_angle = 0;
                //						}
                //						m_viewDirection = RotateAngleAxis(m_angle, m_viewOriginDirection, m_viewAxis);
                //						moveCameraFocusNode(m_selectParentNode, m_pViewer);
                //					}
                //				}
                //			}
                //			break;
            case UserEventInfo::E_EVENT_TYPE_DOUBLECLICKSELECTMODEL:
            {
                UserEventSelectModelInfo* peventdata = dynamic_cast<UserEventSelectModelInfo*>(ti->peventdata.get());
                if(peventdata)
                {
                    dealGetTargetNode(peventdata->m_modelName, peventdata->m_nodeName, true);
                }
            }
            break;
            case UserEventInfo::E_EVENT_TYPE_SELECTMODEL:
            {
                UserEventSelectModelInfo* peventdata = dynamic_cast<UserEventSelectModelInfo*>(ti->peventdata.get());
                if(peventdata)
                {
                    dealGetTargetNode(peventdata->m_modelName, peventdata->m_nodeName, false);
                }
            }
            break;
            case UserEventInfo::E_EVENT_TYPE_FOCUSORIGIN:
            {
                //				foucsTargetModel();
                foucsOriginModel();
            }
            break;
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
            case UserEventInfo::E_EVENT_TYPE_RESETSELECTMODL:
            {
                m_lastSelectNode = nullptr;
            }
            break;
            case UserEventInfo::E_EVENT_TYPE_ADDMODEL:
            {
                if (m_pOSGHandler)
                {
                    UserEventAddModelInfo* peventdata = dynamic_cast<UserEventAddModelInfo*>(ti->peventdata.get());
                    if(peventdata)
                    {
                        m_pOSGHandler->m_pSenceData->addModelNode(peventdata->m_modelfilepath, peventdata->m_modelindex,peventdata->m_bLoad);
                    }
                }
            }
            break;


            case UserEventInfo::E_EVENT_TYPE_CLEARMODEL:
            {
                resetDisplay();
                if (m_pOSGHandler)
                {
                    m_pOSGHandler->m_pSenceData->clearModel();
                }
            }
            break;
            case UserEventInfo::E_EVENT_TYPE_CLEARFIELD:
            {
                resetDisplay();
                if (m_pOSGHandler)
                {
                    UserEventFieldSensingInfo* peventdata = dynamic_cast<UserEventFieldSensingInfo*>(ti->peventdata.get());
                    if(peventdata)
                    {
                        m_pOSGHandler->m_pSenceData->clearField(peventdata->m_fieldid);
                    }
                }
            }
            break;
            case UserEventInfo::E_EVENT_TYPE_CLEARSENSING:
            {
                resetDisplay();
                if (m_pOSGHandler)
                {
                    UserEventFieldSensingInfo* peventdata = dynamic_cast<UserEventFieldSensingInfo*>(ti->peventdata.get());
                    if(peventdata)
                    {
                        m_pOSGHandler->m_pSenceData->clearSensing(peventdata->m_fieldid, peventdata->m_sensingid);
                    }
                }
            }
            break;

            case UserEventInfo::E_EVENT_TYPE_ADDPOI:
            {
                if (m_pOSGHandler)
                {
                    UserEventPOIInfo* peventdata = dynamic_cast<UserEventPOIInfo*>(ti->peventdata.get());
                    if(peventdata)
                    {
                        m_pOSGHandler->m_pSenceData->addPoi(peventdata->m_poiid, peventdata->m_poiname, peventdata->m_poix, peventdata->m_poiy, peventdata->m_poiz);
                    }
                }
            }
            break;
            case UserEventInfo::E_EVENT_TYPE_CLEARPOI:
            {
                if (m_pOSGHandler)
                {
                    UserEventPOIInfo* peventdata = dynamic_cast<UserEventPOIInfo*>(ti->peventdata.get());
                    if(peventdata)
                    {
                        m_pOSGHandler->m_pSenceData->clearPoi(peventdata->m_poiid);
                    }
                }
            }
            break;

            case UserEventInfo::E_EVENT_TYPE_UPDATEPOI:
            {
                if (m_pOSGHandler)
                {
                    UserEventPOIInfo* peventdata = dynamic_cast<UserEventPOIInfo*>(ti->peventdata.get());
                    if(peventdata)
                    {
                        m_pOSGHandler->m_pSenceData->updatePoi(peventdata->m_poiid, peventdata->m_poix, peventdata->m_poiy, peventdata->m_poiz);
                    }
                }
            }
            break;
            case UserEventInfo::E_EVENT_TYPE_INITNODE:
            {
                if (m_pOSGHandler)
                {
                    MapSceneData* pMapSceneData = nullptr;
                    pMapSceneData = dynamic_cast<MapSceneData*>(m_pOSGHandler->m_pSenceData);
                    if(pMapSceneData)
                    {
                        UserEventInitNodeInfo* peventdata = dynamic_cast<UserEventInitNodeInfo*>(ti->peventdata.get());
                        if(peventdata)
                        {
                            pMapSceneData->initNode(peventdata->agentid,
                                                    peventdata->name,
                                                    peventdata->itype,
                                                    peventdata->modelPath,
                                                    peventdata->lon,
                                                    peventdata->lat,
                                                    peventdata->hgt,
                                                    peventdata->roll,
                                                    peventdata->pitch,
                                                    peventdata->yaw,
                                                    peventdata->modelsize,
                                                    peventdata->lineColor,
                                                    peventdata->fillColor,
                                                    peventdata->lineWidth);
                        }
                    }
                }
            }
            break;

            case UserEventInfo::E_EVENT_TYPE_UPDATENODELINECOLOR:
            {
                if (m_pOSGHandler)
                {
                    MapSceneData* pMapSceneData = nullptr;
                    pMapSceneData = dynamic_cast<MapSceneData*>(m_pOSGHandler->m_pSenceData);
                    if(pMapSceneData)
                    {
                        UserEventInitNodeInfo* peventdata = dynamic_cast<UserEventInitNodeInfo*>(ti->peventdata.get());
                        if(peventdata)
                        {
                            pMapSceneData->updateLineColor(peventdata->agentid, peventdata->lineColor);
                        }
                    }
                }
            }
            break;

            case UserEventInfo::E_EVENT_TYPE_UPDATENODELINEWIDTH:
            {
                if (m_pOSGHandler)
                {
                    MapSceneData* pMapSceneData = nullptr;
                    pMapSceneData = dynamic_cast<MapSceneData*>(m_pOSGHandler->m_pSenceData);
                    if(pMapSceneData)
                    {
                        UserEventInitNodeInfo* peventdata = dynamic_cast<UserEventInitNodeInfo*>(ti->peventdata.get());
                        if(peventdata)
                        {
                            pMapSceneData->updateLineWidth(peventdata->agentid,peventdata->lineWidth);
                        }
                    }
                }
            }
            break;

            case UserEventInfo::E_EVENT_TYPE_UPDATETRACKINGLIST:
            {
                if (m_pOSGHandler)
                {
                    MapSceneData* pMapSceneData = nullptr;
                    pMapSceneData = dynamic_cast<MapSceneData*>(m_pOSGHandler->m_pSenceData);
                    if(pMapSceneData)
                    {
                        UserEventUpdateTrckingListInfo* peventdata = dynamic_cast<UserEventUpdateTrckingListInfo*>(ti->peventdata.get());
                        if(peventdata)
                        {
                            pMapSceneData->updatePosList(peventdata->agentid,peventdata->poslist,peventdata->llaList_down,peventdata->cls);
                        }
                    }
                }
            }
            break;
            case UserEventInfo::E_EVENT_TYPE_UPDATETRACKINGPOS:
            {
                if (m_pOSGHandler)
                {
                    MapSceneData* pMapSceneData = nullptr;
                    pMapSceneData = dynamic_cast<MapSceneData*>(m_pOSGHandler->m_pSenceData);
                    if(pMapSceneData)
                    {
                        UserEventUpdateTrckingPosInfo* peventdata = dynamic_cast<UserEventUpdateTrckingPosInfo*>(ti->peventdata.get());
                        if(peventdata)
                        {
                            pMapSceneData->updateEntityPos(peventdata->agentid, peventdata->lon, peventdata->lat, peventdata->hgt, peventdata->roll, peventdata->pitch, peventdata->yaw);
                        }
                    }
                }
            }
            break;

            case UserEventInfo::E_EVENT_TYPE_CLEARTRACKINGPOS:
            {
                if (m_pOSGHandler)
                {
                    MapSceneData* pMapSceneData = nullptr;
                    pMapSceneData = dynamic_cast<MapSceneData*>(m_pOSGHandler->m_pSenceData);
                    if(pMapSceneData)
                    {
                        UserEventClearTrckingPosInfo* peventdata = dynamic_cast<UserEventClearTrckingPosInfo*>(ti->peventdata.get());
                        if(peventdata)
                        {
                            pMapSceneData->clearEntityTracking(peventdata->agentid);
                        }
                    }
                }
            }
            break;

            case UserEventInfo::E_EVENT_TYPE_CLEARALL:
            {
                if (m_pOSGHandler)
                {
                    MapSceneData* pMapSceneData = nullptr;
                    pMapSceneData = dynamic_cast<MapSceneData*>(m_pOSGHandler->m_pSenceData);
                    if(pMapSceneData)
                    {
                        UserEventClearTrckingPosInfo* peventdata = dynamic_cast<UserEventClearTrckingPosInfo*>(ti->peventdata.get());
                        if(peventdata)
                        {
                            pMapSceneData->clearAll();
                        }
                    }
                }
            }
            break;

            case UserEventInfo::E_EVENT_TYPE_VISIABLETRACKINGPOS:
            {
                if (m_pOSGHandler)
                {
                    MapSceneData* pMapSceneData = nullptr;
                    pMapSceneData = dynamic_cast<MapSceneData*>(m_pOSGHandler->m_pSenceData);
                    if(pMapSceneData)
                    {
                        UserEventVisiableTrckingPosInfo* peventdata = dynamic_cast<UserEventVisiableTrckingPosInfo*>(ti->peventdata.get());
                        if(peventdata)
                        {
                            pMapSceneData->visibleEntityTracking(peventdata->agentid, peventdata->evisiable_attr, peventdata->bvisiable);
                        }
                    }
                }
            }
            break;

            case UserEventInfo::E_EVENT_TYPE_ADDFIELD:
            {
                if (m_pOSGHandler)
                {
                    UserEventFieldSensingInfo* peventdata = dynamic_cast<UserEventFieldSensingInfo*>(ti->peventdata.get());
                    if(peventdata)
                    {
                        m_pOSGHandler->m_pSenceData->addField(peventdata->m_fieldid, peventdata->m_yawAngle, peventdata->m_yawFlareAngle, peventdata->m_pitchAngle, peventdata->m_pitchFlareAngle);
                    }
                }
            }
            break;
            case UserEventInfo::E_EVENT_TYPE_ADDSENSING:
            {
                if (m_pOSGHandler)
                {
                    UserEventFieldSensingInfo* peventdata = dynamic_cast<UserEventFieldSensingInfo*>(ti->peventdata.get());
                    if(peventdata)
                    {
                        m_pOSGHandler->m_pSenceData->addSensing(peventdata->m_fieldid, peventdata->m_sensingid, peventdata->m_yawAngle, peventdata->m_yawFlareAngle, peventdata->m_pitchAngle, peventdata->m_pitchFlareAngle);
                    }
                }
            }
            break;
            case UserEventInfo::E_EVENT_TYPE_UPDATEFIELD:
            {
                if (m_pOSGHandler)
                {
                    UserEventFieldSensingInfo* peventdata = dynamic_cast<UserEventFieldSensingInfo*>(ti->peventdata.get());
                    if(peventdata)
                    {
                        m_pOSGHandler->m_pSenceData->updateField(peventdata->m_fieldid, peventdata->m_trans);
                    }
                }
            }
            break;
            case UserEventInfo::E_EVENT_TYPE_UPDATESENSING:
            {
                if (m_pOSGHandler)
                {
                    UserEventFieldSensingInfo* peventdata = dynamic_cast<UserEventFieldSensingInfo*>(ti->peventdata.get());
                    if(peventdata)
                    {
                        m_pOSGHandler->m_pSenceData->updateSensing(peventdata->m_sensingid, peventdata->m_yawAngle, peventdata->m_yawFlareAngle, peventdata->m_pitchAngle, peventdata->m_pitchFlareAngle);
                    }
                }
            }
            break;
            case UserEventInfo::E_EVENT_TYPE_UPDATESENSING_RADIUS:
            {
                if (m_pOSGHandler)
                {
                    UserEventFieldSensingInfo* peventdata = dynamic_cast<UserEventFieldSensingInfo*>(ti->peventdata.get());
                    if(peventdata)
                    {
                        m_pOSGHandler->m_pSenceData->updateSensingRadius(peventdata->m_sensingid, peventdata->m_radius);
                    }
                }
            }
            break;
            case UserEventInfo::E_EVENT_TYPE_CHANGE_MODEL_MODE:
            {
                UserEventUpdateModelModeInfo* peventdata = dynamic_cast<UserEventUpdateModelModeInfo*>(ti->peventdata.get());
                if(peventdata)
                {
                    m_eModel_mode = peventdata->m_eModel_mode;
                }
                if (E_MODEL_MODE_EDIT != m_eModel_mode)
                {
                    resetDisplay();
                }
            }
            break;

            default: break;
            }
        }
    }
	break;
	default:
		return false;
	}
	return false;
}

void UserPickEventHandler::dealGetTargetNode(const QString & modelName, const QString & nodeName, bool bClearLast)
{
}

void UserPickEventHandler::foucsOriginModel()
{

}

void UserPickEventHandler::foucsOriginAppendModel()
{
    osg::ref_ptr<osg::Node> rootNodeP = m_pViewer->getSceneData();
    osg::ref_ptr<osg::Node> rootNode = rootNodeP->asGroup()->getChild(0)->asNode();

    osg::BoundingSphere bs = rootNode->getBound();
    double radius = rootNode->getBound().radius();

    osg::Vec3f cameraCenter = rootNode->getBound().center();
    tagCameraViewInfo cameraView;
    //cameraView.m_cameraEye = osg::Vec3d(0.0, 0.0, 60.0);
    //cameraView.m_cameraCenter = cameraCenter;
    //cameraView.m_cameraUp = osg::Vec3d(0.0, 1.0, 0.0);

    cameraView.m_cameraEye = _cameraEye;
    cameraView.m_cameraCenter = cameraCenter;
    cameraView.m_cameraUp = _cameraUp;

    setCameraFocus(cameraView);

}

void UserPickEventHandler::updateCameraManipulatorInfo()
{
	osg::Vec3f cameraCenter;
	double radius;
	if (m_currentSelectNode)
	{
		//		osg::ref_ptr<osg::Node> rootNode = m_pViewer->getSceneData();
		cameraCenter = m_currentSelectNode->getBound().center();
		radius = m_currentSelectNode->getBound().radius();
	}
	else
	{
		osg::ref_ptr<osg::Node> rootNode = m_pViewer->getSceneData();
		cameraCenter = rootNode->getBound().center();
		radius = rootNode->getBound().radius();
	}


	tagCameraViewInfo cameraModuleView;

#ifdef REFOCUS_BY_MANIPULATOR_TRANSFORMATION
	osg::ref_ptr<osgGA::TrackballManipulator> manipulator = dynamic_cast<osgGA::TrackballManipulator*>(m_pViewer->getCameraManipulator());

	if (manipulator)
	{
		osg::Vec3d cameraEye;
		osg::Vec3d cameraCenter;
		osg::Vec3d cameraUp;
		manipulator->getTransformation(cameraEye, \
			cameraCenter, \
			cameraUp);


		cameraModuleView.m_cameraEye = cameraEye;
		cameraModuleView.m_cameraCenter = cameraCenter;
		cameraModuleView.m_cameraUp = cameraUp;
	}
#else
	m_pViewer->getCamera()->getViewMatrixAsLookAt(cameraModuleView.m_cameraEye,
		cameraModuleView.m_cameraCenter, \
		cameraModuleView.m_cameraUp);
#endif



	//	//始终将视角中心对准目标节点中心，此会导致鼠标中键的平移无效，不能到达所见即最终所得
	////	cameraModuleView.m_cameraCenter = cameraCenter;


	//	ModelManager::getInstance()->m_cameraModuleView = cameraModuleView;


	////	setCameraFocus(cameraModuleView);
	////
	////  	m_pViewer->getCamera()->setViewMatrixAsLookAt(ModelManager::getInstance()->m_cameraModuleView.m_cameraEye,\
	////  		ModelManager::getInstance()->m_cameraModuleView.m_cameraCenter, \
	////  		ModelManager::getInstance()->m_cameraModuleView.m_cameraUp);

	// 	emit updateCurrentInfoSignal();
}



void UserPickEventHandler::updateCurrentNodeInfo(osg::ref_ptr<osg::Node> node, int mode, const osg::Matrix &matrixResultComplate)
{
	m_pOSGHandler->m_pSenceData->updateNodeInfo(node, mode, matrixResultComplate);
}


bool UserPickEventHandler::getMatrixTransfrom(osg::ref_ptr<osg::Node> node, \
	osg::ref_ptr<osg::MatrixTransform> &pNodeMatrixTrans, \
	osg::ref_ptr<osg::MatrixTransform> &pAxisMatrixTrans)
{
	osg::ref_ptr<osg::Transform> pNodeTransform = node->asGroup()->getChild(0)->asTransform();
	if (!pNodeTransform)
	{
		return false;
	}
	pNodeMatrixTrans = pNodeTransform->asMatrixTransform();
	if (!pNodeMatrixTrans)
	{
		return false;
	}

	osg::ref_ptr<osg::Transform> pAxisTransform = node->asGroup()->getChild(1)->asTransform();
	pAxisMatrixTrans = pAxisTransform->asMatrixTransform();
	return true;
}


void UserPickEventHandler::nodeScaleOrRotateOrTranslate(const osg::Matrixd &matrixTmp, int mode)
{
	if (m_currentSelectNode && \
		m_currentSelectNode->asGroup()->getChild(0))
	{
		m_pOSGHandler->m_pSenceData->dealNodeTrans(m_currentSelectNode, matrixTmp, mode);
	}
}

void UserPickEventHandler::resetDisplay()
{
	if (m_lastSelectNode)
	{
		uint64_t id = DrawFunc::getModelId(m_lastSelectNode);
		uint64_t instanceid = DrawFunc::getInstanceId(m_lastSelectNode);
		m_pOSGHandler->m_pSenceData->selectSlot(instanceid, id, false);
		m_lastSelectNode = nullptr;
	}

	if (m_transOrRotateAxis != E_MODEL_TYPE_NULL && m_instanceId != 0)
	{
		m_pOSGHandler->m_pSenceData->selectAxisSlot(m_instanceId, m_transOrRotateAxis, false);
		m_transOrRotateAxis = E_MODEL_TYPE_NULL;
		m_instanceId = 0;
	}

	if (m_transOrRotateFieldAxis != E_MODEL_TYPE_NULL && m_instanceFieldId != 0)
	{
		m_pOSGHandler->m_pSenceData->selectAxisSlot(m_instanceFieldId, m_transOrRotateFieldAxis, false);
		m_transOrRotateFieldAxis = E_MODEL_TYPE_NULL;
		m_instanceFieldId = 0;
	}
	m_pOSGHandler->m_pSenceData->setCoordianteGroupVisiable(false, osg::Matrix::identity(), nullptr);
	m_pOSGHandler->m_pSenceData->showBoundingBox(nullptr);

	emit resetFocusNodeSignal();
}

bool getMatrixTransfromByModelNode(osg::ref_ptr<osg::Node> node, \
	osg::ref_ptr<osg::MatrixTransform> &pNodeMatrixTrans, \
	osg::ref_ptr<osg::MatrixTransform> &pAxisMatrixTrans)
{
	osg::ref_ptr<osg::Transform> pNodeTransform = node->asGroup()->getChild(0)->asTransform();
	if (!pNodeTransform)
	{
		return false;
	}
	pNodeMatrixTrans = pNodeTransform->asMatrixTransform();
	if (!pNodeMatrixTrans)
	{
		return false;
	}

	if (node->asGroup()->getParent(0)->getChild(1))
	{
		osg::ref_ptr<osg::Transform> pAxisTransform = node->asGroup()->getParent(0)->getChild(1)->asTransform();
		pAxisMatrixTrans = pAxisTransform->asMatrixTransform();
	}
	return true;
}

bool getMatrixTransfromByCoordinateNode(osg::ref_ptr<osg::Node> node, \
	osg::ref_ptr<osg::MatrixTransform> &pNodeMatrixTrans, \
	osg::ref_ptr<osg::MatrixTransform> &pAxisMatrixTrans)
{
	osg::ref_ptr<osg::Transform> pNodeTransform = node->asGroup()->getParent(0)->getParent(0)->getChild(0)->asTransform();
	if (!pNodeTransform)
	{
		return false;
	}
	pNodeMatrixTrans = pNodeTransform->asMatrixTransform();
	if (!pNodeMatrixTrans)
	{
		return false;
	}

	osg::ref_ptr<osg::Transform> pAxisTransform = node->asGroup()->getParent(0)->asTransform();
	pAxisMatrixTrans = pAxisTransform->asMatrixTransform();
	return true;
}

void UserPickEventHandler::foucsTargetModel()
{
	//	tagCheckMethodContext sCheckMethodContext = ModelManager::getInstance()->getFoucsModelMethod();

	//	QMap<ModelNodeInfoType, osg::ref_ptr<osg::Node>>  & NodeMap = ModelManager::getInstance()->getNameToNodeMap();
	//	QMap<ModelNodeInfoType, osg::ref_ptr<osg::Node>> ::iterator itor = NodeMap.find(ModelNodeInfoType(sCheckMethodContext.m_foucsModelInfo.m_displayModelName, sCheckMethodContext.m_foucsModelInfo.m_displayNodeName));
	//	if (itor == NodeMap.end())
	//	{
	//		return;
	//	}
	//	osg::Node* nodetmp = itor.value();
	//	m_currentSelectNode = nodetmp;
	//	setCameraFocus(sCheckMethodContext.m_moduleView);

	//	dealHighLightModel(sCheckMethodContext);
	//	dealAnimatModel(sCheckMethodContext.m_animatModel);
	//	dealArrowModel(sCheckMethodContext.m_arrowTipsModel);
	//	dealTextModel(sCheckMethodContext.m_textTipsModel);
}



void UserPickEventHandler::dealPickNode()
{
	//设置模型节点操作坐标
	if (m_currentSelectNode)
	{
		//第一层MatrixTransform 是 gaeadiplay 用户编辑的
		if (m_currentSelectNode->asGroup()->getChild(0) &&
			m_currentSelectNode->asGroup()->getChild(0)->asTransform() &&
			m_currentSelectNode->asGroup()->getChild(0)->asTransform()->asMatrixTransform())
		{
			osg::ref_ptr<osg::MatrixTransform> pNodeMatrixTrans = m_currentSelectNode->asGroup()->getChild(0)->asTransform()->asMatrixTransform();
			if (m_pOSGHandler && m_pOSGHandler->m_pSenceData)
			{
				osg::ref_ptr<osg::Node> nodeptr = dynamic_cast<osg::Node*>(pNodeMatrixTrans->asNode());
				osg::Matrix matrixTmp = osg::Matrix::translate(pNodeMatrixTrans->getMatrix().getTrans());
				//第二层MatrixTransform 是 fbx 文件 自带的
				if (m_currentSelectNode->asGroup()->getParent(0) &&
					m_currentSelectNode->asGroup()->getParent(0)->asTransform() &&
					m_currentSelectNode->asGroup()->getParent(0)->asTransform()->asMatrixTransform())
				{
					osg::ref_ptr<osg::MatrixTransform> pNodeMatrixTransParent = m_currentSelectNode->asGroup()->getParent(0)->asTransform()->asMatrixTransform();

					matrixTmp *= osg::Matrix::translate(pNodeMatrixTransParent->getMatrix().getTrans());
					nodeptr = dynamic_cast<osg::Node*>(pNodeMatrixTransParent->asNode());
				}

				if (nodeptr->getNumParents() > 0)
				{
					DrawFunc::getRecursionMatrix(nodeptr->getParent(0), matrixTmp);
				}
				m_oldmatrix = getSelectNodeMatrix();
				m_pOSGHandler->m_pSenceData->setCoordianteGroupVisiable(true, matrixTmp, nodeptr, SceneData::E_COORDIANT_TYPE_ALL);
				m_pOSGHandler->m_pSenceData->showBoundingBox(pNodeMatrixTrans->asNode());
			}
		}
	}
}

osg::Matrixd UserPickEventHandler::getSelectNodeMatrix()
{
	osg::Matrixd nowmatrix = osg::Matrixd::identity();
	//设置模型节点操作坐标
	if (m_currentSelectNode)
	{
		//第一层MatrixTransform 是 gaeadiplay 用户编辑的
		if (m_currentSelectNode->asGroup()->getChild(0) &&
			m_currentSelectNode->asGroup()->getChild(0)->asTransform() &&
			m_currentSelectNode->asGroup()->getChild(0)->asTransform()->asMatrixTransform())
		{
			osg::ref_ptr<osg::MatrixTransform> pNodeMatrixTrans = m_currentSelectNode->asGroup()->getChild(0)->asTransform()->asMatrixTransform();
			if (m_pOSGHandler && m_pOSGHandler->m_pSenceData)
			{
				osg::ref_ptr<osg::Node> nodeptr = dynamic_cast<osg::Node*>(pNodeMatrixTrans->asNode());
				//第二层MatrixTransform 是 fbx 文件 自带的
				if (m_currentSelectNode->asGroup()->getParent(0) &&
					m_currentSelectNode->asGroup()->getParent(0)->asTransform() &&
					m_currentSelectNode->asGroup()->getParent(0)->asTransform()->asMatrixTransform())
				{
					osg::ref_ptr<osg::MatrixTransform> pNodeMatrixTransParent = m_currentSelectNode->asGroup()->getParent(0)->asTransform()->asMatrixTransform();					
					nodeptr = dynamic_cast<osg::Node*>(pNodeMatrixTransParent->asNode());
				}
				if (nodeptr->asTransform()->asMatrixTransform())
				{
					nowmatrix = nodeptr->asTransform()->asMatrixTransform()->getMatrix();
				}
			}
		}
	}
	return nowmatrix;
}

void UserPickEventHandler::PickNode(float x, float y, osgViewer::Viewer* pViewer, bool bMouseClick)
{
	osgUtil::LineSegmentIntersector::Intersections intersections;
	if (pViewer->computeIntersections(x, y, intersections))
	{
		for (osgUtil::LineSegmentIntersector::Intersections::iterator hitr = intersections.begin(); hitr != intersections.end(); ++hitr)
		{
			if (!hitr->nodePath.empty() && !(hitr->nodePath.back()->getName().empty()))
			{
				const osg::NodePath&np = hitr->nodePath;
				for (int i = np.size() - 1; i >= 0; --i)
				{
					osg::Node*nd = dynamic_cast<osg::Node*>(np[i]);
					if (nd && nd->getNumParents() > 0)
					{
						osg::ref_ptr<osg::Switch> switchParentNode = dynamic_cast<osg::Switch*>(nd->getParent(0));
						if (switchParentNode)
						{
							int modelTypeVal;
							switchParentNode->getUserValue(DISPLAY_MODEL_TYPE, modelTypeVal);
							E_MODEL_TYPE modelType = (E_MODEL_TYPE)modelTypeVal;
							switch (modelType)
							{
							case E_MODEL_TYPE_NULL:
								break;
							case E_MODEL_TYPE_DISPLAY_MODEL:
							{
								if (!bMouseClick)
								{
									return;
								}
								setCurrentSelectNode(switchParentNode);
								return;
							}
							break;
							case E_MODEL_TYPE_FIELD_ANCHOR:
							case E_MODEL_TYPE_FIELD_SECTOR:
							case E_MODEL_TYPE_FIELD_SECTOR_YAW:
							case E_MODEL_TYPE_FIELD_SECTOR_PITCH:
							{
								setCurrentSectorNode(modelType, switchParentNode);
								return;
							}
							break;
							case E_MODEL_TYPE_FIELD_PITCH_START:
							case E_MODEL_TYPE_FIELD_PITCH_END:
							case E_MODEL_TYPE_FIELD_YAW_START:
							case E_MODEL_TYPE_FIELD_YAW_END:
							case E_MODEL_TYPE_FIELD_ADJUST:
							{
								if (m_lastSelectNode)
								{
									uint64_t id = DrawFunc::getModelId(m_lastSelectNode);
									uint64_t instanceid = DrawFunc::getInstanceId(m_lastSelectNode);
									m_pOSGHandler->m_pSenceData->selectSlot(instanceid, id, false);
									m_lastSelectNode = nullptr;
								}

								//if (m_transOrRotateFieldAxis != E_MODEL_TYPE_NULL && m_instanceFieldId != 0)
								//{
								//	m_pOSGHandler->m_pSenceData->selectAxisSlot(m_instanceFieldId, m_transOrRotateFieldAxis, false);
								//	m_transOrRotateFieldAxis = E_MODEL_TYPE_NULL;
								//	m_instanceFieldId = 0;
								//}
								m_pOSGHandler->m_pSenceData->setCoordianteGroupVisiable(false, osg::Matrix::identity(), nullptr);
								m_pOSGHandler->m_pSenceData->showBoundingBox(nullptr);

								uint64_t instanceId;
								instanceId = DrawFunc::getInstanceId(switchParentNode);

								m_pOSGHandler->m_pSenceData->selectAxisSlot(instanceId, modelType, true);

								////取消上次选中模型的高亮
								if ((m_transOrRotateAxis != E_MODEL_TYPE_NULL && m_transOrRotateAxis != modelType) &&
									(m_instanceId != 0 && m_instanceId != instanceId))
								{
									m_pOSGHandler->m_pSenceData->selectAxisSlot(m_instanceId, m_transOrRotateAxis, false);
								}
								m_transOrRotateAxis = modelType;
								m_instanceId = instanceId;
								return;
							}
							break;
							default:
								break;
							}
						}
					}
				}
			}
		}
	}
	return;
}
bool UserPickEventHandler::pick(const double x, const double y, osgViewer::Viewer* pViewer, osg::Vec3dArray* pVec3dArrayOut)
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

osg::Vec3d UserPickEventHandler::screen2Word(osg::Vec3d screenVec3d, osgViewer::Viewer* pViewer)
{
	osg::ref_ptr<osg::Camera> pCamera = pViewer->getCamera();
	osg::Matrix matrix = pCamera->getViewMatrix() *	pCamera->getProjectionMatrix() * pCamera->getViewport()->computeWindowMatrix();
	osg::Matrix intertMatrix = osg::Matrix::inverse(matrix);
	osg::Vec3d worldVec3d = screenVec3d * intertMatrix;
	return worldVec3d;
}

osg::Vec3 UserPickEventHandler::screen2World(float x, float y, osgViewer::Viewer* pViewer)
{
	osg::Vec3 vec3;
	osg::ref_ptr<osg::Camera> camera = pViewer->getCamera();
	osg::Vec3 vScreen(x, y, 0);
	osg::Matrix mVPW = camera->getViewMatrix() * camera->getProjectionMatrix() * camera->getViewport()->computeWindowMatrix();
	osg::Matrix invertVPW;
	invertVPW.invert(mVPW);
	vec3 = vScreen * invertVPW;
	return vec3;
}

void UserPickEventHandler::setCameraFocus(const tagCameraViewInfo& cameraView)
{

	//#ifdef REFOCUS_BY_MANIPULATOR_TRANSFORMATION
//	osg::ref_ptr<osgGA::TrackballManipulator> manipulator = dynamic_cast<osgGA::TrackballManipulator*>(m_pViewer->getCameraManipulator());

//	if (manipulator)
//	{
//        manipulator->setTransformation(cameraView.m_cameraEye, cameraView.m_cameraCenter, cameraView.m_cameraUp);
//	}
    //#else
    if(m_pViewer->getCameraManipulator())
    {
        m_pViewer->getCameraManipulator()->setHomePosition(cameraView.m_cameraEye, cameraView.m_cameraCenter, cameraView.m_cameraUp);
    }
	m_pViewer->home();
	//#endif
}

void UserPickEventHandler::setCameraFocusModelNode(const QString& modelName, const QString& nodeName)
{
	//	ModelManager* m_pModelManager = ModelManager::getInstance();
	//	if (m_pModelManager)
	//	{
	//		tagCameraViewInfo pViewInfo = m_pModelManager->getModelViewInfo(modelName, nodeName);
	//		setCameraFocus(pViewInfo);
	//	}
}
