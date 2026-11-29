#include "CommFunc.h"
#include <osgDB/ReadFile>
#include <osgFX/Outline>
#include <osg/ShapeDrawable>    // osg::ShapeDrawable
#include <osgText/Text>
#include <osg/MatrixTransform>
#include <osg/BlendColor>
#include <osg/BlendFunc>
#include <osg/PolygonMode>
#include <osg/PolygonOffset>
#include <osg/Math>
#include <osgText/Font>

#include <osg/ComputeBoundsVisitor>
#include <osg/BoundingBox>
#include <osg/BoundingSphere>
#include <osgUtil/SmoothingVisitor>
#include <osg/PolygonOffset>
#include <osg/CullFace>
#include <osg/Array>
#include <osg/LineWidth>
#include <osg/Point>
#include <osg/Multisample>
#include <osg/LineStipple>

#include <QCoreApplication>

#include <osg/ShapeDrawable>
#include "graphicelements/utils/TextNode.h"
#ifdef Q_OS_WIN32
#include <windows.h>
#endif
#include "NodeOutLine.h"
#include "../components/function.h"
#include "SceneData.h"


void DrawFunc::addNodeMaterial(osg::ref_ptr<osg::Node>& node, const osg::Vec4& materialColor, bool bOn)
{
    osg::ref_ptr<osg::StateSet> stateset = node->getOrCreateStateSet();
    //	stateset->setMode(GL_BLEND, osg::StateAttribute::ON);
    osg::ref_ptr<osg::Material> material = createMaterial(materialColor);
    if (bOn)
    {
        stateset->setAttributeAndModes(material.get(), osg::StateAttribute::OVERRIDE | osg::StateAttribute::ON);
    }
    else
    {
        stateset->setAttributeAndModes(material.get(), osg::StateAttribute::OFF);
    }
    //	stateset->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);
}

void DrawFunc::enableNodeLight(osg::ref_ptr<osg::Switch> & node, bool bOn)
{
    for (int i = 0; i < node->getNumChildren(); i++)
    {
        node->setValue(i, bOn);
    }
}

void DrawFunc::enableNodeMaterial(osg::ref_ptr<osg::Node> node, bool bOn, const osg::Vec4& materialColor)
{
    if (bOn)
    {
        osg::StateSet * state = node->getOrCreateStateSet();
        osg::Material* mtrl = dynamic_cast<osg::Material*>(state->getAttribute(osg::StateAttribute::MATERIAL));
        if (mtrl)
        {
            if (bOn)
            {
                mtrl->setSpecular(osg::Material::FRONT, osg::Vec4(materialColor.r(), materialColor.g(), materialColor.b(), 1.0f));
                mtrl->setShininess(osg::Material::FRONT, 90.0f);
                mtrl->setDiffuse(osg::Material::FRONT, osg::Vec4(materialColor.r(), materialColor.g(), materialColor.b(), 0.8f));
                mtrl->setAmbient(osg::Material::FRONT, osg::Vec4(materialColor.r(), materialColor.g(), materialColor.b(), 0.8f));
                mtrl->setTransparency(osg::Material::FRONT, 0.2);

                // mat->setColorMode(osg::Material::AMBIENT);
                mtrl->setColorMode(osg::Material::AMBIENT_AND_DIFFUSE);
                state->setAttributeAndModes(mtrl, osg::StateAttribute::OVERRIDE | osg::StateAttribute::ON);
            }
            else
            {
                //			state->setAttributeAndModes(mtrl, osg::StateAttribute::OFF);
                state->removeAttribute(mtrl);
            }
        }
        else
        {
            if (bOn)
            {
                addNodeMaterial(node, materialColor, bOn);
            }
        }
    }
    else
    {
        node->setStateSet(nullptr);
        DrawFunc::enableNodeMaterial(node, true, osg::Vec4(1.0, 1.0, 1.0, 0.2));
    }
}

void gb2312ToUnicode(const std::string& src, std::wstring& result)
{
#ifdef Q_OS_WIN32
    int n = MultiByteToWideChar(CP_ACP, 0, src.c_str(), -1, NULL, 0);
    result.resize(n);
    ::MultiByteToWideChar(CP_ACP, 0, src.c_str(), -1, (LPWSTR)result.c_str(), result.length());
#elif defined(Q_OS_LINUX)
    ///TODO:Linux
#endif

}

osg::ref_ptr<osg::Switch> DrawFunc::creatArrow(E_MODEL_TYPE modelType, const std::string& name, const std::string& showText, osg::Vec4 color, float len, float radius, float DescSize, bool bTransparent)
{
    auto creatLine = [](osg::Vec3f pos, osg::Vec4 color) ->osg::ref_ptr<osg::Geometry>
    {
        tagGeodeParams _tagGeodeParams;
        _tagGeodeParams.vertexes.push_back(osg::Vec3(0.0, 0.0, 0.0));
        _tagGeodeParams.vertexes.push_back(pos);
        _tagGeodeParams.colors.push_back(color);
        _tagGeodeParams.mode = (osg::PrimitiveSet::Mode)GL_LINES;
        _tagGeodeParams.lineWidth = 3.0;

        return createGeometry(_tagGeodeParams);
    };

    osg::ref_ptr<osg::MatrixTransform> axisTransformAll = new osg::MatrixTransform();
    osg::ref_ptr<osg::MatrixTransform> axisTransformCylinder = new osg::MatrixTransform();
    osg::ref_ptr<osg::MatrixTransform> axisTransformCone = new osg::MatrixTransform();

    osg::ref_ptr<osg::Geometry> AxisGeom = nullptr;
    osg::Vec3f pos;
    osg::Vec4 colorTmp = color;
    osg::Matrix cylinderMatrix = osg::Matrix::identity();
    osg::Matrix cylinderCone = osg::Matrix::identity();
    switch (modelType)
    {
    case E_MODEL_TYPE_TRANS_X_AXIS:
    {
        pos = osg::Vec3f(len, 0.0, 0.0);
        cylinderMatrix *= osg::Matrix::rotate(osg::inDegrees(90.0), osg::Y_AXIS);
        cylinderMatrix *= osg::Matrix::translate(osg::Vec3f(len / 2, 0.0, 0.0));

        cylinderCone *= osg::Matrix::rotate(osg::inDegrees(90.0), osg::Y_AXIS);
        cylinderCone *= osg::Matrix::translate(pos);

    }break;
    case E_MODEL_TYPE_TRANS_Y_AXIS:
    {
        pos = osg::Vec3f(0.0, len, 0.0);
        cylinderMatrix *= osg::Matrix::rotate(osg::inDegrees(-90.0), osg::X_AXIS);
        cylinderMatrix *= osg::Matrix::translate(osg::Vec3f(0.0, len / 2, 0.0));

        cylinderCone *= osg::Matrix::rotate(osg::inDegrees(-90.0), osg::X_AXIS);
        cylinderCone *= osg::Matrix::translate(pos);
    }break;
    case E_MODEL_TYPE_TRANS_Z_AXIS:
    {
        pos = osg::Vec3f(0.0, 0.0, len);
        //worldMatrix *= osg::Matrix::translate(pos);
//		cylinderMatrix *= osg::Matrix::rotate(osg::inDegrees(90.0), osg::X_AXIS);
        cylinderMatrix *= osg::Matrix::translate(osg::Vec3f(0.0, 0.0, len / 2));

        //		cylinderCone *= osg::Matrix::rotate(osg::inDegrees(90.0), osg::X_AXIS);
        cylinderCone *= osg::Matrix::translate(pos);
    }break;
    default:break;
    }


    axisTransformCylinder->setMatrix(cylinderMatrix);
    axisTransformCone->setMatrix(cylinderCone);
    //axisTransformAll->setMatrix(worldMatrix);  // ��X����ת90��

    osg::ref_ptr<osg::TessellationHints> hits = new osg::TessellationHints;
    hits->setDetailRatio(10.0f);
    osg::ref_ptr<osg::Cylinder> cylinder = new osg::Cylinder(osg::Vec3f(0.0, 0.0, 0.0), radius / 2, len);
    osg::ref_ptr<osg::Cone> cone = new osg::Cone(osg::Vec3f(0.0, 0.0, 0.0), radius, radius * 4);
    osg::ref_ptr<osg::ShapeDrawable> cylinderDrawable = new osg::ShapeDrawable(cylinder.get());
    cylinderDrawable->setName(name + "_cylinderDrawable");
    osg::ref_ptr<osg::ShapeDrawable> coneDrawable = new osg::ShapeDrawable(cone.get());
    coneDrawable->setName(name + "_coneDrawable");

    cylinderDrawable->setTessellationHints(hits);   // ���þ�ϸ��
    coneDrawable->setTessellationHints(hits);

    cylinderDrawable->setColor(color);
    coneDrawable->setColor(color);


    axisTransformCylinder->addChild(cylinderDrawable);
    axisTransformCone->addChild(coneDrawable);


    osg::ref_ptr<osg::Group> axisgroup = new osg::Group();
    axisgroup->addChild(axisTransformCylinder);
    axisgroup->addChild(axisTransformCone);

    if (showText.length() > 0)
    {
        osg::ref_ptr<osg::Switch> pTextSwitch = creatText(modelType, name, showText, colorTmp, DescSize, pos, true, osg::Vec4(0.0f, 1.0f, 0.0f, 1.0f),0.07f,false,false, bTransparent);
        axisgroup->addChild(pTextSwitch);
    }
    axisTransformAll->addChild(axisgroup);

    osg::ref_ptr<osg::Switch> pArrowSwitch = new osg::Switch;
    pArrowSwitch->addChild(axisTransformAll);
    axisTransformAll->setName(name + "_trans");
    pArrowSwitch->setName(name + "_switch");

    int modelTypeVal = modelType;
    pArrowSwitch->setUserValue(DISPLAY_MODEL_TYPE, modelTypeVal);

    pArrowSwitch->setUserValue(DISPLAY_MODEL_NAME, name + "_switch");
    pArrowSwitch->setUserValue(DISPLAY_MODEL_ID, QString::number(FunctionAssistant::generate_random_positive_uint64()).toStdString());
    enableNodeMaterial(osg::ref_ptr<osg::Node>(pArrowSwitch->asNode()), true, color);

    if (bTransparent)
    {
        osg::ref_ptr<osg::StateSet> stateset = pArrowSwitch->getOrCreateStateSet();
        stateset->setMode(GL_BLEND, osg::StateAttribute::ON);
        stateset->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);
        osg::ref_ptr<osg::PolygonMode> polyMode = new osg::PolygonMode(osg::PolygonMode::FRONT_AND_BACK, osg::PolygonMode::FILL);
        stateset->setAttribute(polyMode);
    }
    return pArrowSwitch;
}


osg::ref_ptr<osg::Switch> DrawFunc::creatText(E_MODEL_TYPE modelType, const std::string& name, const std::string& text, const osg::Vec4& color /*= osg::Vec4(1.0,1.0,1.0,1.0)*/, float fSize /*= 32.0f*/, const osg::Vec3& position /*= osg::Vec3(0.0,0.0,0.0)*/,bool bOutLine/* = true*/, osg::Vec4 outLineColor /*= osg::Vec4(0.0f, 0.0f, 0.0f, 1.0f)*/,float outLineSize /*= 0.01f*/,bool bRenderBin /*= false*/, bool bScale /*= false*/, bool bTransparent /*= false*/)
{
    osg::ref_ptr<GraphicUtil::TextNode>  pTextNode = new GraphicUtil::TextNode(text, color, fSize, position, bOutLine, outLineColor, outLineSize, bRenderBin, bScale, bTransparent);

    osg::ref_ptr<osg::Switch> pTextSwitch = new osg::Switch;
    pTextSwitch->addChild(pTextNode);
    pTextSwitch->setName(name + "Text_switch");


    int modelTypeVal = modelType;
    pTextSwitch->setUserValue(DISPLAY_MODEL_TYPE, modelTypeVal);

    enableNodeMaterial(osg::ref_ptr<osg::Node>(pTextSwitch->asNode()), true, color);

    if (bTransparent)
    {
        osg::ref_ptr<osg::StateSet> stateset = pTextSwitch->getOrCreateStateSet();
        stateset->setMode(GL_BLEND, osg::StateAttribute::ON);
        stateset->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);
        osg::ref_ptr<osg::PolygonMode> polyMode = new osg::PolygonMode(osg::PolygonMode::FRONT_AND_BACK, osg::PolygonMode::FILL);
        stateset->setAttribute(polyMode);
    }
    return pTextSwitch;
}

typedef enum Axis {
    X, Y, Z, NONE
}Axis;



osg::ref_ptr<osg::Node> DrawFunc::CreateRect(E_MODEL_TYPE modelType, const std::string& name)
{
    tagGeodeParams _tagGeodeParams;
    _tagGeodeParams.mode = osg::PrimitiveSet::QUADS;
    switch (modelType)
    {
    case E_MODEL_TYPE_TRANS_XZ_PLANE:
    {
        _tagGeodeParams.vertexes.push_back(osg::Vec3d(0, 0, 0));
        _tagGeodeParams.vertexes.push_back(osg::Vec3d(0, 0, 0.5));
        _tagGeodeParams.vertexes.push_back(osg::Vec3d(-0.5, 0, 0.5));
        _tagGeodeParams.vertexes.push_back(osg::Vec3d(-0.5, 0, 0));
        _tagGeodeParams.colors.push_back(osg::Vec4(0.0, 0.0, 0.0, 0.4));
        _tagGeodeParams.colors.push_back(osg::Vec4(0.0, 0.0, 1.0, 0.4));
        _tagGeodeParams.colors.push_back(osg::Vec4(0.0, 1.0, 1.0, 0.4));
        _tagGeodeParams.colors.push_back(osg::Vec4(0.0, 1.0, 0.0, 0.4));
    }
    break;
    case E_MODEL_TYPE_TRANS_YZ_PLANE:
    {
        _tagGeodeParams.vertexes.push_back(osg::Vec3d(0, 0, 0));
        _tagGeodeParams.vertexes.push_back(osg::Vec3d(0, 0, 0.5));
        _tagGeodeParams.vertexes.push_back(osg::Vec3d(0, 0.5, 0.5));
        _tagGeodeParams.vertexes.push_back(osg::Vec3d(0, 0.5, 0));
        _tagGeodeParams.colors.push_back(osg::Vec4(0.0, 0.0, 0.0, 0.4));
        _tagGeodeParams.colors.push_back(osg::Vec4(0.0, 0.0, 1.0, 0.4));
        _tagGeodeParams.colors.push_back(osg::Vec4(1.0, 0.0, 1.0, 0.4));
        _tagGeodeParams.colors.push_back(osg::Vec4(1.0, 0.0, 0.0, 0.4));
    }
    break;

    case E_MODEL_TYPE_TRANS_XY_PLANE:
    {
        _tagGeodeParams.vertexes.push_back(osg::Vec3d(0, 0, 0));
        _tagGeodeParams.vertexes.push_back(osg::Vec3d(0, 0.5, 0));
        _tagGeodeParams.vertexes.push_back(osg::Vec3d(-0.5, 0.5, 0));
        _tagGeodeParams.vertexes.push_back(osg::Vec3d(-0.5, 0, 0));

        _tagGeodeParams.colors.push_back(osg::Vec4(0.0, 0.0, 0.0, 0.4));
        _tagGeodeParams.colors.push_back(osg::Vec4(1.0, 0.0, 0.0, 0.4));
        _tagGeodeParams.colors.push_back(osg::Vec4(1.0, 1.0, 0.0, 0.4));
        _tagGeodeParams.colors.push_back(osg::Vec4(0.0, 1.0, 0.0, 0.4));
    }
    break;

    default:
        break;
    }
    _tagGeodeParams.normals.push_back(osg::Vec3(0.0f, 1.0f, 0.0f));
    auto geode = createGeode(_tagGeodeParams);
    osg::ref_ptr<osg::MatrixTransform> axisTransform = new osg::MatrixTransform();

    axisTransform->addChild(geode);

    osg::ref_ptr<osg::Switch> pPlaneSwitch = new osg::Switch;
    pPlaneSwitch->addChild(axisTransform);
    axisTransform->setName(name + "_trans");
    pPlaneSwitch->setName(name + "_switch");

    int modelTypeVal = modelType;
    pPlaneSwitch->setUserValue(DISPLAY_MODEL_TYPE, modelTypeVal);

    DrawFunc::enableNodeMaterial(osg::ref_ptr<osg::Node>(pPlaneSwitch->asNode()), true, osg::Vec4(0.0, 0.0, 0.0, 0.4));
    return pPlaneSwitch;
}


//const char* vertexShaderSource = R"(
//    #version 330 core
//    layout (location = 0) in vec3 position;
//	uniform mat4 transform;
//    void main()
//    {
//        gl_Position = transform * vec4(position, 1.0);
//    }
//)";

const char* vertexShaderSource = R"(
    #version 330 core
    layout (location = 0) in vec3 position;
	void main()
    {
        gl_Position = vec4(position, 1.0);
    }
)";

const char* geometryShaderSource = R"(
    #version 330 core
    layout (points) in;
    layout (triangle_strip, max_vertices = 4) out;

    void main()
    {
        gl_Position = gl_in[0].gl_Position + vec4(-0.01, -0.01, 0.0, 0.0);
        EmitVertex();

        gl_Position = gl_in[0].gl_Position + vec4(0.01, -0.01, 0.0, 0.0);
        EmitVertex();

        gl_Position = gl_in[0].gl_Position + vec4(-0.01, 0.01, 0.0, 0.0);
        EmitVertex();

        gl_Position = gl_in[0].gl_Position + vec4(0.01, 0.01, 0.0, 0.0);
        EmitVertex();

        EndPrimitive();
    }
)";

//const char* geometryShaderSource = R"(
//    #version 330 core
//    layout (points) in;
//    layout (points, max_vertices = 4) out;
//
//    void main()
//    {
//        gl_Position = gl_in[0].gl_Position;
//        EmitVertex();
//
//        EndPrimitive();
//    }
//)";

const char* fragmentShaderSource = R"(
    #version 330 core
    out vec4 FragColor;

    void main()
    {
        FragColor = vec4(1.0, 1.0, 0.0, 1.0);
    }
)";


