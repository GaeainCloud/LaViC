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

#include "ProjectionEPSG3857.h"

#include <QLineF>
#include <QtMath>
#include <QDebug>
#include <QDateTime>
#include "head_define.h"
namespace projectionmercator {
GeoLatLngRect::GeoLatLngRect()
{}

GeoLatLngRect::GeoLatLngRect(double lat1, double lon1, double lat2, double lon2)
{
    mTopLeft = LAT_LNG{qMax(lat1, lat2), qMin(lon1, lon2)};
    mBottomRight = LAT_LNG{qMin(lat1, lat2), qMax(lon1, lon2)};
}

GeoLatLngRect::GeoLatLngRect(LAT_LNG const& pos1, LAT_LNG const& pos2)
{
    mTopLeft = LAT_LNG{qMax(pos1.lat, pos2.lat), qMin(pos1.lng, pos2.lng)};
    mBottomRight = LAT_LNG{qMin(pos1.lat, pos2.lat), qMax(pos1.lng, pos2.lng)};
}

GeoLatLngRect::GeoLatLngRect(const GeoLatLngRect& other)
    : mTopLeft(other.mTopLeft)
    , mBottomRight(other.mBottomRight)
{}

GeoLatLngRect::GeoLatLngRect(const GeoLatLngRect&& other)
    : mTopLeft(std::move(other.mTopLeft))
    , mBottomRight(std::move(other.mBottomRight))
{}

GeoLatLngRect& GeoLatLngRect::operator=(const GeoLatLngRect& other)
{
    mTopLeft = other.mTopLeft;
    mBottomRight = other.mBottomRight;
    return *this;
}

GeoLatLngRect& GeoLatLngRect::operator=(const GeoLatLngRect&& other)
{
    mTopLeft = std::move(other.mTopLeft);
    mBottomRight = std::move(other.mBottomRight);
    return *this;
}

LAT_LNG GeoLatLngRect::topLeft() const
{
    return mTopLeft;
}

LAT_LNG GeoLatLngRect::topRight() const
{
    return LAT_LNG{mTopLeft.lat, mBottomRight.lng};
}

LAT_LNG GeoLatLngRect::bottomLeft() const
{
    return LAT_LNG{mBottomRight.lat, mTopLeft.lng};
}

LAT_LNG GeoLatLngRect::bottomRight() const
{
    return mBottomRight;
}

double GeoLatLngRect::lonLeft() const
{
    return mTopLeft.lng;
}

double GeoLatLngRect::lonRigth() const
{
    return mBottomRight.lng;
}

double GeoLatLngRect::latBottom() const
{
    return mBottomRight.lat;
}

double GeoLatLngRect::latTop() const
{
    return mTopLeft.lat;
}

bool GeoLatLngRect::contains(LAT_LNG const& pos) const
{
    return (lonLeft() <= pos.lng && pos.lng < lonRigth() && latBottom() < pos.lat &&
            pos.lat <= latTop());
}

bool GeoLatLngRect::contains(GeoLatLngRect const& rect) const
{
    return (lonLeft() <= rect.lonLeft() && rect.lonRigth() <= lonRigth() && latBottom() <= rect.latBottom() &&
            rect.latTop() <= latTop());
}

bool GeoLatLngRect::intersects(const GeoLatLngRect& rect) const
{
    return contains(rect.topLeft()) || contains(rect.topRight()) || contains(rect.bottomLeft()) ||
           contains(rect.bottomRight()) || rect.contains(topLeft()) || rect.contains(topRight()) ||
           rect.contains(bottomLeft()) || rect.contains(bottomRight());
}


double ProjectionEPSG3857::mEarthRadius = 6378137.0; /* meters */
double ProjectionEPSG3857::mEarthRadiusShrot = 6356752.314245; /* meters */

double ProjectionEPSG3857::mOriginShift = 2.0 * M_PI * mEarthRadius / 2.0;;
GeoLatLngRect ProjectionEPSG3857::mGeoBoundary = GeoLatLngRect(85, -180, -85, +180);
QRectF ProjectionEPSG3857::mProjBoundary = geoToProj(mGeoBoundary);
double ProjectionEPSG3857::mff = 1 /  298.257223563;


ProjectionEPSG3857::ProjectionEPSG3857()
{
//    mEarthRadius = 6378137.0; /* meters */
//    mOriginShift = 2.0 * M_PI * mEarthRadius / 2.0;
//    mGeoBoundary = GeoLatLngRect(85, -180, -85, +180);
//    mProjBoundary = geoToProj(mGeoBoundary);
}

double ProjectionEPSG3857::degreeToRadian(double degree)
{
    return degree * M_PI / 180.0;
}

double ProjectionEPSG3857::radianToDegree(double radian)
{
    return radian * 180.0 / M_PI;
}

GeoLatLngRect ProjectionEPSG3857::boundaryGeoRect()
{
    return mGeoBoundary;
}

QRectF ProjectionEPSG3857::boundaryProjRect()
{
    return mProjBoundary;
}

QPointF ProjectionEPSG3857::geoToProj(const LAT_LNG& geoPos)
{
    const double lon = geoPos.lng;
    const double lat = (geoPos.lat > mGeoBoundary.topLeft().lat) ? mGeoBoundary.topLeft().lat
                                                                               : geoPos.lat;
    const double x = lon * mOriginShift / 180.0;
    const double preY = -qLn(qTan((90.0 + lat) * M_PI / 360.0)) / (M_PI / 180.0);
    const double y = preY * mOriginShift / 180.0;
    return QPointF(x, y);
}

LAT_LNG ProjectionEPSG3857::projToGeo(const QPointF& projPos)
{
    const double lon = (projPos.x() / mOriginShift) * 180.0;
    const double preLat = (-projPos.y() / mOriginShift) * 180.0;
    const double lat = 180.0 / M_PI * (2.0 * qAtan(qExp(preLat * M_PI / 180.0)) - M_PI / 2.0);
    return LAT_LNG{lat, lon};
}

QRectF ProjectionEPSG3857::geoToProj(const GeoLatLngRect& geoRect)
{
    QRectF rect;
    rect.setTopLeft(geoToProj(geoRect.topLeft()));
    rect.setBottomRight(geoToProj(geoRect.bottomRight()));
    return rect;
}

GeoLatLngRect ProjectionEPSG3857::projToGeo(const QRectF& projRect)
{
    return GeoLatLngRect(projToGeo(projRect.topLeft()), projToGeo(projRect.bottomRight()));
}

double ProjectionEPSG3857::geodesicMeters(const QPointF& projPos1, const QPointF& projPos2)
{
    const LAT_LNG geoPos1 = projToGeo(projPos1);
    const LAT_LNG geoPos2 = projToGeo(projPos2);
    const double latitudeArc = (geoPos1.lat - geoPos2.lat) * M_PI / 180.0;
    const double longitudeArc = (geoPos1.lng - geoPos2.lng) * M_PI / 180.0;
    const double latitudeH = qPow(sin(latitudeArc * 0.5), 2);
    const double lontitudeH = qPow(sin(longitudeArc * 0.5), 2);
    const double lonFactor = cos(geoPos1.lat * M_PI / 180.0) * cos(geoPos2.lat * M_PI / 180.0);
    const double arcInRadians = 2.0 * asin(sqrt(latitudeH + lonFactor * lontitudeH));
    return mEarthRadius * arcInRadians;
}

double ProjectionEPSG3857::geodesicMeters(const LAT_LNG &geoPos1, const LAT_LNG &geoPos2)
{
    const double latitudeArc = (geoPos1.lat - geoPos2.lat) * M_PI / 180.0;
    const double longitudeArc = (geoPos1.lng - geoPos2.lng) * M_PI / 180.0;
    const double latitudeH = qPow(sin(latitudeArc * 0.5), 2);
    const double lontitudeH = qPow(sin(longitudeArc * 0.5), 2);
    const double lonFactor = cos(geoPos1.lat * M_PI / 180.0) * cos(geoPos2.lat * M_PI / 180.0);
    const double arcInRadians = 2.0 * asin(sqrt(latitudeH + lonFactor * lontitudeH));
    return mEarthRadius * arcInRadians;
}

void ProjectionEPSG3857::getMercatorArcPoint(QVector<LAT_LNG> &ret,const LAT_LNG &center, const LAT_LNG &arcpt, int spanangle,
                                                              double distance,
                                                              bool bAssignedDis)
{
    double degrees = getAngle(center,arcpt);
    int startangle = degrees - spanangle/2;
    generateMercatorArcPoint(ret,center, arcpt, startangle, spanangle,distance,bAssignedDis);
}

void ProjectionEPSG3857::getArcPoint(QVector<LAT_LNG> &ret,const LAT_LNG &center, const LAT_LNG &arcpt, int spanangle)
{
    double degrees = getAngle(center,arcpt);
    int startangle = degrees - spanangle/2;
    generateArcPoint(ret,center, arcpt, startangle, spanangle);
}

double ProjectionEPSG3857::greatCircleDistanceRads(const LAT_LNG &a, const LAT_LNG &b)
{
    double sinLat = sin((b.lat - a.lat) / 2.0);
    double sinLng = sin((b.lng - a.lng) / 2.0);
    double A = sinLat * sinLat + cos(a.lat) * cos(b.lat) * sinLng * sinLng;
    return 2 * atan2(sqrt(A), sqrt(1 - A));
}


double ProjectionEPSG3857::getAngle(const LAT_LNG& center,
                const LAT_LNG& arcpt)
{
    LAT_LNG locationA{(center.lat*M_PI/180), (center.lng*M_PI/180)};
    LAT_LNG locationB{(arcpt.lat*M_PI/180),(arcpt.lng*M_PI/180)};
    double a = sin(locationB.lng - locationA.lng) * cos(locationB.lat);
    double b = cos(locationA.lat) * sin(locationB.lat) - sin(locationA.lat) * cos(locationB.lat) * cos(locationB.lng - locationA.lng);
    double radians = atan2(a, b);
    double degrees = radians * 180 / M_PI;
    if(degrees > 0)
    {
        degrees = 180+(180 - degrees);
    }
    if(degrees < 0)
    {
        degrees = fabs(degrees);
    }
    return degrees;
}

QVector<LAT_LNG> ProjectionEPSG3857::generateCirclePoint(const LAT_LNG &center, double radius)
{
    QVector<LAT_LNG> ret;
    QPointF mProjPosCenter = projectionmercator::ProjectionEPSG3857::geoToProj(center);
//    ret.push_back(center);
    for(int i = 0; i < 361; i++)
    {
        //正北方向为起始 逆时针
        //        int angle = (i) % 361;
        int angleval = (i+180) % 361;
        ret.push_back(LAT_LNG{projectionmercator::ProjectionEPSG3857::projToGeo(QPointF(sin(angleval * M_PI/ 180.0f)*radius + mProjPosCenter.x(), cos(angleval * M_PI/ 180.0f)*radius + mProjPosCenter.y()))});
    }
    return ret;
}

GeoLatLngRect ProjectionEPSG3857::targetArea()
{
    return GeoLatLngRect(LAT_LNG{31.525029614929977,103.09173869852884}, LAT_LNG{29.544029022607717,106.62621662988863});
}

LAT_LNG ProjectionEPSG3857::randPos(const GeoLatLngRect& targetArea)
{
    const double latRange = targetArea.latTop() - targetArea.latBottom();
    const double lonRange = targetArea.lonRigth() - targetArea.lonLeft();
    static const int range = 1000;
    return { targetArea.latBottom() + latRange * ((qrand() + QDateTime::currentMSecsSinceEpoch()) % range) / range,
            targetArea.lonLeft() + lonRange * ((qrand() + QDateTime::currentMSecsSinceEpoch()) % range) / range };
}

std::vector<LAT_LNG> ProjectionEPSG3857::randListPos(const GeoLatLngRect &targetArea, int randnum)
{
    std::vector<LAT_LNG> ret;
    ret.reserve(randnum);
    for(int index = 0; index < randnum; index++)
    {
        LAT_LNG pt = randPos(targetArea);
        ret.emplace_back(std::move(pt));
    }
    return ret;
}

GeoLatLngRect ProjectionEPSG3857::randRect(const GeoLatLngRect& targetArea, const QSizeF& size)
{
    const auto baseGeo = randPos(targetArea);
    const auto base = ProjectionEPSG3857::geoToProj(baseGeo);
    return ProjectionEPSG3857::projToGeo({ base, base + QPointF(size.width(), size.height()) });
}

GeoLatLngRect ProjectionEPSG3857::randRect(const GeoLatLngRect& targetArea, int baseSize)
{
    const auto size = randSize(baseSize);
    return randRect(targetArea, size);
}

QSizeF ProjectionEPSG3857::randSize(int baseSize)
{
    const int range = -baseSize / 2;
    return QSize(baseSize + ((qrand() + QDateTime::currentMSecsSinceEpoch()) % range), baseSize + ((qrand() + QDateTime::currentMSecsSinceEpoch()) % range));
}



void ProjectionEPSG3857::generateMercatorArcPoint(QVector<LAT_LNG>& ret,const LAT_LNG& center,
                                                                   const LAT_LNG& arcpt,
                                                                   int startangle,
                                                                   int spanangle,
                                                                   double distance,
                                                                   bool bAssignedDis)
{

    QPointF mProjPosCenter = projectionmercator::ProjectionEPSG3857::geoToProj(center);
    QPointF mProjPosArcpt = projectionmercator::ProjectionEPSG3857::geoToProj(arcpt);

    double radius =  projectionmercator::ProjectionEPSG3857::geodesicMeters(mProjPosCenter, mProjPosArcpt);
    if(bAssignedDis)
    {
        radius = distance;
    }
    else
    {
        radius *= distance;
    }
    ret.resize(2 + spanangle);
    int icount = 0;
    ret[icount] = center;
    icount++;
    for(int i = startangle; i < startangle + spanangle; i++)
    {
        //正北方向为起始 逆时针
//        int angle = (i) % 361;
        int angleval = (i+180) % 361;
        ret[icount] = (LAT_LNG{projectionmercator::ProjectionEPSG3857::projToGeo(QPointF(sin(angleval * M_PI/ 180.0f)*radius + mProjPosCenter.x(), cos(angleval * M_PI/ 180.0f)*radius + mProjPosCenter.y()))});
        icount++;
    }
    ret[icount] = center;
}


void ProjectionEPSG3857::generateArcPoint(QVector<LAT_LNG> &ret,const LAT_LNG& center,
                                                           const LAT_LNG& arcpt,
                                                           int startangle,
                                                           int spanangle)
{
    LAT_LNG locationA{(center.lat*M_PI/180), (center.lng*M_PI/180)};
    LAT_LNG locationB{(arcpt.lat*M_PI/180),(arcpt.lng*M_PI/180)};
    double radius = greatCircleDistanceRads(locationA,locationB)*1.2;
    ret.resize(2 + spanangle);
    int icount = 0;
    ret[icount] = center;
    icount++;
    for(int i = startangle; i < startangle + spanangle; i++)
    {
        //正北方向为起始 逆时针
        //int angle = (i) % 361;
        int angleval = (i+180) % 361;
        ret[icount] = LAT_LNG{(sin(angleval * M_PI/ 180.0f) * radius + locationA.lat)*180/M_PI,
                               (cos(angleval * M_PI/ 180.0f)*radius + locationA.lng)*180/M_PI};
        icount++;
    }
    ret[icount] = center;
}



//#define M_PI (3.14159265358979324)
//#define mEarthRadius (6378245.0)
#define ee (0.00669342162296594323)


LAT_LNG ProjectionEPSG3857::wgs84_to_gcj02(double wgLat, double wgLon)
{
    LAT_LNG ret;
    if (outOfChina(wgLat, wgLon))
    {
        ret.lat = (wgLat);
        ret.lng = (wgLon);
        return ret;
    }
    double dLat = transformLat(wgLon - 105.0, wgLat - 35.0);
    double dLon = transformLon(wgLon - 105.0, wgLat - 35.0);
    double radLat = wgLat / 180.0 * M_PI;
    double magic = sin(radLat);
    magic = 1 - ee * magic * magic;
    double sqrtMagic = sqrt(magic);
    dLat = (dLat * 180.0) / ((mEarthRadius * (1 - ee)) / (magic * sqrtMagic) * M_PI);
    dLon = (dLon * 180.0) / (mEarthRadius / sqrtMagic * cos(radLat) * M_PI);
    ret.lat = (wgLat + dLat);
    ret.lng = (wgLon + dLon);
    return ret;
}


LAT_LNG ProjectionEPSG3857::gcj02_to_wgs84(double gcLat, double gcLon)
{
    LAT_LNG ret;
    if (outOfChina(gcLat, gcLon))
    {
        ret.lat = (gcLat);
        ret.lng = (gcLon);
        return ret;
    }

    double dlat = transformLat(gcLon - 105.0, gcLat - 35.0);
    double dlng = transformLon(gcLon - 105.0, gcLat - 35.0);
    double radlat = gcLat / 180.0 * M_PI;
    double magic = sin(radlat);
    magic = 1 - ee * magic * magic;
    double sqrtmagic = sqrt(magic);
    dlat = (dlat * 180.0) / ((mEarthRadius * (1 - ee)) / (magic * sqrtmagic) * M_PI);
    dlng = (dlng * 180.0) / (mEarthRadius / sqrtmagic * cos(radlat) * M_PI);
    double mglat = gcLat + dlat;
    double mglng = gcLon + dlng;
    ret.lat = (gcLat * 2 - mglat);
    ret.lng = (gcLon * 2 - mglng);
    return ret;
}

/*** gps纠偏算法，适用于google,高德体系的地图* @author Administrator*/
bool ProjectionEPSG3857::outOfChina(double lat, double lon)
{
//    QRectF rc(QPointF(72.004,55.8271),QPointF(0.8293,137.8347));
//    return !rc.contains(QPointF(lon,lat));
    if (lon < 72.004 || lon > 137.8347)
        return true;
    if (lat < 0.8293 || lat > 55.8271)
        return true;
    return false;
}

double  ProjectionEPSG3857::transformLat(double x, double y)
{
    double ret = -100.0 + 2.0 * x + 3.0 * y + 0.2 * y * y + 0.1 * x * y + 0.2 * sqrt(abs(x));
    ret += (20.0 * sin(6.0 * x * M_PI) + 20.0 * sin(2.0 * x * M_PI)) * 2.0 / 3.0;
    ret += (20.0 * sin(y * M_PI) + 40.0 * sin(y / 3.0 * M_PI)) * 2.0 / 3.0;
    ret += (160.0 * sin(y / 12.0 * M_PI) + 320 * sin(y * M_PI / 30.0)) * 2.0 / 3.0;
    return ret;
}
double  ProjectionEPSG3857::transformLon(double x, double y)
{
    double ret = 300.0 + x + 2.0 * y + 0.1 * x * x + 0.1 * x * y + 0.1 * sqrt(abs(x));
    ret += (20.0 * sin(6.0 * x * M_PI) + 20.0 * sin(2.0 * x * M_PI)) * 2.0 / 3.0;
    ret += (20.0 * sin(x * M_PI) + 40.0 * sin(x / 3.0 * M_PI)) * 2.0 / 3.0;
    ret += (150.0 * sin(x / 12.0 * M_PI) + 300.0 * sin(x / 30.0 * M_PI)) * 2.0 / 3.0;
    return ret;
}

std::tuple<double,double,double> ProjectionEPSG3857::calculateBraring(const LAT_LNG& posa, const LAT_LNG& posb)
{
    auto judge=[] ( double brng){
        if (brng < 0) {
            return brng + 360;
        }
        else
        {
            return brng;
        }
    };
    double lon1 = degreeToRadian(posa.lng);
    double lat1 = degreeToRadian(posa.lat);
    double lon2 = degreeToRadian(posb.lng);
    double lat2 = degreeToRadian(posb.lat);
    double L = lon2 - lon1;
    double tanU1 = (1 - mff) * tan(lat1);
    double cosU1 = 1 / sqrt((1 + tanU1 * tanU1));
    double sinU1 = tanU1 * cosU1;

    double tanU2 = (1 - mff) * tan(lat2);
    double cosU2 = 1 / sqrt((1 + tanU2 * tanU2));
    double sinU2 = tanU2 * cosU2;

    double lambda = L;
    double lambda_ = 0;
    double iterationLimit = 100;

    double cosSq_alpha = 0;

    double sin_delta = 0;
    double cos2_deltaM = 0;
    double cos_delta = 0;
    double delta = 0;
    double sinlambda = 0;
    double coslambda = 0;
    double distance = 0;

    while (abs(lambda - lambda_) > EPSILON_12 && iterationLimit > 0)
    {
        iterationLimit = iterationLimit - 1;
        sinlambda = sin(lambda);
        coslambda = cos(lambda);
        double sinSq_delta = (cosU2 * sinlambda) * (cosU2 * sinlambda) + (cosU1 * sinU2 - sinU1 * cosU2 * coslambda) * (cosU1 * sinU2 - sinU1 * cosU2 * coslambda);
        sin_delta = sqrt(sinSq_delta);
        if (sin_delta == 0)
        {

        }
        cos_delta = sinU1 * sinU2 + cosU1 * cosU2 * coslambda;
        delta = atan2(sin_delta, cos_delta);
        double sin_alpha = cosU1 * cosU2 * sinlambda / sin_delta;
        cosSq_alpha = 1 - sin_alpha * sin_alpha;
        cos2_deltaM = cos_delta - 2 * sinU1 * sinU2 / cosSq_alpha;
        double C = mff / 16 * cosSq_alpha * (4 + mff * (4 - 3 * cosSq_alpha));
        lambda_ = lambda;
        lambda = L + (1 - C) * mff * sin_alpha * (delta + C * sin_delta * (cos2_deltaM + C * cos_delta * (-1 + 2 * cos2_deltaM * cos2_deltaM)));
    }

    double uSq = cosSq_alpha * (mEarthRadius * mEarthRadius - mEarthRadiusShrot * mEarthRadiusShrot) / (mEarthRadiusShrot * mEarthRadiusShrot);
    double A = 1 + uSq / 16384 * (4096 + uSq * (-768 + uSq * (320 - 175 * uSq)));
    double B = uSq / 1024 * (256 + uSq * (-128 + uSq * (74 - 47 * uSq)));
    double delta_delta = B * sin_delta * (cos2_deltaM + B / 4 * (cos_delta * (-1 + 2 * cos2_deltaM * cos2_deltaM) - B / 6 * cos2_deltaM * (-3 + 4 * sin_delta * sin_delta) * (-3 + 4 * cos2_deltaM * cos2_deltaM)));


    distance = mEarthRadiusShrot * A * (delta - delta_delta);
    double fwdAz = atan2(cosU2 * sinlambda, cosU1 * sinU2 - sinU1 * cosU2 * coslambda);
    double revAz = atan2(cosU1 * sinlambda, -sinU1 * cosU2 + cosU1 * sinU2 * coslambda);
    double fwdAz_ = judge(radianToDegree(fwdAz));
    double revAz_ = judge(radianToDegree(revAz));
    distance = distance/1000;

    std::tuple<double,double,double> result;
    result = std::make_tuple(fwdAz_,revAz_,distance);
    return result;
}

}
