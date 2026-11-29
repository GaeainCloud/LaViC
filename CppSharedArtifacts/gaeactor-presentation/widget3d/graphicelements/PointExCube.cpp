#include "PointExCube.h"
#include <osg/LineWidth>
#include <osg/Stencil>
#include <osg/Multisample>
#include <osg/PolygonOffset>
#include <osg/Switch>
#include <cmath>
#include <QString>
#include <QCoreApplication>

//两个点之间的最小距离
#define DistaceBetweenTwoPoint 10

#define USING_BASEPOINT

PointExCube::PointExCube(osgEarth::MapNode* mapNode, const osg::Vec4d &lineColor, const float &lineWidth/*=1.0f*/)
{
    this->mapNode = mapNode;
    geoSRS = mapNode->getMapSRS()->getGeographicSRS();

    // 航迹线
    osg::ref_ptr<osg::Geode> lineGeode = new osg::Geode;
    lineGeode->setName("TrackLine");
    if (!lineGeom.valid())
    {
        lineGeom = new osg::Geometry;
    }
    if (!lineVertexes.valid())
    {
        lineVertexes = new osg::Vec3dArray;
    }
    lineVertexes->clear();
    if (!lineColorArray.valid())
    {
        lineColorArray = new osg::Vec4dArray;
    }
    lineColorArray->clear();
    lineColorArray->push_back(lineColor);
    lineGeom->setDataVariance(osg::Object::DYNAMIC);
    lineGeom->setUseDisplayList(false);
    lineGeom->setUseVertexBufferObjects(true);
    lineGeom->setColorArray(lineColorArray.get());
    //lineGeom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
    lineGeom->setColorBinding(osg::Geometry::BIND_OVERALL);
    lineGeom->setVertexArray(lineVertexes.get());
    lineGeom->setNormalArray(lineVertexes.get());
    lineGeom->setNormalBinding(osg::Geometry::BIND_PER_VERTEX);
    if (!lineDrawArrays.valid())
    {
        lineDrawArrays = new osg::DrawArrays(GL_POINTS, 0, lineVertexes->size());
    }
    lineGeom->addPrimitiveSet(lineDrawArrays);
    osg::StateSet *pStateSet = lineGeom->getOrCreateStateSet();
    pStateSet->setMode(GL_LIGHTING, osg::StateAttribute::OFF);
    //pStateSet->setMode(GL_BLEND, osg::StateAttribute::ON);
    //pStateSet->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);
    osg::ref_ptr<osg::LineWidth> rpLineWidth = new osg::LineWidth(lineWidth);
    pStateSet->setAttributeAndModes(rpLineWidth, osg::StateAttribute::ON);
    osg::Multisample* pms= new osg::Multisample;
    pms->setSampleCoverage(16,true);
    pStateSet->setAttributeAndModes(pms,osg::StateAttribute::ON);
    lineGeode->addDrawable(lineGeom.get());
    pStateSet->setMode(GL_LINE_SMOOTH, osg::StateAttribute::ON);
    lineGeode->getOrCreateStateSet()->setMode(GL_POINT_SMOOTH, osg::StateAttribute::ON);
    osg::ref_ptr<osg::Stencil> lineStripStencil = new osg::Stencil;
    lineStripStencil->setFunction(osg::Stencil::ALWAYS, 0x0, 0x0);
    lineStripStencil->setOperation(osg::Stencil::INCR, osg::Stencil::INCR, osg::Stencil::INCR);
    lineGeode->getOrCreateStateSet()->setAttributeAndModes(lineStripStencil, osg::StateAttribute::ON);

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

        lineGeode->getOrCreateStateSet()->setAttributeAndModes(program);
    }
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////
    lineGeodeswitch = new osg::Switch;
    // 设置粒子系统的 StateSet 以调整渲染顺序
    ////设置开启深度测试
    lineGeodeswitch->getOrCreateStateSet()->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
    lineGeodeswitch->getOrCreateStateSet()->setRenderBinDetails(102, "RenderBin"); // 设置渲染二进制的详细信息
    lineGeodeswitch->addChild(lineGeode.get());
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////

    osg::ref_ptr<osg::Uniform> _uniform_length = new osg::Uniform("size", (float)500);
    lineGeom->getOrCreateStateSet()->addUniform(_uniform_length);

    osg::ref_ptr<osg::Uniform> _uniform_veccolor = new osg::Uniform("veccolor", osg::Vec4f(0,1,0,1));
    lineGeom->getOrCreateStateSet()->addUniform(_uniform_veccolor);

    ///////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifdef USING_BASEPOINT
    this->addChild(lineGeodeswitch.get());
