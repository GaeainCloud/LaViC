#include "PointExCube2.h"
#include <osg/LineWidth>
#include <osg/Switch>
#include <osg/CullFace>
#include <osg/FrontFace>
#include <osg/BlendFunc>
#include <osg/BlendColor>
#include <osg/Material>
#include <osgEarthAnnotation/FeatureNode>
#include <osgEarth/LineDrawable>
#include <QCoreApplication>

#define USING_SAVE_PARSE_DATA

PointExCube2::PointExCube2(osgEarth::MapNode *mapNode, const osg::Vec4d &lineColor, const float &lineWidth)
    : m_pSRS(nullptr)
{
    this->m_mapNode = mapNode;
//    m_pSRS = mapNode->getMapSRS();
        m_pSRS = mapNode->getMapSRS()->getGeographicSRS();

    osg::ref_ptr<osg::Geode> lineGeode = new osg::Geode;
    lineGeode->setName("TrackLine");
    PointExCube2Vertexes = new osg::Vec3dArray();
    PointExCube2Vertexes->clear();

    {
        PointExCube2Geom_surface = new osg::Geometry;
        ///////////////////////////////////////////////////////////////////////////////////////////////////////////
        PointExCube2ColorArray_surface = new osg::Vec4dArray;
        PointExCube2ColorArray_surface->clear();
        PointExCube2ColorArray_surface->push_back(lineColor);


        PointExCube2Geom_surface->setUseVertexBufferObjects(true);
        PointExCube2Geom_surface->setColorArray(PointExCube2ColorArray_surface.get());
        //PointExCube2Geom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
        PointExCube2Geom_surface->setColorBinding(osg::Geometry::BIND_OVERALL);
        PointExCube2Geom_surface->setVertexArray(PointExCube2Vertexes.get());
        PointExCube2Geom_surface->getOrCreateStateSet()->setMode(GL_LIGHTING, osg::StateAttribute::ON|osg::StateAttribute::PROTECTED);
//        PointExCube2Geom_surface->getOrCreateStateSet()->setMode(GL_CULL_FACE, osg::StateAttribute::ON);
//        PointExCube2Geom_surface->getOrCreateStateSet()->setAttributeAndModes(new osg::CullFace(osg::CullFace::BACK), osg::StateAttribute::ON);

//        // 设置正面为逆时针
//        PointExCube2Geom_surface->getOrCreateStateSet()->setMode(GL_FRONT_FACE, osg::StateAttribute::ON);
//        PointExCube2Geom_surface->getOrCreateStateSet()->setAttributeAndModes(new osg::FrontFace(osg::FrontFace::COUNTER_CLOCKWISE), osg::StateAttribute::ON);

//        // 或者设置正面为顺时针
//        PointExCube2Geom_surface->getOrCreateStateSet()->setMode(GL_FRONT_FACE, osg::StateAttribute::ON);
//        PointExCube2Geom_surface->getOrCreateStateSet()->setAttributeAndModes(new osg::FrontFace(osg::FrontFace::CLOCKWISE), osg::StateAttribute::ON);

        PointExCube2Geom_surface->getOrCreateStateSet()->setMode(GL_BLEND,osg::StateAttribute::ON | osg::StateAttribute::PROTECTED | osg::StateAttribute::OVERRIDE);
        PointExCube2Geom_surface->getOrCreateStateSet()->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);


        osg::ref_ptr<osg::LineWidth> rpLineWidth = new osg::LineWidth(lineWidth);
        PointExCube2Geom_surface->getOrCreateStateSet()->setAttributeAndModes(rpLineWidth, osg::StateAttribute::ON);
        PointExCube2Geom_surface->getOrCreateStateSet()->setMode(GL_LINE_SMOOTH, osg::StateAttribute::ON);

        drawElements_surface = new osg::DrawElementsUInt(GL_POINTS);
        PointExCube2Geom_surface->addPrimitiveSet(drawElements_surface);


        {
            // 设置几何着色器
            osg::ref_ptr<osg::Program> program = new osg::Program;

            QString path = QCoreApplication::applicationDirPath();

            auto _vertexShader = osgDB::readRefShaderFile(osg::Shader::VERTEX, path.toStdString() + "/shaders/pointexcube.vs");
            program->addShader(_vertexShader.get());

            //            auto _geometryShader = osgDB::readRefShaderFile(osg::Shader::GEOMETRY, path.toStdString() + "/shaders/pointexcube_points.gs");
            auto _geometryShader = osgDB::readRefShaderFile(osg::Shader::GEOMETRY, path.toStdString() + "/shaders/pointexcube_lines.gs");
            //            auto _geometryShader = osgDB::readRefShaderFile(osg::Shader::GEOMETRY, path.toStdString() + "/shaders/pointexcube_planes.gs");
            program->addShader(_geometryShader.get());

            auto _fragmentShader = osgDB::readRefShaderFile(osg::Shader::FRAGMENT, path.toStdString() + "/shaders/pointexcube.fs");
            program->addShader(_fragmentShader.get());

            // 创建Uniform并设置值

            PointExCube2Geom_surface->getOrCreateStateSet()->setAttributeAndModes(program);
        }
        lineGeode->addDrawable(PointExCube2Geom_surface.get());

        PointExCube2Geom_surface->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
        PointExCube2Geom_surface->getOrCreateStateSet()->setRenderBinDetails(103, "RenderBin"); // 设置渲染二进制的详细信息
    }
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////

   mt = new osg::MatrixTransform;
    mt->addChild(lineGeode.get());

    PointExCube2Geodeswitch = new osg::Switch;
    // 设置粒子系统的 StateSet 以调整渲染顺序
    ////设置开启深度测试
        PointExCube2Geodeswitch->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
        PointExCube2Geodeswitch->getOrCreateStateSet()->setRenderBinDetails(102, "RenderBin"); // 设置渲染二进制的详细信息
    PointExCube2Geodeswitch->addChild(mt);

    m_pGeoTransform = new osgEarth::GeoTransform();
    m_pGeoTransform->addChild(PointExCube2Geodeswitch);


    mapNode->addChild(m_pGeoTransform.get());

    osg::ref_ptr<osg::Uniform> _uniform_length = new osg::Uniform("size", (float)500);
    PointExCube2Geom_surface->getOrCreateStateSet()->addUniform(_uniform_length);

    osg::ref_ptr<osg::Uniform> x_uniform_length = new osg::Uniform("xsize", (float)500);
    PointExCube2Geom_surface->getOrCreateStateSet()->addUniform(_uniform_length);

    osg::ref_ptr<osg::Uniform> y_uniform_length = new osg::Uniform("ysize", (float)500);
    PointExCube2Geom_surface->getOrCreateStateSet()->addUniform(_uniform_length);

    osg::ref_ptr<osg::Uniform> z_uniform_length = new osg::Uniform("zsize", (float)500);
    PointExCube2Geom_surface->getOrCreateStateSet()->addUniform(z_uniform_length);

    osg::ref_ptr<osg::Uniform> _uniform_veccolor = new osg::Uniform("veccolor", osg::Vec4f(0,1,0,1));
    PointExCube2Geom_surface->getOrCreateStateSet()->addUniform(_uniform_veccolor);

    osg::Matrixf matrix_trans = m_pGeoTransform->getMatrix();
    osg::ref_ptr<osg::Uniform> _uniform_transform = new osg::Uniform("MVP", matrix_trans);
    PointExCube2Geom_surface->getOrCreateStateSet()->addUniform(_uniform_transform);
}

