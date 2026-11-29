#ifndef SENSORCLUSTERINTERFACE_H
#define SENSORCLUSTERINTERFACE_H

#include "SensorClusterBase.h"
#include "sensorcluster_export_globals.h"

namespace snscr {

class SENSORCLUSTER_EXPORT SensorClusterInterface {

public:
    
    virtual snscr::SensorClusterBase* create_plugin(QObject* parent) = 0;
    virtual ~SensorClusterInterface() {}

};

}

Q_DECLARE_INTERFACE(snscr::SensorClusterInterface, "snscr.sensorcluster.interface")

#endif // SENSORCLUSTERINTERFACE_H
