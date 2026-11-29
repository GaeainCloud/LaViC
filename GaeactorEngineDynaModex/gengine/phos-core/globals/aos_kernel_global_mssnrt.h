#ifndef AOS_KERNEL_GLOBAL_MSSNRT_H
#define AOS_KERNEL_GLOBAL_MSSNRT_H

#include "aos_kernel_missionpointex_global.h"

namespace aos {

DECLARE_CONSTANT_QSTRING(mssnrt_update_timestamp , "mssnrtLastEpoch")
DECLARE_CONSTANT_QSTRING(mssnrt_is_data_updated , "mssnrtDataUpdated")
DECLARE_CONSTANT_QSTRING(mssnrt_is_distancing_takeoff_landing , "mssnrtDistTL")

enum MissionPointExRuntimePhase {

    MPXRTPHS_MSSN_UNDEFINED = -99999,
    MPXRTPHS_MSSN_WP_COMPLEX = -99,
    MPXRTPHS_MSSN_WP_SIMPLE = 0

};

class MissionPointExRuntime {

public:

    MissionPointExRuntime()
        : longitude(0.0)
        , latitude(0.0)
        , height(0.0)
        , frame(0)
        , global_index_(aos::mpx_default_mpx_index)
        , real_index_(aos::mpx_default_mpx_index)
        , phase(MPXRTPHS_MSSN_UNDEFINED)
        , mpxtype("")
        , mpxlabel(aos::mpx_type_label_undefined)
        , radius(0.0)
        , repeat(0)
        , jmpidx(0)

    {

    }

    MissionPointExRuntime(double longitude,
                          double latitude,
                          double height,
                          int frame,
                          int global_index,
                          int real_index,
                          MissionPointExRuntimePhase phase,
                          QString mpxtype,
                          QString mpxlabel,
                          double radius,
                          int repeat,
                          int jmpidx)
        : longitude(longitude)
        , latitude(latitude)
        , height(height)
        , frame(frame)
        , global_index_(global_index)
        , real_index_(real_index)
        , phase(phase)
        , mpxtype(mpxtype)
        , mpxlabel(mpxlabel)
        , radius(radius)
        , repeat(repeat)
        , jmpidx(jmpidx)
    {}

    MissionPointExRuntime(const MissionPointExRuntime& mpxrt)
        : longitude(mpxrt.longitude)
        , latitude(mpxrt.latitude)
        , height(mpxrt.height)
        , frame(mpxrt.frame)
        , global_index_(mpxrt.global_index_)
        , real_index_(mpxrt.real_index_)
        , phase(mpxrt.phase)
        , mpxtype(mpxrt.mpxtype)
        , mpxlabel(mpxrt.mpxlabel)
        , radius(mpxrt.radius)
        , repeat(mpxrt.repeat)
        , jmpidx(mpxrt.jmpidx)
    {
    }
    MissionPointExRuntime& operator=(const MissionPointExRuntime& mpxrt) {
        this->longitude = mpxrt.longitude;
        this->latitude = mpxrt.latitude;
        this->height = mpxrt.height;
        this->frame = mpxrt.frame;
        this->global_index_ = mpxrt.global_index_;
        this->real_index_ = mpxrt.real_index_;
        this->phase = mpxrt.phase;
        this->mpxtype = mpxrt.mpxtype;
        this->mpxlabel = mpxrt.mpxlabel;
        this->radius = mpxrt.radius;
        this->repeat = mpxrt.repeat;
        this->jmpidx = mpxrt.jmpidx;
        return *this;
    }

    QJsonArray to_json() {
        QJsonArray llarray;
        llarray.append(this->longitude);
        llarray.append(this->latitude);
        llarray.append(this->height);
        llarray.append(this->frame);
        llarray.append(this->global_index_);
        llarray.append(this->real_index_);
        llarray.append(this->phase);
        llarray.append(this->mpxtype);
        llarray.append(this->mpxlabel);
        llarray.append(this->radius);
        llarray.append(this->repeat);
        llarray.append(this->jmpidx);
        return llarray;
    }

    bool is_real() {
        return longitude != 0.0 && latitude != 0.0;
    }

    double longitude;
    double latitude;
    double height;
    int frame;
    int global_index_ = aos::mpx_default_mpx_index;
    int real_index_   = aos::mpx_default_mpx_index;
    MissionPointExRuntimePhase phase;
    QString mpxtype;
    QString mpxlabel;
    double radius;
    int repeat;
    int jmpidx;

};

class MissionPointExRuntimeList {
public:
    QList<MissionPointExRuntime> list;
    QString mpxdefpacksig;
    QStringList mpdn_force_reals;
};

enum MissionExRuntimeType {

    MSSNXRTTYP_UNDEFINED = -99999,
//    MSSNTYPRT_MAJOR = 0,

