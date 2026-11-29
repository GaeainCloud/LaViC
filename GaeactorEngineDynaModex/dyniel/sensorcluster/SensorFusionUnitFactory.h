#ifndef SensorFusionUnitFACTORY_H
#define SensorFusionUnitFACTORY_H

#include <QObject>
#include "SensorClusterPlugins.h"
#include "sensorcluster_export_globals.h"

namespace snscr {

class SensorFusionUnitBase;
class SENSORCLUSTER_EXPORT SensorFusionUnitFactory : public QObject
{
    Q_OBJECT
public:
    explicit SensorFusionUnitFactory(QObject *parent = nullptr);

    static SensorFusionUnitBase* build_sensorfusionunit_or_null(const QString& plugin_full_name);
};

}


#endif // SensorFusionUnitFACTORY_H
