#ifndef SENSOR_CLUSTER_SERVICE_MANAGER_H
#define SENSOR_CLUSTER_SERVICE_MANAGER_H
#include "eventdriverparamdefine.h"
#include "redismanager.h"
#include "head_define.h"

#include <QString>
#include <QJsonObject>
#include <QReadWriteLock>
#include "gaeactor_comm_interface.h"
#include "ConnectionRedis.h"


#include "./proto/protoc/DebugInfo.pb.h"

#include "TaskThreadPool.h"
#include <queue>

namespace snscr {
class SensorClusterBase;
class SensorFusionUnitBase;
};

namespace gaeacomm {
struct SensingConnection;
};

class UVEventDriver;

namespace msg {
namespace ProcessTransInfo {
class msg_Agent_Sensing_Changed_array;
};
};


namespace sensorclusterservice {

class SensorClusterServiceManager : public QObject
{
    Q_OBJECT
public:
#ifdef USING_SENSORCLUSTERSERVICE_EXPORT_LIB
private:
    SensorClusterServiceManager(QObject *parent = nullptr);
public:
    static SensorClusterServiceManager & getInstance();
#else
    SensorClusterServiceManager(QObject *parent = nullptr);
#endif
    ~SensorClusterServiceManager();

    void init();
    void run();
    void deal_status_to_gaeactor_hub_manager(bool bStatus = true);

    void deal_agent_sensing_changed_data_callback(const COMM_CHANNEL_INFO &channelinfo, const ::msg::ProcessTransInfo::msg_Agent_Sensing_Changed_array *pdata);
private:

    QString get_redis_sensorclusterservice_key();
    QString get_redis_sensorclusterservice_channel();

    bool update_sensorcore_plugins(const QJsonObject & initjson);
    bool append_sensorcore_plugins(const uint64_t & agentid, const uint64_t & modsigid, QString &&sensorCorePlugin, QJsonObject &&sensorCorePluginSettings, QString &&_sensorFusionUnitPlugin, QJsonObject &&_sensorFusionUnitPluginSettings, QString &&iffcode, QStringList &&_clusterCodes);
    bool remove_sensorcore_plugins(const uint64_t & agentid,const uint64_t & modsigid);

    void reset();

    void append_debug_var(const ::msg::DebugInfo::E_DEBUG_MESSAGECODE& msgcode, const UINT64 &agentid, msg::DebugInfo::msg_Debug_Element_Array &&debug_info_elements);

    void publish_debug_info_var();
    void append_debug_info_item(msg::DebugInfo::msg_Debug_Info &&_debug_info);
private:
#ifndef USING_SENSORCLUSTERSERVICE_EXPORT_LIB
    void deal_receive_data_callback(const COMM_CHANNEL_INFO &channelinfo, const std::string &pdata);
    void publish_agent_sensing_update_index(const UINT64 &_agent_changed_sync_data_index);
    void publish_ooda_remove_echo_direct_command(const gaeacomm::ConnectionRedis::tagOODAItem &_oodadata);
#endif

    void eventdriver_callback(eventparam::event_param_base* pParam, const UINT64 &event_id, const E_EVENT_TYPE_ID &eventtype);
    void deal_sensor_route_event_callback(const tagSensorRouteItem& eventdata);


    void collect_deal_ooda_data_callback(const gaeacomm::ConnectionRedis::tagOODAItem &_oodadata);
private:

    uint64_t m_sensorclusterservice_id;
    ////////////////////////////////////////////////////////////////////////////////////

    QReadWriteLock m_sensorcoreplugins_mutex;
    ////////////////////////////////////////////////////////////////////////////////////
    struct tagSensorCoreInfo{
        UINT64 m_eventid;
        UINT64 m_sensorCoreId;
        QString m_sensorCorePlugin;
        QJsonObject m_sensorCorePluginSettings;

        QString m_sensorFusionUnitPlugin;
        QJsonObject m_sensorFusionUnitPluginSettings;

        snscr::SensorClusterBase *m_pSensorCoreBase;
        snscr::SensorFusionUnitBase * m_pSensorFusionUnitBase;

        QString iffcode;
        QStringList _clusterCodes;
    };
    std::unordered_map<QPair<uint64_t,uint64_t>, tagSensorCoreInfo> m_sensorcoreplugins;
    ////////////////////////////////////////////////////////////////////////////////////
    struct tagSensorFusionUnit{
        UINT64 sensor_fusion_unit_id;
        snscr::SensorFusionUnitBase * m_pSensorFusionUnitBase;
    };
    typedef std::unordered_map<uint64_t, tagSensorFusionUnit> AGENT_SENSOR_FUSIONUNIT_PLUGIN_MAP;

    struct tagIffcodeSensorFusionUnit{
        UINT64 sensor_fusion_unit_id;
        AGENT_SENSOR_FUSIONUNIT_PLUGIN_MAP m_agentSensorFusionUnitplugins;
    };
    std::unordered_map<QString, tagIffcodeSensorFusionUnit> m_iffcodeagentSensorFusionUnitplugins;
    ////////////////////////////////////////////////////////////////////////////////////
    threadpoolutils::ThreadPoolProcessor<tagSensorRouteItem> *m_sensor_route_processor;

    COMM_CHANNEL_INFO m_publish_channel_sensorclusterservice_sets_changed;
#ifndef USING_SENSORCLUSTERSERVICE_EXPORT_LIB
    COMM_CHANNEL_INFO m_subscribe_channel_agent_sensing_update_cluster;

    COMM_CHANNEL_INFO m_publish_channel_agent_sensing_update_cluster_recv;
    COMM_CHANNEL_INFO m_subscribe_process_status;
    COMM_CHANNEL_INFO m_subscribe_channel_custom_cmd_info;
    COMM_CHANNEL_INFO m_publish_channel_custom_cmd_info;
#endif

    UINT64 m_agent_sensing_changed_sync_data_index;

    eventutils::UVEventDriver *m_pStepEventDriver;


    COMM_CHANNEL_INFO m_publish_channel_debug_info;
    QReadWriteLock m_debug_infos_mutex;
    uint64_t m_debug_info_item_index = 0;
    uint64_t m_debug_infos_index = 0;
    ::msg::DebugInfo::msg_Debug_Info_Array m_debug_infos;

};
}
#endif // GAEACTOR_HUB_MANAGER_H
