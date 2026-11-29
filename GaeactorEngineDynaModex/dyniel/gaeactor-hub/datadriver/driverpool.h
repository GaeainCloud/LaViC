#ifndef DRIVERPOOL_H
#define DRIVERPOOL_H
#include "RouteGraph.h"
#include "eventdriverparamdefine.h"
#include <QObject>
#include "base_define.h"
#include "basedatadriver.h"
#include "httpserver/dto/AgentDto.hpp"
#include <QReadWriteLock>
#include <QMutex>
#include <QMutexLocker>
#include "TaskThreadPoolEx.h"
#include <queue>
#include <QJsonArray>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <atomic>
#include <utility>
#include <vector>

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>
#include "./proto/protoc/ProcessTransInfo.pb.h"
#include "./proto/protoc/CustomTransInfo.pb.h"
#include "./proto/protoc/DebugInfo.pb.h"

#include <concurrentqueue.h>

class Snowflake;
class TransTool;

namespace oatpp {
namespace parser {
namespace json {
namespace mapping {

class ObjectMapper;
}
}
}
}

namespace iagnt {
class ScenarioLifecycleCtrlsScript;
}

namespace gaeacomm {
struct TargetInformationBase_ex;
}

namespace eventparam {
class event_param_base;
class event_param_trigger_heart_beat;
class event_param_ptr_obj;
class event_param_tirgger_runtime;
class event_param_set_speed;
class event_param_action_call;
}

class ThreadPoolTaskManager;
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define USING_RECIVE_DATA_CACHE_DEAL_DATA_ORDER
namespace geactorhub {

class GaeactorHubInstance;


class DriverPool:public QObject
{
    Q_OBJECT
public:
    struct HttpActionMetricsSnapshot
    {
        UINT64 now_ts_ms = 0;
        UINT64 metrics_begin_ts_ms = 0;
        UINT64 input_total = 0;
        UINT64 processed_total = 0;
        UINT64 overwrite_total = 0;
        UINT64 pending_agents = 0;
        UINT64 latest_cache_agents = 0;
        UINT64 last_input_ts_ms = 0;
        UINT64 last_processed_ts_ms = 0;
        bool process_ctrl_busy = false;
    };

    static DriverPool & getInstance();
    virtual ~DriverPool();
    bool http_data_input(E_DATA_TYPE eDataType, const QJsonObject & obj);
    void timer_driver();
    bool deal_append_kernelinfo(const QJsonObject &itemjo);
    void remove_kernelaos_idsn(const QString &idsn);
    
    void setGaeactorHubManager(GaeactorHubInstance* pGaeactorHubManager);
    void event_ctrl(eventutils::E_RUNNING_STATUS_TYPE newRunning_status);
    void transmitDataCallback(const BYTE *pData, UINT32 iLen);
    bool isFriendlyDetectionEvent(const EVENT_INFO &eventinfo);
    void noteCoverageSourceFrame(const TYPE_ULID& sensorulid,
                                 const TYPE_ULID& sensingmediaid,
                                 const TYPE_ULID& modsig,
                                 quint8 usage,
                                 const TYPE_SENSORINFO& sensorinfo,
                                 double lat,
                                 double lon);
    void setPTransTool(TransTool *newPTransTool);
    ///////////////////////////////////////////////////////////////////////////////////////////////////////
    void init_sync_data_index();
    void init_step_event_driver();
    void start_step_event_driver();
    void stop_step_event_driver();
    ///////////////////////////////////////////////////////////////////////////////////////////////////////