PointExCube2::~PointExCube2()
{
}

void PointExCube2::SetCenter(const osg::Vec3d& vPt)
{
    m_pGeoTransform->setPosition(osgEarth::GeoPoint(m_pSRS, vPt, osgEarth::ALTMODE_RELATIVE));
}

void PointExCube2::SetData(const std::vector<osg::Vec3d>& vecData)
{
#ifndef USING_SAVE_PARSE_DATA
    m_vecData = std::move(vecData);
#else
    m_vecData.clear();
    m_vecData.resize(vecData.size());
    for(int i = 0; i< vecData.size();i++)
    {
        m_vecData[i] = getpt_ex(vecData.at(i));
    }
#endif
}
void PointExCube2::appendDatas(const std::vector<osg::Vec3d> &vecData)
{
#ifndef USING_SAVE_PARSE_DATA
    m_vecData.insert(m_vecData.end(), vecData.begin(),vecData.end());
#else
    for(int i = 0; i< vecData.size();i++)
    {
        m_vecData.insert(m_vecData.end(), getpt_ex(vecData.at(i)));
    }
#endif

}

void PointExCube2::SetData(int nIdx, const osg::Vec3d& vPt)
{
    if (nIdx < 0 || nIdx >= m_vecData.size())
    {
        return;
    }

#ifndef USING_SAVE_PARSE_DATA
    m_vecData[nIdx] = vPt;
#else
    m_vecData[nIdx] = getpt_ex(vPt);
#endif
}

