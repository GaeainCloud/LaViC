#ifndef AGENTDATADRIVER_H
#define AGENTDATADRIVER_H
#include <QObject>
#include "basedatadriver.h"
#include <QJsonArray>
#include <QJsonObject>
#include <QReadWriteLock>
#include <queue>
#include <unordered_set>
#include "InstFieldMediaGlobals.h"

#include "Instagent.h"
#include "transmittool.h"
#include "eventdriverparamdefine.h"

namespace iagnt {
class Instagent;
class ScenarioLifecycleCtrlsScript;
};


namespace VariablesSpace {
    class AgentHandleProcessor;
    
};

typedef std::function<void (const UINT64 &,const UINT64 &, const UINT64 &,const BaseDataDriver::E_ULID_TYPE &, BaseDataDriver *,bool)> append_runningiteminfo_func_callback;
typedef std::function<void (const UINT64 &,const UINT64 &, ifldmd::InstSensingMedia * &,const QString& ,const QStringList& , bool)> update_sensingmedia_func_callback;
typedef std::function<void (const UINT64 &,const UINT64 &, const UINT64 &,const ifldmd::WAVE_PTY_USAGE_TYPE&)> clear_runningiteminfo_func_callback;
typedef std::function<void (const UINT64 &,const UINT64 &, const BaseDataDriver::tagEventItem &)> deal_trigger_smd_update_by_ooda_callback;


struct tagSensingMediaInfo
{
    ifldmd::FieldMediaIndexType m_fieldid;
    QString m_fieldkey;
    ifldmd::SensingMediaIdType m_sensingmediaid;
    ifldmd::WAVE_PTY_USAGE_TYPE m_usageType;
};

class AgentDataDriver:public BaseDataDriver
{
    Q_OBJECT
public:

    AgentDataDriver(iagnt::AgentIdType _id, const QString &agentkey,const QJsonObject& pagentjson, TransTool *pTransTool, QObject *parent = nullptr);
    virtual ~AgentDataDriver();


    iagnt::Instagent * get_agent();
    void initDriver();
    virtual void eventDataDealCallback(const EVENT_KEY_TYPE &eventtitle,
                                       const tagEventItem &tagEventItm) override;

    void initAgentData(QJsonObject &&jsonobj);
    void initPatternData(QJsonObject &&jsonobj);
    bool initAction(const QJsonObject &jsonobj);

    void init_enteringcriterions(const std::list<tagCriterions::tagCriterionsExpr* >& agent_enteringcriterions);
    void init_exitingcriterions(const std::list<tagCriterions::tagCriterionsExpr* >& agent_exitingcriterions);

    std::unordered_map<QString, bool> get_enteringcriterionKeywords_status() const;
    std::unordered_map<QString, bool> get_exitingcriterionKeywords_status() const;

    void deal_criterions();
    void append_actions_id(const UINT64 &actionid,const UINT64 &eventid);

    bool is_action_valid(const UINT64 &actionid);

    virtual quint64 get_instagent_id() const override;
    void timer_driver(const double& dt,
                      const uint64_t &heartbeat_one_second_sim_step_second,
                      const UINT32 &step_interval);

    bool bValid() const;

    const QJsonObject& agentDataObj() const;

    const QJsonObject& patternDataObj() const;

    std::unordered_map<uint64_t, tagSensingMediaInfo> getSeningMediaId();

    virtual bool is_need_step() override;

    QString getPoiKey(uint64_t poiid);
    QString getPoiKeyWord(uint64_t poiid);

    virtual void slot_comm_sent_string_params(const QString& agentIdSnd,
                                              const QString& agentIdRcv,
                                              const QString& topic,
                                              const QString& subtopic,
                                              const QString& params) override;

    virtual void slot_comm_sent_double_params(const QString& agentIdSnd,
                                              const QString& agentIdRcv,
                                              const QString& topic,
                                              const QString& subtopic,
                                              const double& params) override;

    virtual void slot_comm_sent_position_params(const QString& agentIdSnd,
                                                const QString& agentIdRcv,
                                                const QString& topic,
                                                const QString& subtopic,
                                                const double& x,
                                                const double& y,
                                                const double& z,
                                                const double& sim_timestamp) override;

