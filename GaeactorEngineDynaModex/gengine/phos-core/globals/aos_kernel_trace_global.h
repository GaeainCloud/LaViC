#ifndef AOS_KERNEL_TRACE_GLOBAL_H
#define AOS_KERNEL_TRACE_GLOBAL_H

#include "aos_kernel_global.h"

namespace aos {

enum TraceColumnGroupType {

    TCGT_txyzvxyz = 0,
    TCGT_tlla = 1,
    TCGT_tllarph = 2
};

struct TraceColumnTypeHelper : public QMap<QString, TraceColumnGroupType>
{
    TraceColumnTypeHelper()
    {
        operator[]("txyzvxyz") = TCGT_txyzvxyz;
        operator[]("tlla") = TCGT_tlla;
        operator[]("tllarph") = TCGT_tllarph;
    }
};

struct TraceColumnTypeHelper2 : public QMap<TraceColumnGroupType, QString>
{
    TraceColumnTypeHelper2()
    {
        operator[](TCGT_txyzvxyz) = "txyzvxyz";
        operator[](TCGT_tlla) = "tlla";
        operator[](TCGT_tllarph) = "tllarph";
    }

    static QList<TraceColumnGroupType> list() {
        QList<TraceColumnGroupType> l;
        l << TCGT_txyzvxyz
          << TCGT_tlla
          << TCGT_tllarph;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(TraceColumnTypeHelper , trace_column_group_to_type)
DECLARE_CONSTANT_STRUCT_TYPEDEF(TraceColumnTypeHelper2 , trace_type_to_column_group)

enum TraceType {
    TT_LLA = 100,
    TT_LLARPH = 101,
};

#pragma pack(1)
struct TraceLLA {
    bool valid = false;
    char timeline_fngrprnt[aos::FINGERPRINT_WIDTH];
    double time;
    double lon;
    double lat;
    double alt;
};

struct TraceLLARPH {
    bool valid = false;
    char timeline_fngrprnt[aos::FINGERPRINT_WIDTH];
    double time;
    double lon;
    double lat;
    double alt;
    double roll;
    double pitch;
    double heading;
};


}




#pragma pack()


#endif // AOS_KERNEL_TRACE_GLOBAL_H