std::tuple<osg::ref_ptr<osg::Node>, osg::ref_ptr<osg::Node>, osg::ref_ptr<osg::Node>> DrawFunc::CreateSector(float yawAngleStart, float yawAngleEnd, float pitchAngleStart, float pitchAngleEnd, osg::Vec4 sector, std::string& nodetype, bool bMainYaw)
{
    osg::Vec3 center(0, 0, 0);
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    tagGeodeParams _tagGeodeParams;
    _tagGeodeParams.mode = osg::PrimitiveSet::POINTS;
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    tagGeodeParams _tagGeodeParamsYaw;
    _tagGeodeParams.mode = osg::PrimitiveSet::TRIANGLE_FAN;
    _tagGeodeParamsYaw.vertexes.push_back(center);
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    tagGeodeParams _tagGeodeParamsPitch;
    _tagGeodeParams.mode = osg::PrimitiveSet::TRIANGLE_FAN;
    _tagGeodeParamsPitch.vertexes.push_back(center);
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    float radius = radius_Sector_len;
    float startYawAngle = osg::DegreesToRadians(yawAngleStart);
    float endYawAngle = osg::DegreesToRadians(yawAngleEnd);

    float startPitchAngle = osg::DegreesToRadians(pitchAngleStart);
    float endPitchAngle = osg::DegreesToRadians(pitchAngleEnd);

    int numSegments = 360; // �ֶ���
    float angleYawIncrement = (endYawAngle - startYawAngle) / numSegments;
    float anglePitchIncrement = (endPitchAngle - startPitchAngle) / numSegments;
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    if (bMainYaw)
    {
        osg::Vec3 startposPitch(center.x(), center.y() + radius, 0);
        for (int j = 0; j <= numSegments; ++j)
        {
            float anglePitch = startPitchAngle + j * anglePitchIncrement;

            osg::Matrix rotatematrix = osg::Matrix::rotate(anglePitch, osg::X_AXIS);
            rotatematrix *= osg::Matrix::rotate(osg::DegreesToRadians(-90.0f), osg::Z_AXIS);
            osg::Vec3  tmp = startposPitch * rotatematrix;
            _tagGeodeParamsPitch.vertexes.push_back(tmp);
        }

        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        for (int i = 0; i <= numSegments; ++i)
        {
            float angleYaw = startYawAngle + i * angleYawIncrement;


            auto dealangle = [&](int index)
            {
                osg::Vec3f pt = _tagGeodeParamsPitch.vertexes.at(index);
                osg::Matrix rotatematrix = osg::Matrix::rotate(angleYaw, osg::Z_AXIS);
                osg::Vec3  tmp = pt * rotatematrix;
                _tagGeodeParams.vertexes.push_back(tmp);
                if (index == _tagGeodeParamsPitch.vertexes.size() / 2)
                {
                    _tagGeodeParamsYaw.vertexes.push_back(tmp);
                }
            };

#if 0
            for (int j = 0; j < _tagGeodeParamsPitch.vertexes.size(); j++)
			{
				dealangle(j);
			}
#else

            if (i % 2 == 0)
            {
                for (int j = 1; j < _tagGeodeParamsPitch.vertexes.size(); j++)
                {
                    dealangle(j);
                }
            }
            else
            {
                for (int j = _tagGeodeParamsPitch.vertexes.size() - 1; j > 0; j--)
                {
                    dealangle(j);
                }
            }
#endif
        }
        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////
        float angleYaw = startYawAngle + numSegments / 2 * angleYawIncrement;

        for (int j = 0; j < _tagGeodeParamsPitch.vertexes.size(); j++)
        {
            osg::Vec3f pt = _tagGeodeParamsPitch.vertexes.at(j);
            osg::Matrix rotatematrix = osg::Matrix::rotate(angleYaw, osg::Z_AXIS);
            osg::Vec3  tmp = pt * rotatematrix;
            _tagGeodeParamsPitch.vertexes.at(j) = tmp;
        }
    }
    else
    {
        osg::Vec3 startposYaw(center.x() + radius, center.y(), 0);
        for (int j = 0; j <= numSegments; ++j)
        {
            float angleYaw = startYawAngle + j * angleYawIncrement;

            osg::Matrix rotatematrix = osg::Matrix::rotate(angleYaw, osg::Z_AXIS);
            //rotatematrix *= osg::Matrix::rotate(osg::DegreesToRadians(-90.0f), osg::Z_AXIS);
            osg::Vec3  tmp = startposYaw * rotatematrix;
            _tagGeodeParamsYaw.vertexes.push_back(tmp);
        }

        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        for (int i = 0; i <= numSegments; ++i)
        {
            float anglePitch = startPitchAngle + i * anglePitchIncrement;

            auto dealangle = [&](int index)
            {
                osg::Vec3f pt = _tagGeodeParamsYaw.vertexes.at(index);
                osg::Matrix rotatematrix = osg::Matrix::rotate(-anglePitch, osg::Y_AXIS);
                osg::Vec3  tmp = pt * rotatematrix;
                _tagGeodeParams.vertexes.push_back(tmp);
                if (index == _tagGeodeParamsYaw.vertexes.size() / 2)
                {
                    _tagGeodeParamsPitch.vertexes.push_back(tmp);
                }
            };
#if 0
            for (int j = 0; j < _tagGeodeParamsYaw.vertexes.size(); j++)
			{
				dealangle(j);
			}
#else

            if (i % 2 == 0)
            {
                for (int j = 1; j < _tagGeodeParamsYaw.vertexes.size(); j++)
                {
                    dealangle(j);
                }
            }
            else
            {
                for (int j = _tagGeodeParamsYaw.vertexes.size() - 1; j > 0; j--)
                {
                    dealangle(j);
                }
            }
#endif

        }

        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////
        float anglePitch = startPitchAngle + numSegments / 2 * anglePitchIncrement;

        for (int j = 0; j < _tagGeodeParamsYaw.vertexes.size(); j++)
        {
            osg::Vec3f pt = _tagGeodeParamsYaw.vertexes.at(j);
            osg::Matrix rotatematrix = osg::Matrix::rotate(-anglePitch, osg::Y_AXIS);
            osg::Vec3  tmp = pt * rotatematrix;
            _tagGeodeParamsYaw.vertexes.at(j) = tmp;
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////
    if (bMainYaw)
    {
        _tagGeodeParams.colors.push_back(sector);
    }
    else
    {
        _tagGeodeParams.colors.push_back(sector);
    }
    _tagGeodeParams.normals.push_back(osg::Vec3(0.0f, 1.0f, 0.0f));
    _tagGeodeParams.name=nodetype;
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////
    _tagGeodeParamsPitch.colors.push_back(osg::Vec4(0, 1, 0, 0.5));
    _tagGeodeParamsPitch.normals.push_back(osg::Vec3(0.0f, 1.0f, 0.0f));
    _tagGeodeParamsPitch.name = nodetype + "_pitch";
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    _tagGeodeParamsYaw.colors.push_back(osg::Vec4(0, 0, 1, 0.5));
    _tagGeodeParamsYaw.normals.push_back(osg::Vec3(0.0f, 1.0f, 0.0f));
    _tagGeodeParamsYaw.name = nodetype + "_yaw";

    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    osg::ref_ptr<osg::Geode> geode = createGeode(_tagGeodeParams);
    osg::ref_ptr<osg::Geode> geodepitch = createGeode(_tagGeodeParamsPitch);
    osg::ref_ptr<osg::Geode> geodeyaw = createGeode(_tagGeodeParamsYaw);

    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    //osg::ref_ptr<osg::Program> program = new osg::Program;
    ////osg::ref_ptr<osg::Shader> vertShader = new osg::Shader(osg::Shader::VERTEX, vertexShaderSource);
    ////program->addShader(vertShader.get());
    ////osg::ref_ptr<osg::Shader> geoShader = new osg::Shader(osg::Shader::GEOMETRY, geometryShaderSource);
    ////program->addShader(geoShader.get());
    //osg::ref_ptr<osg::Shader> fragShader = new osg::Shader(osg::Shader::FRAGMENT, fragmentShaderSource);
    //program->addShader(fragShader.get());

    //osg::ref_ptr<osg::StateSet> stateSet = geode->getOrCreateStateSet();

    //stateSet->setAttributeAndModes(program.get());
    ////stateSet->addUniform(transformUniform);
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    auto createnodeswitch = [&](E_MODEL_TYPE modelType, std::string name, osg::ref_ptr<osg::Geode> geodetmp)-> osg::ref_ptr<osg::Switch> {
        osg::ref_ptr<osg::MatrixTransform> axisTransform = new osg::MatrixTransform();

        axisTransform->addChild(geodetmp);

        osg::ref_ptr<osg::Switch> pPlaneSwitch = new osg::Switch;
        pPlaneSwitch->addChild(axisTransform);
        axisTransform->setName(name + "_trans");
        pPlaneSwitch->setName(name + "_switch");

        int modelTypeVal = modelType;
        pPlaneSwitch->setUserValue(DISPLAY_MODEL_TYPE, modelTypeVal);

        DrawFunc::enableNodeMaterial(osg::ref_ptr<osg::Node>(pPlaneSwitch->asNode()), true, osg::Vec4(0.0, 0.0, 0.0, 0.4));
        return pPlaneSwitch;
    };

    std::tuple<osg::ref_ptr<osg::Node>, osg::ref_ptr<osg::Node>, osg::ref_ptr<osg::Node>> ret;

    ret = std::make_tuple(createnodeswitch(E_MODEL_TYPE_FIELD_SECTOR_YAW, nodetype + "_yaw", geodeyaw),
        createnodeswitch(E_MODEL_TYPE_FIELD_SECTOR_PITCH, nodetype + "_pitch", geodepitch),
        createnodeswitch(E_MODEL_TYPE_FIELD_SECTOR, nodetype + "_sector", geode));
    return ret;
}

osg::ref_ptr<osg::Node> DrawFunc::CreateSphere(E_MODEL_TYPE modelType, osg::Vec3f centerpos, const std::string& name, float radius /*= 0.05*/, osg::Vec4 color /*= osg::Vec4(0.0f, 1.0f, 0.0f, 1.0f)*/, float DescSize /*= 3*/, bool bTransparent /*= false*/)
{
    osg::ref_ptr<osg::Sphere> sphere = new osg::Sphere(osg::Vec3(0, 0, 0), radius);
    sphere->setName(name + "_coordinate_center");
    osg::ref_ptr<osg::ShapeDrawable> sphereDrawable = new osg::ShapeDrawable(sphere.get());
    sphereDrawable->setColor(color);

    osg::ref_ptr<osg::Geode> geode = new osg::Geode;

    geode->addDrawable(sphereDrawable);

    osg::ref_ptr<osg::MatrixTransform> axisTransform = new osg::MatrixTransform();

    axisTransform->addChild(geode);

    axisTransform->setMatrix(osg::Matrix::translate(centerpos));
    geode->setName(name);
    osg::ref_ptr<osg::Switch> pPlaneSwitch = new osg::Switch;
    pPlaneSwitch->addChild(axisTransform);
    axisTransform->setName(name + "_trans");
    pPlaneSwitch->setName(name + "_switch");

    int modelTypeVal = modelType;
    pPlaneSwitch->setUserValue(DISPLAY_MODEL_TYPE, modelTypeVal);

    DrawFunc::enableNodeMaterial(osg::ref_ptr<osg::Node>(pPlaneSwitch->asNode()), true, color);

    if (bTransparent)
    {
        osg::ref_ptr<osg::StateSet> stateset = pPlaneSwitch->getOrCreateStateSet();
        stateset->setMode(GL_BLEND, osg::StateAttribute::ON);
        stateset->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);
        osg::ref_ptr<osg::PolygonMode> polyMode = new osg::PolygonMode(osg::PolygonMode::FRONT_AND_BACK, osg::PolygonMode::FILL);
        stateset->setAttribute(polyMode);
    }
    return pPlaneSwitch;
}


osg::ref_ptr<osg::Switch> DrawFunc::createGraphical(E_MODEL_TYPE modelType, std::string name, osg::ref_ptr<osg::Vec3Array> vertices, osg::ref_ptr<osg::Vec4Array> color, osg::PrimitiveSet::Mode glmode, osg::Matrixf matrix_trans/*= osg::Matrixf()*/)
{
    osg::ref_ptr<osg::Geode> geode = new osg::Geode;
    osg::ref_ptr<osg::Geometry> geom = new osg::Geometry();
    osg::ref_ptr<osg::Vec3Array> normals = new osg::Vec3Array();

    osg::ref_ptr<osg::Program> program = new osg::Program;
    //osg::ref_ptr<osg::Shader> vertShader = new osg::Shader(osg::Shader::VERTEX, vertexShaderSource);
    //program->addShader(vertShader.get());
    osg::ref_ptr<osg::Shader> geoShader = new osg::Shader(osg::Shader::GEOMETRY, geometryShaderSource);
    program->addShader(geoShader.get());
    osg::ref_ptr<osg::Shader> fragShader = new osg::Shader(osg::Shader::FRAGMENT, fragmentShaderSource);
    program->addShader(fragShader.get());

    osg::ref_ptr<osg::Uniform> transformUniform = new osg::Uniform("transform", matrix_trans);

    //// 添加着色器程序到几何体

    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////
    geom->setVertexArray(vertices);
    //			color->push_back(osg::Vec4(0, 1, 1, 1));
    geom->setColorArray(color);
    geom->setColorBinding(osg::Geometry::BIND_OVERALL);
    normals->push_back(osg::Vec3(0.0f, 1.0f, 0.0f));
    geom->setNormalArray(normals);
    geom->setNormalBinding(osg::Geometry::BIND_OVERALL);

    switch (glmode)
    {
    case osg::PrimitiveSet::POINTS:
    {
        osg::ref_ptr<osg::Point> point = new osg::Point;
        point->setSize(10.0); // 设置点的大小为10个像素
        geom->getOrCreateStateSet()->setAttributeAndModes(point, osg::StateAttribute::ON);
        geom->addPrimitiveSet(new osg::DrawArrays(glmode, 0, vertices->size()));
    }
    break;
    case osg::PrimitiveSet::LINES:
    {
        osg::ref_ptr<osg::LineWidth> zAxisLineWidth = new osg::LineWidth(3.0f);
        geom->getOrCreateStateSet()->setAttributeAndModes(zAxisLineWidth, osg::StateAttribute::ON);
        geom->addPrimitiveSet(new osg::DrawArrays(glmode, 0, vertices->size()));
    }
    break;
    case osg::PrimitiveSet::LINE_STRIP:
    {
        osg::ref_ptr<osg::LineWidth> zAxisLineWidth = new osg::LineWidth(3.0f);
        geom->getOrCreateStateSet()->setAttributeAndModes(zAxisLineWidth, osg::StateAttribute::ON);
        geom->addPrimitiveSet(new osg::DrawArrays(glmode, 0, vertices->size()));
    }
    break;
    case osg::PrimitiveSet::LINE_LOOP:
    {
        osg::ref_ptr<osg::LineWidth> zAxisLineWidth = new osg::LineWidth(3.0f);
        geom->getOrCreateStateSet()->setAttributeAndModes(zAxisLineWidth, osg::StateAttribute::ON);
        geom->addPrimitiveSet(new osg::DrawArrays(glmode, 0, vertices->size()));
    }
    break;
    case osg::PrimitiveSet::TRIANGLES:
    case osg::PrimitiveSet::TRIANGLE_STRIP:
    case osg::PrimitiveSet::TRIANGLE_FAN:
    case osg::PrimitiveSet::QUADS:
    case osg::PrimitiveSet::QUAD_STRIP:
    case osg::PrimitiveSet::POLYGON:
    case osg::PrimitiveSet::LINES_ADJACENCY:
    case osg::PrimitiveSet::LINE_STRIP_ADJACENCY:
    case osg::PrimitiveSet::TRIANGLES_ADJACENCY:
    case osg::PrimitiveSet::TRIANGLE_STRIP_ADJACENCY:
    case osg::PrimitiveSet::PATCHES:
    {
        geom->addPrimitiveSet(new osg::DrawArrays(glmode, 0, vertices->size()));
    }
    break;
    default:
        break;
    }



    geode->addDrawable(geom);

    osg::ref_ptr<osg::StateSet> stateSet = geode->getOrCreateStateSet();

    stateSet->setAttributeAndModes(program.get());
    stateSet->addUniform(transformUniform);

    osg::ref_ptr<osg::MatrixTransform> axisTransform = new osg::MatrixTransform();
    axisTransform->addChild(geode);
    osg::ref_ptr<osg::Switch> pPlaneSwitch = new osg::Switch;
    pPlaneSwitch->addChild(axisTransform);
    geode->setName(name);
    axisTransform->setName(name + "_trans");
    pPlaneSwitch->setName(name + "_switch");

    int modelTypeVal = modelType;
    pPlaneSwitch->setUserValue(DISPLAY_MODEL_TYPE, modelTypeVal);

    DrawFunc::enableNodeMaterial(osg::ref_ptr<osg::Node>(pPlaneSwitch->asNode()), true, osg::Vec4(0.0, 0.0, 0.0, 0.4));
    return pPlaneSwitch;
}

std::tuple<osg::ref_ptr<osg::Node>, osg::ref_ptr<osg::Node>, osg::ref_ptr<osg::Node>> DrawFunc::CreateField(float yawAngle, float yawFlareAngle, float pitchAngle, float pitchFlareAngle)
{
    // 偏航 x
    float _yawAngleStart = yawAngle - yawFlareAngle / 2;
    float _yawAngleEnd = yawAngle + yawFlareAngle / 2;

    // 俯仰 y
    float _pitchAngleStart = pitchAngle - pitchFlareAngle / 2;
    float _pitchAngleEnd = pitchAngle + pitchFlareAngle / 2;

    osg::Vec4 sector = osg::Vec4(1.0f, 0.0f, 1.0f, 1.0f);
    std::string nodetype;

    return CreateSector(_yawAngleStart, _yawAngleEnd, _pitchAngleStart, _pitchAngleEnd, sector, nodetype);
}

/*  @return ����xyz���������ڵ� */
osg::ref_ptr<osg::MatrixTransform> DrawFunc::makeCoordinate(const std::string & coordinateName, const std::string &  coordinateModelName/* = ""*/, const std::string &  coordinateNodeName /*= ""*/, const std::string & nodeName /*= ""*/, float len /*= 1*/, float radius /*= 0.01*/)
{
    // ��������ڵ�
    osg::ref_ptr<osg::MatrixTransform> group = new osg::MatrixTransform();
    group->setName(coordinateName + "_coordinate");

    // ����������ɫ
    osg::Vec4 blue = osg::Vec4(0.0f, 0.0f, 1.0f, 1.0f);
    osg::Vec4 red = osg::Vec4(1.0f, 0.0f, 0.0f, 1.0f);
    osg::Vec4 green = osg::Vec4(0.0f, 1.0f, 0.0f, 1.0f);

    // ������Բ��Ϊ��������

    osg::ref_ptr<osg::Switch> pOriginSwitch = new osg::Switch;


    osg::ref_ptr<osg::Sphere> sphere = new osg::Sphere(osg::Vec3(0, 0, 0), radius*1.2);
    sphere->setName(coordinateName + "_coordinate_center");
    osg::ref_ptr<osg::ShapeDrawable> sphereDrawable = new osg::ShapeDrawable(sphere.get());
    sphereDrawable->setColor(osg::Vec4f(0.0, 0.0, 0.0, 1.0));
    pOriginSwitch->addChild(sphereDrawable);
    int modelTypeVal = E_MODEL_TYPE_TRANS_ORIGIN;
    pOriginSwitch->setUserValue(DISPLAY_MODEL_TYPE, modelTypeVal);

#if 0
	group->addChild(CreateSector(E_MODEL_TYPE_TRANS_XZ_PLANE, coordinateName + "_coordinate_xzFan"));
	group->addChild(CreateSector(E_MODEL_TYPE_TRANS_YZ_PLANE, coordinateName + "_coordinate_yzFan"));
	group->addChild(CreateSector(E_MODEL_TYPE_TRANS_XY_PLANE, coordinateName + "_coordinate_xyFan"));
#endif
    group->addChild(pOriginSwitch);

    QString path = QCoreApplication::applicationDirPath() + QString::fromStdString(fontspath);
    osg::ref_ptr <osgText::Font> m_arialFont = osgText::readFontFile(path.toStdString());

    //pOriginSwitch->addChild(creatArrow(E_MODEL_TYPE_TRANS_X_AXIS, m_arialFont, coordinateName + "_coordinate_xAxis", osg::Matrix::rotate(osg::inDegrees(-90.0), osg::Y_AXIS), "", green, len, radius, 1));
    //pOriginSwitch->addChild(creatArrow(E_MODEL_TYPE_TRANS_Y_AXIS, m_arialFont, coordinateName + "_coordinate_yAxis", osg::Matrix::rotate(osg::inDegrees(-90.0), osg::X_AXIS), "", red, len, radius, 1));
    //pOriginSwitch->addChild(creatArrow(E_MODEL_TYPE_TRANS_Z_AXIS, m_arialFont, coordinateName + "_coordinate_zAxis", osg::Matrix::rotate(osg::inDegrees(-90.0), osg::Z_AXIS), "", blue, len, radius, 1));

    //pOriginSwitch->addChild(creatArrow(E_MODEL_TYPE_TRANS_X_AXIS, m_arialFont, coordinateName + "_coordinate_xAxis", osg::Matrix(), "", green, len, radius, 1));
    //pOriginSwitch->addChild(creatArrow(E_MODEL_TYPE_TRANS_Y_AXIS, m_arialFont, coordinateName + "_coordinate_yAxis", osg::Matrix(), "", red, len, radius, 1));
    //pOriginSwitch->addChild(creatArrow(E_MODEL_TYPE_TRANS_Z_AXIS, m_arialFont, coordinateName + "_coordinate_zAxis", osg::Matrix(), "", blue, len, radius, 1));

    group->setUserValue(DISPLAY_NODE_NAME, nodeName);

    group->setUserValue(DISPLAY_COORDINATE_MODEL_NAME, coordinateModelName);
    group->setUserValue(DISPLAY_COORDINATE_NODE_NAME, coordinateNodeName);

    return group;
}


//�������
osg::ref_ptr<osg::Node> DrawFunc::createGround(osg::ref_ptr<osg::Node> model)
{
    osg::ComputeBoundsVisitor cbbv;
    model->accept(cbbv);
    osg::BoundingBox bb = cbbv.getBoundingBox();

//	osg::ref_ptr<osg::Vec3dArray> vertices = new osg::Vec3dArray;


    float radius = 3 * bb.radius();
    float x_range = bb.xMax() - bb.xMin();
    float y_range = bb.yMax() - bb.yMin();
    float z_range = bb.zMax() - bb.zMin();

    float zoffset = -z_range;

    tagGeodeParams _tagGeodeParams;
    _tagGeodeParams.mode = osg::PrimitiveSet::LINES;
    _tagGeodeParams.lineWidth = 3.0;
    //���춥����Ϣ
    int i;
    int num = 25;
    float rad = radius / num;
    // 	vertices->push_back(osg::Vec3(0.0f, - radius, zoffset));
    // 	vertices->push_back(osg::Vec3(0.0f, radius, zoffset));
    // 	vertices->push_back(osg::Vec3(- radius, 0.0f, zoffset));
    // 	vertices->push_back(osg::Vec3(radius, 0.0f, zoffset));
    for (i = 0; i <= num; i++)
    {
        _tagGeodeParams.vertexes.push_back(osg::Vec3(i * rad, -radius, zoffset));
        _tagGeodeParams.vertexes.push_back(osg::Vec3(i * rad, radius, zoffset));
        _tagGeodeParams.vertexes.push_back(osg::Vec3(-i * rad, -radius, zoffset));
        _tagGeodeParams.vertexes.push_back(osg::Vec3(-i * rad, radius, zoffset));
        _tagGeodeParams.vertexes.push_back(osg::Vec3(-radius, i * rad, zoffset));
        _tagGeodeParams.vertexes.push_back(osg::Vec3(radius, i * rad, zoffset));
        _tagGeodeParams.vertexes.push_back(osg::Vec3(-radius, -i * rad, zoffset));
        _tagGeodeParams.vertexes.push_back(osg::Vec3(radius, -i * rad, zoffset));
    }
    std::vector<osg::Vec3d>::iterator itor = _tagGeodeParams.vertexes.begin();
    while (itor != _tagGeodeParams.vertexes.end())
    {
        osg::Vec3d pt = osg::Vec3d(*itor + osg::Vec3d(bb.center().x(), bb.center().y(), 0.0f));
        *itor = pt;
        itor++;
    }
    _tagGeodeParams.colors.push_back(osg::Vec4(.9f, .9f, .9f, 1.0f));
    _tagGeodeParams.colors.push_back(osg::Vec4(.9f, .9f, .9f, 1.0f));
    _tagGeodeParams.normals.push_back(osg::Vec3(0.0f, 1.0f, 0.0f));
    _tagGeodeParams.drawarrays.push_back(tagGeodeParams::tagDrawArraysParams{osg::PrimitiveSet::LINES, 0, 4});
    _tagGeodeParams.drawarrays.push_back(tagGeodeParams::tagDrawArraysParams{osg::PrimitiveSet::LINES, 4, (UINT32)_tagGeodeParams.vertexes.size() - 4});
    osg::ref_ptr <osg::Geode> ground = createGeode(_tagGeodeParams);
    ground->setNodeMask(0x1);

    osg::ref_ptr<osg::MatrixTransform> pParentTrans = new osg::MatrixTransform;
    pParentTrans->setName(ROOTNODE_TRANS_NAME);
    osg::Matrix matrixTmp = osg::Matrix::identity();
    matrixTmp *= osg::Matrix::rotate(osg::DegreesToRadians(90.0), osg::Z_AXIS);
    pParentTrans->setMatrix(matrixTmp);
    pParentTrans->addChild(ground);

    return pParentTrans;
}


const double PI = acos(-1);
const double EARTH_RADIUS = 6378137.0;

const float LATLON_TO_CM = 1.113195f;


double DrawFunc::longitude_scale(double lat)
{
    auto data_limit = [](double d, double v1, double v2) {
        if (d < v1)
        {
            return v1;
        }
        else if (d > v2)
        {
            return v2;
        }
        else
        {
            return d;
        }
    };
    //    double y;
    //    y=cos(lat/57.3);
    //    if(y<0.01) y=0.01;
    //    return y;

    const double DEG2RAD = 0.01745329251994329576923690768489;
    auto scale = cos(lat * DEG2RAD);
    const double llimit = 0.01000000000;
    const double ulimit = 1.00000000000;
    return data_limit(scale, llimit, ulimit);
}

void DrawFunc::xy2lonlat(double x,
    double y,
    double origin_loni,
    double origin_lati,
    double &loni,
    double &lati)
{
    // dx dy 单位为米 origin_lati、origin_lonti、lati、lonti单位为度
    double dlati = 0.0;
    double dloni = 0.0;

    dlati = x * 100 / LATLON_TO_CM;
    dloni = y * 100 / LATLON_TO_CM / longitude_scale(origin_lati);
    lati = (origin_lati*1.0e7 + dlati) / 1.0e7;
    loni = (origin_loni*1.0e7 + dloni) / 1.0e7;
}

void DrawFunc::lonlat2xy(double loni,
    double lati,
    double origin_loni,
    double origin_lati,
    double &x,
    double &y)
{
    //单位为m
    //    int lati_int=lati*1e7;
    //    int lonti_int=lonti*1e7;
    //    int origin_lonti_int=origin_lonti*1e7;
    //    int origin_lati_int=origin_lati*1e7;
    double lati_int = lati * 1e7;
    double loni_int = loni * 1e7;
    double origin_loni_int = origin_loni * 1e7;
    double origin_lati_int = origin_lati * 1e7;
    x = (lati_int - origin_lati_int) * LATLON_TO_CM / 100.0;
    y = (loni_int - origin_loni_int) * LATLON_TO_CM*longitude_scale(origin_lati) / 100.0;
}

osg::Vec3f DrawFunc::LatLngToSphericalCoordinateSystem(LAT_LNG latlng)
{
    double lat = latlng.lat * (PI / 180);
    double lng = latlng.lng * (PI / 180);

    double x = EARTH_RADIUS * cos(lat)*cos(lng);
    double y = EARTH_RADIUS * cos(lat)*sin(lng);
    double z = EARTH_RADIUS * sin(lat);
    return osg::Vec3f(x, y, z);
}

LAT_LNG DrawFunc::SphericalCoordinateSystemToLatLng(osg::Vec3f pt)
{
    double x = pt.x();
    double y = pt.y();
    double z = pt.z();
    double r = sqrt(x * x + y * y + z * z);
    double lat = asin(z / r) * 180 / PI;
    double lng = atan2(y, x) * 180 / PI;
    return LAT_LNG{ lat,lng };
}

#if 1
osg::ref_ptr<osg::Node> DrawFunc::createGroundGrid(int size , int inum )
{
//    int size = 4000;
#if 1
    float xMin = -size / 2;
    float xMax = size / 2;
    float yMin = -size / 2;
    float yMax = size / 2;
    float zMin = -size / 2;
    float zMax = size / 2;
#else

    float xMin = 0;
    float xMax = size;
    float yMin = 0;
    float yMax = size;
    float zMin = 0;
    float zMax = size;
#endif

    float x_range = xMax - xMin;
    float y_range = yMax - yMin;
    float z_range = zMax - zMin;

////    int inum = size;
//    int inum = 40;
    int rows = inum;
    int cols = inum;
    float x_Increment = x_range / rows;
    float y_Increment = y_range / cols;
    float x_val = 0.0;
    float y_val = 0.0;

    tagGeodeParams _tagGeodeParams;
    _tagGeodeParams.mode = osg::PrimitiveSet::LINES;
    _tagGeodeParams.lineWidth = 3.0;
    for (int i = 0; i < rows; i++)
    {
        x_val = xMin + i * x_Increment;
        for (int j = 0; j < cols; j++)
        {
            y_val = yMin + j * y_Increment;
            _tagGeodeParams.vertexes.push_back(osg::Vec3f(x_val, y_val, 0));
            _tagGeodeParams.colors.push_back(ground_color);
        }
    }


    // 创建顶点索引
    tagGeodeParams::tagDrawIndicesParams _tagDrawIndicesParams;
    _tagDrawIndicesParams.mode = osg::PrimitiveSet::LINES;
    for (int i = 0; i < rows; i++)
    {
        if (i == rows / 2)
        {
            continue;
        }
        int y_start = i * cols + 0;
        int y_end = i * cols + (cols - 1);
        _tagDrawIndicesParams.indices.push_back(y_start);
        _tagDrawIndicesParams.indices.push_back(y_end);
    }

    for (int j = 0; j < cols; j++) {
        if (j == cols / 2)
        {
            continue;
        }
        int x_start = j;
        int x_end = (rows - 1) * cols + j;
        _tagDrawIndicesParams.indices.push_back(x_start);
        _tagDrawIndicesParams.indices.push_back(x_end);
    }

    // x axis
    _tagGeodeParams.vertexes.push_back(osg::Vec3f(xMin, 0, 0));
    _tagGeodeParams.colors.push_back(x_axis_color);
    _tagDrawIndicesParams.indices.push_back(_tagGeodeParams.vertexes.size() - 1);

    _tagGeodeParams.vertexes.push_back(osg::Vec3f(xMax + 1, 0, 0));
    _tagGeodeParams.colors.push_back(x_axis_color);
    _tagDrawIndicesParams.indices.push_back(_tagGeodeParams.vertexes.size() - 1);

    // y axis
    _tagGeodeParams.vertexes.push_back(osg::Vec3f(0, yMin, 0));
    _tagGeodeParams.colors.push_back(y_axis_color);
    _tagDrawIndicesParams.indices.push_back(_tagGeodeParams.vertexes.size() - 1);

    _tagGeodeParams.vertexes.push_back(osg::Vec3f(0, yMax + 1, 0));
    _tagGeodeParams.colors.push_back(y_axis_color);
    _tagDrawIndicesParams.indices.push_back(_tagGeodeParams.vertexes.size() - 1);

    // z axis
    _tagGeodeParams.vertexes.push_back(osg::Vec3f(0, 0, zMin - 1));
    _tagGeodeParams.colors.push_back(z_axis_color);
    _tagDrawIndicesParams.indices.push_back(_tagGeodeParams.vertexes.size() - 1);

    _tagGeodeParams.vertexes.push_back(osg::Vec3f(0, 0, zMax + 1));
    _tagGeodeParams.colors.push_back(z_axis_color);
    _tagDrawIndicesParams.indices.push_back(_tagGeodeParams.vertexes.size() - 1);

    _tagGeodeParams.normals.push_back(osg::Vec3(0.0f, 1.0f, 0.0f));
    _tagGeodeParams.drawindices.push_back(std::move(_tagDrawIndicesParams));
    osg::ref_ptr <osg::Geode> ground = createGeode(_tagGeodeParams);
    ground->setNodeMask(0x1);
    osg::ref_ptr<osg::MatrixTransform> pParentTrans = new osg::MatrixTransform;
    pParentTrans->setName(ROOTNODE_TRANS_NAME);
#if 1
    osg::Matrix matrixTmp = osg::Matrix::identity();
    matrixTmp *= osg::Matrix::rotate(osg::DegreesToRadians(90.0), osg::Z_AXIS);
    pParentTrans->setMatrix(matrixTmp);
#endif
    pParentTrans->addChild(ground);
    return pParentTrans;
}
#else

osg::ref_ptr<osg::Node> DrawFunc::createGroundGrid(int size , int inum )
{
//    int size = 4000;
#if 1
    float xMin = -size / 2;
    float xMax = size / 2;
    float yMin = -size / 2;
    float yMax = size / 2;
    float zMin = -size / 2;
    float zMax = size / 2;
#else

    float xMin = 0;
    float xMax = size;
    float yMin = 0;
    float yMax = size;
    float zMin = 0;
    float zMax = size;
#endif

    float x_range = xMax - xMin;
    float y_range = yMax - yMin;
    float z_range = zMax - zMin;

    ////    int inum = size;
    //    int inum = 40;
    int rows = inum;
    int cols = inum;
    float x_Increment = x_range / rows;
    float y_Increment = y_range / cols;
    float x_val = 0.0;
    float y_val = 0.0;

    osg::ref_ptr<osg::Vec3Array> vertices = new osg::Vec3Array;
    osg::ref_ptr < osg::Vec4Array> colors = new osg::Vec4Array;

    for (int i = 0; i < rows; i++)
    {
        x_val = xMin + i * x_Increment;
        for (int j = 0; j < cols; j++)
        {
            y_val = yMin + j * y_Increment;
            vertices->push_back(osg::Vec3f(x_val, y_val, 0));
            colors->push_back(ground_color);
        }
    }


    // 创建顶点索引
    osg::ref_ptr<osg::DrawElementsUInt> indices = new osg::DrawElementsUInt(GL_LINES);
    for (int i = 0; i < rows; i++) {
        if (i == rows / 2)
        {
            continue;
        }
        int y_start = i * cols + 0;
        int y_end = i * cols + (cols - 1);
        indices->push_back(y_start);
        indices->push_back(y_end);
    }

    for (int j = 0; j < cols; j++) {
        if (j == cols / 2)
        {
            continue;
        }
        int x_start = j;
        int x_end = (rows - 1) * cols + j;
        indices->push_back(x_start);
        indices->push_back(x_end);
    }

    // x axis
    vertices->push_back(osg::Vec3f(xMin, 0, 0));
    colors->push_back(x_axis_color);
    indices->push_back(vertices->size() - 1);

    vertices->push_back(osg::Vec3f(xMax + 1, 0, 0));
    colors->push_back(x_axis_color);
    indices->push_back(vertices->size() - 1);

    // y axis
    vertices->push_back(osg::Vec3f(0, yMin, 0));
    colors->push_back(y_axis_color);
    indices->push_back(vertices->size() - 1);

    vertices->push_back(osg::Vec3f(0, yMax + 1, 0));
    colors->push_back(y_axis_color);
    indices->push_back(vertices->size() - 1);

    // z axis
    vertices->push_back(osg::Vec3f(0, 0, zMin - 1));
    colors->push_back(z_axis_color);
    indices->push_back(vertices->size() - 1);

    vertices->push_back(osg::Vec3f(0, 0, zMax + 1));
    colors->push_back(z_axis_color);
    indices->push_back(vertices->size() - 1);

    osg::ref_ptr <osg::Geode> ground = new osg::Geode;
    osg::ref_ptr <osg::Geometry> geom = new osg::Geometry;
    geom->setVertexArray(vertices);

    geom->setColorArray(colors);
    geom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);

    osg::ref_ptr < osg::Vec3Array> normals = new osg::Vec3Array;
    normals->push_back(osg::Vec3(0.0f, 1.0f, 0.0f));
    geom->setNormalArray(normals);
    geom->setNormalBinding(osg::Geometry::BIND_OVERALL);


    osg::ref_ptr<osg::LineWidth> zAxisLineWidth = new osg::LineWidth(3.0f);
    geom->getOrCreateStateSet()->setAttributeAndModes(zAxisLineWidth, osg::StateAttribute::ON);



    // 设置顶点索引
    geom->addPrimitiveSet(indices);

    //osg::ref_ptr<osg::Point> point = new osg::Point;
    //point->setSize(10.0); // 设置点的大小为10个像素
    //geom->getOrCreateStateSet()->setAttributeAndModes(point, osg::StateAttribute::ON);
    //geom->addPrimitiveSet(new osg::DrawArrays(GL_POINTS, 0, vertices->size()));

    //geom->addPrimitiveSet(new osg::DrawArrays(osg::PrimitiveSet::LINES, 0, vertices->size()));
    ground->addDrawable(geom);
    osg::ref_ptr <osg::StateSet> state = new osg::StateSet;
    state->setMode(GL_LIGHTING, osg::StateAttribute::OFF);
    state->setAttributeAndModes(new osg::PolygonOffset(1.0f, 1.0f), osg::StateAttribute::ON);
    state->setMode(GL_LINE_SMOOTH, osg::StateAttribute::ON);

    osg::ref_ptr<osg::CullFace> cullface = new osg::CullFace(osg::CullFace::BACK);
    state->setAttribute(cullface.get());
    state->setMode(GL_CULL_FACE, osg::StateAttribute::ON);

    ground->setStateSet(state);
    ground->setNodeMask(0x1);
    osg::ref_ptr<osg::MatrixTransform> pParentTrans = new osg::MatrixTransform;
    pParentTrans->setName(ROOTNODE_TRANS_NAME);
#if 1
    osg::Matrix matrixTmp = osg::Matrix::identity();
    matrixTmp *= osg::Matrix::rotate(osg::DegreesToRadians(90.0), osg::Z_AXIS);
    pParentTrans->setMatrix(matrixTmp);
#endif
    pParentTrans->addChild(ground);
    return pParentTrans;
}
#endif