    oatpp::Object<AgentListDto> inputAgentData(const oatpp::Object<AgentListDto>& dto);
    oatpp::Object<RuntimeReturnDto> inputRuntimeData(const oatpp::Object<RuntimeDto>& dto);
    oatpp::Object<ExperimentReturnDto> inputExperimentConfig(const oatpp::Object<ExperimentConfigDto>& dto);
    oatpp::Object<ExperimentReturnDto> inputExperimentStart(const oatpp::Object<ExperimentStartDto>& dto);
    oatpp::Object<DoctrinesConfigDto> inputDoctrinesConfig(const oatpp::Object<DoctrinesConfigDto>& dto);
    oatpp::Object<TransReturnDto> inputAgentInfoTrans(const oatpp::Object<TransDto>& dto);
    oatpp::Object<TransTargetReturnDto> inputAgentInfoTransTarget(const oatpp::Object<TransTargetDto>& dto);
    oatpp::Object<RunningSpeedDto> inputRunningSpeed(const oatpp::Object<RunningSpeedDto> &dto);
    oatpp::Object<FormationsListDto> inputFormationsData(const oatpp::Object<FormationsListDto>& dto);

    oatpp::Object<PoiCmdDto> inputPoiCmd(const oatpp::Object<PoiCmdDto>& dto);
    oatpp::Object<AgentExecutorCatalogDto> queryAgentExecutors();
    oatpp::Object<AgentExecutorContractDto> queryAgentExecutorContract(const oatpp::String& executorId);
    oatpp::Object<RuntimeControlDto> inputRuntimeControl(const oatpp::Object<RuntimeControlDto>& dto, const oatpp::String& authorization);
    oatpp::Object<RuntimeControlDto> outputRuntimeCapabilities();
    oatpp::Object<RuntimeControlDto> outputRuntimeObservation(const oatpp::String& authorization = nullptr);
    oatpp::Object<RuntimeControlDto> outputRuntimeEvents(const oatpp::String& after, const oatpp::String& limit, const oatpp::String& authorization = nullptr);
    oatpp::Object<AgentCommandValidateReturnDto> inputAgentCommandValidate(const oatpp::Object<AgentCommandDto>& dto, const oatpp::String& authorization = nullptr);
    oatpp::Object<AgentCommandStatusDto> inputAgentCommand(const oatpp::Object<AgentCommandDto>& dto, const oatpp::String& authorization = nullptr);
    oatpp::Object<AgentCommandStatusDto> queryAgentCommandStatus(const oatpp::String& commandId, const oatpp::String& authorization = nullptr);
    oatpp::Object<AgentCommandEventsDto> queryAgentCommandEvents(const oatpp::String& commandId, const oatpp::String& authorization = nullptr);
    oatpp::Object<ScriptContentDto> updateScriptContent(const oatpp::Object<ScriptContentDto>& dto);
    oatpp::Object<AgentsDtDto> inputAgentsDt(const oatpp::Object<AgentsDtDto>& dto);
    oatpp::Object<AgentSensingmeidaReturnDto> inputAgentSensingmedia(const oatpp::Object<AgentSensingmeidaDto>& dto); 

    oatpp::Object<ScriptContentDto> outputScriptContent(const oatpp::Object<ScriptContentDto>& dto);
    oatpp::Object<AgentsDtDto> outputAgentsDt();
    oatpp::Object<ActionReturnDto> inputAgentAction(const oatpp::Object<ActionDto> &dto, const QJsonObject & obj);
    oatpp::Object<AgentsLoadedInstancesDto> queryLoadInstances();    
    oatpp::Object<LoadedExperimentConfigsDto> queryLoadedExperimentConfigs();
    oatpp::Object<AgentsLoadedInfosDto> queryLoadAgentInfos();
    oatpp::Object<patternAgentsLoadedInstancesDto> queryPatternLoadedInstances();
    oatpp::Object<RunningSpeedDto> queryRunningSpeed();
    oatpp::Object<EventsNumDto> queryEventsNum();
    HttpActionMetricsSnapshot getHttpActionMetricsSnapshot();
    UINT64 runtime_control_generation() const;
    UINT64 step_dispatch_runtime_control_generation() const;
    void interrupt_current_step_batch();
    void clear_runtime_backlog(bool forceStepComplete = false);
    UINT64 flush_http_actioncmd_latest_for_agent(UINT64 agentid);
    oatpp::Object<AttachAgentsDto> queryAttachAgents();
    oatpp::Object<FormationsListDto> outputFormations();
    oatpp::Object<EdgeInfosDto> outputEdgeInfos();

