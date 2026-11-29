#include "MapModelNode.h"
#include "graphicelements/TrackingPath.h"
#include <osg/CullFace>
#include <osgEarthSymbology/BBoxSymbol>
#include <osgEarthAnnotation/AnnotationUtils>
#include <osgEarthAnnotation/BboxDrawable>
#include <osgEarth/Utils>
#include <osgEarth/Version>
#include <osgEarth/TerrainEngineNode>
#include <osgEarthUtil/Shaders>
#include <osgDB/WriteFile>

#include <osgParticle/ExplosionEffect>
#include <osgParticle/ExplosionDebrisEffect>
#include <osgParticle/SmokeEffect>
#include <osgParticle/FireEffect>
#include <osgParticle/Particle>
#include <osgParticle/LinearInterpolator>

#include <osgParticle/ParticleSystemUpdater>
#include <osgParticle/ModularProgram>
#include <osgUtil/SmoothingVisitor>

#include <osg/Geode>

#include <QTextCodec>
#include <QString>
#include <QDebug>


#include <osgFX/SpecularHighlights>
#include <osg/LightModel>

#include <osg/Depth>
#include <QCoreApplication>
#include "CommFunc.h"

#define USING_TRACKING_STYLE_1



//创建火球(燃烧)
void createFireBall(osg::MatrixTransform* smokeNode)
{
    // 创建粒子对象，设置其属性并交由粒子系统使用。
    osgParticle::Particle particleTempalte;
    particleTempalte.setShape(osgParticle::Particle::QUAD);
    particleTempalte.setLifeTime(1.5); // 单位：秒
    particleTempalte.setSizeRange(osgParticle::rangef(30.0f, 10.0f)); // 单位：米
    particleTempalte.setAlphaRange(osgParticle::rangef(1, 0));
    particleTempalte.setColorRange(osgParticle::rangev4(osg::Vec4(1.0f, 0.2f, 0.0f, 1.0f),//0.1f,0.3f,0.4f,1.0f
                                                        osg::Vec4(0.1f, 0.1f, 0.1f, 0)//0.95f,0.75f,0,1(1,1,1,1)
                                                        ));
    particleTempalte.setPosition(osg::Vec3(0.0f, 0.0f, 0.0f));
    particleTempalte.setVelocity(osg::Vec3(0.0f, 0.0f, 0.0f));
    particleTempalte.setMass(0.1f); //单位：千克
    particleTempalte.setRadius(0.2f);
    particleTempalte.setSizeInterpolator(new osgParticle::LinearInterpolator);
    particleTempalte.setAlphaInterpolator(new osgParticle::LinearInterpolator);
    particleTempalte.setColorInterpolator(new osgParticle::LinearInterpolator);
    // 创建并初始化粒子系统。
    osgParticle::ParticleSystem* particleSystem = new osgParticle::ParticleSystem;
    particleSystem->setDataVariance(osg::Node::STATIC);

    QString smokepath = QCoreApplication::applicationDirPath() + QString::fromStdString("/res/osgearth/OpenSceneGraph-Data/Images/smoke.rgb");
    // 设置材质，是否放射粒子，以及是否使用光照。
    particleSystem->setDefaultAttributes(smokepath.toStdString(), true, false);
    osg::Geode* geode = new osg::Geode;
    geode->addDrawable(particleSystem);
    smokeNode->addChild(geode);
    //设置为粒子系统的缺省粒子对象。
    particleSystem->setDefaultParticleTemplate(particleTempalte);
    //获取放射极中缺省计数器的句柄，调整每帧增加的新粒子数目
    osgParticle::RandomRateCounter* particleGenerateRate = new osgParticle::RandomRateCounter();
    particleGenerateRate->setRateRange(330, 350);
    // 每秒新生成的粒子范围
    particleGenerateRate->setDataVariance(osg::Node::DYNAMIC);
    // 自定义一个放置器，这里创建并初始化一个点放置器
    osgParticle::PointPlacer* particlePlacer = new osgParticle::PointPlacer;
    particlePlacer->setCenter(osg::Vec3(0.0f, 0.0f, 0.0f));
    particlePlacer->setDataVariance(osg::Node::DYNAMIC);
    // 自定义一个弧度发射器
    osgParticle::RadialShooter* particleShooter = new osgParticle::RadialShooter;
    // 设置发射器的属性
    particleShooter->setDataVariance(osg::Node::DYNAMIC);
    particleShooter->setThetaRange(-0.1f, 0.1f);
    // 弧度值，与Z 轴夹角
    particleShooter->setPhiRange(-0.1f, 0.1f);
    particleShooter->setInitialSpeedRange(5, 7.5f);//单位：米/秒
        //创建标准放射极对象
    osgParticle::ModularEmitter* emitter = new osgParticle::ModularEmitter;
    emitter->setDataVariance(osg::Node::DYNAMIC);
    emitter->setCullingActive(false);
    // 将放射极对象与粒子系统关联。
    emitter->setParticleSystem(particleSystem);
    // 设置计数器
    emitter->setCounter(particleGenerateRate);
    // 设置放置器
    emitter->setPlacer(particlePlacer);
    // 设置发射器
    emitter->setShooter(particleShooter);
    // 把放射极添加为变换节点
    smokeNode->addChild(emitter);
    // 添加更新器，以实现每帧的粒子管理。
    osgParticle::ParticleSystemUpdater* particleSystemUpdater = new osgParticle::ParticleSystemUpdater;
    // 将更新器与粒子系统对象关联。
    particleSystemUpdater->addParticleSystem(particleSystem);
    // 将更新器节点添加到场景中。
    smokeNode->addChild(particleSystemUpdater);
    // 创建标准编程器对象并与粒子系统相关联。
    osgParticle::ModularProgram* particleMoveProgram = new osgParticle::ModularProgram;
    particleMoveProgram->setParticleSystem(particleSystem);
    // 最后，将编程器添加到场景中。
    smokeNode->addChild(particleMoveProgram);
}


