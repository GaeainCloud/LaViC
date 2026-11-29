#include "TrackingPathCube.h"
#include <osg/LineWidth>
#include <osg/Stencil>
#include <osg/Multisample>
#include <osg/PolygonOffset>
#include <osg/Switch>
#include <cmath>
#include <QString>
#include <QCoreApplication>
#include <osg/Point>

//两个点之间的最小距离
#define DistaceBetweenTwoPoint 10

#define USING_BASEPOINT

TrackingPathCube::TrackingPathCube(GLenum _mode, osgEarth::MapNode* mapNode, const osg::Vec4d &lineColor, const float &lineWidth/*=1.0f*/)
    :m_mode(_mode),
    m_lineColor(lineColor)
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
    lineGeom->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
//	lineGeom->setColorBinding(osg::Geometry::BIND_OVERALL);
	lineGeom->setVertexArray(lineVertexes.get());
	lineGeom->setNormalArray(lineVertexes.get());
	lineGeom->setNormalBinding(osg::Geometry::BIND_PER_VERTEX);
	if (!lineDrawArrays.valid())
	{
        lineDrawArrays = new osg::DrawArrays(m_mode, 0, lineVertexes->size());
	}
	lineGeom->addPrimitiveSet(lineDrawArrays);
	osg::StateSet *pStateSet = lineGeom->getOrCreateStateSet();
	pStateSet->setMode(GL_LIGHTING, osg::StateAttribute::OFF);
    //pStateSet->setMode(GL_BLEND, osg::StateAttribute::ON);
    //pStateSet->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);
    osg::ref_ptr<osg::LineWidth> rpLineWidth = new osg::LineWidth(lineWidth);

	pStateSet->setAttributeAndModes(rpLineWidth, osg::StateAttribute::ON);
    osg::ref_ptr<osg::Point> pt = new osg::Point(lineWidth*5);
    pStateSet->setAttributeAndModes(pt, osg::StateAttribute::ON);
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


    ///////////////////////////////////////////////////////////////////////////////////////////////////////////
//    {
//        // 设置几何着色器
//        osg::ref_ptr<osg::Program> program = new osg::Program;

//        QString path = QCoreApplication::applicationDirPath();

//        auto _vertexShader = osgDB::readRefShaderFile(osg::Shader::VERTEX, path.toStdString() + "/shaders/pointexcube.vs");
//        program->addShader(_vertexShader.get());

////        //            auto _geometryShader = osgDB::readRefShaderFile(osg::Shader::GEOMETRY, path.toStdString() + "/shaders/pointexcube_points.gs");
////        auto _geometryShader = osgDB::readRefShaderFile(osg::Shader::GEOMETRY, path.toStdString() + "/shaders/pointexcube_lines.gs");
////        //            auto _geometryShader = osgDB::readRefShaderFile(osg::Shader::GEOMETRY, path.toStdString() + "/shaders/pointexcube_planes.gs");
////        program->addShader(_geometryShader.get());

//        auto _fragmentShader = osgDB::readRefShaderFile(osg::Shader::FRAGMENT, path.toStdString() + "/shaders/pointexcube.fs");
//        program->addShader(_fragmentShader.get());

//        // 创建Uniform并设置值

//        lineGeode->getOrCreateStateSet()->setAttributeAndModes(program);
//    }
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

#ifdef USING_BASEPOINT
    this->addChild(lineGeodeswitch.get());
#else
    mapNode->addChild(lineGeodeswitch.get());
#endif


}

void TrackingPathCube::addPoint(const osg::Vec3d &lla)
{
    //转换成弧度
    osg::Vec3d llaRad = osg::Vec3d(osg::DegreesToRadians(lla.x()), osg::DegreesToRadians(lla.y()), lla.z());
    updateLine(llaRad);
    refresh();
}

void TrackingPathCube::addPoints(const std::vector<osg::Vec3d> &llaList_up,
                             const std::vector<double> &llaList_down,
                             const std::vector<std::tuple<osg::Vec4,osg::Vec4>> &cls)
{

    if(llaList_up.empty())
    {
        clearPath();
    }
    else
    {

        osg::Vec4 lineColor = m_lineColor;
        for(int index = 0; index < llaList_up.size(); index ++)
        {
            const auto& lla = llaList_up.at(index);

            osg::Vec3d llaRad = osg::Vec3d(osg::DegreesToRadians(lla.x()), osg::DegreesToRadians(lla.y()), lla.z());
            updateLine(llaRad);
            if(index < cls.size())
            {
                lineColor = std::get<0>(cls.at(index));
                lineColorArray->push_back(lineColor);
            }
        }
        refresh();

    }
}