osg::ref_ptr<osg::Node> DrawFunc::createBoundingBox(osg::ref_ptr<osg::Node> model)
{
    osg::Matrix matrixTmp;
    if (model->getNumParents() > 0)
    {
        //if (model->asTransform() && model->asTransform()->asMatrixTransform())
        //{
        //	osg::ref_ptr<osg::MatrixTransform> pNodeMatrixTrans = model->asTransform()->asMatrixTransform();
        //	matrixTmp *= osg::Matrix::translate(pNodeMatrixTrans->getMatrix().getTrans());
        //	matrixTmp *= osg::Matrix::scale(pNodeMatrixTrans->getMatrix().getScale());
        //}
        getRecursionMatrix(model->getParent(0), matrixTmp);
    }

    osg::ComputeBoundsVisitor cbbv;
    model->accept(cbbv);

    osg::BoundingBox bb = cbbv.getBoundingBox();

    float radius = bb.radius();
    float x_range = bb.xMax() - bb.xMin();
    float y_range = bb.yMax() - bb.yMin();
    float z_range = bb.zMax() - bb.zMin();

    osg::ref_ptr<osg::Box> boundingBoxShape = new osg::Box(bb.center(), x_range, y_range, z_range);
    osg::ref_ptr<osg::ShapeDrawable> boundingBoxDrawable = new osg::ShapeDrawable(boundingBoxShape);

    // ���ð�Χ�е���ɫ
    boundingBoxDrawable->setColor(osg::Vec4(1.0, 1.0, 0.0, 0.1));
    boundingBoxDrawable->getOrCreateStateSet()->setMode(GL_POLYGON_OFFSET_FILL, osg::StateAttribute::OFF);
    boundingBoxDrawable->getOrCreateStateSet()->setMode(GL_POLYGON_OFFSET_LINE, osg::StateAttribute::ON);
    boundingBoxDrawable->getOrCreateStateSet()->setAttributeAndModes(new osg::PolygonMode(osg::PolygonMode::FRONT_AND_BACK, osg::PolygonMode::LINE));
    // ����һ���µļ��νڵ����ڰ�Χ��
    osg::ref_ptr<osg::Geode> boundingBoxGeode = new osg::Geode();
    boundingBoxGeode->addDrawable(boundingBoxDrawable);

    osg::ref_ptr <osg::StateSet> state = new osg::StateSet;
    state->setMode(GL_LIGHTING, osg::StateAttribute::OFF);
    state->setAttributeAndModes(new osg::PolygonOffset(1.0f, 1.0f), osg::StateAttribute::ON);
    state->setMode(GL_LINE_SMOOTH, osg::StateAttribute::ON);

    osg::ref_ptr<osg::CullFace> cullface = new osg::CullFace(osg::CullFace::BACK);
    state->setAttribute(cullface.get());
    state->setMode(GL_CULL_FACE, osg::StateAttribute::ON);

    boundingBoxGeode->setStateSet(state);
    boundingBoxGeode->setNodeMask(0x1);
    osg::ref_ptr<osg::MatrixTransform> pParentTrans = new osg::MatrixTransform;
    pParentTrans->setName(ROOTNODE_TRANS_NAME);
    pParentTrans->setMatrix(matrixTmp);
    pParentTrans->addChild(boundingBoxGeode);


    return pParentTrans;
}


//����һ������
osg::ref_ptr<osg::Node> DrawFunc::createLight2(ENUM_LIGHT_POS lightPosType, int num, osg::ref_ptr<osg::StateSet> stateset, osg::ref_ptr<osg::Node> model)
{
    osg::ComputeBoundsVisitor cbbv;
    model->accept(cbbv);
    osg::BoundingBox bb = cbbv.getBoundingBox();

    osg::Vec4 lightpos;
    osg::Vec3 direction;
    switch (lightPosType)
    {
    case ENUM_LIGHT_POS_X_LEFT:
    {
        lightpos.set(bb.xMax() + bb.radius()*2.0f, bb.center().y(), bb.center().z(), 1.0f);
        direction = -osg::X_AXIS;
    }break;
    case ENUM_LIGHT_POS_X_RIGHT:
    {
        lightpos.set(bb.xMin() - bb.radius()*2.0f, bb.center().y(), bb.center().z(), 1.0f);
        direction = osg::X_AXIS;
    }break;

    case ENUM_LIGHT_POS_Y_LEFT:
    {
        lightpos.set(bb.center().x(), bb.yMax() + bb.radius()*2.0f, bb.center().z(), 1.0f);
        direction = -osg::Y_AXIS;
    }break;
    case ENUM_LIGHT_POS_Y_RIGHT:
    {
        lightpos.set(bb.center().x(), bb.yMin() - bb.radius()*2.0f, bb.center().z(), 1.0f);
        direction = osg::Y_AXIS;
    }break;
    case ENUM_LIGHT_POS_Z_LEFT:
    {
        lightpos.set(bb.center().x(), bb.center().y(), bb.zMax() + bb.radius()*2.0f, 1.0f);
        direction = -osg::Z_AXIS;
    }break;
    case ENUM_LIGHT_POS_Z_RIGHT:
    {
        lightpos.set(bb.center().x(), bb.center().y(), bb.zMin() - bb.radius()*2.0f, 1.0f);
        direction = osg::Z_AXIS;
    }break;
    default:
        break;
    }


    //��������
    stateset->setMode(num, osg::StateAttribute::ON);

    //����һ��Light����
    osg::ref_ptr<osg::Light> light = new osg::Light();
    light->setLightNum(num - GL_LIGHT0);
    //���÷���
    light->setDirection(direction);
    //����λ��
    light->setPosition(lightpos);
    //���û��������ɫ
    light->setAmbient(osg::Vec4(0.01f, 0.01f, 0.01f, 0.1f));
    //����ɢ������ɫ
    light->setDiffuse(osg::Vec4(0.5f, 0.5f, 0.5f, 0.1f));

    //���淴����ɫ
    light->setSpecular(osg::Vec4d(0.1f, 0.1f, 0.1f, 0.1f));
    //���ú�˥��ָ��
    light->setConstantAttenuation(1.f);
    //��������˥��ָ��
    light->setLinearAttenuation(0.f);
    //���ö��η�˥��ָ��
    light->setQuadraticAttenuation(0.f);

    osg::ref_ptr<osg::LightSource> lightSource = new osg::LightSource();
    lightSource->setLight(light.get());
    return lightSource.get();
}

osg::Camera* DrawFunc::createHUDBg(std::string imagePath) {
    osg::ref_ptr<osg::Camera>camera = new osg::Camera;
    camera->setProjectionMatrixAsOrtho2D(0, 1920, 0, 1080);
    camera->setReferenceFrame(osg::Transform::ABSOLUTE_RF);
    camera->setRenderOrder(osg::Camera::PRE_RENDER);
    camera->setViewport(0, 0, 1920, 1080);
    camera->setClearMask(GL_DEPTH_BUFFER_BIT);
    camera->setAllowEventFocus(false);
    camera->setViewMatrix(osg::Matrix::identity());

    osg::ref_ptr<osg::Geode>geode = new osg::Geode;
    geode->getOrCreateStateSet()->setMode(GL_LIGHTING, osg::StateAttribute::OFF);


    tagGeodeParams _tagGeodeParams;
    _tagGeodeParams.mode = (osg::PrimitiveSet::Mode)osg::PrimitiveSet::QUADS;
    _tagGeodeParams.vertexes.push_back(osg::Vec3(0, 0, 0));
    _tagGeodeParams.vertexes.push_back(osg::Vec3(1920, 0, 0));
    _tagGeodeParams.vertexes.push_back(osg::Vec3(1920, 1080, 0));
    _tagGeodeParams.vertexes.push_back(osg::Vec3(0, 1080, 0));

    _tagGeodeParams.texcoord.push_back(osg::Vec2(0, 0));
    _tagGeodeParams.texcoord.push_back(osg::Vec2(1, 0));
    _tagGeodeParams.texcoord.push_back(osg::Vec2(1, 1));
    _tagGeodeParams.texcoord.push_back(osg::Vec2(0, 1));
    osg::ref_ptr<osg::Geometry>gm = createGeometry(_tagGeodeParams);

    osg::ref_ptr<osg::Image>image = osgDB::readImageFile(imagePath);
    if (!image.valid())
    {
        return camera.release();
    }
    osg::Texture2D* t2d = new osg::Texture2D;
    t2d->setImage(0, image);


    gm->getOrCreateStateSet()->setTextureAttributeAndModes(0, t2d, osg::StateAttribute::ON);
    geode->addDrawable(gm);
    camera->addChild(geode);
    return camera.release();
}

//读取立方图
osg::ref_ptr<osg::TextureCubeMap> DrawFunc::readCubeMap(const std::string& imgpath)
{
    osg::ref_ptr<osg::TextureCubeMap> cubemap = new osg::TextureCubeMap;

//    osg::ref_ptr<osg::Image> imagePosX = osgDB::readImageFile(imgpath+"/skybox/dark/px.png");
//    osg::ref_ptr<osg::Image> imageNegX = osgDB::readImageFile(imgpath+"/skybox/dark/nx.png");
//    osg::ref_ptr<osg::Image> imagePosY = osgDB::readImageFile(imgpath+"/skybox/dark/py.png");
//    osg::ref_ptr<osg::Image> imageNegY = osgDB::readImageFile(imgpath+"/skybox/dark/ny.png");
//    osg::ref_ptr<osg::Image> imagePosZ = osgDB::readImageFile(imgpath+"/skybox/dark/pz.png");
//    osg::ref_ptr<osg::Image> imageNegZ = osgDB::readImageFile(imgpath+"/skybox/dark/nz.png");

//    osg::ref_ptr<osg::Image> imagePosX = osgDB::readImageFile(imgpath+"/skybox/dark/right.png");
//    osg::ref_ptr<osg::Image> imageNegX = osgDB::readImageFile(imgpath+"/skybox/dark/left.png");
//    osg::ref_ptr<osg::Image> imagePosY = osgDB::readImageFile(imgpath+"/skybox/dark/top.png");
//    osg::ref_ptr<osg::Image> imageNegY = osgDB::readImageFile(imgpath+"/skybox/dark/bottom.png");
//    osg::ref_ptr<osg::Image> imagePosZ = osgDB::readImageFile(imgpath+"/skybox/dark/back.png");
//    osg::ref_ptr<osg::Image> imageNegZ = osgDB::readImageFile(imgpath+"/skybox/dark/front.png");

    osg::ref_ptr<osg::Image> imagePosX = osgDB::readImageFile(imgpath+"/skybox/PositiveX.png");
    osg::ref_ptr<osg::Image> imageNegX = osgDB::readImageFile(imgpath+"/skybox/NegativeX.png");
    osg::ref_ptr<osg::Image> imagePosY = osgDB::readImageFile(imgpath+"/skybox/PositiveY.png");
    osg::ref_ptr<osg::Image> imageNegY = osgDB::readImageFile(imgpath+"/skybox/NegativeY.png");
    osg::ref_ptr<osg::Image> imagePosZ = osgDB::readImageFile(imgpath+"/skybox/PositiveZ.png");
    osg::ref_ptr<osg::Image> imageNegZ = osgDB::readImageFile(imgpath+"/skybox/NegativeZ.png");

    if (imagePosX.get() && imageNegX.get() && imagePosY.get() && imageNegY.get() && imagePosZ.get() && imageNegZ.get())
    {
        //设置立方图的六个面的贴图
        cubemap->setImage(osg::TextureCubeMap::POSITIVE_X, imagePosX.get());
        cubemap->setImage(osg::TextureCubeMap::NEGATIVE_X, imageNegX.get());
        cubemap->setImage(osg::TextureCubeMap::POSITIVE_Y, imagePosY.get());
        cubemap->setImage(osg::TextureCubeMap::NEGATIVE_Y, imageNegY.get());
        cubemap->setImage(osg::TextureCubeMap::POSITIVE_Z, imagePosZ.get());
        cubemap->setImage(osg::TextureCubeMap::NEGATIVE_Z, imageNegZ.get());

        //设置纹理环绕模式
        cubemap->setWrap(osg::Texture::WRAP_S, osg::Texture::CLAMP_TO_EDGE);
        cubemap->setWrap(osg::Texture::WRAP_T, osg::Texture::CLAMP_TO_EDGE);
        cubemap->setWrap(osg::Texture::WRAP_R, osg::Texture::CLAMP_TO_EDGE);

        //设置滤波：线形和mipmap
//        cubemap->setFilter(osg::Texture::MIN_FILTER, osg::Texture::LINEAR_MIPMAP_LINEAR);
        cubemap->setFilter(osg::Texture::MIN_FILTER, osg::Texture::LINEAR);
        cubemap->setFilter(osg::Texture::MAG_FILTER, osg::Texture::LINEAR);
    }

    return cubemap.get();
}


#define SKYBOX_SIZE ((1000000.0)*10/**USING_SCALE_1000/1000.0f*/)
#if 0
//创建天空盒
osg::ref_ptr<osg::Node> DrawFunc::createSkyBox(const std::string& imgpath)
{
    osg::ref_ptr<osg::StateSet> stateset = new osg::StateSet();

    //设置纹理映射方式，指定为替代方式，即纹理中的颜色代替原来的颜色
    osg::ref_ptr<osg::TexEnv> te = new osg::TexEnv;
    te->setMode(osg::TexEnv::REPLACE);
    stateset->setTextureAttributeAndModes(0, te.get(), osg::StateAttribute::ON| osg::StateAttribute::OVERRIDE);

    //自动生成纹理坐标，反射方式(REFLECTION_MAP)
    /*
    NORMAL_MAP　标准模式－立方图纹理
    REFLECTION_MAP　反射模式－球体纹理
    SPHERE_MAP　球体模型－球体纹理
    */
    osg::ref_ptr<osg::TexGen> tg = new osg::TexGen;
    tg->setMode(osg::TexGen::NORMAL_MAP);
    stateset->setTextureAttributeAndModes(0, tg.get(), osg::StateAttribute::ON| osg::StateAttribute::OVERRIDE);

    //设置纹理矩阵
    osg::ref_ptr<osg::TexMat> tm = new osg::TexMat;
    stateset->setTextureAttribute(0, tm.get());


    //设置立方图纹理
    osg::ref_ptr<osg::TextureCubeMap> skymap = readCubeMap(imgpath);
    stateset->setTextureAttributeAndModes(0, skymap.get(), osg::StateAttribute::ON| osg::StateAttribute::OVERRIDE);

    stateset->setMode( GL_LIGHTING, osg::StateAttribute::OFF );
    stateset->setMode( GL_CULL_FACE, osg::StateAttribute::OFF );

    //将深度设置为远平面
    osg::ref_ptr<osg::Depth> depth = new osg::Depth;
    depth->setFunction(osg::Depth::ALWAYS);
    depth->setRange(SKYBOX_SIZE,SKYBOX_SIZE);//远平面
    stateset->setAttributeAndModes(depth, osg::StateAttribute::ON | osg::StateAttribute::OVERRIDE);

    //设置渲染顺序为-1，先渲染
    stateset->setRenderBinDetails(-1,"RenderBin");

    osg::ref_ptr<osg::Drawable> drawable = new osg::ShapeDrawable(new osg::Sphere(osg::Vec3(0.0f,0.0f,0.0f),SKYBOX_SIZE));

    //把球体加入到叶节点
    osg::ref_ptr<osg::Geode> geode = new osg::Geode;
    geode->setCullingActive(false);
    geode->setStateSet( stateset.get());
    geode->addDrawable(drawable.get());

    //设置变换
    osg::ref_ptr<osg::Transform> transform = new MoveEarthSkyWithEyePointTransform();
    transform->setCullingActive(false);
    transform->addChild(geode.get());

    osg::ref_ptr<osg::ClearNode> clearNode = new osg::ClearNode;
    clearNode->setCullCallback(new TexMatCallback(*tm));
    clearNode->addChild(transform.get());

    return clearNode.get();
}
#else
// 创建球形天空盒
osg::ref_ptr<osg::Node> DrawFunc::createSkyBox(const std::string& imgpath)
{
    osg::ref_ptr<osg::StateSet> stateset = new osg::StateSet();
    osg::ref_ptr<osg::TexEnv> te = new osg::TexEnv;
    te->setMode(osg::TexEnv::REPLACE);
    stateset->setTextureAttributeAndModes(0, te.get(), osg::StateAttribute::ON | osg::StateAttribute::OVERRIDE);
    osg::ref_ptr<osg::TexGen> tg = new osg::TexGen;
    tg->setMode(osg::TexGen::NORMAL_MAP); // 设置为球体纹理
    stateset->setTextureAttributeAndModes(0, tg.get(), osg::StateAttribute::ON | osg::StateAttribute::OVERRIDE);
    osg::ref_ptr<osg::TexMat> tm = new osg::TexMat;
    stateset->setTextureAttribute(0, tm.get());
    osg::ref_ptr<osg::TextureCubeMap> skymap = readCubeMap(imgpath);
    stateset->setTextureAttributeAndModes(0, skymap.get(), osg::StateAttribute::ON | osg::StateAttribute::OVERRIDE);
    stateset->setMode(GL_LIGHTING, osg::StateAttribute::OFF);
    stateset->setMode(GL_CULL_FACE, osg::StateAttribute::OFF);
    osg::ref_ptr<osg::Depth> depth = new osg::Depth;
    depth->setFunction(osg::Depth::ALWAYS);
    depth->setRange(SKYBOX_SIZE, SKYBOX_SIZE);
    stateset->setAttributeAndModes(depth, osg::StateAttribute::ON | osg::StateAttribute::OVERRIDE);
    stateset->setRenderBinDetails(-1, "RenderBin");
    osg::ref_ptr<osg::Drawable> drawable = new osg::ShapeDrawable(new osg::Sphere(osg::Vec3(0.0f, 0.0f, 0.0f), SKYBOX_SIZE));
    osg::ref_ptr<osg::Geode> geode = new osg::Geode;
    geode->setCullingActive(false);
    geode->setStateSet(stateset.get());
    geode->addDrawable(drawable.get());
    osg::ref_ptr<osg::Transform> transform = new MoveEarthSkyWithEyePointTransform();
    transform->setCullingActive(false);
    transform->addChild(geode.get());
    osg::ref_ptr<osg::ClearNode> clearnode = new osg::ClearNode;
    clearnode->setCullCallback(new TexMatCallback(*tm));
    clearnode->addChild(transform.get());
    return clearnode.get();
}
#endif
void DrawFunc::createBg(osg::Camera *pCamera, const std::string &imagePath)
{
    osg::ref_ptr<osg::Texture2D> texture = new osg::Texture2D;

//    QString nodepath = QCoreApplication::applicationDirPath() + QString::fromStdString("/res/osgearth/Star/bk.jpg");
//    osg::ref_ptr<osg::Image> image = osgDB::readImageFile(nodepath.toStdString());
    osg::ref_ptr<osg::Image> image = osgDB::readImageFile(imagePath);
    texture->setImage( image.get() );

    osg::ref_ptr<osg::Drawable> quad = osg::createTexturedQuadGeometry(osg::Vec3(), osg::Vec3(1.0f, 0.0f, 0.0f), osg::Vec3(0.0f, 1.0f, 0.0f) );
    quad->getOrCreateStateSet()->setTextureAttributeAndModes( 0,texture.get());

    osg::ref_ptr<osg::Geode> geode = new osg::Geode;
    geode->addDrawable( quad.get() );

    pCamera->setClearMask( 0 );
    pCamera->setCullingActive( false );
    pCamera->setAllowEventFocus( false );
    pCamera->setReferenceFrame( osg::Transform::ABSOLUTE_RF );
    pCamera->setRenderOrder( osg::Camera::POST_RENDER );
    pCamera->setProjectionMatrix( osg::Matrix::ortho2D(0.0, 1.0, 0.0, 1.0) );
    pCamera->addChild( geode.get() );

    osg::StateSet* ss = pCamera->getOrCreateStateSet();
    ss->setMode( GL_LIGHTING, osg::StateAttribute::OFF );
    ss->setAttributeAndModes( new osg::Depth(osg::Depth::LEQUAL, 1.0, 1.0) );
}

bool DrawFunc::getCoordinateInfo(osg::ref_ptr<osg::Switch> switchParentNode, std::string &  axisTargetNodeName, std::string &  axisCoordinateModelName, std::string &  axisCoordinateNodeName)
{
    if (switchParentNode)
    {
        osg::ref_ptr<osg::Group> axisParent = switchParentNode->getParent(0)->getParent(0)->asGroup();
        axisParent->getUserValue(DISPLAY_NODE_NAME, axisTargetNodeName);
        axisParent->getUserValue(DISPLAY_COORDINATE_MODEL_NAME, axisCoordinateModelName);
        axisParent->getUserValue(DISPLAY_COORDINATE_NODE_NAME, axisCoordinateNodeName);

        return true;
    }
    return false;
}


#define UTF8_CODE
std::string DrawFunc::getNodeName(osg::Node* node)
{
#ifdef UTF8_CODE
    QString nodeNameTmp = QString::fromUtf8(node->getName().c_str());
    std::string nodeName = nodeNameTmp.toUtf8().toStdString();
#else
    QString nodeNameTmp = QString::fromLocal8Bit(node->getName().c_str());
    std::string nodeName = nodeNameTmp.toLocal8Bit().toStdString();
#endif
    return nodeName;
}


