#ifndef SENSORCLUSTERFACTORY_H
#define SENSORCLUSTERFACTORY_H

#include <QObject>
#include "SensorClusterPlugins.h"
#include "sensorcluster_export_globals.h"

namespace snscr {

class SensorClusterBase;
class SENSORCLUSTER_EXPORT SensorClusterFactory : public QObject
{
    Q_OBJECT
public:
    explicit SensorClusterFactory(QObject *parent = nullptr);

    static SensorClusterBase* build_sensorcluster_or_null(const QString& plugin_full_name);
};

}


#endif // SENSORCLUSTERFACTORY_H