    virtual void slot_comm_sent_location_params(const QString& agentIdSnd,
                                                const QString& agentIdRcv,
                                                const QString& topic,
                                                const QString& subtopic,
                                                const double& lon,
                                                const double& lat,
                                                const double& hgt,
                                                const int& ref,
                                                const double& sim_timestamp) override;

    virtual void slot_comm_stack_sent_frame_params(const QString& agentIdSnd,
                                                   const QString& agentIdRcv,
                                                   const QString& cmmstkUsage,
                                                   const QString& engineKeyedName,
                                                   const QString& frameHexTxt,
                                                   const uint64_t &i_frame_timestamp) override;


    virtual QString agentkey() const override;
    virtual void setagentkey(const QString &agentkey) override;

    virtual QString iffcode() const override;
    virtual void setIffcode(const QString &newIffcode) override;

    virtual QStringList clusterCodesjsa() const override;
    virtual void setClusterCodesjsa(const QStringList &newClusterCodesjsa) override;

    virtual QString agentLabel() const override;
    virtual void setagentLabel(const QString &agentLabel) override;

    UINT64 getPoiEventEntityId(const QString &poiname);

    void record_event_to_sence(const E_EVENT_MODE& eventType, const EVENT_KEY_TYPE &eventtitle, const BaseDataDriver::E_ULID_TYPE& entityulidType);

    void deal_record_event_conflicts();

    void deal_agent_poi_res_status(const TYPE_ULID &sensorulid, const TYPE_ULID& entityulid, const TYPE_ULID &sensingmediaid, E_EVENT_MODE eventType, const double &sim_timestamp);

    void deal_agent_sensingmedia_sleep(const TYPE_ULID &sensorulid, const TYPE_ULID &sensingmediaid,ifldmd::SensingMediaIdType ismd);
    bool is_agent_sensingmedia_close_stop(const TYPE_ULID &sensorulid, const TYPE_ULID &sensingmediaid,ifldmd::SensingMediaIdType ismd);
    std::list<UINT64> get_locked_poi_res_by_agent(const QPair<TYPE_ULID, TYPE_ULID> &agentid_pair);

    void trigger_smd_update_by_ooda(const UINT64& agentaid, const UINT64& agentbid, const BaseDataDriver::tagEventItem &eventItem);
    void deal_trigger_smd_update_by_ooda(const BaseDataDriver::tagEventItem &eventItem);
    bool generate_echo_event_remove_for_targetinfo(const ifldmd::SensingMediaIdType &sensingmedia_modsig_id,
                                                   const UINT64 &source_agent_id,
                                                   const UINT64 &fusion_hash);

    void collect_debug_ooda_info(iagnt::Instagent * agent);

    void deal_agent_sensingmeida_info(const UINT64 &agentId, const UINT64 &sensingmediaId, const INT32 &requestRes);

    ifldmd::InstSensingMedia * getSensingMedia(const UINT64 &sensingmediaId);


    void get_script_content(const QJsonObject& obj,std::vector<std::string>& validexpressions, bool& scriptActivated);
    void deal_agent_update_script_content(const QJsonObject& obj);
private:
    void clearInvalidSensingMedia();

public:
    void set_trigger_smd_update_by_ooda_callback(deal_trigger_smd_update_by_ooda_callback _deal_trigger_smd_update_by_ooda_callback);
    void set_append_runningiteminfo_func_callback(append_runningiteminfo_func_callback _append_runningiteminfo_func_callback);
    void set_update_sensingmedia_func_callback(update_sensingmedia_func_callback _update_sensingmedia_func_callback);
    void set_clear_runningiteminfo_func_callback(clear_runningiteminfo_func_callback _clear_runningiteminfo_func_callback);

    ///////////////////////////////////////////////////////////////////////////////////////////////////////
    void debug_userdefvar_update_trigger_callback(const QString &var_name);
    void debug_action_exec_trigger_callback(const UINT64 &agentid, const iagnt::InstagentAxnScript *pInstagentAxnScript);

    ///////////////////////////////////////////////////////////////////////////////////////////////////////
    E_AGENT_TYPE eagentType() const;

    void add_delay_trigger_eventid(const UINT64 &eventid);
    void remove_delay_trigger_eventid(const UINT64 &eventid);
    void clear_delay_trigger_eventids();
    std::list<UINT64> delay_trigger_eventids() const;


