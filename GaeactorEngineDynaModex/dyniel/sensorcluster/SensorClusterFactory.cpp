#include "SensorClusterFactory.h"

namespace snscr {

SensorClusterFactory::SensorClusterFactory(QObject *parent)
    : QObject{parent}
{

}

SensorClusterBase *SensorClusterFactory::build_sensorcluster_or_null(const QString &plugin_full_name)
{
    auto sensorcluster = snscr::SensorCluster::get(plugin_full_name, nullptr);
    if (!sensorcluster) {
        // throw exception
        throw std::runtime_error("Failed Instantiate SensorCluster plugin: " + plugin_full_name.toStdString());
    }
    return sensorcluster;
}



}


