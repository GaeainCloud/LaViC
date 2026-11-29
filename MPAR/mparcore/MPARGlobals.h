#ifndef MPARGLOBALS_H
#define MPARGLOBALS_H

#include <iostream>
#include <QMap>
#include <QHash>

namespace mpar {



typedef std::string EventType;
using OriginalPointID = int32_t;
using UUID = int32_t;
using BeamIDType = int32_t;
using RouteIDType = int32_t;
using RoutePointIDType = int32_t;
using TargetIDType = int32_t;
using BeamAngleType = double;
using RadarAngleType = double;
using ProdFrameType = int32_t;
using SchdlEventTime = double;


enum BeamRequestOptions : uint8_t {

    BEAM_REQ_SRB = 0x00,
    BEAM_REQ_CRB = 0x10,
    BEAM_REQ_TRB = 0x20,
    BEAM_REQ_RRB = 0x30,
    BEAM_REQ_VRB = 0x40,
    BEAM_REQ_LRB = 0x50,
    BEAM_REQ_IRB = 0x60

};

struct BeamRequestOptionHelper : public QMap<BeamRequestOptions, std::string>
{
    BeamRequestOptionHelper()
    {
        operator[](BEAM_REQ_SRB) = "SRB";
        operator[](BEAM_REQ_CRB) = "CRB";
        operator[](BEAM_REQ_TRB) = "TRB";
        operator[](BEAM_REQ_RRB) = "RRB";
        operator[](BEAM_REQ_VRB) = "VRB";
        operator[](BEAM_REQ_LRB) = "LRB";
        operator[](BEAM_REQ_IRB) = "IRB";
    }

    static QList<BeamRequestOptions> list() {
        return QList<BeamRequestOptions>() << BEAM_REQ_SRB
                                           << BEAM_REQ_CRB
                                           << BEAM_REQ_TRB
                                           << BEAM_REQ_RRB
                                           << BEAM_REQ_VRB
                                           << BEAM_REQ_LRB
                                           << BEAM_REQ_IRB;
    }

};

struct BeamRequestOptionHelper2 : public QMap<std::string, BeamRequestOptions>
{
    BeamRequestOptionHelper2()
    {
        operator[]("SRB") = BEAM_REQ_SRB;
        operator[]("CRB") = BEAM_REQ_CRB;
        operator[]("TRB") = BEAM_REQ_TRB;
        operator[]("RRB") = BEAM_REQ_RRB;
        operator[]("VRB") = BEAM_REQ_VRB;
        operator[]("LRB") = BEAM_REQ_LRB;
        operator[]("IRB") = BEAM_REQ_IRB;
    }


};


typedef std::tuple<mpar::BeamAngleType,
                   mpar::BeamAngleType,
                   mpar::BeamRequestOptions> ScheduleEventTuple;

enum Radar1st2ndImageParamIndex {
    RADAR12IMG_TIME    = 0,
    RADAR12IMG_RERR    = 1,
    RADAR12IMG_AERR    = 2,
    RADAR12IMG_EERR    = 3,
    RADAR12IMG_ESTCVPS = 4,
    RADAR12IMG_ESTCVVL = 5,
    RADAR12IMG_USAGE   = 6
};

typedef std::tuple<double,// RADAR12IMG_TIME    = 0
                   double,// RADAR12IMG_RERR    = 1
                   double,// RADAR12IMG_AERR    = 2
                   double,// RADAR12IMG_EERR    = 3
                   double,// RADAR12IMG_ESTCVPS = 4
                   double,// RADAR12IMG_ESTCVVL = 5
                   double // RADAR12IMG_USAGE   = 6
                   > Radar1st2ndImageParameters;


}

#endif // MPARGLOBALS_H
