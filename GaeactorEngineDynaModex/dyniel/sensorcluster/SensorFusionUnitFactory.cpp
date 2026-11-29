#include "SensorFusionUnitFactory.h"

namespace snscr {

SensorFusionUnitFactory::SensorFusionUnitFactory(QObject *parent)
    : QObject{parent}
{

}

SensorFusionUnitBase *SensorFusionUnitFactory::build_sensorfusionunit_or_null(const QString &plugin_full_name)
{
    auto SensorFusionUnit = snscr::SensorFusionUnit::get(plugin_full_name, nullptr);
    if (!SensorFusionUnit) {
        // throw exception
        throw std::runtime_error("Failed Instantiate SensorFusionUnit plugin: " + plugin_full_name.toStdString());
    }
    return SensorFusionUnit;
}



}