    // Runtime Agent endpoints (新增)
    oatpp::Object<AgentRuntimeStateListDto> queryAgentRuntimeState();
    oatpp::Object<AgentRuntimeEventListDto> queryAgentRuntimeEvents();

    oatpp::Object<ExperimentDataReturnDto> inputExperimentDataQuery(const oatpp::Object<ExperimentStartDto>& dto);
    oatpp::Object<EdgeInfosQueryReturnDto> inputEdgeInfosQuery(const oatpp::Object<EdgeInfosQueryDto>& dto);
    oatpp::Object<EdgeInfosPathQueryReturnDto> inputAgentToAgentPathQuery(const oatpp::Object<EdgeInfosPathQueryDto>& dto);
    oatpp::Object<AgentsFormationsDto> inputAgentsFormationsQuery(const oatpp::Object<AgentsFormationsQueryDto> &dto);
    oatpp::Object<FormationsListDto> inputFormationsQuery(const oatpp::Object<FormationQueryDto>& dto);
    oatpp::Object<FormationsAgentsChangeDto> inputFormationsAgentsSet(const oatpp::Object<FormationsAgentsChangeDto>& dto);
    oatpp::Object<FormationAgentsDto> inputFormationsAgentsQuery(const oatpp::Object<FormationQueryDto>& dto);
    oatpp::Object<AgentQueryStatusDto> queryAgentRunningStatus(const oatpp::Object<AgentQueryRunningDto> &dto);
    oatpp::Object<AgentOperateReturnDto> inputAgentOperate(const oatpp::Object<AgentOperateDto> &dto);
    oatpp::Object<AgentRuntimeQueryReturnDto> inputAgentRuntimeQuery(const oatpp::Object<AgentRuntimeQueryDto>& dto);
    oatpp::Object<SeningMediaQueryStatusReturnDto> inputSensingMediaQuery(const oatpp::Object<SeningMediaQueryStatusDto> &dto);
    oatpp::Object<EventsPageQueryReturnDto> inputEventsPageQuery(const oatpp::Object<EventsPageQueryDto> &dto);
    double runningspeed() const;
    void setRunningspeed(double newRunningspeed);
    void setRunningstepinterval(UINT64 step_interval);

    ///////////////////////////////////////////////////////////////////////////////////////////////////////

    void deal_patterndata_to_create_instance(const QString& patterndatasig, const UINT64 &agentid);

    void deal_patterndata_to_create_instance_ex(const QString &patternsig, const UINT64 &agentid, QJsonObject &&usingpatterndata, QJsonObject &&uisngagentdata, const QString &agentkey);


    void deal_transmitDataCallback(const BYTE *pData, UINT32 iLen);

    void deal_timer_driver_func_callback(BaseDataDriver* pBaseDataDriver);

    void deal_step_refresh_event();

    void deal_event_finished_event(const threadpoolutils::E_EVENT_DEAL_LEVEL &e_event_deal_level);

    void set_speed_delay_trigger_event_func_callback(const quint32 &delaytime, const UINT64 &agentid, const double &newspeed, bool bAdd);

    void set_action_delay_trigger_func_callback(const quint32 &delaytime, const iagnt::AgentIdType &agentid, const QString &actionname, bool bAdd);

    void set_dispatch_custom_msgframe_callback(const INT32 &messagecode,
                                               const UINT64 &agentId,
                                               std::vector<std::tuple<UINT32, std::string, std::string>> &&elements);

    void update_timer_freq(const double &speed);

    void remove_repeat_period_events(UINT64 event_id);

    void deal_delay_set_speed_trigger(const UINT64 &event_id, const eventparam::event_param_set_speed *param);
#if 0
    void deal_period_agent_action_manager();
#endif

    void deal_period_agent_action(const eventparam::event_param_action_call* param);

