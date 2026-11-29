// h3testdemo.cpp : 此文件包含 "main" 函数。程序执行将在此处开始并结束。
//
#include "tbb/concurrent_hash_map.h"
#include "tbb/blocked_range.h"
#include "tbb/parallel_for.h"

#include "LocationHelper.h"

#pragma warning(disable:4996)

#include <h3Index.h>
#include <stdlib.h>
#include <algorithm>
#include <set>

#include "src/algorithm/HullFinder.h"
#include "easy/profiler.h"
#include "head_define.h"
#include "settingsconfig.h"
#include "ProjectionEPSG3857.h"

// Macros for use with polygonAlgos.h
/** Macro: Init iteration vars for GeoLoop */
#define INIT_ITERATION_GEOFENCE int loopIndex = -1

/** Macro: Increment GeoLoop loop iteration, or break if done. */
#define ITERATE_GEOFENCE(geoloop, vertexA, vertexB) \
    if (++loopIndex >= geoloop->numVerts) break;    \
    vertexA = geoloop->verts[loopIndex];            \
    vertexB = geoloop->verts[(loopIndex + 1) % geoloop->numVerts]

/** Macro: Whether a GeoLoop is empty */
#define IS_EMPTY_GEOFENCE(geoloop) geoloop->numVerts == 0


#define NORMALIZE_LNG(lng, isTransmeridian) \
    (isTransmeridian && lng < 0 ? lng + (double)M_2PI : lng)

#define TYPE GeoLoop
#define INIT_ITERATION INIT_ITERATION_GEOFENCE
#define ITERATE ITERATE_GEOFENCE
#define IS_EMPTY IS_EMPTY_GEOFENCE

namespace
{
// H3 4.1 exposes the experimental polygon API but not its containment enum.
constexpr uint32_t H3_CONTAINMENT_OVERLAPPING = 2U;

void normalizeCellList(HEXIDX_ARRAY &cells)
{
	cells.erase(std::remove(cells.begin(), cells.end(), H3_NULL), cells.end());
	std::sort(cells.begin(), cells.end());
	cells.erase(std::unique(cells.begin(), cells.end()), cells.end());
}
}

void LocationHelper::bboxFromGeoLoop(const GeoLoop* loop, BBox* bbox)
{
	// Early exit if there are no vertices
	if (IS_EMPTY(loop)) {
		bbox->north = 0;
		bbox->south = 0;
		bbox->east = 0;
		bbox->west = 0;
		return;
	}

	bbox->south = DBL_MAX;
	bbox->west = DBL_MAX;
	bbox->north = -DBL_MAX;
	bbox->east = -DBL_MAX;
	double minPosLng = DBL_MAX;
	double maxNegLng = -DBL_MAX;
	bool isTransmeridian = false;

	double lat;
	double lng;
	LatLng coord;
	LatLng next;

	INIT_ITERATION;

	while (true) {
		ITERATE(loop, coord, next);

		lat = coord.lat;
		lng = coord.lng;
		if (lat < bbox->south) bbox->south = lat;
		if (lng < bbox->west) bbox->west = lng;
		if (lat > bbox->north) bbox->north = lat;
		if (lng > bbox->east) bbox->east = lng;
		// Save the min positive and max negative longitude for
		// use in the transmeridian case
		if (lng > 0 && lng < minPosLng) minPosLng = lng;
		if (lng < 0 && lng > maxNegLng) maxNegLng = lng;
		// check for arcs > 180 degrees longitude, flagging as transmeridian
		if (fabs(lng - next.lng) > M_PI) {
			isTransmeridian = true;
		}
	}
	// Swap east and west if transmeridian
	if (isTransmeridian) {
		bbox->east = maxNegLng;
		bbox->west = minPosLng;
	}
}




bool LocationHelper::bboxIsTransmeridian(const BBox* bbox)
{
	return bbox->east < bbox->west;
}

double LocationHelper::constrainLng(double lng)
{
	while (lng > M_PI) {
		lng = lng - (2 * M_PI);
	}
	while (lng < -M_PI) {
		lng = lng + (2 * M_PI);
	}
	return lng;
}

/**
 * Get the center of a bounding box
 * @param bbox   Input bounding box
 * @param center Output center coordinate
 */
void LocationHelper::bboxCenter(const BBox* bbox, LatLng* center)
{
	center->lat = (bbox->north + bbox->south) / 2.0;
	// If the bbox crosses the antimeridian, shift east 360 degrees
	double east = bboxIsTransmeridian(bbox) ? bbox->east + M_2PI : bbox->east;
	center->lng = constrainLng((east + bbox->west) / 2.0);
}

/**
 * Whether the bounding box contains a given point
 * @param  bbox  Bounding box
 * @param  point Point to test
 * @return       Whether the point is contained
 */
bool LocationHelper::bboxContains(const BBox* bbox, const LatLng* point)
{
	return point->lat >= bbox->south && point->lat <= bbox->north &&
		(bboxIsTransmeridian(bbox) ?
			// transmeridian case
			(point->lng >= bbox->west || point->lng <= bbox->east)
			:
			// standard case
			(point->lng >= bbox->west && point->lng <= bbox->east));
}
const double EARTH_RADIUS = 6371000; // 地球半径，单位为米
double LocationHelper::calculatePolygonArea(const std::vector<LatLng>& _polygon_latlng_rads)
{
	int n = _polygon_latlng_rads.size();
	double area = 0.0;

	for (int i = 0; i < n; i++)
	{
		int j = (i + 1) % n;
		area += (_polygon_latlng_rads[j].lng - _polygon_latlng_rads[i].lng) * (2 + sin((_polygon_latlng_rads[i].lat)) + sin((_polygon_latlng_rads[j].lat)));
	}

	area = abs(area) * EARTH_RADIUS * EARTH_RADIUS / 2.0;
	return area;
}

int LocationHelper::getPolygonRes(const std::vector<LatLng>& _polygon_latlng_rads)
{
	//EASY_FUNCTION(profiler::colors::Pink)

	std::vector<std::tuple<double, double>> _res_area;
	_res_area.push_back(std::make_tuple(4357449416078.392, 0));
	_res_area.push_back(std::make_tuple(609788441794.134, 0));
	_res_area.push_back(std::make_tuple(86801780398.997, 0));
	_res_area.push_back(std::make_tuple(12393434655.088, 0));
	_res_area.push_back(std::make_tuple(1770347654.491, 0));
	_res_area.push_back(std::make_tuple(252903858.182, 0));
	_res_area.push_back(std::make_tuple(36129062.164, 0));
	_res_area.push_back(std::make_tuple(5161293.360, 0));
	_res_area.push_back(std::make_tuple(737327.598, 0));
	_res_area.push_back(std::make_tuple(105332.513, 0));
	_res_area.push_back(std::make_tuple(15047.502, 0));
	_res_area.push_back(std::make_tuple(2149.643, 0));
	_res_area.push_back(std::make_tuple(307.092, 0));
	_res_area.push_back(std::make_tuple(43.870, 0));
	_res_area.push_back(std::make_tuple(6.267, 0));
	_res_area.push_back(std::make_tuple(0.895, 0));


	double area = calculatePolygonArea(_polygon_latlng_rads);


	int res = 15;

	if (SettingsConfig::getInstance().gaeactor_cfg().using_assign_res)
	{
		res = SettingsConfig::getInstance().gaeactor_cfg().using_res;
		return res;
	}
	else
	{
		for (size_t itor = 0; itor < _res_area.size(); itor++)
		{
			std::tuple<double, double>& val = _res_area.at(itor);
			std::get<1>(val) = area / (double)std::get<0>(val);
			if (std::get<1>(val) > SettingsConfig::getInstance().gaeactor_cfg().max_cells)
			{
				res = itor;
				break;
			}
		}
		return res - 1;
	}
}

