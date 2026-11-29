#include "sensorfusionunit_foo.h"

sensorfusionunit_foo::sensorfusionunit_foo(QObject *parent)
    : snscr::SensorFusionUnitBase(parent)
{
}

sensorfusionunit_foo::~sensorfusionunit_foo()
{
}

snscr::SensorFusionUnitBase *sensorfusionunit_foo::create_plugin(QObject *parent)
{
    sensorfusionunit_foo* t(new sensorfusionunit_foo(parent));
    return t;
}

QString sensorfusionunit_foo::register_target(const quint64 &sensorcluster_id,
                                              const quint64 &target_id,
                                              const quint64 &modsig,
                                              const quint64 &route_id,
                                              const double &longitude,
                                              const double &latitude,
                                              const double &height,
                                              const int &height_ref)
{
    auto sfuid = SensorFusionUnitBase::register_target(sensorcluster_id,
                                                       target_id,
                                                       modsig,
                                                       route_id,
                                                       longitude,
                                                       latitude,
                                                       height,
                                                       height_ref);
    return sfuid;
}


