#ifndef COMMFUNC_H
#define COMMFUNC_H
#include <osg/Node>
#include <osg/Material>
#include <osg/Vec3>
#include <osg/Vec3f>
#include <osg/Vec3d>
#include <osg/Vec4>
#include <osg/LightSource>
#include <osg/Switch>
#include <osg/Shader>
#include <QString>
#include <osgText/Font>
#include "CommDef.h"
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/euler_angles.hpp>


#include <osg/Depth>
#include <osg/Texture2D>


#include <osgViewer/Viewer>

#include <osg/Quat>
#include <osg/Matrix>
#include <osg/ShapeDrawable>
#include <osg/Geometry>
#include <osg/Geode>
#include <osg/Transform>
#include <osg/Material>
#include <osg/NodeCallback>
#include <osg/Depth>
#include <osg/CullFace>
#include <osg/TexMat>
#include <osg/TexGen>
#include <osg/TexEnv>
#include <osg/TextureCubeMap>

#include <osgDB/WriteFile>
#include <osgDB/ReadFile>

#include <osgUtil/Optimizer>

#include "./LocationHelper.h"

#include "gaeactor_presentation_global.h"
static const osg::Vec4 unSelectColor = osg::Vec4(1.0f, 1.0f, 1.0f, 1.0f);
static const osg::Vec4 SelectColor = osg::Vec4(1.0f, 1.0f, 0.0f, 1.0f);


static const osg::Vec4 x_axis_color = osg::Vec4(1.0f, 0.0f, 0.0f, 1.0f);
static const osg::Vec4 y_axis_color = osg::Vec4(0.0f, 1.0f, 0.0f, 1.0f);
static const osg::Vec4 z_axis_color = osg::Vec4(0.0f, 0.0f, 1.0f, 1.0f);
static const osg::Vec4 ground_color = osg::Vec4(0.7f, 0.7f, 0.7f, 0.3f);
//static const osg::Vec4 background_color = osg::Vec4(0.219f, 0.219f, 0.219f, 0.5f);
static const osg::Vec4 background_color = osg::Vec4(0.0f, 0.0f, 0.0f, 0.5f);


static const std::string fontspath = "/fonts/arial.ttf";
//static const std::string fontspath = "/fonts/simhei.ttf";


struct  tagLightInfo
{
    int m_lightNum;
    osg::Vec4 m_position;
    osg::Vec3 m_direction;
    osg::Vec4 m_ambient;
    osg::Vec4 m_diffuse;
    float m_constantAttenuation;
    float m_linearAttenuation;
    float m_quadraticAttenuation;
    explicit tagLightInfo(int lightNum,
                          osg::Vec4 position,
                          osg::Vec3 direction,
                          osg::Vec4 ambient,
                          osg::Vec4 diffuse,
                          float constantAttenuation = 1.0,
                          float linearAttenuation = 0.0,
                          float quadraticAttenuation = 0.0)
        : m_lightNum(lightNum),
        m_position(position),
        m_direction(direction),
        m_ambient(ambient),
        m_diffuse(diffuse),
        m_constantAttenuation(constantAttenuation),
        m_linearAttenuation(linearAttenuation),
        m_quadraticAttenuation(quadraticAttenuation)
    {
    }
};

enum ENUM_LIGHT_POS
{
    ENUM_LIGHT_POS_X_LEFT,
    ENUM_LIGHT_POS_X_RIGHT,

    ENUM_LIGHT_POS_Y_LEFT,
    ENUM_LIGHT_POS_Y_RIGHT,
    ENUM_LIGHT_POS_Z_LEFT,
    ENUM_LIGHT_POS_Z_RIGHT,
};

static const float radius_Sector_len = 25.0f;
static const float radius_Sector_axix_radius = 0.5f;

static const float text_size = 1.0f;


