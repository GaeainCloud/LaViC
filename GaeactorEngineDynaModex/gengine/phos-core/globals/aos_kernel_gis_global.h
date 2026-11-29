#ifndef GEOJSONGLOBAL_H
#define GEOJSONGLOBAL_H

#include <QString>
#include <QVector>
#include <QMap>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QJsonDocument>
#include "aos_kernel_global_base.h"
namespace aos {

DECLARE_CONSTANT_QSTRING(geojson_features , "features")
DECLARE_CONSTANT_QSTRING(geojson_type , "type")
DECLARE_CONSTANT_QSTRING(geojson_feature_type , "Feature")
DECLARE_CONSTANT_QSTRING(geojson_geometry , "geometry")
DECLARE_CONSTANT_QSTRING(geojson_geometries , "geometries")
DECLARE_CONSTANT_QSTRING(geojson_geometry_type , "type")
DECLARE_CONSTANT_QSTRING(geojson_geometry_coordinates , "coordinates")
DECLARE_CONSTANT_QSTRING(geojson_properties , "properties")

DECLARE_CONSTANT_QSTRING(geojson_background , "background")


DECLARE_CONSTANT_QSTRING(geojson_properties_ptyArray , "ptyArray")

//
// properties singular form
//
DECLARE_CONSTANT_QSTRING(geojson_properties_radius , "radius")
DECLARE_CONSTANT_QSTRING(geojson_properties_pitch  , "pitch")
DECLARE_CONSTANT_QSTRING(geojson_properties_roll   , "roll")
DECLARE_CONSTANT_QSTRING(geojson_properties_yaw    , "yaw")
DECLARE_CONSTANT_QSTRING(geojson_properties_heading, "heading")
DECLARE_CONSTANT_QSTRING(geojson_properties_note1   , "note1")
DECLARE_CONSTANT_QSTRING(geojson_properties_note2   , "note2")
DECLARE_CONSTANT_QSTRING(geojson_properties_note3   , "note3")
DECLARE_CONSTANT_QSTRING(geojson_properties_note4   , "note4")
DECLARE_CONSTANT_QSTRING(geojson_properties_note5   , "note5")
DECLARE_CONSTANT_QSTRING(geojson_properties_note6   , "note6")

//
// properties plural form
//
DECLARE_CONSTANT_QSTRING(geojson_properties_radii      , "radii")
DECLARE_CONSTANT_QSTRING(geojson_properties_pitches    , "pitches")
DECLARE_CONSTANT_QSTRING(geojson_properties_rolls      , "roll")
DECLARE_CONSTANT_QSTRING(geojson_properties_yaws       , "yaws")
DECLARE_CONSTANT_QSTRING(geojson_properties_headings   , "headings")
DECLARE_CONSTANT_QSTRING(geojson_properties_notes1     , "notes1")
DECLARE_CONSTANT_QSTRING(geojson_properties_notes2     , "notes2")
DECLARE_CONSTANT_QSTRING(geojson_properties_notes3     , "notes3")
DECLARE_CONSTANT_QSTRING(geojson_properties_notes4     , "notes4")
DECLARE_CONSTANT_QSTRING(geojson_properties_notes5     , "notes5")
DECLARE_CONSTANT_QSTRING(geojson_properties_notes6     , "notes6")

DECLARE_CONSTANT_QSTRING(geojson_properties_notes      , "notes")


DECLARE_CONSTANT_QSTRING(component_geojson , "geojson")

enum GeoJsonGeometryType {

    GeoPoint = 1,
    GeoMultiPoint = 2,
    GeoLineString = 3,
    GeoMultiLineString = 4,
    GeoPolygon = 5,
    GeoMultiPolygon = 6,
    GeoGeometryCollection = 100

};

struct GeoJsonGeometryNameToType : QMap<QString, aos::GeoJsonGeometryType> {

    GeoJsonGeometryNameToType() {

        operator[]("Point") = GeoPoint;
        operator[]("MultiPoint") = GeoMultiPoint;
        operator[]("LineString") = GeoLineString;
        operator[]("MultiLineString") = GeoMultiLineString;
        operator[]("Polygon") = GeoPolygon;
        operator[]("MultiPolygon") = GeoMultiPolygon;
        operator[]("GeometryCollection") = GeoGeometryCollection;

    }
};

struct GeoJsonGeometryTypeToName : QMap<aos::GeoJsonGeometryType, QString> {

    GeoJsonGeometryTypeToName() {

        operator[](GeoPoint) = "Point";
        operator[](GeoMultiPoint) = "MultiPoint";
        operator[](GeoLineString) = "LineString";
        operator[](GeoMultiLineString) = "MultiLineString";
        operator[](GeoPolygon) = "Polygon";
        operator[](GeoMultiPolygon) = "MultiPolygon";
        operator[](GeoGeometryCollection) = "GeometryCollection";

    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(GeoJsonGeometryNameToType , geojson_geom_name_to_type)
DECLARE_CONSTANT_STRUCT_TYPEDEF(GeoJsonGeometryTypeToName , geojson_geom_type_to_name)


}


#endif // GEOJSONGLOBAL_H