//创建浓烟
void createDarkSmoke(osg::MatrixTransform* smokeNode)
{
    // 创建粒子对象，设置其属性并交由粒子系统使用。
    osgParticle::Particle particleTempalte;
    particleTempalte.setShape(osgParticle::Particle::QUAD);
    particleTempalte.setLifeTime(10); // 单位：秒
    particleTempalte.setSizeRange(osgParticle::rangef(10.0f, 120.0f)); // 单位：米
    particleTempalte.setAlphaRange(osgParticle::rangef(1, 0));
    particleTempalte.setColorRange(osgParticle::rangev4(
        osg::Vec4(0.0f, 0.0f, 0.0f, 0.5f),//(0.1f,0.1f,0.1f,0.5f)
        osg::Vec4(0.5f, 0.5f, 0.5f, 1.5f)//0.95f,0.75f,0,1
        ));
    particleTempalte.setPosition(osg::Vec3(0.0f, 0.0f, 0.0f));
    particleTempalte.setVelocity(osg::Vec3(0.0f, 0.0f, 0.0f));
    particleTempalte.setMass(0.1f); //单位：千克
    particleTempalte.setRadius(0.2f);
    particleTempalte.setSizeInterpolator(new osgParticle::LinearInterpolator);
    particleTempalte.setAlphaInterpolator(new osgParticle::LinearInterpolator);
    particleTempalte.setColorInterpolator(new osgParticle::LinearInterpolator);
    // 创建并初始化粒子系统。
    osgParticle::ParticleSystem* particleSystem = new osgParticle::ParticleSystem;
    particleSystem->setDataVariance(osg::Node::STATIC);
    // 设置材质，是否放射粒子，以及是否使用光照。
    QString smokepath = QCoreApplication::applicationDirPath() + QString::fromStdString("/res/osgearth/OpenSceneGraph-Data/Images/smoke.rgb");
    particleSystem->setDefaultAttributes(smokepath.toStdString(), false, false);
    osg::Geode* geode = new osg::Geode;
    geode->addDrawable(particleSystem);
    smokeNode->addChild(geode);
    //设置为粒子系统的缺省粒子对象。
    particleSystem->setDefaultParticleTemplate(particleTempalte);
    //获取放射极中缺省计数器的句柄，调整每帧增加的新粒
    //子数目
    osgParticle::RandomRateCounter* particleGenerateRate = new osgParticle::RandomRateCounter();
    particleGenerateRate->setRateRange(330, 350);
    // 每秒新生成的粒子范围
    particleGenerateRate->setDataVariance(osg::Node::DYNAMIC);
    // 自定义一个放置器，这里我们创建并初始化一个点放置器
    osgParticle::PointPlacer* particlePlacer = new osgParticle::PointPlacer;
    particlePlacer->setCenter(osg::Vec3(0.0f, 0.0f, 0.05f));
    particlePlacer->setDataVariance(osg::Node::DYNAMIC);
    // 自定义一个弧度发射器
    osgParticle::RadialShooter* particleShooter = new osgParticle::RadialShooter;
    // 设置发射器的属性
    particleShooter->setDataVariance(osg::Node::DYNAMIC);
    particleShooter->setThetaRange(-0.1f, 0.1f);
    // 弧度值，与Z 轴夹角0.392699f
    particleShooter->setPhiRange(-0.1f, 0.1f);
    particleShooter->setInitialSpeedRange(10, 15);
    //单位：米/秒
    //创建标准放射极对象
    osgParticle::ModularEmitter* emitter = new osgParticle::
        ModularEmitter;
    emitter->setDataVariance(osg::Node::DYNAMIC);
    emitter->setCullingActive(false);
    // 将放射极对象与粒子系统关联。
    emitter->setParticleSystem(particleSystem);
    // 设置计数器
    emitter->setCounter(particleGenerateRate);
    // 设置放置器
    emitter->setPlacer(particlePlacer);
    // 设置发射器
    emitter->setShooter(particleShooter);
    // 把放射极添加为变换节点
    smokeNode->addChild(emitter);
    // 添加更新器，以实现每帧的粒子管理。
    osgParticle::ParticleSystemUpdater* particleSystemUpdater = new osgParticle::ParticleSystemUpdater;
    // 将更新器与粒子系统对象关联。
    particleSystemUpdater->addParticleSystem(particleSystem);
    // 将更新器节点添加到场景中。
    smokeNode->addChild(particleSystemUpdater);
    osgParticle::ModularProgram* particleMoveProgram = new osgParticle::ModularProgram;
    particleMoveProgram->setParticleSystem(particleSystem);
    // 最后，将编程器添加到场景中。
    smokeNode->addChild(particleMoveProgram);
}