    UINT64 event_step_id() const;
    bool is_locked_by_poi() const;
    void set_locked_by_poi(bool newLocked_by_poi);
    bool has_pending_http_actioncmd() const;
    void mark_http_actioncmd_latest_seq(UINT64 seq);
    void mark_http_actioncmd_processed_seq(UINT64 seq);

    double running_dt();
    void setRunning_dt(double newRunning_dt);

    UINT32 ncycles();
    void setNcycles(UINT32 newNcycles);
    void setDefaultNcycles(UINT32 newNcycles);
    void setRunning_dt_defalut(bool bdefalut);
    void setNcycles_deaflut(bool bdefalut);

private:
    append_runningiteminfo_func_callback m_append_runningiteminfo_func_callback;
    update_sensingmedia_func_callback m_update_sensingmedia_func_callback;
    clear_runningiteminfo_func_callback m_clear_runningiteminfo_func_callback;
    deal_trigger_smd_update_by_ooda_callback m_deal_trigger_smd_update_by_ooda_callback;
    void remove_repeat_period_action_events();

    bool is_update_evenet_deal(const tagEventItem &eventItem, const double &_starttimestampdiff);

    bool is_agent_relation_info_exist(const UINT64& _sensorid, const UINT64& _entityid, const UINT64& _sensingmediaid, const msg::AgentRelationInfo::E_RELATIONTYPE &relationType);
    void update_agent_relation_info(const UINT64& _sensorid, const UINT64& _entityid, const UINT64& _sensingmediaid, const msg::AgentRelationInfo::E_RELATIONTYPE &relationType, const msg::AgentRelationInfo::E_REFRESHTYPE &_eventType);

    void clear_agent_relation_info();

protected:

    void set_speed_delay_trigger_event_func_callback(const quint32& delaytime, const iagnt::AgentIdType &agentid, const  double& newspeed, bool bAdd);

    void set_action_delay_trigger_func_callback(const quint32& delaytime, const iagnt::AgentIdType& agentid, const QString& actionname, bool bAdd);

    void set_dispatch_custom_msgframe_callback(const INT32 &messagecode, const UINT64 &agentId, std::vector<std::tuple<UINT32, std::string, std::string>> &&elements);
    void set_agent_lifespan_clear_func_callback();

    void set_agent_detach_func_callback(const iagnt::AgentIdType& agentid, const iagnt::AgentIdType& parent_agent_id, bool bDetach);

    void navigate_target_update_callback(const iagnt::AgentIdType& agentid,
                                         const double &lon,
                                         const double &lat,
                                         const double &hgt,
                                         const int &ref,
                                         const double &sim_timestamp);



    void deal_event_call_back_slot(const tagEventItem &eventItem);