struct tagGeodeParams{
    std::string name;
    std::vector<osg::Vec3d> vertexes;
    std::vector<osg::Vec4> colors;
    std::vector<osg::Vec3d> normals;
    std::vector<osg::Vec2d> texcoord;
    std::vector<osg::Vec3d> tangent;
    std::vector<osg::Vec3d> bitangent;
    struct tagDrawIndicesParams{
        osg::PrimitiveSet::Mode mode;
        std::vector<UINT32> indices;
    };
    std::vector<tagDrawIndicesParams> drawindices;

    struct tagDrawArraysParams{
        osg::PrimitiveSet::Mode mode;
        UINT32 startpos;
        UINT32 count;
    };
    std::vector<tagDrawArraysParams> drawarrays;
    osg::PrimitiveSet::Mode mode = osg::PrimitiveSet::LINE_STRIP;
    float lineWidth = 1.0;
    float pointSize = 4.0;
    int lineStipple = 0x00ff;
    bool blineStipple = false;
    bool bLight = false;
    bool bBlend = false;

    bool bMaterial = false;
    osg::Vec4 cMaterialAmbient;
    osg::Vec4 cMaterialDiffuse;

    bool bCullface = true;

    std::string vspath;
    std::string gspath;
    std::string fspath;
    float lineLength;
};




struct tagGenrateGridParams
{
    osg::Vec3d src_vertex;
    osg::Vec4 src_cl;
    std::vector<tagGeodeParams> gridlines;
    bool valid;

    std::string cell_index_str;
    std::string planet;
    double dRadius_meters_to_coordinates = 0.0;
    double samplePhi = 0.0;
    double sampleTheta = 0.0;
    double sampleRadius_meters = 0.0;
    uint8_t indexLevel = 4;
};


extern void gb2312ToUnicode(const std::string& src, std::wstring& result);
class GAEACTOR_PRESENTATION_EXPORT DrawFunc
{
public:
    DrawFunc() {};
    ~DrawFunc() {};


    static osg::Vec3f LatLngToSphericalCoordinateSystem(LAT_LNG latlng);
    static LAT_LNG SphericalCoordinateSystemToLatLng(osg::Vec3f pt);

    static double longitude_scale(double lat);
    static void xy2lonlat(double x,
                          double y,
                          double origin_loni,
                          double origin_lati,
                          double &loni,
                          double &lati);

    static void lonlat2xy(double loni,
                          double lati,
                          double origin_loni,
                          double origin_lati,
                          double &x,
                          double &y);
    static osg::ref_ptr<osg::LightSource> creteOneLight(tagLightInfo lightInfo);
    static void addLight(osg::ref_ptr<osg::Switch>& pSwitch, osg::Vec4 ambient, osg::Vec4 diffuse, bool bOn);
    static void removeLight(osg::ref_ptr<osg::Switch>& pSwitch);
    static void addNodeMaterial(osg::ref_ptr<osg::Node>& node, const osg::Vec4& materialColor, bool bOn = true);
    static void enableNodeLight(osg::ref_ptr<osg::Switch> & node, bool bOn);
    static void enableNodeMaterial(osg::ref_ptr<osg::Node> node, bool bOn, const osg::Vec4& materialColor);
    static void enableNodeHighLight(osg::ref_ptr<osg::Switch> & node, bool bOn, bool bSelectMode);
    static void enableNodeTransparent(osg::ref_ptr<osg::Node> node, bool bOn, float transparentPellucidity);
    static osg::ref_ptr<osg::Material> createMaterial(osg::Vec4 materialColor);
    static osg::ref_ptr<osg::Switch> addNodeSwitch(osg::ref_ptr<osg::Node> node, const QString& modelName, bool bAppend);
    static void LoadShaderSource(osg::Shader* shader, const std::string& fileName);
    static void getRecursionMatrix(osg::ref_ptr<osg::Node> model, osg::Matrix & matrix);
    static std::string getNodeName(osg::Node* node);
    static std::string getModelName(osg::Node* node);
    static uint64_t getModelId(osg::Node* node);
    static uint64_t getInstanceId(osg::Node* node);
    static QString getfromStdStringName(const std::string& str);
    static std::string gettoStdStringName(const QString& str);