// 调整为特定金属类型（例如：金、银、铜、铁等）
void setSpecificMetalMaterial(osgEarth::Annotation::ModelNode* modelNode, const osg::Vec4& ambient, const osg::Vec4& diffuse, const osg::Vec4& specular)
{
    osg::ref_ptr<osg::Material> metalMaterial = new osg::Material();

    // 基础设置
    metalMaterial->setAmbient(osg::Material::FRONT_AND_BACK, ambient);
    metalMaterial->setDiffuse(osg::Material::FRONT_AND_BACK, diffuse);
    metalMaterial->setSpecular(osg::Material::FRONT_AND_BACK, specular);

//    metalMaterial->setAmbient(osg::Material::FRONT_AND_BACK, osg::Vec4(ambient.x()*0.2f, ambient.y()*0.2f, ambient.z()*0.2f, 1.0f));
//    metalMaterial->setDiffuse(osg::Material::FRONT_AND_BACK, osg::Vec4(ambient.x()*0.5f, ambient.y()*0.5f, ambient.z()*0.5f, 1.0f));
    metalMaterial->setShininess(osg::Material::FRONT_AND_BACK, 128.0f);

    // 5. 为了增强金属感，可以添加少量自发光
    metalMaterial->setEmission(osg::Material::FRONT_AND_BACK, osg::Vec4(0.1f, 0.1f, 0.1f, 1.0f));
    // 应用材质
    modelNode->getOrCreateStateSet()->setAttributeAndModes(metalMaterial.get(), osg::StateAttribute::ON | osg::StateAttribute::OVERRIDE);

    // 确保光照设置
    modelNode->getOrCreateStateSet()->setMode(GL_LIGHTING, osg::StateAttribute::ON | osg::StateAttribute::OVERRIDE);
    modelNode->getOrCreateStateSet()->setMode(GL_LIGHT0, osg::StateAttribute::ON);


    // 增强光照模型，对金属效果很重要
    osg::ref_ptr<osg::LightModel> lightModel = new osg::LightModel();
    //        // 增加环境光强度
    lightModel->setAmbientIntensity(osg::Vec4(0.8f, 0.8f, 0.8f, 1.0f));
    lightModel->setLocalViewer(true);  // 真实的视点位置计算
    lightModel->setTwoSided(true);     // 双面光照

    modelNode->getOrCreateStateSet()->setAttributeAndModes(lightModel.get(), osg::StateAttribute::ON);

    // 添加法线修正，确保缩放后法线仍正确
    modelNode->getOrCreateStateSet()->setMode(GL_NORMALIZE, osg::StateAttribute::ON);
    modelNode->getOrCreateStateSet()->setMode(GL_RESCALE_NORMAL, osg::StateAttribute::ON);
}
void MapModelNode::createFireBallAndDarkSmoke(osg::MatrixTransform* fireballAndSmoke)
{
#if 0
    osg::Vec3 position(0, 0, 0);
    osg::ref_ptr<osg::Group> explode = new osg::Group();
    //风向
    osg::Vec3 wind(1.0f, 0.0f, 0.0f);
    //爆炸模拟，10.0f为缩放比，默认为1.0f,不缩放
    //    osg::ref_ptr<osgParticle::ExplosionEffect> explosion = new osgParticle::ExplosionEffect(position, 10.0f);
    //    osg::ref_ptr<osgParticle::ExplosionDebrisEffect> explosionDebri = new osgParticle::ExplosionDebrisEffect(position, 10.0f);
//    //烟模拟
//    osg::ref_ptr<osgParticle::SmokeEffect> smoke = new osgParticle::SmokeEffect(position, 10.0f);
    //火焰模拟
    osg::ref_ptr<osgParticle::FireEffect> fire = new osgParticle::FireEffect(position, 50.0f);
    //    fire->setUseLocalParticleSystem(false);		// 不使用世界坐标系统
    //设置风向
    //    explosion->setWind(wind);
    //    explosionDebri->setWind(wind);
    //    smoke->setWind(wind);
    fire->setWind(wind);

    //    explosion->getEmitter()->setEndless(true);		// 发射器周期
    //    explosion->getEmitter()->setLifeTime(1);			// 设置效果生命周期为无限
    //    explosionDebri->getEmitter()->setEndless(true);		// 发射器周期
    //    explosionDebri->getEmitter()->setLifeTime(1);			// 设置效果生命周期为无限
//    smoke->getEmitter()->setEndless(true);		// 发射器周期
//    smoke->getEmitter()->setLifeTime(1);			// 设置效果生命周期为无限

    fire->getEmitter()->setEndless(true);		// 发射器周期
    fire->getEmitter()->setLifeTime(1);			// 设置效果生命周期为无限

    //添加子节点
    //    explode->addChild(explosion.get());
    //    explode->addChild(explosionDebri.get());
//    explode->addChild(smoke.get());
    explode->addChild(fire.get());
    _mapNode->addChild(explode);

    fireballAndSmoke->addChild(explode);
#else

    createFireBall(fireballAndSmoke);
    createDarkSmoke(fireballAndSmoke);
#endif


    contrail_modelTransform_root->addChild(fireballAndSmoke);
}