bool LocationHelper::pointInsideGeoLoop(const GeoLoop* loop, const BBox* bbox,
	const LatLng* coord)
{
	// fail fast if we're outside the bounding box
	if (!bboxContains(bbox, coord)) {
		return false;
	}
	bool isTransmeridian = bboxIsTransmeridian(bbox);
	bool contains = false;

	double lat = coord->lat;
	double lng = NORMALIZE_LNG(coord->lng, isTransmeridian);

	LatLng a;
	LatLng b;

	INIT_ITERATION;

	while (true) {
		ITERATE(loop, a, b);

		// Ray casting algo requires the second point to always be higher
		// than the first, so swap if needed
		if (a.lat > b.lat) {
			LatLng tmp = a;
			a = b;
			b = tmp;
		}

		// If the latitude matches exactly, we'll hit an edge case where
		// the ray passes through the vertex twice on successive segment
		// checks. To avoid this, adjust the latiude northward if needed.
		//
		// NOTE: This currently means that a point at the north pole cannot
		// be contained in any polygon. This is acceptable in current usage,
		// because the point we test in this function at present is always
		// a cell center or vertex, and no cell has a center or vertex on the
		// north pole. If we need to expand this algo to more generic uses we
		// might need to handle this edge case.
		if (lat == a.lat || lat == b.lat) {
			lat += DBL_EPSILON;
		}

		// If we're totally above or below the latitude ranges, the test
		// ray cannot intersect the line segment, so let's move on
		if (lat < a.lat || lat > b.lat) {
			continue;
		}

		double aLng = NORMALIZE_LNG(a.lng, isTransmeridian);
		double bLng = NORMALIZE_LNG(b.lng, isTransmeridian);

		// Rays are cast in the longitudinal direction, in case a point
		// exactly matches, to decide tiebreakers, bias westerly
		if (aLng == lng || bLng == lng) {
			lng -= DBL_EPSILON;
		}

		// For the latitude of the point, compute the longitude of the
		// point that lies on the line segment defined by a and b
		// This is done by computing the percent above a the lat is,
		// and traversing the same percent in the longitudinal direction
		// of a to b
		double ratio = (lat - a.lat) / (b.lat - a.lat);
		double testLng =
			NORMALIZE_LNG(aLng + (bLng - aLng) * ratio, isTransmeridian);

		// Intersection of the ray
		if (testLng > lng) {
			contains = !contains;
		}
	}

	return contains;
}

#undef TYPE
#undef INIT_ITERATION
#undef ITERATE
#undef IS_EMPTY


bool LocationHelper::isCellContainCoordPt(H3INDEX parentIndex, const LatLng& coordpoint)
{
	///////////////////////////////////////////////////////////////////////////////////
	CellBoundary parentboundary;
	if (cellToBoundary(parentIndex, &parentboundary) != E_SUCCESS)
	{
		return false;
	}

	GeoLoop geoloop;
	geoloop.numVerts = parentboundary.numVerts;
	geoloop.verts = parentboundary.verts;
	BBox bbox;
	bboxFromGeoLoop(&geoloop, &bbox);

	///////////////////////////////////////////////////////////////////////////////////
	return pointInsideGeoLoop(&geoloop, &bbox, &coordpoint);
}

//PrecisionModel LocationHelper::pm = PrecisionModel(PrecisionModel::FLOATING);;
//GeometryFactory::Ptr LocationHelper::gf= GeometryFactory::create(&pm, -1);;

H3INDEX* LocationHelper::m_childrens = (H3INDEX*)calloc(MAX_CHILD_NUM, sizeof(H3INDEX));;
int LocationHelper::m_out = 0;

std::vector<double> LocationHelper::m_res_edge_avg_length = {	1281256.011,
																483056.8391,
																182512.9565,
																68979.22179,
																26071.75968,
																9854.090990,
																3724.532667,
																1406.475763,
																531.414010,
																200.786148,
																75.863783,
																28.663897,
																10.830188,
																4.092010,
																1.546100,
																0.584169};

LocationHelper::LocationHelper()
{
}

LocationHelper::~LocationHelper()
{

}

void LocationHelper::createSource()
{
	//    pm = PrecisionModel(PrecisionModel::FLOATING);
	//    gf = GeometryFactory::create(&pm, -1);
	m_childrens = (H3INDEX*)calloc(MAX_CHILD_NUM, sizeof(H3INDEX));
}

void LocationHelper::releaseSource()
{
	if (m_childrens)
	{
		free(m_childrens);
	}
}

bool LocationHelper::isCellContainCell(H3INDEX parentIndex, H3INDEX childindex)
{
	///////////////////////////////////////////////////////////////////////////////////
	LatLng coordpoint;
	if (cellToLatLng(childindex, &coordpoint) != E_SUCCESS)
	{
		return false;
	}
	return isCellContainCoordPt(parentIndex, coordpoint);
}

bool LocationHelper::isCellContainLatLng(H3INDEX parentIndex, double lat, double lng)
{
	LatLng coordpoint;
	coordpoint.lat = H3_EXPORT(degsToRads)(lat);
	coordpoint.lng = H3_EXPORT(degsToRads)(lng);

	return isCellContainCoordPt(parentIndex, coordpoint);
}



//用短除法的思想得到二进制，之后将数据从后往前读取 
void LocationHelper::OutputBin(char const* const _Format, uint64_t input, int len /*= 64*/, bool bcomplete /*= true*/, bool bLine /*= true*/)
{
	printf(_Format, input);
	uint8_t temp[65] = { 0 };
	int i = 0;
	printf("：");
	while (input)
	{
		temp[i] = input % 2;	//取余数存放到数组中，此为得到的二进制数
		input = (uint64_t)input / 2;  //短除，while中判断是否除尽
		i++;  //存储了一个二进制数，自加存储下一个
	}
	if (bcomplete)
	{
		i = len;
	}
	for (i--; i >= 0; i--)  //由于最后一次input为0无效，i还是自加了，因此最后一次自加的值是无用的，所以先自减，然后将余数从后往前读取
	{
		printf("%d", temp[i]);
	}
	if (bLine)
	{
		printf("\r\n");
	}
}
//用短除法的思想得到二进制，之后将数据从后往前读取 
void LocationHelper::ShortDivOutputBin(uint64_t input)
{
	uint64_t inputtmp = (input << (H3_NUM_BITS - H3_BC_OFFSET)) >> (H3_NUM_BITS - H3_BC_OFFSET);
	uint64_t res = H3_GET_RESOLUTION(input);
	uint64_t basecell = H3_GET_BASE_CELL(input);


	printf("%0INDEX_MAPPING_RESOLUTION_MAX" PRIx64 "-> resolution:%" PRIx64 "-> basecell:%" PRIx64, input, res, basecell);
	printf(" h3index:");
	OutputBin("%0INDEX_MAPPING_RESOLUTION_MAX" PRIx64 "->", input, 64, true, false);
	printf(" res:");
	OutputBin("%" PRIx64 "->", res, 4, true, false);
	printf(" bc:");
	OutputBin("%02" PRIx64 "->", basecell, (H3_RES_OFFSET - H3_BC_OFFSET), true, false);
	printf(" index:");
	OutputBin("%0INDEX_MAPPING_RESOLUTION_MAX" PRIx64 "->", inputtmp, H3_BC_OFFSET, true, true);
}


void LocationHelper::doCoords(H3INDEX& ret, double lat, double lng, int res)
{
	LatLng location;
	location.lat = degsToRads(lat);
	location.lng = degsToRads(lng);
	int resolution = res;
	if (latLngToCell(&location, resolution, &ret) != E_SUCCESS) {
		//		printf("Failed\n");
	}
	//printf("The resolution: %d index is: %" PRIx64 "\n", resolution, indexed);
	//ShortDivOutputBin(indexed);	
}

void LocationHelper::doCell(LatLng& ret, H3INDEX h) {
	// Get the center coordinates.
	if (cellToLatLng(h, &ret) != E_SUCCESS) {
		printf("1 Failed\n");
	}
}

