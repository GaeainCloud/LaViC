#ifndef sensorcluster_mpar_v1_H
#define sensorcluster_mpar_v1_H

#include "SensorClusterPlugins.h"
#include "gaeactor_comm_define.h"

namespace msg {
namespace MPARMotionInfo {
class msg_MPARMotionInfo_Array;
};
namespace CustomTransInfo {
class msg_Agent_Trans_Two_Dimensional_Array;
class msg_Agent_Trans_Array;
}
};

class sensorcluster_mpar_v1
    : public snscr::SensorClusterBase
    , public snscr::SensorClusterInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "sensorcluster_mpar_v1.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(snscr::SensorClusterInterface)

public:

    struct TargetCoord {
        double lat;
        double lon;
        double alt;
        double roll;
        double pitch;
        double azh;
        quint64 target_id;
        double sim_time;
    };

    sensorcluster_mpar_v1(QObject* parent = nullptr);
    virtual ~sensorcluster_mpar_v1();
    
    snscr::SensorClusterBase* create_plugin(QObject* parent = nullptr) override;

    virtual void initialize(const quint64 &agnt_bid,
                            const quint64 &sensor_modsig_id,
                            const quint64 &m_sensorCoreId,
                            snscr::SensorFusionUnitBase * _pSensorFusionUnitBase,
                            const QJsonObject &sensorCorePluginSettings) override;


    virtual void inputCmd(const QString &cmdinfotype, const QJsonObject &cmdPluginSettings) override;

    virtual void sense_target_route() override;

    virtual QList<quint64> route_ids_ordered() override;

    virtual const QList<arma::vec4>& get_route(quint64 route_id) override;

private:
    void deal_mpar_motion_update_callback(const COMM_CHANNEL_INFO &channelinfo, const ::msg::MPARMotionInfo::msg_MPARMotionInfo_Array *pdata);

    void deal_mpar_motion_custom_callback(const COMM_CHANNEL_INFO &channelinfo, const ::msg::CustomTransInfo::msg_Agent_Trans_Two_Dimensional_Array *pdata);

    void deal_mpar_motion_custom_target_callback(const COMM_CHANNEL_INFO &channelinfo, const ::msg::CustomTransInfo::msg_Agent_Trans_Array *pdata);

    void deal_mpar_motion_custom_ppi_callback(const COMM_CHANNEL_INFO &channelinfo, const ::msg::CustomTransInfo::msg_Agent_Trans_Array *pdata);

private:

    const QString native_plugin_name_ = "sensorcluster_mpar_v1";

    QList<arma::vec4> rt_route_;

    COMM_CHANNEL_INFO m_subscribe_channel_mpar_motion_update_cluster;
    COMM_CHANNEL_INFO m_publish_channel_mpar_motion_update_cluster;

    COMM_CHANNEL_INFO m_subscribe_channel_mpar_motion_custom_cluster;
    COMM_CHANNEL_INFO m_subscribe_channel_mpar_motion_target_cluster;
    COMM_CHANNEL_INFO m_subscribe_channel_mpar_motion_ppi_cluster;

    COMM_CHANNEL_INFO m_publish_channel_mpar_motion_custom_cluster;

    // test
    // arma::mat motion_data_;
    // int ntargets = 0;
    // int nframes = 0;
    // int data_frame_cursor_ = 0;

    gaeacomm::SensingConnectionHash detection_conn_list_valid;
    gaeacomm::SensingConnectionHash detection_conn_list_invalid;

    QHash<QString, QString> m_agentid_to_geohash;
    // QHash<QString, QVector<double>> m_tmp_agent_cache;

    TargetCoord m_current_radar;

    // QJsonObject m_sensorCorePluginSettings;

    QMutex target_list_mutex;
    QList<int> targetid_list;
    int matched_idx = 0;
};





#endif // sensorcluster_mpar_v1_H
