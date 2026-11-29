#include "ShpLoader.h"

#include <osgEarthDrivers/gdal/GDALOptions>
#include <osgEarthDrivers/cache_filesystem/FileSystemCache>
#include <osgEarthDrivers/feature_ogr/OGRFeatureOptions>

#include <osgEarthFeatures/FeatureSourceLayer>
#include <osgEarthUtil/EarthManipulator>
#include <QFileInfo>
#include <QCoreApplication>

#include <gdal.h>
#include <gdal_priv.h>
#include <ogrsf_frmts.h>

ShpLoader::ShpLoader(osgEarth::MapNode* mapNode,
                     const QString &modelPath,
                     const osgEarth::Symbology::Color &fill_cl,
                     const osgEarth::Symbology::Color &boundary_cl,
                     const float& fWidthMeter)
{
    m_boundary_cl = boundary_cl;
    this->m_mapNode = mapNode;
//    m_geoSRS = mapNode->getMapSRS();
    m_geoSRS = mapNode->getMapSRS()->getGeographicSRS();


    filePath = modelPath.toStdString();
    osgEarth::Drivers::OGRFeatureOptions featureData;
    featureData.url() = filePath;

    // Make a feature source layer and add it to the Map:
    osgEarth::Features::FeatureSourceLayerOptions ogrLayer;
    ogrLayer.name() = filePath + "_source";
    ogrLayer.featureSource() = featureData;
    osgEarth::Features::FeatureSourceLayer*  featureSourceLayer = new osgEarth::Features::FeatureSourceLayer(ogrLayer);
    m_mapNode->getMap()->addLayer(featureSourceLayer);
    osgEarth::Features::FeatureSource *features = featureSourceLayer->getFeatureSource();
    if (!features)
    {
        std::cout<<" open file failed "<< filePath <<std::endl;
        return;
    }

    osgEarth::Style _Style;
    //可见性
    _Style.getOrCreate<osgEarth::Symbology::RenderSymbol>()->depthTest() = true;

    //贴地设置
    _Style.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->clamping() = osgEarth::AltitudeSymbol::CLAMP_TO_TERRAIN;
    _Style.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->technique() = osgEarth::AltitudeSymbol::TECHNIQUE_DRAPE;
//    _Style.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->technique() = osgEarth::AltitudeSymbol::TECHNIQUE_MAP;
    _Style.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->clampingResolution() = 0.005;



    //设置矢量面样式（包括边界线）
    _Style.getOrCreateSymbol<osgEarth::Symbology::LineSymbol>()->stroke()->color() = boundary_cl;
    _Style.getOrCreateSymbol<osgEarth::Symbology::LineSymbol>()->stroke()->width() = fWidthMeter;
    _Style.getOrCreateSymbol<osgEarth::Symbology::LineSymbol>()->tessellationSize()->set(1, osgEarth::Units::KILOMETERS);

     _Style.getOrCreate<osgEarth::Symbology::PolygonSymbol>()->outline() = true;
     _Style.getOrCreate<osgEarth::Symbology::PolygonSymbol>()->fill()->color() = fill_cl;


    osgEarth::Features::FeatureModelLayerOptions fmlOpt;
    fmlOpt.name() = filePath;
    fmlOpt.featureSourceLayer() = filePath + "_source";
    fmlOpt.enableLighting() = false;
    fmlOpt.styles() = new osgEarth::Symbology::StyleSheet();
    fmlOpt.styles()->addStyle(_Style);

    fml = new osgEarth::Features::FeatureModelLayer(fmlOpt);
    m_mapNode->getMap()->addLayer(fml);





//    // 打开.dbf文件
//    GDALDataset *poDS;
//    poDS = (GDALDataset*) GDALOpenEx(file_dbf.toStdString().c_str(), GDAL_OF_VECTOR, NULL, NULL, NULL);

//    if(poDS != NULL)
//    {
//        // 获取图层
//        OGRLayer  *poLayer;
//        poLayer = poDS->GetLayer(0);

//        // 遍历图层中的特征
//        OGRFeature *poFeature;
//        poFeature = poLayer->GetNextFeature();
//        while(poFeature != NULL) {
//            // 获取属性数据
//            const char *attribute_value = poFeature->GetFieldAsString("attribute_name");

//            // 在这里，你可以将属性数据转换为OSG格式，并添加到你的场景图中

//            poFeature = poLayer->GetNextFeature();
//        }

//        // 清理
//        GDALClose(poDS);
//    }

    AddAnno();
}