double LocationHelper::greatDistanceKm(H3INDEX a, H3INDEX b)
{
	LatLng la;
	doCell(la, a);
	LatLng lb;
	doCell(lb, b);
	double dis = greatCircleDistanceKm(&la, &lb);
	return dis;
}

double LocationHelper::greatDistanceM(H3INDEX a, H3INDEX b)
{
	LatLng la;
	doCell(la, a);
	LatLng lb;
	doCell(lb, b);
	double dis = greatCircleDistanceM(&la, &lb);
	return dis;
}

void LocationHelper::doCellBoundary(CellBoundary& ret, H3INDEX hindexed) {
	// Get the vertices of the H3 index.
	if (cellToBoundary(hindexed, &ret) != E_SUCCESS) {
		printf("2 Failed\n");
	}
}

void LocationHelper::getIndexInfo(H3INDEX& ret, double lat, double lng, int res)
{
	doCoords(ret, lat, lng, res);
}


bool LocationHelper::isContain(H3INDEX parentIndex, H3INDEX childIndex)
{
	return isCellContainCell(parentIndex, childIndex);
}

bool LocationHelper::isIntersect(H3INDEX IndexA, H3INDEX IndexB)
{
	bool isintersect = false;
	uint64_t IndexAresolution = H3_GET_RESOLUTION(IndexA);
	uint64_t IndexBresolution = H3_GET_RESOLUTION(IndexB);

	uint64_t resolution = IndexAresolution > IndexBresolution ? IndexAresolution + 1 : IndexBresolution + 1;

	resolution = resolution > INDEX_MAPPING_RESOLUTION_MAX ? INDEX_MAPPING_RESOLUTION_MAX : resolution;

	////////////////////////////////////////////////////////////////////////////////////
	//需获取同一级的index
	LatLng Alocation;
	if (cellToLatLng(IndexA, &Alocation) != E_SUCCESS)
	{
		return isintersect;
	}

	LatLng Blocation;
	if (cellToLatLng(IndexB, &Blocation) != E_SUCCESS)
	{
		return isintersect;
	}

	H3INDEX IndexATarget;
	H3INDEX IndexBTarget;
	if (latLngToCell(&Alocation, resolution, &IndexATarget) != E_SUCCESS)
	{
		return isintersect;
	}

	if (latLngToCell(&Blocation, resolution, &IndexBTarget) != E_SUCCESS)
	{
		return isintersect;
	}
	////////////////////////////////////////////////////////////////////////////////////
	//使用同一级的index 去获取路径，然后获取INDEX_MAPPING_RESOLUTION_MAX级的连线index

	int64_t outsize;
	if (gridPathCellsSize(IndexATarget, IndexBTarget, &outsize) == E_SUCCESS)
	{
		H3INDEX* out = new H3INDEX[outsize];
		if (gridPathCells(IndexATarget, IndexBTarget, out) == E_SUCCESS)
		{
			for (int64_t ichild = 0; ichild < outsize; ichild++)
			{
				H3INDEX& children = out[ichild];

				if (children != H3_NULL && /*children != 0xcccccccccccccccc &&*/ isContain(IndexA, children) && isContain(IndexB, children))
				{
					CellBoundary cellboundary;
					doCellBoundary(cellboundary, children);
					isintersect = true;
					break;
				}
			}
		}
		delete[] out;
	}
	return isintersect;
}

bool LocationHelper::isContains(H3INDEX parentIndex, H3INDEX childIndex)
{
	bool bContain = true;
#if 1	
	uint64_t parentIndexTmp = (parentIndex << (H3_NUM_BITS - H3_BC_OFFSET)) >> (H3_NUM_BITS - H3_BC_OFFSET);
	uint64_t childIndexTmp = (childIndex << (H3_NUM_BITS - H3_BC_OFFSET)) >> (H3_NUM_BITS - H3_BC_OFFSET);

	bool bCkeckSame = false;
	for (int index = 0; index < H3_BC_OFFSET; index++)
	{
		uint64_t childIndexTmp2 = childIndexTmp >> index;
		uint64_t parentIndexTmp2 = parentIndexTmp >> index;
		uint64_t childIndexTmp1 = (childIndexTmp2 & 0x01);
		uint64_t parentIndexTmp1 = (parentIndexTmp2 & 0x01);
		if (!parentIndexTmp1)
		{
			bCkeckSame = true;
		}
		if (childIndexTmp1)
		{
			if (parentIndexTmp1)
			{
				bContain &= true;
			}
			else
			{
				bContain &= false;
			}
		}
		if (bCkeckSame)
		{
			if (childIndexTmp1 != parentIndexTmp1)
			{
				bContain &= false;
			}
		}
	}
	if (bContain)
	{
		OutputBin("p %0INDEX_MAPPING_RESOLUTION_MAX" PRIx64 "->", parentIndexTmp, H3_BC_OFFSET, true, false);
		printf(" \n");
		OutputBin("c %0INDEX_MAPPING_RESOLUTION_MAX" PRIx64 "->", childIndexTmp, H3_BC_OFFSET, true, false);
		if (isContain(parentIndex, childIndex))
		{
			printf(" contain\n");
		}
		else
		{
			printf(" uncontain\n");
		}
		printf(" \n");
	}
	else
	{
		OutputBin("p %0INDEX_MAPPING_RESOLUTION_MAX" PRIx64 "->", parentIndexTmp, H3_BC_OFFSET, true, false);
		printf(" \n");
		OutputBin("c %0INDEX_MAPPING_RESOLUTION_MAX" PRIx64 "->", childIndexTmp, H3_BC_OFFSET, true, false);

		if (isContain(parentIndex, childIndex))
		{
			printf(" contain\n");
		}
		else
		{
			printf(" uncontain\n");
		}

		printf(" \n");
	}
#else


#endif
	return bContain;
}

int LocationHelper::getPolygonCells(HEXIDX_ARRAY& h3indexlist, const GeoPolygon* geoPolygon, int64_t max_child_num)
{
	//    EASY_FUNCTION(profiler::colors::Pink)
	int startres = INDEX_MAPPING_RESOLUTION_MAX;

	uint32_t flags = 0;
	int maxchildsize = max_child_num;

	//    CONTAINMENT_CENTER = 0,       ///< Cell center is contained in the shape
	//        CONTAINMENT_FULL = 1,         ///< Cell is fully contained in the shape
	//        CONTAINMENT_OVERLAPPING = 2,  ///< Cell overlaps the shape at any point
	//        CONTAINMENT_OVERLAPPING_BBOX = 3,  ///< Cell bounding box overlaps shape
	//        CONTAINMENT_INVALID = 4  ///< This mode is invalid and should not be used

	int64_t out = 0x0fffffffffffffff;
	for (;;)
	{
		maxPolygonToCellsSize(geoPolygon, startres, flags, &out);
		//std::cout<<"size count: "<<" "<<out<<std::endl;
		if (out > maxchildsize && startres > 0)
		{
			startres--;
		}
		else
		{
			break;
		}
	}

	int64_t outres = out;
	h3indexlist.clear();
	h3indexlist.reserve(outres);
	int res = startres;
	H3INDEX* _childrens = (H3INDEX*)calloc(outres, sizeof(H3INDEX));

	H3Error error = polygonToCells(geoPolygon, res, flags, _childrens);
	if (error == E_SUCCESS)
	{
		for (int64_t ichild = 0; ichild < outres; ichild++)
		{
			H3INDEX& children = _childrens[ichild];
			if (children != H3_NULL && children != 0xcccccccccccccccc && children != H3_INIT)
			{
				h3indexlist.push_back(children);
			}
		}
	}
	free(_childrens);
	//std::cout<<"------------------valid size count: "<<out<<" "<<h3indexlist.size()<<" res "<<res<<std::endl;
	return res;
}

