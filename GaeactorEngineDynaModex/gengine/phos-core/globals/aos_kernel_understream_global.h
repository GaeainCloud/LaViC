#ifndef AOS_KERNEL_UNDERSTREAM_GLOBAL_H
#define AOS_KERNEL_UNDERSTREAM_GLOBAL_H

#include <QString>
#include <QMap>
#include "aos_kernel_global_base.h"
namespace aos {

enum UnderStreamEndPointType {

    UStrmEndPntUndefined = 0,
    UStrmEndPntDataLink = 1,
    UStrmEndPntRTK = 2,
    UStrmEndPntPeripherals = 3,
    UStrmEndPntVideo = 4,
    UStrmEndPntRemoteData = 5,
    UStrmEndPntTargetFirmware = 6,
    UStrmEndPntDataLinkCfg = 7,
    UStrmEndPntInterKernelPort = 8,
    UStrmEndPntKluster = 99997,
    UStrmEndPntInternal = 99998,
    UStrmEndPntReserved = 99999

};

struct UnderStreamEndPointTypeToNameHelper : public QMap<UnderStreamEndPointType, QString>
{
    UnderStreamEndPointTypeToNameHelper()
    {
        operator[](UStrmEndPntUndefined) = "Undefined";
        operator[](UStrmEndPntDataLink) = "DataLink";
        operator[](UStrmEndPntRTK) = "RTK";
        operator[](UStrmEndPntPeripherals) = "Peripheral";
        operator[](UStrmEndPntVideo) = "Video";
        operator[](UStrmEndPntRemoteData) = "RemoteData";
        operator[](UStrmEndPntTargetFirmware) = "TargetFirmware";
        operator[](UStrmEndPntDataLinkCfg) = "DataLinkCfg";
        operator[](UStrmEndPntInterKernelPort) = "InterKernelPort";
        operator[](UStrmEndPntKluster) = "Kluster";
        operator[](UStrmEndPntInternal) = "Internal";
        operator[](UStrmEndPntReserved) = "Reserved";
    }

    static QList<UnderStreamEndPointType> list() {
        QList<UnderStreamEndPointType> l;
        l << UStrmEndPntUndefined
          << UStrmEndPntDataLink
          << UStrmEndPntRTK
          << UStrmEndPntPeripherals
          << UStrmEndPntVideo
          << UStrmEndPntRemoteData
          << UStrmEndPntTargetFirmware
          << UStrmEndPntDataLinkCfg
          << UStrmEndPntInterKernelPort
          << UStrmEndPntKluster
          << UStrmEndPntInternal
          << UStrmEndPntReserved
            ;
        return l;
    }
};

struct UnderStreamEndPointNameToTypeHelper : public QMap<QString, UnderStreamEndPointType>
{
    UnderStreamEndPointNameToTypeHelper()
    {
        operator[]("Undefined") = UStrmEndPntUndefined;
        operator[]("DataLink") = UStrmEndPntDataLink;
        operator[]("RTK") = UStrmEndPntRTK;
        operator[]("Peripheral") = UStrmEndPntPeripherals;
        operator[]("Video") = UStrmEndPntVideo;
        operator[]("RemoteData") = UStrmEndPntRemoteData;
        operator[]("TargetFirmware") = UStrmEndPntTargetFirmware;
        operator[]("DataLinkCfg") = UStrmEndPntDataLinkCfg;
        operator[]("InterKernelPort") = UStrmEndPntInterKernelPort;
        operator[]("Kluster") = UStrmEndPntKluster;
        operator[]("Internal") = UStrmEndPntInternal;
        operator[]("Reserved") = UStrmEndPntReserved;
    }

    static QStringList list() {
        QStringList result;
        result << "Undefined"
               << "DataLink"
               << "RTK"
               << "Peripheral"
               << "Video"
               << "RemoteData"
               << "TargetFirmware"
               << "DataLinkCfg"
               << "InterKernelPort"
               << "Kluster"
               << "Internal"
               << "Reserved";
        return result;
    }

    static QStringList list_wo_internal() {
        auto result = list();
        result.removeAll(QString("Internal"));
        return result;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(UnderStreamEndPointTypeToNameHelper , ustrm_endpnt_type_to_name)
DECLARE_CONSTANT_STRUCT_TYPEDEF(UnderStreamEndPointNameToTypeHelper , ustrm_endpnt_name_to_type)

}


#endif // AOS_KERNEL_UNDERSTREAM_GLOBAL_H