MapModelNode::MapModelNode(const uint64_t &agentid,
                           const QString &name,
                           osgEarth::MapNode* mapNode,
                           const int &itype,
                           const QString& modelPath,
                           const osg::Vec3d &lla,
                           const float &modelsize,
                           const osg::Vec4d &lineColor,
                           const float &lineWidth)
    : node_id(agentid)
    , m_name(name)
    , m_itype(itype)
    , m_modelpath(modelPath)
    , m_planeModel(nullptr)
    , m_labelNode(nullptr)
    , m_cardLabelPos(0)
    , m_realPath(nullptr)
{
    m_mapNode = mapNode;

    if(m_itype == 0 && !modelPath.isEmpty())
    {

//        osg::ref_ptr<osg::Light> light = new osg::Light();
//        light->setLightNum(0); // 设置光源编号
//        osg::Vec4 lightpos(0, 0, 0, 0.0f); // x, y, z为光照方向，W为0表示平行光
//        light->setPosition(lightpos);
//        light->setAmbient(osg::Vec4(1.0f, 1.0f, 1.0f, 1.0f)); // 设置环境光颜色
//        light->setDiffuse(osg::Vec4(1.0f, 1.0f, 1.0f, 1.0f)); // 设置散射光颜色

//        osg::ref_ptr<osg::LightSource> lightSource = new osg::LightSource();
//        lightSource->setLight(light);

//        addChild(lightSource);
        //oe模式飞机模型
        osgEarth::Symbology::Style style;
        style.getOrCreate<osgEarth::Symbology::ModelSymbol>()->url()->setLiteral(modelPath.toStdString());
        style.getOrCreate<osgEarth::Symbology::ModelSymbol>()->autoScale() = false;
        style.getOrCreate<osgEarth::Symbology::ModelSymbol>()->minAutoScale() = 0.01;
        style.getOrCreate<osgEarth::Symbology::ModelSymbol>()->maxAutoScale() = 10;
        style.getOrCreate<osgEarth::Symbology::ModelSymbol>()->scale() = modelsize;
        //style.getOrCreate<osgEarth::Symbology::ModelSymbol>()->roll() = 90;
        style.getOrCreate<osgEarth::Symbology::ModelSymbol>()->pitch() = 0;
        m_planeModel = new osgEarth::Annotation::ModelNode(m_mapNode, style);

        m_planeModel->getOrCreateStateSet()->setMode(GL_RESCALE_NORMAL, osg::StateAttribute::ON);
        m_planeModel->getOrCreateStateSet()->setMode(GL_LIGHTING, osg::StateAttribute::ON | osg::StateAttribute::OVERRIDE);
        m_planeModel->getOrCreateStateSet()->setMode(GL_LIGHT0, osg::StateAttribute::ON); // 启用指定光源
//        m_planeModel->getOrCreateStateSet()->setMode(GL_LIGHT1, osg::StateAttribute::ON); // 启用指定光源

        setSpecificMetalMaterial(m_planeModel, osg::Vec4(0.1, 0.1, 0.1, 1.0),osg::Vec4(0.4, 0.4, 0.4, 1.0), osg::Vec4(0.8, 0.8, 0.8, 1.0));


        #if 0
                osg::ref_ptr<osgFX::SpecularHighlights> highlightEffect = new osgFX::SpecularHighlights;
                highlightEffect->setSpecularColor(osg::Vec4(0.9, 0.9, 0.9, 1.0)); // 金属高光颜色

                highlightEffect->addChild(m_planeModel);
        #endif

        #if 0
            {
                auto creteOneLight=[](int num,osg::Vec4 position,osg::Vec4 ambient,osg::Vec4 diffuse,osg::Vec4 specular)->osg::ref_ptr<osg::LightSource>
                {
                    osg::ref_ptr<osg::LightSource> pLightSource = new osg::LightSource;
                    pLightSource->setName("light source" + std::to_string(num));
                    osg::ref_ptr<osg::Light> pLight = new osg::Light();
                    pLight->setLightNum(num);
                    //            pLight->setDirection(lightInfo.m_direction);
                    pLight->setPosition(position);
                    pLight->setAmbient(ambient);
                    pLight->setDiffuse(diffuse);
                    pLight->setSpecular(specular);

                    //  pLight->setSpotCutoff(20.0f);
                    //  pLight->setSpotExponent(10.0f);
                    //  pLight->setConstantAttenuation(lightInfo.m_constantAttenuation);
                    //  pLight->setLinearAttenuation(lightInfo.m_linearAttenuation);
                    //  pLight->setQuadraticAttenuation(lightInfo.m_quadraticAttenuation);
                    pLightSource->setLight(pLight.get());
                    return pLightSource;
                };

                auto addLight=[&](osg::Vec4 ambient, osg::Vec4 diffuse,osg::Vec4 specular, bool bOn)
                {
                    osg::ref_ptr<osg::StateSet> pStateSet = m_planeModel->getOrCreateStateSet();
                    pStateSet->setMode(GL_RESCALE_NORMAL, osg::StateAttribute::ON);
                    pStateSet->setMode(GL_NORMALIZE, osg::StateAttribute::ON);

                    pStateSet->setMode(GL_LIGHTING, osg::StateAttribute::ON);
                    pStateSet->setMode(GL_LIGHT0, bOn ? osg::StateAttribute::ON : osg::StateAttribute::OFF);
                    pStateSet->setMode(GL_LIGHT1, bOn ? osg::StateAttribute::ON : osg::StateAttribute::OFF);
                    pStateSet->setMode(GL_LIGHT2, bOn ? osg::StateAttribute::ON : osg::StateAttribute::OFF);
                    pStateSet->setMode(GL_LIGHT3, bOn ? osg::StateAttribute::ON : osg::StateAttribute::OFF);
                    pStateSet->setMode(GL_LIGHT4, bOn ? osg::StateAttribute::ON : osg::StateAttribute::OFF);
                    pStateSet->setMode(GL_LIGHT5, bOn ? osg::StateAttribute::ON : osg::StateAttribute::OFF);

                    osg::BoundingSphere bs;
                    m_planeModel->computeBound();
                    bs = m_planeModel->getBound();
                    float lightRadius = bs.radius();

                    osg::Vec4 posCenter = osg::Vec4(bs.center().x(), bs.center().y(), bs.center().z(), 0);
                    osg::Vec4 posMinus_Y = osg::Vec4(posCenter.x(), posCenter.y() - lightRadius, posCenter.z(), 0.0);
                    osg::Vec4 posPlus_Y = osg::Vec4(posCenter.x(), posCenter.y() + lightRadius, posCenter.z(), 0.0);
                    osg::Vec4 posMinus_Z = osg::Vec4(posCenter.x(), posCenter.y(), posCenter.z() - lightRadius, 0.0);
                    osg::Vec4 posPlus_Z = osg::Vec4(posCenter.x(), posCenter.y(), posCenter.z() + lightRadius, 0.0);
                    osg::Vec4 posMinus_X = osg::Vec4(posCenter.x() - lightRadius, posCenter.y(), posCenter.z(), 0.0);
                    osg::Vec4 posPlus_X = osg::Vec4(posCenter.x() + lightRadius, posCenter.y(), posCenter.z(), 0.0);

                    osg::ref_ptr<osg::LightSource> pLightSource1 = creteOneLight(0, posPlus_Z, ambient, diffuse, specular);
                    osg::ref_ptr<osg::LightSource> pLightSource0 = creteOneLight(1, posMinus_Z,  ambient, diffuse, specular);
                    osg::ref_ptr<osg::LightSource> pLightSource2 = creteOneLight(2, posPlus_Y,  ambient, diffuse, specular);
                    osg::ref_ptr<osg::LightSource> pLightSource3 = creteOneLight(3, posMinus_Y, ambient, diffuse, specular);
                    osg::ref_ptr<osg::LightSource> pLightSource4 = creteOneLight(4, posPlus_X,  ambient, diffuse, specular);
                    osg::ref_ptr<osg::LightSource> pLightSource5 = creteOneLight(5, posMinus_X,  ambient, diffuse, specular);


                    m_planeModel->addChild(pLightSource1.get());
                    m_planeModel->addChild(pLightSource0.get());
                    m_planeModel->addChild(pLightSource2.get());
                    m_planeModel->addChild(pLightSource3.get());
                    m_planeModel->addChild(pLightSource4.get());
                    m_planeModel->addChild(pLightSource5.get());

                };
                //addLight(osg::Vec4(0.2f, 0.2f, 0.2f, 1.0f), osg::Vec4(1.0f, 1.0f, 1.0f, 1.0f),osg::Vec4(1.0f, 1.0f, 1.0f,1.0f),true);
            }
        #endif

//        osg::ref_ptrosg::StateSet stateSet = fileNode->getOrCreateStateSet();
//        stateSet->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
//        osg::ref_ptrosg::Material material = new osg::Material;
//        material->setAmbient(osg::Material::FRONT, osg::Vec4(0xCC / 255.0, 0x99 / 255.0, 0x33 / 255.0, 0.8f));
//        stateSet->setAttributeAndModes(material.get(), osg::StateAttribute::ON);

//        osg::ref_ptr<osg::Material> mat = new osg::Material;
//        mat->setDiffuse(osg::Material::FRONT_AND_BACK, osg::Vec4(1.0, 1.0, 1.0, 1.0));
//        //环境光
//        mat->setAmbient(osg::Material::FRONT_AND_BACK, osg::Vec4(1.0, 1.0, 1.0, 1.0));
//        ////设置镜面反射光颜色
//        mat->setSpecular(osg::Material::FRONT_AND_BACK, osg::Vec4(1.0, 0.0, 0.0, 1.0));
//        ////设置影像店的大小
//        mat->setShininess(osg::Material::FRONT_AND_BACK, 6.0);
//        //设置材质的混合光颜KK色
//        mat->setTransparency(osg::Material::FRONT_AND_BACK, 0.0);
//        m_planeModel->getOrCreateStateSet()->setAttributeAndModes(mat, osg::StateAttribute::OVERRIDE | osg::StateAttribute::ON);

        //_planeModel->getOrCreateStateSet()->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);

        ////设置透明效果
        //_planeModel->getOrCreateStateSet()->setMode(GL_BLEND, osg::StateAttribute::OFF);

        //设置透明效果
        //_planeModel->getOrCreateStateSet()->setMode(GL_BLEND, osg::StateAttribute::ON);
        //配合设置setRenderBinDetails，否则会出现飞机看起来被高度面遮挡的情况(实际上飞机不应该被遮挡)
        //开启模型的深度检测，防止出现放大的飞机模型不被山体遮挡的问题
        m_planeModel->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
        m_planeModel->getOrCreateStateSet()->setRenderBinDetails(100, "RenderBin");
        //初始位置

        m_model_gp = osgEarth::GeoPoint(m_mapNode->getMapSRS(), lla.x(), lla.y(), lla.z());
        m_planeModel->setPosition(m_model_gp);

//        osg::ref_ptr<osg::Geometry> houseRoof = new osg::Geometry;
//        osgUtil::SmoothingVisitor smv;
//        smv.smooth(m_planeModel);

        addChild(m_planeModel);
//        addChild(highlightEffect);


        m_attr_visiable_status.insert(std::make_pair(E_ATTRIBUTE_MODEL, true));
        m_attr_visiable_status.insert(std::make_pair(E_ATTRIBUTE_TAIL, true));

        m_model_transform_base.makeRotate(osg::DegreesToRadians(90.0), osg::Vec3(0, 1, 0),//yaw
                                          osg::DegreesToRadians(90.0), osg::Vec3(1, 0, 0),//pitch
                                          osg::DegreesToRadians(90.0), osg::Vec3(0, 0, 1));//roll


        m_contrail_transform_base.makeRotate(osg::DegreesToRadians(180.0), osg::Vec3(0, 1, 0),//yaw
                                             osg::DegreesToRadians(30.0), osg::Vec3(1, 0, 0),//pitch
                                             osg::DegreesToRadians(15.0), osg::Vec3(0, 0, 1));//roll



        contrail_modelTransform_world	= new osg::MatrixTransform;
        m_mapNode->addChild(contrail_modelTransform_world);

        contrail_modelTransform_root	= new osg::MatrixTransform;

        // 设置粒子系统的 StateSet 以调整渲染顺序
        ////设置开启深度测试
        contrail_modelTransform_root->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
        contrail_modelTransform_root->getOrCreateStateSet()->setRenderBinDetails(101, "RenderBin"); // 设置渲染二进制的详细信息

        contrail_modelTransform_world->addChild(contrail_modelTransform_root);

        BuildTail();

        updateTailTransform(lla);
    }
    else
    {
        m_attr_visiable_status.insert(std::make_pair(E_ATTRIBUTE_MODEL, false));
        m_attr_visiable_status.insert(std::make_pair(E_ATTRIBUTE_TAIL, false));
    }

#if 1
    //如果地球光照关闭，fbx模型会发黑。以下shader可以解决fbx模型发黑问题(其实只是显示了纹理)
	{
		const char* microshaderFragSource = {
					"#version 120\n"
					"uniform sampler2D tex;\n"
					"void main(void)\n"
					"{\n"
					"	vec4 texel = texture2D(tex,gl_TexCoord[0].st);\n"
					"	//gl_FragColor = gl_Color;\n"
					"	gl_FragColor = texel;\n"
					"	//gl_FragColor = vec4( 1.0, 0.0, 0.0, 1.0 );\n"
					"}\n"
		};
        osg::StateSet* ss = m_planeModel->getOrCreateStateSet();
		osg::Program* program = new osg::Program;
		program->setName("microshader");
		program->addShader(new osg::Shader(osg::Shader::FRAGMENT, microshaderFragSource));
		ss->setAttributeAndModes(program, osg::StateAttribute::ON | osg::StateAttribute::OVERRIDE);
	}
#endif


    m_attr_visiable_status.insert(std::make_pair(E_ATTRIBUTE_TRACKING_LINE, true));
    m_attr_visiable_status.insert(std::make_pair(E_ATTRIBUTE_TRACKING_PLANE, true));
    m_attr_visiable_status.insert(std::make_pair(E_ATTRIBUTE_LABEL, true));


    m_realPath = new TrackingPath(m_mapNode, lineColor, lineWidth);

    this->addChild(m_realPath);
}