void TrackingPathCube::updateLineColor(const osg::Vec4d &lineColor)
{
    m_lineColor = lineColor;
    lineColorArray->clear();
    lineColorArray->push_back(lineColor);
    lineColorArray->dirty();
}

void TrackingPathCube::updateLineWidth(const float &lineWidth)
{
    osg::LineWidth* linewidth = dynamic_cast<osg::LineWidth*>(lineGeom->getOrCreateStateSet()->getAttribute(osg::StateAttribute::LINEWIDTH));
    if(linewidth)
    {
        linewidth->setWidth(lineWidth);
    }
    osg::Point* pt = dynamic_cast<osg::Point*>(lineGeom->getOrCreateStateSet()->getAttribute(osg::StateAttribute::POINT));
    if(pt)
    {
        pt->setSize(lineWidth*5);
    }
}

void TrackingPathCube::clearPath()
{
    lineVertexes->clear();
    lineVertexes->dirty();
    if (lineDrawArrays.valid())
    {
        lineDrawArrays->set(m_mode, 0, 0);
    }
    lineGeom->dirtyDisplayList();
    lineGeom->dirtyBound();

    lineColorArray->clear();
    lineColorArray->dirty();

    ///////////////////////////////////////////////////////////////////////////////////
}

void TrackingPathCube::SetRadius(double dRadiusMeter)
{
    m_dRadiusMeter = dRadiusMeter;
    osg::ref_ptr<osg::Uniform> _uniform_length = lineGeom->getOrCreateStateSet()->getUniform("size");
    if(_uniform_length)
    {
        _uniform_length->set((float)(m_dRadiusMeter));
    }
}

void TrackingPathCube::setLineVisible(bool b)
{
    lineGeodeswitch->setNodeMask(b?~0u:0);
}


void TrackingPathCube::initPath(const std::vector<osg::Vec3d> &llaList)
{
    for(auto lla:llaList)
    {
        osg::Vec3d llaRad = osg::Vec3d(osg::DegreesToRadians(lla.x()), osg::DegreesToRadians(lla.y()), lla.z());
        updateLine(llaRad);
    }
    refresh();
}

void TrackingPathCube::XYZ2LLH(const osgEarth::SpatialReference* geoSRS, const osg::Vec3d& vecXYZ, osg::Vec3d& vecLLH)
{
    geoSRS->getEllipsoid()->convertXYZToLatLongHeight(vecXYZ.x(), vecXYZ.y(), vecXYZ.z(), vecLLH.y(), vecLLH.x(), vecLLH.z());
}

void TrackingPathCube::LLH2XYZ(const osgEarth::SpatialReference* geoSRS, const osg::Vec3d& vecLLH, osg::Vec3d& vecXYZ)
{
    geoSRS->getEllipsoid()->convertLatLongHeightToXYZ(vecLLH.y(), vecLLH.x(), vecLLH.z(), vecXYZ.x(), vecXYZ.y(), vecXYZ.z());
}

void TrackingPathCube::updateLine(const osg::Vec3d& newLLA)
{
	int nSize = lineVertexes->size();

	osg::Vec3d newXYZ;//新来的点对应的xyz
	LLH2XYZ(geoSRS, newLLA, newXYZ);
	if (nSize >= 2)
	{
        osg::Vec3d lastFlyPtXYZ = lineVertexes->at(nSize - 2) + basePoint;//倒数第二个存储的航迹点
		osg::Vec3d lastFlyPtLLA;
        XYZ2LLH(geoSRS, lastFlyPtXYZ, lastFlyPtLLA);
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

void TrackingPathCube::refresh()
{
    lineVertexes->dirty();
    lineColorArray->dirty();
    if (lineDrawArrays.valid())
    {
        lineDrawArrays->set(m_mode, 0, lineVertexes->size());
    }

    lineGeom->dirtyDisplayList();
    lineGeom->dirtyBound();
}

void TrackingPathCube::setMode(GLenum newMode)
{
    m_mode = newMode;
}

