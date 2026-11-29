#ifndef sensorcluster_points_sar_v1_H
#define sensorcluster_points_sar_v1_H

#include "SensorClusterPlugins.h"
#include "gaeactor_comm_define.h"

namespace msg {
namespace SARMotionInfo {
class msg_SARMotionInfo;
class msg_SARMotionResult;
};
namespace CustomTransInfo {
class msg_Agent_Trans_Two_Dimensional_Array;
};
}


class sensorcluster_points_sar_v1
    : public snscr::SensorClusterBase
    , public snscr::SensorClusterInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "sensorcluster_points_sar_v1.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(snscr::SensorClusterInterface)

public:
    sensorcluster_points_sar_v1(QObject* parent = nullptr);
    virtual ~sensorcluster_points_sar_v1();
    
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
    void deal_sar_motion_update_callback(const COMM_CHANNEL_INFO &channelinfo, const ::msg::SARMotionInfo::msg_SARMotionResult *pdata);

private:

    const QString native_plugin_name_ = "sensorcluster_points_sar_v1";

    QList<arma::vec4> rt_route_;

    COMM_CHANNEL_INFO m_subscribe_channel_sar_motion_update_cluster;
    COMM_CHANNEL_INFO m_publish_channel_sar_motion_update_cluster;

    COMM_CHANNEL_INFO m_publish_channel_sar_motion_custom_cluster;
protected:

    gaeacomm::SensingConnectionHash detection_conn_list_valid;



};





#endif // sensorcluster_points_sar_v1_H