    void intagent_smds_modify_slot_call_by_instagent(iagnt::Instagent *agent);
    void deal_sense_update_immediately_func_callback(iagnt::Instagent *agent, const ifldmd::SensingMediaIdType &sensingmedia_modsig_id);
private:
    void trigger_intagent_smds_modify_slot_call_by_instagent();
    void trigger_deal_sense_update_immediately_func_callback(const BaseDataDriver::tagEventItem &eventItem);
    int trigger_direct_echo_for_detection_event(const BaseDataDriver::tagEventItem &eventItem);
    void deal_sense_update_immediately(const tagEventItem &eventItem, const ifldmd::SensingMediaIdType &sensingmedia_modsig_id);
    bool generate_echo_event_remove(const ifldmd::SensingMediaIdType &sensingmedia_modsig_id,
                                    ifldmd::InstSensingMedia *smd,
                                    const QString &remove_path,
                                    bool mark_removed_tombstone,
                                    bool publish_field_clear);
    int clear_associated_echo_generated_sensingmedia(const BaseDataDriver::tagEventItem &eventItem,
                                                     const ifldmd::SensingMediaIdType &source_smd_ulid,
                                                     const ifldmd::SensingMediaIdType &source_modsig_id,
                                                     const QString &remove_path);
    bool is_echosense_smd_removed(const TYPE_ULID &sensingmedia_ulid,
                                  const TYPE_ULID &target_entity_id);
    void erase_pending_immediate_sensingmedia(const ifldmd::SensingMediaIdType &sensingmedia_modsig_id);
    void generate_echo_event_remove(const ifldmd::SensingMediaIdType &sensingmedia_modsig_id, const ifldmd::InstSensingMedia *smd);
    bool clear_echo_sensingmedia_output_by_source_sensor(const TYPE_ULID &source_sensor_id,
                                                         const QString &reason,
                                                         const double &current_sim_timestamp);
    bool cache_echo_sensingmedia_event_for_direct_remove(const BaseDataDriver::tagEventItem &eventItem);
    bool is_echo_sensingmedia_output_stale(const ifldmd::SensingMediaIdType &sensingmedia_instagentid_map_ulid,
                                           const double &current_sim_timestamp,
                                           const bool &clear_when_missing,
                                           double &latest_event_sim_timestamp,
                                           size_t &event_count,
                                           bool &already_suppressed);
    bool clear_echo_sensingmedia_output(const ifldmd::SensingMediaIdType &sensingmedia_modsig_id,
                                        ifldmd::InstSensingMedia *smd,
                                        const double &lat,
                                        const double &lon,
                                        const QString &reason,
                                        const double &current_sim_timestamp,
                                        const double &latest_event_sim_timestamp,
                                        const size_t &event_count);
    bool clear_echo_sensingmedia_output_from_cache(const ifldmd::SensingMediaIdType &sensingmedia_instagentid_map_ulid,
                                                   const BaseDataDriver::tagEventItem &eventItem,
                                                   const QString &reason,
                                                   const double &current_sim_timestamp,
                                                   const double &latest_event_sim_timestamp,
                                                   const size_t &event_count);
    size_t generate_echo_event_remove_from_cache(const ifldmd::SensingMediaIdType &sensingmedia_instagentid_map_ulid,
                                                 const transdata_sensorposinfo &_transdata_sensorposinfo,
                                                 const quint8 &extra_output_usage);
    EVENT_KEY_TYPE make_echo_event_key(const ifldmd::SensingMediaIdType &sensingmedia_instagentid_map_ulid,
                                       const BaseDataDriver::tagEventItem &eventItem) const;
    quint8 echo_remove_extra_output_usage(const BaseDataDriver::tagEventItem &eventItem) const;
    void generate_echo_event_remove_for_extra_usage(const BaseDataDriver::tagEventItem &eventItem,
                                                    const transdata_sensorposinfo &_transdata_sensorposinfo,
                                                    const quint8 &extra_output_usage,
                                                    const QString &reason);
    void publish_echo_event_remove_sensing_connection(const BaseDataDriver::tagEventItem &eventItem,
                                                      const transdata_sensorposinfo &_transdata_sensorposinfo,
                                                      const QString &reason);
    void generate_echo_event_dy_event(const BaseDataDriver::tagEventItem &eventItem,
                                      const transdata_sensorposinfo& _transdata_sensorposinfo);
private:
    void clear_();
    void clear_sensingmedia();

    void deal_sence_poi(const double &lon, const double &lat, const double& azimuth, int ref, double speed, double curdist, double sumdist, double fuel, double cost, bool bClear);
    void deal_timer_driver(const double& dt,
                           const uint64_t &heartbeat_one_second_sim_step_second,
                           const UINT32 &step_interval,
                           bool bStep = true);

    enum E_IFF_DEAL_TYPE
    {
        E_IFF_DEAL_TYPE_UNKNOWN,
        E_IFF_DEAL_TYPE_TARGETHANDING_NOTHREAT,
        E_IFF_DEAL_TYPE_TARGETHANDING_THREAT,
        E_IFF_DEAL_TYPE_NOT_TARGETHANDING_NEED_CHECK_IFFCODE,
    };

    E_IFF_DEAL_TYPE deal_iff_agent_threat_status(const QString &agentIdSnd, const double& _lon,
                                      const double& _lat,
                                      const double& _hgt,
                                      const int& _ref,
                                      const double& _sim_timestamp,
                                      const double& _speed,
                                      const double& _roll,
                                      const double& _pitch,
                                      const double& _azimuth);

private:
    TransTool *m_pTransTool;
    iagnt::Instagent * m_pAgent;