int LocationHelper::getPolygonCellsEx(HEXIDX_ARRAY& h3indexlist, const GeoPolygon* geoPolygon, int64_t max_child_num)
{
	h3indexlist.clear();
	int res = INDEX_MAPPING_RESOLUTION_MAX;
	uint32_t flags = 0;

	int64_t validCount = 0x0fffffffffffffff;
	while (validCount > max_child_num && res > 0)
	{
		int64_t out = 0x0fffffffffffffff;
		if (maxPolygonToCellsSize(geoPolygon, res, flags, &out) == E_SUCCESS && out > 0)
		{
			h3indexlist.clear();
			validCount = 0;
			H3INDEX* _childrens = (H3INDEX*)calloc(out, sizeof(H3INDEX));
			H3Error error = polygonToCells(geoPolygon, res, flags, _childrens);
			if (error == E_SUCCESS)
			{
				h3indexlist.reserve(out);
				for (int64_t ichild = 0; ichild < out; ichild++)
				{
					H3INDEX& children = _childrens[ichild];
					if (children != H3_NULL && children != 0xcccccccccccccccc && children != H3_INIT)
					{
						validCount++;
						h3indexlist.push_back(children);
					}
				}
			}
			free(_childrens);
		}
		if (validCount > max_child_num)
		{
			res--;
		}
	}
	return res;
}

void LocationHelper::getPolygonResolutionCells(HEXIDX_ARRAY& h3indexlist, const GeoPolygon* geoPolygon, int res)
{
	EASY_FUNCTION(profiler::colors::Pink)
	h3indexlist.clear();
	uint32_t flags = 0;
	int64_t out = 0x0fffffffffffffff;
	if (maxPolygonToCellsSize(geoPolygon, res, flags, &out) == E_SUCCESS && out > 0)
	{
		H3INDEX* _childrens = (H3INDEX*)calloc(out, sizeof(H3INDEX));
		H3Error error = polygonToCells(geoPolygon, res, flags, _childrens);
		if (error == E_SUCCESS)
		{
			h3indexlist.reserve(static_cast<size_t>(out));
			for (int64_t ichild = 0; ichild < out; ichild++)
			{
				const H3INDEX children = _childrens[ichild];
				if (children != H3_NULL)
				{
					h3indexlist.push_back(children);
				}
			}
			normalizeCellList(h3indexlist);
		}
		free(_childrens);
	}
}

void LocationHelper::getPolygonOverlappingResolutionCells(HEXIDX_ARRAY& h3indexlist, const GeoPolygon* geoPolygon, int res)
{
	EASY_FUNCTION(profiler::colors::Pink)
	h3indexlist.clear();

	int64_t out = 0;
	if(maxPolygonToCellsSizeExperimental(geoPolygon, res, H3_CONTAINMENT_OVERLAPPING, &out) == E_SUCCESS && out > 0)
	{
		H3INDEX* cells = static_cast<H3INDEX*>(calloc(static_cast<size_t>(out), sizeof(H3INDEX)));
		if(cells != nullptr)
		{
			if(polygonToCellsExperimental(geoPolygon, res, H3_CONTAINMENT_OVERLAPPING, cells) == E_SUCCESS)
			{
				h3indexlist.assign(cells, cells + out);
				normalizeCellList(h3indexlist);
			}
			free(cells);
		}
	}

	if(h3indexlist.empty())
	{
		getPolygonResolutionCells(h3indexlist, geoPolygon, res);
	}
}

bool LocationHelper::isNeighborCells(const H3INDEX& srcindex, const H3INDEX& dstindex)
{
	int out;
	H3Error error = areNeighborCells(srcindex, dstindex, &out);
	if (error == E_SUCCESS)
	{
		return out == 1 ? true : false;
	}
	return false;
}



Mercator latLng2WebMercator(const LatLng& node)
{
	Mercator mercator;
	double earthRad = 6378137.0;
	double x = node.lng * M_PI / 180 * earthRad;
	double a = node.lat * M_PI / 180;
	double y = earthRad / 2 * log((1.0 + sin(a)) / (1.0 - sin(a)));
	mercator.x = x;
	mercator.y = y;
	return mercator; //[12727039.383734727, 3579066.6894065146]
}


Mercator latLng2WebMercator2(const LatLng& node)
{
	Mercator mercator;
	mercator.x = node.lng * 20037508.34 / 180;
	mercator.y = log(tan((90 + node.lat) * M_PI / 360)) / (M_PI / 180);
	mercator.y = mercator.y * 20037508.34 / 180;

	return mercator; //[12727039.383734727, 3579066.6894065146]
}


LatLng webMercator2LatLng(Mercator mercator)
{
	LatLng node;
	node.lng = mercator.x / 20037508.34 * 180;
	node.lat = mercator.y / 20037508.34 * 180;
	node.lat = 180 / M_PI * (2 * atan(exp(node.lat * M_PI / 180)) - M_PI / 2);
	return node; //[114.3289400INDEX_MAPPING_RESOLUTION_MAX91471, 30.58574800385281]
}


bool LocationHelper::isintersection(H3INDEX a, H3INDEX b)
{
	bool bin = false;
	CellBoundary boundaryA;
	if (cellToBoundary(a, &boundaryA) != E_SUCCESS) {
		printf("3 Failed\n");
		return false;
	}

	CellBoundary boundaryB;
	if (cellToBoundary(b, &boundaryB) != E_SUCCESS) {
		printf("4 Failed\n");
		return false;
	}


	//	CoordinateSequence coordAs;
	//	for (int i = 0; i < boundaryA.numVerts; i++)
	//	{
	//		Coordinate c;
	//		LatLng node{ radsToDegs(boundaryA.verts[i].lat), radsToDegs(boundaryA.verts[i].lng) };
	//		Mercator mMercator = latLng2WebMercator2(node);
	//		c.x = mMercator.x;
	//		c.y = mMercator.y;
	//		coordAs.add(c);
	//	}

	//	{
	//		Coordinate c;
	//		LatLng node{ radsToDegs(boundaryA.verts[0].lat), radsToDegs(boundaryA.verts[0].lng) };
	//		Mercator mMercator = latLng2WebMercator2(node);
	//		c.x = mMercator.x;
	//		c.y = mMercator.y;
	//		coordAs.add(c);
	//	}

	//	std::unique_ptr<geos::geom::Polygon> polyA = gf->createPolygon(std::move(coordAs));

	//	CoordinateSequence coordBs;
	//	for (int i = 0; i < boundaryB.numVerts; i++)
	//	{
	//		Coordinate c;
	//		LatLng node{ radsToDegs(boundaryB.verts[i].lat), radsToDegs(boundaryB.verts[i].lng) };
	//		Mercator mMercator = latLng2WebMercator2(node);
	//		c.x = mMercator.x;
	//		c.y = mMercator.y;
	//		coordBs.add(c);
	//	}

	//	{
	//		Coordinate c;
	//		LatLng node{ radsToDegs(boundaryB.verts[0].lat), radsToDegs(boundaryB.verts[0].lng) };
	//		Mercator mMercator = latLng2WebMercator2(node);
	//		c.x = mMercator.x;
	//		c.y = mMercator.y;
	//		coordBs.add(c);
	//	}

	//	std::unique_ptr<geos::geom::Polygon> polyB = gf->createPolygon(std::move(coordBs));

	//	double vv = polyA->getArea();
	//	double vv2 = polyA->getLength();
	//	printf("area:%llf , length:%llf\n", vv, vv2);

	//	double vvb = polyB->getArea();
	//	double vv2b = polyB->getLength();
	//	printf("area:%llf , length:%llf\n", vvb, vv2b);
	//    bool bin = polyA->intersects(polyB.get());
	return bin;
}

void LocationHelper::getTargetResolutionIndexs(std::unordered_map<UINT64, H3INDEX>& ret, const H3INDEX& srch3index, QList<UINT64>& reslist)
{
	LatLng currentlatlng;
	doCell(currentlatlng, srch3index);

	for (const auto& resolution : reslist)
	{
		H3INDEX indexed;
		if (latLngToCell(&currentlatlng, resolution, &indexed) == E_SUCCESS)
		{
			if (indexed != H3_NULL /*&& indexed != 0xcccccccccccccccc && indexed != H3_INIT*/)
			{
				ret.insert(std::make_pair(resolution, indexed));
			}
		}
	}
}