std::string DrawFunc::getModelName(osg::Node* node)
{
    std::string modelname;
    if (node)
    {
        node->getUserValue(DISPLAY_MODEL_NAME, modelname);
    }
    return modelname;
}

uint64_t DrawFunc::getModelId(osg::Node *node)
{
    std::string id;
    if (node)
    {
        node->getUserValue(DISPLAY_MODEL_ID, id);
    }
    return QString::fromStdString(id).toULongLong();
}


uint64_t DrawFunc::getInstanceId(osg::Node* node)
{
    std::string id;
    if (node)
    {
        node->getUserValue(DISPLAY_INSTANCE_ID, id);
    }
    return QString::fromStdString(id).toULongLong();
}

QString DrawFunc::getfromStdStringName(const std::string& str)
{
#ifdef UTF8_CODE
    return QString::fromUtf8(str.c_str());
#else
    return QString::fromLocal8Bit(str.c_str());
#endif
}

std::string DrawFunc::gettoStdStringName(const QString& str)
{
#ifdef UTF8_CODE
    return str.toUtf8().toStdString();
#else
    return str.toLocal8Bit().toStdString();
#endif

}


glm::quat DrawFunc::getquat(const glm::vec3& eulerAngles)
{
    // ��ŷ����ת��Ϊ��Ԫ��
    glm::quat quaternion = glm::quat(eulerAngles);
    return quaternion;
}

glm::vec3 DrawFunc::geteulerAngles(const glm::quat& quat)
{
    // ����Ԫ��ת��Ϊŷ����
    glm::vec3 eulerAngles = glm::eulerAngles(quat);
    return eulerAngles;
}


osg::ref_ptr<osg::Switch> DrawFunc::creatFieldLineArrow(E_MODEL_TYPE modelType, float ywaeularangle, float pitcheularangle, const std::string& name, const std::string& showText /*= ""*/, osg::Vec4 color /*= osg::Vec4(0.0f, 1.0f, 0.0f, 1.0f)*/, float len /*= 100*/, float radius /*= 10*/, float DescSize /*= 3*/, bool bTransparent /*= false*/)
{
    osg::ref_ptr<osg::MatrixTransform> axisTransformAll = new osg::MatrixTransform();
    osg::ref_ptr<osg::MatrixTransform> axisTransformCylinder = new osg::MatrixTransform();
    osg::ref_ptr<osg::MatrixTransform> axisTransformCone = new osg::MatrixTransform();

    osg::Vec3f pos;
    osg::Vec4 colorTmp = color;
    osg::Matrix cylinderMatrix = osg::Matrix::identity();
    osg::Matrix cylinderCone = osg::Matrix::identity();

    pos = osg::Vec3f(len, 0.0, 0.0);
    colorTmp = osg::Vec4(1.0, 0.0, 0.0, 1.0);
    cylinderMatrix *= osg::Matrix::rotate(osg::inDegrees(90.0), osg::Y_AXIS);
    cylinderMatrix *= osg::Matrix::translate(osg::Vec3f(len / 2, 0.0, 0.0));
    cylinderCone *= osg::Matrix::rotate(osg::inDegrees(90.0), osg::Y_AXIS);
    cylinderCone *= osg::Matrix::translate(pos);

    axisTransformCylinder->setMatrix(cylinderMatrix);
    axisTransformCone->setMatrix(cylinderCone);

    osg::ref_ptr<osg::TessellationHints> hits = new osg::TessellationHints;
    hits->setDetailRatio(10.0f);
    osg::ref_ptr<osg::Cylinder> cylinder = new osg::Cylinder(osg::Vec3f(0.0, 0.0, 0.0), radius / 2, len);
    osg::ref_ptr<osg::Cone> cone = new osg::Cone(osg::Vec3f(0.0, 0.0, 0.0), radius, radius * 4);
    osg::ref_ptr<osg::ShapeDrawable> cylinderDrawable = new osg::ShapeDrawable(cylinder.get());
    cylinderDrawable->setName(name + "_cylinderDrawable");
    osg::ref_ptr<osg::ShapeDrawable> coneDrawable = new osg::ShapeDrawable(cone.get());
    coneDrawable->setName(name + "_coneDrawable");

    cylinderDrawable->setTessellationHints(hits);   // ���þ�ϸ��
    coneDrawable->setTessellationHints(hits);

    cylinderDrawable->setColor(color);
    coneDrawable->setColor(color);

    axisTransformCylinder->addChild(cylinderDrawable);
    axisTransformCone->addChild(coneDrawable);

    osg::ref_ptr<osg::Group> axisgroup = new osg::Group();
    axisgroup->addChild(axisTransformCylinder);
    axisgroup->addChild(axisTransformCone);

    if (showText.length() > 0)
    {
        osg::ref_ptr<osg::Switch> pTextSwitch = creatText(modelType, name, showText, colorTmp,DescSize, pos, true, osg::Vec4(0.0f, 1.0f, 0.0f, 1.0f), 0.07f, false,false, bTransparent);
        axisgroup->addChild(pTextSwitch);
    }
    axisTransformAll->addChild(axisgroup);

    //根据欧拉角计算四元数
    auto quat = DrawFunc::getquat(glm::vec3(osg::DegreesToRadians(0.0), osg::DegreesToRadians(-pitcheularangle), osg::DegreesToRadians(ywaeularangle)));
    auto osgquat = osg::Quat(quat.x, quat.y, quat.z, quat.w);
    osg::Matrix matrixTmp = osg::Matrix::rotate(osgquat);

    //osg::Matrix transmatrix = osg::Matrix::rotate(osg::inDegrees(-45.0), osg::Y_AXIS);
    //transmatrix *= osg::Matrix::rotate(osg::inDegrees(45.0), osg::Z_AXIS);

    axisTransformAll->setMatrix(matrixTmp);
    osg::ref_ptr<osg::Switch> pArrowSwitch = new osg::Switch;
    pArrowSwitch->addChild(axisTransformAll);
    axisTransformAll->setName(name + "_trans");
    pArrowSwitch->setName(name + "_switch");

    int modelTypeVal = modelType;
    pArrowSwitch->setUserValue(DISPLAY_MODEL_TYPE, modelTypeVal);

    pArrowSwitch->setUserValue(DISPLAY_MODEL_NAME, name + "_switch");
    pArrowSwitch->setUserValue(DISPLAY_MODEL_ID, QString::number(FunctionAssistant::generate_random_positive_uint64()).toStdString());
    enableNodeMaterial(osg::ref_ptr<osg::Node>(pArrowSwitch->asNode()), true, color);

    if (bTransparent)
    {
        osg::ref_ptr<osg::StateSet> stateset = pArrowSwitch->getOrCreateStateSet();
        stateset->setMode(GL_BLEND, osg::StateAttribute::ON);
        stateset->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);
        osg::ref_ptr<osg::PolygonMode> polyMode = new osg::PolygonMode(osg::PolygonMode::FRONT_AND_BACK, osg::PolygonMode::FILL);
        stateset->setAttribute(polyMode);
    }
    return pArrowSwitch;
}

void DrawFunc::enableNodeHighLight(osg::ref_ptr<osg::Switch> & pChildSwitch, bool bOn, bool bSelectMode)
{
    std::string nodeName = getNodeName(pChildSwitch);

    std::string modelName = getModelName(pChildSwitch);
    bool bTransparent = true;
    float transparentPellucidity = 0.5;
    osg::Vec4 materialColor = SelectColor;


    int modelTypeVal;
    pChildSwitch->getUserValue(DISPLAY_MODEL_TYPE, modelTypeVal);

    osg::ref_ptr<osg::Transform> trans = pChildSwitch->getChild(0)->asTransform();
    if (!trans)
    {
        return;
    }

    if (trans->getNumChildren() > 0)
    {
        osg::ref_ptr<osg::Node> pSwitchChildNode = trans->getChild(0);
#if 0
		osg::ref_ptr<NodeOutline> outline = dynamic_cast<NodeOutline*>(pSwitchChildNode.get());
		if (bOn)
		{
			if (bTransparent)
			{
				enableNodeTransparent(trans->asNode(), false, transparentPellucidity);
			}
			enableNodeMaterial(trans->asNode(), true, materialColor);
			//addLight(pChildSwitch, materialColor, materialColor,true);

			if (!outline)
			{
				osg::ref_ptr<NodeOutline> outline = new NodeOutline();
				outline->setColor(materialColor);
				outline->setWidth(5);
				outline->addChild(pSwitchChildNode);
				trans->replaceChild(pSwitchChildNode, outline);


			}
		}
		else
		{
			if (outline)
			{
				osg::ref_ptr<osg::Node> node = outline->asGroup()->getChild(0);
				trans->replaceChild(pSwitchChildNode, node);
#if 0
				trans->removeChildren(trans->getNumChildren() - 1, 1);
#endif
				enableNodeMaterial(node, false, materialColor);
				//addLight(pChildSwitch, materialColor, materialColor,false);
			}
			if (!bSelectMode)
			{
				enableNodeTransparent(trans->asNode(), false, transparentPellucidity);
			}
			else
			{
				if (bTransparent)
				{
					enableNodeTransparent(trans->asNode(), true, transparentPellucidity);
				}
			}
		}
#else
        if (bOn)
        {
            if (bTransparent)
            {
                enableNodeTransparent(trans->asNode(), false, transparentPellucidity);
            }
            enableNodeMaterial(trans->asNode(), true, materialColor);
            //addLight(pChildSwitch, materialColor, materialColor,true);

        }
        else
        {
            //addLight(pChildSwitch, materialColor, materialColor,false);
            enableNodeMaterial(trans->asNode(), false, materialColor);
            if (!bSelectMode)
            {
                enableNodeTransparent(trans->asNode(), false, transparentPellucidity);
            }
            else
            {
                if (bTransparent)
                {
                    enableNodeTransparent(trans->asNode(), true, transparentPellucidity);
                }
            }
        }
#endif
    }
}

void DrawFunc::enableNodeTransparent(osg::ref_ptr<osg::Node> node, bool bOn, float transparentPellucidity)
{
    if (bOn)
    {
        osg::ref_ptr<osg::StateSet> stateset = node->getOrCreateStateSet();
        stateset->setMode(GL_LIGHTING, osg::StateAttribute::OFF | osg::StateAttribute::PROTECTED);
        stateset->setMode(GL_BLEND, osg::StateAttribute::ON);
        stateset->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);

        stateset->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);

        osg::ref_ptr<osg::BlendColor> bc = new osg::BlendColor(osg::Vec4(1.0, 1.0, 1.0, 0));
        osg::ref_ptr<osg::BlendFunc> bf = new osg::BlendFunc();
        stateset->setAttributeAndModes(bf, bOn ? osg::StateAttribute::ON : osg::StateAttribute::OFF);
        stateset->setAttributeAndModes(bc, bOn ? osg::StateAttribute::ON : osg::StateAttribute::OFF);
        bf->setSource(osg::BlendFunc::CONSTANT_ALPHA);
        bf->setDestination(osg::BlendFunc::ONE_MINUS_CONSTANT_ALPHA);
        bc->setConstantColor(osg::Vec4(1.0, 1.0, 1.0, transparentPellucidity));
    }
    else
    {
        node->setStateSet(nullptr);
        DrawFunc::enableNodeMaterial(node, true, osg::Vec4(1.0, 1.0, 1.0, 0.2));
    }
}

osg::ref_ptr<osg::Material> DrawFunc::createMaterial(osg::Vec4 materialColor)
{
    osg::ref_ptr<osg::Material> material = new osg::Material();

    material->setSpecular(osg::Material::FRONT, osg::Vec4(materialColor.r(), materialColor.g(), materialColor.b(), 1.0f));
    material->setShininess(osg::Material::FRONT, 90.0f);
    //��������ɢ����ɫ
    material->setDiffuse(osg::Material::FRONT, osg::Vec4(materialColor.r(), materialColor.g(), materialColor.b(), 0.8f));
    material->setAmbient(osg::Material::FRONT, osg::Vec4(materialColor.r(), materialColor.g(), materialColor.b(), 0.8f));
    material->setTransparency(osg::Material::FRONT, 0.2);

    // mat->setColorMode(osg::Material::AMBIENT);
    material->setColorMode(osg::Material::AMBIENT_AND_DIFFUSE);
    return material;
}


osg::ref_ptr<osg::LightSource> DrawFunc::creteOneLight(tagLightInfo lightInfo)
{
    osg::ref_ptr<osg::LightSource> pLightSource = new osg::LightSource;
    pLightSource->setName("light source" + std::to_string(lightInfo.m_lightNum));
    // �����壺�������ն���
    osg::ref_ptr<osg::Light> pLight = new osg::Light();
    // ���ù��ն�Ӧ�Ĺ��յ㣬��ӦGL_LIGHT0
    pLight->setLightNum(lightInfo.m_lightNum);
    // ���ù��շ���
    pLight->setDirection(lightInfo.m_direction);
    // ���ù���λ�ã����һ������0-ƽ�й⣬1-���Դ
    pLight->setPosition(lightInfo.m_position);
    //���û��������ɫ
    pLight->setAmbient(osg::Vec4(lightInfo.m_ambient.x(), lightInfo.m_ambient.y(), lightInfo.m_ambient.z(), 0.2));
    // ����ɢ�����ɫ: ���/�׹�
    pLight->setDiffuse(osg::Vec4(lightInfo.m_diffuse.x(), lightInfo.m_diffuse.y(), lightInfo.m_diffuse.z(), 0.2));
    pLight->setSpecular(osg::Vec4(0.1, 0.1, 0.1, 0.2));

    //	pLight->setSpotCutoff(20.0f);
    //	pLight->setSpotExponent(10.0f);
// 		// ���ó���˥��ָ��
// 	pLight->setConstantAttenuation(lightInfo.m_constantAttenuation);
// 	// ��������˥��ָ��
// 	pLight->setLinearAttenuation(lightInfo.m_linearAttenuation);
// 	// ���ö���˥��ָ��
// 	pLight->setQuadraticAttenuation(lightInfo.m_quadraticAttenuation);
    // ������Դ
    pLightSource->setLight(pLight.get());
    return pLightSource;
}

void DrawFunc::addLight(osg::ref_ptr<osg::Switch>& pSwitch, osg::Vec4 ambient, osg::Vec4 diffuse, bool bOn)
{
    osg::ref_ptr<osg::Node> node = pSwitch->getChild(0);
    std::string nodeName = getNodeName(node);
    std::string nodeLightSwitchName = nodeName + "_lightSwitch";

    // �ý����Ϊ�˿���
    osg::ref_ptr<osg::Switch> pLightSwitch = new osg::Switch;
    pLightSwitch->setName(nodeLightSwitchName);

    osg::ref_ptr<osg::StateSet> pStateSet = node->getOrCreateStateSet();
    pStateSet = pSwitch->getOrCreateStateSet();
    //�����ռ����������������߰���ʱ���������ߵ�������
    pStateSet->setMode(GL_RESCALE_NORMAL, osg::StateAttribute::ON);
    //�����е����ű任�Ǿ���ʱ���������߹�һ�����Ա�֤����Ϊ��λ����
    pStateSet->setMode(GL_NORMALIZE, osg::StateAttribute::ON);

    pStateSet = pSwitch->getOrCreateStateSet();
    pStateSet->setMode(GL_LIGHTING, osg::StateAttribute::ON);
    pStateSet->setMode(GL_LIGHT0, bOn ? osg::StateAttribute::ON : osg::StateAttribute::OFF);
    //                pStateSet->setMode(GL_LIGHT1, bOn ? osg::StateAttribute::ON : osg::StateAttribute::OFF);
    pStateSet->setMode(GL_LIGHT2, bOn ? osg::StateAttribute::ON : osg::StateAttribute::OFF);
    //                pStateSet->setMode(GL_LIGHT3, bOn ? osg::StateAttribute::ON : osg::StateAttribute::OFF);
    pStateSet->setMode(GL_LIGHT4, bOn ? osg::StateAttribute::ON : osg::StateAttribute::OFF);
    //                pStateSet->setMode(GL_LIGHT5, bOn ? osg::StateAttribute::ON : osg::StateAttribute::OFF);

    osg::BoundingSphere bs;
    pSwitch->computeBound();
    bs = pSwitch->getBound();
    float lightRadius = bs.radius();

    osg::Vec4 posCenter = osg::Vec4(bs.center().x(), bs.center().y(), bs.center().z(), 0);
    osg::Vec4 posMinus_Y = osg::Vec4(posCenter.x(), posCenter.y() - lightRadius, posCenter.z(), 0.0);
    osg::Vec4 posPlus_Y = osg::Vec4(posCenter.x(), posCenter.y() + lightRadius, posCenter.z(), 0.0);
    osg::Vec4 posMinus_Z = osg::Vec4(posCenter.x(), posCenter.y(), posCenter.z() - lightRadius, 0.0);
    osg::Vec4 posPlus_Z = osg::Vec4(posCenter.x(), posCenter.y(), posCenter.z() + lightRadius, 0.0);
    osg::Vec4 posMinus_X = osg::Vec4(posCenter.x() - lightRadius, posCenter.y(), posCenter.z(), 0.0);
    osg::Vec4 posPlus_X = osg::Vec4(posCenter.x() + lightRadius, posCenter.y(), posCenter.z(), 0.0);

    osg::ref_ptr<osg::LightSource> pLightSource0 = DrawFunc::creteOneLight(tagLightInfo(0, posPlus_Z, osg::Vec3(0.0, 0.0, -1.0), ambient, diffuse));
    //                osg::ref_ptr<osg::LightSource> pLightSource1 = DrawFunc::creteOneLight(tagLightInfo(1, posMinus_Z, osg::Vec3(0.0, 0.0, 1.0), ambient, diffuse));
    osg::ref_ptr<osg::LightSource> pLightSource2 = DrawFunc::creteOneLight(tagLightInfo(2, posPlus_Y, osg::Vec3(0.0, -1.0, 0.0), ambient, diffuse));
    //                osg::ref_ptr<osg::LightSource> pLightSource3 = DrawFunc::creteOneLight(tagLightInfo(3, posMinus_Y, osg::Vec3(0.0, 1.0, 0.0), ambient, diffuse));
    osg::ref_ptr<osg::LightSource> pLightSource4 = DrawFunc::creteOneLight(tagLightInfo(4, posPlus_X, osg::Vec3(-1.0, 0.0, 0.0), ambient, diffuse));
    //                osg::ref_ptr<osg::LightSource> pLightSource5 = DrawFunc::creteOneLight(tagLightInfo(5, posMinus_X, osg::Vec3(1.0, 0.0, 0.0), ambient, diffuse));


    pLightSwitch->addChild(pLightSource0.get());
    //                pLightSwitch->addChild(pLightSource1.get());
    pLightSwitch->addChild(pLightSource2.get());
    //                pLightSwitch->addChild(pLightSource3.get());
    pLightSwitch->addChild(pLightSource4.get());
    //                pLightSwitch->addChild(pLightSource5.get());

    enableNodeLight(pLightSwitch, bOn);

    pSwitch->addChild(pLightSwitch.get());
}


void DrawFunc::removeLight(osg::ref_ptr<osg::Switch>& pSwitch)
{
    osg::ref_ptr<osg::Node> node = pSwitch->getChild(0);
    std::string nodeName = getNodeName(node);
    std::string nodeLightSwitchName = nodeName + "_lightSwitch";

    osg::ref_ptr<osg::StateSet> pStateSet = node->getOrCreateStateSet();
    //�����ռ����������������߰���ʱ���������ߵ�������
    pStateSet->setMode(GL_RESCALE_NORMAL, osg::StateAttribute::OFF);
    //�����е����ű任�Ǿ���ʱ���������߹�һ�����Ա�֤����Ϊ��λ����
    pStateSet->setMode(GL_NORMALIZE, osg::StateAttribute::OFF);

    pStateSet = pSwitch->getOrCreateStateSet();
    pStateSet->setMode(GL_LIGHT0, osg::StateAttribute::OFF);
    pStateSet->setMode(GL_LIGHT1, osg::StateAttribute::OFF);
    pStateSet->setMode(GL_LIGHT2, osg::StateAttribute::OFF);
    pStateSet->setMode(GL_LIGHT3, osg::StateAttribute::OFF);
    pStateSet->setMode(GL_LIGHT4, osg::StateAttribute::OFF);
    pStateSet->setMode(GL_LIGHT5, osg::StateAttribute::OFF);

    osg::ref_ptr<osg::Switch> pLightSwitch = dynamic_cast<osg::Switch*>(pSwitch->getChild(1));
    if (pLightSwitch && getNodeName(pLightSwitch) == nodeLightSwitchName)
    {
        pSwitch->removeChild(1);
    }
}
void DrawFunc::moveNodeToOrigin(osg::ref_ptr<osg::MatrixTransform> matrixTransform)
{
    osg::Vec3f center = matrixTransform->getBound().center();

    osg::Matrix marixMoveToOrigin = matrixTransform->getMatrix();
    matrixTransform->setMatrix(marixMoveToOrigin*osg::Matrix::translate(-center));
}
osg::ref_ptr<osg::Switch> DrawFunc::addNodeSwitch(osg::ref_ptr<osg::Node> node, const QString& modelName, bool bAppendTrans)
{
    std::string nodeName = getNodeName(node);
    std::string SwitchName = nodeName + "_Switch";
    osg::ref_ptr<osg::Switch> pSwitch = new osg::Switch;
    pSwitch->setName(SwitchName);

    if (bAppendTrans)
    {
        osg::ref_ptr<osg::MatrixTransform> nodeTrans = new osg::MatrixTransform;
        std::string transName = nodeName + "_Trans";
        nodeTrans->setName(transName);
        nodeTrans->addChild(node.get());
        pSwitch->addChild(nodeTrans.get());
    }
    else
    {
        pSwitch->addChild(node.get());
    }
    pSwitch->setUserValue(DISPLAY_MODEL_NAME, gettoStdStringName(modelName));
    pSwitch->setUserValue(DISPLAY_MODEL_ID, QString::number(FunctionAssistant::generate_random_positive_uint64()).toStdString());

    int modelTypeVal = E_MODEL_TYPE_DISPLAY_MODEL;
    pSwitch->setUserValue(DISPLAY_MODEL_TYPE, modelTypeVal);
    bool bSwitch = true;
    pSwitch->setValue(0, bSwitch);
    return pSwitch;
}


void DrawFunc::getRecursionMatrix(osg::ref_ptr<osg::Node> model, osg::Matrix & matrix)
{
    if (model)
    {
        osg::ref_ptr<osg::Transform> trans = model->asTransform();
        if (trans)
        {
            osg::ref_ptr<osg::MatrixTransform> self = trans->asMatrixTransform();
            if (self)
            {
                matrix *= self->getMatrix();
            }
        }

        if (model->getNumParents() > 0)
        {
            DrawFunc::getRecursionMatrix(model->getParent(0), matrix);
        }
    }
}

void DrawFunc::LoadShaderSource(osg::Shader* shader, const std::string& fileName)
{
    osg::ref_ptr<osg::Shader> loaded_shader = osgDB::readRefShaderFile(fileName);
    if (loaded_shader)
    {
        shader->setShaderSource(loaded_shader->getShaderSource());
    }
    else
    {
        osg::notify(osg::WARN) << "File \"" << fileName << "\" not found." << std::endl;
    }
}

osg::ref_ptr<osg::Geometry> DrawFunc::createOrbit(const osg::Vec3d &center, float radius, int segments, const osg::Vec4& color)
{
    tagGeodeParams _tagGeodeParams;

    _tagGeodeParams.vertexes.resize(segments);
    for (int i = 0; i < segments; ++i)
    {
        float angle = 2 * osg::PI * i / segments;
        float x = center.x() + radius * cos(angle);
        float y = center.y() + radius * sin(angle);
        float z = center.z();
        _tagGeodeParams.vertexes[i]=osg::Vec3(x, y, z);
    }
    _tagGeodeParams.colors.push_back(color);
    _tagGeodeParams.mode=osg::PrimitiveSet::LINE_LOOP;
    _tagGeodeParams.lineWidth=2.0f;
    _tagGeodeParams.bBlend=true;
    _tagGeodeParams.bMaterial=true;
    _tagGeodeParams.cMaterialAmbient=color;
    _tagGeodeParams.cMaterialDiffuse=color;
    _tagGeodeParams.name = "orbitGeometry";
    return createGeometry(_tagGeodeParams);
}

osg::ref_ptr<osg::Geometry> DrawFunc::createEllipseOrbit(const std::vector<osg::Vec4d> &orbit, int segments, const osg::Vec4 &color)
{
    // 读取行星数据，创建轨道
    tagGeodeParams _tagGeodeParams;
    std::vector<osg::Vec3d> vertices;
    for (int i = 0, si = orbit.size(); i < si; ++i) {
        float x = orbit[i].y();
        float y = orbit[i].z();
        float z = orbit[i].w();
        vertices.push_back(osg::Vec3(x, y, z));
    }

    _tagGeodeParams.vertexes = vertices;
    _tagGeodeParams.colors.push_back(color);
    _tagGeodeParams.mode=osg::PrimitiveSet::LINE_LOOP;
    _tagGeodeParams.lineWidth=2.0f;
    _tagGeodeParams.bBlend=true;
    _tagGeodeParams.bMaterial=true;
    _tagGeodeParams.cMaterialAmbient=color;
    _tagGeodeParams.cMaterialDiffuse=color;
    _tagGeodeParams.name = "orbitGeometry";
    return createGeometry(_tagGeodeParams);
}