    void deal_period_agent_criterion(const UINT64 &agentid);

    void deal_delay_set_action_trigger(const UINT64 &event_id,const eventparam::event_param_action_call* param);

    void agent_state_update(const UINT64 &agentid, const QString &agentkey, const QString &patterndatasig, const QJsonObject &agentdatajson, const QJsonObject &patternAgentsitemobj, bool bAppend);

    QString get_redis_hub_key();

    void update_agent_locked_status_by_poi(const UINT64 &agentid, bool bLocked);

    UINT32 getRunningItemsNum();

    UINT64 gaeactor_hub_id() const;


    void deal_evaluate_taskflow_finished(const QString &evaluate_content);

    ///////////////////////////////////////////////////////////////////////////////////////////////////////
    void append_debug_postionvar(const ::msg::DebugInfo::E_DEBUG_MESSAGECODE &msgcode, const UINT64 &agentid, ::msg::DebugInfo::msg_Debug_Agent_Pos &&debug_info_elements);
    void append_debug_sensorvar(const ::msg::DebugInfo::E_DEBUG_MESSAGECODE &msgcode, const UINT64 &agentid, msg::DebugInfo::msg_Debug_Agent_sensor &&debug_info_elements);
    void append_debug_var(const ::msg::DebugInfo::E_DEBUG_MESSAGECODE &msgcode, const UINT64 &agentid, ::msg::DebugInfo::msg_Debug_Element_Array &&debug_info_elements);

    void append_debug_action_exec(const UINT64 &agentid, const iagnt::InstagentAxnScript *pInstagentAxnScript, const QString &content=QString());

    void append_debug_agent_detach(const iagnt::AgentIdType &agentid, const iagnt::AgentIdType &parent_agent_id, bool bDetach);
    void append_debug_agentInfo(const iagnt::Instagent * _pAgent);

    void publish_debug_info_var();

    void collect_debugl_ooda_data_callback(const gaeacomm::ConnectionRedis::tagOODAItem &_oodadata);
    bool dispatch_ooda_remove_echo_direct(const gaeacomm::ConnectionRedis::tagOODAItem &_oodadata);

    void trans_custom_info(const ::msg::CustomTransInfo::msg_Agent_Trans_Array *pData);
    ///////////////////////////////////////////////////////////////////////////////////////////////////////
private:
    DriverPool(QObject *parent = nullptr);

    BaseDataDriver* findTargetDriver(UINT64 id);
    bool removeTargetDriver(UINT64 id);
    void deal_eventdata_func_callback(const QByteArray& by);
    void publish_step_update_channels();
    void release_step_after_refresh_event();

    ///////////////////////////////////////////////////////////////////////////////////////////////////////
    void deal_event_process( const tagEventDealItem &eventdata);
    void deal_event_callback(tagEventProcessItem&& eventdata);
    void deal_http_event_callback( const tagEventHttpInputItem &eventdata);
    void deal_heartbeat_event_callback( const tagEventHeartBeatItem &eventdata);
    void deal_commstacksendframe_event_callback( const tagEventCommStackSendFrameItem &eventdata);
    void deal_custom_msgframe_event_callback( const tagEventCostomMsgFrameItem &eventdata);
    void deal_ecal_frame_event_callback( const tagEventEcalFrameItem &eventdata);

    void deal_patterncreateinstance_event_callback( const tagEventPatternCreateInstanceItem &eventdata);

    ///////////////////////////////////////////////////////////////////////////////////////////////////////

    void record_event_to_sence(const E_EVENT_MODE& eventType, const EVENT_KEY_TYPE &eventtitle, const BaseDataDriver::E_ULID_TYPE& entityulidType);

    ///////////////////////////////////////////////////////////////////////////////////////////////////////
    BaseDataDriver* get_driver_by_agent_id(UINT64 instagent_id);
    BaseDataDriver* get_driver_by_agent_idstr(const QString& agentIdRcv);
    BaseDataDriver* get_driver_by_agent_type(BaseDataDriver::E_AGENT_TYPE instagent_type);
    BaseDataDriver* get_driver_by_agent_id_type(UINT64 instagent_id,BaseDataDriver::E_AGENT_TYPE instagent_type);