void PointExCube2::Append(const osg::Vec3d& vPt)
{
#ifndef USING_SAVE_PARSE_DATA
    m_vecData.push_back(vPt);
#else
    m_vecData.push_back(getpt_ex(vPt));
#endif
    SetCenter(vPt);
}

void PointExCube2::Insert(int nIdx, const osg::Vec3d& vPt)
{
    if (nIdx < 0 || nIdx >= m_vecData.size())
    {
        return;
    }
#ifndef USING_SAVE_PARSE_DATA
    m_vecData.insert(m_vecData.begin() + nIdx, vPt);
#else
    m_vecData.insert(m_vecData.begin() + nIdx, getpt_ex(vPt));
#endif
}

osg::Vec3d PointExCube2::Remove(int nIdx)
{
    if (nIdx < 0 || nIdx >= m_vecData.size())
    {
        return osg::Vec3d();
    }

    const std::vector<osg::Vec3d>::const_iterator itr = m_vecData.begin() + nIdx;
    osg::Vec3d v = *itr;

    m_vecData.erase(m_vecData.begin() + nIdx);
    return v;
}

osg::Vec3d PointExCube2::PopFront()
{
    if (m_vecData.empty())
    {
        return osg::Vec3d();
    }
    osg::Vec3d v = m_vecData[0];
    m_vecData.erase(m_vecData.begin());

    return v;
}

osg::Vec3d PointExCube2::PopBack()
{
    if (m_vecData.empty())
    {
        return osg::Vec3d();
    }
    osg::Vec3d v = m_vecData[m_vecData.size() - 1];
    m_vecData.pop_back();

    return v;
}

int PointExCube2::GetSize() const
{
    return m_vecData.size();
}

void PointExCube2::Rebuild()
{
    PointExCube2Vertexes->clear();
    drawElements_surface->clear();

#ifndef USING_SAVE_PARSE_DATA
    osg::Matrix M = m_pGeoTransform->getMatrix();
    osg::Matrix Minv;
    Minv = osg::Matrix::inverse(M);
    for (int i = 0; i < m_vecData.size(); i++)
    {
        osg::Vec3d llaRad = osg::Vec3d(osg::DegreesToRadians(m_vecData[i].x()), osg::DegreesToRadians(m_vecData[i].y()), m_vecData[i].z());
        osg::Vec3d newXYZ;//新来的点对应的xyz
        m_pSRS->getEllipsoid()->convertLatLongHeightToXYZ(llaRad.y(), llaRad.x(), llaRad.z(), newXYZ.x(), newXYZ.y(), newXYZ.z());
        auto pt = newXYZ*Minv;
        PointExCube2Vertexes->push_back(pt);
        drawElements_surface->push_back(i);
    }
#else
    for (int i = 0; i < m_vecData.size(); i++)
    {
        PointExCube2Vertexes->push_back(m_vecData[i]);
        drawElements_surface->push_back(i);
    }
#endif
//    osg::Matrixf matrix_trans = m_pGeoTransform->getMatrix();
//    osg::ref_ptr<osg::Uniform> _uniform_transform = PointExCube2Geom_surface->getOrCreateStateSet()->getUniform("transform");
//    if(_uniform_transform)
//    {
//        _uniform_transform->set(matrix_trans);
//    }

    PointExCube2Vertexes->dirty();

    PointExCube2Geom_surface->dirtyDisplayList();
    PointExCube2Geom_surface->dirtyBound();
}


