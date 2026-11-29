#include "Triangluation.h"

#ifdef SINGLE
#define REAL float
#else /* not SINGLE */
#define REAL double
#endif /* not SINGLE */

#ifndef WIN32
#ifndef VOID
#define VOID void
#endif
#endif


#ifdef __cplusplus
extern "C" {
#endif
#include "gpct101/gpc.h"
#include "triangle/triangle.h"
#ifdef __cplusplus
}
#endif


void report(struct triangulateio *io, int markers, int reporttriangles, int reportneighbors, int reportsegments,
	int reportedges, int reportnorms)
{
	int i, j;

	for (i = 0; i < io->numberofpoints; i++) {
		printf("Point %4d:", i);
		for (j = 0; j < 2; j++) {
			printf("  %.6g", io->pointlist[i * 2 + j]);
		}
		if (io->numberofpointattributes > 0) {
			printf("   attributes");
		}
		for (j = 0; j < io->numberofpointattributes; j++) {
			printf("  %.6g",
				io->pointattributelist[i * io->numberofpointattributes + j]);
		}
		if (markers) {
			printf("   marker %d\n", io->pointmarkerlist[i]);
		}
		else {
			printf("\n");
		}
	}
	printf("\n");

	if (reporttriangles || reportneighbors) {
		for (i = 0; i < io->numberoftriangles; i++) {
			if (reporttriangles) {
				printf("Triangle %4d points:", i);
				for (j = 0; j < io->numberofcorners; j++) {
					printf("  %4d", io->trianglelist[i * io->numberofcorners + j]);
				}
				if (io->numberoftriangleattributes > 0) {
					printf("   attributes");
				}
				for (j = 0; j < io->numberoftriangleattributes; j++) {
					printf("  %.6g", io->triangleattributelist[i *
						io->numberoftriangleattributes + j]);
				}
				printf("\n");
			}
			if (reportneighbors) {
				printf("Triangle %4d neighbors:", i);
				for (j = 0; j < 3; j++) {
					printf("  %4d", io->neighborlist[i * 3 + j]);
				}
				printf("\n");
			}
		}
		printf("\n");
	}

	if (reportsegments) {
		for (i = 0; i < io->numberofsegments; i++) {
			printf("Segment %4d points:", i);
			for (j = 0; j < 2; j++) {
				printf("  %4d", io->segmentlist[i * 2 + j]);
			}
			if (markers) {
				printf("   marker %d\n", io->segmentmarkerlist[i]);
			}
			else {
				printf("\n");
			}
		}
		printf("\n");
	}

	if (reportedges) {
		for (i = 0; i < io->numberofedges; i++) {
			printf("Edge %4d points:", i);
			for (j = 0; j < 2; j++) {
				printf("  %4d", io->edgelist[i * 2 + j]);
			}
			if (reportnorms && (io->edgelist[i * 2 + 1] == -1)) {
				for (j = 0; j < 2; j++) {
					printf("  %.6g", io->normlist[i * 2 + j]);
				}
			}
			if (markers) {
				printf("   marker %d\n", io->edgemarkerlist[i]);
			}
			else {
				printf("\n");
			}
		}
		printf("\n");
	}
}


TriangluationHelper::TriangluationHelper()
{
}

TriangluationHelper::~TriangluationHelper()
{
}

std::vector< std::vector<LAT_LNG> > TriangluationHelper::generateTriangleByGPC(std::vector<LAT_LNG>& _points)
{
	// 设定一个形状，使用GPC拆分成三角形
	gpc_vertex_list vertextList;
	vertextList.num_vertices = _points.size();
	std::vector<gpc_vertex> vecVertex;
	for (auto item : _points)
	{
		gpc_vertex val{ item.lng, item.lat };
		vecVertex.emplace_back(std::move(val));
	}
	vertextList.vertex = &(vecVertex[0]);
	gpc_polygon myPolygon;
	myPolygon.num_contours = 1;
	myPolygon.hole = NULL;
	myPolygon.contour = &vertextList;
	// 获取分解后的三角形或四边形
	gpc_tristrip tristrips;
	tristrips.num_strips = 0;
	tristrips.strip = NULL;
	gpc_polygon_to_tristrip(&myPolygon, &tristrips);
	// 存储分解后的三角形或四边形: 分解后的三角形是连续接壤的 <0,1,2><1,2,3><3,4,5>...
    std::vector< std::vector<LAT_LNG> > vecTrisArray;
	for (int i = 0; i < tristrips.num_strips; i++)
	{
        std::vector<LAT_LNG> vecTris;
		for (int j = 0; j < tristrips.strip[i].num_vertices; j++)
		{
            vecTris.push_back(LAT_LNG{tristrips.strip[i].vertex[j].y,tristrips.strip[i].vertex[j].x});
		}
		vecTrisArray.push_back(std::move(vecTris));
	}
	// 释放内存
	gpc_free_tristrip(&tristrips);

	return vecTrisArray;
}