    void remove_kernelaos();
    void removedataDriversMap(const QString& idstr);
    void removeagentruntimeDrivers(BaseDataDriver *pBaseDataDriver, const UINT64& id);
    void removeSlot(BaseDataDriver::E_DRIVER_TYPE drivertype);
    ///////////////////////////////////////////////////////////////////////////////////////////////////////


    void trigger_input_cachedata_to_deal(E_DATA_TYPE eDataType,bool bFinished);

    void append_http_data_input_to_deal_to_cache(E_DATA_TYPE eDataType, QJsonObject && obj, UINT64 &&agentid, std::string&& jsonstr);

    void append_http_data_input_to_deal(E_DATA_TYPE eDataType, QJsonObject && obj,UINT64 &&agentid, std::string&& jsonstr);
    bool cache_latest_actioncmd(QJsonObject && obj, UINT64 agentid, std::string&& jsonstr);
    UINT64 resolve_http_actioncmd_agent_id(const QJsonObject &obj, const UINT64 &agentid) const;
    bool try_begin_http_actioncmd_latest(const UINT64 &agentid);
    UINT64 process_http_actioncmd_latest_for_agent_inline(const UINT64 &agentid);
    bool fetch_http_actioncmd_latest(const UINT64 &agentid, tagEventHttpInputItem &eventdata);
    void finish_http_actioncmd_latest(const UINT64 &agentid);
    void http_data_input_slot(E_DATA_TYPE eDataType, const QJsonObject & obj, UINT64 agentid,const std::string& jsonstr);
    void deal_agent_data(const QJsonObject & obj);
    void deal_agent_runtimestyle_data_prepare(const QJsonObject & obj);
    void deal_agent_experimentconfig(const QJsonObject & obj, const std::string &jsonstr);
    void deal_agent_experimentconfig_start(const QJsonObject & obj, const std::string &jsonstr);
    void deal_agent_doctrinesconfig(const QJsonObject & obj, const std::string &jsonstr);    
    void deal_agent_formations(const QJsonObject & obj, const std::string &jsonstr);
    void deal_agent_runtimestyle_data_patterndatasig(const QString& patterndatasig, UINT64 agentid);
    void deal_agent_runningspeed(const QJsonObject & obj);
    void deal_agent_process_ctrl(const QJsonObject &obj);
    void deal_agent_stepinterval_ctrl(const QJsonObject &obj);
    void deal_agent_poicmd(const QJsonObject & obj);
    void deal_agent_action(const QJsonObject & obj);
    void deal_agent_switchtrans(const QJsonObject & obj);
    void deal_agent_selectranstarget(const QJsonObject & obj);
    void deal_ScenarioLifecycleCtrls(const rapidjson::Value &scenarioLifecycleCtrls);
    void deal_timelines_info(const patternDataInfo& ptr_patternInfo);
    void deal_agent_experiment_start();
    void deal_agent_experiment_append_to_run();
    void deal_agent_sensingmeida_info(const QJsonObject & obj);
    void deal_agent_update_script_content(const QJsonObject& obj);

    void deal_sendBinaryData(const BYTE *pOrignaldata, const UINT32 &iOrignallen);

    void deal_agent_action_cmd(const QString & result);
    void deal_action_ooda(iagnt::Instagent *agent, const iagnt::InstagentAxnScript * axn);

    ///////////////////////////////////////////////////////////////////////////////////////////////////////

    void slot_comm_sent_string_params(const QString& agentIdSnd,
                                     const QString& agentIdRcv,
                                     const QString& topic,
                                     const QString& subtopic,
                                     const QString& params);

    void slot_comm_sent_double_params(const QString& agentIdSnd,
                                     const QString& agentIdRcv,
                                     const QString& topic,
                                     const QString& subtopic,
                                     const double& params);

