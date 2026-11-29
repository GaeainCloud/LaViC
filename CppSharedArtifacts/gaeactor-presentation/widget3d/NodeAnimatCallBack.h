#ifndef NOTEANIMATCALLBACK_H
#define NOTEANIMATCALLBACK_H
#include <QMap>
#include <osg/Callback>
#include <osg/Node>
#include <osg/Timer>
#include <osgAnimation/Keyframe>
#include <osg/MatrixTransform>
#include <osgAnimation/ActionAnimation>

#include <osgAnimation/Sampler>


enum ENUM_ANIMAT_TYPE
{
	ENUM_ANIMAT_TYPE_NULL,
	ENUM_ANIMAT_TYPE_ROTATE,
	ENUM_ANIMAT_TYPE_TRANS,
	ENUM_ANIMAT_TYPE_ROTATE_TRANS,
	ENUM_ANIMAT_TYPE_SCALE,
};

struct tagAnimatAction
{
	double m_animatTime;
	QList<double> m_animatAngle;
	ENUM_ANIMAT_TYPE m_animatType;
	bool m_actionEnable;
	osg::Vec3f m_animatAxis;
	QList<osg::Vec3f> m_animatTrans;
	tagAnimatAction()
	{
		m_animatTime = 0.0;
		m_actionEnable = false;
		m_animatType = ENUM_ANIMAT_TYPE_NULL;
		m_animatAxis = osg::Vec3f(0, 0, 0);
	}
};
struct tagArrowItemContext
{
	QString m_arrowItemName;
	QString m_arrowItemDesc;
	QString m_arrowItemTargetModelName;
	QString m_arrowItemTargetNodeName;
	osg::Vec3f m_arrowOffset;
	osg::Vec4f m_arrowRotateAngle;

};

struct tagGroupAnimatModels
{
	QString m_displayNodeName;
	QString m_displayModelName;
};

struct tagAnimatContext
{
	QString m_animatTarget;
	int m_animatGroupId;
	bool m_animatEnable;
	bool m_animatTrigger;
	QString m_animatTriggerCmd;
	QList<tagGroupAnimatModels> m_animatItem;
	QList<tagAnimatAction> m_animatKeyFrameAction;
	tagAnimatContext()
	{
		m_animatTriggerCmd = "";
		m_animatTrigger = false;
	}
};



struct tagArrowAnimatContext
{
	QString m_arrowName;
	int m_groupId;
	float m_arrowDescSize;
	bool m_arrowEnable;
	osg::Vec3f m_arrowColor;
	bool m_arrowTransparent;
	float m_arrowPellucidity;
	float m_arrowLen;
	float m_arrowRadius;
	
	
	QList<tagArrowItemContext> m_arrowItem;
	QList<tagAnimatAction> m_arrowKeyFrameAction;
};

struct tagChannelInfo
{
	osgAnimation::Channel* m_pChannel;
	osg::Vec3f m_animatRotateAxis;
	ENUM_ANIMAT_TYPE m_animatType;
	tagChannelInfo()
	{
		m_animatType = ENUM_ANIMAT_TYPE_NULL;
		m_pChannel = nullptr;
		m_animatRotateAxis = osg::Vec3f(0.0,0.0,0.0);
	}
	tagChannelInfo(ENUM_ANIMAT_TYPE animatType,osgAnimation::Channel* pChannel, osg::Vec3f animatRotateAxis)
	{
		m_animatType = animatType;
		m_pChannel = pChannel;
		m_animatRotateAxis = animatRotateAxis;
	}
};

class NodeAnimatActionManager
{
public:
	NodeAnimatActionManager()
	{
            m_animation = new osgAnimation::Animation();
	}
	~NodeAnimatActionManager()
	{
	}
	void updateAnimatAction(const QList<tagAnimatAction>& keyFrameActionList)
	{
            QMap<int, tagChannelInfo>::iterator itor = m_Channels.begin();
            while (itor != m_Channels.end())
            {
                m_animation->removeChannel(itor.value().m_pChannel);
                itor++;
            }
            m_Channels.clear();

            for (int i = 0; i < keyFrameActionList.size(); i++)
            {
                const tagAnimatAction & animatAction = keyFrameActionList.at(i);
                switch (animatAction.m_animatType)
                {
                case ENUM_ANIMAT_TYPE_ROTATE:
                {
                    appendRotate(animatAction.m_animatTime, animatAction.m_animatAngle, animatAction.m_animatAxis);
                }break;
                case ENUM_ANIMAT_TYPE_TRANS:
                {
					appendTrans(animatAction.m_animatTime, animatAction.m_animatTrans);
                }break;
                case ENUM_ANIMAT_TYPE_SCALE:
                {
                }break;

				case ENUM_ANIMAT_TYPE_ROTATE_TRANS:
				{
					appendRotate(animatAction.m_animatTime, animatAction.m_animatAngle, animatAction.m_animatAxis);
					appendTrans(animatAction.m_animatTime, animatAction.m_animatTrans);
				}
                default:
                    break;
                }
            }
	}