    static void moveNodeToOrigin(osg::ref_ptr<osg::MatrixTransform> matrixTransform);
    static glm::quat getquat(const glm::vec3& eulerAngles);

    static glm::vec3 geteulerAngles(const glm::quat& quat);


    static osg::ref_ptr<osg::Switch> creatFieldLineArrow(E_MODEL_TYPE modelType, float ywaeularangle, float pitcheularangle, const std::string& name, const std::string& showText = "", osg::Vec4 color = osg::Vec4(0.0f, 1.0f, 0.0f, 1.0f), float len = 100, float radius = 10, float DescSize = 3, bool bTransparent = false);

    static osg::ref_ptr<osg::Switch> creatArrow(E_MODEL_TYPE modelType, const std::string& name, const std::string& showText = "", osg::Vec4 color = osg::Vec4(0.0f, 1.0f, 0.0f, 1.0f), float len = 100, float radius = 10, float DescSize = 3, bool bTransparent = false);
    static osg::ref_ptr<osg::Switch> creatText(E_MODEL_TYPE modelType, const std::string& name, const std::string& text, const osg::Vec4& color = osg::Vec4(1.0,1.0,1.0,1.0), float fSize = 32.0f, const osg::Vec3& position = osg::Vec3(0.0,0.0,0.0),bool bOutLine = true, osg::Vec4 outLineColor = osg::Vec4(0.0f, 0.0f, 0.0f, 1.0f),float outLineSize = 0.01f,bool bRenderBin = false, bool bScale = false, bool bTransparent = false);
    static osg::ref_ptr<osg::MatrixTransform> makeCoordinate(const std::string & coordinateName, const std::string &  coordinateModelName = "", const std::string &  coordinateNodeName = "", const std::string &  nodeName = "", float len = 1, float radius = 0.01);
    static bool getCoordinateInfo(osg::ref_ptr<osg::Switch> switchParentNode, std::string &  axisTargetNodeName, std::string &  axisCoordinateModelName, std::string &  axisCoordinateNodeName);

    //�������
    static osg::ref_ptr<osg::Node> createGround(osg::ref_ptr<osg::Node> model);

    //�������
    static osg::ref_ptr<osg::Node> createGroundGrid(int size = 100, int inum = 100);


    //�������
    static osg::ref_ptr<osg::Node> createBoundingBox(osg::ref_ptr<osg::Node> model);

    //����һ������
    static osg::ref_ptr<osg::Node> createLight2(ENUM_LIGHT_POS lightPosType, int num, osg::ref_ptr<osg::StateSet> stateset, osg::ref_ptr<osg::Node> model);

    static osg::Camera* createHUDBg(std::string imagePath);

    static void createBg(osg::Camera* pCamera, const std::string& imagePath);


    static osg::ref_ptr<osg::Node> CreateRect(E_MODEL_TYPE modelType, const std::string& name);

    static std::tuple<osg::ref_ptr<osg::Node>, osg::ref_ptr<osg::Node>, osg::ref_ptr<osg::Node>> CreateSector(float yawAngleStart, float yawAngleEnd, float pitchAngleStart, float pitchAngleEnd, osg::Vec4 sector, std::string& nodetype, bool bMainYaw = true);
    static osg::ref_ptr<osg::Node> CreateSphere(E_MODEL_TYPE modelType, osg::Vec3f centerpos, const std::string& name, float radius = 0.05, osg::Vec4 color = osg::Vec4(0.0f, 1.0f, 0.0f, 1.0f), float DescSize = 3, bool bTransparent = false);

    static osg::ref_ptr<osg::Switch> createGraphical(E_MODEL_TYPE modelType, std::string name, osg::ref_ptr<osg::Vec3Array> vertices, osg::ref_ptr<osg::Vec4Array> color, osg::PrimitiveSet::Mode glmode = osg::PrimitiveSet::POINTS, osg::Matrixf matrix_trans = osg::Matrixf());