    void slot_comm_sent_position_params(const QString& agentIdSnd,
                                       const QString& agentIdRcv,
                                       const QString& topic,
                                       const QString& subtopic,
                                       const double& x,
                                       const double& y,
                                       const double& z,
                                       const double &sim_timestamp);

    void slot_comm_sent_location_params(const QString& agentIdSnd,
                                       const QString& agentIdRcv,
                                       const QString& topic,
                                       const QString& subtopic,
                                       const double& lon,
                                       const double& lat,
                                       const double& hgt,
                                       const int& ref,
                                       const double& sim_timestamp);

    void slot_comm_stack_sent_frame_params(const QString& agentIdSnd,
                                           const QString& agentIdRcv,
                                           const QString& cmmstkUsage,
                                           const QString& engineKeyedName,
                                           const QString& frameHexTxt,
                                           const uint64_t &i_frame_timestamp,
                                           const float &ber,
                                           const float &fer);

    void set_comm_stack_sent_frame(const msg::CommStackFrameElement::msg_CommStackFrameElement_Array *pdata);
    void deal_targetinfo_remove_callback(const gaeacomm::TargetInformationBase_ex &targetinfo);


    ///////////////////////////////////////////////////////////////////////////////////////////////////////

    void trigger_smd_update_by_ooda_callback(const UINT64& agentaid, const UINT64& agentbid, const BaseDataDriver::tagEventItem &eventItem);
    void appendRunningItemInfoSlot(const UINT64 &agentid, const UINT64 &id, const UINT64 &sensingmedia_modsig_id, const BaseDataDriver::E_ULID_TYPE &type, BaseDataDriver* pBaseDataDriver, bool bValid);
    void updateSensingmediaItemInfoSlot(const UINT64 &agentid, const UINT64 &sensingmediaid, ifldmd::InstSensingMedia * &smd, const QString &iffcode, const QStringList &_clusterCodes, bool bAppend);

    void removeRunningItemInfoSlot(const UINT64 &agentid,const UINT64 &id, const UINT64 &sensingmedia_modsig_id,const ifldmd::WAVE_PTY_USAGE_TYPE& sensingmedia_usage_type);

    void register_action_repeat_period_event(BaseDataDriver *pAgentDataDriver, const QString &runningnote);
    void register_criterion_repeat_period_event(const UINT64& agentid, const UINT64 &_eventId);

    bool getRunningItemInfo(const UINT64& agentid, const TYPE_ULID& sensingmediaid, BaseDataDriver::E_ULID_TYPE &type, BaseDataDriver*& pBaseDataDriver, bool bFindSensor);

    void eventdriver_callback(eventparam::event_param_base* pParam, const UINT64 &event_id, const E_EVENT_TYPE_ID& eventtype);

    void deal_event_trigger(const eventparam::event_param_tirgger_runtime* param);
    void deal_event_trigger_ex(const eventparam::event_param_ptr_obj *paramptr);

    void deal_agent_poi_res_status(const TYPE_ULID& sensorulid, const TYPE_ULID& entityulid, const TYPE_ULID& sensingmediaid, E_EVENT_MODE eventType, BaseDataDriver::E_ULID_TYPE entityulidType, const double &sim_timestamp, BaseDataDriver* entitydriverptr);

    bool deal_event_filter(const TYPE_ULID& sensorulid, const TYPE_ULID& entityulid, const TYPE_ULID& sensingmediaid, E_EVENT_MODE eventType, const EVENT_INFO &eventinfo, QString* filter_reason = nullptr);
    bool try_complete_finished_step_batch();

    void deal_sync_agent_changed_data();
    void deal_sync_agent_sensing_changed_data();
    void deal_sync_agent_info_data();

    void deal_sync_data_return_callback(const COMM_CHANNEL_INFO &channelinfo, const std::string &pdata);

    void append_debug_info_item(::msg::DebugInfo::msg_Debug_Info&& _debug_info);