MapModelNode::~MapModelNode()
{
}




void MapModelNode::updatePosAtt(const osg::Vec3d &lla, const osg::Vec3d &hpr)
{
    m_lla = lla;
    m_hpr = hpr;

    double roll = hpr.x();
    double pitch = hpr.y();
    double heading = hpr.z();

    updateTailTransform(lla);

    //随动框
    if(m_attr_visiable_status.at(E_ATTRIBUTE_LABEL))
    {
        if (m_labelNode)
        {
            //    osgEarth::GeoPoint label_gp(_mapNode->getMapSRS(), lla.x()-0.03, lla.y()-0.03, lla.z());
            osgEarth::GeoPoint label_gp(m_mapNode->getMapSRS(), lla.x(), lla.y()-0.03, lla.z());

            m_labelNode->setPosition(label_gp);

            m_labelNode->setLocalOffset(osg::Vec3(0, 0, 1*0.5));
            QString str = QString("agentid:%1\n%2\nlng:%3\nlat:%4\nheight:%5\nroll:%6\npitch:%7\nyaw:%8").arg(node_id).arg(m_name).arg(lla.x()).arg(lla.y()).arg(lla.z()).arg(hpr.x()).arg(hpr.y()).arg((hpr.z()));
            m_labelNode->setText(str.toStdString());
        }
    }

    m_model_gp = osgEarth::GeoPoint(m_mapNode->getMapSRS(), lla.x(), lla.y(), lla.z());
    if(m_attr_visiable_status.at(E_ATTRIBUTE_MODEL))
    {
        if(m_planeModel)
        {
            m_planeModel->setPosition(m_model_gp);

            osg::Matrix rotbase;//飞机姿态
            rotbase = m_model_transform_base;

            osg::Matrix rot1;//飞机姿态
            rot1.makeRotate(osg::DegreesToRadians(roll), osg::Vec3(0, 0, 1),//roll
                            osg::DegreesToRadians(-pitch), osg::Vec3(1, 0, 0),//pitch
                            osg::DegreesToRadians(-heading), osg::Vec3(0, 1, 0));//yaw
            rotbase.preMult(rot1);

            m_planeModel->setLocalRotation(rotbase.getRotate());
        }
    }

    if(m_attr_visiable_status.at(E_ATTRIBUTE_TAIL))
    {
        osg::Matrix contrail_transfrom_cur;//飞机姿态
        contrail_transfrom_cur.makeRotate(osg::DegreesToRadians(-roll), osg::Vec3(0, 0, 1),//roll
                                          osg::DegreesToRadians(pitch), osg::Vec3(1, 0, 0),//pitch
                                          osg::DegreesToRadians(-heading), osg::Vec3(0, 1, 0));//yaw


        auto itor = m_fireballtransforms.begin();
        while(itor != m_fireballtransforms.end())
        {
            osg::Matrix contrail_transform_final = m_contrail_transform_base;
            contrail_transform_final.preMult(contrail_transfrom_cur);
            contrail_transform_final.preMult(itor->second);
            itor->first->setMatrix(contrail_transform_final);
            itor++;
        }
    }
    if(m_realPath)
    {
        m_realPath->addPoint(lla);
    }
}

