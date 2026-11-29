#ifndef GEONODE_H
#define GEONODE_H
#include <osg/Geode>
#include <osg/MatrixTransform>

#include "gaeactor_presentation_global.h"
#include "../../CommFunc.h"
namespace GraphicUtil
{
    class GAEACTOR_PRESENTATION_EXPORT GeoNode : public osg::MatrixTransform
	{
        friend class UserCustomEventHandler;
	public:
        enum E_GEO_TYPE
        {
            E_GEO_TYPE_UNKNOWN,
            E_GEO_TYPE_NORMAL,
            E_GEO_TYPE_MULTI_GEODES,
            E_GEO_TYPE_ORBIT,
        };
        GeoNode(E_GEO_TYPE _geoType = E_GEO_TYPE_NORMAL,tagGeodeParams &&params = tagGeodeParams(), const osg::Vec3& position = osg::Vec3(0.0,0.0,0.0), bool bRenderBin = false, bool bTransparent = false);
        ~GeoNode();


        //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        osg::ref_ptr<osg::Geode> appendGeode(const tagGeodeParams &geodeparam);
        osg::ref_ptr<osg::Program> get_shaderProgram(osg::ref_ptr<osg::Geode> pGeode);
        osg::ref_ptr<osg::Program> get_shaderProgram(osg::ref_ptr<osg::Geometry> pGeometry);
        osg::ref_ptr<osg::Geometry> get_geometry(osg::ref_ptr<osg::Geode> pGeode);
        //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        osg::ref_ptr<osg::Geode> geode();
        osg::ref_ptr<osg::Geometry> geometry();
        //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

        void setRenderBin(bool bRenderBin);
        const bool getRenderBin() const;
        void setbTransparent(bool bTransparent);
        const bool getbTransparent() const;
        void setPosition(const osg::Vec3& position);
        const osg::Vec3& getPosition() const;
        void setVisible(bool bVisible);
        const bool getVisible() const;
        float getLineWidth() const;
        void setLineWidth(float newLineWidth);
        float getPointSize() const;
        void setPointSize(float newPointSize);
        E_GEO_TYPE geoType() const;
        void setGeoType(E_GEO_TYPE newGeoType);
        int32_t orbit_points_max_num() const;
        void setOrbit_points_max_num(int32_t newOrbit_points_max_num);

        osg::Vec4 orbit_points_old_color() const;
        void setOrbit_points_old_color(const osg::Vec4 &newOrbit_points_old_color);
        //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        osg::ref_ptr<osg::Program> updateShaderProgram(osg::ref_ptr<osg::Geometry> pGeometry, const std::tuple<std::string, std::string, std::string> &shaderpath = std::make_tuple("","",""));
        //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        void prepare_updateGeometry(tagGeodeParams &&geodeparam);
        void prepare_appendGeometry(std::vector<tagGeodeParams> &&geodeparams);
        void prepare_updateGridGeometry(osg::ref_ptr<osg::Node> pPremeshNode, osg::ref_ptr<osg::Node> pIndexNode, int e_grid_type, std::vector<tagGenrateGridParams> &&grid_geometry);
        void prepare_updateOrbitLinesGeometry(tagGeodeParams &&geodeparam);
        //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    protected:
        void initGeoNode();

        std::tuple<osg::ref_ptr<osg::Geode>, osg::ref_ptr<osg::Geometry>, osg::ref_ptr<osg::Program> > createGeode(const tagGeodeParams& params);
        osg::ref_ptr<osg::Geometry> createGeometry(const tagGeodeParams &params);
        void setStateAttribute(osg::ref_ptr<osg::Geometry> pGeometry, osg::PrimitiveSet::Mode mode,const float &lineWidth);

        bool updateGeometry(osg::ref_ptr<osg::Geode> pGeode, const tagGeodeParams &geodeparam);
        bool appendGeometry(osg::ref_ptr<osg::Geode> pGeode, const std::vector<tagGeodeParams> &geodeparams);
        bool updateGridGeometry(osg::ref_ptr<osg::Node> pPremeshNode, osg::ref_ptr<osg::Node> pIndexNode, int e_grid_type, const std::vector<tagGenrateGridParams> &grid_geometry);
        bool updateOrbitLinesGeometry(osg::ref_ptr<osg::Geode> pGeode, const tagGeodeParams &geodeparam);
	protected:
        osg::ref_ptr<osg::Geode> m_pGeode;
        osg::ref_ptr<osg::Geometry> m_pGeometry;
        osg::Vec3 m_position;
        bool m_bVisible;
        bool m_bRenderBin;
        bool m_bTransparent;

        tagGeodeParams m_params;
        E_GEO_TYPE m_geoType = E_GEO_TYPE_NORMAL;
        float m_lineWidth = 1.0;
        float m_pointSize = 4.0;
        int32_t m_write_index = 0;
        int32_t m_read_index = 0;

        int32_t m_orbit_points_max_num = 0;
        osg::Vec4 m_orbit_points_old_color;
    };
}
#endif // TEXTNODE_H