osg::ref_ptr<osg::Geometry> DrawFunc::createLineOrbit(const std::vector<osg::Vec4d> &orbit, const osg::Vec4 &color)
{
    // 读取行星数据，创建轨道
    tagGeodeParams _tagGeodeParams;
    std::vector<osg::Vec3d> vertices;
    for (int i = 0, si = orbit.size(); i < si; ++i) {
        float x = orbit[i].y();
        float y = orbit[i].z();
        float z = orbit[i].w();
        vertices.push_back(osg::Vec3(x, y, z));
    }

    _tagGeodeParams.vertexes = vertices;
    _tagGeodeParams.colors.push_back(color);
    _tagGeodeParams.mode=osg::PrimitiveSet::LINE_STRIP;
    _tagGeodeParams.lineWidth=2.0f;
    _tagGeodeParams.bBlend=true;
    _tagGeodeParams.bMaterial=true;
    _tagGeodeParams.cMaterialAmbient=color;
    _tagGeodeParams.cMaterialDiffuse=color;
    _tagGeodeParams.name = "orbitGeometry";
    return createGeometry(_tagGeodeParams);
}

osg::ref_ptr<osg::Geometry> DrawFunc::createSphereGeometry(const osg::Vec3d& center, const double &rotateAngle, double dRadius /*= 1.0*/, int iHint /*= 18*/)
{
    tagGeodeParams _tagGeodeParams;

    osg::Matrixd Geometry_matrix_init;
    Geometry_matrix_init.makeRotate(glm::radians(rotateAngle),osg::Z_AXIS);

    for (int i = 0; i <= iHint; i++)//从上到下添加点，有等于号是为了之后贴纹理时可以和图片的点一一对应
    {
        for (int j = 0; j <= iHint * 2; j++)//逆时针添加点
        {
            //球面坐标公式
            osg::Vec3 vec3VertexT(center.x() + sin(osg::PI*i / iHint)*cos(osg::PI*j / iHint),
                                  center.y() + sin(osg::PI*i / iHint)*sin(osg::PI*j / iHint),
                                  center.z() + cos(osg::PI*i / iHint));
            //添加顶点
            _tagGeodeParams.vertexes.push_back(vec3VertexT*Geometry_matrix_init * dRadius);
            //添加法线
            _tagGeodeParams.normals.push_back(vec3VertexT);
            //添加纹理坐标
            _tagGeodeParams.texcoord.push_back(osg::Vec2(double(j) / 2.0 / iHint, 1 - double(i) / iHint));
        }
    }

    _tagGeodeParams.colors.push_back(osg::Vec4(1.0, 1.0, 1.0, 0.5));

    tagGeodeParams::tagDrawIndicesParams _tagDrawIndicesParams;
    _tagDrawIndicesParams.mode = osg::PrimitiveSet::TRIANGLE_STRIP;
    //添加图元
    for (int i = 0; i < iHint; i++)
    {
        for (int j = 0; j <= iHint * 2; j++)
        {
            _tagDrawIndicesParams.indices.push_back(i*(iHint * 2 + 1) + j);
            _tagDrawIndicesParams.indices.push_back((i + 1)*(iHint * 2 + 1) + j);
        }
    }
    _tagGeodeParams.drawindices.push_back(std::move(_tagDrawIndicesParams));
    _tagGeodeParams.mode = osg::PrimitiveSet::TRIANGLE_STRIP;

    osg::ref_ptr<osg::Geometry> pGeom = createGeometry(_tagGeodeParams);

    return pGeom;
}

osg::ref_ptr<osg::Geode> DrawFunc::createSphereGeometryEx(const std::vector<osg::Vec3d> &vertexes, const double& dRadius, const GLenum &mode /*= GL_LINE_STRIP*/, const std::vector<UINT32> & indices, const osg::Vec3d& center /*= osg::Vec3(0,0,0)*/, const std::vector<osg::Vec4> &cls /*= osg::Vec4(1.0, 1.0, 1.0, 1.0)*/, const double& lineWidth /*= 1.0*/, const double& scaleoffset)
{
    tagGeodeParams _tagGeodeParams;
    _tagGeodeParams.vertexes.resize(vertexes.size());
    for(int i = 0; i < vertexes.size(); i++)
    {
        _tagGeodeParams.vertexes[i] = osg::Vec3((center.x() + vertexes[i].x()) * dRadius * scaleoffset, (center.y() + vertexes[i].y()) * dRadius*scaleoffset, (center.z() + vertexes[i].z()) * dRadius*scaleoffset);
    }

    _tagGeodeParams.colors = cls;
    _tagGeodeParams.normals = std::vector<osg::Vec3d>();
    _tagGeodeParams.mode = (osg::PrimitiveSet::Mode)mode;
    _tagGeodeParams.lineWidth = lineWidth;
    tagGeodeParams::tagDrawIndicesParams _tagDrawIndicesParams;
    _tagDrawIndicesParams.mode = (osg::PrimitiveSet::Mode)mode;
    _tagDrawIndicesParams.indices = indices;
    _tagGeodeParams.drawindices.push_back(std::move(_tagDrawIndicesParams));

    return createGeode(_tagGeodeParams);
}

osg::ref_ptr<osg::Geode> DrawFunc::createGeode(const tagGeodeParams &params)
{
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    osg::ref_ptr<osg::Geode> pGeode = new osg::Geode;
    if(!params.name.empty())
    {
        pGeode->setName(params.name);
    }
    auto pGeom=createGeometry(params);
    pGeode->addDrawable(pGeom);
    pGeode->dirtyBound();
    return pGeode;
}


osg::ref_ptr<osg::Geometry> DrawFunc::createGeometry(const tagGeodeParams &params)
{
    osg::ref_ptr<osg::Geometry>  pGeom = new osg::Geometry;
    osg::ref_ptr<osg::Vec3Array> pVertexes = new osg::Vec3Array;//顶点数组
    osg::ref_ptr<osg::Vec4Array> pColors = new osg::Vec4Array;//颜色数组
    osg::ref_ptr<osg::Vec3Array> pNormals = new osg::Vec3Array;//法线数组
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    pVertexes->reserve(params.vertexes.size());

    auto startindex = pVertexes->size();
    auto subsize = params.vertexes.size();
#if 1
    pVertexes->insert(pVertexes->end(), params.vertexes.begin(), params.vertexes.end());
#else
    for(int i = 0;i < params.vertexes.size(); i++)
    {
        pVertexes->push_back(params.vertexes.at(i));
    }
#endif
    pGeom->setVertexArray(pVertexes);

    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    if(!params.colors.empty())
    {
        if(params.colors.empty() || params.colors.size() == 1 || params.colors.size() != params.vertexes.size())
        {
            if(params.colors.empty() || params.colors.size() == 1)
            {
                if(params.colors.size() == 1)
                {
                    pColors->push_back(params.colors.at(0));
                }
                else
                {
                    pColors->push_back(osg::Vec4d(1.0, 1.0, 0.0, 1.0));
                }
                pGeom->setColorArray(pColors);
                pGeom->setColorBinding(osg::Geometry::BIND_OVERALL);
            }
            else
            {
                if(params.colors.size() == params.drawarrays.size() ||
                    params.colors.size() == params.drawindices.size()  ||
                    params.colors.size() == params.drawarrays.size() + params.drawindices.size())
                {
                    pColors->reserve(params.colors.size());
                    pColors->insert(pColors->end(), params.colors.begin(), params.colors.end());
                    pGeom->setColorArray(pColors);
                    pGeom->setColorBinding(osg::Geometry::BIND_PER_PRIMITIVE_SET);
                }
                else
                {
                    if(params.colors.size() >= 1)
                    {
                        pColors->push_back(params.colors.at(0));
                    }
                    else
                    {
                        pColors->push_back(osg::Vec4d(1.0, 1.0, 0.0, 1.0));
                    }
                    pGeom->setColorArray(pColors);
                    pGeom->setColorBinding(osg::Geometry::BIND_OVERALL);
                }
            }
        }
        else
        {
            pColors->reserve(params.colors.size());
#if 1
            pColors->insert(pColors->end(), params.colors.begin(), params.colors.end());
#else
            for(int i = 0;i < params.colors.size(); i++)
            {
                pColors->push_back(params.colors.at(i));
            }
#endif

            pGeom->setColorArray(pColors);
            pGeom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
        }

    }
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    if(!params.normals.empty())
    {
        if(params.normals.empty() || params.normals.size() == 1 || params.normals.size() != params.vertexes.size())
        {
            if(params.normals.empty() || params.normals.size() == 1)
            {
                if(params.normals.size() == 1)
                {
                    pNormals->push_back(params.normals.at(0));
                }
                else
                {
                    pNormals->push_back(osg::Vec3d(0.0, 1.0, 0.0));
                }
                pGeom->setNormalArray(pNormals);
                pGeom->setNormalBinding(osg::Geometry::BIND_OVERALL);
            }
            else
            {
                if(params.normals.size() == params.drawarrays.size() ||
                    params.normals.size() == params.drawindices.size()  ||
                    params.normals.size() == params.drawarrays.size() + params.drawindices.size())
                {
                    pNormals->reserve(params.normals.size());
                    pNormals->insert(pNormals->end(), params.normals.begin(), params.normals.end());
                    pGeom->setNormalArray(pNormals);
                    pGeom->setNormalBinding(osg::Geometry::BIND_PER_PRIMITIVE_SET);
                }
                else
                {
                    if(params.normals.size() >= 1)
                    {
                        pNormals->push_back(params.normals.at(0));
                    }
                    else
                    {
                        pNormals->push_back(osg::Vec3d(0.0, 1.0, 0.0));
                    }
                    pGeom->setNormalArray(pNormals);
                    pGeom->setNormalBinding(osg::Geometry::BIND_OVERALL);
                }
            }
        }
        else
        {
            pNormals->reserve(params.normals.size());
#if 1
            pNormals->insert(pNormals->end(), params.normals.begin(), params.normals.end());
#else
            for(int i = 0;i < params.normals.size(); i++)
            {
                pNormals->push_back(params.normals.at(i));
            }
#endif
            pGeom->setNormalArray(pNormals);
            pGeom->setNormalBinding(osg::Geometry::BIND_PER_VERTEX);
        }
    }
//    pGeom->setFogCoordArray()
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    if(!params.texcoord.empty())
    {
        osg::ref_ptr<osg::Vec2dArray> pTexCoord = new osg::Vec2dArray;//纹理数组
        pTexCoord->reserve(params.texcoord.size());
#if 1
        pTexCoord->insert(pTexCoord->end(), params.texcoord.begin(), params.texcoord.end());
#else
        for(int i = 0;i < params.texcoord.size(); i++)
        {
            pTexCoord->push_back(params.texcoord.at(i));
        }
#endif
        pGeom->setTexCoordArray(0, pTexCoord);
    }
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//    if(!params.tangent.empty())
//    {
//        osg::ref_ptr<osg::Vec3dArray> pTangents = new osg::Vec3dArray;
//#if 1
//        pTangents->insert(pTangents->end(), params.tangent.begin(), params.tangent.end());
//#else
//        for(int i = 0;i < params.tangent.size(); i++)
//        {
//            pTangents->push_back(params.tangent.at(i));
//        }
//#endif
//        pGeom->setVertexAttribArray(4, pTangents);
//        pGeom->setVertexAttribBinding(4,osg::Geometry::BIND_PER_VERTEX);
//    }

//    if(!params.bitangent.empty())
//    {
//        osg::ref_ptr<osg::Vec3dArray> pBitangents = new osg::Vec3dArray;
//#if 1
//        pBitangents->insert(pBitangents->end(), params.bitangent.begin(), params.bitangent.end());
//#else
//        for(int i = 0;i < params.bitangent.size(); i++)
//        {
//            pBitangents->push_back(params.bitangent.at(i));
//        }
//#endif
//        pGeom->setVertexAttribArray(5, pBitangents);
//        pGeom->setVertexAttribBinding(5,osg::Geometry::BIND_PER_VERTEX);
//    }

    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    osg::StateSet *pStateSet = pGeom->getOrCreateStateSet();
    auto setStateAttribute=[&](osg::PrimitiveSet::Mode mode,const double &lineWidth)
    {
        if(pStateSet)
        {
            if(mode == osg::PrimitiveSet::POINTS)
            {
                osg::StateAttribute* pStateAttribute =  pStateSet->getAttribute(osg::StateAttribute::POINT);
                if(pStateAttribute)
                {
                    osg::ref_ptr<osg::Point> pPoint = dynamic_cast<osg::Point*>(pStateAttribute);
                    if(pPoint)
                    {
                        pPoint->setSize(lineWidth);
                    }
                    else
                    {
                        osg::ref_ptr<osg::Point> pt = new osg::Point(lineWidth);
                        pStateSet->setAttributeAndModes(pt, osg::StateAttribute::ON);
                    }
                }
                else
                {
                    osg::ref_ptr<osg::Point> pt = new osg::Point(lineWidth);
                    pStateSet->setAttributeAndModes(pt, osg::StateAttribute::ON);
                }
            }
            else if(mode == osg::PrimitiveSet::LINES || mode == osg::PrimitiveSet::LINE_STRIP || mode == osg::PrimitiveSet::LINE_LOOP)
            {
                osg::StateAttribute* pStateAttribute =  pStateSet->getAttribute(osg::StateAttribute::LINEWIDTH);
                if(pStateAttribute)
                {
                    osg::ref_ptr<osg::LineWidth> pLineWidth = dynamic_cast<osg::LineWidth*>(pStateAttribute);
                    if(pLineWidth)
                    {
                        pLineWidth->setWidth(lineWidth);
                    }
                    else
                    {
                        osg::ref_ptr<osg::LineWidth> rpLineWidth = new osg::LineWidth(lineWidth);
                        pStateSet->setAttributeAndModes(rpLineWidth, osg::StateAttribute::ON);
                        pStateSet->setMode(GL_LINE_SMOOTH, osg::StateAttribute::ON);
                    }
                }
                else
                {
                    osg::ref_ptr<osg::LineWidth> rpLineWidth = new osg::LineWidth(lineWidth);
                    pStateSet->setAttributeAndModes(rpLineWidth, osg::StateAttribute::ON);
                    pStateSet->setMode(GL_LINE_SMOOTH, osg::StateAttribute::ON);
                }
            }
        }
    };
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    for(int index = 0; index < params.drawarrays.size(); index++)
    {
        const tagGeodeParams::tagDrawArraysParams & _tagDrawArraysParams = params.drawarrays.at(index);
        setStateAttribute(_tagDrawArraysParams.mode, _tagDrawArraysParams.mode == osg::PrimitiveSet::POINTS ? params.pointSize : params.lineWidth);
        osg::ref_ptr<osg::DrawArrays> lineDrawArrays = new osg::DrawArrays(_tagDrawArraysParams.mode, _tagDrawArraysParams.startpos, _tagDrawArraysParams.count);
        pGeom->addPrimitiveSet(lineDrawArrays);
    }
    for(int m = 0; m < params.drawindices.size(); m++)
    {
        const tagGeodeParams::tagDrawIndicesParams & _tagDrawIndicesParams = params.drawindices.at(m);

        setStateAttribute(_tagDrawIndicesParams.mode, _tagDrawIndicesParams.mode == osg::PrimitiveSet::POINTS ? params.pointSize : params.lineWidth);
        osg::ref_ptr<osg::DrawElementsUInt > lineDrawElementsUInt = new osg::DrawElementsUInt(_tagDrawIndicesParams.mode);
        lineDrawElementsUInt->reserve(_tagDrawIndicesParams.indices.size());
#if 1
        lineDrawElementsUInt->insert(lineDrawElementsUInt->end(), _tagDrawIndicesParams.indices.begin(), _tagDrawIndicesParams.indices.end());
#else
        for(int i = 0;i < _tagDrawIndicesParams.indices.size(); i++)
        {
            lineDrawElementsUInt->push_back(_tagDrawIndicesParams.indices.at(i));
        }
#endif
        pGeom->addPrimitiveSet(lineDrawElementsUInt);
    }

    if(params.drawarrays.empty() && params.drawindices.empty())
    {
        setStateAttribute(params.mode, params.mode == osg::PrimitiveSet::POINTS ? params.pointSize : params.lineWidth);

#if 1
        osg::ref_ptr<osg::DrawArrays> lineDrawArrays = new osg::DrawArrays(params.mode, startindex, subsize);
        pGeom->addPrimitiveSet(lineDrawArrays);
#else
        osg::DrawElementsUInt* pDrawElementsUInt = new osg::DrawElementsUInt(params.mode);
        for (auto j = startindex; j < startindex + subsize; ++j)
        {
            pDrawElementsUInt->push_back(j);
        }
        pGeom->addPrimitiveSet(pDrawElementsUInt);
#endif

    }
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    if(params.blineStipple)
    {
        // 设置虚线模式
        osg::ref_ptr<osg::LineStipple> lineStipple = new osg::LineStipple;
        lineStipple->setPattern(params.lineLength); // 虚线模式（0x00FF 表示交替的短虚线）
        lineStipple->setFactor(1);       // 缩放因子
        pStateSet->setAttributeAndModes(lineStipple, osg::StateAttribute::ON);
    }
    pStateSet->setMode(GL_LIGHTING, params.bLight ? osg::StateAttribute::ON : osg::StateAttribute::OFF);
    if(params.bBlend)
    {
        pStateSet->setMode(GL_BLEND, osg::StateAttribute::ON);
        pStateSet->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);
        osg::ref_ptr<osg::BlendFunc> blendFunc = new osg::BlendFunc;
        blendFunc->setFunction(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        pStateSet->setAttributeAndModes(blendFunc);
        pStateSet->setRenderBinDetails(101, "RenderBin");
    }
    else
    {
        pStateSet->setMode(GL_BLEND, osg::StateAttribute::OFF);
    }
    osg::Multisample* pms= new osg::Multisample;
    pms->setSampleCoverage(16,true);
    pStateSet->setAttributeAndModes(pms,osg::StateAttribute::ON);

//    osg::ref_ptr<osg::Depth> depth = new osg::Depth;
//    depth->setWriteMask(true); // 禁用深度写入
//    depth->setFunction(osg::Depth::LESS); // 启用深度测试
//    pStateSet->setAttributeAndModes(depth, osg::StateAttribute::ON);
//    pStateSet->setMode(GL_BLEND, osg::StateAttribute::ON);
//    pStateSet->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);
//    pStateSet->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
//    pStateSet->setRenderBinDetails(101, "RenderBin");

    if(params.bMaterial)
    {
        osg::ref_ptr<osg::Material> material = new osg::Material;
        material->setAmbient(osg::Material::FRONT, params.cMaterialAmbient);
        material->setDiffuse(osg::Material::FRONT, params.cMaterialDiffuse);
        pStateSet->setAttribute(material);
    }

    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////


//    if(params.mode == GL_POINTS)
//    {
//        osg::ref_ptr<osg::Point> pt = new osg::Point(params.pointSize);
//        pStateSet->setAttributeAndModes(pt, osg::StateAttribute::ON);
//    }
//    else if(params.mode == GL_LINES || params.mode == GL_LINE_STRIP || params.mode == GL_LINE_LOOP)
//    {
//        osg::ref_ptr<osg::LineWidth> rpLineWidth = new osg::LineWidth(params.lineWidth);
//        pStateSet->setAttributeAndModes(rpLineWidth, osg::StateAttribute::ON);
//        pStateSet->setMode(GL_LINE_SMOOTH, osg::StateAttribute::ON);
//    }

    pStateSet->setAttributeAndModes(new osg::PolygonOffset(1.0f, 1.0f), osg::StateAttribute::ON);

    osg::ref_ptr<osg::CullFace> cullface = new osg::CullFace(osg::CullFace::BACK);
    pStateSet->setAttribute(cullface.get());
    pStateSet->setMode(GL_CULL_FACE, osg::StateAttribute::ON);

    if(!params.name.empty())
    {
        pGeom->setName(params.name);
    }
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    pVertexes->dirty();
    pColors->dirty();
    pNormals->dirty();
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    pGeom->setCullingActive(true);
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    pGeom->dirtyGLObjects();
    pGeom->dirtyDisplayList();
    pGeom->dirtyBound();
    return pGeom;
}


class CustomUpdateUniformsCallback : public osg::Uniform::Callback
{
public:
    CustomUpdateUniformsCallback() {}


    ~CustomUpdateUniformsCallback() {};
    virtual void operator()(osg::Node* node, osg::NodeVisitor* nv)
    {
        std::cout<<"CustomUpdateUniformsCallback "<<std::endl;
    }

};


void DrawFunc::createGeometryShaderProgram(osg::ref_ptr<osg::Geometry> pGeom, const tagGeodeParams &params)
{
    if(pGeom.valid() &&
        (!params.vspath.empty()||
         !params.gspath.empty()||
         !params.fspath.empty()))
    {
        // 设置几何着色器
        osg::ref_ptr<osg::Program> program = new osg::Program;

        if(!params.vspath.empty())
        {
            auto _vertexShader = osgDB::readRefShaderFile(osg::Shader::VERTEX, params.vspath);
            program->addShader(_vertexShader.get());
//            std::cout<<"add vs shader "<<params.vspath<<std::endl;
        }
        if(!params.gspath.empty())
        {
            auto _geometryShader = osgDB::readRefShaderFile(osg::Shader::GEOMETRY, params.gspath);
            program->addShader(_geometryShader.get());
//            std::cout<<"add gs shader "<<params.gspath<<std::endl;
        }
        if(!params.fspath.empty())
        {
            auto _fragmentShader = osgDB::readRefShaderFile(osg::Shader::FRAGMENT, params.fspath);
            program->addShader(_fragmentShader.get());
//            std::cout<<"add fs shader "<<params.fspath<<std::endl;
        }
        // 创建Uniform并设置值
        pGeom->getOrCreateStateSet()->setAttributeAndModes(program);
    }
}

osg::ref_ptr<osg::Program> DrawFunc::creatShaderProgram(const std::tuple<std::string, std::string, std::string> &shaderpath)
{
    if((!std::get<0>(shaderpath).empty()||
         !std::get<1>(shaderpath).empty()||
         !std::get<2>(shaderpath).empty()))
    {
        // 设置几何着色器
        osg::ref_ptr<osg::Program> program = new osg::Program;

        if(!std::get<0>(shaderpath).empty())
        {
            auto _vertexShader = osgDB::readRefShaderFile(osg::Shader::VERTEX, std::get<0>(shaderpath));
            program->addShader(_vertexShader.get());
            //            std::cout<<"add vs shader "<<params.vspath<<std::endl;
        }
        if(!std::get<1>(shaderpath).empty())
        {
            auto _geometryShader = osgDB::readRefShaderFile(osg::Shader::GEOMETRY, std::get<1>(shaderpath));
            program->addShader(_geometryShader.get());
            //            std::cout<<"add gs shader "<<params.gspath<<std::endl;
        }
        if(!std::get<2>(shaderpath).empty())
        {
            auto _fragmentShader = osgDB::readRefShaderFile(osg::Shader::FRAGMENT, std::get<2>(shaderpath));
            program->addShader(_fragmentShader.get());
            //            std::cout<<"add fs shader "<<params.fspath<<std::endl;
        }
        return program;
    }
    return nullptr;
}

void DrawFunc::nodeUpdateText(osg::Node *pNode, const osg::Vec3d &pos, const std::string &showText, osg::Vec4 color, bool bOutLine, osg::Vec4 outLineColor,float foutLineSize , float DescSize, bool bRenderBin, bool bScale, bool bTransparent)
{
    if(nullptr == pNode)
    {
        return;
    }

    osg::ref_ptr<GraphicUtil::TextNode>  pTextNode = dynamic_cast<GraphicUtil::TextNode*>(pNode);
    if(pTextNode)
    {
        pTextNode->setText(showText);
        pTextNode->setPosition(pos);
        pTextNode->setColor(color);
        pTextNode->setSize(DescSize);
        pTextNode->setOutLine(bOutLine);
        pTextNode->setOutLineColor(outLineColor);
        pTextNode->setOutLineSize(foutLineSize);
        pTextNode->setRenderBin(bRenderBin);
        pTextNode->setScale(bScale);
        pTextNode->setbTransparent(bTransparent);
    }
}


// utility uniform functions
// ------------------------------------------------------------------------
void DrawFunc::setBool(osg::ref_ptr<osg::Node> node, const std::string &name, bool value)
{
    osg::ref_ptr<osg::Uniform> _uniform = node->getOrCreateStateSet()->getUniform(name);
    if(_uniform)
    {
        _uniform->set((bool)(value));
    }
    else
    {
        osg::ref_ptr<osg::Uniform> _uniform_tmp = new osg::Uniform(name.c_str(), value);
        node->getOrCreateStateSet()->addUniform(_uniform_tmp);
    }
}
void DrawFunc::setInt(osg::ref_ptr<osg::Node> node, const std::string &name, int value)
{
    osg::ref_ptr<osg::Uniform> _uniform = node->getOrCreateStateSet()->getUniform(name);
    if(_uniform)
    {
        _uniform->set((int)(value));
    }
    else
    {
        osg::ref_ptr<osg::Uniform> _uniform_tmp = new osg::Uniform(name.c_str(), value);
        node->getOrCreateStateSet()->addUniform(_uniform_tmp);
    }
}

void DrawFunc::setFloat(osg::ref_ptr<osg::Node> node, const std::string &name, float value)
{
    osg::ref_ptr<osg::Uniform> _uniform = node->getOrCreateStateSet()->getUniform(name);
    if(_uniform)
    {
        _uniform->set((float)(value));
    }
    else
    {
        osg::ref_ptr<osg::Uniform> _uniform_tmp = new osg::Uniform(name.c_str(), value);
        node->getOrCreateStateSet()->addUniform(_uniform_tmp);
    }
}

void DrawFunc::setDouble(osg::ref_ptr<osg::Node> node, const std::string &name, double value)
{
    osg::ref_ptr<osg::Uniform> _uniform = node->getOrCreateStateSet()->getUniform(name);
    if(_uniform)
    {
        _uniform->set((double)(value));
    }
    else
    {
        osg::ref_ptr<osg::Uniform> _uniform_tmp = new osg::Uniform(name.c_str(), value);
        node->getOrCreateStateSet()->addUniform(_uniform_tmp);
    }
}

void DrawFunc::setVec2f(osg::ref_ptr<osg::Node> node, const std::string &name, const osg::Vec2f &value)
{
    osg::ref_ptr<osg::Uniform> _uniform = node->getOrCreateStateSet()->getUniform(name);
    if(_uniform)
    {
        _uniform->set((osg::Vec2f)(value));
    }
    else
    {
        osg::ref_ptr<osg::Uniform> _uniform_tmp = new osg::Uniform(name.c_str(), value);
        node->getOrCreateStateSet()->addUniform(_uniform_tmp);
    }
}