    static std::tuple<osg::ref_ptr<osg::Node>, osg::ref_ptr<osg::Node>, osg::ref_ptr<osg::Node>> CreateField(float yawAngle, float yawFlareAngle, float pitchAngle, float pitchFlareAngle);


    static osg::ref_ptr<osg::Geometry> createOrbit(const osg::Vec3d& center, float radius, int segments, const osg::Vec4& color);
    static osg::ref_ptr<osg::Geometry> createEllipseOrbit(const std::vector<osg::Vec4d>& orbit, int segments, const osg::Vec4& color);
    static osg::ref_ptr<osg::Geometry> createLineOrbit(const std::vector<osg::Vec4d>& orbit, const osg::Vec4& color);
    static osg::ref_ptr<osg::Geometry> createSphereGeometry(const osg::Vec3d& center,const double& rotateAngle = 180, double dRadius = 1.0, int iHint = 18);

    static osg::ref_ptr<osg::Geode> createSphereGeometryEx(const std::vector<osg::Vec3d> & vertexes, const double& dRadius, const GLenum& mode = GL_LINE_STRIP, const std::vector<UINT32> & indices = std::vector<UINT32>(), const osg::Vec3d &center = osg::Vec3(0,0,0), const std::vector<osg::Vec4>& cls = std::vector<osg::Vec4>(), const double& lineWidth = 1.0, const double &scaleoffset = 1.0);

    static osg::ref_ptr<osg::Geode>  createGeode(const tagGeodeParams& params);
    static osg::ref_ptr<osg::Geometry> createGeometry(const tagGeodeParams &params);
    static void createGeometryShaderProgram(osg::ref_ptr<osg::Geometry> pGeom, const tagGeodeParams &params);
    static osg::ref_ptr<osg::Program> creatShaderProgram( const std::tuple<std::string, std::string, std::string> &shaderpath = std::make_tuple("","",""));


    static void nodeUpdateText(osg::Node *pNode,const osg::Vec3d &pos=osg::Vec3d(0,0,0), const std::string& showText = "",  osg::Vec4 color = osg::Vec4(0.0f, 1.0f, 0.0f, 1.0f), bool bOutLine = true, osg::Vec4 outLineColor = osg::Vec4(0.0f, 0.0f, 0.0f, 1.0f), float foutLineSize = 0.01f, float DescSize = 3, bool bRenderBin = false, bool bScale = false, bool bTransparent = false);
    static void nodeUpdateLines(osg::Node *pNode, const std::vector<tagGeodeParams> &geodeparams);
    static void nodeUpdateGrids(osg::ref_ptr<osg::Node> pPremeshNode,osg::ref_ptr<osg::Node> pIndexNode, int e_grid_type, const std::vector<tagGenrateGridParams> &grid_geometry);
    static void nodeAppendLines(osg::Node *pNode, const std::vector<tagGeodeParams> &geodeparams);
    static void updateOrbitLines(osg::Node*  pNode, const std::vector<tagGeodeParams> &geodeparams);
    //////////////////////////////////////////////////////////////////////////////////////////
    static void translatePlanetNode(osg::Node *pNode, const osg::Vec3d &transPos);
    static void rotatePlanetNode(osg::Node *pNode, const osg::Vec3d &eulerAngles);
    static void scalePlanetNode(osg::Node *pNode, const osg::Vec3d &fscalef);

