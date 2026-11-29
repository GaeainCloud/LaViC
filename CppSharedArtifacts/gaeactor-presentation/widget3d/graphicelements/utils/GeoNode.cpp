#include "GeoNode.h"

#include <osg/PolygonMode>
#include <osg/PolygonOffset>
#include <osg/Point>
#include <osg/LineWidth>
#include <osg/Multisample>
#include <osg/BlendFunc>
#include <osg/LineStipple>

#include "../../SceneData.h"

#include "../../UserCustomEventHandler.h"

namespace GraphicUtil
{

GeoNode::GeoNode(E_GEO_TYPE _geoType, tagGeodeParams &&params, const osg::Vec3& position /*= osg::Vec3(0.0,0.0,0.0)*/, bool bRenderBin /*= false*/, bool bTransparent /*= false*/)
    :m_position(position),
    m_bRenderBin(bRenderBin),
    m_bTransparent(bTransparent),
    m_params(std::move(params)),
    m_geoType(_geoType),
    m_lineWidth(1.0),
    m_pointSize(4)
{
    initGeoNode();
}

GeoNode::~GeoNode()
{
}

osg::ref_ptr<osg::Geode> GeoNode::appendGeode(const tagGeodeParams &geodeparam)
{
    std::tuple<osg::ref_ptr<osg::Geode>, osg::ref_ptr<osg::Geometry>, osg::ref_ptr<osg::Program>>  pGeodeinfo = createGeode(geodeparam);
    m_pGeode = std::get<0>(pGeodeinfo);
    m_pGeometry = std::get<1>(pGeodeinfo);
    this->addChild(m_pGeode);
    return m_pGeode;
}

osg::ref_ptr<osg::Geometry> GeoNode::get_geometry(osg::ref_ptr<osg::Geode> pGeode)
{
    if(pGeode.valid() && pGeode->getNumDrawables() > 0)
    {
        osg::Drawable * pGeomDrawable = pGeode->getDrawable(0);
        if(pGeomDrawable)
        {
            osg::Geometry*  pGeom = pGeomDrawable->asGeometry();
            if(pGeom)
            {
                return pGeom;
            }
        }
    }
    return nullptr;
}

osg::ref_ptr<osg::Program> GeoNode::get_shaderProgram(osg::ref_ptr<osg::Geode> pGeode)
{
    return get_shaderProgram(get_geometry(pGeode));
}

osg::ref_ptr<osg::Program> GeoNode::get_shaderProgram(osg::ref_ptr<osg::Geometry> pGeometry)
{
    if(!pGeometry.valid())
    {
        return nullptr;
    }
    auto pProgramAttribute = pGeometry->getOrCreateStateSet()->getAttribute(osg::StateAttribute::PROGRAM);
    if(pProgramAttribute)
    {
        osg::ref_ptr<osg::Program> pProgram = dynamic_cast<osg::Program*>(pProgramAttribute);
        if(pProgram && pProgram.valid())
        {
            return pProgram;
        }
    }
    return nullptr;
}

osg::ref_ptr<osg::Geode> GeoNode::geode()
{
    return m_pGeode;
}

osg::ref_ptr<osg::Geometry> GeoNode::geometry()
{
    return m_pGeometry;
}

void GeoNode::setRenderBin(bool bRenderBin)
{
    m_bRenderBin = bRenderBin;

    osg::StateSet* text_stateset = m_pGeode->getOrCreateStateSet();
    if(m_bRenderBin)
    {
        text_stateset->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
        text_stateset->setRenderBinDetails(101, "RenderBin");
    }
    else
    {
        text_stateset->setMode(GL_DEPTH_TEST, osg::StateAttribute::OFF);
    }
}

const bool GeoNode::getRenderBin() const
{
    return m_bRenderBin;
}

void GeoNode::setbTransparent(bool bTransparent)
{
    m_bTransparent = bTransparent;

    osg::StateSet* text_stateset = m_pGeode->getOrCreateStateSet();
    if(m_bTransparent)
    {
        text_stateset->setMode(GL_BLEND, osg::StateAttribute::ON);
        text_stateset->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);
        osg::ref_ptr<osg::PolygonMode> polyMode = new osg::PolygonMode(osg::PolygonMode::FRONT_AND_BACK, osg::PolygonMode::FILL);
        text_stateset->setAttribute(polyMode);
    }
    else
    {
        text_stateset->setMode(GL_BLEND, osg::StateAttribute::OFF);
    }
}

