#ifndef AOS_KERNEL_LOCORIENT_H
#define AOS_KERNEL_LOCORIENT_H

#include "aos_kernel_global.h"

namespace aos {

#pragma pack(1)
struct KeyedLocationOrientationD {

    aos::KernelInstanceSerialNumber idsn;

    // location
    double longitude;
    double latitude;
    double altitude;

    // orientation
    double roll;
    double pitch;
    double yaw;

};

struct LocationOrientationD {

    // location
    double longitude;
    double latitude;
    double altitude;

    // orientation
    double roll;
    double pitch;
    double yaw;

};

struct KeyedLocationD {

    aos::KernelInstanceSerialNumber idsn;

    // location
    double longitude;
    double latitude;
    double altitude;

};

struct LocationD {

    // location
    double longitude;
    double latitude;
    double altitude;

    LocationD()
        : longitude(0.0)
        , latitude(0.0)
        , altitude(0.0)
    {}

    LocationD(const LocationD& t)
        : longitude(t.longitude)
        , latitude(t.latitude)
        , altitude(t.altitude)
    {}

    LocationD& operator=(const LocationD& t)
    {
        longitude = t.longitude;
        latitude = t.latitude;
        altitude = t.altitude;
        return *this;
    }

};

struct MantleInitPack {

    LocationD location;
    QString abswpfilepath;

    MantleInitPack()
        : location()
        , abswpfilepath(aos::EMPTY_STR)
    {}

    MantleInitPack(const aos::LocationD& location,
                   const QString& abswpfilepath)
        : location(location)
        , abswpfilepath(abswpfilepath)
    {}

    MantleInitPack(const MantleInitPack& t)
        : location(t.location)
        , abswpfilepath(t.abswpfilepath)
    {}

    MantleInitPack& operator=(const MantleInitPack& t)
    {
        location = t.location;
        abswpfilepath = t.abswpfilepath;
        return *this;
    }
};

#pragma pack()
}


#endif // AOS_KERNEL_LOCORIENT_H
