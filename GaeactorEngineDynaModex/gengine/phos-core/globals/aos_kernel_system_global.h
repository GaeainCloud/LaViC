#ifndef AOS_KERNEL_SYSTEM_GLOBAL_H
#define AOS_KERNEL_SYSTEM_GLOBAL_H

#include <QString>
#include <QMap>

namespace aos {

DECLARE_CONSTANT_QSTRING(kernel_state___system__ , "__SYSTEM__")
DECLARE_CONSTANT_QSTRING(kernel_state_frame_lost_rate , "FRAMELOSTRATE")
DECLARE_CONSTANT_QSTRING(kernel_state_frame_system_count , "FRAMESYSTEMCOUNT")
DECLARE_CONSTANT_QSTRING(kernel_state_frame_pack_count , "FRAMEPACKCOUNT")

DECLARE_CONSTANT_QSTRING(kernel_state_fnwk_recv , "FNWK_RECV")
DECLARE_CONSTANT_QSTRING(kernel_state_fnwk_recv_max_extremum , "FNWK_RECV_MAX_EXTREMUM")
DECLARE_CONSTANT_QSTRING(kernel_state_link_queue , "LINK_QUEUE")
DECLARE_CONSTANT_QSTRING(kernel_state_link_queue_max_extremum , "LINK_QUEUE_MAX_EXTREMUM")
DECLARE_CONSTANT_QSTRING(kernel_state_link_workers , "LINK_WORKERS")
DECLARE_CONSTANT_QSTRING(kernel_state_link_recv , "LINK_RECV")
DECLARE_CONSTANT_QSTRING(kernel_state_link_recv_pack, "LINK_RECV_PACK")
DECLARE_CONSTANT_QSTRING(kernel_state_link_recv_sys, "LINK_RECV_SYS")
DECLARE_CONSTANT_QSTRING(kernel_state_link_deal , "LINK_DEAL")
DECLARE_CONSTANT_QSTRING(kernel_state_link_deal_pack , "LINK_DEAL_PACK")
DECLARE_CONSTANT_QSTRING(kernel_state_link_deal_sys , "LINK_DEAL_SYS")



DECLARE_CONSTANT_QSTRING(kernel_state_system_extras_states , "states")

//enum KernelStateMarker {

//    KernelStateGeneral = 0,   // general state

//    // location state markers
//    KernelStateLocation = 10,
//    KernelStateLocationLongitude = 11,
//    KernelStateLocationLatitude = 12,
//    KernelStateLocationAltitude = 13,
//    KernelStateLocationEnd = 19,


//    // attitude state markers
//    KernelStateAttitude = 20,
//    KernelStateAttitudeRoll = 21,
//    KernelStateAttitudePitch = 22,
//    KernelStateAttitudeYaw = 23,
//    KernelStateAttitudeEnd = 29,

//};


//struct KernelStateMarkerHelper : public QMap<KernelStateMarker, QString>
//{
//    // map command string to command enum option
//    KernelStateMarkerHelper()
//    {
//        operator[](KernelStateGeneral) = "General";

//        operator[](KernelStateLocationLongitude) = "Longitude";
//        operator[](KernelStateLocationLatitude) = "Latitude";
//        operator[](KernelStateLocationAltitude) = "Altitude";

//        operator[](KernelStateAttitudeRoll) = "Roll";
//        operator[](KernelStateAttitudePitch) = "Pitch";
//        operator[](KernelStateAttitudeYaw) = "Yaw";
//    }

//    static QList<KernelStateMarker> list()
//    {
//        QList<KernelStateMarker> l;
//        l
//            << KernelStateGeneral
//            << KernelStateLocationLongitude
//            << KernelStateLocationLatitude
//            << KernelStateLocationAltitude
//            << KernelStateAttitudeRoll
//            << KernelStateAttitudePitch
//            << KernelStateAttitudeYaw
//            ;
//        return l;
//    }
//};

//DECLARE_CONSTANT_STRUCT_TYPEDEF(KernelStateMarkerHelper , kernel_state_marker_helper)

}


#endif // AOS_KERNEL_SYSTEM_GLOBAL_H