ShpLoader::~ShpLoader()
{
}


void ShpLoader::SetHeight(double dHeightMeter)
{
    if(fml)
    {
        osgEarth::Style* _m_Style = fml->getFeatureModelLayerOptions().styles()->getStyle(filePath);
        _m_Style->getOrCreate<osgEarth::Symbology::ExtrusionSymbol>()->height() = dHeightMeter;
    }
}

void ShpLoader::SetFillColor(const osgEarth::Symbology::Color &c)
{
    if(fml)
    {
        osgEarth::Style* _m_Style = fml->getFeatureModelLayerOptions().styles()->getStyle(filePath);
        _m_Style->getOrCreate<osgEarth::Symbology::PolygonSymbol>()->fill()->color() = c;
    }
}

void ShpLoader::SetClampModel(osgEarth::Symbology::AltitudeSymbol::Clamping eClamping)
{
    if(fml)
    {
        osgEarth::Style* _m_Style = fml->getFeatureModelLayerOptions().styles()->getStyle(filePath);
        _m_Style->getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->clamping() = eClamping;
    }
}

void ShpLoader::SetLineWidth(float fWidthMeter)
{
    if(fml)
    {
        bool bOutline = fWidthMeter > 0.0;

        osgEarth::Style* _m_Style = fml->getFeatureModelLayerOptions().styles()->getStyle(filePath);
        _m_Style->getOrCreate<osgEarth::Symbology::PolygonSymbol>()->outline() = bOutline;
        if (bOutline)
        {
            _m_Style->getOrCreate<osgEarth::Symbology::LineSymbol>()->stroke()->width() = fWidthMeter;
            _m_Style->getOrCreate<osgEarth::Symbology::LineSymbol>()->stroke()->smooth() = true;
            //        m_Style.getOrCreate<osgEarth::Symbology::LineSymbol>()->useGLLines() = true;
        }
        else
        {
            _m_Style->remove<osgEarth::Symbology::LineSymbol>();
        }
    }
}

void ShpLoader::SetLineColor(const osgEarth::Symbology::Color& c)
{
    if(fml)
    {
        fml->getFeatureModelLayerOptions().styles()->getStyle(filePath)->getOrCreate<osgEarth::Symbology::LineSymbol>()->stroke()->color() = c;
    }
}

void ShpLoader::setVisible(bool b)
{
    if(fml)
    {
        fml->setVisible(b);
    }
}

#ifdef Q_OS_WIN32
#include <windows.h>
#endif

void unicodeToUTF8(const std::wstring &src, std::string& result)
{
    int n = WideCharToMultiByte( CP_UTF8, 0, src.c_str(), -1, 0, 0, 0, 0 );
    result.resize(n);
    ::WideCharToMultiByte( CP_UTF8, 0, src.c_str(), -1, (char*)result.c_str(), result.length(), 0, 0 );
}

void gb2312ToUnicode_ex(const std::string& src, std::wstring& result)
{
    int n = MultiByteToWideChar( CP_ACP, 0, src.c_str(), -1, NULL, 0 );
    result.resize(n);
    ::MultiByteToWideChar( CP_ACP, 0, src.c_str(), -1, (LPWSTR)result.c_str(), result.length());
}

void gb2312ToUtf8(const std::string& src, std::string& result)
{
    std::wstring strWideChar;
    gb2312ToUnicode_ex(src, strWideChar);
    unicodeToUTF8(strWideChar, result);
}

