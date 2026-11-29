#ifndef AOS_KERNEL_PLUGINS_GLOBAL_H
#define AOS_KERNEL_PLUGINS_GLOBAL_H

#include <QString>
#include <QMap>
#include "aos_kernel_global_base.h"

namespace aos {

enum FirmnetworkStatus {

    FirmnetworkStatusUndefined = -1,
    FirmnetworkUnconnectedState = 0,
    FirmnetworkConnectingState = 2,
    FirmnetworkConnectedState = 3,
    FirmnetworkClosingState = 6

};

struct FirmnetworkStatusToName : public QMap<FirmnetworkStatus, QString>
{
    // map command string to command enum option
    FirmnetworkStatusToName()
    {
        operator[](FirmnetworkStatusUndefined) = "Undefined";
        operator[](FirmnetworkUnconnectedState) = "Unconnected";
        operator[](FirmnetworkConnectingState) = "Connecting";
        operator[](FirmnetworkConnectedState) = "Connected";
        operator[](FirmnetworkClosingState) = "Closing";
    }

    static QList<FirmnetworkStatus> list()
    {
        QList<FirmnetworkStatus> l;
        l
            << FirmnetworkStatusUndefined
            << FirmnetworkUnconnectedState
            << FirmnetworkConnectingState
            << FirmnetworkConnectedState
            << FirmnetworkClosingState
            ;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(FirmnetworkStatusToName , fmnwk_status_to_name)


}

#endif // AOS_KERNEL_PLUGINS_GLOBAL_H