void DrawFunc::setVec2d(osg::ref_ptr<osg::Node> node, const std::string &name, const osg::Vec2d &value)
{
    osg::ref_ptr<osg::Uniform> _uniform = node->getOrCreateStateSet()->getUniform(name);
    if(_uniform)
    {
        _uniform->set((osg::Vec2d)(value));
    }
    else
    {
        osg::ref_ptr<osg::Uniform> _uniform_tmp = new osg::Uniform(name.c_str(), value);
        node->getOrCreateStateSet()->addUniform(_uniform_tmp);
    }
}

void DrawFunc::setVec3f(osg::ref_ptr<osg::Node> node, const std::string &name, const osg::Vec3f &value)
{
    osg::ref_ptr<osg::Uniform> _uniform = node->getOrCreateStateSet()->getUniform(name);
    if(_uniform)
    {
        _uniform->set((osg::Vec3f)(value));
    }
    else
    {
        osg::ref_ptr<osg::Uniform> _uniform_tmp = new osg::Uniform(name.c_str(), value);
        node->getOrCreateStateSet()->addUniform(_uniform_tmp);
    }
}
// ------------------------------------------------------------------------
void DrawFunc::setVec3d(osg::ref_ptr<osg::Node> node, const std::string &name, const osg::Vec3d &value)
{
    osg::ref_ptr<osg::Uniform> _uniform = node->getOrCreateStateSet()->getUniform(name);
    if(_uniform)
    {
        _uniform->set((osg::Vec3d)(value));
    }
    else
    {
        osg::ref_ptr<osg::Uniform> _uniform_tmp = new osg::Uniform(name.c_str(), value);
        node->getOrCreateStateSet()->addUniform(_uniform_tmp);
    }
}

void DrawFunc::setVec4f(osg::ref_ptr<osg::Node> node, const std::string &name, const osg::Vec4f &value)
{
    osg::ref_ptr<osg::Uniform> _uniform = node->getOrCreateStateSet()->getUniform(name);
    if(_uniform)
    {
        _uniform->set((osg::Vec4f)(value));
    }
    else
    {
        osg::ref_ptr<osg::Uniform> _uniform_tmp = new osg::Uniform(name.c_str(), value);
        node->getOrCreateStateSet()->addUniform(_uniform_tmp);
    }
}

// ------------------------------------------------------------------------
void DrawFunc::setVec4d(osg::ref_ptr<osg::Node> node, const std::string &name, const osg::Vec4d &value)
{
    osg::ref_ptr<osg::Uniform> _uniform = node->getOrCreateStateSet()->getUniform(name);
    if(_uniform)
    {
        _uniform->set((osg::Vec4d)(value));
    }
    else
    {
        osg::ref_ptr<osg::Uniform> _uniform_tmp = new osg::Uniform(name.c_str(), value);
        node->getOrCreateStateSet()->addUniform(_uniform_tmp);
    }
}

void DrawFunc::setMat2f(osg::ref_ptr<osg::Node> node, const std::string &name, const osg::Matrix2 &mat)
{
    osg::ref_ptr<osg::Uniform> _uniform = node->getOrCreateStateSet()->getUniform(name);
    if(_uniform)
    {
        _uniform->set((osg::Matrix2)(mat));
    }
    else
    {
        osg::ref_ptr<osg::Uniform> _uniform_tmp = new osg::Uniform(name.c_str(), mat);
        node->getOrCreateStateSet()->addUniform(_uniform_tmp);
    }
}

// ------------------------------------------------------------------------
void DrawFunc::setMat2d(osg::ref_ptr<osg::Node> node, const std::string &name, const osg::Matrix2d &mat)
{
    osg::ref_ptr<osg::Uniform> _uniform = node->getOrCreateStateSet()->getUniform(name);
    if(_uniform)
    {
        _uniform->set((osg::Matrix2d)(mat));
    }
    else
    {
        osg::ref_ptr<osg::Uniform> _uniform_tmp = new osg::Uniform(name.c_str(), mat);
        node->getOrCreateStateSet()->addUniform(_uniform_tmp);
    }
}

void DrawFunc::setMat3f(osg::ref_ptr<osg::Node> node, const std::string &name, const osg::Matrix3 &mat)
{
    osg::ref_ptr<osg::Uniform> _uniform = node->getOrCreateStateSet()->getUniform(name);
    if(_uniform)
    {
        _uniform->set((osg::Matrix3)(mat));
    }
    else
    {
        osg::ref_ptr<osg::Uniform> _uniform_tmp = new osg::Uniform(name.c_str(), mat);
        node->getOrCreateStateSet()->addUniform(_uniform_tmp);
    }
}

void DrawFunc::setMat3d(osg::ref_ptr<osg::Node> node, const std::string &name, const osg::Matrix3d &mat)
{
    osg::ref_ptr<osg::Uniform> _uniform = node->getOrCreateStateSet()->getUniform(name);
    if(_uniform)
    {
        _uniform->set((osg::Matrix3d)(mat));
    }
    else
    {
        osg::ref_ptr<osg::Uniform> _uniform_tmp = new osg::Uniform(name.c_str(), mat);
        node->getOrCreateStateSet()->addUniform(_uniform_tmp);
    }
}

void DrawFunc::setMat4f(osg::ref_ptr<osg::Node> node, const std::string &name, const osg::Matrixf &mat)
{
    osg::ref_ptr<osg::Uniform> _uniform = node->getOrCreateStateSet()->getUniform(name);
    if(_uniform)
    {
        _uniform->set((osg::Matrixf)(mat));
    }
    else
    {
        osg::ref_ptr<osg::Uniform> _uniform_tmp = new osg::Uniform(name.c_str(), mat);
        node->getOrCreateStateSet()->addUniform(_uniform_tmp);
    }
}

void DrawFunc::setMat4d(osg::ref_ptr<osg::Node> node, const std::string &name, const osg::Matrixd &mat)
{
    osg::ref_ptr<osg::Uniform> _uniform = node->getOrCreateStateSet()->getUniform(name);
    if(_uniform)
    {
        _uniform->set((osg::Matrixd)(mat));
    }
    else
    {
        osg::ref_ptr<osg::Uniform> _uniform_tmp = new osg::Uniform(name.c_str(), mat);
        node->getOrCreateStateSet()->addUniform(_uniform_tmp);
    }
}


//#define USING_FOLLOW_TRACKING
void DrawFunc::translatePlanetNode(osg::Node *pNode,const osg::Vec3d &transPos)
{
    if(pNode)
    {
        osg::ref_ptr<osg::MatrixTransform> planetTransform = dynamic_cast<osg::MatrixTransform*>(pNode);
        if(planetTransform.valid())
        {
            osg::Matrix matrixold = planetTransform->getMatrix();
            osg::Quat oldrotate = matrixold.getRotate();
            osg::Vec3d oldtrans = matrixold.getTrans();
//            osg::Vec3d oldscale =matrixold.getScale();
#if 0
            osg::Vec3d center = planetTransform->getBound().center();
            osg::Matrix matrixTmp = planetTransform->getMatrix();
            //先平移到原点
            matrixTmp *= osg::Matrix::translate(-center);
#else
            osg::Matrix matrixTmp = osg::Matrix::identity();
#endif
            matrixTmp.makeRotate(oldrotate);
            matrixTmp.makeTranslate(transPos);
            //            matrixTmp.makeScale(oldscale);
            planetTransform->setMatrix(matrixTmp);

#ifdef USING_FOLLOW_TRACKING
            {
                double _planet_coordinate_radius;
                planetTransform->getChild(0)->getUserValue(PLANET_RADIUS_COORDINATE, _planet_coordinate_radius);
                double _distance = m_eye_dis*5;
                osg::Vec3d global_lookAtDirect = (oldtrans - transPos);
                global_lookAtDirect.normalize();
                osg::Matrixd eye_transfrom_matrix = osg::Matrixd::identity();
                //                eye_transfrom_matrix*=osg::Matrix::rotate(osg::DegreesToRadians(90.0), osg::Z_AXIS);
                eye_transfrom_matrix.makeTranslate(global_lookAtDirect * _distance);

                osg::Vec3d camera_eye = transPos + osg::Vec3d(0,0,0) * eye_transfrom_matrix;

                tagCameraViewInfo cameraView;
                cameraView.m_cameraEye = getPlanetCoordinatesToBaseCoordinates(camera_eye);
                cameraView.m_cameraCenter = getPlanetCoordinatesToBaseCoordinates(transPos);
                cameraView.m_cameraUp = _cameraUp;

                setCameraFocus(cameraView);
            }
#endif
        }
    }
}

void DrawFunc::rotatePlanetNode(osg::Node *pNode,const osg::Vec3d &eulerAngles)
{
    if(pNode)
    {
        osg::ref_ptr<osg::MatrixTransform> planetTransform = dynamic_cast<osg::MatrixTransform*>(pNode);
        if(planetTransform.valid())
        {
//            osg::Vec3d center = planetTransform->getBound().center();
            osg::Matrix transformsmatrix = osg::Matrix::identity();

            osg::Matrix matrixold = planetTransform->getMatrix();
            //先平移到原点
            osg::Vec3d oldtrans = matrixold.getTrans();
            osg::Vec3d oldscale = matrixold.getScale();

//#ifdef ROTATE_QUAT
//
//            //根据欧拉角计算四元数
//            auto quat = DrawFunc::getquat(glm::vec3(osg::DegreesToRadians(eulerAngles.x()), osg::DegreesToRadians(eulerAngles.y()), osg::DegreesToRadians(eulerAngles.z())));
//            //            osg::Quat osgquat;
//            //            osgquat.makeRotate(osg::DegreesToRadians(eulerAngles.x()), osg::X_AXIS,
//            //                               osg::DegreesToRadians(eulerAngles.y()), osg::Y_AXIS,
//            //                               osg::DegreesToRadians(eulerAngles.z()), osg::Z_AXIS);
//            auto osgquat = osg::Quat(quat.x, quat.y, quat.z, quat.w);
//            transformsmatrix *= osg::Matrix::rotate(osgquat);
//#else
#if 1
            transformsmatrix *= osg::Matrix::rotate(osg::DegreesToRadians(eulerAngles.z()), osg::Z_AXIS);
            transformsmatrix *= osg::Matrix::rotate(osg::DegreesToRadians(eulerAngles.x()), osg::X_AXIS);
            transformsmatrix *= osg::Matrix::rotate(osg::DegreesToRadians(eulerAngles.y()), osg::Y_AXIS);
#else
            transformsmatrix *= osg::Matrix::rotate(osg::DegreesToRadians(eulerAngles.x()),osg::X_AXIS ,
                                                    osg::DegreesToRadians(eulerAngles.y()),osg::Y_AXIS ,
                                                    osg::DegreesToRadians(eulerAngles.z()),osg::Z_AXIS);
#endif
//#endif
    //从原点平移到原来的位置
            transformsmatrix *= osg::Matrix::scale(oldscale);
            transformsmatrix *= osg::Matrix::translate(oldtrans);
            planetTransform->setMatrix(transformsmatrix);
        }
    }

}

void DrawFunc::scalePlanetNode(osg::Node *pNode, const osg::Vec3d &fscalef)
{
    if(pNode)
    {
        osg::ref_ptr<osg::MatrixTransform> planetTransform = dynamic_cast<osg::MatrixTransform*>(pNode);
        if(planetTransform.valid())
        {
            osg::Matrix matrixold = planetTransform->getMatrix();

            osg::Quat oldrotate = matrixold.getRotate();
            osg::Vec3d oldtrans = matrixold.getTrans();
            osg::Vec3d oldscale =matrixold.getScale();
            osg::Matrix matrixTmp = osg::Matrix::identity();
            matrixTmp.makeRotate(oldrotate);
            matrixTmp.makeTranslate(oldtrans);
            matrixTmp.makeScale(fscalef);
            //            matrixold *= osg::Matrix::scale(fscalef);
            planetTransform->setMatrix(matrixTmp);
        }
    }
}



void DrawFunc::nodeUpdateLines(osg::Node *pNode, const std::vector<tagGeodeParams> &geodeparams)
{
    if(pNode && geodeparams.size() > 0)
    {
        const tagGeodeParams & line = geodeparams.at(0);
        osg::Geode* pGeode = pNode->asGeode();
        if(pGeode && pGeode->getNumDrawables() > 0)
        {
            osg::Drawable * pGeomDrawable = pGeode->getDrawable(0);
            if(pGeomDrawable)
            {
                osg::Geometry*  pGeom = pGeomDrawable->asGeometry();
                if(pGeom)
                {
                    osg::Vec3Array* pVertexes = nullptr;
                    osg::Vec4Array* pColors = nullptr;
                    osg::Vec3Array* pNormals = nullptr;
                    //////////////////////////////////////////////////////////////////////////
                    osg::Array * pVertexesArray = pGeom->getVertexArray();
                    if(pVertexesArray)
                    {
                        pVertexes = dynamic_cast<osg::Vec3Array*>(pVertexesArray);
                    }
                    //////////////////////////////////////////////////////////////////////////
                    osg::Array * pColorsArray = pGeom->getColorArray();
                    if(pColorsArray)
                    {
                        pColors = dynamic_cast<osg::Vec4Array*>(pColorsArray);
                    }
                    else
                    {
                        if(!line.colors.empty())
                        {
                            pColors = new osg::Vec4Array;//颜色数组
                            if(line.colors.empty() || line.colors.size() == 1 || line.colors.size() != line.vertexes.size())
                            {
                                if(line.colors.empty() || line.colors.size() == 1)
                                {
                                    pGeom->setColorArray(pColors);
                                    pGeom->setColorBinding(osg::Geometry::BIND_OVERALL);
                                }
                                else
                                {
                                    if(line.colors.size() == line.drawarrays.size() ||
                                        line.colors.size() == line.drawindices.size()  ||
                                        line.colors.size() == line.drawarrays.size() + line.drawindices.size())
                                    {
                                        pGeom->setColorArray(pColors);
                                        pGeom->setColorBinding(osg::Geometry::BIND_PER_PRIMITIVE_SET);
                                    }
                                    else
                                    {
                                        pGeom->setColorArray(pColors);
                                        pGeom->setColorBinding(osg::Geometry::BIND_OVERALL);
                                    }
                                }
                            }
                            else
                            {
                                pGeom->setColorArray(pColors);
                                pGeom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
                            }
                        }
                    }
                    //////////////////////////////////////////////////////////////////////////
                    osg::Array * pNormalsArray = pGeom->getNormalArray();
                    if(pNormalsArray)
                    {
                        pNormals = dynamic_cast<osg::Vec3Array*>(pNormalsArray);
                    }
                    else
                    {
                        if(!line.normals.empty())
                        {
                            pNormals = new osg::Vec3Array;//法线数组
                            if(line.normals.empty() || line.normals.size() == 1 || line.normals.size() != line.vertexes.size())
                            {
                                if(line.normals.empty() || line.normals.size() == 1)
                                {
                                    pGeom->setNormalArray(pNormals);
                                    pGeom->setNormalBinding(osg::Geometry::BIND_OVERALL);
                                }
                                else
                                {
                                    if(line.normals.size() == line.drawarrays.size() ||
                                        line.normals.size() == line.drawindices.size()  ||
                                        line.normals.size() == line.drawarrays.size() + line.drawindices.size())
                                    {
                                        pGeom->setNormalArray(pNormals);
                                        pGeom->setNormalBinding(osg::Geometry::BIND_PER_PRIMITIVE_SET);
                                    }
                                    else
                                    {
                                        pGeom->setNormalArray(pNormals);
                                        pGeom->setNormalBinding(osg::Geometry::BIND_OVERALL);
                                    }
                                }
                            }
                            else
                            {
                                pGeom->setNormalArray(pNormals);
                                pGeom->setNormalBinding(osg::Geometry::BIND_PER_VERTEX);
                            }
                        }
                    }
                    //////////////////////////////////////////////////////////////////////////

                    if(pVertexes)
                    {
                        if(!pVertexes->empty())
                        {
                            pVertexes->clear();
                        }
                        if(pColors && !pColors->empty())
                        {
                            pColors->clear();
                        }
                        //                        if(pNormals && !pNormals->empty())
                        //                        {
                        //                            pNormals->clear();
                        //                        }


                        if(pColors && pGeom->getColorBinding() == osg::Geometry::BIND_OVERALL)
                        {
                            if(!line.colors.empty())
                            {
                                if(!pColors->empty())
                                {
                                    pColors->resize(pVertexes->size(), pColors->back());
                                }
                                else
                                {
                                    pColors->resize(pVertexes->size(), osg::Vec4(1,0,0,1));
                                }
                                pGeom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
                            }
                        }

                        if(pNormals && pGeom->getNormalBinding() == osg::Geometry::BIND_OVERALL)
                        {
                            if(!line.normals.empty())
                            {
                                if(!pNormals->empty())
                                {
                                    pNormals->resize(pVertexes->size(), pNormals->back());
                                }
                                else
                                {
                                    pNormals->resize(pVertexes->size(), osg::Vec3d(0,1,0));
                                }

                                pGeom->setNormalBinding(osg::Geometry::BIND_PER_VERTEX);
                            }
                        }

                        ////////////////////////////////////////////////////////////////////////////////////////

                        auto startindex = pVertexes->size();
                        if (pVertexes && !line.vertexes.empty())
                        {
                            pVertexes->reserve(pVertexes->size() + line.vertexes.size());
                            pVertexes->insert(pVertexes->end(), line.vertexes.begin(), line.vertexes.end());
                        }

                        if(pColors && !line.colors.empty())
                        {
                            pColors->reserve(pColors->size() + line.colors.size());
                            pColors->insert(pColors->end(), line.colors.begin(), line.colors.end());
                        }

                        if(pNormals && !line.normals.empty())
                        {
                            pNormals->reserve(pNormals->size() + line.normals.size());
                            pNormals->insert(pNormals->end(), line.normals.begin(), line.normals.end());
                        }


                        ////////////////////////////////////////////////////////////////////////////////////////

                        if(pColors && pGeom->getColorBinding() == osg::Geometry::BIND_PER_VERTEX)
                        {
                            if(!pColors->empty() && pColors->size() != pVertexes->size())
                            {
                                pColors->reserve(pVertexes->size());
                                pColors->insert(pColors->end(), pColors->back());
                            }
                        }

                        if(pNormals && pGeom->getNormalBinding() == osg::Geometry::BIND_PER_VERTEX)
                        {
                            if(!pNormals->empty() && pNormals->size() != pVertexes->size())
                            {
                                pNormals->reserve(pVertexes->size());
                                pNormals->insert(pNormals->end(), pNormals->back());
                            }
                        }

                        ////////////////////////////////////////////////////////////////////////////////////////

                        pVertexes->dirty();
                        if(pColors)
                        {
                            pColors->dirty();
                        }
                        if(pNormals)
                        {
                            pNormals->dirty();
                        }

                        auto setStateAttribute=[&](osg::PrimitiveSet::Mode mode,const double &lineWidth)
                        {
                            osg::StateSet *pStateSet = pGeom->getOrCreateStateSet();
                            if(pStateSet)
                            {
                                if(mode == osg::PrimitiveSet::POINTS)
                                {
                                    osg::StateAttribute* pStateAttribute =  pStateSet->getAttribute(osg::StateAttribute::POINT);
                                    if(pStateAttribute)
                                    {
                                        osg::ref_ptr<osg::Point> pPoint = dynamic_cast<osg::Point*>(pStateAttribute);
                                        if(pPoint)
                                        {
                                            pPoint->setSize(lineWidth);
                                        }
                                        else
                                        {
                                            osg::ref_ptr<osg::Point> pt = new osg::Point(lineWidth);
                                            pStateSet->setAttributeAndModes(pt, osg::StateAttribute::ON);
                                        }
                                    }
                                    else
                                    {
                                        osg::ref_ptr<osg::Point> pt = new osg::Point(lineWidth);
                                        pStateSet->setAttributeAndModes(pt, osg::StateAttribute::ON);
                                    }
                                }
                                else if(mode == osg::PrimitiveSet::LINES || mode == osg::PrimitiveSet::LINE_STRIP || mode == osg::PrimitiveSet::LINE_LOOP)
                                {
                                    osg::StateAttribute* pStateAttribute =  pStateSet->getAttribute(osg::StateAttribute::LINEWIDTH);
                                    if(pStateAttribute)
                                    {
                                        osg::ref_ptr<osg::LineWidth> pLineWidth = dynamic_cast<osg::LineWidth*>(pStateAttribute);
                                        if(pLineWidth)
                                        {
                                            pLineWidth->setWidth(lineWidth);
                                        }
                                        else
                                        {
                                            osg::ref_ptr<osg::LineWidth> rpLineWidth = new osg::LineWidth(lineWidth);
                                            pStateSet->setAttributeAndModes(rpLineWidth, osg::StateAttribute::ON);
                                            pStateSet->setMode(GL_LINE_SMOOTH, osg::StateAttribute::ON);
                                        }
                                    }
                                    else
                                    {
                                        osg::ref_ptr<osg::LineWidth> rpLineWidth = new osg::LineWidth(lineWidth);
                                        pStateSet->setAttributeAndModes(rpLineWidth, osg::StateAttribute::ON);
                                        pStateSet->setMode(GL_LINE_SMOOTH, osg::StateAttribute::ON);
                                    }
                                }
                            }
                        };

                        if (!line.drawindices.empty() || !line.drawarrays.empty())
                        {
                            pGeom->removePrimitiveSet(0, pGeom->getNumPrimitiveSets());
                        }

                        for(int index = 0; index < line.drawarrays.size(); index++)
                        {
                            const tagGeodeParams::tagDrawArraysParams & _tagDrawArraysParams = line.drawarrays.at(index);
                            setStateAttribute(_tagDrawArraysParams.mode, _tagDrawArraysParams.mode == osg::PrimitiveSet::POINTS ? line.pointSize : line.lineWidth);
                            osg::ref_ptr<osg::DrawArrays> lineDrawArrays = new osg::DrawArrays(_tagDrawArraysParams.mode, startindex+_tagDrawArraysParams.startpos, _tagDrawArraysParams.count);
                            pGeom->addPrimitiveSet(lineDrawArrays);
                        }
                        for(int index = 0; index < line.drawindices.size(); index++)
                        {
                            const tagGeodeParams::tagDrawIndicesParams & _tagDrawIndicesParams = line.drawindices.at(index);
                            setStateAttribute(_tagDrawIndicesParams.mode, _tagDrawIndicesParams.mode == osg::PrimitiveSet::POINTS ? line.pointSize : line.lineWidth);
                            osg::ref_ptr<osg::DrawElementsUInt > lineDrawElementsUInt = new osg::DrawElementsUInt(_tagDrawIndicesParams.mode);
                            lineDrawElementsUInt->reserve(_tagDrawIndicesParams.indices.size());
#if 0
                           lineDrawElementsUInt->insert(lineDrawElementsUInt->end(), _tagDrawIndicesParams.indices.begin(), _tagDrawIndicesParams.indices.end());
#else
                            for(int i = 0;i < _tagDrawIndicesParams.indices.size(); i++)
                            {
                                lineDrawElementsUInt->push_back(startindex+_tagDrawIndicesParams.indices.at(i));
                            }
#endif
                            pGeom->addPrimitiveSet(lineDrawElementsUInt);
                        }
                        if(line.drawindices.empty() && line.drawarrays.empty())
                        {
                            osg::DrawArrays* pDrawArrays = nullptr;

                            if (pGeom->getNumPrimitiveSets() > 0)
                            {
                                osg::PrimitiveSet* pPrimitiveSet = pGeom->getPrimitiveSet(0);
                                if (pPrimitiveSet)
                                {
                                    pDrawArrays = dynamic_cast<osg::DrawArrays*>(pPrimitiveSet);
                                }
                            }

                            if (!pVertexes->empty())
                            {
                                if (pDrawArrays)
                                {
                                    pDrawArrays->set(line.mode, 0, pVertexes->size());
                                }
                                else
                                {
                                    osg::ref_ptr<osg::DrawArrays> lineDrawArrays = new osg::DrawArrays(line.mode, 0, pVertexes->size());
                                    pGeom->addPrimitiveSet(lineDrawArrays);
                                }
                            }
                            else
                            {
                                pGeom->removePrimitiveSet(0, pGeom->getNumPrimitiveSets());
                            }
                        }

                        pGeom->dirtyGLObjects();
                        pGeom->dirtyDisplayList();
                        pGeom->dirtyBound();
                        pGeode->dirtyBound();
                    }
                }
            }
        }
    }
}

