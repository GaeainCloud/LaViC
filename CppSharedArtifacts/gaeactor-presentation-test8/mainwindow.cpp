#include "mainwindow.h"
#include "ex/MeshHolder.h"
#include "ui_mainwindow.h"
#include <QTimer>
#include <QtMath>
#include <QDateTime>

#include <QDir>
#include <QFileInfoList>
#include <random>
#include "components/function.h"

#include <ogr_geometry.h>
#include "widget3d/QtOsgWidget.h"
#include "widget3d/OSGManager.h"
#include "widget3d/ModelSceneData.h"

#include <osgViewer/Viewer>
#include <osgDB/ReadFile>
#include <osg/Program>
#include <osg/Shader>
#include <osg/Geometry>
#include <osg/Geode>
#include <osg/PolygonMode>
#include <osg/OcclusionQueryNode>
#include <osg/BlendFunc>
#include <osg/Uniform>
#include <osg/FrontFace>
#include <osg/ComputeBoundsVisitor>
#include "ShadowMapFBO.h"


float _earthSizeCoefficient = 1.0;
float earth_radius_base = 2.0;
float earth_radius = earth_radius_base*_earthSizeCoefficient;
osg::Vec3d earth_position(0,0,0);
osg::Vec3d sun_position(-30,0,0);


static float earth_planet_rotationAngle = 0;
static float earth_cloud_rotationAngle = 0;

enum E_GEODE_TYPE
{
    E_GEODE_TYPE_PLANET = 0x01,
    E_GEODE_TYPE_CLOUDS = 0x02,
    E_GEODE_TYPE_ATMOSPHERE = 0x04,
    E_GEODE_TYPE_ALL = E_GEODE_TYPE_PLANET | E_GEODE_TYPE_CLOUDS | E_GEODE_TYPE_ATMOSPHERE,
};

