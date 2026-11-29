/***************************************************************************
 * QGeoView is a Qt / C ++ widget for visualizing geographic data.
 * Copyright (C) 2018-2020 Andrey Yaroshenko.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program; if not, see https://www.gnu.org/licenses.
 ****************************************************************************/

#pragma once

#include <QPointF>
#include <QRectF>
#include <QVector>
#include "gaeactor_utils_global.h"
#include "base_define.h"
namespace projectionmercator {

class GAEACTOR_UTILS_EXPORT GeoLatLngRect
{
public:
    GeoLatLngRect();
    GeoLatLngRect(double lat1, double lon1, double lat2, double lon2);
    GeoLatLngRect(LAT_LNG const& pos1, LAT_LNG const& pos2);
    GeoLatLngRect(const GeoLatLngRect& other);
    GeoLatLngRect(const GeoLatLngRect&& other);
    GeoLatLngRect& operator=(const GeoLatLngRect& other);
    GeoLatLngRect& operator=(const GeoLatLngRect&& other);

    LAT_LNG topLeft() const;
    LAT_LNG topRight() const;
    LAT_LNG bottomLeft() const;
    LAT_LNG bottomRight() const;
    double lonLeft() const;
    double lonRigth() const;
    double latBottom() const;
    double latTop() const;

    bool contains(LAT_LNG const& pos) const;
    bool contains(GeoLatLngRect const& rect) const;
    bool intersects(GeoLatLngRect const& rect) const;
private:
    LAT_LNG mTopLeft;
    LAT_LNG mBottomRight;
};

class GAEACTOR_UTILS_EXPORT ProjectionEPSG3857
{
public:
    ProjectionEPSG3857();
    virtual ~ProjectionEPSG3857() = default;

    static GeoLatLngRect boundaryGeoRect();
    static QRectF boundaryProjRect();

    static QPointF geoToProj(LAT_LNG const& geoPos);
    static LAT_LNG projToGeo(QPointF const& projPos);
    static QRectF geoToProj(GeoLatLngRect const& geoRect);
    static GeoLatLngRect projToGeo(QRectF const& projRect);

    static double geodesicMeters(QPointF const& projPos1, QPointF const& projPos2);
    static double geodesicMeters(LAT_LNG const& geoPos1, LAT_LNG const& geoPos2);



    static void getMercatorArcPoint(QVector<LAT_LNG> &ret,
                                    const LAT_LNG& center,
                                                                              const LAT_LNG& arcpt,
                                                                              int spanangle,
                                                                                double distance = 1.2,
                                                                         bool bAssignedDis = false);
    static void getArcPoint(QVector<LAT_LNG> &ret,
                                                                 const LAT_LNG& center,
                                                                      const LAT_LNG& arcpt,
                                                                      int spanangle);


    static void generateMercatorArcPoint(QVector<LAT_LNG> &ret,
                                                                              const LAT_LNG& center,
                                                                       const LAT_LNG& arcpt,
                                                                       int startangle,
                                                                       int spanangle,
                                                                              double distance = 1.2,
                                                                              bool bAssignedDis = false);
    static void generateArcPoint(QVector<LAT_LNG> &ret,
                                                                      const LAT_LNG& center,
                                                               const LAT_LNG& arcpt,
                                                               int startangle,
                                                               int spanangle);
    static double greatCircleDistanceRads(const LAT_LNG &a, const LAT_LNG &b);
    static double getAngle(const LAT_LNG& center,
                           const LAT_LNG& arcpt);

    static QVector<LAT_LNG> generateCirclePoint(const LAT_LNG& center,double radius);


    static GeoLatLngRect targetArea();

    static LAT_LNG randPos(const GeoLatLngRect& targetArea);

    static std::vector<LAT_LNG> randListPos(const GeoLatLngRect& targetArea, int randnum);

    static GeoLatLngRect randRect(const GeoLatLngRect& targetArea, const QSizeF& size);

    static GeoLatLngRect randRect(const GeoLatLngRect& targetArea, int baseSize);
    static QSizeF randSize(int baseSize);


    static double degreeToRadian(double degree);
    static double radianToDegree(double radian);

    static LAT_LNG wgs84_to_gcj02(double wgLat, double wgLon);
    static LAT_LNG gcj02_to_wgs84(double gcLat, double gcLon);
    static bool outOfChina(double lat, double lon);
    static double transformLat(double x, double y);
    static double transformLon(double x, double y);

    static std::tuple<double,double,double> calculateBraring(const LAT_LNG& a, const LAT_LNG& b);

private:
    static double mEarthRadius;
    static double mEarthRadiusShrot;
    static double mOriginShift;
    static double mff;
    static GeoLatLngRect mGeoBoundary;
    static QRectF mProjBoundary;
};
}
