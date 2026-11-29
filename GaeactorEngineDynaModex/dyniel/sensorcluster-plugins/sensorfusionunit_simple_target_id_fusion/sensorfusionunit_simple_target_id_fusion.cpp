#include "sensorfusionunit_simple_target_id_fusion.h"

sensorfusionunit_simple_target_id_fusion::sensorfusionunit_simple_target_id_fusion(QObject *parent)
    : snscr::SensorFusionUnitBase(parent)
{
}

sensorfusionunit_simple_target_id_fusion::~sensorfusionunit_simple_target_id_fusion()
{
}

snscr::SensorFusionUnitBase *sensorfusionunit_simple_target_id_fusion::create_plugin(QObject *parent)
{
    sensorfusionunit_simple_target_id_fusion* t(new sensorfusionunit_simple_target_id_fusion(parent));
    return t;
}

QString sensorfusionunit_simple_target_id_fusion::register_target(const quint64 &sensorcluster_id,
                                                                  const quint64 &target_id,
                                                                  const quint64 &modsig,
                                                                  const quint64 &route_id,
                                                                  const double &longitude,
                                                                  const double &latitude,
                                                                  const double &height,
                                                                  const int &height_ref)
{
//    // incoming target_id = trt_id_[Agent A Id]_[sensorcluster instance Id]
//    // extract the agent A Id and sensorcluster instance Id
//    QStringList target_id_parts = target_id.split("_");
//    if (target_id_parts.size() != 3)
//    {
//        return "";
//    }
//    auto agent_a_id = target_id_parts[1];
//    auto sensorcluster_instance_id = target_id_parts[2];
//    // check sensorcluster_instance_id matches this sensorcluster instance Id
//    if (sensorcluster_instance_id != sensorcluster_id)
//    {
//        return "";
//    }
    // check sensorcluster_id contained in sensorcluster_id list
    if (!this->m_sensorcluster_ids.contains(sensorcluster_id))
    {
        return "";
    }
    // outgoing target_fusion_id = tgtfsn_id_[Agent A Id]_[Sensor Fusion Unit Id]
    QString target_fusion_id = gaeacomm::ConnectionRedis::get_tgtfsn_id_key(target_id, this->m_sensor_fusion_unit_id);

    return target_fusion_id;
}