class PlanetNodeCallback : public osg::NodeCallback
{
public:
    PlanetNodeCallback(E_GEODE_TYPE eType, QtOSGWidget* _pModelWidget = nullptr)
        :m_eType(eType),
        m_pModelWidget(_pModelWidget)
    {}
    void operator()(osg::Node* node, osg::NodeVisitor* nv) override
    {
        switch(m_eType)
        {
        case E_GEODE_TYPE_PLANET:
        {
            updatePlanet(node);
        }
        break;
        case E_GEODE_TYPE_CLOUDS:
        {
            updateClouds(node);
        }
        break;
        case E_GEODE_TYPE_ATMOSPHERE:
        {
            updateAtmosSphere(node);
        }
        break;
        case E_GEODE_TYPE_ALL:
        {
            auto group = node->asGroup();
            if(group && group->getNumChildren() == 3)
            {
                osg::ref_ptr<osg::MatrixTransform> nodePlanetTransform =  dynamic_cast<osg::MatrixTransform*>(group->getChild(0)->asTransform());
                osg::ref_ptr<osg::MatrixTransform> cloudPlanetTransform =  dynamic_cast<osg::MatrixTransform*>(group->getChild(1)->asTransform());
                osg::ref_ptr<osg::MatrixTransform> atmosSpherePlanetTransform =  dynamic_cast<osg::MatrixTransform*>(group->getChild(2)->asTransform());

                if(cloudPlanetTransform)
                {
                    osg::ref_ptr<osg::Geode> pGeode = cloudPlanetTransform->getChild(0)->asGeode();
                    if(pGeode && pGeode->getNumDrawables() > 0)
                    {
                        osg::Drawable * pGeomDrawable = pGeode->getDrawable(0);
                        if(pGeomDrawable)
                        {
                            osg::Geometry*  pGeom = pGeomDrawable->asGeometry();
                            if(pGeom)
                            {
                                updateClouds(pGeom);
                            }
                        }
                    }
                }

                if(nodePlanetTransform)
                {
                    osg::ref_ptr<osg::Geode> pGeode = nodePlanetTransform->getChild(0)->asGeode();
                    if(pGeode && pGeode->getNumDrawables() > 0)
                    {
                        osg::Drawable * pGeomDrawable = pGeode->getDrawable(0);
                        if(pGeomDrawable)
                        {
                            osg::Geometry*  pGeom = pGeomDrawable->asGeometry();
                            if(pGeom)
                            {
                                updatePlanet(pGeom);
                            }
                        }
                    }
                }

                if(atmosSpherePlanetTransform)
                {
                    osg::ref_ptr<osg::Geode> pGeode = atmosSpherePlanetTransform->getChild(0)->asGeode();
                    if(pGeode && pGeode->getNumDrawables() > 0)
                    {
                        osg::Drawable * pGeomDrawable = pGeode->getDrawable(0);
                        if(pGeomDrawable)
                        {
                            osg::Geometry*  pGeom = pGeomDrawable->asGeometry();
                            if(pGeom)
                            {
                                updateAtmosSphere(pGeom);
                            }
                        }
                    }
                }

            }
        }
        break;
        }


        traverse(node, nv);
    }
private:
    void updatePlanet(osg::Node* node)
    {
        float camera_near = 0.001f;
        float camera_far = 20000.f;
        if(m_pModelWidget)
        {
            //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            osg::Vec3d _eye;
            osg::Vec3d _center;
            osg::Vec3d _up;

            m_pModelWidget->pOSGManager()->getOsgHandler()->m_pCamera->getViewMatrixAsLookAt(_eye, _center, _up);
            double fovy; double aspectRatio;
            double zNear; double zFar;

            m_pModelWidget->pOSGManager()->getOsgHandler()->m_pCamera->getProjectionMatrixAsPerspective(fovy,aspectRatio,zNear,zFar);
            //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

            osg::Matrix matrixTmp = osg::Matrix::identity();
            matrixTmp *= osg::Matrix::rotate(osg::DegreesToRadians(90.0), osg::Z_AXIS);

            osg::Vec3d _earth_position = earth_position * matrixTmp;
            osg::Vec3d _sun_position = sun_position * matrixTmp;


            osg::Matrix _cameraProjectionMatrix = m_pModelWidget->pOSGManager()->getOsgHandler()->m_pCamera->getProjectionMatrix();
            osg::Matrix _cameraViewMatrix = m_pModelWidget->pOSGManager()->getOsgHandler()->m_pCamera->getViewMatrix();
            zFar = camera_far;
            DrawFunc::setMat4f(node,"projection", _cameraProjectionMatrix);
            DrawFunc::setMat4f(node,"view", _cameraViewMatrix);
            DrawFunc::setVec3f(node, "viewPos", _eye);
            DrawFunc::setVec3f(node,"lightPos", _sun_position);
            DrawFunc::setVec3f(node,"starGlowTint", osg::Vec3f(0.99607843, 0.890196078, 0.725490196));
            DrawFunc::setFloat(node,"farPlane", zFar);
            DrawFunc::setFloat(node,"bias", 0.0005);
            DrawFunc::setInt(node,"shadowMap", 6);


            //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

            //                            const osg::Matrix lightProjection = osg::Matrixd::ortho(-earth_radius * 3.0f, earth_radius * 3.0f, -earth_radius * 3.0f, earth_radius * 3.0f, camera_near, camera_far);
            const osg::Matrix lightProjection = osg::Matrixd::ortho(-earth_radius * 3.0f, earth_radius * 3.0f, -earth_radius * 3.0f, earth_radius * 3.0f, zNear, zFar);
            const osg::Matrix lightView = osg::Matrixd::lookAt(_sun_position, _earth_position - _sun_position, osg::Vec3d(0.0, 1.0, 0.0));
            const osg::Matrix _lightSpaceMatrix = lightProjection * lightView;

            DrawFunc::setMat4f(node,"lightSpaceMatrix", _lightSpaceMatrix);

            DrawFunc::setBool(node,"isNearbyPlanetaryRing", false);


            //            if (renderableComponent.clouds)
            DrawFunc::setFloat(node,"yRotation", earth_cloud_rotationAngle - earth_planet_rotationAngle);

            //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////


            //            if (isRunTime)
            {
                earth_planet_rotationAngle += 0.0075;
            }

            auto Transform = node->getParent(0)->getParent(0)->asTransform();
            if(Transform)
            {
                auto matrixTransform = dynamic_cast<osg::MatrixTransform*>(Transform);
                if(Transform)
                {
                    osg::Matrix matrixold = matrixTransform->getMatrix();
                    //先平移到原点
                    osg::Vec3d oldtrans = matrixold.getTrans();
                    osg::Vec3d oldscale = matrixold.getScale();
                    osg::Matrix matrixTmp_m = osg::Matrix::identity();
                    matrixTmp_m *= osg::Matrix::rotate(osg::DegreesToRadians(-23.4f), osg::Z_AXIS);
                    matrixTmp_m *= osg::Matrix::rotate(osg::DegreesToRadians(earth_planet_rotationAngle), osg::Y_AXIS);
                    matrixTmp_m *= osg::Matrix::scale(oldscale);
                    matrixTmp_m *= osg::Matrix::translate(oldtrans);

                    DrawFunc::setMat4f(node, "model", matrixTmp_m * matrixTmp);
                }
            }
            //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

            DrawFunc::setBool(node,"hasNightTexture", true);
            DrawFunc::setBool(node,"hasSpecularMap", true);
            DrawFunc::setBool(node,"hasSpecular", true);
            DrawFunc::setBool(node,"hasClouds", true);
            DrawFunc::setBool(node,"isUseSphereIntersect", false);
            DrawFunc::setInt(node,"mainDiffuseTexture", 0);
            DrawFunc::setInt(node,"cloudTexture", 1);
            DrawFunc::setInt(node,"nightTexture", 2);
            DrawFunc::setInt(node,"normalMap", 3);
            DrawFunc::setInt(node,"specularMap", 4);
            DrawFunc::setFloat(node,"ambientFactor", 0.75f);
            //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        }
    }
    void updateClouds(osg::Node* node)
    {
        float camera_near = 0.001f;
        float camera_far = 20000.f;

        if(m_pModelWidget)
        {
            //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            osg::Vec3d _eye;
            osg::Vec3d _center;
            osg::Vec3d _up;

            m_pModelWidget->pOSGManager()->getOsgHandler()->m_pCamera->getViewMatrixAsLookAt(_eye, _center, _up);
            double fovy; double aspectRatio;
            double zNear; double zFar;

            m_pModelWidget->pOSGManager()->getOsgHandler()->m_pCamera->getProjectionMatrixAsPerspective(fovy,aspectRatio,zNear,zFar);
            //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

            osg::Matrix matrixTmp = osg::Matrix::identity();

            matrixTmp *= osg::Matrix::rotate(osg::DegreesToRadians(90.0), osg::Z_AXIS);
            osg::Vec3d _earth_position = earth_position * matrixTmp;
            osg::Vec3d _sun_position = sun_position * matrixTmp;


            osg::Matrix _cameraProjectionMatrix = m_pModelWidget->pOSGManager()->getOsgHandler()->m_pCamera->getProjectionMatrix();
            osg::Matrix _cameraViewMatrix = m_pModelWidget->pOSGManager()->getOsgHandler()->m_pCamera->getViewMatrix();

            DrawFunc::setMat4f(node,"projection", _cameraProjectionMatrix);
            DrawFunc::setMat4f(node,"view", _cameraViewMatrix);
            DrawFunc::setVec3f(node, "viewPos", _eye);
            DrawFunc::setVec3f(node,"lightPos", _sun_position);
            DrawFunc::setFloat(node,"farPlane", zFar);
            DrawFunc::setFloat(node,"bias", 0.001);
            DrawFunc::setInt(node,"shadowMap", 8);


            //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

            //                            const osg::Matrix lightProjection = osg::Matrixd::ortho(-earth_radius * 3.0f, earth_radius * 3.0f, -earth_radius * 3.0f, earth_radius * 3.0f, camera_near, camera_far);
            const osg::Matrix lightProjection = osg::Matrixd::ortho(-earth_radius * 3.0f, earth_radius * 3.0f, -earth_radius * 3.0f, earth_radius * 3.0f, zNear, zFar);
            const osg::Matrix lightView = osg::Matrixd::lookAt(_sun_position, _earth_position - _sun_position, osg::Vec3d(0.0, 1.0, 0.0));
            const osg::Matrix _lightSpaceMatrix = lightProjection * lightView;

            DrawFunc::setMat4f(node,"lightSpaceMatrix", _lightSpaceMatrix);
            //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////


            //            if (isRunTime)
            {
                earth_cloud_rotationAngle += 1.25 * 0.015;
            }

            auto Transform = node->getParent(0)->getParent(0)->asTransform();
            if(Transform)
            {
                auto matrixTransform = dynamic_cast<osg::MatrixTransform*>(Transform);
                if(Transform)
                {
                    osg::Matrix matrixold = matrixTransform->getMatrix();
                    //先平移到原点
                    osg::Vec3d oldtrans = matrixold.getTrans();
                    osg::Vec3d oldscale = matrixold.getScale();
                    osg::Matrix matrixTmp_m = osg::Matrix::identity();
                    matrixTmp_m *= osg::Matrix::rotate(osg::DegreesToRadians(-23.4f), osg::Z_AXIS);
                    matrixTmp_m *= osg::Matrix::rotate(osg::DegreesToRadians(earth_cloud_rotationAngle), osg::Y_AXIS);
                    matrixTmp_m *= osg::Matrix::scale(oldscale);
                    matrixTmp_m *= osg::Matrix::translate(oldtrans);


                    DrawFunc::setMat4f(node, "model", matrixTmp_m * matrixTmp);
                }
            }
            //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            DrawFunc::setFloat(node,"ambientFactor",  1.0);
            DrawFunc::setInt(node,"mainDiffuseTexture", 0);
            DrawFunc::setInt(node,"cloudsNormalMap", 1);
            //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        }
    }
    void updateAtmosSphere(osg::Node* node)
    {
        float camera_near = 0.001f;
        float camera_far = 20000.f;

        if(m_pModelWidget)
        {
            //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            osg::Vec3d _eye;
            osg::Vec3d _center;
            osg::Vec3d _up;

            m_pModelWidget->pOSGManager()->getOsgHandler()->m_pCamera->getViewMatrixAsLookAt(_eye, _center, _up);

            double fovy; double aspectRatio;
            double zNear; double zFar;

            m_pModelWidget->pOSGManager()->getOsgHandler()->m_pCamera->getProjectionMatrixAsPerspective(fovy,aspectRatio,zNear,zFar);
            //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

            osg::Matrix matrixTmp = osg::Matrix::identity();
            matrixTmp *= osg::Matrix::rotate(osg::DegreesToRadians(90.0), osg::Z_AXIS);


            osg::Vec3d _earth_position = earth_position * matrixTmp;
            osg::Vec3d _sun_position = sun_position * matrixTmp;


            osg::Matrix _cameraProjectionMatrix = m_pModelWidget->pOSGManager()->getOsgHandler()->m_pCamera->getProjectionMatrix();
            osg::Matrix _cameraViewMatrix = m_pModelWidget->pOSGManager()->getOsgHandler()->m_pCamera->getViewMatrix();

            DrawFunc::setMat4f(node,"projection", _cameraProjectionMatrix);
            DrawFunc::setMat4f(node,"view", _cameraViewMatrix);
            DrawFunc::setFloat(node,"farPlane", zFar);
            DrawFunc::setFloat(node,"bias", 0.001);
            DrawFunc::setInt(node,"shadowMap", 11);
            //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

            //                const osg::Matrix lightProjection = osg::Matrixd::ortho(-earth_radius * 3.0f, earth_radius * 3.0f, -earth_radius * 3.0f, earth_radius * 3.0f, camera_near, camera_far);
            const osg::Matrix lightProjection = osg::Matrixd::ortho(-earth_radius * 3.0f, earth_radius * 3.0f, -earth_radius * 3.0f, earth_radius * 3.0f, zNear, zFar);
            const osg::Matrix lightView = osg::Matrixd::lookAt(_sun_position, _earth_position - _sun_position, osg::Vec3d(0.0, 1.0, 0.0));
            const osg::Matrix _lightSpaceMatrix = lightProjection * lightView;

            DrawFunc::setMat4f(node,"lightSpaceMatrix", _lightSpaceMatrix);
            //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

            DrawFunc::setVec3f(node, "camPosition", (_eye - _earth_position));
            DrawFunc::setVec3f(node,"lightPos", (_sun_position - _earth_position));
            DrawFunc::setVec3f(node,"mieTint", osg::Vec3d(1.0,1.0,1.0));
            DrawFunc::setFloat(node,"SCALE_H_FACTOR", 6.0);
            DrawFunc::setFloat(node,"earthSizeCoefficient", 1.0*_earthSizeCoefficient);
            DrawFunc::setBool(node,"isUseToneMapping", false);
            DrawFunc::setBool(node,"isNearbyPlanetaryRing", false);

            //            if(glm::length(glm::vec3(_earth_position.x(), _earth_position.y(), _earth_position.z()) - glm::vec3(_eye.x(), _eye.y(), _eye.z())) <= earth_radius_base*1.1)
            //            {
            //                node->getOrCreateStateSet()->setMode(GL_FRONT_FACE, osg::StateAttribute::ON);
            //                node->getOrCreateStateSet()->setAttributeAndModes(new osg::FrontFace(osg::FrontFace::CLOCKWISE), osg::StateAttribute::ON);
            //            }
            //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

            DrawFunc::setVec3f(node,"C_R",  osg::Vec3d(0.3, 0.7, 1.0));
            DrawFunc::setFloat(node,"innerRadius", (earth_radius_base - 0.00007)*_earthSizeCoefficient);
            DrawFunc::setFloat(node,"outerRadius", (earth_radius_base + 0.1)*_earthSizeCoefficient);

            auto Transform = node->getParent(0)->getParent(0)->asTransform();
            if(Transform)
            {
                auto matrixTransform = dynamic_cast<osg::MatrixTransform*>(Transform);
                if(Transform)
                {
                    DrawFunc::setMat4f(node, "model", matrixTransform->getMatrix() * matrixTmp);
                }
            }

            //            node->getOrCreateStateSet()->setMode(GL_FRONT_FACE, osg::StateAttribute::ON);
            //            node->getOrCreateStateSet()->setAttributeAndModes(new osg::FrontFace(osg::FrontFace::COUNTER_CLOCKWISE), osg::StateAttribute::ON);
        }
    }
private:
    E_GEODE_TYPE m_eType;
    QtOSGWidget* m_pModelWidget;
};

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    this->resize(1400,1200);


    m_pModelWidget = new QtOSGWidget(QtOSGWidget::E_OSG_SHOW_TYPE_MODEL, this);
    this->setCentralWidget(m_pModelWidget);

#if 1
    std::function<void (osg::ref_ptr<osg::Node>, int, const std::string &) > setTex=[](osg::ref_ptr<osg::Node> pNode, int index, const std::string &path)
    {
        osg::ref_ptr<osg::Image> rpImage = osgDB::readImageFile(path);
        if (!rpImage) {
            std::cerr << "can not load DDS file" << std::endl;
                return -1;
        }
        std::cout<<" load Texture image "<<path<<std::endl;

        osg::ref_ptr<osg::Texture2D> rpTexture = new osg::Texture2D();

        rpTexture->setImage(rpImage);

        rpTexture->setWrap(osg::Texture::WRAP_S, osg::Texture::REPEAT);//设置S方向的环绕模式
        rpTexture->setWrap(osg::Texture::WRAP_T, osg::Texture::REPEAT);//设置R方向的环绕模式
        rpTexture->setFilter(osg::Texture::MIN_FILTER, osg::Texture::LINEAR_MIPMAP_LINEAR);//设置R方向的环绕模式
        rpTexture->setFilter(osg::Texture::MAG_FILTER, osg::Texture::LINEAR_MIPMAP_LINEAR);//设置R方向的环绕模式

        osg::ref_ptr<osg::StateSet> pState = pNode->getOrCreateStateSet();
        pState->setTextureAttributeAndModes(index, rpTexture, osg::StateAttribute::ON);

        //关闭光照确保纹理可见
        pState->setMode(GL_LIGHTING, osg::StateAttribute::OFF);
    };

#if 1

    std::unique_ptr<ShadowMapFBO> _shadowMapFBO;
    _shadowMapFBO = std::make_unique<ShadowMapFBO>(3000, 3000); // Planets one by one use 6000x6000


    QString path = QCoreApplication::applicationDirPath();

    auto createGeode=[&](E_GEODE_TYPE eType,const std::string & meshpath,
                           const std::vector<std::string> & texturepaths,
                                 const osg::Vec3d & position,
                                 float _scaleFactor = 1.0,
                                 const std::string& vspath = "",
                                 const std::string& gspath = "",
                                 const std::string& fspath = "")->osg::ref_ptr<osg::MatrixTransform>
    {
        osg::Vec3d fscalef(_scaleFactor, _scaleFactor, _scaleFactor);
        osg::ref_ptr<osg::MatrixTransform> nodeTransform = new osg::MatrixTransform;
        osg::Matrix matrixTmp = osg::Matrix::identity();
        matrixTmp *= osg::Matrix::scale(fscalef);
        matrixTmp *= osg::Matrix::translate(position);
        nodeTransform->setMatrix(matrixTmp);

        MeshHolder sphereModel(meshpath);

        auto meshs = sphereModel.getMeshes();
        auto meshs_itor = meshs.begin();
        while(meshs_itor != meshs.end())
        {
            auto &_Mesh = *meshs_itor;

            const std::vector<Vertex> &_vertices = _Mesh._vertices;
            const std::vector<size_t> &_indices = _Mesh._indices;

            int vsize = _vertices.size();
            tagGeodeParams _tagGeodeParams;
            _tagGeodeParams.vertexes.resize(vsize);
            _tagGeodeParams.normals.resize(vsize);
            _tagGeodeParams.texcoord.resize(vsize);
            _tagGeodeParams.tangent.resize(vsize);
            _tagGeodeParams.bitangent.resize(vsize);
            _tagGeodeParams.colors.resize(vsize);

            for(int m = 0; m < vsize; m++)
            {

                _tagGeodeParams.vertexes[m] = osg::Vec3d(_vertices.at(m).position.x,
                                                         _vertices.at(m).position.y,
                                                         _vertices.at(m).position.z);
                _tagGeodeParams.normals[m] = osg::Vec3d(_vertices.at(m).normal.x,
                                                        _vertices.at(m).normal.y,
                                                        _vertices.at(m).normal.z);
                _tagGeodeParams.texcoord[m] = osg::Vec2d(_vertices.at(m).textureCoords.x,
                                                         _vertices.at(m).textureCoords.y);
                _tagGeodeParams.tangent[m] = osg::Vec3d(_vertices.at(m).tangent.x,
                                                        _vertices.at(m).tangent.y,
                                                        _vertices.at(m).tangent.z);
                _tagGeodeParams.bitangent[m] = osg::Vec3d(_vertices.at(m).bitangent.x,
                                                          _vertices.at(m).bitangent.y,
                                                          _vertices.at(m).bitangent.z);
                _tagGeodeParams.colors[m] = osg::Vec4(1.0, 1.0, 1.0, 0.5);
            }

            tagGeodeParams::tagDrawIndicesParams _tagDrawIndicesParams;
            _tagDrawIndicesParams.mode = osg::PrimitiveSet::TRIANGLES;
            _tagDrawIndicesParams.indices.resize(_indices.size());
            for(int m = 0; m < _indices.size(); m++)
            {
                _tagDrawIndicesParams.indices[m] = _indices.at(m);
            }
            _tagGeodeParams.drawindices.push_back(std::move(_tagDrawIndicesParams));
            _tagGeodeParams.mode = osg::PrimitiveSet::TRIANGLES;

            osg::ref_ptr<osg::Geometry> pGeom = DrawFunc::createGeometry(_tagGeodeParams);



            osg::StateSet* stateset = pGeom->getOrCreateStateSet();
            switch (eType) {
            case E_GEODE_TYPE_PLANET:
            {
                if(!_tagGeodeParams.tangent.empty())
                {
                    osg::ref_ptr<osg::Vec3dArray> pTangents = new osg::Vec3dArray;
                    pTangents->insert(pTangents->end(), _tagGeodeParams.tangent.begin(), _tagGeodeParams.tangent.end());
                    pGeom->setVertexAttribArray(9, pTangents,osg::Array::BIND_PER_VERTEX);
                }

                if(!_tagGeodeParams.bitangent.empty())
                {
                    osg::ref_ptr<osg::Vec3dArray> pBitangents = new osg::Vec3dArray;
                    pBitangents->insert(pBitangents->end(), _tagGeodeParams.bitangent.begin(), _tagGeodeParams.bitangent.end());
                    pGeom->setVertexAttribArray(10, pBitangents,osg::Array::BIND_PER_VERTEX);
                }

                tagGeodeParams _tagGeodeParams_tmp;
                _tagGeodeParams_tmp.vspath = vspath;
                _tagGeodeParams_tmp.gspath = gspath;
                _tagGeodeParams_tmp.fspath = fspath;
                DrawFunc::createGeometryShaderProgram(pGeom, _tagGeodeParams_tmp);

                {
                    osg::ref_ptr<osg::Texture2D> shadowMap = _shadowMapFBO->GetShadowMap();
                    stateset->setTextureAttributeAndModes(6, shadowMap.get(), osg::StateAttribute::ON);
                }

            }break;
            case E_GEODE_TYPE_CLOUDS:
            {
                if(!_tagGeodeParams.tangent.empty())
                {
                    osg::ref_ptr<osg::Vec3dArray> pTangents = new osg::Vec3dArray;
                    pTangents->insert(pTangents->end(), _tagGeodeParams.tangent.begin(), _tagGeodeParams.tangent.end());
                    pGeom->setVertexAttribArray(9, pTangents,osg::Array::BIND_PER_VERTEX);
                }

                if(!_tagGeodeParams.bitangent.empty())
                {
                    osg::ref_ptr<osg::Vec3dArray> pBitangents = new osg::Vec3dArray;
                    pBitangents->insert(pBitangents->end(), _tagGeodeParams.bitangent.begin(), _tagGeodeParams.bitangent.end());
                    pGeom->setVertexAttribArray(10, pBitangents,osg::Array::BIND_PER_VERTEX);
                }

                tagGeodeParams _tagGeodeParams_tmp;
                _tagGeodeParams_tmp.vspath = vspath;
                _tagGeodeParams_tmp.gspath = gspath;
                _tagGeodeParams_tmp.fspath = fspath;
                DrawFunc::createGeometryShaderProgram(pGeom, _tagGeodeParams_tmp);

                {
                    osg::ref_ptr<osg::Texture2D> shadowMap = _shadowMapFBO->GetShadowMap();
                    stateset->setTextureAttributeAndModes(8, shadowMap.get(), osg::StateAttribute::ON);
                    stateset->setMode(GL_BLEND, osg::StateAttribute::ON);
                    stateset->setAttributeAndModes(new osg::BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_COLOR), osg::StateAttribute::ON);
                    stateset->setMode(GL_CULL_FACE, osg::StateAttribute::OFF);

                }
            }break;
            case E_GEODE_TYPE_ATMOSPHERE:
            {
                tagGeodeParams _tagGeodeParams_tmp;
                _tagGeodeParams_tmp.vspath = vspath;
                _tagGeodeParams_tmp.gspath = gspath;
                _tagGeodeParams_tmp.fspath = fspath;
                DrawFunc::createGeometryShaderProgram(pGeom, _tagGeodeParams_tmp);

                {
                    osg::ref_ptr<osg::Texture2D> shadowMap = _shadowMapFBO->GetShadowMap();
                    stateset->setTextureAttributeAndModes(11, shadowMap.get(), osg::StateAttribute::ON);
                    osg::ref_ptr<osg::Depth> depth = new osg::Depth;
                    depth->setWriteMask(false);
                    depth->setFunction(osg::Depth::LESS); // 启用深度测试
                    stateset->setAttributeAndModes(depth, osg::StateAttribute::ON);
                    stateset->setMode(GL_BLEND, osg::StateAttribute::ON);
                    stateset->setAttributeAndModes(new osg::BlendFunc(GL_ONE, GL_ONE), osg::StateAttribute::ON);
                }
            }break;
            default:
                break;
            }

            pGeom->setUpdateCallback(new PlanetNodeCallback(eType,m_pModelWidget));
            osg::ref_ptr<osg::Geode> pGeode = new osg::Geode;
//            pGeode->addChild(pGeom);
            pGeode->addDrawable(pGeom);
            if(!texturepaths.empty())
            {
                for(int j = 0; j < texturepaths.size(); j++)
                {
                    const std::string & texturepath = texturepaths.at(j);
                    if(!texturepath.empty())
                    {
                        setTex(pGeode, j, texturepath);
                    }
                }
            }
            nodeTransform->addChild(pGeode);
            ///////////////////////////////
            meshs_itor++;
        }
        return nodeTransform;
    };