void PointExCube2::SetRadius(double dRadiusMeter)
{
    m_dRadiusMeter = dRadiusMeter;
    osg::ref_ptr<osg::Uniform> _uniform_length = PointExCube2Geom_surface->getOrCreateStateSet()->getUniform("size");
    if(_uniform_length)
    {
       _uniform_length->set((float)(m_dRadiusMeter));
    }

    SetRadius_x(dRadiusMeter);
    SetRadius_y(dRadiusMeter);
    SetRadius_z(dRadiusMeter);
}

void PointExCube2::SetRadius_x(double dRadiusMeter)
{
    m_dRadiusMeter_x = dRadiusMeter;
    osg::ref_ptr<osg::Uniform> x_uniform_length = PointExCube2Geom_surface->getOrCreateStateSet()->getUniform("xsize");
    if(x_uniform_length)
    {
       x_uniform_length->set((float)(m_dRadiusMeter_x));
    }
}

void PointExCube2::SetRadius_y(double dRadiusMeter)
{
    m_dRadiusMeter_y = dRadiusMeter;
    osg::ref_ptr<osg::Uniform> y_uniform_length = PointExCube2Geom_surface->getOrCreateStateSet()->getUniform("ysize");
    if(y_uniform_length)
    {
       y_uniform_length->set((float)(m_dRadiusMeter_y));
    }
}

void PointExCube2::SetRadius_z(double dRadiusMeter)
{
    m_dRadiusMeter_z = dRadiusMeter;
    osg::ref_ptr<osg::Uniform> z_uniform_length = PointExCube2Geom_surface->getOrCreateStateSet()->getUniform("zsize");
    if(z_uniform_length)
    {
       z_uniform_length->set((float)(m_dRadiusMeter_z));
    }
}

void PointExCube2::updateLineColor(const osg::Vec4d& linecl)
{
    osg::ref_ptr<osg::Uniform> _uniform_veccolor = PointExCube2Geom_surface->getOrCreateStateSet()->getUniform("veccolor");
    if(_uniform_veccolor)
    {
       _uniform_veccolor->set(osg::Vec4f(linecl));
    }
    osgEarth::Symbology::Color c(linecl);
    PointExCube2ColorArray_surface->clear();
    PointExCube2ColorArray_surface->push_back(c);
    PointExCube2ColorArray_surface->dirty();

}

void PointExCube2::updateLineColors(const std::vector<std::tuple<osg::Vec4, osg::Vec4> > &cls)
{
    PointExCube2ColorArray_surface->clear();
    for(int i = 0; i < cls.size(); i++)
    {
       PointExCube2ColorArray_surface->push_back(std::get<0>(cls.at(i)));
    }
    PointExCube2ColorArray_surface->dirty();
}

void PointExCube2::updateLineWidth(const float &lineWidth)
{
    osg::LineWidth* linewidth = dynamic_cast<osg::LineWidth*>(PointExCube2Geom_surface->getOrCreateStateSet()->getAttribute(osg::StateAttribute::LINEWIDTH));
    if(linewidth)
    {
       linewidth->setWidth(lineWidth);
    }
}

void PointExCube2::setVisible(bool b)
{
    PointExCube2Geodeswitch_surface->setNodeMask(b?~0u:0);

}

osg::Vec3d PointExCube2::getpt_ex(const osg::Vec3d &vPt)
{
        osg::Matrix M = m_pGeoTransform->getMatrix();
        osg::Matrix Minv;
        Minv = osg::Matrix::inverse(M);
        osg::Vec3d llaRad = osg::Vec3d(osg::DegreesToRadians(vPt.x()), osg::DegreesToRadians(vPt.y()), vPt.z());
        osg::Vec3d newXYZ;//新来的点对应的xyz
        m_pSRS->getEllipsoid()->convertLatLongHeightToXYZ(llaRad.y(), llaRad.x(), llaRad.z(), newXYZ.x(), newXYZ.y(), newXYZ.z());
        auto pt = newXYZ*Minv;
        return pt;
}