void LocationHelper::getLineCells(HEXIDX_ARRAY& h3indexlist, H3INDEX IndexA, H3INDEX IndexB)
{
	h3indexlist.clear();
	uint64_t IndexAresolution = H3_GET_RESOLUTION(IndexA);
	uint64_t IndexBresolution = H3_GET_RESOLUTION(IndexB);

	uint64_t resolution = IndexAresolution > IndexBresolution ? IndexAresolution + 1 : IndexBresolution + 1;

	resolution = resolution > INDEX_MAPPING_RESOLUTION_MAX ? INDEX_MAPPING_RESOLUTION_MAX : resolution;

	////////////////////////////////////////////////////////////////////////////////////
	//需获取同一级的index
	LatLng Alocation;
	H3INDEX IndexATarget;
	if ((cellToLatLng(IndexA, &Alocation) != E_SUCCESS) || (latLngToCell(&Alocation, resolution, &IndexATarget) != E_SUCCESS))
	{
		return;
	}

	LatLng Blocation;
	H3INDEX IndexBTarget;
	if ((cellToLatLng(IndexB, &Blocation) != E_SUCCESS) || (latLngToCell(&Blocation, resolution, &IndexBTarget) != E_SUCCESS))
	{
		return;
	}
	int64_t out;
	if (gridPathCellsSize(IndexATarget, IndexBTarget, &out) == E_SUCCESS && out > 0)
	{
		H3INDEX* _childrens = (H3INDEX*)calloc(out, sizeof(H3INDEX));
		if (gridPathCells(IndexATarget, IndexBTarget, _childrens) == E_SUCCESS)
		{
			h3indexlist.clear();
			h3indexlist.reserve(out);
			for (int64_t ichild = 0; ichild < out; ichild++)
			{
				H3INDEX& children = _childrens[ichild];

				if (children != H3_NULL /*&& children != 0xcccccccccccccccc && children != H3_INIT*/)
				{
					h3indexlist.push_back(children);
				}
			}
		}
		free(_childrens);
	}
	return;
}

#define GET_LINES

void LocationHelper::getArcCells(HEXIDX_ARRAY& h3indexlist, H3INDEX a, H3INDEX b, int spanangle, int res, QVector<LAT_LNG>& geolatlnglist)
{
	LatLng Alatlng;
	doCell(Alatlng, a);
	LatLng Blatlng;
	doCell(Blatlng, b);
#ifdef GET_LINES
	geolatlnglist.push_back(LAT_LNG{ radsToDegs(Alatlng.lat), radsToDegs(Alatlng.lng) });
	geolatlnglist.push_back(LAT_LNG{ radsToDegs(Blatlng.lat), radsToDegs(Blatlng.lng) });
	//    HEXIDX_ARRAY indexlist = getLineCells(a,b);
	h3indexlist.push_back(a);
	h3indexlist.push_back(b);
#else
	auto arcpoint = projectionmercator::ProjectionEPSG3857::getMercatorArcPoint(LAT_LNG{ radsToDegs(Alatlng.lat), radsToDegs(Alatlng.lng) }, \
		LAT_LNG{ radsToDegs(Blatlng.lat),radsToDegs(Blatlng.lng) }, spanangle);

#if 1
	std::vector<LatLng> data;
	data.resize(arcpoint.size());
	for (int i = 0; i < arcpoint.size(); i++)
	{
		data[i].lat = degsToRads(arcpoint.at(i).latitude());
		data[i].lng = degsToRads(arcpoint.at(i).longitude());
	}

	LocationHelper::getPolygonResulutionIndex(h3indexlist, data, res);
	geolatlnglist = std::move(arcpoint);
#else
	LAT_LNG pt1 = arcpoint.at(0);
	LAT_LNG pt2 = arcpoint.at(1);
	LAT_LNG pt3 = arcpoint.at(arcpoint.size() - 2);
	auto getPt = [](const LAT_LNG& A, const LAT_LNG& B)
	{
		LAT_LNG ret;
		double Latdiff = fabs(A.latitude() - B.latitude());
		double Lngdiff = fabs(A.longitude() - B.longitude());

		if (B.latitude() > A.latitude())
		{
			ret.setLat(A.latitude() + Latdiff / 6);
		}
		if (B.latitude() < A.latitude())
		{
			ret.setLat(A.latitude() - Latdiff / 6);
		}

		if (B.longitude() > A.longitude())
		{
			ret.setLon(A.longitude() + Lngdiff / 6);
		}
		if (B.longitude() < A.longitude())
		{
			ret.setLon(A.longitude() - Lngdiff / 6);
		}
		return ret;
	};
	LAT_LNG pttmp1 = getPt(pt1, pt2);
	LAT_LNG pttmp2 = getPt(pt1, pt3);

	std::vector<LatLng> dataA;
	dataA.push_back(LatLng{ degsToRads(pt1.latitude()), degsToRads(pt1.longitude()) });
	dataA.push_back(LatLng{ degsToRads(pttmp1.latitude()), degsToRads(pttmp1.longitude()) });
	dataA.push_back(LatLng{ degsToRads(pttmp2.latitude()), degsToRads(pttmp2.longitude()) });
	dataA.push_back(LatLng{ degsToRads(pt1.latitude()), degsToRads(pt1.longitude()) });
	HEXIDX_ARRAY indexlistA;
	LocationHelper::getPolygonResulutionIndex(indexlistA, dataA, res);


	std::vector<LatLng> dataB;
	dataB.reserve(arcpoint.size() + 3);
	dataB.push_back(LatLng{ degsToRads(pttmp1.latitude()), degsToRads(pttmp1.longitude()) });
	for (int index = 0; index < arcpoint.size(); index++)
	{
		if (index == 0 || index == arcpoint.size() - 1)
		{
			continue;
		}
		dataB.push_back(LatLng{ degsToRads(arcpoint.at(index).latitude()), degsToRads(arcpoint.at(index).longitude()) });
	}
	dataB.push_back(LatLng{ degsToRads(pttmp2.latitude()), degsToRads(pttmp2.longitude()) });
	dataB.push_back(LatLng{ degsToRads(pttmp1.latitude()), degsToRads(pttmp1.longitude()) });

	//HEXIDX_ARRAY indexlistB;
	//LocationHelper::getPolygonResulutionIndex(indexlistB,dataB,res-1);
	HEXIDX_ARRAY indexlistB;
	LocationHelper::getPolygonIndex(indexlistB, dataB);

	HEXIDX_ARRAY indexlist = std::move(indexlistA);
	for (const auto& it : indexlistB)
	{
		indexlist.push_back(it);
	}
	geolatlnglist = std::move(arcpoint);
#endif
#endif
}