void MapModelNode::updatePosList(const std::vector<osg::Vec3d> &llas, const std::vector<double> &llaList_down, const std::vector<std::tuple<osg::Vec4, osg::Vec4> > &cls)
{
    if(m_realPath)
    {
        m_realPath->addPoints(llas,llaList_down,cls);
    }
}

void MapModelNode::updateLineColor(const osg::Vec4d &lineColor)
{
    if(m_realPath)
    {
        m_realPath->updateLineColor(lineColor);
    }
}

void MapModelNode::updateLineWidth(const float &lineWidth)
{
    if(m_realPath)
    {
        m_realPath->updateLineWidth(lineWidth);
    }
}

void MapModelNode::setLabelVisible(bool b)
{
    if (m_labelNode)
    {
        m_labelNode->setNodeMask(b ? ~0u : 0);
    }
}

void MapModelNode::setPlaneModelVisible(bool b)
{
    if(m_planeModel)
    {
        m_planeModel->setNodeMask(b ? ~0u : 0);
    }
}

void MapModelNode::setRealPathVisible(uint64_t _E_ATTRIBUTE, bool b)
{
    if(_E_ATTRIBUTE & E_ATTRIBUTE_TRACKING_LINE)
    {
        m_attr_visiable_status[E_ATTRIBUTE_TRACKING_LINE] = b;
        m_realPath->setLineVisible(b);
    }
    if(_E_ATTRIBUTE & E_ATTRIBUTE_TRACKING_PLANE)
    {
        m_attr_visiable_status[E_ATTRIBUTE_TRACKING_PLANE] = b;
        m_realPath->setPlaneVisible(b);
    }
}

