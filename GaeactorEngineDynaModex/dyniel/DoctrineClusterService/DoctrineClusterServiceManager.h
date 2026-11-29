#ifndef DOCTRINE_CLUSTER_SERVICE_MANAGER_H
#define DOCTRINE_CLUSTER_SERVICE_MANAGER_H
#include "tbb/concurrent_hash_map.h"
#include "tbb/blocked_range.h"
#include "tbb/parallel_for.h"
#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include "eventdriverparamdefine.h"
#include <QString>
#include <QJsonObject>
#include <QReadWriteLock>
#include <QMutex>
#include "gaeactor_comm_interface.h"


#define USING_CONCURRENT_HASH_MAP

#include "TaskThreadPool.h"


#define TARGET_PLUGIN_KEYWORD_CGNTVIFF      ("cgntviff")
#define TARGET_PLUGIN_KEYWORD_CGNTVEMSIGF   ("cgntvemsigf")
#define TARGET_PLUGIN_KEYWORD_CGNTVSWSIGF   ("cgntvswsigf")
#define TARGET_PLUGIN_KEYWORD_CGNTVKG       ("cgntvkg")

#define TARGET_PLUGIN_ANYWORD       ("*")

namespace eventutils {
class UVEventDriver;
}

namespace msg {
namespace ProcessTransInfo {
class msg_Agent_Changed_array;
};
};

namespace doctrineclusterservice {


struct taghandlingAgentActions{
    QString subject;
    QString keyword;
    UINT64 timeOffset;
    QString inputVar;
 };

struct tagDdoctrinesItemActionInfo{
    std::vector<QString> handlingAgentFileters;
    QString handlingAgentSelectorVer;
    QString repeatStatus;
    bool m_brepeatPeriod;
    std::vector<QString> handlingAgentSelector;
    std::vector<taghandlingAgentActions> handlingAgentActions;

    std::unordered_map<QString, UINT64> handing_id_key_eventid;
    UINT64 runningInterval;

    bool m_bTrigger;
    tagDdoctrinesItemActionInfo()
    {
        m_bTrigger = false;
    }
};


struct tagDoctTargetPlugins{
#if 0
        std::unordered_map<QString,std::vector<QString>> plugins;
        tagDoctTargetPlugins()
        {
            plugins.insert(std::make_pair(TARGET_PLUGIN_KEYWORD_CGNTVIFF,std::vector<QString>()));
            plugins.insert(std::make_pair(TARGET_PLUGIN_KEYWORD_CGNTVEMSIGF,std::vector<QString>()));
            plugins.insert(std::make_pair(TARGET_PLUGIN_KEYWORD_CGNTVSWSIGF,std::vector<QString>()));
            plugins.insert(std::make_pair(TARGET_PLUGIN_KEYWORD_CGNTVKG,std::vector<QString>()));
        }
#else
    std::unordered_map<QString,std::unordered_set<QString>> plugin_match_conditions;
    tagDoctTargetPlugins()
    {
        plugin_match_conditions.insert(std::make_pair(TARGET_PLUGIN_KEYWORD_CGNTVIFF,std::unordered_set<QString>()));
        plugin_match_conditions.insert(std::make_pair(TARGET_PLUGIN_KEYWORD_CGNTVEMSIGF,std::unordered_set<QString>()));
        plugin_match_conditions.insert(std::make_pair(TARGET_PLUGIN_KEYWORD_CGNTVSWSIGF,std::unordered_set<QString>()));
        plugin_match_conditions.insert(std::make_pair(TARGET_PLUGIN_KEYWORD_CGNTVKG,std::unordered_set<QString>()));
        plugin_match_conditions[TARGET_PLUGIN_KEYWORD_CGNTVKG].insert(TARGET_PLUGIN_ANYWORD);
    }
#endif