    void send_custom_cmd_process_by_ecal(const QString &infotype, const QString &dst,const QString& content);
private:
    GaeactorHubInstance *m_pGaeactorHubManager;
    UINT64 m_step_event_id;
    TransTool *m_pTransTool;
    QReadWriteLock m_agentdataDrivers_mutex;
    std::unordered_map<QString, std::unordered_map<UINT64,BaseDataDriver*>> m_agentDataDrivers;

    QReadWriteLock m_agentDrivers_mutex;
    std::list<BaseDataDriver*> m_agentDrivers;
    QReadWriteLock m_dataDriversMap_mutex;
    std::unordered_map<QString, BaseDataDriver*> m_dataDriversMap;

    QReadWriteLock m_agentruntimeDrivers_mutex;
    std::unordered_map<QString, std::unordered_map<UINT64, BaseDataDriver*>> m_agentruntimeDrivers;
    QReadWriteLock m_runningitems_mutex;
    std::unordered_map<UINT64,std::unordered_map<UINT64, std::tuple<BaseDataDriver::E_ULID_TYPE, BaseDataDriver*,bool>>> m_runningitems;

    // Code Anchor: 0GNU6nFIav
#if 0
    eventutils::GaeactorHubEventDriver *m_peventDriver;
#else
    eventutils::GaeactorHubUVEventDriver *m_peventDriver;
#endif

    // Code Anchor: d3ZxlllkxT
    eventutils::GaeactorHubUVEventDriver *m_pStepEventDriver;

    std::shared_ptr<oatpp::parser::json::mapping::ObjectMapper> m_jsonmapper;

    AgentRuntimeData m_patternRuntimedatas;
    std::unordered_map<QString, tagExperimentConfig> m_ExperimentConfigs;

    std::string m_doeConfigSig;
    std::string m_doeInstSignature;


    std::map<TIMESTAMP_TYPE,std::unordered_map<UINT64, tagTimelineitem>> m_events;

    threadpoolutils::DriverPoolStepProcessor<BaseDataDriver>* m_pStepProcessor;
    threadpoolutils::ThreadPoolProcessor<tagEventProcessItem>* m_p_action_event_processor;
    threadpoolutils::ThreadPoolProcessor<tagEventHttpInputItem>* m_p_http_event_processor;
    threadpoolutils::ThreadPoolProcessor<tagEventHeartBeatItem>* m_p_heartbeat_event_processor;
    threadpoolutils::ThreadPoolProcessor<tagEventCommStackSendFrameItem>* m_p_commstacksendframe_processor;


    threadpoolutils::ThreadPoolProcessor<tagEventEcalFrameItem>* m_ecal_frame_processor;
    threadpoolutils::ThreadPoolProcessor<tagEventCostomMsgFrameItem>* m_custom_msgframe_processor;

    threadpoolutils::ThreadPoolProcessor<tagEventPatternCreateInstanceItem>* m_p_patterncreateinstance_processor;
#ifndef USING_GENERATE_EVENTS_ONLY_BY_TRIGGER_REFRESH_MANAUAL
    threadpoolutils::DriverPoolSecondaryEventProcessor<tagEventDealItem>* m_generate_secondary_event_processor;
#endif
    threadpoolutils::DriverPoolEventProcessor<tagEventDealItem> *m_deal_event_processor;


    UINT64 m_gaeactor_hub_id;
    QReadWriteLock m_agentsensingmedias_mutex;
    std::unordered_map<QPair<UINT64,UINT64>,std::tuple<bool,std::map<INT32, bool>>> m_agentsensingmedias;
#if 0
    QReadWriteLock m_agent_action_period_events_mutex;
    std::unordered_map<UINT64, eventparam::event_param_action_call *> m_agent_action_period_events;
#endif

    QReadWriteLock m_attach_relations_mutex;
    //子级--->父级的对应关系
    std::unordered_map<UINT64,UINT64> m_agentChildAttachParentRelations;
    //父级--->子级的对应关系
    std::unordered_map<UINT64,std::unordered_map<UINT64,bool>> m_agentParentAttachChildRelations;

