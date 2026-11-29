#ifndef LOCATIONHELPER_H
#define LOCATIONHELPER_H

#include <h3api.h>
#ifdef __cplusplus
extern "C" {
#endif
#include <polyfill.h>
#ifdef __cplusplus
}  // extern "C"
#endif

#include <inttypes.h>
#include <stdio.h>
#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>

#include "base_define.h"
#include <QList>
#include "gaeactor_utils_location_global.h"


//#define  MAX_CHILD_NUM (10000*5)
#define  MAX_CHILD_NUM (7000)

class GAEACTOR_UTILS_LOCATION_EXPORT LocationHelper
{
public:
    LocationHelper();

    ~LocationHelper();

    static void createSource();
    static void releaseSource();
    static bool isCellContainCell(H3INDEX parentIndex, H3INDEX childindex);
    static bool isCellContainLatLng(H3INDEX parentIndex, double lat, double lng);
    static bool isContain(H3INDEX parentIndex, H3INDEX childIndex);
    static bool isIntersect(H3INDEX IndexA, H3INDEX IndexB);
    static bool isContains(H3INDEX parentIndex, H3INDEX childIndex);

    //用短除法的思想得到二进制，之后将数据从后往前读取
    static void OutputBin(char const* const _Format, uint64_t input, int len = 64, bool bcomplete = true, bool bLine = true);
    //用短除法的思想得到二进制，之后将数据从后往前读取
    static void ShortDivOutputBin(uint64_t input);

    static void doCoords(H3INDEX &ret, double lat, double lng, int res);
    static void doCell(LatLng& ret, H3INDEX h);
    static double greatDistanceKm(H3INDEX a,H3INDEX b);
    static double greatDistanceM(H3INDEX a,H3INDEX b);
    static void doCellBoundary(CellBoundary& ret, H3INDEX hindexed);
    static void getIndexInfo(H3INDEX &ret,double lat, double lng, int res);

    static void bboxCenter(const BBox *bbox, LatLng *center);
    static bool bboxContains(const BBox *bbox, const LatLng *point);

    static double calculatePolygonArea(const std::vector<LatLng> &_polygon_latlng_rads);
    static int getPolygonRes(const std::vector<LatLng> &_polygon_latlng_rads);
    static void getPolygon(HEXIDX_ARRAY& h3indexlist,LatLng* data, int num);
    static void getPolygonBoundary(std::vector<CellBoundary> &cellboundary, const std::vector<LatLng>& data);
    static int getPolygonIndex(HEXIDX_ARRAY& h3indexlist,const std::vector<LatLng>& data, int64_t max_child_num = MAX_CHILD_NUM);
    static void getPathIndex(HEXIDX_ARRAY& h3indexlist,const std::vector<LatLng>& data, int res);
    static int getPolygonIndexEx(HEXIDX_ARRAY& h3indexlist,const std::vector<LatLng>& data, int64_t max_child_num = MAX_CHILD_NUM);
    static void getPolygonResulutionIndex(HEXIDX_ARRAY& h3indexlist,const std::vector<LatLng>& data,int res);
    static void getPolygonOverlappingResolutionIndex(HEXIDX_ARRAY& h3indexlist,const std::vector<LatLng>& data,int res);
    static void getIndexBoundary(std::vector<std::tuple<H3INDEX, CellBoundary> > &h3boundaryarray, const HEXIDX_ARRAY &indexlist);

    static int getPolygonCells(HEXIDX_ARRAY& h3indexlist, const GeoPolygon *geoPolygon, int64_t max_child_num = MAX_CHILD_NUM);
    static int getPolygonCellsEx(HEXIDX_ARRAY& h3indexlist, const GeoPolygon *geoPolygon, int64_t max_child_num = MAX_CHILD_NUM);
    static void getPolygonResolutionCells(HEXIDX_ARRAY& h3indexlist, const GeoPolygon *geoPolygon, int res);
    static void getPolygonOverlappingResolutionCells(HEXIDX_ARRAY& h3indexlist, const GeoPolygon *geoPolygon, int res);
    static bool isNeighborCells(const H3INDEX& srcindex, const H3INDEX& dstindex);

    static void build_geometry(LatLng *nodes, int count);
    static void getSubIndexCells(HEXIDX_ARRAY& h3indexlist, double lat, double lng, int res);
    static void getIndexChildCells(HEXIDX_ARRAY& h3indexlist, double lat, double lng, int parentres, int childres);
    static void getIndexSubChildCells(HEXIDX_ARRAY& h3indexlist, H3INDEX parentindex, int parentres, int childres);

    static bool isintersection(H3INDEX a, H3INDEX b);
    static void getTargetResolutionIndexs(std::unordered_map<UINT64, H3INDEX>& ret, const H3INDEX &srch3index, QList<UINT64>& reslist);

    static void getLineCells(HEXIDX_ARRAY& h3indexlist, H3INDEX IndexA, H3INDEX IndexB);
    static void getArcCells(HEXIDX_ARRAY& h3indexlist, H3INDEX a, H3INDEX b, int spanangle, int res, QVector<LAT_LNG> &geolatlnglist);
    static void getArcCells(HEXIDX_ARRAY& h3indexlist,
                            LatLng a,
                            LatLng b,
                            int spanangle,
                            QVector<LAT_LNG> &geolatlnglist,
                            double distance = 1.2,
                            bool bAssignedDis = false,
                            int res = -1,bool bLine = false);
    static void getArcCellPts(QVector<LAT_LNG> &ret, H3INDEX a, H3INDEX b, int spanangle,int res);
    static int getresolution(H3INDEX a);
    static void conversionHexidxResolution(H3INDEX &dst, const H3INDEX& src,int res);
    static void getHexidxsGeoPos(QVector<LAT_LNG>&ret, const HEXIDX_ARRAY &hexidxslist);
    static void getHexidxsConvexHull(QVector<LAT_LNG>&ret,const HEXIDX_ARRAY &hexidxslist);
    static void getHexidxsBoundaryConvexHull(QVector<LAT_LNG>&ret,const HEXIDX_ARRAY &hexidxslist);
    static void getConvexHull(QVector<LAT_LNG>&ret,const QVector<LAT_LNG> &src);


    static double degreeToRadian(double degree);
    static double radianToDegree(double radian);
private:
    static void bboxFromGeoLoop(const GeoLoop *loop, BBox *bbox);
    static bool bboxIsTransmeridian(const BBox *bbox);
    static double constrainLng(double lng);
    static bool pointInsideGeoLoop(const GeoLoop *loop, const BBox *bbox, const LatLng *coord);
    static bool isCellContainCoordPt(H3INDEX parentIndex, const LatLng &coordpoint);
public:


    static H3INDEX *m_childrens;
    static int m_out;
    static std::vector<double> m_res_edge_avg_length;
};
#endif