    std::string vspath = path.toStdString() + "/res/models/sphere.obj";
    vspath = path.toStdString() + "/res/models/saturn_ring.obj";


    {
        auto satellitesNode = osgDB::readNodeFile(vspath);
        if (satellitesNode)
        {

        osg::ComputeBoundsVisitor cbv;
        satellitesNode->accept(cbv);
        osg::BoundingBox bb = cbv.getBoundingBox();

        osg::BoundingSphere bs = satellitesNode->getBound();
        double radius_ = satellitesNode->getBound().radius();
//        double radius = (radius_ / 100.0f) * PRASE_M_TO_COORDINATES;

        // 计算模型的尺寸
        osg::Vec3d size = bb._max - bb._min;
        double x_m = size.x() / 100.0f;
        double y_m = size.y() / 100.0f;
        double z_m = size.z() / 100.0f;
        std::cout<<" saturn_ring ---------------"<< size.x()<<","<< size.y()<<","<< size.z()<<std::endl;

        }
    }
    vspath = path.toStdString() + "/res/models/uranus_ring.obj";


    {
        auto satellitesNode = osgDB::readNodeFile(vspath);
        if (satellitesNode)
        {

        osg::ComputeBoundsVisitor cbv;
        satellitesNode->accept(cbv);
        osg::BoundingBox bb = cbv.getBoundingBox();

        osg::BoundingSphere bs = satellitesNode->getBound();
        double radius_ = satellitesNode->getBound().radius();
        //        double radius = (radius_ / 100.0f) * PRASE_M_TO_COORDINATES;

        // 计算模型的尺寸
        osg::Vec3d size = bb._max - bb._min;
        double x_m = size.x() / 100.0f;
        double y_m = size.y() / 100.0f;
        double z_m = size.z() / 100.0f;
        std::cout<<" uranus_ring ---------------"<< size.x()<<","<< size.y()<<","<< size.z()<<std::endl;

        }
    }
    vspath = path.toStdString() + "/res/models/sphere.obj";
    std::vector<std::string> earth_texturePaths;
    earth_texturePaths.push_back(path.toStdString()+"/res/osgearth/Planettextures/Earth_Day_Diffuse.dds");
    earth_texturePaths.push_back(path.toStdString()+"/res/osgearth/Planettextures/Earth_Clouds_Diffuse.dds");
    earth_texturePaths.push_back(path.toStdString()+"/res/osgearth/Planettextures/Earth_Night_Diffuse.dds");
    earth_texturePaths.push_back(path.toStdString()+"/res/osgearth/Planettextures/Earth_Normal.dds");
    earth_texturePaths.push_back(path.toStdString()+"/res/osgearth/Planettextures/Earth_Specular.dds");