const bool GeoNode::getbTransparent() const
{
    return m_bTransparent;
}

void GeoNode::setPosition(const osg::Vec3& position)
{
    m_position = position;
    this->setMatrix(osg::Matrix::translate(position));
}

const osg::Vec3& GeoNode::getPosition() const
{
    return m_position;
}

void GeoNode::setVisible(bool bVisible)
{
    m_bVisible = bVisible;
    m_pGeode->setNodeMask(m_bVisible ? ~0u : 0);
}

const bool GeoNode::getVisible() const
{
    return m_bVisible;
}


void GeoNode::initGeoNode()
{
    if(E_GEO_TYPE_MULTI_GEODES != m_geoType)
    {
        std::tuple<osg::ref_ptr<osg::Geode>, osg::ref_ptr<osg::Geometry>, osg::ref_ptr<osg::Program>>  pGeode = createGeode(m_params);
        m_pGeode = std::get<0>(pGeode);
        m_pGeometry = std::get<1>(pGeode);
        this->addChild(m_pGeode);
    }
    setPosition(m_position);
}

void GeoNode::prepare_updateGeometry(tagGeodeParams &&geodeparam)
{
    osg::ref_ptr<UserCustomEventInfo> timeInfo = new UserCustomEventInfo(UserCustomEventInfo::E_CUSTOM_EVENT_TYPE_UPDATE_GEOMETRY);
    osg::ref_ptr<UserCustomEventUpdateGeometry> peventdata = new UserCustomEventUpdateGeometry();
    peventdata->pNode = this;
    std::vector<tagGeodeParams> geodeparams;
    geodeparams.push_back(std::move(geodeparam));
    peventdata->geodeparams = std::move(geodeparams);
    timeInfo->peventdata = peventdata.get();
    OSGHandler::getInstance().getEventQueue()->userEvent(timeInfo);
}

void GeoNode::prepare_appendGeometry(std::vector<tagGeodeParams> &&geodeparams)
{
    osg::ref_ptr<UserCustomEventInfo> timeInfo = new UserCustomEventInfo(UserCustomEventInfo::E_CUSTOM_EVENT_TYPE_APPEND_GEOMETRY);
    osg::ref_ptr<UserCustomEventUpdateGeometry> peventdata = new UserCustomEventUpdateGeometry();
    peventdata->pNode = this;
    peventdata->geodeparams = std::move(geodeparams);
    timeInfo->peventdata = peventdata.get();
    OSGHandler::getInstance().getEventQueue()->userEvent(timeInfo);
}

void GeoNode::prepare_updateGridGeometry(osg::ref_ptr<osg::Node> pPremeshNode, osg::ref_ptr<osg::Node> pIndexNode, int e_grid_type, std::vector<tagGenrateGridParams> &&grid_geometry)
{
    osg::ref_ptr<UserCustomEventInfo> timeInfo = new UserCustomEventInfo(UserCustomEventInfo::E_CUSTOM_EVENT_TYPE_UPDATE_GRID_GEOMETRY);
    osg::ref_ptr<UserCustomEventUpdateGeometry> peventdata = new UserCustomEventUpdateGeometry();
    peventdata->pPremeshNode = pPremeshNode;
    peventdata->pIndexNode = pIndexNode;
    peventdata->e_grid_type = e_grid_type;
    peventdata->m_tagGeodeParams = std::move(grid_geometry);
    timeInfo->peventdata = peventdata.get();
    OSGHandler::getInstance().getEventQueue()->userEvent(timeInfo);
}