    MSSNXRTTYP_AUX1  = 1 ,
    MSSNXRTTYP_AUX2  = 2 ,
    MSSNXRTTYP_AUX3  = 3 ,
    MSSNXRTTYP_AUX4  = 4 ,
    MSSNXRTTYP_AUX5  = 5 ,
    MSSNXRTTYP_AUX6  = 6 ,
    MSSNXRTTYP_AUX7  = 7 ,
    MSSNXRTTYP_AUX8  = 8 ,
    MSSNXRTTYP_AUX9  = 9 ,
    MSSNXRTTYP_AUX10 = 10,
    MSSNXRTTYP_AUX11 = 11,
    MSSNXRTTYP_AUX12 = 12,
    MSSNXRTTYP_AUX13 = 13,
    MSSNXRTTYP_AUX14 = 14,
    MSSNXRTTYP_AUX15 = 15,
    MSSNXRTTYP_AUX16 = 16,
    MSSNXRTTYP_AUX17 = 17,
    MSSNXRTTYP_AUX18 = 18,
    MSSNXRTTYP_AUX19 = 19,
    MSSNXRTTYP_AUX20 = 20,

    MSSNXRTTYP_TMP1001 = 1001,
    MSSNXRTTYP_TMP1002 = 1002,
    MSSNXRTTYP_TMP1003 = 1003,
    MSSNXRTTYP_TMP1004 = 1004,
    MSSNXRTTYP_TMP1005 = 1005,
    MSSNXRTTYP_TMP1006 = 1006,
    MSSNXRTTYP_TMP1007 = 1007,
    MSSNXRTTYP_TMP1008 = 1008,
    MSSNXRTTYP_TMP1009 = 1009,
    MSSNXRTTYP_TMP1010 = 1010,
    MSSNXRTTYP_TMP1011 = 1011,
    MSSNXRTTYP_TMP1012 = 1012,
    MSSNXRTTYP_TMP1013 = 1013,
    MSSNXRTTYP_TMP1014 = 1014,
    MSSNXRTTYP_TMP1015 = 1015,
    MSSNXRTTYP_TMP1016 = 1016,
    MSSNXRTTYP_TMP1017 = 1017,
    MSSNXRTTYP_TMP1018 = 1018,
    MSSNXRTTYP_TMP1019 = 1019,
    MSSNXRTTYP_TMP1020 = 1020
};

struct MissionExRuntimeTypeHelper : public QMap<MissionExRuntimeType, QString> {

    MissionExRuntimeTypeHelper() {
        operator[](MSSNXRTTYP_UNDEFINED) = "Undefined Course";
//        operator[](MSSNTYPRT_MAJOR) = "Major Course";

        operator[](MSSNXRTTYP_AUX1 )  = "Auxiliary Course 1";
        operator[](MSSNXRTTYP_AUX2 )  = "Auxiliary Course 2";
        operator[](MSSNXRTTYP_AUX3 )  = "Auxiliary Course 3";
        operator[](MSSNXRTTYP_AUX4 )  = "Auxiliary Course 4";
        operator[](MSSNXRTTYP_AUX5 )  = "Auxiliary Course 5";
        operator[](MSSNXRTTYP_AUX6 )  = "Auxiliary Course 6";
        operator[](MSSNXRTTYP_AUX7 )  = "Auxiliary Course 7";
        operator[](MSSNXRTTYP_AUX8 )  = "Auxiliary Course 8";
        operator[](MSSNXRTTYP_AUX9 )  = "Auxiliary Course 9";
        operator[](MSSNXRTTYP_AUX10) = "Auxiliary Course 10";
        operator[](MSSNXRTTYP_AUX11) = "Auxiliary Course 11";
        operator[](MSSNXRTTYP_AUX12) = "Auxiliary Course 12";
        operator[](MSSNXRTTYP_AUX13) = "Auxiliary Course 13";
        operator[](MSSNXRTTYP_AUX14) = "Auxiliary Course 14";
        operator[](MSSNXRTTYP_AUX15) = "Auxiliary Course 15";
        operator[](MSSNXRTTYP_AUX16) = "Auxiliary Course 16";
        operator[](MSSNXRTTYP_AUX17) = "Auxiliary Course 17";
        operator[](MSSNXRTTYP_AUX18) = "Auxiliary Course 18";
        operator[](MSSNXRTTYP_AUX19) = "Auxiliary Course 19";
        operator[](MSSNXRTTYP_AUX20) = "Auxiliary Course 20";

        operator[](MSSNXRTTYP_TMP1001) = "Temporary Course 1001";
        operator[](MSSNXRTTYP_TMP1002) = "Temporary Course 1002";
        operator[](MSSNXRTTYP_TMP1003) = "Temporary Course 1003";
        operator[](MSSNXRTTYP_TMP1004) = "Temporary Course 1004";
        operator[](MSSNXRTTYP_TMP1005) = "Temporary Course 1005";
        operator[](MSSNXRTTYP_TMP1006) = "Temporary Course 1006";
        operator[](MSSNXRTTYP_TMP1007) = "Temporary Course 1007";
        operator[](MSSNXRTTYP_TMP1008) = "Temporary Course 1008";
        operator[](MSSNXRTTYP_TMP1009) = "Temporary Course 1009";
        operator[](MSSNXRTTYP_TMP1010) = "Temporary Course 1010";
        operator[](MSSNXRTTYP_TMP1011) = "Temporary Course 1011";
        operator[](MSSNXRTTYP_TMP1012) = "Temporary Course 1012";
        operator[](MSSNXRTTYP_TMP1013) = "Temporary Course 1013";
        operator[](MSSNXRTTYP_TMP1014) = "Temporary Course 1014";
        operator[](MSSNXRTTYP_TMP1015) = "Temporary Course 1015";
        operator[](MSSNXRTTYP_TMP1016) = "Temporary Course 1016";
        operator[](MSSNXRTTYP_TMP1017) = "Temporary Course 1017";
        operator[](MSSNXRTTYP_TMP1018) = "Temporary Course 1018";
        operator[](MSSNXRTTYP_TMP1019) = "Temporary Course 1019";
        operator[](MSSNXRTTYP_TMP1020) = "Temporary Course 1020";
    }

