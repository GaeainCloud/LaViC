#include "sensorfusionunit_loc_hgt_by_index_trace.h"

sensorfusionunit_loc_hgt_by_index_trace::sensorfusionunit_loc_hgt_by_index_trace(QObject *parent)
    : snscr::SensorFusionUnitBase(parent)
{
}

sensorfusionunit_loc_hgt_by_index_trace::~sensorfusionunit_loc_hgt_by_index_trace()
{
}

snscr::SensorFusionUnitBase *sensorfusionunit_loc_hgt_by_index_trace::create_plugin(QObject *parent)
{
    sensorfusionunit_loc_hgt_by_index_trace* t(new sensorfusionunit_loc_hgt_by_index_trace(parent));
    return t;
}

QString sensorfusionunit_loc_hgt_by_index_trace::register_target(const quint64 &sensorcluster_id,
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

    if (this->m_sensorcluster_ids.contains(sensorcluster_id)) {
        // process sensorcluster fusion logics
        // use lon/lat to compute the location index
    }
    return QString();
}


