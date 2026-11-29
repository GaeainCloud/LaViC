#ifndef COGNITIVE_CLUSTER_SERVICE_MANAGER_H
#define COGNITIVE_CLUSTER_SERVICE_MANAGER_H
#include "eventdriverparamdefine.h"
#include "head_define.h"
#include <QString>
#include <QJsonObject>
#include <QReadWriteLock>
#include "gaeactor_comm_interface.h"
#include "TaskThreadPool.h"

namespace cgntv {
class CognitiveBase;
};

namespace msg {
namespace ProcessTransInfo {
class msg_Agent_Changed_array;
class msg_Agent_Sensing_Changed_array;
};
};

namespace cognitiveclusterservice {

typedef std::function<void (const BYTE *, const UINT32 &)> deal_sendata_callback;
class CognitiveClusterServiceManager : public QObject
{
    Q_OBJECT
public:
    ////////////////////////////////////////////////////////////////////////////////////
    /// \brief The tagCognitivePluginInfo class
    struct tagCognitiveInfo;
    struct tagCognitivePluginInfo{
        QString pluginKey;
        QString pluginName;
        QString cgntvKeyword;
        UINT32 runningInterval;
        UINT64 m_eventid;
        cgntv::CognitiveBase *m_pCognitivePluginBase;
        tagCognitiveInfo *m_ptagCognitiveInfo;
        bool bValid;
    };
    struct tagCognitiveInfo{
        uint64_t agentid;
        QJsonObject cognitiveConfig;
        QString iffcode;
        QStringList _clusterCodes;

        std::list<uint64_t> m_modgsiglist;
        std::vector<tagCognitivePluginInfo> m_cognitivePlugins;
    };
#ifdef USING_COGNITIVECLUSTERSERVICE_EXPORT_LIB
private:
    CognitiveClusterServiceManager(QObject *parent = nullptr);
public:
    static CognitiveClusterServiceManager & getInstance();
#else
    CognitiveClusterServiceManager(QObject *parent = nullptr);
#endif
    ~CognitiveClusterServiceManager();

    void init();
    void run();

    void deal_status_to_gaeactor_hub_manager(bool bStatus = true);
    void deal_agent_changed_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::ProcessTransInfo::msg_Agent_Changed_array *pdata);
    void deal_agent_sensing_changed_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::ProcessTransInfo::msg_Agent_Sensing_Changed_array *pdata);

    void set_deal_data_send_callback(deal_sendata_callback _deal_sendata_callback);
private:

    QString get_redis_cognitiveclusterservice_key();
    QString get_redis_cognitiveclusterservice_channel();

    bool update_cognitive_plugins(const QJsonObject & initjson);
    bool append_cognitive_plugins(const uint64_t & agentid, QJsonObject &&cognitiveConfig, QString &&iffcode, QStringList &&_clusterCodes);
    bool remove_cognitive_plugins(const uint64_t & agentid);

    bool update_cognitive_modsig_plugins(const QJsonObject & initjson);
    bool append_cognitive_agent_modsig_plugins(const uint64_t & agentid, const uint64_t & modsigid);
    bool remove_cognitive_agent_modsig_plugins(const uint64_t & agentid,const uint64_t & modsigid);

    void agent_reset();
    void agent_sensing_reset();
private:
#ifndef USING_COGNITIVECLUSTERSERVICE_EXPORT_LIB
    void deal_receive_data_callback(const COMM_CHANNEL_INFO &channelinfo, const std::string &pdata);

    void publish_agent_update_index(const UINT64 &_agent_changed_sync_data_index);
    void publish_agent_sensing_update_index(const UINT64 &_agent_sensing_changed_sync_data_index);
#endif
    void eventdriver_callback(eventparam::event_param_base* pParam, const UINT64 &event_id, const E_EVENT_TYPE_ID &eventtype);

    void deal_assess_iff_event_callback(const tagAssessIffItem& eventdata);

private:

    uint64_t m_cognitiveclusterservice_id;
    ////////////////////////////////////////////////////////////////////////////////////

    QReadWriteLock m_cognitiveplugins_mutex;
    std::unordered_map<uint64_t, tagCognitiveInfo> m_cognitiveplugins;


    QReadWriteLock m_cognitiveplugineventdrivers_mutex;
    std::unordered_map<uint64_t, tagCognitivePluginInfo*> m_cognitiveplugineventdrivers;

    ////////////////////////////////////////////////////////////////////////////////////

    COMM_CHANNEL_INFO m_publish_channel_cognitiveclusterservice_sets_changed;
#ifndef USING_COGNITIVECLUSTERSERVICE_EXPORT_LIB
    COMM_CHANNEL_INFO m_subscribe_channel_agent_sensing_update_cluster;
    COMM_CHANNEL_INFO m_publish_channel_agent_sensing_update_cluster_recv;
    COMM_CHANNEL_INFO m_subscribe_channel_agent_update_cluster;
    COMM_CHANNEL_INFO m_publish_channel_agent_update_cluster_recv;

    COMM_CHANNEL_INFO m_subscribe_process_status;
#endif

    threadpoolutils::ThreadPoolProcessor<tagAssessIffItem> *m_assess_iff_processor;
    eventutils::UVEventDriver *m_pStepEventDriver;


    UINT64 m_agent_changed_sync_data_index;
    UINT64 m_agent_sensing_changed_sync_data_index;

    deal_sendata_callback m_deal_sendata_callback;

};
}
#endif // GAEACTOR_HUB_MANAGER_H