    static QList<MissionExRuntimeType> list() {
        auto l = QList<MissionExRuntimeType>()
//                 << MSSNTYPRT_MAJOR
                 << MSSNXRTTYP_UNDEFINED

                 << MSSNXRTTYP_AUX1
                 << MSSNXRTTYP_AUX2
                 << MSSNXRTTYP_AUX3
                 << MSSNXRTTYP_AUX4
                 << MSSNXRTTYP_AUX5
                 << MSSNXRTTYP_AUX6
                 << MSSNXRTTYP_AUX7
                 << MSSNXRTTYP_AUX8
                 << MSSNXRTTYP_AUX9
                 << MSSNXRTTYP_AUX10
                 << MSSNXRTTYP_AUX11
                 << MSSNXRTTYP_AUX12
                 << MSSNXRTTYP_AUX13
                 << MSSNXRTTYP_AUX14
                 << MSSNXRTTYP_AUX15
                 << MSSNXRTTYP_AUX16
                 << MSSNXRTTYP_AUX17
                 << MSSNXRTTYP_AUX18
                 << MSSNXRTTYP_AUX19
                 << MSSNXRTTYP_AUX20

                 << MSSNXRTTYP_TMP1001
                 << MSSNXRTTYP_TMP1002
                 << MSSNXRTTYP_TMP1003
                 << MSSNXRTTYP_TMP1004
                 << MSSNXRTTYP_TMP1005
                 << MSSNXRTTYP_TMP1006
                 << MSSNXRTTYP_TMP1007
                 << MSSNXRTTYP_TMP1008
                 << MSSNXRTTYP_TMP1009
                 << MSSNXRTTYP_TMP1010
                 << MSSNXRTTYP_TMP1011
                 << MSSNXRTTYP_TMP1012
                 << MSSNXRTTYP_TMP1013
                 << MSSNXRTTYP_TMP1014
                 << MSSNXRTTYP_TMP1015
                 << MSSNXRTTYP_TMP1016
                 << MSSNXRTTYP_TMP1017
                 << MSSNXRTTYP_TMP1018
                 << MSSNXRTTYP_TMP1019
                 << MSSNXRTTYP_TMP1020
            ;
        return l;
    }

    static bool is_mssnx_rttype(MissionExRuntimeType t) {
        return list().contains(t);
    }

};

DECLARE_CONSTANT_STRUCT_TYPEDEF(MissionExRuntimeTypeHelper , mssnx_rttype_helper)


struct MissionExRuntimeMissionGeneralInfo {
    bool is_mission_runtime_data_updated_ = false;
    bool is_distancing_takeoff_landing_ = false;
};

struct MissionExRuntimePackage {

    MissionPointExRuntimeList mpxs_runtime_;
    QMap<MissionExRuntimeType, MissionPointExRuntimeList> mpxs_runtime_extras_;
    QMap<int, int> real_forcereal_2_global_mapping_;
    QMap<int, int> global_2_real_forcereal_mapping_;
    QList<int> global_force_reals_;
    MissionPointExRuntime mpxs_runtime_average_;
    QString mpxdefpacksig_;
    qint64 update_timestamp_;
    MissionExRuntimeMissionGeneralInfo general_info_;
};


}

#endif // AOS_KERNEL_GLOBAL_MSSNRT_H
