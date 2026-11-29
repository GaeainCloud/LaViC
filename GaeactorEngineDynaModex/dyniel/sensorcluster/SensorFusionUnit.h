#ifndef SensorFusionUnit_H
#define SensorFusionUnit_H

#include "SensorFusionUnitBase.h"
#include "sensorcluster_export_globals.h"

namespace snscr {

class SENSORCLUSTER_EXPORT SensorFusionUnit
{
public:
    static SensorFusionUnitBase* get(const QString& plugin_name,
                               QObject* parent = nullptr);


};

}




#endif // SensorFusionUnit_H