void LocationHelper::getArcCells(HEXIDX_ARRAY& h3indexlist,
	LatLng a,
	LatLng b,
	int spanangle,
	QVector<LAT_LNG>& geolatlnglist,
	double distance,
	bool bAssignedDis,
	int res,
	bool bLine)
{
	if (bLine)
	{
		geolatlnglist.push_back(LAT_LNG{ a.lat,a.lng });
		geolatlnglist.push_back(LAT_LNG{ b.lat,b.lng });
		//    HEXIDX_ARRAY indexlist = getLineCells(a,b);

		H3INDEX ret1;
		H3INDEX ret2;
		doCoords(ret1, a.lat, a.lng, INDEX_MAPPING_RESOLUTION_POINT_POS);
		doCoords(ret2, a.lat, a.lng, INDEX_MAPPING_RESOLUTION_POINT_POS);
		h3indexlist.emplace_back(std::move(ret1));
		h3indexlist.emplace_back(std::move(ret2));
	}
	else
	{

		QVector<LAT_LNG> arcpoint;
		projectionmercator::ProjectionEPSG3857::getMercatorArcPoint(arcpoint, LAT_LNG{ a.lat, a.lng }, \
			LAT_LNG{ b.lat,b.lng }, spanangle, distance, bAssignedDis);

#if 1
		std::vector<LatLng> data;
		data.resize(arcpoint.size());
		for (int i = 0; i < arcpoint.size(); i++)
		{
			data[i].lat = degsToRads(arcpoint.at(i).lat);
			data[i].lng = degsToRads(arcpoint.at(i).lng);
		}
		//    HEXIDX_ARRAY indexlist = LocationHelper::getPolygonResulutionIndex(data,res);
		if (res > -1 && res <= INDEX_MAPPING_RESOLUTION_MAX)
		{
			LocationHelper::getPolygonResulutionIndex(h3indexlist, data, res);
		}
		else
		{
			LocationHelper::getPolygonIndexEx(h3indexlist, data);
		}
		geolatlnglist = std::move(arcpoint);
#else
		LAT_LNG pt1 = arcpoint.at(0);
		LAT_LNG pt2 = arcpoint.at(1);
		LAT_LNG pt3 = arcpoint.at(arcpoint.size() - 2);
		auto getPt = [](const LAT_LNG& A, const LAT_LNG& B)
		{
			LAT_LNG ret;
			double Latdiff = fabs(A.lat - B.lat);
			double Lngdiff = fabs(A.lng - B.lng);

			if (B.latitude() > A.latitude())
			{
				ret.setLat(A.latitude() + Latdiff / 6);
			}
			if (B.latitude() < A.latitude())
			{
				ret.setLat(A.latitude() - Latdiff / 6);
			}

			if (B.longitude() > A.longitude())
			{
				ret.setLon(A.longitude() + Lngdiff / 6);
			}
			if (B.longitude() < A.longitude())
			{
				ret.setLon(A.longitude() - Lngdiff / 6);
			}
			return ret;
		};
		LAT_LNG pttmp1 = getPt(pt1, pt2);
		LAT_LNG pttmp2 = getPt(pt1, pt3);

		std::vector<LatLng> dataA;
		dataA.push_back(LatLng{ degsToRads(pt1.latitude()), degsToRads(pt1.longitude()) });
		dataA.push_back(LatLng{ degsToRads(pttmp1.latitude()), degsToRads(pttmp1.longitude()) });
		dataA.push_back(LatLng{ degsToRads(pttmp2.latitude()), degsToRads(pttmp2.longitude()) });
		dataA.push_back(LatLng{ degsToRads(pt1.latitude()), degsToRads(pt1.longitude()) });
		HEXIDX_ARRAY indexlistA;
		LocationHelper::getPolygonResulutionIndex(indexlistA, dataA, res);


		std::vector<LatLng> dataB;
		dataB.push_back(LatLng{ degsToRads(pttmp1.latitude()), degsToRads(pttmp1.longitude()) });
		for (int index = 0; index < arcpoint.size(); index++)
		{
			if (index == 0 || index == arcpoint.size() - 1)
			{
				continue;
			}
			dataB.push_back(LatLng{ degsToRads(arcpoint.at(index).latitude()), degsToRads(arcpoint.at(index).longitude()) });
		}
		dataB.push_back(LatLng{ degsToRads(pttmp2.latitude()), degsToRads(pttmp2.longitude()) });
		dataB.push_back(LatLng{ degsToRads(pttmp1.latitude()), degsToRads(pttmp1.longitude()) });

		//  HEXIDX_ARRAY indexlistB;
		//  LocationHelper::getPolygonResulutionIndex(indexlistB, dataB,res-1);
		HEXIDX_ARRAY indexlistB;
		LocationHelper::getPolygonIndex(indexlistB, dataB);

		h3indexlist = std::move(indexlistA);
		h3indexlist.reserve(h3indexlist.size() + indexlistB.size());
		for (const auto& it : indexlistB)
		{
			h3indexlist.push_back(it);
		}
		geolatlnglist = std::move(arcpoint);
#endif
	}
}

void LocationHelper::getArcCellPts(QVector<LAT_LNG>& ret, H3INDEX a, H3INDEX b, int spanangle, int res)
{

	LatLng Alatlng;
	doCell(Alatlng, a);
	LatLng Blatlng;
	doCell(Blatlng, b);
	projectionmercator::ProjectionEPSG3857::getMercatorArcPoint(ret, LAT_LNG{ radsToDegs(Alatlng.lat), radsToDegs(Alatlng.lng) }, \
		LAT_LNG{ radsToDegs(Blatlng.lat),radsToDegs(Blatlng.lng) }, spanangle);


}

int LocationHelper::getresolution(H3INDEX a)
{
	return getResolution(a);
}

void LocationHelper::conversionHexidxResolution(H3INDEX& dst, const H3INDEX& src, int resolution)
{
	LatLng location;
	doCell(location, src);

	if (latLngToCell(&location, resolution, &dst) != E_SUCCESS)
	{
		//		printf("Failed\n");
	}
}

void LocationHelper::getHexidxsGeoPos(QVector<LAT_LNG>& ret, const HEXIDX_ARRAY& hexidxslist)
{
	ret.resize(hexidxslist.size());
	for (int i = 0; i < hexidxslist.size(); i++)
	{
		LatLng location;
		doCell(location, hexidxslist.at(i));
		ret[i] = LAT_LNG{ radsToDegs(location.lat), radsToDegs(location.lng) };
	}
}

void LocationHelper::getHexidxsConvexHull(QVector<LAT_LNG>& ret, const HEXIDX_ARRAY& hexidxslist)
{
	ConvexPointSet pointSet;
	QVector<ConvexPoint> pts;
	pts.reserve(hexidxslist.size());
	for (const auto& hexidxitem : hexidxslist)
	{
		LatLng location;
		doCell(location, hexidxitem);
		ConvexPoint point(radsToDegs(location.lat), radsToDegs(location.lng));
		if (!pts.contains(point))
		{
			pts.push_back(point);
			pointSet.addPoint(pts.back());
		}
	}
	ConvexHull hull = ConvexHullHelper::findConvexHull(&pointSet);

	ret.resize(hull.getSize());
	for (int ii = 0; ii < hull.getSize(); ii++)
	{
		ret[ii] = LAT_LNG{ hull.points[ii]->x,hull.points[ii]->y };
	}
}

void LocationHelper::getHexidxsBoundaryConvexHull(QVector<LAT_LNG>& ret, const HEXIDX_ARRAY& hexidxslist)
{
#if 0
	std::vector<std::tuple<H3INDEX, CellBoundary>> boundarys = LocationHelper::getIndexBoundary(hexidxslist);
	ConvexPointSet pointSet;
	QVector<ConvexPoint> pts;

	for (auto boundaryitem : boundarys)
	{
		CellBoundary boundary = std::get<1>(boundaryitem);
		QVector<LAT_LNG> geoPosList;
		for (int v = 0; v < boundary.numVerts; v++)
		{
			ConvexPoint point(radsToDegs(boundary.verts[v].lat), radsToDegs(boundary.verts[v].lng));
			if (!pts.contains(point))
			{
				pts.push_back(point);
				pointSet.addPoint(pts.back());
			}
		}
	}
	ConvexHull hull = ConvexHullHelper::findConvexHull(&pointSet);

	ret.resize(hull.getSize());
	for (int ii = 0; ii < hull.getSize(); ii++)
	{
		ret[ii] = LAT_LNG(hull.points[ii]->x, hull.points[ii]->y);
	}
#else
	std::vector<std::tuple<H3INDEX, CellBoundary>> boundarys;
	LocationHelper::getIndexBoundary(boundarys, hexidxslist);
	QVector<ConvexPoint> pts;
	int res = 13;
	if (!hexidxslist.empty())
	{
		res = LocationHelper::getresolution(hexidxslist.at(0)) + 1;
		res = res > INDEX_MAPPING_RESOLUTION_MAX ? INDEX_MAPPING_RESOLUTION_MAX : res;
	}
	HEXIDX_ARRAY h3list2;
	for (auto boundaryitem : boundarys)
	{
		CellBoundary boundary = std::get<1>(boundaryitem);
		QVector<LAT_LNG> geoPosList;
		for (int v = 0; v < boundary.numVerts; v++)
		{
			ConvexPoint point(radsToDegs(boundary.verts[v].lat), radsToDegs(boundary.verts[v].lng));
			if (!pts.contains(point))
			{
				H3INDEX retpt;
				LocationHelper::doCoords(retpt, point.x, point.y, res);
				h3list2.emplace_back(std::move(retpt));
				pts.push_back(point);
			}
		}
	}
	LocationHelper::getHexidxsConvexHull(ret, h3list2);
#endif
}