std::tuple< std::vector<TRIANGLE>, std::vector<LAT_LNG>> TriangluationHelper::generateTriangleByTriangle(std::vector<LAT_LNG>& _points)
{
	struct triangulateio in, mid, out, vorout;
	int i = 0;
	//点坐标数组
	in.numberofpoints = _points.size();//点数
	in.pointlist = (double *)malloc(in.numberofpoints * 2 * sizeof(double));
	for (i = 0; i < in.numberofpoints; i++)
	{
		in.pointlist[i * 2 + 0] = _points.at(i).lng;
		in.pointlist[i * 2 + 1] = _points.at(i).lat;
	}

	//点属性数组，实型	
	in.numberofpointattributes = 1;//属性项
	in.pointattributelist = (double *)malloc(in.numberofpoints * in.numberofpointattributes * sizeof(double));

	for (i = 0; i < in.numberofpoints; i++)
	{
		in.pointattributelist[i] = 0;
	}

	//点记号数组，整型，每点一个
	in.pointmarkerlist = (int *)malloc(in.numberofpoints * sizeof(int));
	for (i = 0; i < in.numberofpoints; i++)
	{
		in.pointmarkerlist[i] = 0;
	}

	////线段数
	in.numberofsegments =  in.numberofpoints;
	in.segmentlist = (int *)malloc(in.numberofsegments * 2 * sizeof(int));
	in.segmentmarkerlist = NULL;
	for (i = 0; i < in.numberofsegments; i++)
	{
		in.segmentlist[i * 2 + 0] = i;
		if (i != in.numberofsegments - 1)
			in.segmentlist[i * 2 + 1] = i + 1;
		else
			in.segmentlist[i * 2 + 1] = 0;
	}
	//孔数 0
	in.numberofholes = 0;

	//约束面域数
	in.numberofregions = 1;

	in.regionlist = (double *)malloc(in.numberofregions * 4 * sizeof(double));
	in.regionlist[0] = _points.at(0).lng;          /* 约束x */
	in.regionlist[1] = _points.at(0).lat;          /*约束 y */
	in.regionlist[2] = 1.0;            /* Regional attribute (for whole mesh). */
	in.regionlist[3] = 0.1;          /* Area constraint（面积约束） that will not be used. */

	/* Make necessary initializations so that Triangle can return a */
	/*   triangulation in `mid' and a voronoi diagram in `vorout'.  */

	mid.pointlist = (double *)NULL;            /* Not needed if -N switch used. */

	/* Not needed if -N switch used or number of point attributes is zero: */
	mid.pointattributelist = (double *)NULL;
	mid.pointmarkerlist = (int *)NULL; /* Not needed if -N or -B switch used. */
	mid.trianglelist = (int *)NULL;          /* Not needed if -E switch used. */
	/* Not needed if -E switch used or number of triangle attributes is zero: */
	mid.triangleattributelist = (double *)NULL;
	mid.neighborlist = (int *)NULL;         /* Needed only if -n switch used. */
	/* Needed only if segments are output (-p or -c) and -P not used: */
	mid.segmentlist = (int *)NULL;
	/* Needed only if segments are output (-p or -c) and -P and -B not used: */
	mid.segmentmarkerlist = (int *)NULL;
	mid.edgelist = (int *)NULL;             /* Needed only if -e switch used. */
	mid.edgemarkerlist = (int *)NULL;   /* Needed if -e used and -B not used. */
	mid.trianglearealist = (REAL *)NULL;
	
	vorout.pointlist = (double *)NULL;        /* Needed only if -v switch used. */
	/* Needed only if -v switch used and number of attributes is not zero: */
	vorout.pointattributelist = (double *)NULL;
	vorout.edgelist = (int *)NULL;          /* Needed only if -v switch used. */
	vorout.normlist = (double *)NULL;         /* Needed only if -v switch used. */

	/* Triangulate the points.  Switches are chosen to read and write a  */
	/*   PSLG (p), preserve the convex hull (c), number everything from  */
	/*   zero (z), assign a regional attribute to each element (A), and  */
	/*   produce an edge list (e), a Voronoi diagram (v), and a triangle */
	/*   neighbor list (n).                                              */

//	const char* tt = "pq30zAevcQ";
//	const char* tt = "pq33zAevnQ";
	const char* tt = "pqzAevnQ";
	triangulate(const_cast<char*>(tt), &in, &mid, &vorout);


	/////* Attach area constraints to the triangles in preparation for */
	/////*   refining the triangulation.                               */

	///* needed only if -r and -a switches used: */
	//mid.trianglearealist = (REAL *)malloc(mid.numberoftriangles * sizeof(REAL));
	//for (int i = 0; i < mid.numberoftriangles; i++)
	//{
	//	mid.trianglearealist[i] = 6;
	//}

	///////* Make necessary initializations so that Triangle can return a */
	///////*   triangulation in `out'.                                    */

	out.pointlist = (REAL *)NULL;            /* Not needed if -N switch used. */
	/* Not needed if -N switch used or number of attributes is zero: */
	out.pointattributelist = (REAL *)NULL;
	out.trianglelist = (int *)NULL;          /* Not needed if -E switch used. */
	/* Not needed if -E switch used or number of triangle attributes is zero: */
	out.triangleattributelist = (REAL *)NULL;

	///////* Refine the triangulation according to the attached */
	///////*   triangle area constraints.                       */

	//const char* tt2 = "prazQq";
	//triangulate(const_cast<char*>(tt2), &mid, &out, (struct triangulateio *) NULL);
//		triangulate(const_cast<char*>(tt2), &mid, &out, 	&vorout);

	//printf("Refined triangulation:\n\n");
	//report(&out, 0, 1, 0, 0, 0, 0);

	///* Free all allocated arrays, including those allocated by Triangle. */


    std::tuple< std::vector<TRIANGLE>, std::vector<LAT_LNG>> ret;
	std::vector<TRIANGLE> &out_triangles_index = std::get<0>(ret);
    std::vector<LAT_LNG> &out_points_data = std::get<1>(ret);

	out_triangles_index.reserve(mid.numberoftriangles);
	for (size_t i = 0; i < mid.numberofpoints; i++)
	{
        LAT_LNG pt{mid.pointlist[2 * i + 1], mid.pointlist[2 * i]};
		out_points_data.emplace_back(pt);
	}

	for (size_t i = 0; i < mid.numberoftriangles; i++)
	{
		TRIANGLE tri{ (unsigned int)mid.trianglelist[i * 3 + 0] ,(unsigned int)mid.trianglelist[i * 3 + 1] ,(unsigned int)mid.trianglelist[i * 3 + 2] };
		out_triangles_index.emplace_back(std::move(tri));
	}

	free(in.pointlist);
	free(in.pointattributelist);
	free(in.pointmarkerlist);
	free(in.regionlist);
	free(mid.pointlist);
	free(mid.pointattributelist);
	free(mid.pointmarkerlist);
	free(mid.trianglelist);
	free(mid.triangleattributelist);
	free(mid.trianglearealist);
	free(mid.neighborlist);
	free(mid.segmentlist);
	free(mid.segmentmarkerlist);
	free(mid.edgelist);
	free(mid.edgemarkerlist);
	free(vorout.pointlist);
	free(vorout.pointattributelist);
	free(vorout.edgelist);
	free(vorout.normlist);
	free(out.pointlist);
	free(out.pointattributelist);
	free(out.trianglelist);
	free(out.triangleattributelist);

	return ret;
}