void DrawFunc::nodeUpdateGrids(osg::ref_ptr<osg::Node> pPremeshNode, osg::ref_ptr<osg::Node> pIndexNode, int e_grid_type, const std::vector<tagGenrateGridParams> &grid_geometry)
{
    auto updatePremeshGrid=[&]()
    {
        osg::Geode* pGeode = pPremeshNode->asGeode();
        if(pGeode && pGeode->getNumDrawables() > 0)
        {
            osg::Drawable * pGeomDrawable = pGeode->getDrawable(0);
            if(pGeomDrawable)
            {
                osg::Geometry*  pGeom = pGeomDrawable->asGeometry();
                if(pGeom)
                {
//                    std::cout<<" update updatePremeshGrid"<<std::endl;
                    osg::ref_ptr<osg::Vec3Array> pVertexes = nullptr;
                    osg::ref_ptr<osg::Vec4Array> pColors = nullptr;
                    osg::ref_ptr<osg::DrawArrays> pDrawArrays = nullptr;
                    osg::Array * pVertexesArray = pGeom->getVertexArray();
                    if(pVertexesArray)
                    {
                        pVertexes = dynamic_cast<osg::Vec3Array*>(pVertexesArray);
                    }
                    osg::Array * pColorsArray = pGeom->getColorArray();
                    if(pColorsArray)
                    {
                        pColors = dynamic_cast<osg::Vec4Array*>(pColorsArray);
                    }
                    else
                    {
                        pColors = new osg::Vec4Array;//颜色数组
                        pGeom->setColorArray(pColors);
                        pGeom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
                    }

                    //////////////////////////////////////////////////////////////////////////

                    if (pGeom->getNumPrimitiveSets() > 0)
                    {
                        osg::PrimitiveSet * pPrimitiveSet = pGeom->getPrimitiveSet(0);
                        if(pPrimitiveSet)
                        {
                            pDrawArrays = dynamic_cast<osg::DrawArrays*>(pPrimitiveSet);
                        }
                    }

                    if(pVertexesArray && pColorsArray && pDrawArrays)
                    {
                        osg::ref_ptr<osg::Vec3dArray> front_topleft = nullptr;
                        osg::ref_ptr<osg::Vec3dArray> front_topright = nullptr;
                        osg::ref_ptr<osg::Vec3dArray> back_topleft = nullptr;
                        osg::ref_ptr<osg::Vec3dArray> back_topright = nullptr;

                        osg::ref_ptr<osg::Vec3dArray> front_bottomleft = nullptr;
                        osg::ref_ptr<osg::Vec3dArray> front_bottomright = nullptr;
                        osg::ref_ptr<osg::Vec3dArray> back_bottomleft = nullptr;
                        osg::ref_ptr<osg::Vec3dArray> back_bottomright = nullptr;

                        unsigned int baseindex = 8 + pGeom->getNumTexCoordArrays()-1;

                        auto get_array=[&](osg::ref_ptr<osg::Vec3dArray>& array,unsigned int index )
                        {
                            osg::Array * pArray = pGeom->getVertexAttribArray(index);
                            if(pArray)
                            {
                                array = dynamic_cast<osg::Vec3dArray*>(pArray);
                                return true;
                            }
                            return false;
                        };
                        /////////////////////////////////////////////////////////////////////////////////////////////////
                        baseindex++;
                        if(get_array(front_topleft, baseindex++) &&
                            get_array(front_topright, baseindex++) &&
                            get_array(back_topleft, baseindex++) &&
                            get_array(back_topright, baseindex++) &&
                            get_array(front_bottomleft, baseindex++) &&
                            get_array(front_bottomright, baseindex++) &&
                            get_array(back_bottomleft, baseindex++) &&
                            get_array(back_bottomright, baseindex++))
                        {
                            if(grid_geometry.empty())
                            {
                                pVertexes->clear();
                                pColors->clear();
                                front_topleft->clear();
                                front_topright->clear();
                                back_topleft->clear();
                                back_topright->clear();
                                front_bottomleft->clear();
                                front_bottomright->clear();
                                back_bottomleft->clear();
                                back_bottomright->clear();
                            }
                            else
                            {
                                pVertexes->resize(grid_geometry.size());
                                pColors->resize(grid_geometry.size());
                                front_topleft->resize(grid_geometry.size());
                                front_topright->resize(grid_geometry.size());
                                back_topleft->resize(grid_geometry.size());
                                back_topright->resize(grid_geometry.size());
                                front_bottomleft->resize(grid_geometry.size());
                                front_bottomright->resize(grid_geometry.size());
                                back_bottomleft->resize(grid_geometry.size());
                                back_bottomright->resize(grid_geometry.size());


                                for(int index = 0; index < grid_geometry.size(); index++)
                                {
                                    pVertexes->at(index) = grid_geometry.at(index).src_vertex;
                                    pColors->at(index) = grid_geometry.at(index).src_cl;
                                    const std::vector<tagGeodeParams>& lines = grid_geometry.at(index).gridlines;

                                    for(int j = 0; j < lines.size(); j++)
                                    {
                                        const tagGeodeParams & _geodeparam = lines.at(j);
                                        if(((e_grid_type & 0x01 && !(e_grid_type & 0x02 ))) ||
                                            ((e_grid_type & 0x01 && e_grid_type & 0x02 )))
                                        {
                                            front_topleft->at(index)=_geodeparam.vertexes.at(0);
                                            front_topright->at(index)=(_geodeparam.vertexes.at(1));
                                            back_topright->at(index)=(_geodeparam.vertexes.at(3));
                                            back_topleft->at(index)=(_geodeparam.vertexes.at(2));

                                            front_bottomleft->at(index)=(_geodeparam.vertexes.at(13));
                                            front_bottomright->at(index)=(_geodeparam.vertexes.at(12));
                                            back_bottomright->at(index)=(_geodeparam.vertexes.at(14));
                                            back_bottomleft->at(index)=(_geodeparam.vertexes.at(15));
                                        }
                                    }
                                }
                            }
                            pVertexes->dirty();
                            pColors->dirty();


                            front_topleft->dirty();
                            front_topright->dirty();
                            back_topleft->dirty();
                            back_topright->dirty();

                            front_bottomleft->dirty();
                            front_bottomright->dirty();
                            back_bottomleft->dirty();
                            back_bottomright->dirty();
                            pDrawArrays->set(osg::PrimitiveSet::POINTS, 0, pVertexes->size());
                            pGeom->dirtyGLObjects();
                            pGeom->dirtyDisplayList();
                            pGeom->dirtyBound();
                            pGeode->dirtyBound();
                        }
                    }
                }
            }
        }
    };

    auto updateIndexGrid=[&]()
    {
        osg::Geode* pGeode = pIndexNode->asGeode();
        if(pGeode && pGeode->getNumDrawables() > 0)
        {
            osg::Drawable * pGeomDrawable = pGeode->getDrawable(0);
            if(pGeomDrawable)
            {
                osg::Geometry*  pGeom = pGeomDrawable->asGeometry();
                if(pGeom)
                {
//                    std::cout<<" update updateIndexGrid"<<std::endl;
                    osg::ref_ptr<osg::Vec3Array> pVertexes = nullptr;
                    osg::ref_ptr<osg::Vec4Array> pColors = nullptr;
                    osg::ref_ptr<osg::DrawArrays> pDrawArrays = nullptr;
                    osg::Array * pVertexesArray = pGeom->getVertexArray();
                    if(pVertexesArray)
                    {
                        pVertexes = dynamic_cast<osg::Vec3Array*>(pVertexesArray);
                    }
                    osg::Array * pColorsArray = pGeom->getColorArray();
                    if(pColorsArray)
                    {
                        pColors = dynamic_cast<osg::Vec4Array*>(pColorsArray);
                    }
                    else
                    {
                        pColors = new osg::Vec4Array;//颜色数组
                        pGeom->setColorArray(pColors);
                        pGeom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
                    }

                    //////////////////////////////////////////////////////////////////////////

                    if (pGeom->getNumPrimitiveSets() > 0)
                    {
                        osg::PrimitiveSet * pPrimitiveSet = pGeom->getPrimitiveSet(0);
                        if(pPrimitiveSet)
                        {
                            pDrawArrays = dynamic_cast<osg::DrawArrays*>(pPrimitiveSet);
                        }
                    }
                    if(pVertexesArray && pColorsArray && pDrawArrays)
                    {
                        osg::ref_ptr<osg::Vec3dArray> front_topleft = nullptr;
                        osg::ref_ptr<osg::Vec3dArray> front_topright = nullptr;
                        osg::ref_ptr<osg::Vec3dArray> back_topleft = nullptr;
                        osg::ref_ptr<osg::Vec3dArray> back_topright = nullptr;

                        osg::ref_ptr<osg::Vec3dArray> front_bottomleft = nullptr;
                        osg::ref_ptr<osg::Vec3dArray> front_bottomright = nullptr;
                        osg::ref_ptr<osg::Vec3dArray> back_bottomleft = nullptr;
                        osg::ref_ptr<osg::Vec3dArray> back_bottomright = nullptr;

                        unsigned int baseindex = 8 + pGeom->getNumTexCoordArrays()-1;

                        auto get_array=[&](osg::ref_ptr<osg::Vec3dArray>& array,unsigned int index )
                        {
                            osg::Array * pArray = pGeom->getVertexAttribArray(index);
                            if(pArray)
                            {
                                array = dynamic_cast<osg::Vec3dArray*>(pArray);
                                return true;
                            }
                            return false;
                        };
                        /////////////////////////////////////////////////////////////////////////////////////////////////
                        baseindex++;
                        if(get_array(front_topleft, baseindex++) &&
                            get_array(front_topright, baseindex++) &&
                            get_array(back_topleft, baseindex++) &&
                            get_array(back_topright, baseindex++) &&
                            get_array(front_bottomleft, baseindex++) &&
                            get_array(front_bottomright, baseindex++) &&
                            get_array(back_bottomleft, baseindex++) &&
                            get_array(back_bottomright, baseindex++))
                        {
                            if(grid_geometry.empty())
                            {
                                pVertexes->clear();
                                pColors->clear();
                                front_topleft->clear();
                                front_topright->clear();
                                back_topleft->clear();
                                back_topright->clear();
                                front_bottomleft->clear();
                                front_bottomright->clear();
                                back_bottomleft->clear();
                                back_bottomright->clear();
                            }
                            else
                            {
                                pVertexes->resize(grid_geometry.size());
                                pColors->resize(grid_geometry.size());
                                front_topleft->resize(grid_geometry.size());
                                front_topright->resize(grid_geometry.size());
                                back_topleft->resize(grid_geometry.size());
                                back_topright->resize(grid_geometry.size());
                                front_bottomleft->resize(grid_geometry.size());
                                front_bottomright->resize(grid_geometry.size());
                                back_bottomleft->resize(grid_geometry.size());
                                back_bottomright->resize(grid_geometry.size());


                                for(int index = 0; index < grid_geometry.size(); index++)
                                {
                                    pVertexes->at(index) = grid_geometry.at(index).src_vertex;
                                    pColors->at(index) = grid_geometry.at(index).src_cl;
                                    const std::vector<tagGeodeParams>& lines = grid_geometry.at(index).gridlines;

                                    for(int j = 0; j < lines.size(); j++)
                                    {
                                        const tagGeodeParams & _geodeparam = lines.at(j);
                                        if((e_grid_type & 0x02 && !(e_grid_type & 0x01 )))
                                        {
                                            front_topleft->at(index)=_geodeparam.vertexes.at(0);
                                            front_topright->at(index)=(_geodeparam.vertexes.at(1));
                                            back_topright->at(index)=(_geodeparam.vertexes.at(3));
                                            back_topleft->at(index)=(_geodeparam.vertexes.at(2));

                                            front_bottomleft->at(index)=(_geodeparam.vertexes.at(13));
                                            front_bottomright->at(index)=(_geodeparam.vertexes.at(12));
                                            back_bottomright->at(index)=(_geodeparam.vertexes.at(14));
                                            back_bottomleft->at(index)=(_geodeparam.vertexes.at(15));
                                        }
                                        else if (e_grid_type & 0x01 && e_grid_type & 0x02 )
                                        {
                                            front_topleft->at(index)=_geodeparam.vertexes.at(24+0);
                                            front_topright->at(index)=(_geodeparam.vertexes.at(24+1));
                                            back_topright->at(index)=(_geodeparam.vertexes.at(24+3));
                                            back_topleft->at(index)=(_geodeparam.vertexes.at(24+2));

                                            front_bottomleft->at(index)=(_geodeparam.vertexes.at(24+13));
                                            front_bottomright->at(index)=(_geodeparam.vertexes.at(24+12));
                                            back_bottomright->at(index)=(_geodeparam.vertexes.at(24+14));
                                            back_bottomleft->at(index)=(_geodeparam.vertexes.at(24+15));
                                        }
                                    }
                                }
                            }

                            pVertexes->dirty();
                            pColors->dirty();


                            front_topleft->dirty();
                            front_topright->dirty();
                            back_topleft->dirty();
                            back_topright->dirty();

                            front_bottomleft->dirty();
                            front_bottomright->dirty();
                            back_bottomleft->dirty();
                            back_bottomright->dirty();

                            pDrawArrays->set(osg::PrimitiveSet::POINTS, 0, pVertexes->size());
                            pGeom->dirtyGLObjects();
                            pGeom->dirtyDisplayList();
                            pGeom->dirtyBound();
                            pGeode->dirtyBound();
                        }
                    }
                }
            }
        }
    };
    updatePremeshGrid();
    updateIndexGrid();
}


#if 0
void DrawFunc::nodeAppendLines(osg::Node *pNode, std::vector<tagGeodeParams> &&geodeparams,const osg::PrimitiveSet::Mode &mode )
{
    if(pNode)
    {
        osg::Geode* pGeode = pNode->asGeode();
        if(pGeode)
        {
            osg::Drawable * pGeomDrawable = pGeode->getDrawable(0);
            if(pGeomDrawable)
            {
                osg::Geometry*  pGeom = pGeomDrawable->asGeometry();
                if(pGeom)
                {
                    osg::Vec3Array* pVertexes = nullptr;
                    osg::Vec4Array* pColors = nullptr;
                    osg::Vec3Array* pNormals = nullptr;
                    //////////////////////////////////////////////////////////////////////////
                    osg::Array * pVertexesArray = pGeom->getVertexArray();
                    if(pVertexesArray)
                    {
                        pVertexes = dynamic_cast<osg::Vec3Array*>(pVertexesArray);
                    }
                    //////////////////////////////////////////////////////////////////////////
                    osg::Array * pColorsArray = pGeom->getColorArray();
                    if(pColorsArray)
                    {
                        pColors = dynamic_cast<osg::Vec4Array*>(pColorsArray);
                    }
                    //////////////////////////////////////////////////////////////////////////
                    osg::Array * pNormalsArray = pGeom->getNormalArray();
                    if(pNormalsArray)
                    {
                        pNormals = dynamic_cast<osg::Vec3Array*>(pNormalsArray);
                    }
                    //////////////////////////////////////////////////////////////////////////

                    if(mode == osg::PrimitiveSet::POINTS)
                    {
                        osg::DrawArrays* pDrawArrays = nullptr;

                        if (pGeom->getNumPrimitiveSets() > 0)
                        {
                            osg::PrimitiveSet * pPrimitiveSet = pGeom->getPrimitiveSet(0);
                            if(pPrimitiveSet)
                            {
                                pDrawArrays = dynamic_cast<osg::DrawArrays*>(pPrimitiveSet);
                            }
                        }
                        if(pVertexes && pColors && pNormals && pDrawArrays)
                        {
                            if(geodeparams.empty())
                            {
                                if(!pVertexes->empty())
                                {
                                    pVertexes->clear();
                                }
                                if(!pColors->empty())
                                {
                                    pColors->clear();
                                }
//                                if(!pNormals->empty())
//                                {
//                                    pNormals->clear();
//                                }
                            }
                            else
                            {
                                int vertexescout = 0;
                                int colorscout = 0;
                                int normalscout = 0;
                                auto linesize = geodeparams.size();
                                for (auto i = 0; i < linesize; ++i)
                                {
                                    const tagGeodeParams &line = geodeparams[i];
                                    vertexescout += line.vertexes.size();
                                    colorscout += line.colors.size();
                                    normalscout += line.normals.size();
                                }
                                if(vertexescout != 0)
                                {
                                    if(pGeom->getColorBinding() == osg::Geometry::BIND_OVERALL)
                                    {
                                        if(colorscout > 0)
                                        {
                                            if(!pColors->empty())
                                            {
                                                pColors->resize(pVertexes->size(), pColors->back());
                                            }
                                            else
                                            {
                                                pColors->resize(pVertexes->size(), osg::Vec4(1,0,0,1));
                                            }
                                            pGeom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
                                        }
                                    }

                                    if(pGeom->getNormalBinding() == osg::Geometry::BIND_OVERALL)
                                    {
                                        if(normalscout > 0)
                                        {
                                            if(!pNormals->empty())
                                            {
                                                pNormals->resize(pVertexes->size(), pNormals->back());
                                            }
                                            else
                                            {
                                                pNormals->resize(pVertexes->size(), osg::Vec3d(0,1,0));
                                            }
                                            pGeom->setNormalBinding(osg::Geometry::BIND_PER_VERTEX);
                                        }
                                    }

                                    for (auto i = 0; i < linesize; ++i)
                                    {
                                        const tagGeodeParams &line = geodeparams[i];

                                        pVertexes->reserve(pVertexes->size() + line.vertexes.size());
                                        pVertexes->insert(pVertexes->end(), line.vertexes.begin(), line.vertexes.end());

                                        pColors->reserve(pColors->size() + line.colors.size());
                                        pColors->insert(pColors->end(), line.colors.begin(), line.colors.end());
                                        if(!line.normals.empty())
                                        {
                                            pNormals->reserve(pNormals->size() + line.normals.size());
                                            pNormals->insert(pNormals->end(), line.normals.begin(), line.normals.end());
                                        }
                                    }


                                    ////////////////////////////////////////////////////////////////////////////////////////

                                    if(pGeom->getColorBinding() == osg::Geometry::BIND_PER_VERTEX)
                                    {
                                        if(!pColors->empty() && pColors->size() != pVertexes->size())
                                        {
                                            pColors->reserve(pVertexes->size());
                                            pColors->insert(pColors->end(), pColors->back());
                                        }
                                    }

                                    if(pGeom->getNormalBinding() == osg::Geometry::BIND_PER_VERTEX)
                                    {
                                        if(!pNormals->empty() && pNormals->size() != pVertexes->size())
                                        {
                                            pNormals->reserve(pVertexes->size());
                                            pNormals->insert(pNormals->end(), pNormals->back());
                                        }
                                    }

                                    ////////////////////////////////////////////////////////////////////////////////////////
                                }
                                else
                                {
                                    if(!pVertexes->empty())
                                    {
                                        pVertexes->clear();
                                    }
                                    if(colorscout == 0 && !pColors->empty())
                                    {
                                        pColors->clear();
                                    }
//                                    if(normalscout == 0 &&!pNormals->empty())
//                                    {
//                                        pNormals->clear();
//                                    }
                                }
                            }
                            pVertexes->dirty();
                            pColors->dirty();
                            pNormals->dirty();
                            pDrawArrays->set(mode, 0, pVertexes->size());
                            pGeom->dirtyGLObjects();
                            pGeom->dirtyDisplayList();
                            pGeom->dirtyBound();
                            pGeode->dirtyBound();
                        }
                    }
                    else if(mode == osg::PrimitiveSet::LINE_STRIP ||
                             mode == osg::PrimitiveSet::LINE_LOOP)
                    {
                        if(pVertexes && pColors && pNormals)
                        {
                            if(geodeparams.empty())
                            {
                                if(!pVertexes->empty())
                                {
                                    pVertexes->clear();
                                }
                                if(!pColors->empty())
                                {
                                    pColors->clear();
                                }

//                                if(!pNormals->empty())
//                                {
//                                    pNormals->clear();
//                                }
                                unsigned int NumPrimitiveSets = pGeom->getNumPrimitiveSets();
                                pGeom->removePrimitiveSet(0,NumPrimitiveSets);
                            }
                            else
                            {
                                int vertexescout = 0;
                                int colorscout = 0;
                                int normalscout = 0;
                                auto linesize = geodeparams.size();
                                for (auto i = 0; i < linesize; ++i)
                                {
                                    const tagGeodeParams &line = geodeparams[i];
                                    vertexescout += line.vertexes.size();
                                    colorscout += line.colors.size();
                                    normalscout += line.normals.size();
                                }
                                if(vertexescout != 0)
                                {
                                    if(pGeom->getColorBinding() == osg::Geometry::BIND_OVERALL)
                                    {
                                        if(colorscout > 0)
                                        {
                                            if(!pColors->empty())
                                            {
                                                pColors->resize(pVertexes->size(), pColors->back());
                                            }

                                            else
                                            {
                                                pColors->resize(pVertexes->size(), osg::Vec4(1,0,0,1));
                                            }
                                            pGeom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
                                        }
                                    }

                                    if(pGeom->getNormalBinding() == osg::Geometry::BIND_OVERALL)
                                    {
                                        if(normalscout > 0)
                                        {
                                            if(!pNormals->empty())
                                            {
                                                pNormals->resize(pVertexes->size(), pNormals->back());
                                            }
                                            else
                                            {
                                                pNormals->resize(pVertexes->size(), osg::Vec3d(0,1,0));
                                            }
                                            pGeom->setNormalBinding(osg::Geometry::BIND_PER_VERTEX);
                                        }
                                    }

                                    for (auto i = 0; i < linesize; ++i)
                                    {
                                        const tagGeodeParams &line = geodeparams[i];

                                        auto subsize = line.vertexes.size();
#if 0
                                        int pos = pVertexes->size();

                                        pVertexes->reserve(pVertexes->size() + line.vertexes.size());
                                        pVertexes->insert(pVertexes->end(), line.vertexes.begin(), line.vertexes.end());

                                        pColors->reserve(pColors->size() + line.colors.size());
                                        pColors->insert(pColors->end(), line.colors.begin(), line.colors.end());

                                        pNormals->reserve(pNormals->size() + line.normals.size());
                                        pNormals->insert(pNormals->end(), line.normals.begin(), line.normals.end());

                                        osg::ref_ptr<osg::DrawArrays> pDrawArrays = new osg::DrawArrays(mode, pos, subsize);
                                        pGeom->addPrimitiveSet(pDrawArrays);
#else
                                        osg::DrawElementsUInt* pDrawElementsUInt = new osg::DrawElementsUInt(mode);
                                        for (auto j = 0; j < subsize; ++j)
                                        {
                                            pDrawElementsUInt->push_back(pVertexes->size());
                                            pVertexes->push_back(line.vertexes.at(j));

                                            if(j < line.colors.size())
                                            {
                                                pColors->push_back(line.colors.at(j));
                                            }
                                            if(j < line.normals.size())
                                            {
                                                pNormals->push_back(line.normals.at(j));
                                            }
                                        }
                                        pGeom->addPrimitiveSet(pDrawElementsUInt);
#endif
                                    }

                                    ////////////////////////////////////////////////////////////////////////////////////////

                                    if(pGeom->getColorBinding() == osg::Geometry::BIND_PER_VERTEX)
                                    {
                                        if(!pColors->empty() && pColors->size() != pVertexes->size())
                                        {
                                            pColors->reserve(pVertexes->size());
                                            pColors->insert(pColors->end(), pColors->back());
                                        }
                                    }

                                    if(pGeom->getNormalBinding() == osg::Geometry::BIND_PER_VERTEX)
                                    {
                                        if(!pNormals->empty() && pNormals->size() != pVertexes->size())
                                        {
                                            pNormals->reserve(pVertexes->size());
                                            pNormals->insert(pNormals->end(), pNormals->back());
                                        }
                                    }

                                    ////////////////////////////////////////////////////////////////////////////////////////
                                }
                                else
                                {
                                    if(!pVertexes->empty())
                                    {
                                        pVertexes->clear();
                                    }
                                    if(!pColors->empty())
                                    {
                                        pColors->clear();
                                    }
//                                    if(!pNormals->empty())
//                                    {
//                                        pNormals->clear();
//                                    }
                                    unsigned int NumPrimitiveSets = pGeom->getNumPrimitiveSets();
                                    pGeom->removePrimitiveSet(0,NumPrimitiveSets);
                                }
                            }
                            pVertexes->dirty();
                            pColors->dirty();
                            pNormals->dirty();
                            pGeom->dirtyGLObjects();
                            pGeom->dirtyDisplayList();
                            pGeom->dirtyBound();
                            pGeode->dirtyBound();
                        }
                    }
                }
            }
        }
    }
}
#else
void DrawFunc::nodeAppendLines(osg::Node *pNode, const std::vector<tagGeodeParams> &geodeparams)
{
    if(pNode)
    {
        osg::Geode* pGeode = pNode->asGeode();
        if(pGeode && pGeode->getNumDrawables() > 0)
        {
            osg::Drawable * pGeomDrawable = pGeode->getDrawable(0);
            if(pGeomDrawable)
            {
                osg::Geometry*  pGeom = pGeomDrawable->asGeometry();
                if(pGeom)
                {
                    osg::Vec3Array* pVertexes = nullptr;
                    osg::Vec4Array* pColors = nullptr;
                    osg::Vec3Array* pNormals = nullptr;
                    //////////////////////////////////////////////////////////////////////////
                    osg::Array * pVertexesArray = pGeom->getVertexArray();
                    if(pVertexesArray)
                    {
                        pVertexes = dynamic_cast<osg::Vec3Array*>(pVertexesArray);
                    }
                    //////////////////////////////////////////////////////////////////////////
                    osg::Array * pColorsArray = pGeom->getColorArray();
                    if(pColorsArray)
                    {
                        pColors = dynamic_cast<osg::Vec4Array*>(pColorsArray);
                    }
                    //////////////////////////////////////////////////////////////////////////
                    osg::Array * pNormalsArray = pGeom->getNormalArray();
                    if(pNormalsArray)
                    {
                        pNormals = dynamic_cast<osg::Vec3Array*>(pNormalsArray);
                    }
                    //////////////////////////////////////////////////////////////////////////
                    if(pVertexes)
                    {
                        int vertexescout = 0;
                        int colorscout = 0;
                        int normalscout = 0;
                        auto linesize = geodeparams.size();
                        for (auto i = 0; i < linesize; ++i)
                        {
                            const tagGeodeParams &line = geodeparams[i];
                            vertexescout += line.vertexes.size();
                            colorscout += line.colors.size();
                            normalscout += line.normals.size();
                        }
                        if(colorscout > 0 && pColors == nullptr)
                        {
                            pColors = new osg::Vec4Array;//颜色数组
                            if(colorscout == 0 || colorscout == 1 ||colorscout != vertexescout)
                            {
                                if(colorscout == 0 || colorscout == 1 )
                                {
                                    pGeom->setColorArray(pColors);
                                    pGeom->setColorBinding(osg::Geometry::BIND_OVERALL);
                                }
                                else
                                {
                                    pGeom->setColorArray(pColors);
                                    pGeom->setColorBinding(osg::Geometry::BIND_OVERALL);
                                }
                            }
                            else
                            {
                                pGeom->setColorArray(pColors);
                                pGeom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
                            }
                        }

                        if(normalscout > 0 && pNormals == nullptr)
                        {
                            pNormals = new osg::Vec3Array;//法线数组
                            if(normalscout == 0 || normalscout == 1 || normalscout != vertexescout)
                            {
                                if(normalscout == 0 || normalscout == 1)
                                {
                                    pGeom->setNormalArray(pNormals);
                                    pGeom->setNormalBinding(osg::Geometry::BIND_OVERALL);
                                }
                                else
                                {
                                    pGeom->setNormalArray(pNormals);
                                    pGeom->setNormalBinding(osg::Geometry::BIND_OVERALL);
                                }
                            }
                            else
                            {
                                pGeom->setNormalArray(pNormals);
                                pGeom->setNormalBinding(osg::Geometry::BIND_PER_VERTEX);
                            }
                        }
                        if(geodeparams.empty() || vertexescout == 0)
                        {
                            if(!pVertexes->empty())
                            {
                                pVertexes->clear();
                            }
                            if(pColors && !pColors->empty())
                            {
                                pColors->clear();
                            }
                            //                                if(pNormals && !pNormals->empty())
                            //                                {
                            //                                    pNormals->clear();
                            //                                }

                            unsigned int NumPrimitiveSets = pGeom->getNumPrimitiveSets();
                            pGeom->removePrimitiveSet(0, NumPrimitiveSets);
                        }
                        else
                        {
                            if(pColors && pGeom->getColorBinding() == osg::Geometry::BIND_OVERALL)
                            {
                                if(colorscout > 0)
                                {
                                    if(!pColors->empty())
                                    {
                                        pColors->resize(pVertexes->size(), pColors->back());
                                    }
                                    else
                                    {
                                        pColors->resize(pVertexes->size(), osg::Vec4(1,0,0,1));
                                    }
                                    pGeom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
                                }
                            }

                            if(pNormals && pGeom->getNormalBinding() == osg::Geometry::BIND_OVERALL)
                            {
                                if(normalscout > 0)
                                {
                                    if(!pNormals->empty())
                                    {
                                        pNormals->resize(pVertexes->size(), pNormals->back());
                                    }
                                    else
                                    {
                                        pNormals->resize(pVertexes->size(), osg::Vec3d(0,1,0));
                                    }
                                    pGeom->setNormalBinding(osg::Geometry::BIND_PER_VERTEX);
                                }
                            }
                            ////////////////////////////////////////////////////////////////////////////////////////

                            auto setStateAttribute=[&](osg::PrimitiveSet::Mode mode,const double &lineWidth)
                            {
                                osg::StateSet *pStateSet = pGeom->getOrCreateStateSet();
                                if(pStateSet)
                                {
                                    if(mode == osg::PrimitiveSet::POINTS)
                                    {
                                        osg::StateAttribute* pStateAttribute =  pStateSet->getAttribute(osg::StateAttribute::POINT);
                                        if(pStateAttribute)
                                        {
                                            osg::ref_ptr<osg::Point> pPoint = dynamic_cast<osg::Point*>(pStateAttribute);
                                            if(pPoint)
                                            {
                                                pPoint->setSize(lineWidth);
                                            }
                                            else
                                            {
                                                osg::ref_ptr<osg::Point> pt = new osg::Point(lineWidth);
                                                pStateSet->setAttributeAndModes(pt, osg::StateAttribute::ON);
                                            }
                                        }
                                        else
                                        {
                                            osg::ref_ptr<osg::Point> pt = new osg::Point(lineWidth);
                                            pStateSet->setAttributeAndModes(pt, osg::StateAttribute::ON);
                                        }
                                    }
                                    else if(mode == osg::PrimitiveSet::LINES || mode == osg::PrimitiveSet::LINE_STRIP || mode == osg::PrimitiveSet::LINE_LOOP)
                                    {
                                        osg::StateAttribute* pStateAttribute =  pStateSet->getAttribute(osg::StateAttribute::LINEWIDTH);
                                        if(pStateAttribute)
                                        {
                                            osg::ref_ptr<osg::LineWidth> pLineWidth = dynamic_cast<osg::LineWidth*>(pStateAttribute);
                                            if(pLineWidth)
                                            {
                                                pLineWidth->setWidth(lineWidth);
                                            }
                                            else
                                            {
                                                osg::ref_ptr<osg::LineWidth> rpLineWidth = new osg::LineWidth(lineWidth);
                                                pStateSet->setAttributeAndModes(rpLineWidth, osg::StateAttribute::ON);
                                                pStateSet->setMode(GL_LINE_SMOOTH, osg::StateAttribute::ON);
                                            }
                                        }
                                        else
                                        {
                                            osg::ref_ptr<osg::LineWidth> rpLineWidth = new osg::LineWidth(lineWidth);
                                            pStateSet->setAttributeAndModes(rpLineWidth, osg::StateAttribute::ON);
                                            pStateSet->setMode(GL_LINE_SMOOTH, osg::StateAttribute::ON);
                                        }
                                    }
                                }
                            };

                            for (auto i = 0; i < linesize; ++i)
                            {
                                const tagGeodeParams &line = geodeparams[i];

                                auto appendNewPrimitiveSet=[&]()
                                {
                                    auto startindex = pVertexes->size();
                                    auto subsize = line.vertexes.size();

                                    pVertexes->reserve(pVertexes->size() + line.vertexes.size());
                                    pVertexes->insert(pVertexes->end(), line.vertexes.begin(), line.vertexes.end());

                                    if(pColors)
                                    {
                                        pColors->reserve(pColors->size() + line.colors.size());
                                        pColors->insert(pColors->end(), line.colors.begin(), line.colors.end());
                                    }

                                    if(pNormals)
                                    {
                                        pNormals->reserve(pNormals->size() + line.normals.size());
                                        pNormals->insert(pNormals->end(), line.normals.begin(), line.normals.end());
                                    }

                                    for(int index = 0; index < line.drawarrays.size(); index++)
                                    {
                                        const tagGeodeParams::tagDrawArraysParams & _tagDrawArraysParams = line.drawarrays.at(index);
                                        setStateAttribute(_tagDrawArraysParams.mode, _tagDrawArraysParams.mode == osg::PrimitiveSet::POINTS ? line.pointSize : line.lineWidth);
                                        osg::ref_ptr<osg::DrawArrays> lineDrawArrays = new osg::DrawArrays(_tagDrawArraysParams.mode, startindex+_tagDrawArraysParams.startpos, _tagDrawArraysParams.count);
                                        pGeom->addPrimitiveSet(lineDrawArrays);
                                    }
                                    for(int index = 0; index < line.drawindices.size(); index++)
                                    {
                                        const tagGeodeParams::tagDrawIndicesParams & _tagDrawIndicesParams = line.drawindices.at(index);

                                        setStateAttribute(_tagDrawIndicesParams.mode, _tagDrawIndicesParams.mode == osg::PrimitiveSet::POINTS ? line.pointSize : line.lineWidth);
                                        osg::ref_ptr<osg::DrawElementsUInt > lineDrawElementsUInt = new osg::DrawElementsUInt(_tagDrawIndicesParams.mode);
                                        lineDrawElementsUInt->reserve(_tagDrawIndicesParams.indices.size());
#if 0
                                       lineDrawElementsUInt->insert(lineDrawElementsUInt->end(), _tagDrawIndicesParams.indices.begin(), _tagDrawIndicesParams.indices.end());
#else
                                        for(int i = 0;i < _tagDrawIndicesParams.indices.size(); i++)
                                        {
                                            lineDrawElementsUInt->push_back(startindex+_tagDrawIndicesParams.indices.at(i));
                                        }
#endif
                                        pGeom->addPrimitiveSet(lineDrawElementsUInt);
                                    }

                                    if(line.drawarrays.empty() && line.drawindices.empty())
                                    {
                                        setStateAttribute(line.mode, line.mode == osg::PrimitiveSet::POINTS ? line.pointSize : line.lineWidth);
#if 0
                                osg::ref_ptr<osg::DrawArrays> pDrawArrays = new osg::DrawArrays(line.mode, startindex, subsize);
                                pGeom->addPrimitiveSet(pDrawArrays);
#else
                                        osg::DrawElementsUInt* pDrawElementsUInt = new osg::DrawElementsUInt(line.mode);
                                        for (auto j = startindex; j < startindex + subsize; ++j)
                                        {
                                            pDrawElementsUInt->push_back(j);
                                        }
                                        pGeom->addPrimitiveSet(pDrawElementsUInt);
#endif
                                    }
                                };

                                if(line.mode == osg::PrimitiveSet::POINTS)
                                {
                                    osg::DrawArrays* pDrawArrays = nullptr;
                                    if (pGeom->getNumPrimitiveSets() > 0)
                                    {
                                        osg::PrimitiveSet * pPrimitiveSet = pGeom->getPrimitiveSet(0);
                                        if(pPrimitiveSet)
                                        {
                                            pDrawArrays = dynamic_cast<osg::DrawArrays*>(pPrimitiveSet);
                                        }
                                    }
                                    if(pDrawArrays && pDrawArrays->getMode() == line.mode)
                                    {
                                        pVertexes->reserve(pVertexes->size() + line.vertexes.size());
                                        pVertexes->insert(pVertexes->end(), line.vertexes.begin(), line.vertexes.end());

                                        if(pColors)
                                        {
                                            pColors->reserve(pColors->size() + line.colors.size());
                                            pColors->insert(pColors->end(), line.colors.begin(), line.colors.end());
                                        }

                                        if(pNormals)
                                        {
                                            pNormals->reserve(pNormals->size() + line.normals.size());
                                            pNormals->insert(pNormals->end(), line.normals.begin(), line.normals.end());
                                        }
                                        pDrawArrays->set(line.mode, 0, pVertexes->size());

                                    }
                                    else
                                    {
                                        appendNewPrimitiveSet();
                                    }
                                }
                                else
                                {
                                    appendNewPrimitiveSet();
                                }
                            }
                            ////////////////////////////////////////////////////////////////////////////////////////
                            if(pColors && pGeom->getColorBinding() == osg::Geometry::BIND_PER_VERTEX)
                            {
                                if(!pColors->empty() && pColors->size() != pVertexes->size())
                                {
                                    pColors->reserve(pVertexes->size());
                                    pColors->insert(pColors->end(), pColors->back());
                                }
                            }
                            if(pNormals && pGeom->getNormalBinding() == osg::Geometry::BIND_PER_VERTEX)
                            {
                                if(!pNormals->empty() && pNormals->size() != pVertexes->size())
                                {
                                    pNormals->reserve(pVertexes->size());
                                    pNormals->insert(pNormals->end(), pNormals->back());
                                }
                            }
                            ////////////////////////////////////////////////////////////////////////////////////////
                        }

                        pVertexes->dirty();
                        if(pColors)
                        {
                            pColors->dirty();
                        }
                        if(pNormals)
                        {
                            pNormals->dirty();
                        }
                        pGeom->dirtyGLObjects();
                        pGeom->dirtyDisplayList();
                        pGeom->dirtyBound();
                        pGeode->dirtyBound();
                    }
                }
            }
        }
    }
}
#endif