void ShpLoader::AddAnno()
{
    osgEarth::Symbology::Style labelStyle;

//    std::string name = "[NAME99]";		//如果需要显示汉字，则需要转换成UTF-8编码
    std::string name = "[CNTRY_NAME]";		//如果需要显示汉字，则需要转换成UTF-8编码
//    std::string name = "[jzmc]";		//如果需要显示汉字，则需要转换成UTF-8编码
    labelStyle.getOrCreateSymbol<osgEarth::Symbology::TextSymbol>()->content() = osgEarth::Symbology::StringExpression(name);
    labelStyle.getOrCreateSymbol<osgEarth::Symbology::TextSymbol>()->priority() = 1;//osgEarth::NumericExpression("[pop_cntry]");

//    QString script = "function getFillColor(feature) {\
//        var attributeValue = feature.get('地名');\
//        if (attributeValue > 10) {\
//            return '#FF0000'; // 红色\
//        } else if (attributeValue > 5) {\
//        return '#00FF00'; // 绿色\
//        } else {\
//        return '#0000FF'; // 蓝色\
//        }\
//    }";
//        m_Style.getOrCreate<osgEarth::Symbology::PolygonSymbol>()->script() = osgEarth::Symbology::StringExpression(script.toStdString());

//    {//style stuff
//        Style style;
//        style.setName("default");
//        TextSymbol* ts = style.getOrCreateSymbol<TextSymbol>();
//        ts->content() = StringExpression("[name]");
//        ts->size()=16.f;
//        ts->fill()->color() = Color::White;
//        ts->halo()->color() = Color::DarkGray;
//        StyleSheet* ss = new StyleSheet;
//        ss->addStyle(style);
//        StyleSelector selector;
//        selector.name() = "default";
//        selector.query()->expression() = "scalerank <= 1";
//        ss->addSelector(selector);
//        layer->setStyleSheet(ss);
//    }


    labelStyle.getOrCreateSymbol<osgEarth::Symbology::TextSymbol>()->size() = 16.0f;
    labelStyle.getOrCreateSymbol<osgEarth::Symbology::TextSymbol>()->alignment() = osgEarth::Symbology::TextSymbol::ALIGN_CENTER_CENTER;
 //   labelStyle.getOrCreateSymbol<osgEarth::Symbology::TextSymbol>()->fill()->color() = osgEarth::Symbology::Color::White;
    labelStyle.getOrCreateSymbol<osgEarth::Symbology::TextSymbol>()->fill()->color() = m_boundary_cl;

    //可见性
    labelStyle.getOrCreate<osgEarth::Symbology::RenderSymbol>()->depthTest() = false;

    //贴地设置
//    labelStyle.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->clamping() = osgEarth::AltitudeSymbol::CLAMP_TO_TERRAIN;
//    labelStyle.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->technique() = osgEarth::AltitudeSymbol::TECHNIQUE_SCENE;
    //                    _Style.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->technique() = osgEarth::AltitudeSymbol::TECHNIQUE_DRAPE;
    //                    _Style.getOrCreate<osgEarth::Symbology::AltitudeSymbol>()->resolution() = 0.005;

    labelStyle.getOrCreateSymbol<osgEarth::Symbology::TextSymbol>()->halo()->color() = osgEarth::Symbology::Color::Red;
    labelStyle.getOrCreateSymbol<osgEarth::Symbology::TextSymbol>()->encoding() = osgEarth::Symbology::TextSymbol::ENCODING_UTF8;
    QString fontFile = QCoreApplication::applicationDirPath() + "/res/fonts/NotoSansSC-Regular.ttf";
    labelStyle.getOrCreateSymbol<osgEarth::Symbology::TextSymbol>()->font() = fontFile.toStdString();			//如果显示汉字，需要支持中文字库的字体

//    // 启用深度测试和深度写入
//    labelStyle.getOrCreateSymbol<osgEarth::Symbology::RenderSymbol>()->depthTest() = true;
//    labelStyle.getOrCreateSymbol<osgEarth::Symbology::RenderSymbol>()->renderBin() = "RenderBin";
//    labelStyle.getOrCreateSymbol<osgEarth::Symbology::RenderSymbol>()->order() = 102;


    // 启用遮挡剔除
//    labelStyle.getOrCreateSymbol<osgEarth::Symbology::TextSymbol>()->occlusionCullAltitude() = 500;
//    labelStyle.getOrCreateSymbol<osgEarth::Symbology::TextSymbol>()->occlusionCull() = true;
    // and configure a model layer:
    osgEarth::Features::FeatureModelLayerOptions fmlOpt;
    fmlOpt.name() = filePath + "_labels";
    fmlOpt.featureSourceLayer() = filePath + "_source";
    fmlOpt.styles() = new osgEarth::Symbology::StyleSheet();
    fmlOpt.styles()->addStyle(labelStyle);

    osg::ref_ptr<osgEarth::Features::FeatureModelLayer> fmlTMP = new osgEarth::Features::FeatureModelLayer(fmlOpt);
    m_mapNode->getMap()->addLayer(fmlTMP);
}
