#include "SensorFusionUnitBase.h"
#include <QDateTime>
namespace snscr {

SensorFusionUnitBase::SensorFusionUnitBase(QObject *parent)
    : QObject{parent}
{

}

void SensorFusionUnitBase::initialize(quint64 sensor_fusion_unit_id)
{
    this->m_sensor_fusion_unit_id = sensor_fusion_unit_id;
}

void SensorFusionUnitBase::register_sensorcluster_id(const quint64 &sensorcluster_id)
{
    this->m_sensorcluster_ids[sensorcluster_id] = QDateTime::currentMSecsSinceEpoch();
}

QString SensorFusionUnitBase::register_target(const quint64 & sensorcluster_id,
                                              const quint64 & target_id,
                                              const quint64 & modsig,
                                              const quint64 & route_id,
                                              const double& longitude,
                                              const double& latitude,
                                              const double& height,
                                              const int& height_ref)
{
    return QString();
}

QString SensorFusionUnitBase::get_handling_agent_id()
{
    return QString::number(sensor_fusion_unit_id());
}

quint64 SensorFusionUnitBase::sensor_fusion_unit_id() const
{
    return m_sensor_fusion_unit_id;
}

QList<quint64> SensorFusionUnitBase::sensorcluster_ids() const
{
    return m_sensorcluster_ids.keys();
}



}