#else
    mapNode->addChild(lineGeodeswitch.get());
#endif
}


void PointExCube::SetData(const std::vector<osg::Vec3d>& vecData)
{
    m_vecData = vecData;
}

void PointExCube::appendDatas(const std::vector<osg::Vec3d> &vecData)
{
    m_vecData.insert(m_vecData.end(), vecData.begin(), vecData.end());
}

void PointExCube::SetData(int nIdx, const osg::Vec3d& vPt)
{
    if (nIdx < 0 || nIdx >= m_vecData.size())
    {
        return;
    }
    m_vecData[nIdx] = vPt;
}

void PointExCube::Append(const osg::Vec3d& vPt)
{
    m_vecData.push_back(vPt);
}

void PointExCube::Insert(int nIdx, const osg::Vec3d& vPt)
{
    if (nIdx < 0 || nIdx >= m_vecData.size())
    {
        return;
    }
    m_vecData.insert(m_vecData.begin() + nIdx, vPt);
}

osg::Vec3d PointExCube::Remove(int nIdx)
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

osg::Vec3d PointExCube::PopFront()
{
    if (m_vecData.empty())
    {
        return osg::Vec3d();
    }
    osg::Vec3d v = m_vecData[0];
    m_vecData.erase(m_vecData.begin());

    return v;
}

osg::Vec3d PointExCube::PopBack()
{
    if (m_vecData.empty())
    {
        return osg::Vec3d();
    }
    osg::Vec3d v = m_vecData[m_vecData.size() - 1];
    m_vecData.pop_back();

    return v;
}

int PointExCube::GetSize() const
{
    return m_vecData.size();
}

void PointExCube::Rebuild()
{
    lineVertexes->clear();
    updatepoints(m_vecData);
    //    osg::Matrixf matrix_trans = m_pGeoTransform->getMatrix();
    //    osg::ref_ptr<osg::Uniform> _uniform_transform = PointExCubeGeom_surface->getOrCreateStateSet()->getUniform("transform");
    //    if(_uniform_transform)
    //    {
    //        _uniform_transform->set(matrix_trans);
    //    }
}


void PointExCube::SetRadius(double dRadiusMeter)
{
    m_dRadiusMeter = dRadiusMeter;
    osg::ref_ptr<osg::Uniform> _uniform_length = lineGeom->getOrCreateStateSet()->getUniform("size");
    if(_uniform_length)
    {
        _uniform_length->set((float)(m_dRadiusMeter));
    }
    //    osg::Matrixf matrix_trans = m_pGeoTransform->getMatrix();
    //    osg::ref_ptr<osg::Uniform> _uniform_transform = PointExCubeGeom_surface->getOrCreateStateSet()->getUniform("transform");
    //    if(_uniform_transform)
    //    {
    //       _uniform_transform->set(matrix_trans);
    //    }
}


void PointExCube::addPoint(const osg::Vec3d &lla)
{
    //转换成弧度
    osg::Vec3d llaRad = osg::Vec3d(osg::DegreesToRadians(lla.x()), osg::DegreesToRadians(lla.y()), lla.z());
    updateLine(llaRad);

    {
        lineVertexes->dirty();
        if (lineDrawArrays.valid())
        {
            lineDrawArrays->set(GL_POINTS, 0, lineVertexes->size());
        }

        lineGeom->dirtyDisplayList();
        lineGeom->dirtyBound();
    }
}