void GeoNode::prepare_updateOrbitLinesGeometry(tagGeodeParams &&geodeparam)
{
    osg::ref_ptr<UserCustomEventInfo> timeInfo = new UserCustomEventInfo(UserCustomEventInfo::E_CUSTOM_EVENT_TYPE_UPDATE_ORBIT_GEOMETRY);
    osg::ref_ptr<UserCustomEventUpdateGeometry> peventdata = new UserCustomEventUpdateGeometry();
    peventdata->pNode = this;
    std::vector<tagGeodeParams> geodeparams;
    geodeparams.push_back(std::move(geodeparam));
    peventdata->geodeparams = std::move(geodeparams);
    timeInfo->peventdata = peventdata.get();
    OSGHandler::getInstance().getEventQueue()->userEvent(timeInfo);
}

bool GeoNode::updateGeometry(osg::ref_ptr<osg::Geode> pGeode, const tagGeodeParams &geodeparam)
{
    osg::ref_ptr<osg::Geometry>  pGeom;
    if(pGeode && pGeode->getNumDrawables() > 0)
    {
        osg::Drawable * pGeomDrawable = pGeode->getDrawable(0);
        if(pGeomDrawable)
        {
            pGeom = pGeomDrawable->asGeometry();
        }
    }
    if(!pGeode.valid() && !pGeom.valid())
    {
        return false;
    }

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
        if(!geodeparam.colors.empty())
        {
            pColors = new osg::Vec4Array;//颜色数组
            if(geodeparam.colors.empty() || geodeparam.colors.size() == 1 || geodeparam.colors.size() != geodeparam.vertexes.size())
            {
                if(geodeparam.colors.empty() || geodeparam.colors.size() == 1)
                {
                    pGeom->setColorArray(pColors);
                    pGeom->setColorBinding(osg::Geometry::BIND_OVERALL);
                }
                else
                {
                    if(geodeparam.colors.size() == geodeparam.drawarrays.size() ||
                        geodeparam.colors.size() == geodeparam.drawindices.size()  ||
                        geodeparam.colors.size() == geodeparam.drawarrays.size() + geodeparam.drawindices.size())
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
        if(!geodeparam.normals.empty())
        {
            pNormals = new osg::Vec3Array;//法线数组
            if(geodeparam.normals.empty() || geodeparam.normals.size() == 1 || geodeparam.normals.size() != geodeparam.vertexes.size())
            {
                if(geodeparam.normals.empty() || geodeparam.normals.size() == 1)
                {
                    pGeom->setNormalArray(pNormals);
                    pGeom->setNormalBinding(osg::Geometry::BIND_OVERALL);
                }
                else
                {
                    if(geodeparam.normals.size() == geodeparam.drawarrays.size() ||
                        geodeparam.normals.size() == geodeparam.drawindices.size()  ||
                        geodeparam.normals.size() == geodeparam.drawarrays.size() + geodeparam.drawindices.size())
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
            if(!geodeparam.colors.empty())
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
            if(!geodeparam.normals.empty())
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
        if (pVertexes && !geodeparam.vertexes.empty())
        {
            pVertexes->reserve(pVertexes->size() + geodeparam.vertexes.size());
            pVertexes->insert(pVertexes->end(), geodeparam.vertexes.begin(), geodeparam.vertexes.end());
        }

        if(pColors && !geodeparam.colors.empty())
        {
            pColors->reserve(pColors->size() + geodeparam.colors.size());
            pColors->insert(pColors->end(), geodeparam.colors.begin(), geodeparam.colors.end());
        }

        if(pNormals && !geodeparam.normals.empty())
        {
            pNormals->reserve(pNormals->size() + geodeparam.normals.size());
            pNormals->insert(pNormals->end(), geodeparam.normals.begin(), geodeparam.normals.end());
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

        if (!geodeparam.drawindices.empty() || !geodeparam.drawarrays.empty())
        {
            pGeom->removePrimitiveSet(0, pGeom->getNumPrimitiveSets());
        }

        for(int index = 0; index < geodeparam.drawarrays.size(); index++)
        {
            const tagGeodeParams::tagDrawArraysParams & _tagDrawArraysParams = geodeparam.drawarrays.at(index);
            setStateAttribute(pGeom,_tagDrawArraysParams.mode, _tagDrawArraysParams.mode == osg::PrimitiveSet::POINTS ? geodeparam.pointSize : geodeparam.lineWidth);
            osg::ref_ptr<osg::DrawArrays> lineDrawArrays = new osg::DrawArrays(_tagDrawArraysParams.mode, startindex+_tagDrawArraysParams.startpos, _tagDrawArraysParams.count);
            pGeom->addPrimitiveSet(lineDrawArrays);
        }
        for(int index = 0; index < geodeparam.drawindices.size(); index++)
        {
            const tagGeodeParams::tagDrawIndicesParams & _tagDrawIndicesParams = geodeparam.drawindices.at(index);
            setStateAttribute(pGeom,_tagDrawIndicesParams.mode, _tagDrawIndicesParams.mode == osg::PrimitiveSet::POINTS ? geodeparam.pointSize : geodeparam.lineWidth);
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
        if(geodeparam.drawindices.empty() && geodeparam.drawarrays.empty())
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
                    pDrawArrays->set(geodeparam.mode, 0, pVertexes->size());
                }
                else
                {
                    osg::ref_ptr<osg::DrawArrays> lineDrawArrays = new osg::DrawArrays(geodeparam.mode, 0, pVertexes->size());
                    pGeom->addPrimitiveSet(lineDrawArrays);
                }
            }
            else
            {
                pGeom->removePrimitiveSet(0, pGeom->getNumPrimitiveSets());
            }
        }


        osg::StateSet *pStateSet = pGeom->getOrCreateStateSet();

        if(geodeparam.bBlend)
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

        pGeom->dirtyGLObjects();
        pGeom->dirtyDisplayList();
        pGeom->dirtyBound();
        pGeode->dirtyBound();
    }
    return true;
}

bool GeoNode::appendGeometry(osg::ref_ptr<osg::Geode> pGeode, const std::vector<tagGeodeParams> &geodeparams)
{
    osg::ref_ptr<osg::Geometry>  pGeom;
    if(pGeode && pGeode->getNumDrawables() > 0)
    {
        osg::Drawable * pGeomDrawable = pGeode->getDrawable(0);
        if(pGeomDrawable)
        {
            pGeom = pGeomDrawable->asGeometry();
        }
    }
    if(!pGeode.valid() && !pGeom.valid())
    {
        return false;
    }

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

            for (auto i = 0; i < linesize; ++i)
            {
                const tagGeodeParams &line = geodeparams[i];


                osg::StateSet *pStateSet = pGeom->getOrCreateStateSet();

                if(line.bBlend)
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
                        setStateAttribute(pGeom,_tagDrawArraysParams.mode, _tagDrawArraysParams.mode == osg::PrimitiveSet::POINTS ? line.pointSize : line.lineWidth);
                        osg::ref_ptr<osg::DrawArrays> lineDrawArrays = new osg::DrawArrays(_tagDrawArraysParams.mode, startindex+_tagDrawArraysParams.startpos, _tagDrawArraysParams.count);
                        pGeom->addPrimitiveSet(lineDrawArrays);
                    }
                    for(int index = 0; index < line.drawindices.size(); index++)
                    {
                        const tagGeodeParams::tagDrawIndicesParams & _tagDrawIndicesParams = line.drawindices.at(index);

                        setStateAttribute(pGeom,_tagDrawIndicesParams.mode, _tagDrawIndicesParams.mode == osg::PrimitiveSet::POINTS ? line.pointSize : line.lineWidth);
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
                        setStateAttribute(pGeom,line.mode, line.mode == osg::PrimitiveSet::POINTS ? line.pointSize : line.lineWidth);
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

    return true;
}

bool GeoNode::updateGridGeometry(osg::ref_ptr<osg::Node> pPremeshNode, osg::ref_ptr<osg::Node> pIndexNode, int e_grid_type, const std::vector<tagGenrateGridParams> &grid_geometry)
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
    return true;
}

bool GeoNode::updateOrbitLinesGeometry(osg::ref_ptr<osg::Geode> pGeode, const tagGeodeParams &geodeparam)
{
    osg::ref_ptr<osg::Geometry>  pGeom;
    if(pGeode && pGeode->getNumDrawables() > 0)
    {
        osg::Drawable * pGeomDrawable = pGeode->getDrawable(0);
        if(pGeomDrawable)
        {
            pGeom = pGeomDrawable->asGeometry();
        }
    }
    if(!pGeode.valid() && !pGeom.valid())
    {
        return false;
    }

    if(m_geoType == E_GEO_TYPE_ORBIT)
    {
        if(pGeom)
        {
            osg::Vec3Array* pVertexes = nullptr;
            osg::Vec4Array* pColors = nullptr;
            osg::Vec3Array* pNormals = nullptr;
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
                if(!geodeparam.colors.empty())
                {
                    pColors = new osg::Vec4Array;//颜色数组
                    if(geodeparam.colors.empty() || geodeparam.colors.size() == 1 || geodeparam.colors.size() != geodeparam.vertexes.size())
                    {
                        if(geodeparam.colors.empty() || geodeparam.colors.size() == 1)
                        {
                            pGeom->setColorArray(pColors);
                            pGeom->setColorBinding(osg::Geometry::BIND_OVERALL);
                        }
                        else
                        {
                            if(geodeparam.colors.size() == geodeparam.drawarrays.size() ||
                                geodeparam.colors.size() == geodeparam.drawindices.size()  ||
                                geodeparam.colors.size() == geodeparam.drawarrays.size() + geodeparam.drawindices.size())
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
                if(!geodeparam.normals.empty())
                {
                    pNormals = new osg::Vec3Array;//法线数组
                    if(geodeparam.normals.empty() || geodeparam.normals.size() == 1 || geodeparam.normals.size() != geodeparam.vertexes.size())
                    {
                        if(geodeparam.normals.empty() || geodeparam.normals.size() == 1)
                        {
                            pGeom->setNormalArray(pNormals);
                            pGeom->setNormalBinding(osg::Geometry::BIND_OVERALL);
                        }
                        else
                        {
                            if(geodeparam.normals.size() == geodeparam.drawarrays.size() ||
                                geodeparam.normals.size() == geodeparam.drawindices.size()  ||
                                geodeparam.normals.size() == geodeparam.drawarrays.size() + geodeparam.drawindices.size())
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
                osg::DrawArrays* pDrawArrays = nullptr;
                osg::PrimitiveSet * pPrimitiveSet = pGeom->getPrimitiveSet(0);
                if(pPrimitiveSet)
                {
                    pDrawArrays = dynamic_cast<osg::DrawArrays*>(pPrimitiveSet);
                }
                if(pDrawArrays)
                {
                    unsigned int NumPrimitiveSets = pGeom->getNumPrimitiveSets();
                    pGeom->removePrimitiveSet(0, NumPrimitiveSets);
                    pDrawElementsUInt = new osg::DrawElementsUInt(geodeparam.mode);
                    pGeom->addPrimitiveSet(pDrawElementsUInt);
                }
                else
                {
                    pDrawElementsUInt = dynamic_cast<osg::DrawElementsUInt*>(pPrimitiveSet);
                }
            }

            if(pVertexes && pDrawElementsUInt)
            {
                if(pColors && pGeom->getColorBinding() == osg::Geometry::BIND_OVERALL)
                {
                    if(!geodeparam.colors.empty())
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
                    if(!geodeparam.normals.empty())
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

                int newappendsize = m_orbit_points_max_num / 10;

                if (pVertexes->size() + geodeparam.vertexes.size() <= m_orbit_points_max_num)
                {
                    // 末端拷贝
                    for (int i = 0; i < geodeparam.vertexes.size(); i++)
                    {
                        int32_t cur_write_index = m_write_index + i;
                        if (pColors && pVertexes->size() > newappendsize)
                        {
                            int pre_index = pVertexes->size() - newappendsize;
                            pColors->at(pre_index) = m_orbit_points_old_color;
                        }
                        pVertexes->push_back(geodeparam.vertexes.at(i));
                        if (pColors && i < geodeparam.colors.size())
                        {
                            pColors->push_back(geodeparam.colors.at(i));
                        }
                        if (pNormals && i < geodeparam.normals.size())
                        {
                            pNormals->push_back(geodeparam.normals.at(i));
                        }

                        pDrawElementsUInt->push_back(cur_write_index);
                    }
                }
                else
                {
                    // 两端拷贝
                    for (int i = 0; i < geodeparam.vertexes.size(); i++)
                    {
                        int32_t cur_write_index = (m_write_index + i) % m_orbit_points_max_num;
                        if (pColors)
                        {
                            int pre_index = (cur_write_index - newappendsize + m_orbit_points_max_num) % m_orbit_points_max_num;
                            pColors->at(pre_index) = m_orbit_points_old_color;
                        }

                        pVertexes->at(cur_write_index) = geodeparam.vertexes.at(i);

                        if (pColors && i < geodeparam.colors.size())
                        {
                            pColors->at(cur_write_index) = geodeparam.colors.at(i);
                        }

                        if (pNormals && i < geodeparam.normals.size())
                        {
                            pNormals->at(cur_write_index) = geodeparam.normals.at(i);
                        }
                    }
#if 0
                    pDrawElementsUInt->clear();
                    for(int i = 0;i < pVertexes->size()-1; i++)
                    {
                        int32_t _read_index = (m_write_index + geodeparam.vertexes.size() + 1 + i) % m_orbit_points_max_num;
                        pDrawElementsUInt->push_back(_read_index);
                    }
#else
                    pDrawElementsUInt->resize(pVertexes->size()-1);
                    for(int i = 0;i < pVertexes->size()-1; i++)
                    {
                        pDrawElementsUInt->at(i) = (m_write_index + geodeparam.vertexes.size() + 1 + i) % m_orbit_points_max_num;
                    }
#endif
                }
                m_write_index += geodeparam.vertexes.size();
                m_write_index %= m_orbit_points_max_num;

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
                setStateAttribute(pGeom,geodeparam.mode, geodeparam.mode == osg::PrimitiveSet::POINTS ? geodeparam.pointSize : geodeparam.lineWidth);
                pVertexes->dirty();
                if(pColors)
                {
                    pColors->dirty();
                }
                if(pNormals)
                {
                    pNormals->dirty();
                }
                if(pDrawElementsUInt)
                {
                    pDrawElementsUInt->dirty();
                }
                pGeom->dirtyGLObjects();
                pGeom->dirtyDisplayList();
                pGeom->dirtyBound();
                pGeode->dirtyBound();
            }
        }
    }
    return true;
}




std::tuple<osg::ref_ptr<osg::Geode>, osg::ref_ptr<osg::Geometry>, osg::ref_ptr<osg::Program>> GeoNode::createGeode(const tagGeodeParams& params)
{
    osg::ref_ptr<osg::Geode> pGeode = new osg::Geode;
    if(!params.name.empty())
    {
        pGeode->setName(params.name);
    }
    osg::ref_ptr<osg::Geometry> pGeometry = createGeometry(params);
    osg::ref_ptr<osg::Program> pProgram = updateShaderProgram(pGeometry, std::make_tuple(params.vspath,params.gspath,params.fspath));
    pGeode->addDrawable(pGeometry);
    pGeode->dirtyBound();
    return std::make_tuple(pGeode,pGeometry,pProgram);
}

osg::ref_ptr<osg::Geometry> GeoNode::createGeometry(const tagGeodeParams &params)
{
    osg::ref_ptr<osg::Geometry>  pGeometry = new osg::Geometry;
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
    pGeometry->setVertexArray(pVertexes);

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
                pGeometry->setColorArray(pColors);
                pGeometry->setColorBinding(osg::Geometry::BIND_OVERALL);
            }
            else
            {
                if(params.colors.size() == params.drawarrays.size() ||
                    params.colors.size() == params.drawindices.size()  ||
                    params.colors.size() == params.drawarrays.size() + params.drawindices.size())
                {
                    pColors->reserve(params.colors.size());
                    pColors->insert(pColors->end(), params.colors.begin(), params.colors.end());
                    pGeometry->setColorArray(pColors);
                    pGeometry->setColorBinding(osg::Geometry::BIND_PER_PRIMITIVE_SET);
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
                    pGeometry->setColorArray(pColors);
                    pGeometry->setColorBinding(osg::Geometry::BIND_OVERALL);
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

            pGeometry->setColorArray(pColors);
            pGeometry->setColorBinding(osg::Geometry::BIND_PER_VERTEX);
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
                pGeometry->setNormalArray(pNormals);
                pGeometry->setNormalBinding(osg::Geometry::BIND_OVERALL);
            }
            else
            {
                if(params.normals.size() == params.drawarrays.size() ||
                    params.normals.size() == params.drawindices.size()  ||
                    params.normals.size() == params.drawarrays.size() + params.drawindices.size())
                {
                    pNormals->reserve(params.normals.size());
                    pNormals->insert(pNormals->end(), params.normals.begin(), params.normals.end());
                    pGeometry->setNormalArray(pNormals);
                    pGeometry->setNormalBinding(osg::Geometry::BIND_PER_PRIMITIVE_SET);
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
                    pGeometry->setNormalArray(pNormals);
                    pGeometry->setNormalBinding(osg::Geometry::BIND_OVERALL);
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
            pGeometry->setNormalArray(pNormals);
            pGeometry->setNormalBinding(osg::Geometry::BIND_PER_VERTEX);
        }
    }
    //    pGeometry->setFogCoordArray()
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
        pGeometry->setTexCoordArray(0, pTexCoord);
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
    //        pGeometry->setVertexAttribArray(4, pTangents);
    //        pGeometry->setVertexAttribBinding(4,osg::Geometry::BIND_PER_VERTEX);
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
    //        pGeometry->setVertexAttribArray(5, pBitangents);
    //        pGeometry->setVertexAttribBinding(5,osg::Geometry::BIND_PER_VERTEX);
    //    }

    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    osg::StateSet *pStateSet = pGeometry->getOrCreateStateSet();
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    for(int index = 0; index < params.drawarrays.size(); index++)
    {
        const tagGeodeParams::tagDrawArraysParams & _tagDrawArraysParams = params.drawarrays.at(index);
        setStateAttribute(pGeometry, _tagDrawArraysParams.mode, _tagDrawArraysParams.mode == osg::PrimitiveSet::POINTS ? params.pointSize : params.lineWidth);
        osg::ref_ptr<osg::DrawArrays> lineDrawArrays = new osg::DrawArrays(_tagDrawArraysParams.mode, _tagDrawArraysParams.startpos, _tagDrawArraysParams.count);
        pGeometry->addPrimitiveSet(lineDrawArrays);
    }
    for(int m = 0; m < params.drawindices.size(); m++)
    {
        const tagGeodeParams::tagDrawIndicesParams & _tagDrawIndicesParams = params.drawindices.at(m);

        setStateAttribute(pGeometry, _tagDrawIndicesParams.mode, _tagDrawIndicesParams.mode == osg::PrimitiveSet::POINTS ? params.pointSize : params.lineWidth);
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
        pGeometry->addPrimitiveSet(lineDrawElementsUInt);
    }

    if(params.drawarrays.empty() && params.drawindices.empty())
    {
        setStateAttribute(pGeometry, params.mode, params.mode == osg::PrimitiveSet::POINTS ? params.pointSize : params.lineWidth);

#if 1
        osg::ref_ptr<osg::DrawArrays> lineDrawArrays = new osg::DrawArrays(params.mode, startindex, subsize);
        pGeometry->addPrimitiveSet(lineDrawArrays);
#else
        osg::DrawElementsUInt* pDrawElementsUInt = new osg::DrawElementsUInt(params.mode);
        for (auto j = startindex; j < startindex + subsize; ++j)
        {
            pDrawElementsUInt->push_back(j);
        }
        pGeometry->addPrimitiveSet(pDrawElementsUInt);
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

    pStateSet->setAttributeAndModes(new osg::PolygonOffset(1.0f, 1.0f), osg::StateAttribute::ON);

    if(params.bCullface)
    {
        osg::ref_ptr<osg::CullFace> cullface = new osg::CullFace(osg::CullFace::BACK);
        pStateSet->setAttribute(cullface.get());
        pStateSet->setMode(GL_CULL_FACE, osg::StateAttribute::ON);
    }

    if(!params.name.empty())
    {
        pGeometry->setName(params.name);
    }
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    pVertexes->dirty();
    pColors->dirty();
    pNormals->dirty();
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    pGeometry->setCullingActive(true);
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    pGeometry->dirtyGLObjects();
    pGeometry->dirtyDisplayList();
    pGeometry->dirtyBound();
    return pGeometry;
}

void GeoNode::setStateAttribute(osg::ref_ptr<osg::Geometry> pGeometry, osg::PrimitiveSet::Mode mode, const float &lineWidth)
{
    osg::StateSet *pStateSet = pGeometry->getOrCreateStateSet();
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
}

osg::Vec4 GeoNode::orbit_points_old_color() const
{
    return m_orbit_points_old_color;
}

void GeoNode::setOrbit_points_old_color(const osg::Vec4 &newOrbit_points_old_color)
{
    m_orbit_points_old_color = newOrbit_points_old_color;
}

int32_t GeoNode::orbit_points_max_num() const
{
    return m_orbit_points_max_num;
}

void GeoNode::setOrbit_points_max_num(int32_t newOrbit_points_max_num)
{
    m_orbit_points_max_num = newOrbit_points_max_num;
}

GeoNode::E_GEO_TYPE GeoNode::geoType() const
{
    return m_geoType;
}

void GeoNode::setGeoType(E_GEO_TYPE newGeoType)
{
    m_geoType = newGeoType;
}

float GeoNode::getPointSize() const
{
    return m_pointSize;
}

void GeoNode::setPointSize(float newPointSize)
{
    m_pointSize = newPointSize;
    setStateAttribute(m_pGeometry,osg::PrimitiveSet::POINTS, m_pointSize);
}

float GeoNode::getLineWidth() const
{
    return m_lineWidth;
}

void GeoNode::setLineWidth(float newLineWidth)
{
    m_lineWidth = newLineWidth;
    setStateAttribute(m_pGeometry,osg::PrimitiveSet::LINES, m_lineWidth);
}

osg::ref_ptr<osg::Program> GeoNode::updateShaderProgram(osg::ref_ptr<osg::Geometry> pGeometry, const std::tuple<std::string, std::string, std::string> &shaderpath /*= std::make_tuple("","","")*/)
{
    if((!std::get<0>(shaderpath).empty()||
         !std::get<1>(shaderpath).empty()||
         !std::get<2>(shaderpath).empty()) &&
        pGeometry.valid())
    {
        // 设置几何着色器
        osg::ref_ptr<osg::Program> pProgram = new osg::Program;

        if(!std::get<0>(shaderpath).empty())
        {
            auto _vertexShader = osgDB::readRefShaderFile(osg::Shader::VERTEX, std::get<0>(shaderpath));
            pProgram->addShader(_vertexShader.get());
            //            std::cout<<"add vs shader "<<params.vspath<<std::endl;
        }
        if(!std::get<1>(shaderpath).empty())
        {
            auto _geometryShader = osgDB::readRefShaderFile(osg::Shader::GEOMETRY, std::get<1>(shaderpath));
            pProgram->addShader(_geometryShader.get());
            //            std::cout<<"add gs shader "<<params.gspath<<std::endl;
        }
        if(!std::get<2>(shaderpath).empty())
        {
            auto _fragmentShader = osgDB::readRefShaderFile(osg::Shader::FRAGMENT, std::get<2>(shaderpath));
            pProgram->addShader(_fragmentShader.get());
            //            std::cout<<"add fs shader "<<params.fspath<<std::endl;
        }

        // 创建Uniform并设置值
        pGeometry->getOrCreateStateSet()->setAttributeAndModes(pProgram);
        return pProgram;
    }
    return nullptr;
}
}
