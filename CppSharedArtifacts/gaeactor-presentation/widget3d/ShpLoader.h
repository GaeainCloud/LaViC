#ifndef SHPLOADER_H_
#define SHPLOADER_H_
#include <QString>
#include <osg/Node>
#include <osg/Vec3d>
#include <osgEarthAnnotation/FeatureNode>
#include <osgEarth/SpatialReference>
#include <osgEarthSymbology/Color>
#include <osgEarthSymbology/Style>
#include <osgEarthSymbology/AltitudeSymbol>
#include <osgEarthFeatures/FeatureModelLayer>

#include "gaeactor_presentation_global.h"

class GAEACTOR_PRESENTATION_EXPORT ShpLoader : public osg::Group
{
public:
    ShpLoader(osgEarth::MapNode *mapNode,
              const QString &modelPath,
              const osgEarth::Symbology::Color &fill_cl=osgEarth::Symbology::Color(152.0f / 255, 251.0f / 255, 152.0f / 255, 0.8f),
              const osgEarth::Symbology::Color &boundary_cl = osgEarth::Symbology::Color("#FA8072"),
              const float& fWidthMeter = 1.0);
    ~ShpLoader();

	void SetHeight(double dHeightMeter);

    void SetFillColor(const osgEarth::Symbology::Color& c);

    void SetClampModel(osgEarth::Symbology::AltitudeSymbol::Clamping eClamping);

	void SetLineWidth(float fWidthMeter);

    void SetLineColor(const osgEarth::Symbology::Color &c);

    void setVisible(bool b);
private:
    void AddAnno();

private:
    osgEarth::MapNode* m_mapNode = nullptr;
    osg::ref_ptr<osgEarth::Map> m_map = nullptr;

    const osgEarth::SpatialReference* m_geoSRS = nullptr;
    osg::ref_ptr<osgEarth::Features::FeatureModelLayer> fml = nullptr;
    std::string filePath ;

    osgEarth::Symbology::Color m_boundary_cl;

};

#endif // ShpLoader_H_