    std::atomic_bool m_bAgentValid;
    std::atomic_bool m_bTimerValid;
    QJsonObject m_agentDataObj;
    QJsonObject m_patternDataObj;
    double m_entityRuntime;
    double m_entityRundistance;

    std::unordered_map<uint64_t, uint64_t> m_space_index_map;

    std::unordered_map<uint64_t, tagmodelAbstracted> m_modelAbstracted;

    QReadWriteLock m_pois_mutex;
    std::unordered_map<uint64_t, GeoJsonInfos> m_pois;

    std::unordered_map<uint64_t, PoiResInfos> m_res_pois;
    std::unordered_map<uint64_t, PoiResInfos*> m_res_sub_pois;

    E_AGENT_TYPE m_eagentType;
    int m_timerdrivercount;
    bool m_bNeedSendPOI;

    UINT64 m_starttimestamp;

    std::list<UINT64> m_delay_trigger_eventids;

    UINT64 m_event_step_id;

    bool m_blstCurSpeedZero = false;

    std::unordered_map<TYPE_ULID,modelAbstractedInfo > m_modelAbstractedInfos;

    QReadWriteLock m_conflicts_mutex;
    std::unordered_map<QPair<TYPE_ULID,TYPE_ULID>, E_CONFLICT_TYPE> m_conflicts;


    QReadWriteLock m_event_repeat_period_events_mutex;
    std::unordered_map<UINT64, UINT64> m_event_repeat_period_events;


    QReadWriteLock m_event_remove_update_timestamp_record_mutex;

    std::unordered_map<QPair<TYPE_ULID,TYPE_ULID>, double> m_event_remove_update_timestamp_record;
    std::atomic_bool m_locked_by_poi;
    UINT64 m_agentEntityId;
    double m_agentEntitycost;

    QString m_planeNum;
    QString m_planeType;
    QString m_agentKeyword;

    UINT64 m_running_ncycles_count;

    QReadWriteLock m_ncycles_mutex;
    UINT32 m_ncycles;
    UINT32 m_ncycles_defalut;
    QReadWriteLock m_running_dt_mutex;
    double m_running_dt;
    double m_ncyclerunning_dt;

    std::atomic_bool m_using_ncycles_defalut;
    std::atomic_bool m_using_dt_defalut;
    double m_running_slient_time_gap;
    qint64 m_last_sensingmedia_pipeline_timestamp_ms;

    QReadWriteLock m_agentrelation_mutex;
    std::unordered_map<EVENT_KEY_TYPE, std::unordered_map<::msg::AgentRelationInfo::E_RELATIONTYPE ,::msg::AgentRelationInfo::E_REFRESHTYPE>> m_agentrelation;

    std::unordered_map<UINT64,bool> m_sensingmedias_close_stop;
    iagnt::ScenarioLifecycleCtrlsScript * m_enteringCriterions;
    iagnt::ScenarioLifecycleCtrlsScript * m_exitingCriterions;

    std::atomic_bool m_bTrigger_intagent_smds_modify;

    std::atomic_bool m_bdeal_sense_update_immediately;
    void *m_bdeal_sense_update_immediately_sensingmedia_ids_ptr;
    std::atomic_uint64_t m_http_actioncmd_latest_seq = 0;
    std::atomic_uint64_t m_http_actioncmd_processed_seq = 0;
    std::atomic_uint64_t m_active_step_runtime_control_generation = 0;


    QReadWriteLock m_echosenseevent_mutex;
    std::unordered_map<EVENT_KEY_TYPE, BaseDataDriver::tagEventItem> m_echosenseevents;
    struct EchosenseRemoveTombstone
    {
        double observation_sim_time = 0.0;
        TIMESTAMP_TYPE event_timestamp = 0;
    };
    std::unordered_map<TYPE_ULID, EchosenseRemoveTombstone> m_removed_echosense_smds;
    std::unordered_map<TYPE_ULID, std::unordered_map<TYPE_ULID, EchosenseRemoveTombstone>> m_removed_echosense_targets;
    std::unordered_set<ifldmd::SensingMediaIdType> m_suppressed_echosense_smds;


    std::shared_ptr<VariablesSpace::AgentHandleProcessor> m_pAgentHandleProcessor;
    


};
#endif // AGENTDATADRIVER_H