    bool ismatach(const tagDoctTargetPlugins& other) const
    {
//        std::stringstream ss;
//        ss<<" ";
        bool bMatch = true;
        auto _plugin_match_conditions_itor = plugin_match_conditions.cbegin();
        while(_plugin_match_conditions_itor != plugin_match_conditions.cend())
        {
            const QString& _plugin_type = _plugin_match_conditions_itor->first;
            const std::unordered_set<QString>& input_plugin_match_conditions = _plugin_match_conditions_itor->second;
            //输入的条件包含 * ，则无需匹配
            if(input_plugin_match_conditions.find(TARGET_PLUGIN_ANYWORD) != input_plugin_match_conditions.end())
            {
//                ss<<" [_plugin_type "<<_plugin_type.toStdString()<<" match_condition  * ]";
                _plugin_match_conditions_itor++;
                continue;
            }
            //不包含*,则需匹配
            const std::unordered_set<QString>& plugin_match_vals = other.plugin_match_conditions.at(_plugin_type);

            bool bplugin_condition_match = false;
            auto plugin_match_val_itor = plugin_match_vals.cbegin();
            while(plugin_match_val_itor != plugin_match_vals.cend())
            {
                auto &_plugin_match_val = *plugin_match_val_itor;
                //查找到匹配项
                if(input_plugin_match_conditions.find(_plugin_match_val) != input_plugin_match_conditions.end())
                {
                    bplugin_condition_match = true;
//                    ss<<"[ _plugin_type "<<_plugin_type.toStdString()<<" match_condition "<<_plugin_match_val.toStdString()<<" ]";
                    break;
                }
                plugin_match_val_itor++;
            }

//            if(!bplugin_condition_match)
//            {
//                ss<<"[ _plugin_type "<<_plugin_type.toStdString()<<" unmatch match_condition ]";
//            }

            bMatch &= bplugin_condition_match;
            _plugin_match_conditions_itor++;
        }
//        std::cout<< "bMatch status "<<bMatch<<ss.str()<<" \n";
        return bMatch;
    }
};


struct tagDoctrinesItemInfo{
    QString doctKeyword;
    QString doctName;
    QString doctNameI18n;
    QString doctSignature;
    UINT64 doctOwnerAgentId;
    QJsonObject doctrinesobj;
    bool bvalid;

    std::vector<tagDdoctrinesItemActionInfo> doctActions;

    std::vector<QString> doctTimeCondition;

    tagDoctTargetPlugins doctTargetPlugins;

    double doctRangeCondition_rangeLowerLimit;
    double doctRangeCondition_rangeHigherLimit;
    QString doctRangeCondition_rangeExpression;

    bool isNeedTriggerAction() const
    {
        for(int i = 0; i < doctActions.size(); i++)
        {
            const tagDdoctrinesItemActionInfo& _tagDdoctrinesItemActionInfo = doctActions[i];
            if(!_tagDdoctrinesItemActionInfo.m_bTrigger)
            {
                return true;
            }
        }
        return false;
    }
};
struct tagDdoctrinesInfo{
    UINT64 agentid;
    UINT64 checkeventid;
    UINT64 runningInterval;
    QString iffcode;
    QStringList _clusterCodes;

    std::unordered_map<QString, tagDoctrinesItemInfo> m_doctrineitems;

    bool isNeedTriggerAction() const
    {
        for(auto _doctrineitems_itor = m_doctrineitems.begin(); _doctrineitems_itor != m_doctrineitems.end(); _doctrineitems_itor++)
        {
            const tagDoctrinesItemInfo& _tagDoctrinesItemInfo = _doctrineitems_itor->second;

            if(_tagDoctrinesItemInfo.isNeedTriggerAction())
            {
                return true;
            }
        }
        return false;
    }
};

#ifdef USING_DOCTRINESERVICE_EXPORT_LIB
typedef std::function<void (const QString&)> exec_cmd_callback;
#endif

class DoctrineClusterServiceManager : public QObject
{
    Q_OBJECT
public:
#ifdef USING_DOCTRINESERVICE_EXPORT_LIB
private:
    DoctrineClusterServiceManager(QObject *parent = nullptr);
public:
    static DoctrineClusterServiceManager & getInstance();
#else
    DoctrineClusterServiceManager(QObject *parent = nullptr);
#endif
    ~DoctrineClusterServiceManager();

    void init();
    void run();