    // utility uniform functions
    // ------------------------------------------------------------------------
    static void setBool(osg::ref_ptr<osg::Node> node, const std::string &name, bool value);
    static void setInt(osg::ref_ptr<osg::Node> node, const std::string &name, int value);
    static void setFloat(osg::ref_ptr<osg::Node> node, const std::string &name, float value);
    static void setDouble(osg::ref_ptr<osg::Node> node, const std::string &name, double value);
    static void setVec2f(osg::ref_ptr<osg::Node> node, const std::string &name, const osg::Vec2f &value);
    static void setVec2d(osg::ref_ptr<osg::Node> node, const std::string &name, const osg::Vec2d &value);
    // ------------------------------------------------------------------------
    static void setVec3f(osg::ref_ptr<osg::Node> node, const std::string &name, const osg::Vec3f &value);
    static void setVec3d(osg::ref_ptr<osg::Node> node, const std::string &name, const osg::Vec3d &value);
    // ------------------------------------------------------------------------
    static void setVec4f(osg::ref_ptr<osg::Node> node, const std::string &name, const osg::Vec4f &value);
    static void setVec4d(osg::ref_ptr<osg::Node> node, const std::string &name, const osg::Vec4d &value);
    // ------------------------------------------------------------------------
    static void setMat2f(osg::ref_ptr<osg::Node> node, const std::string &name, const osg::Matrix2  &mat);
    static void setMat2d(osg::ref_ptr<osg::Node> node, const std::string &name, const osg::Matrix2d  &mat);
    static void setMat3f(osg::ref_ptr<osg::Node> node, const std::string &name, const osg::Matrix3 &mat);
    static void setMat3d(osg::ref_ptr<osg::Node> node, const std::string &name, const osg::Matrix3d &mat);
    static void setMat4f(osg::ref_ptr<osg::Node> node, const std::string &name, const osg::Matrixf &mat);
    static void setMat4d(osg::ref_ptr<osg::Node> node, const std::string &name, const osg::Matrixd &mat);


    //更新立方体图纹理
    struct TexMatCallback : public osg::NodeCallback
    {
    public:

        TexMatCallback(osg::TexMat& tm) :
            _texMat(tm)
        {
            //
        }

        virtual void operator()(osg::Node* node, osg::NodeVisitor* nv)
        {
            osgUtil::CullVisitor* cv = dynamic_cast<osgUtil::CullVisitor*>(nv);
            if (cv)
            {
                //得到模型视图矩阵并设置旋转角度
                const osg::Matrix& MV = *(cv->getModelViewMatrix());
                const osg::Matrix R = osg::Matrix::rotate( osg::DegreesToRadians(112.0f), 0.0f,0.0f,1.0f)*
                                      osg::Matrix::rotate( osg::DegreesToRadians(90.0f), 1.0f,0.0f,0.0f);

                osg::Quat q = MV.getRotate();
                const osg::Matrix C = osg::Matrix::rotate( q.inverse() );

                //设置纹理矩阵
                _texMat.setMatrix( C*R );
            }

            traverse(node,nv);
        }

        //纹理矩阵
        osg::TexMat& _texMat;
    };

    //一个变换类，使天空盒绕视点旋转
    class MoveEarthSkyWithEyePointTransform : public osg::Transform
    {
    public:
        //局部矩阵计算成世界矩阵
        virtual bool computeLocalToWorldMatrix(osg::Matrix& matrix,osg::NodeVisitor* nv) const
        {
            osgUtil::CullVisitor* cv = dynamic_cast<osgUtil::CullVisitor*>(nv);
            if (cv)
            {
                osg::Vec3 eyePointLocal = cv->getEyeLocal();
                matrix.preMult(osg::Matrix::translate(eyePointLocal));
            }
            return true;
        }

        //世界矩阵计算为局部矩阵
        virtual bool computeWorldToLocalMatrix(osg::Matrix& matrix,osg::NodeVisitor* nv) const
        {
            osgUtil::CullVisitor* cv = dynamic_cast<osgUtil::CullVisitor*>(nv);
            if (cv)
            {
                osg::Vec3 eyePointLocal = cv->getEyeLocal();
                matrix.postMult(osg::Matrix::translate(-eyePointLocal));
            }
            return true;
        }
    };


    //读取立方图
    static osg::ref_ptr<osg::TextureCubeMap> readCubeMap(const std::string& imgpath);


    //创建天空盒
    static osg::ref_ptr<osg::Node> createSkyBox(const std::string& imgpath);

};

#endif //COMMFUNC_H
