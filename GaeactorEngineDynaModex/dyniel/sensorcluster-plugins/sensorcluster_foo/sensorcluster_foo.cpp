#include "sensorcluster_foo.h"

sensorcluster_foo::sensorcluster_foo(QObject *parent)
    : snscr::SensorClusterBase(parent)
{
}

sensorcluster_foo::~sensorcluster_foo()
{
}

snscr::SensorClusterBase *sensorcluster_foo::create_plugin(QObject *parent)
{
    sensorcluster_foo* t(new sensorcluster_foo(parent));
    return t;
}

void sensorcluster_foo::initialize(const quint64 &agnt_bid, const quint64 &sensor_modsig_id, const quint64 &_sensorClusterId, snscr::SensorFusionUnitBase *_pSensorFusionUnitBase, const QJsonObject &sensorCorePluginSettings)
{
    snscr::SensorClusterBase::initialize(agnt_bid, sensor_modsig_id,_sensorClusterId,_pSensorFusionUnitBase,sensorCorePluginSettings);

}

void sensorcluster_foo::sense_target_route()
{

}

QList<quint64> sensorcluster_foo::route_ids_ordered()
{
    return QList<quint64>();
}

const QList<arma::vec4>& sensorcluster_foo::get_route(quint64 route_id)
{
    return rt_route_;
}

