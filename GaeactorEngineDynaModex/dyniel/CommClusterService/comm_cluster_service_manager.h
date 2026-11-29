#ifndef COMM_CLUSTER_SERVICE_MANAGER_H
#define COMM_CLUSTER_SERVICE_MANAGER_H
#include "tbb/concurrent_hash_map.h"
#include "tbb/blocked_range.h"
#include "tbb/parallel_for.h"
#include "eventdriver.h"

#include "redismanager.h"
#include "head_define.h"

#include "eventdriverparamdefine.h"
#include <QString>
#include <QReadWriteLock>
#include "gaeactor_comm_interface.h"

#include "CommClusterFactory.h"

#include "CommStackGlobals.h"
#include "CommStack.h"
#include "TaskThreadPool.h"
#include <queue>
#include <tuple>
#include <unordered_map>
#include "GaeaComm.h"

namespace msg {
namespace CommStackFrameElement {
class msg_CommStackFrameElement;
class msg_CommStackFrameElement_Array;
};
};

namespace msg {
namespace ProcessTransInfo {
class msg_Agent_Changed_array;
};
};

#define USING_CONCURRENT_HASH_MAP


///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifdef USING_COMMCLUSTERSERVICE_EXPORT_LIB
typedef std::function<void (const COMM_CHANNEL_INFO &, const msg::CommStackFrameElement::msg_CommStackFrameElement *)> ex_commstack_frame_callback;
#endif
namespace commclusterservice {

class CommClusterServiceManager : public QObject
{
    Q_OBJECT
public:
    struct tagCommStackInfo{
        cmmstk::CommStack* commstack;
    };
#ifdef USING_COMMCLUSTERSERVICE_EXPORT_LIB
private:
    CommClusterServiceManager(QObject *parent = nullptr);
public:
    static CommClusterServiceManager & getInstance();
#else
    CommClusterServiceManager(QObject *parent = nullptr);
#endif
    ~CommClusterServiceManager();


#ifdef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    void set_commstack_frame_callback(ex_commstack_frame_callback _commstack_frame_callback);
#else
    void deal_receive_data_callback(const COMM_CHANNEL_INFO &channelinfo, const std::string &pdata);
    void publish_agent_update_index(const UINT64 &_agent_changed_sync_data_index);
#endif

    void init();
    void run();
    void deal_status_to_gaeactor_hub_manager(bool bStatus = true);
    void deal_agent_changed_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::ProcessTransInfo::msg_Agent_Changed_array *pdata);
    void deal_receive_protobuf_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::CommStackFrameElement::msg_CommStackFrameElement_Array *pdata);
private:


    QString get_redis_sensorclusterservice_key();
    QString get_redis_sensorclusterservice_channel();

    bool update_comm_plugins(const QJsonObject & initjson);
    bool append_comm_plugins(const uint64_t & agentid, const QString & agentkey, const QString & patternsig, QJsonObject &&commStackConfig);
    bool remove_comm_plugins(const uint64_t & agentid, const QString & agentkey, const QString & patternsig);

    void reset();

    void deal_comm_stack_frame_to_send_callback(const cmmstk::CommStackFrameElement &frameElement);
    void deal_comm_stack_frame_to_route_callback(const cmmstk::CommStackFrameElement &frameElement);

    void eventdriver_callback(eventparam::event_param_base* pParam, const UINT64 &event_id, const E_EVENT_TYPE_ID &eventtype);

    void deal_frame_event_callback(const tagCommFrameItem& eventdata);
    void deal_ecal_frame_event_callback(const tagEventEcalFrameItem &eventdata);
    void deal_frame_event_recv(const uint64_t& toagentid,
                               const QString& tousages,
                               const cmmstk::CommStackFrameElement& frameElement);
    void deal_frame_event_send(const cmmstk::CommStackFrameElement& frameElement);
    void deal_frame_event_route(const cmmstk::CommStackFrameElement& frameElement);


    void publish_data();
private:

    uint64_t m_commclusterservice_id;

#ifdef USING_CONCURRENT_HASH_MAP
    typedef tbb::concurrent_hash_map<QString,  tagCommStackInfo> COMMSTACKINFO_HASHMAP;
    typedef tbb::concurrent_hash_map<UINT64, COMMSTACKINFO_HASHMAP> COMMPLUGINS_HASHMAP;

    COMMPLUGINS_HASHMAP m_commplugins;
#else
    QReadWriteLock m_commplugins_mutex;
    std::unordered_map<uint64_t,std::unordered_map<QString,  tagCommStackInfo>> m_commplugins;
#endif
#ifndef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    threadpoolutils::ThreadPoolProcessor<tagEventEcalFrameItem>* m_ecal_frame_processor;
#endif
    threadpoolutils::ThreadPoolProcessor<tagCommFrameItem> *m_frame_thead_processor;

    COMM_CHANNEL_INFO m_publish_channel_commclusterservice_sets_changed;
#ifndef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    COMM_CHANNEL_INFO m_subscribe_channel_agent_update_cluster;
    COMM_CHANNEL_INFO m_publish_channel_agent_update_cluster_recv;
    COMM_CHANNEL_INFO m_subscribe_process_status;

    COMM_CHANNEL_INFO m_publish_channel_commclusterservice_to_comm_stack_recv;
    COMM_CHANNEL_INFO m_subscribe_channel_commclusterservice_from_comm_stack_send;
#endif


    eventutils::UVEventDriver *m_pStepEventDriver;

    QReadWriteLock m_msg_CommStackFrameElement_array_mutex;
#ifdef USING_COMM_STACK_QUEUE
    std::list<::msg::CommStackFrameElement::msg_CommStackFrameElement> m_msg_CommStackFrameElement_array;
#else
    std::unordered_map<COMM_STACK_FRAME_KEY, std::tuple<::msg::CommStackFrameElement::msg_CommStackFrameElement*, bool>> m_msg_CommStackFrameElement_array;
#endif

    UINT64 m_agent_changed_sync_data_index;

    tbb::concurrent_hash_map<COMM_STACK_FRAME_KEY, std::tuple<cmmstk::CommStackFrameElement, bool>> m_commstackframes;

#ifdef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    ex_commstack_frame_callback m_commstack_frame_callback;
#endif

};
}
#endif // GAEACTOR_HUB_MANAGER_H