    void deal_status_to_gaeactor_hub_manager(bool bStatus = true);
    void deal_agent_changed_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::ProcessTransInfo::msg_Agent_Changed_array *pdata);
#ifdef USING_DOCTRINESERVICE_EXPORT_LIB
    void set_exec_cmd_callback(exec_cmd_callback _exec_cmd_callback);
#endif

private:

    QString get_redis_doctrineclusterservice_key();
    QString get_redis_doctrineclusterservice_channel();

    bool update_doctrine_plugins(const rapidjson::Document & doc);
    bool append_doctrine_plugins(const UINT64 & agentid, const rapidjson::Value &doctrinesconfigs, QString &&iffcode, QStringList &&_clusterCodes);
    bool remove_doctrine_plugins(const UINT64 & agentid);

    void agent_reset();
private:
#ifndef USING_DOCTRINESERVICE_EXPORT_LIB
    void deal_receive_data_callback(const COMM_CHANNEL_INFO &channelinfo, const std::string &pdata);
    void publish_agent_update_index(const UINT64 &_agent_changed_sync_data_index);
#endif
    void eventdriver_callback(eventparam::event_param_base* pParam, const UINT64 &event_id, const E_EVENT_TYPE_ID &eventtype);
    void deal_doctrine_event_callback(const tagDdoctrineItem& eventdata);

    void deal_agent_status_check(tagDdoctrinesInfo &ptagDdoctrinesInfo);

    void parse_cognitive_plugin_info(const QString& handing_id_key,
                                     const QString& field_cognitive_plugin_keyword,
                                     const QString& field_cognitive_plugin_val,
                                     tagDoctTargetPlugins &handing_plugintyperesult);

    void deal_agent_register_action(const UINT64 &agent_id,
                                    const QString &agent_iffcode,
                                    const QString &handing_id_key,
                                    const tagDoctTargetPlugins& handing_plugintyperesult,
                                    tagDdoctrinesInfo &ptagDdoctrinesInfo);

    void deal_agent_trigger_action(const UINT64 &_agent_id,
                                   const QString &_agent_iffcode,
                                   const QString &_handing_id_key,
                                   const QString& _doctSignature,
                                   const UINT64& _action_index,
                                   const tagDdoctrinesItemActionInfo &ptagDdoctrinesInfo);
private:

    UINT64 m_doctrineclusterservice_id;
    ////////////////////////////////////////////////////////////////////////////////////
#ifdef USING_CONCURRENT_HASH_MAP
    tbb::concurrent_hash_map<uint64_t, tagDdoctrinesInfo> m_doctrinesconfigs;
#else
    QReadWriteLock m_doctrinesconfigs_mutex;
    std::unordered_map<uint64_t, tagDdoctrinesInfo> m_doctrinesconfigs;
#endif

    ////////////////////////////////////////////////////////////////////////////////////

    COMM_CHANNEL_INFO m_publish_channel_doctrineclusterservice_sets_changed;
#ifndef USING_DOCTRINESERVICE_EXPORT_LIB
    COMM_CHANNEL_INFO m_subscribe_channel_agent_update_cluster;
    COMM_CHANNEL_INFO m_publish_channel_agent_update_cluster_recv;
    COMM_CHANNEL_INFO m_subscribe_process_status;
#else
    exec_cmd_callback m_exec_cmd_callback;
#endif
    threadpoolutils::ThreadPoolProcessor<tagDdoctrineItem> *m_doctrinecluster_processor;
    eventutils::UVEventDriver *m_pStepEventDriver;

    QMutex m_register_trigger_action_event_ids_mutex;
    std::unordered_map<UINT64, UINT64> m_register_trigger_action_event_ids;
    QMutex m_followagent_using_mutex;

    std::unordered_map<UINT64, std::unordered_map<UINT64, QString>> m_agent_followagent_using;


    QMutex m_targethanding_followagent_using_mutex;
    std::unordered_map<QString, std::set<UINT64>> m_targethanding_followagent_using;

    UINT64 m_agent_changed_sync_data_index;
};
}
#endif // DOCTRINE_CLUSTER_SERVICE_MANAGER_H