    std::vector<std::string> earth_clods_texturePaths;
    earth_clods_texturePaths.push_back(path.toStdString()+"/res/osgearth/Planettextures/Earth_Clouds_Diffuse.dds");
    earth_clods_texturePaths.push_back(path.toStdString()+"/res/osgearth/Planettextures/Earth_Clouds_Normal.dds");

    osg::ref_ptr<osg::Group> pGroup = new osg::Group;

    pGroup->addChild(createGeode(E_GEODE_TYPE_PLANET,vspath, earth_texturePaths, earth_position,1.0*_earthSizeCoefficient, path.toStdString() +"/shaders/SolarSystem_shaders/planetLighting.vs","",path.toStdString() +"/shaders/SolarSystem_shaders/planetLighting.fs"));
    pGroup->addChild(createGeode(E_GEODE_TYPE_CLOUDS,vspath, earth_clods_texturePaths, earth_position, 1.0055*_earthSizeCoefficient, path.toStdString() +"/shaders/SolarSystem_shaders/planetLighting.vs","",path.toStdString() +"/shaders/SolarSystem_shaders/cloudsLighting.fs"));
    pGroup->addChild(createGeode(E_GEODE_TYPE_ATMOSPHERE,vspath, std::vector<std::string>(), earth_position, 1.1*_earthSizeCoefficient, path.toStdString() +"/shaders/SolarSystem_shaders/atmosphere.vs","",path.toStdString() +"/shaders/SolarSystem_shaders/atmosphere.fs"));

    pGroup->setUpdateCallback(new PlanetNodeCallback(E_GEODE_TYPE_ALL, m_pModelWidget));

#else

    osg::ref_ptr<osg::Geometry> pGeom = DrawFunc::createSphereGeometry(osg::Vec3d(0,0,0));
    osg::ref_ptr<osg::Geode> pGeode = new osg::Geode;
    pGeode->addChild(pGeom);

    ///////////////////////////////
    std::string texturePath = path.toStdString() + "/res/osgearth/Star/Earth_Clouds.jpg";
    setTex(pGeode, texturePath);

    pGroup->addChild(pGeode);
#endif
//    m_pModelWidget->pOSGManager()->getModelSenceData()->HideGroundScene(false);
    m_pModelWidget->pOSGManager()->getOsgHandler()->m_pCamera->setClearColor(osg::Vec4(0.0, 0.0, 0.0, 0.5f));
    m_pModelWidget->pOSGManager()->getModelSenceData()->addNode(pGroup);
#endif

}

MainWindow::~MainWindow()
{
    delete ui;
}