    std::atomic_bool m_is_experiment_running;

    QReadWriteLock m_doctrines_mutex;
    tagDdoctrines m_doctrines;

    tagScenarioLifecycleCtrls m_ScenarioLifecycleCtrls;
    iagnt::ScenarioLifecycleCtrlsScript * m_enteringCriterions;
    iagnt::ScenarioLifecycleCtrlsScript * m_exitingCriterions;

    QReadWriteLock m_criterions_eventids_mutex;
    std::unordered_map<UINT64, UINT64> m_criterions_eventids;

    QReadWriteLock m_agent_changed_sync_data_mutex;
    ::msg::ProcessTransInfo::msg_Agent_Changed_array m_agent_changed_sync_data;

    QReadWriteLock m_agent_sensing_changed_sync_data_mutex;
    ::msg::ProcessTransInfo::msg_Agent_Sensing_Changed_array m_agent_sensing_changed_sync_data;

    QReadWriteLock m_agent_changed_sync_status_mutex;
    std::unordered_map<QString,UINT32> m_agent_changed_sync_status;
    QReadWriteLock m_agent_sensing_changed_sync_status_mutex;
    std::unordered_map<QString,UINT32> m_agent_sensing_changed_sync_status;

    COMM_CHANNEL_INFO m_publish_channel_debug_info;

    COMM_CHANNEL_INFO m_subscribe_channel_agent_sensing_update_cluster_recv;
    COMM_CHANNEL_INFO m_subscribe_channel_agent_update_cluster_recv;

    COMM_CHANNEL_INFO m_publish_channel_custom_cmd_info;

    QReadWriteLock m_debug_infos_mutex;
    uint64_t m_debug_info_item_index = 0;
    uint64_t m_debug_infos_index = 0;
    ::msg::DebugInfo::msg_Debug_Info_Array m_debug_infos;


    moodycamel::ConcurrentQueue<tagEventDealItem> m_event_generate_direct_queues;

    bool m_deal_evaluate_taskflow_finished = false;
    QString m_evaluate_content="";

    std::set<QString> m_runningpatterndata;

    UINT64 m_lowfber_normal_comm = 0;
    UINT64 m_highfber_error_comm = 0;

    double m_dectecprecision = 0;
    double m_resolutionratio = 0;

#ifdef USING_RECIVE_DATA_CACHE_DEAL_DATA_ORDER
    std::unordered_map<E_DATA_TYPE,std::vector<std::tuple<QJsonObject, UINT64, std::string>>> m_data_cache_order;
#endif

    QMutex m_http_actioncmd_latest_mutex;
    std::unordered_map<UINT64, tagEventHttpInputItem> m_http_actioncmd_latest_by_agent;
    std::unordered_set<UINT64> m_http_actioncmd_pending_agents;
    std::atomic_uint64_t m_http_actioncmd_input_count = 0;
    std::atomic_uint64_t m_http_actioncmd_overwrite_count = 0;
    std::atomic_uint64_t m_http_actioncmd_processed_count = 0;
    std::atomic_uint64_t m_http_actioncmd_seq_gen = 0;
    std::atomic_uint64_t m_http_actioncmd_last_input_ts_ms = 0;
    std::atomic_uint64_t m_http_actioncmd_last_processed_ts_ms = 0;
    std::atomic_uint64_t m_http_actioncmd_metrics_begin_ts_ms = 0;

    std::atomic_bool m_process_ctrl_busy = false;
    std::atomic_uint64_t m_runtime_control_generation = 1;
    std::atomic_uint64_t m_step_dispatch_runtime_control_generation = 1;
    std::atomic_uint64_t m_step_unfinished_since_ms = 0;
    std::atomic_uint64_t m_step_unfinished_last_log_ms = 0;
    std::atomic_uint64_t m_step_unfinished_recover_count = 0;
};
}
#endif // DRIVERPOOL_H
