#pragma once
#include <osg/PositionAttitudeTransform>
#include <osg/ShapeDrawable>
#include <osgEarth/GeoTransform>
#include <osgEarthAnnotation/LabelNode>
#include <osgEarthAnnotation/ModelNode>
#include <osgEarth/VirtualProgram>
#include <osgGA/GUIEventHandler>
#include <osgViewer/Viewer>
#include <osgEarth/GeoData>
#include <osgEarth/GeoMath>
#include <osgEarth/MapNode>
#include <osgEarth/LineDrawable>

#include <osgEarth/GeoTransform>
#include <osgEarth/ElevationQuery>
#include <osgEarthAnnotation/Common>
#include <osgEarthAnnotation/FeatureNode>
#include <osgEarthAnnotation/ModelNode>
#include <osgAnimation/UpdateMaterial>
#include <osgAnimation/BasicAnimationManager>
#include <QString>
//#include "Snapshot.h"
class TrackingPath;
#include "gaeactor_presentation_global.h"
namespace osgViewer {
class Viewer;
}
class GAEACTOR_PRESENTATION_EXPORT MapModelNode : public osg::Group
{
public:

    enum E_ATTRIBUTE
    {
        E_ATTRIBUTE_TRACKING_LINE = 0x01,
        E_ATTRIBUTE_TRACKING_PLANE = 0x02,
        E_ATTRIBUTE_TRACKING = E_ATTRIBUTE_TRACKING_LINE|E_ATTRIBUTE_TRACKING_PLANE,
        E_ATTRIBUTE_TAIL = 0x04,
        E_ATTRIBUTE_MODEL = 0x08,
        E_ATTRIBUTE_LABEL = 0x10,
        E_ATTRIBUTE_ALL = (E_ATTRIBUTE_TRACKING_LINE|
                           E_ATTRIBUTE_TRACKING_PLANE|
                           E_ATTRIBUTE_TAIL|
                           E_ATTRIBUTE_MODEL|
                           E_ATTRIBUTE_MODEL|
                           E_ATTRIBUTE_LABEL)
    };
    MapModelNode(const uint64_t &agentid,
                 const QString& name,
                 osgEarth::MapNode* mapNode,
                 const int &itype,
                 const QString &modelPath,
                 const osg::Vec3d &lla,
                 const float &modelsize = 1.0f,
                 const osg::Vec4d& lineColor = osg::Vec4d(1,1,0,1),
                 const float& lineWidth=1.0f);

    ~MapModelNode();
    void updatePosAtt(const osg::Vec3d& lla, const osg::Vec3d& hpr);

    void updatePosList(const std::vector<osg::Vec3d> &llas,
                       const std::vector<double> &llaList_down = std::vector<double>(),
                       const std::vector<std::tuple<osg::Vec4,osg::Vec4>> &cls = std::vector<std::tuple<osg::Vec4,osg::Vec4>>());

    void updateLineColor(const osg::Vec4d& lineColor);
    void updateLineWidth(const float& lineWidth);

    void setLabelVisible(bool b);
	void setPlaneModelVisible(bool b);
    void setRealPathVisible(uint64_t _E_ATTRIBUTE, bool b);
    void setTailVisible(bool b);
    void setVisible(const uint64_t &evisiable_attr, bool b);


    void updateCardInfo(QString cardInfo);

    osg::Vec3d getHPR();
    float getAlt();
    osg::Vec3d getLLA();

    osgEarth::GeoPoint getPosition();

    void changeCardLabelPos();

    osgEarth::Annotation::ModelNode* getPlaneModel();


    void clearRealPath();
protected:
    void initCardLabel(QString cardInfo);

    void createTail(const osg::Matrix& rot1);
    void BuildTail();
    void updateTailTransform(const osg::Vec3 &lla);
    void createFireBallAndDarkSmoke(osg::MatrixTransform* fireballAndSmoke_);
private:
    uint64_t node_id;
    QString m_name;
    int m_itype;
    QString m_modelpath;
    osgEarth::Annotation::ModelNode* m_planeModel;
	//跟随飞机模型的标签
    osgEarth::Annotation::LabelNode* m_labelNode;
    osgEarth::MapNode* m_mapNode;
    osg::Vec3d m_hpr;
    osg::Vec3d m_lla;
    //随动框位置索引
    int m_cardLabelPos;
    ////实时飞行航迹
    TrackingPath* m_realPath;

    osg::ref_ptr<osg::MatrixTransform>		contrail_modelTransform_world = nullptr;
    osg::ref_ptr<osg::MatrixTransform>		contrail_modelTransform_root = nullptr;
    std::unordered_map<osg::MatrixTransform*, osg::Matrix> m_fireballtransforms;



    osg::Matrix m_contrail_transform_base;
    osg::Matrix m_model_transform_base;


    std::unordered_map<uint64_t, bool> m_attr_visiable_status;

    osgEarth::GeoPoint m_model_gp;
};