void MapModelNode::setTailVisible(bool b)
{
    if(contrail_modelTransform_root)
    {
        contrail_modelTransform_root->setNodeMask(b?~0u:0);
    }
}

void MapModelNode::setVisible(const uint64_t& evisiable_attr, bool b)
{
    setRealPathVisible(evisiable_attr, b);

    if(evisiable_attr & E_ATTRIBUTE_TAIL)
    {
        m_attr_visiable_status[E_ATTRIBUTE_TAIL] = b;
        setTailVisible(b);
    }
    if(evisiable_attr & E_ATTRIBUTE_MODEL)
    {
        m_attr_visiable_status[E_ATTRIBUTE_MODEL] = b;
        setPlaneModelVisible(b);
    }
    if(evisiable_attr & E_ATTRIBUTE_LABEL)
    {
        m_attr_visiable_status[E_ATTRIBUTE_LABEL] = b;
        setLabelVisible(b);
    }
}


void MapModelNode::updateCardInfo(QString cardInfo)
{
    if (m_labelNode == nullptr)
	{
		initCardLabel(cardInfo);
		return;
    }
    m_labelNode->setText(cardInfo.toStdString());
}

osg::Vec3d MapModelNode::getHPR()
{
    return m_hpr;
}

float MapModelNode::getAlt()
{
    return m_lla.z();
}

osg::Vec3d MapModelNode::getLLA()
{
    return m_lla;
}

osgEarth::GeoPoint MapModelNode::getPosition()
{
    if(m_planeModel)
    {
        return m_planeModel->getPosition();
    }

    return m_model_gp;
}

//修改随动框位置
void MapModelNode::changeCardLabelPos()
{
    if (m_labelNode != nullptr)
    {
        auto labelStyle = m_labelNode->getStyle();
        auto text = labelStyle.getOrCreate<osgEarth::Symbology::TextSymbol>();
        m_cardLabelPos++;
        m_cardLabelPos %= 4;
        switch (m_cardLabelPos) {
        case 0://左上
            text->pixelOffset()->set(-150, 300); break;
        case 1://左下
            text->pixelOffset()->set(-150, -50); break;
        case 2://右下
            text->pixelOffset()->set(150, -50); break;
        case 3://右上
            text->pixelOffset()->set(150, 300); break;
        }
        m_labelNode->setStyle(labelStyle);
    }
}

