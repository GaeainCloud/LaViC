#ifndef SensorFusionUnitINTERFACE_H
#define SensorFusionUnitINTERFACE_H

#include "SensorFusionUnitBase.h"
#include "sensorcluster_export_globals.h"

namespace snscr {

class SENSORCLUSTER_EXPORT SensorFusionUnitInterface {

public:

    virtual snscr::SensorFusionUnitBase* create_plugin(QObject* parent) = 0;
    virtual ~SensorFusionUnitInterface() {}

};

}

Q_DECLARE_INTERFACE(snscr::SensorFusionUnitInterface, "snscr.SensorFusionUnit.interface")

#endif // SensorFusionUnitINTERFACE_H