void PointExCube::updatepoints(const std::vector<osg::Vec3d> &llaList_up)
{
    for(int index = 0; index < llaList_up.size(); index ++)
    {
        const auto& lla = llaList_up.at(index);
        osg::Vec3d llaRad = osg::Vec3d(osg::DegreesToRadians(lla.x()), osg::DegreesToRadians(lla.y()), lla.z());
        updateLine(llaRad);
    }

    {
        lineVertexes->dirty();
        if (lineDrawArrays.valid())
        {
            lineDrawArrays->set(GL_POINTS, 0, lineVertexes->size());
        }

        lineGeom->dirtyDisplayList();
        lineGeom->dirtyBound();
    }

}

void PointExCube::updateLineColor(const osg::Vec4d &lineColor)
{
    osg::ref_ptr<osg::Uniform> _uniform_veccolor = lineGeom->getOrCreateStateSet()->getUniform("veccolor");
    if(_uniform_veccolor)
    {
        _uniform_veccolor->set(osg::Vec4f(lineColor));
    }
    lineColorArray->clear();
    lineColorArray->push_back(lineColor);
    lineColorArray->dirty();
}

void PointExCube::updateLineWidth(const float &lineWidth)
{
    osg::LineWidth* linewidth = dynamic_cast<osg::LineWidth*>(lineGeom->getOrCreateStateSet()->getAttribute(osg::StateAttribute::LINEWIDTH));
    if(linewidth)
    {
        linewidth->setWidth(lineWidth);
    }
}

void PointExCube::clearPath()
{
    lineVertexes->clear();
    lineVertexes->dirty();
    if (lineDrawArrays.valid())
    {
        lineDrawArrays->set(GL_POINTS, 0, 0);
    }
    lineGeom->dirtyDisplayList();
    lineGeom->dirtyBound();

    ///////////////////////////////////////////////////////////////////////////////////

}

void PointExCube::setVisible(bool b)
{
    lineGeodeswitch->setNodeMask(b?~0u:0);
}



void PointExCube::updateLine(const osg::Vec3d& newLLA)
{
    int nSize = lineVertexes->size();

    osg::Vec3d newXYZ;//新来的点对应的xyz
    geoSRS->getEllipsoid()->convertLatLongHeightToXYZ(newLLA.y(), newLLA.x(), newLLA.z(), newXYZ.x(), newXYZ.y(), newXYZ.z());
    if (nSize >= 2)
    {
        osg::Vec3d lastFlyPtXYZ = lineVertexes->at(nSize - 2) + basePoint;//倒数第二个存储的航迹点
        osg::Vec3d lastFlyPtLLA;
        geoSRS->getEllipsoid()->convertXYZToLatLongHeight(lastFlyPtXYZ.x(), lastFlyPtXYZ.y(), lastFlyPtXYZ.z(), lastFlyPtLLA.y(), lastFlyPtLLA.x(), lastFlyPtLLA.z());
        //计算两个航迹点水平距离
        double dLength = osgEarth::GeoMath::distance(lastFlyPtLLA.y(), lastFlyPtLLA.x(), newLLA.y(), (newLLA.x()));
        //空间距离
        dLength = (lastFlyPtXYZ-newXYZ).length();
        if (dLength > DistaceBetweenTwoPoint)
        {
            lineVertexes->push_back(newXYZ - basePoint);
        }
        else
        {
            lineVertexes->at(nSize - 1) = newXYZ - basePoint;
        }
    }
    else
    {
        if (nSize==0)
        {
#ifdef USING_BASEPOINT
            //第一个点作为基准点，这样做为了防止绘制出来的几何体抖动
            basePoint = newXYZ;
            this->setPosition(basePoint);
#else
            basePoint = osg::Vec3d(0.0,0.0,0.0);
#endif
        }
        lineVertexes->push_back(newXYZ - basePoint);

    }
}