void LocationHelper::getConvexHull(QVector<LAT_LNG>& ret, const QVector<LAT_LNG>& src)
{
	ConvexPointSet pointSet;
	QVector<ConvexPoint> pts;
	for (int j = 0; j < src.size(); j++)
	{
		const LAT_LNG& pt = src.at(j);
		ConvexPoint point(pt.lat, pt.lng);
		if (!pts.contains(point))
		{
			pts.push_back(point);
			pointSet.addPoint(pts.back());
		}
	}
	ConvexHull hull = ConvexHullHelper::findConvexHull(&pointSet);

	ret.resize(hull.getSize());
	for (int ii = 0; ii < hull.getSize(); ii++)
	{
		ret[ii] = LAT_LNG{ hull.points[ii]->x, hull.points[ii]->y };
	}
}


double LocationHelper::degreeToRadian(double degree)
{
	return degree * M_PI / 180.0;
}

double LocationHelper::radianToDegree(double radian)
{
	return radian * 180.0 / M_PI;
}

void LocationHelper::build_geometry(LatLng* nodes, int count)
{
	//	// Create a factory
	//	PrecisionModel* pm = new PrecisionModel(PrecisionModel::FLOATING);
	//    GeometryFactory::Ptr gf = GeometryFactory::create(pm, -1);
	//	CoordinateSequence coords;
	//	for (int i = 0; i < count; i++) {
	//		Coordinate c;
	// 		Mercator mMercator = latLng2WebMercator2(nodes[i]);
	//		c.x = mMercator.x;
	//        c.y = mMercator.y;
	//		coords.add(c);
	//	}

	//	LatLng tmp;
	//	tmp.lng = 113.25INDEX_MAPPING_RESOLUTION_MAX1732418;
	//	tmp.lat = 23.136776742416;
	//	Mercator mMercator = latLng2WebMercator2(tmp);
	//	{
	//        std::unique_ptr<Polygon> poly1 = gf->createPolygon(std::move(coords));


	////	double vv = poly1->getArea();
	////	double vv2 = poly1->getLength();
	////	printf("area:%llf , length:%llf\n", vv, (poly1->getArea()) / (1.3333333333333) / (1000 * 1000), vv2);
	//	}
}

void LocationHelper::getPolygon(HEXIDX_ARRAY& h3indexlist, LatLng* data, int num)
{
	GeoLoop sfGeoLoop;
	sfGeoLoop.numVerts = num;
	sfGeoLoop.verts = data;
	GeoPolygon sfGeoPolygon{};

	sfGeoPolygon.geoloop = sfGeoLoop;
	sfGeoPolygon.numHoles = 0;
	getPolygonCells(h3indexlist, &sfGeoPolygon);
}

void LocationHelper::getPolygonBoundary(std::vector<CellBoundary>& cellboundary, const std::vector<LatLng>& data)
{
	GeoLoop sfGeoLoop;
	sfGeoLoop.numVerts = data.size();
	sfGeoLoop.verts = const_cast<LatLng*>(data.data());
	GeoPolygon sfGeoPolygon{};

	sfGeoPolygon.geoloop = sfGeoLoop;
	sfGeoPolygon.numHoles = 0;
	HEXIDX_ARRAY indexlist;
	getPolygonCells(indexlist, &sfGeoPolygon);

	cellboundary.reserve(indexlist.size());
	for (const auto& index : indexlist)
	{
		if (index != H3_NULL /*&& index != 0xcccccccccccccccc && index != H3_INIT*/)
		{
			CellBoundary ret;
			doCellBoundary(ret, index);
			cellboundary.emplace_back(std::move(ret));
		}
	}
}


int LocationHelper::getPolygonIndex(HEXIDX_ARRAY& h3indexlist, const std::vector<LatLng>& data, int64_t max_child_num)
{
	//    EASY_FUNCTION(profiler::colors::Pink)
	GeoLoop sfGeoLoop;
	sfGeoLoop.numVerts = data.size();
	sfGeoLoop.verts = const_cast<LatLng*>(data.data());
	GeoPolygon sfGeoPolygon{};

	sfGeoPolygon.geoloop = sfGeoLoop;
	sfGeoPolygon.numHoles = 0;
	return getPolygonCells(h3indexlist, &sfGeoPolygon, max_child_num);
}

void LocationHelper::getPathIndex(HEXIDX_ARRAY& h3indexlist, const std::vector<LatLng>& data, int res)
{
	h3indexlist.clear();
#if 1
	std::set<H3INDEX> h3lists;
	for (int i = 0; i < data.size() - 1; i++)
	{
		const LatLng& src = data.at(i);
		const LatLng& dst = data.at(i + 1);
		H3INDEX IndexATarget;
		doCoords(IndexATarget, src.lat, src.lng, res);
		H3INDEX IndexBTarget;
		doCoords(IndexBTarget, dst.lat, dst.lng, res);

		int64_t out = 0x0fffffffffffffff;
		if (gridPathCellsSize(IndexATarget, IndexBTarget, &out) == E_SUCCESS && out > 0)
		{
			H3INDEX* _childrens = (H3INDEX*)calloc(out, sizeof(H3INDEX));
			if (gridPathCells(IndexATarget, IndexBTarget, _childrens) == E_SUCCESS)
			{

				tbb::concurrent_hash_map<H3INDEX, bool> _buffer_hexs;
				tbb::parallel_for(tbb::blocked_range<size_t>(0, out),
					[&](const tbb::blocked_range<size_t>& rr) {
					for (size_t j = rr.begin(); j != rr.end(); ++j)
					{
						H3INDEX& children = _childrens[j];
						if (children != H3_NULL/* && children != 0xcccccccccccccccc && children != H3_INIT*/)
						{
							tbb::concurrent_hash_map<H3INDEX, bool>::accessor _buffer_hexs_accessor;
							if (!_buffer_hexs.find(_buffer_hexs_accessor, children))
							{
								_buffer_hexs.insert(_buffer_hexs_accessor, children);
							}
						}
					}
				});
				h3indexlist.reserve(_buffer_hexs.size());
				auto _buffer_hexs_itor = _buffer_hexs.begin();
				while (_buffer_hexs_itor != _buffer_hexs.end())
				{
					h3lists.insert(_buffer_hexs_itor->first);
					_buffer_hexs_itor++;
				}
			}
			free(_childrens);
		}
	}
	h3indexlist.reserve(h3lists.size());
	auto h3lists_itor = h3lists.begin();
	while (h3lists_itor != h3lists.end())
	{
		h3indexlist.push_back(*h3lists_itor);
		h3lists_itor++;
	}
#else
	tbb::concurrent_hash_map<H3INDEX, bool> _buffer_hexs;
	int line_size = data.size();
	tbb::parallel_for(tbb::blocked_range<size_t>(0, line_size - 1),
		[&](const tbb::blocked_range<size_t>& r) {
		for (size_t i = r.begin(); i != r.end(); ++i)
		{

			const LatLng& src = data.at(i);
			const LatLng& dst = data.at(i + 1);
			H3INDEX IndexATarget;
			doCoords(IndexATarget, src.lat, src.lng, res);
			H3INDEX IndexBTarget;
			doCoords(IndexBTarget, dst.lat, dst.lng, res);

			int64_t out = 0x0fffffffffffffff;
			if (gridPathCellsSize(IndexATarget, IndexBTarget, &out) == E_SUCCESS && out > 0)
			{
				H3INDEX* _childrens = (H3INDEX*)calloc(out, sizeof(H3INDEX));
				if (gridPathCells(IndexATarget, IndexBTarget, _childrens) == E_SUCCESS)
				{

					tbb::concurrent_hash_map<H3INDEX, bool> _buffer_hexs;
					tbb::parallel_for(tbb::blocked_range<size_t>(0, out),
						[&](const tbb::blocked_range<size_t>& rr) {
						for (size_t j = rr.begin(); j != rr.end(); ++j)
						{
							H3INDEX& children = _childrens[j];
							if (children != H3_NULL/* && children != 0xcccccccccccccccc && children != H3_INIT*/)
							{
								tbb::concurrent_hash_map<H3INDEX, bool>::accessor _buffer_hexs_accessor;
								if (!_buffer_hexs.find(_buffer_hexs_accessor, children))
								{
									_buffer_hexs.insert(_buffer_hexs_accessor, children);
								}
							}
						}
					});
				}
				free(_childrens);
			}
		}
	});

	h3indexlist.reserve(_buffer_hexs.size());
	auto _buffer_hexs_itor = _buffer_hexs.begin();
	while (_buffer_hexs_itor != _buffer_hexs.end())
	{
		h3indexlist.push_back(_buffer_hexs_itor->first);
		_buffer_hexs_itor++;
	}
#endif
}

