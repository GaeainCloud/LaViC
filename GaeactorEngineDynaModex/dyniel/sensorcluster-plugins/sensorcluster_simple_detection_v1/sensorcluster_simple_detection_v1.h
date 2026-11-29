#ifndef sensorcluster_simple_detection_v1_H
#define sensorcluster_simple_detection_v1_H

#include "SensorClusterPlugins.h"
#include "gaeactor_comm_define.h"

namespace frqdst {
class FreqHoppingBase;
};

class sensorcluster_simple_detection_v1
    : public snscr::SensorClusterBase
    , public snscr::SensorClusterInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "sensorcluster_simple_detection_v1.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(snscr::SensorClusterInterface)

public:
    sensorcluster_simple_detection_v1(QObject* parent = nullptr);
    virtual ~sensorcluster_simple_detection_v1();
    
    snscr::SensorClusterBase* create_plugin(QObject* parent = nullptr) override;

    virtual void initialize(const quint64& agnt_bid,
                            const quint64& sensor_modsig_id,
                            const quint64& _sensorClusterId,
                            snscr::SensorFusionUnitBase * _pSensorFusionUnitBase,
                            const QJsonObject &sensorCorePluginSettings) override;

    virtual void sense_target_route() override;

    virtual QList<quint64> route_ids_ordered() override;

    virtual const QList<arma::vec4>& get_route(quint64 route_id) override;

private:

    const QString native_plugin_name_ = "sensorcluster_simple_detection_v1";

    QList<arma::vec4> rt_route_;

    COMM_CHANNEL_INFO m_publish_channel_detection_custom_cluster;

    gaeacomm::SensingConnectionHash detection_conn_list_valid;
    gaeacomm::SensingConnectionHash detection_conn_list_invalid;

    frqdst::FreqHoppingBase* m_frq_plugin;

};





#endif // sensorcluster_simple_detection_v1_H