osgEarth::Annotation::ModelNode* MapModelNode::getPlaneModel()
{
    return m_planeModel;
}


void MapModelNode::clearRealPath()
{
    if(m_realPath)
    {
        m_realPath->clearPath();
    }
}

void MapModelNode::initCardLabel(QString cardInfo)
{
    if (m_labelNode == nullptr)
    {
        //随动框标签
        osgEarth::Symbology::Style labelStyle;
        //    labelStyle.getOrCreate<osgEarth::Symbology::RenderSymbol>()->depthOffset()->enabled() = true;
        //    labelStyle.getOrCreate<osgEarth::Symbology::RenderSymbol>()->order() = 2;
        //    labelStyle.getOrCreate<osgEarth::Symbology::RenderSymbol>()->depthTest() = true;
        osgEarth::Symbology::TextSymbol* text = labelStyle.getOrCreate<osgEarth::Symbology::TextSymbol>();
        osgEarth::Symbology::BBoxSymbol* bs = labelStyle.getOrCreate<osgEarth::Symbology::BBoxSymbol>();
        text->encoding() = osgEarth::Symbology::TextSymbol::ENCODING_UTF8;
        text->alignment() = osgEarth::Symbology::TextSymbol::ALIGN_CENTER_CENTER;
        text->size() = 20.0;
        text->declutter() = false;
        text->pixelOffset()->set(0, 0);
        QString path = QCoreApplication::applicationDirPath() + QString::fromStdString(fontspath);
        text->font() = path.toStdString();
        text->fill() = osgEarth::Color::Cyan;
        bs->geom() = osgEarth::Symbology::BBoxSymbol::BboxGeom::GEOM_BOX;
        bs->fill() = osgEarth::Color(0.0, 0.0, .0, 0.5);
        osgEarth::Symbology::Stroke stroke;
        stroke.color() = osgEarth::Color(1.0, 1.0, .0, 1);//osgEarth::Symbology::Color::White;
        stroke.width() = 1;
        stroke.lineCap() = osgEarth::Symbology::Stroke::LINECAP_ROUND;
        stroke.lineJoin() = osgEarth::Symbology::Stroke::LINEJOIN_ROUND;
        bs->border() = stroke;
        bs->margin() = 25;
        QString str = QString("agentid:0000000000000000\n0000000000000000\nlng:000.0000000\nlat:000.0000000\nheight:000.000\npitch:000.000\nroll:000.000\nyaw:000.000");
        //QString str = QObject::tr("longitude:000.000\nlatitude:000.000\nheight:000.000\nrelative altitude:000.000");
        //标签在创建的时候就要确定好包围框的宽高，因为以后再更新文字的时候，不会重新计算包围框
        m_labelNode = new osgEarth::Annotation::LabelNode(
            osgEarth::GeoPoint(m_mapNode->getMapSRS(), osg::Vec3()),
            str.toStdString(), labelStyle);
        m_labelNode->setDynamic(true);
        //labelNode->setHorizonCulling(false);
        m_labelNode->getOrCreateStateSet()->setMode(GL_LIGHTING, osg::StateAttribute::OFF | osg::StateAttribute::PROTECTED);
        //关闭深度检测，否则航点图标可能会在随动框之上
        m_labelNode->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::OFF | osg::StateAttribute::PROTECTED);
        //配合设置setRenderBinDetails
        //    _labelNode->getOrCreateStateSet()->setRenderBinDetails(100, "RenderBin");
        //    _labelNode->setPriority(-100);

        addChild(m_labelNode);

        //设置位置在飞机附近
        if (m_labelNode)
        {
            m_labelNode->setPosition(m_model_gp);
        }
    }
}

void MapModelNode::updateTailTransform(const osg::Vec3 &lla)
{
    if(contrail_modelTransform_world)
    {
        osg::Matrixd mtTemp;
        // 创建地理坐标转换
#if 0
    _mapNode->getMapSRS()->getGeographicSRS()->getEllipsoid()->computeLocalToWorldTransformFromLatLongHeight(osg::DegreesToRadians(lla.y()), osg::DegreesToRadians(lla.x()), lla.z(), mtTemp);
#else
        osg::Vec3d worldCoords1;
        m_mapNode->getMapSRS()->getGeographicSRS()->getEllipsoid()->convertLatLongHeightToXYZ(osg::DegreesToRadians(lla.y()), osg::DegreesToRadians(lla.x()),lla.z(),worldCoords1.x(),worldCoords1.y(),worldCoords1.z());
        mtTemp = osg::Matrix::translate(worldCoords1);
#endif
        // 设置火焰的位置
        contrail_modelTransform_world->setMatrix(mtTemp);

    }
}

void MapModelNode::createTail(const osg::Matrix &rot1)
{
    osg::MatrixTransform* fireballAndSmoke = new osg::MatrixTransform();
    createFireBallAndDarkSmoke(fireballAndSmoke);
    osg::Matrix rotbase = m_contrail_transform_base;
    rotbase.preMult(rot1);
    fireballAndSmoke->setMatrix(rotbase);
    m_fireballtransforms.insert(std::make_pair(fireballAndSmoke, rot1));
}

void MapModelNode::BuildTail()
{
    osg::Matrix rot1 = osg::Matrix::translate(2, 7, 34) * osg::Matrix::scale(50, 50, 50);
    createTail(rot1);
}