	void appendRotate(double animatTime, const QList<double> &animatAngle, osg::Vec3f animatAxis)
	{
		osg::ref_ptr<osgAnimation::DoubleKeyframeContainer> m_rotateKeyframeContainer = new osgAnimation::DoubleKeyframeContainer();

		for (int i = 0; i < animatAngle.size(); i++)
		{
			m_rotateKeyframeContainer->push_back(osgAnimation::DoubleKeyframe(i * animatTime / animatAngle.size(), osg::DegreesToRadians(animatAngle.at(i))));
		}

		osg::ref_ptr<osgAnimation::DoubleLinearSampler> m_rotateSampler = new osgAnimation::DoubleLinearSampler();
		m_rotateSampler->setKeyframeContainer(m_rotateKeyframeContainer.get());
		osg::ref_ptr<osgAnimation::DoubleLinearChannel> m_rotateChannel = new osgAnimation::DoubleLinearChannel();
		m_rotateChannel->setSampler(m_rotateSampler.get());
		
		m_Channels.insert(m_animation->getChannels().size(), tagChannelInfo(ENUM_ANIMAT_TYPE_ROTATE, m_rotateChannel, animatAxis));
		m_animation->addChannel(m_rotateChannel);
	}
	void appendTrans(double animatTime, const QList<osg::Vec3f> & animatTrans)
	{
		osg::ref_ptr<osgAnimation::Vec3KeyframeContainer> m_transKeyframeContainer = new osgAnimation::Vec3KeyframeContainer();
		
		for (int i = 0; i < animatTrans.size();i++)
		{
			m_transKeyframeContainer->push_back(osgAnimation::Vec3Keyframe(i *animatTime/ animatTrans.size(), animatTrans.at(i)));
		}

		osg::ref_ptr<osgAnimation::Vec3LinearSampler> m_transSampler = new osgAnimation::Vec3LinearSampler();
		m_transSampler->setKeyframeContainer(m_transKeyframeContainer.get());
		osg::ref_ptr<osgAnimation::Vec3LinearChannel>m_transeChannel = new osgAnimation::Vec3LinearChannel();
		m_transeChannel->setSampler(m_transSampler.get());

		m_Channels.insert(m_animation->getChannels().size(), tagChannelInfo(ENUM_ANIMAT_TYPE_TRANS, m_transeChannel, osg::Vec3f(0.0, 0.0, 0.0)));

		m_animation->addChannel(m_transeChannel);
	}
public:

	QMap<int, tagChannelInfo> m_Channels;
	osg::ref_ptr<osgAnimation::Animation > m_animation;
};

class NodeAnimatCallback : public osg::NodeCallback
{
public:
	NodeAnimatCallback()
	{
//        _startTick = osg::Timer::instance()->tick();
        m_nodeAnimatActionManager = new NodeAnimatActionManager();
	}

	void setOriginMatrix(const osg::Matrix &originMatrix)
	{
		m_originMatrix = originMatrix;
	}

	void startTick()
	{
		_startTick = osg::Timer::instance()->tick();
	}
	void updateAnimatAction(const QList<tagAnimatAction>& keyFrameActionList)
	{
            m_nodeAnimatActionManager->updateAnimatAction(keyFrameActionList);
	}
	~NodeAnimatCallback() 
	{
        if (m_nodeAnimatActionManager)
        {
                delete m_nodeAnimatActionManager;
                m_nodeAnimatActionManager = nullptr;
        }
	}
	virtual void operator()(osg::Node* node, osg::NodeVisitor* nv)
	{
            osg::MatrixTransform *mt = dynamic_cast<osg::MatrixTransform*>(node);
            if (mt)
            {
                double currentTick = osg::Timer::instance()->tick();
                double elaspedTime = osg::Timer::instance()->delta_s(_startTick, currentTick);

                m_nodeAnimatActionManager->m_animation->resetTargets();
                m_nodeAnimatActionManager->m_animation->setPlayMode(osgAnimation::Animation::LOOP);
                m_nodeAnimatActionManager->m_animation->update(elaspedTime);
                m_nodeAnimatActionManager->m_animation->setWeight(1.0);

                osgAnimation::ChannelList cls = m_nodeAnimatActionManager->m_animation->getChannels();
                osg::Matrix rotMatrix;
                for (int i = 0; i < cls.size();i++)
                {
                    osg::ref_ptr<osgAnimation::Channel> & pChannel = cls.at(i);
                    switch (m_nodeAnimatActionManager->m_Channels[i].m_animatType)
                    {
                    case ENUM_ANIMAT_TYPE_ROTATE:
                    {
                        double rotateAngle = dynamic_cast<osgAnimation::DoubleTarget*>(pChannel->getTarget())->getValue();
                        osg::Quat rotQuat(rotateAngle, m_nodeAnimatActionManager->m_Channels[i].m_animatRotateAxis);
                        osg::Matrix rotMatrixTmp(rotQuat);
                        rotMatrix = rotMatrix * rotMatrixTmp;
                    }break;
                    case ENUM_ANIMAT_TYPE_TRANS:
                    {
						osg::Vec3 transPos = dynamic_cast<osgAnimation::Vec3Target*>(pChannel->getTarget())->getValue();
						osg::Matrix rotMatrixTmp(osg::Matrix::translate(osg::Vec3f(transPos)));
						rotMatrix = rotMatrix * rotMatrixTmp;

                    }break;
                    case ENUM_ANIMAT_TYPE_SCALE:
                    {
                    }break;
                    default:
                        break;
                    }
                }

                mt->setMatrix(rotMatrix*m_originMatrix);
            }
            traverse(node, nv);
	}
protected:
        double _startTick;
	NodeAnimatActionManager * m_nodeAnimatActionManager;
	osg::Matrix m_originMatrix;
};
#endif // NOTESTATECALLBACK_H