int LocationHelper::getPolygonIndexEx(HEXIDX_ARRAY& h3indexlist, const std::vector<LatLng>& data, int64_t max_child_num)
{
	GeoLoop sfGeoLoop;
	sfGeoLoop.numVerts = data.size();
	sfGeoLoop.verts = const_cast<LatLng*>(data.data());
	GeoPolygon sfGeoPolygon{};

	sfGeoPolygon.geoloop = sfGeoLoop;
	sfGeoPolygon.numHoles = 0;
	return getPolygonCellsEx(h3indexlist, &sfGeoPolygon, max_child_num);
}


void LocationHelper::getPolygonResulutionIndex(HEXIDX_ARRAY& h3indexlist, const std::vector<LatLng>& data, int res)
{
	EASY_FUNCTION(profiler::colors::Pink)
		GeoLoop sfGeoLoop;
	sfGeoLoop.numVerts = data.size();
	sfGeoLoop.verts = const_cast<LatLng*>(data.data());
	GeoPolygon sfGeoPolygon{};

	sfGeoPolygon.geoloop = sfGeoLoop;
	sfGeoPolygon.numHoles = 0;
	getPolygonResolutionCells(h3indexlist, &sfGeoPolygon, res);
}

void LocationHelper::getPolygonOverlappingResolutionIndex(HEXIDX_ARRAY& h3indexlist, const std::vector<LatLng>& data, int res)
{
	EASY_FUNCTION(profiler::colors::Pink)
	GeoLoop sfGeoLoop;
	sfGeoLoop.numVerts = data.size();
	sfGeoLoop.verts = const_cast<LatLng*>(data.data());
	GeoPolygon sfGeoPolygon{};

	sfGeoPolygon.geoloop = sfGeoLoop;
	sfGeoPolygon.numHoles = 0;
	getPolygonOverlappingResolutionCells(h3indexlist, &sfGeoPolygon, res);
}

void LocationHelper::getIndexBoundary(std::vector<std::tuple<H3INDEX, CellBoundary>>& h3boundaryarray, const HEXIDX_ARRAY& indexlist)
{
	h3boundaryarray.reserve(indexlist.size());
	for (const auto& index : indexlist)
	{
		if (index != H3_NULL /*&& index != 0xcccccccccccccccc && index != H3_INIT*/)
		{
			CellBoundary cellboundary;
			doCellBoundary(cellboundary, index);
			std::tuple<H3INDEX, CellBoundary> ret = std::make_tuple(index, std::move(cellboundary));
			h3boundaryarray.emplace_back(std::move(ret));
		}
	}
}

void LocationHelper::getSubIndexCells(HEXIDX_ARRAY& h3indexlist, double lat, double lng, int parentResTmp)
{
	h3indexlist.clear();
	H3INDEX parentTmp;
	doCoords(parentTmp, lat, lng, parentResTmp);
	if (parentTmp != H3_NULL/* && parentTmp != 0xcccccccccccccccc && parentTmp != H3_INIT*/)
	{
		CellBoundary cellboundary;
		doCellBoundary(cellboundary, parentTmp);
		h3indexlist.push_back(parentTmp);
		H3INDEX parent = parentTmp;
		int parentRes = parentResTmp;
#if 0
		parentRes = 1;
		if (cellToParent(parentTmp, parentRes, &parent) == E_SUCCESS)
		{
			if (parent != H3_NULL /*&& parent != 0xcccccccccccccccc && parent != H3_INIT*/)
			{
				appendSpliter();
				doCellBoundary(parent);
				ret.push_back(parent);
			}
		}
#endif

		int childRes = parentRes + 1;
		for (childRes = parentRes + 1; childRes <= INDEX_MAPPING_RESOLUTION_MAX; childRes++)
		{
			int64_t out;
			if (cellToChildrenSize(parent, childRes, &out) == E_SUCCESS && out > 0)
			{

				//				H3INDEX *childrens = (H3INDEX *)calloc(out, sizeof(H3INDEX));
				memset(m_childrens, 0, sizeof(H3INDEX) * MAX_CHILD_NUM);
				if (cellToChildren(parent, childRes, m_childrens) == E_SUCCESS)
				{
					h3indexlist.reserve(h3indexlist.size() + out);
					for (int64_t ichild = 0; ichild < out; ichild++)
					{
						H3INDEX& children = m_childrens[ichild];
						h3indexlist.push_back(children);
					}
				}
				//				free(childrens);
			}
		}
	}
}

void LocationHelper::getIndexChildCells(HEXIDX_ARRAY& h3indexlist, double lat, double lng, int parentres, int childres)
{
	H3INDEX parentTmp;
	doCoords(parentTmp, lat, lng, parentres);
	if (parentTmp != H3_NULL /*&& parentTmp != 0xcccccccccccccccc && parentTmp != H3_INIT*/)
	{
		CellBoundary ret;
		doCellBoundary(ret, parentTmp);
		getIndexSubChildCells(h3indexlist, parentTmp, parentres, childres);
	}
}

void LocationHelper::getIndexSubChildCells(HEXIDX_ARRAY& h3indexlist, H3INDEX parentindex, int parentres, int childres)
{
	h3indexlist.clear();
	if (childres > parentres && childres <= INDEX_MAPPING_RESOLUTION_MAX)
	{
		int childRes = childres > INDEX_MAPPING_RESOLUTION_MAX ? INDEX_MAPPING_RESOLUTION_MAX : childres;
		int64_t out;
		if (cellToChildrenSize(parentindex, childRes, &out) == E_SUCCESS && out > 0)
		{
			//				H3INDEX *childrens = (H3INDEX *)calloc(out, sizeof(H3INDEX));
			memset(m_childrens, 0, sizeof(H3INDEX) * MAX_CHILD_NUM);
			if (cellToChildren(parentindex, childRes, m_childrens) == E_SUCCESS)
			{
				h3indexlist.clear();
				h3indexlist.reserve(out);
				for (int64_t ichild = 0; ichild < out; ichild++)
				{
					H3INDEX& children = m_childrens[ichild];
					h3indexlist.push_back(children);
				}
			}
			//				free(childrens);
		}
	}
	else
	{

		h3indexlist.push_back(parentindex);
	}
}
