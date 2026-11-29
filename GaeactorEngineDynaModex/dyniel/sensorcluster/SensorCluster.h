#ifndef SENSORCLUSTER_H
#define SENSORCLUSTER_H

#include "SensorClusterBase.h"
#include "sensorcluster_export_globals.h"

namespace snscr {

class SENSORCLUSTER_EXPORT SensorCluster
{
public:
    static SensorClusterBase* get(const QString& plugin_name,
                               QObject* parent = nullptr);


};

}




#endif // SENSORCLUSTER_H
