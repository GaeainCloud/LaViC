#include "TecplotWriter.h"

TecplotWriter::TecplotWriter(QObject *parent) : QObject(parent)
{

}

void TecplotWriter::write(const ContextData& ctx, const std::string &pltfile)
{

    /**
    * 下面输出tecplot
    */
#ifdef _MSC_VER
    errno_t err;
    FILE *tec;
    if ((err = fopen_s(&tec, pltfile.c_str(), "w")) != 0) {
        printf("cannot open file %s for output ", pltfile.c_str());
    }
#else
    FILE *tec = fopen(pltfile.c_str(), "w");
    if (!tec)  printf("cannot open file %s for output ", pltfile.c_str());
#endif

    fprintf(tec, "Variables = X, Y, Z, nx, ny, nz, delta\n");

    auto nnode = ctx.vtx3d.size();
    auto nface = ctx.faces.size();
    fprintf(tec, "Zone T=\"all_wall\", n=%d, e=%d, DATAPACKING=BLOCK, ZONETYPE=FETRIANGLE, "
                 "VARLOCATION =([1-3]=NODAL, [4-7]=CELLCENTERED )\n",
            static_cast<int>(nnode),
            static_cast<int>(nface)
            );

    // export X coordinate
    fprintf(tec, "#X-Coordinate\n");

    double last_ok_number = 0.0;
    double temp_number;
    for (size_t i = 0; i < nnode; ++i)
    {
        temp_number = ctx.vtx3d[i](0);
        if (std::isnormal(temp_number)) {
            last_ok_number = temp_number;
        } else {
            temp_number = last_ok_number;
        }
        fprintf(tec, "%16.9E ", temp_number);
        if ((i) % 6 == 5) fprintf(tec, "\n");
    }

    fprintf(tec, "\n");

    // export Y coordinate
    fprintf(tec, "#Y-Coordinate\n");

    for (size_t i = 0; i < nnode; ++i)
    {
        temp_number = ctx.vtx3d[i](1);
        if (std::isnormal(temp_number)) {
            last_ok_number = temp_number;
        } else {
            temp_number = last_ok_number;
        }
        fprintf(tec, "%16.9E ", temp_number);
        if ((i) % 6 == 5) fprintf(tec, "\n");
    }
    fprintf(tec, "\n");

    // export Z coordinate
    fprintf(tec, "#Z-Coordinate\n");

    for (size_t i = 0; i < nnode; ++i)
    {
        temp_number = ctx.vtx3d[i](2);
        if (std::isnormal(temp_number)) {
            last_ok_number = temp_number;
        } else {
            temp_number = last_ok_number;
        }
        fprintf(tec, "%16.9E ", temp_number);
        if ((i) % 6 == 5) fprintf(tec, "\n");
    }
    fprintf(tec, "\n");

#define EXPORT_CTX_NORMAL_VEC(dir, idir) \
        fprintf(tec, "#n"#dir"\n"); \
        for (size_t i = 0; i < nface; ++i) \
        {\
            fprintf(tec, "%16.9E ", ctx.n[i](idir));	\
            if ((i)%6 == 5) fprintf(tec, "\n"); \
        } \
        fprintf(tec, "\n");

    EXPORT_CTX_NORMAL_VEC(x, 0)
    EXPORT_CTX_NORMAL_VEC(y, 1)
    EXPORT_CTX_NORMAL_VEC(z, 2)

#define EXPORT_CTX_FIELD(VNAME) \
        fprintf(tec, "#"#VNAME"\n"); \
        for (size_t i = 0; i < nface; ++i) \
        {\
            fprintf(tec, "%16.9E ", ctx.VNAME[i]);	\
            if ((i)%6 == 5) fprintf(tec, "\n"); \
        } \
        fprintf(tec, "\n");


    EXPORT_CTX_FIELD(deltas)
//    EXPORT_CTX_FIELD(u);
//    EXPORT_CTX_FIELD(v);
//    EXPORT_CTX_FIELD(w);
//    EXPORT_CTX_FIELD(P);
//    EXPORT_CTX_FIELD(T);
//    EXPORT_CTX_FIELD(flux);


    //--------------------------------------------------------------------------------
    //write face-node connection

    fprintf(tec, "#face-node connection\n");

    //输出每一个网格的volume-node关系
    for (size_t i = 0; i < nface; ++i)
    {
        arma::uvec3 edge3 = ctx.faces[i];
        fprintf(tec, "%d\t %d\t %d\n", edge3(0) + 1, edge3(1) + 1, edge3(2) + 1);
    }

    fclose(tec);
}
