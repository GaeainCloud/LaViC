#pragma once
#include <osg/Light>
#include <osg/LightSource>
#include <osg/Group>
#include <osg/Node>
#include <osg/Material>
#include <osg/Texture2D>
#include <osg/Program>
#include <QtCore/QString>
#include <QtCore/QMap>
#include <QtCore/QMutex>
#include <osg/Matrix>
#include <QHash>
#include "./src/../head_define.h"

struct subNodeInfo
{
    bool bShowSwitch;
    bool bSelect;
    osg::ref_ptr<osg::Node> switchNode;
};

struct boundaryInfo
{
	float xMin;
	float xMax;
	float yMin;
	float yMax;
	float zMin;
	float zMax;
	float x_range;
	float y_range;
	float z_range;
};
class SceneData;
class NodeInstance : public osg::Group
{
public:
    explicit NodeInstance(SceneData *pSensceData, const std::string& pFile, osg::StateSet* rootStateSet);
    explicit NodeInstance(SceneData *pSensceData, osg::ref_ptr<osg::Node> pNode,osg::StateSet* rootStateSet);


	~NodeInstance();
    std::unordered_map<uint64_t, subNodeInfo> &getNodeSwitch();
    void setNodeSwitch(const uint64_t& nodeName, bool bSwitch);
	void setNodeSelect(const uint64_t& nodeName, bool bSelect);

	void setInstanceSelect(bool bSelect);
	void setInstanceSwitch(bool bSwitch);

	bool isInstanceSelect();
	bool isInstanceSwitch();

    bool isSceneNodeSelect();

    bool isSelectNode();
    void translateNode(const osg::Vec3f &transPos);
    void rotateNode(const osg::Vec3f &eulerAngles);
    void scaleNode(const osg::Vec3f &fscalef);
    void getModelSize();
    float getModelRadius();

	boundaryInfo getModelBoundry();

	void changeCoordate();

    void uniformSize();

    osg::Vec3f getModelCenter();

	osg::ref_ptr<osg::Node> getNode();
	osg::ref_ptr<osg::Node> getSwitchNode();

    QString getModelName();
    uint64_t getSwitchModelId();
	uint64_t getInstanceId();

    osg::Vec3f getTranslate();
    osg::Vec3f getRotate();
    osg::Vec3f getScale();

	osg::ref_ptr<osg::Vec3Array>  getProjectionCoordinate(float& xMin, float& xMax, float& yMin, float& yMax,float& zMin, float& zMax);
	void dealNodeTrans(osg::ref_ptr<osg::Node> node, const osg::Matrixd &matrixTmp, int mode);
	void addProjectionRoot();
	osg::ref_ptr<osg::Group> getProjectionRoot();

	void addPoi(uint64_t poiid, const QString& poiname, float x = 0, float y = 45, float z = 0);
	void updatePoi(uint64_t poiid, float x = 0, float y = 45, float z = 0);
	void clearPoi(uint64_t poiid);

	void buildProjection();
	void refreshProjection();

	void deal_outline(osg::ref_ptr<NodeInstance> pNodeInstance, osg::ref_ptr<osg::Vec3Array> vertices_boundary, osg::ref_ptr<osg::Vec3Array> vertices_pts);

	float getOriginRadius();
	float getScaleFactor();

	osg::ref_ptr<osg::Vec3Array> getHexCenterVertices();
    int getHexCenterVerticesRes();
private:
    osg::ref_ptr<osg::Node> createModel(const std::string& pFile);

	osg::ref_ptr<osg::Image> getImage(const std::string& filepath);
	osg::ref_ptr<osg::Program> createProgramShader();
	osg::ref_ptr<osg::Texture2D> createTexture2DState(const osg::ref_ptr<osg::Image> &image);

	void dealNode(osg::ref_ptr<osg::Node> node, const QString& modelName);
    void releaseNode(osg::ref_ptr<osg::Node>& node);

    void appendNodeCtrl(osg::ref_ptr<osg::Node> node);

	osg::Vec3f dealProjection(osg::Vec3f oript);
	void dealGemNode(osg::ref_ptr<osg::Node> node, osg::ref_ptr<osg::Vec3Array>& verticesresult, float& xMin, float& xMax, float& yMin, float& yMax, float& zMin, float& zMax);
private:
	QMutex m_switchMutex;
    std::unordered_map<uint64_t, subNodeInfo> m_nodeSwitch;
    osg::ref_ptr<osg::Node> m_node;
    SceneData *m_pSensceData;

	uint64_t m_instanceId;


	osg::ref_ptr<osg::Vec3Array> m_projection_vertices;

	struct hexpolygonStruct
	{
		osg::ref_ptr<osg::Vec3Array> _vertices_origin;
		osg::ref_ptr<osg::Vec3Array> _vertices;
		osg::ref_ptr<osg::Switch> _Node;
        int res;
	};

	struct projectionStruct
	{
		hexpolygonStruct ptsNode;
		hexpolygonStruct boundaryNode;
		hexpolygonStruct centerNode;
		std::vector<hexpolygonStruct> m_hexNodegeo;
	};
	projectionStruct m_projectionGeoData;
	osg::Matrix m_projectMatrix;

	std::unordered_map<uint64_t, std::tuple<QString, osg::Vec3f,osg::ref_ptr<osg::Node>>> m_pois;

	float m_originradius;
	float m_scaleFactor;
};