void DrawFunc::updateOrbitLines(osg::Node *pNode, const std::vector<tagGeodeParams> &geodeparams)
{
    if(pNode && geodeparams.size() > 0)
    {
        const tagGeodeParams & line = geodeparams.at(0);
        osg::Geode* pGeode = pNode->asGeode();
        if(pGeode && pGeode->getNumDrawables() > 0)
        {
            bool _SATELLITIES_ORBIT_STATUS = false;
            int32_t _SATELLITIES_ORBIT_PTS_MAX_NUM = false;
            osg::Vec4 oldcl;
            pGeode->getUserValue<bool>(SATELLITIES_ORBIT_STATUS,_SATELLITIES_ORBIT_STATUS);
            pGeode->getUserValue<int32_t>(SATELLITIES_ORBIT_PTS_MAX,_SATELLITIES_ORBIT_PTS_MAX_NUM);
            pGeode->getUserValue<osg::Vec4>(SATELLITIES_ORBIT_PTS_CL_OLD,oldcl);

            int32_t _write_index = 0;

            pGeode->getUserValue<int32_t>("write_index",_write_index);

            osg::Drawable * pGeomDrawable = pGeode->getDrawable(0);
            if(pGeomDrawable && _SATELLITIES_ORBIT_STATUS)
            {
                osg::Geometry*  pGeom = pGeomDrawable->asGeometry();
                if(pGeom)
                {
                    osg::Vec3Array* pVertexes = nullptr;
                    osg::Vec4Array* pColors = nullptr;
                    osg::Vec3Array* pNormals = nullptr;
                    osg::DrawArrays* pDrawArrays = nullptr;
                    osg::DrawElementsUInt* pDrawElementsUInt = nullptr;
                    //////////////////////////////////////////////////////////////////////////
                    osg::Array * pVertexesArray = pGeom->getVertexArray();
                    if(pVertexesArray)
                    {
                        pVertexes = dynamic_cast<osg::Vec3Array*>(pVertexesArray);
                    }
                    //////////////////////////////////////////////////////////////////////////
                    osg::Array * pColorsArray = pGeom->getColorArray();
                    if(pColorsArray)
                    {
                        pColors = dynamic_cast<osg::Vec4Array*>(pColorsArray);
                    }
                    else
                    {
                        if(!line.colors.empty())
                        {
                            pColors = new osg::Vec4Array;//颜色数组
                            if(line.colors.empty() || line.colors.size() == 1 || line.colors.size() != line.vertexes.size())
                            {
                                if(line.colors.empty() || line.colors.size() == 1)
                                {
                                    pGeom->setColorArray(pColors);
                                    pGeom->setColorBinding(osg::Geometry::BIND_OVERALL);
                                }
                                else
                                {
                                    if(line.colors.size() == line.drawarrays.size() ||
                                        line.colors.size() == line.drawindices.size()  ||
                                        line.colors.size() == line.drawarrays.size() + line.drawindices.size())
                                    {
                                        pGeom->setColorArray(pColors);
                                        pGeom->setColorBinding(osg::Geometry::BIND_PER_PRIMITIVE_SET);
                                    }
                                    else
                                    {
                                        pGeom->setColorArray(pColors);
                                        pGeom->setColorBinding(osg::Geometry::BIND_OVERALL);
                                    }
                                }
                            }
                            else
                            {
                                pGeom->setColorArray(pColors);
                                pGeom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
                            }
                        }
                    }
                    //////////////////////////////////////////////////////////////////////////
                    osg::Array * pNormalsArray = pGeom->getNormalArray();
                    if(pNormalsArray)
                    {
                        pNormals = dynamic_cast<osg::Vec3Array*>(pNormalsArray);
                    }
                    else
                    {
                        if(!line.normals.empty())
                        {
                            pNormals = new osg::Vec3Array;//法线数组
                            if(line.normals.empty() || line.normals.size() == 1 || line.normals.size() != line.vertexes.size())
                            {
                                if(line.normals.empty() || line.normals.size() == 1)
                                {
                                    pGeom->setNormalArray(pNormals);
                                    pGeom->setNormalBinding(osg::Geometry::BIND_OVERALL);
                                }
                                else
                                {
                                    if(line.normals.size() == line.drawarrays.size() ||
                                        line.normals.size() == line.drawindices.size()  ||
                                        line.normals.size() == line.drawarrays.size() + line.drawindices.size())
                                    {
                                        pGeom->setNormalArray(pNormals);
                                        pGeom->setNormalBinding(osg::Geometry::BIND_PER_PRIMITIVE_SET);
                                    }
                                    else
                                    {
                                        pGeom->setNormalArray(pNormals);
                                        pGeom->setNormalBinding(osg::Geometry::BIND_OVERALL);
                                    }
                                }
                            }
                            else
                            {
                                pGeom->setNormalArray(pNormals);
                                pGeom->setNormalBinding(osg::Geometry::BIND_PER_VERTEX);
                            }
                        }
                    }
                    //////////////////////////////////////////////////////////////////////////
                    if (pGeom->getNumPrimitiveSets() > 0)
                    {
                        osg::PrimitiveSet * pPrimitiveSet = pGeom->getPrimitiveSet(0);
                        if(pPrimitiveSet)
                        {
                            pDrawArrays = dynamic_cast<osg::DrawArrays*>(pPrimitiveSet);
                        }
#if 1
                        if(pDrawArrays)
                        {
                            unsigned int NumPrimitiveSets = pGeom->getNumPrimitiveSets();
                            pGeom->removePrimitiveSet(0, NumPrimitiveSets);
                            pDrawElementsUInt = new osg::DrawElementsUInt(line.mode);
                            pGeom->addPrimitiveSet(pDrawElementsUInt);
                        }
                        else
                        {
                            pDrawElementsUInt = dynamic_cast<osg::DrawElementsUInt*>(pPrimitiveSet);
                        }
#endif
                    }
#if 1
                    if(pVertexes && pDrawElementsUInt)
#else
                    if(pVertexes && pDrawArrays)
#endif
                    {
                        if(pColors && pGeom->getColorBinding() == osg::Geometry::BIND_OVERALL)
                        {
                            if(!line.colors.empty())
                            {
                                if(!pColors->empty())
                                {
                                    pColors->resize(pVertexes->size(), pColors->back());
                                }
                                else
                                {
                                    pColors->resize(pVertexes->size(), osg::Vec4(1,0,0,1));
                                }
                                pGeom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
                            }
                        }

                        if(pNormals && pGeom->getNormalBinding() == osg::Geometry::BIND_OVERALL)
                        {
                            if(!line.normals.empty())
                            {
                                if(!pNormals->empty())
                                {
                                    pNormals->resize(pVertexes->size(), pNormals->back());
                                }
                                else
                                {
                                    pNormals->resize(pVertexes->size(), osg::Vec3d(0,1,0));
                                }

                                pGeom->setNormalBinding(osg::Geometry::BIND_PER_VERTEX);
                            }
                        }

#if 0
                        if(pVertexes->size() + line.vertexes.size() <= _SATELLITIES_ORBIT_PTS_MAX_NUM)
                        {
                            for(int i = 0; i < line.vertexes.size(); i++)
                            {
                                if(pColors && pVertexes->size() > _SATELLITIES_ORBIT_PTS_MAX_NUM / 10)
                                {
                                    int pre_index = pVertexes->size()-_SATELLITIES_ORBIT_PTS_MAX_NUM / 10;
                                    pColors->at(pre_index) = oldcl;
                                }
                                pVertexes->push_back(line.vertexes.at(i));
                                if(pColors && i < line.colors.size())
                                {
                                    pColors->push_back(line.colors.at(i));
                                }
                                if(pNormals && i < line.normals.size())
                                {
                                    pNormals->push_back(line.normals.at(i));
                                }
                            }
                        }
                        else
                        {

                            for(int i = 0; i < line.vertexes.size(); i++)
                            {
                                if(pColors && pVertexes->size() > _SATELLITIES_ORBIT_PTS_MAX_NUM/10)
                                {
                                    int pre_index = pVertexes->size()-_SATELLITIES_ORBIT_PTS_MAX_NUM/10;
                                    pColors->at(pre_index)=oldcl;
                                }
                                pVertexes->push_back(line.vertexes.at(i));
                                if(pColors && i < line.colors.size())
                                {
                                    pColors->push_back(line.colors.at(i));
                                }
                                if(pNormals && i < line.normals.size())
                                {
                                    pNormals->push_back(line.normals.at(i));
                                }
                            }
                        }
#else
                        int newappendsize = _SATELLITIES_ORBIT_PTS_MAX_NUM / 10;

                        if (pVertexes->size() + line.vertexes.size() <= _SATELLITIES_ORBIT_PTS_MAX_NUM)
                        {
                            // 末端拷贝
                            for (int i = 0; i < line.vertexes.size(); i++)
                            {
                                int32_t cur_write_index = _write_index + i;
                                if (pColors && pVertexes->size() > newappendsize)
                                {
                                    int pre_index = pVertexes->size() - newappendsize;
                                    pColors->at(pre_index) = oldcl;
                                }
                                pVertexes->push_back(line.vertexes.at(i));
                                if (pColors && i < line.colors.size())
                                {
                                    pColors->push_back(line.colors.at(i));
                                }
                                if (pNormals && i < line.normals.size())
                                {
                                    pNormals->push_back(line.normals.at(i));
                                }
                                pDrawElementsUInt->push_back(cur_write_index);
                            }
                        }
                        else
                        {
                            // 两端拷贝
                            for (int i = 0; i < line.vertexes.size(); i++)
                            {
                                int32_t cur_write_index = (_write_index + i) % _SATELLITIES_ORBIT_PTS_MAX_NUM;
                                if (pColors)
                                {
                                    int pre_index = (cur_write_index - newappendsize + _SATELLITIES_ORBIT_PTS_MAX_NUM) % _SATELLITIES_ORBIT_PTS_MAX_NUM;
                                    pColors->at(pre_index) = oldcl;
                                }

                                pVertexes->at(cur_write_index) = line.vertexes.at(i);

                                if (pColors && i < line.colors.size())
                                {
                                    pColors->at(cur_write_index) = line.colors.at(i);
                                }

                                if (pNormals && i < line.normals.size())
                                {
                                    pNormals->at(cur_write_index) = line.normals.at(i);
                                }
                            }
#if 0
                            pDrawElementsUInt->clear();
                            for(int i = 0;i < pVertexes->size()-1; i++)
                            {
                                int32_t _read_index = (_write_index + line.vertexes.size() + 1 + i) % _SATELLITIES_ORBIT_PTS_MAX_NUM;
                                pDrawElementsUInt->push_back(_read_index);
                            }
#else
                            pDrawElementsUInt->resize(pVertexes->size()-1);
                            for(int i = 0;i < pVertexes->size()-1; i++)
                            {
                                pDrawElementsUInt->at(i) = (_write_index + line.vertexes.size() + 1 + i) % _SATELLITIES_ORBIT_PTS_MAX_NUM;
                            }
#endif
                        }
                        _write_index += line.vertexes.size();
                        _write_index %= _SATELLITIES_ORBIT_PTS_MAX_NUM;

                        pGeode->setUserValue<int32_t>("write_index",_write_index);
#endif


                        ////////////////////////////////////////////////////////////////////////////////////////

                        if(pColors && pGeom->getColorBinding() == osg::Geometry::BIND_PER_VERTEX)
                        {
                            if(!pColors->empty() && pColors->size() != pVertexes->size())
                            {
                                pColors->reserve(pVertexes->size());
                                pColors->insert(pColors->end(), pColors->back());
                            }
                        }

                        if(pNormals && pGeom->getNormalBinding() == osg::Geometry::BIND_PER_VERTEX)
                        {
                            if(!pNormals->empty() && pNormals->size() != pVertexes->size())
                            {
                                pNormals->reserve(pVertexes->size());
                                pNormals->insert(pNormals->end(), pNormals->back());
                            }
                        }

                        auto setStateAttribute=[&](osg::PrimitiveSet::Mode mode,const double &lineWidth)
                        {
                            osg::StateSet *pStateSet = pGeom->getOrCreateStateSet();
                            if(pStateSet)
                            {
                                if(mode == osg::PrimitiveSet::POINTS)
                                {
                                    osg::StateAttribute* pStateAttribute =  pStateSet->getAttribute(osg::StateAttribute::POINT);
                                    if(pStateAttribute)
                                    {
                                        osg::ref_ptr<osg::Point> pPoint = dynamic_cast<osg::Point*>(pStateAttribute);
                                        if(pPoint)
                                        {
                                            pPoint->setSize(lineWidth);
                                        }
                                        else
                                        {
                                            osg::ref_ptr<osg::Point> pt = new osg::Point(lineWidth);
                                            pStateSet->setAttributeAndModes(pt, osg::StateAttribute::ON);
                                        }
                                    }
                                    else
                                    {
                                        osg::ref_ptr<osg::Point> pt = new osg::Point(lineWidth);
                                        pStateSet->setAttributeAndModes(pt, osg::StateAttribute::ON);
                                    }
                                }
                                else if(mode == osg::PrimitiveSet::LINES || mode == osg::PrimitiveSet::LINE_STRIP || mode == osg::PrimitiveSet::LINE_LOOP)
                                {
                                    osg::StateAttribute* pStateAttribute =  pStateSet->getAttribute(osg::StateAttribute::LINEWIDTH);
                                    if(pStateAttribute)
                                    {
                                        osg::ref_ptr<osg::LineWidth> pLineWidth = dynamic_cast<osg::LineWidth*>(pStateAttribute);
                                        if(pLineWidth)
                                        {
                                            pLineWidth->setWidth(lineWidth);
                                        }
                                        else
                                        {
                                            osg::ref_ptr<osg::LineWidth> rpLineWidth = new osg::LineWidth(lineWidth);
                                            pStateSet->setAttributeAndModes(rpLineWidth, osg::StateAttribute::ON);
                                            pStateSet->setMode(GL_LINE_SMOOTH, osg::StateAttribute::ON);
                                        }
                                    }
                                    else
                                    {
                                        osg::ref_ptr<osg::LineWidth> rpLineWidth = new osg::LineWidth(lineWidth);
                                        pStateSet->setAttributeAndModes(rpLineWidth, osg::StateAttribute::ON);
                                        pStateSet->setMode(GL_LINE_SMOOTH, osg::StateAttribute::ON);
                                    }
                                }
                            }
                        };

                        ////////////////////////////////////////////////////////////////////////////////////////
                        setStateAttribute(line.mode, line.mode == osg::PrimitiveSet::POINTS ? line.pointSize : line.lineWidth);
                        pVertexes->dirty();
                        if(pColors)
                        {
                            pColors->dirty();
                        }
                        if(pNormals)
                        {
                            pNormals->dirty();
                        }
#if 0
                        int show_start_index = 0;
                        int show_count = pVertexes->size();
                        if(pVertexes->size() > _SATELLITIES_ORBIT_PTS_MAX_NUM)
                        {
                            show_start_index = pVertexes->size() - _SATELLITIES_ORBIT_PTS_MAX_NUM;
                            show_count = _SATELLITIES_ORBIT_PTS_MAX_NUM;
                        }
                        pDrawArrays->set(line.mode, show_start_index, show_count);
#else
                        if(pDrawElementsUInt)
                        {
                            pDrawElementsUInt->dirty();
                        }
#endif
                        pGeom->dirtyGLObjects();
                        pGeom->dirtyDisplayList();
                        pGeom->dirtyBound();
                        pGeode->dirtyBound();
                    }
                }
            }
        }
    }
}


