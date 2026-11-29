#pragma execution_character_set("utf-8")
#include "tbb/concurrent_hash_map.h"
#include "tbb/blocked_range.h"
#include "tbb/parallel_for.h"
#include "agentdatadriver.h"
#include "transmittool.h"
#include "InstFieldMedia.h"
#include "InstSensingMedia.h"
#include "GengineCommon.h"
#include "AosKernelCommon.h"
#include "InstagentGlobals.h"
#include "../configmanager.h"
#include "LocationHelper.h"

#include "httpserver/dto/AgentDto.hpp"
#include "InstagentPool.h"
#include "easy/profiler.h"
#include "loghelper.h"
#include "src/OriginalDateTime.h"
#include "PointOfInterest.h"
#include "driverpool.h"
#include "./src/OriginalDateTime.h"

#include "InstagentVariablePool.h"
#include "InstagentVariable.h"

#include "ConnectionGraph.h"
#include "redismanager.h"
#include "runningmodeconfig.h"
#include "InstagentScript/ScenarioLifecycleCtrlsScript.h"
#include "InstSensingMediaSettingsBase.h"
#include "InstagentCommon.h"

#include "GaeaComm.h"
#include "CommStackReceiver.h"

#include "DynamicsBase.h"
#include "./proto/protoc/DebugInfo.pb.h"
#include "InstagentWaypointPack.h"

#include "InstagentScript/InstagentAxnScript.h"
#include "InstagentScript/InstagentScriptBase.h"

#include "FreqHoppingBase.h"
#include "GainGraphBase.h"
#include "PropagatorBase.h"
#include "InstagentUtilities.h"
#include "script/AgentHandle.h"

#include "LocationHelper.h"
#include "gaeactor_processor_interface.h"
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMutex>
#include <QTextStream>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <string>
#include <unistd.h>
//#define GENERATE_SAPCE
#define SHOW_MODELABSTRACTED
// ECHOSENSE coverage must refresh during agent steps; otherwise moving
// directional sensors can keep stale H3 coverage in the environment engine.
// #define DISABLE_STEP_REFRESH_ECHOSENCE

#define SENSING_MEDIA_UNCHANGE_UPDATE_INTERVAL (1500)

namespace {
constexpr const char* kPx4CtbrDynamicsClassName = "iagnt_dynamics_px4_ctbr";
#ifndef LAVIC_OODA_CHAIN_LOG_COMPILED
#define LAVIC_OODA_CHAIN_LOG_COMPILED 0
#endif

#if LAVIC_OODA_CHAIN_LOG_COMPILED
#define LAVIC_GAEA841_TRACE_STREAM std::cout
#else
#define LAVIC_GAEA841_TRACE_STREAM if(false) std::cout
#endif

bool lavic_env_enabled(const char* name)
{
    const char* value = std::getenv(name);
    return value && value[0] != '\0' && !(value[0] == '0' && value[1] == '\0');
}

bool lavic_runtime_step_trace_log_enabled()
{
    return lavic_env_enabled("LAVIC_RUNTIME_STEP_TRACE_LOG");
}

bool lavic_ooda_chain_log_enabled()
{
    if(!LAVIC_OODA_CHAIN_LOG_COMPILED)
    {
        return false;
    }
    const char* disabled = std::getenv("LAVIC_OODA_CHAIN_DISABLED");
    if(disabled && disabled[0] != '\0' && !(disabled[0] == '0' && disabled[1] == '\0'))
    {
        return false;
    }
    return lavic_env_enabled("LAVIC_OODA_CHAIN_FILE_LOG")
        || lavic_env_enabled("LAVIC_DEBUG_OODA_CHAIN")
        || lavic_env_enabled("LAVIC_DEBUG_COVERAGE_ECHO");
}

QString lavic_ooda_chain_log_path()
{
    const char* configured = std::getenv("LAVIC_OODA_CHAIN_LOG_FILE");
    if(configured && configured[0] != '\0')
    {
        return QString::fromLocal8Bit(configured);
    }
    const char* log_dir = std::getenv("GAEACTOR_LOG_DIR");
    if(log_dir && log_dir[0] != '\0')
    {
        return QDir(QString::fromLocal8Bit(log_dir)).filePath(QStringLiteral("lavic_ooda_chain.log"));
    }
    return QStringLiteral("lavic_ooda_chain.log");
}

void append_lavic_ooda_chain_log(const QString& stage, const QString& detail)
{
    if(!lavic_ooda_chain_log_enabled())
    {
        return;
    }

    static QMutex log_mutex;
    QMutexLocker locker(&log_mutex);

    const QString path = lavic_ooda_chain_log_path();
    const QFileInfo file_info(path);
    if(!file_info.absolutePath().isEmpty())
    {
        QDir().mkpath(file_info.absolutePath());
    }

    QFile file(path);
    if(!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
    {
        return;
    }

    QTextStream stream(&file);
    const qint64 now_ms = QDateTime::currentMSecsSinceEpoch();
    stream << now_ms
           << " pid=" << static_cast<qulonglong>(getpid())
           << " [lavic_ooda_chain] stage=" << stage
           << " " << detail
           << " utc_ms=" << now_ms << "\n";
    if(lavic_env_enabled("LAVIC_OODA_CHAIN_FLUSH_EACH_LINE"))
    {
        stream.flush();
        file.flush();
    }
}

class ScopedOodaChainEventLog
{
public:
    ScopedOodaChainEventLog(bool enabled, const QString& stage, const QString& detail)
        : m_enabled(enabled)
        , m_stage(stage)
        , m_detail(detail)
        , m_begin_ms(QDateTime::currentMSecsSinceEpoch())
    {
        if(m_enabled)
        {
            append_lavic_ooda_chain_log(m_stage + QStringLiteral("_begin"), m_detail);
        }
    }

    ~ScopedOodaChainEventLog()
    {
        if(m_enabled)
        {
            append_lavic_ooda_chain_log(m_stage + QStringLiteral("_end"),
                                        QStringLiteral("%1 cost_ms=%2")
                                            .arg(m_detail)
                                            .arg(QDateTime::currentMSecsSinceEpoch() - m_begin_ms));
        }
    }

private:
    bool m_enabled;
    QString m_stage;
    QString m_detail;
    qint64 m_begin_ms;
};

QString describe_event_item(const BaseDataDriver::tagEventItem& eventItem)
{
    QString detail;
    QTextStream stream(&detail);
    stream << "event_type=" << static_cast<int>(eventItem.m_eventType)
           << " deal_type=" << static_cast<int>(eventItem.m_eDealType)
           << " sensor_id=" << eventItem.m_eventinfo.m_sensorid
           << " entity_id=" << eventItem.m_eventinfo.m_entityid
           << " sensor_inst=" << eventItem.m_sensor_instagent_id
           << " entity_inst=" << eventItem.m_entity_instagent_id
           << " smd_ulid=" << eventItem.m_sensingmediaid
           << " modsig=" << eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_modsig_id
           << " usage=" << static_cast<int>(eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_usage)
           << " timestamp=" << eventItem.m_eventinfo.m_timestamp
           << " asim=" << static_cast<double>(eventItem.m_eventinfo.m_sensorposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY
           << " bsim=" << static_cast<double>(eventItem.m_eventinfo.m_entityposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY
           << " distance=" << eventItem.m_eventinfo.m_distance
           << " sensor_ulid_type=" << static_cast<int>(eventItem.m_sensorulidType)
           << " entity_ulid_type=" << static_cast<int>(eventItem.m_entityulidType);
    return detail;
}

bool is_same_iff_event(const BaseDataDriver::tagEventItem& eventItem)
{
    auto decode_iffcode = [](const char* data, int size)
    {
        QString value = QString::fromUtf8(data, size);
        const int terminator = value.indexOf(QChar('\0'));
        if(terminator >= 0)
        {
            value.truncate(terminator);
        }
        return value.trimmed();
    };
    const QString sensor_iffcode = decode_iffcode(eventItem.m_sensor_iffcode,
                                                  static_cast<int>(sizeof(eventItem.m_sensor_iffcode)));
    const QString entity_iffcode = decode_iffcode(eventItem.m_entity_iffcode,
                                                  static_cast<int>(sizeof(eventItem.m_entity_iffcode)));
    return !sensor_iffcode.isEmpty() && sensor_iffcode == entity_iffcode;
}

double event_observation_sim_time(const BaseDataDriver::tagEventItem& eventItem)
{
    const double sensor_sim_time = static_cast<double>(eventItem.m_eventinfo.m_sensorposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY;
    const double entity_sim_time = static_cast<double>(eventItem.m_eventinfo.m_entityposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY;
    return sensor_sim_time > entity_sim_time ? sensor_sim_time : entity_sim_time;
}

bool isPx4CtbrDynamics(iagnt::Instagent* agent, iagnt::DynamicsBase* dynamics)
{
    if(dynamics && dynamics->inherits(kPx4CtbrDynamicsClassName))
    {
        return true;
    }

    if(!agent)
    {
        return false;
    }

    const QString dynamicsKey = agent->current_dynamics_keyname();
    return dynamicsKey.compare(QStringLiteral("iagnt_dynamics_px4_ctbr"), Qt::CaseInsensitive) == 0
        || dynamicsKey.compare(QStringLiteral("PX4CTBR"), Qt::CaseInsensitive) == 0;
}

bool isPx4CtbrAgentKey(const QString& agentKey)
{
    return agentKey.contains(QStringLiteral("PX4_CTBR"), Qt::CaseInsensitive)
        || agentKey.contains(QStringLiteral("PX4CTBR"), Qt::CaseInsensitive);
}

bool isPx4CtbrCrash(iagnt::Instagent* agent)
{
    if(!agent)
    {
        return false;
    }

    auto dynamics = agent->current_dynamics_or_null();
    if(!isPx4CtbrDynamics(agent, dynamics))
    {
        return false;
    }

    const bool dynamicsExited = dynamics && dynamics->working_status() == iagnt::AgentDynamicsWorkingExited;
    const bool crashStop = agent->lifespan_status() == iagnt::AgentLifeSpanExited
        && agent->get_lifespan_status() == iagnt::Instagent::E_LIFESPAN_STATUS_INVALID_STOP_STEP;
    // PX4CTBR ground contact is evaluated by the dynamics plugin because
    // relative-altitude routes still need terrain-aware crash reporting.
    return dynamicsExited || crashStop;
}

bool lavic_px4ctbr_step_trace_enabled()
{
    return lavic_env_enabled("LAVIC_DEBUG_PX4CTBR_STEP");
}

bool lavic_is_generic_echosense_smd(ifldmd::InstSensingMedia *smd)
{
    if(!smd || smd->usage_type() != ifldmd::WAVE_PTY_USAGE_ECHOSENSE)
    {
        return false;
    }

    return smd->is_modsig_association_empty()
           || smd->modulation_sig() == smd->tmpl_modulation_sig();
}

bool lavic_activate_direct_echo_smd(ifldmd::InstSensingMedia *smd)
{
    if(!smd || smd->usage_type() != ifldmd::WAVE_PTY_USAGE_ECHOSENSE)
    {
        return false;
    }

    bool changed = false;
    if(!smd->is_valid())
    {
        smd->set_valid(true);
        changed = true;
    }
    if(smd->workingmode() != ifldmd::FMD_WKMD_REFLECTION_)
    {
        smd->set_workingmode(ifldmd::FMD_WKMD_REFLECTION_);
        changed = true;
    }
    if(changed)
    {
        smd->workingmode_update_immediately();
    }
    return changed;
}

UINT64 lavic_px4ctbr_slow_step_trace_ms()
{
    static const UINT64 threshold_ms = []() {
        const char* value = std::getenv("LAVIC_PX4CTBR_SLOW_STEP_TRACE_MS");
        if(value && value[0] != '\0')
        {
            char* end = nullptr;
            const unsigned long long parsed = std::strtoull(value, &end, 10);
            if(end != value)
            {
                return static_cast<UINT64>(parsed);
            }
        }
        return static_cast<UINT64>(0);
    }();
    return threshold_ms;
}

QString lavic_px4ctbr_step_trace_path()
{
    const char* configured = std::getenv("LAVIC_PX4CTBR_STEP_TRACE_FILE");
    if(configured && configured[0] != '\0')
    {
        return QString::fromLocal8Bit(configured);
    }
    const char* log_dir = std::getenv("GAEACTOR_LOG_DIR");
    if(log_dir && log_dir[0] != '\0')
    {
        return QDir(QString::fromLocal8Bit(log_dir)).filePath(QStringLiteral("lavic_px4ctbr_step_trace.log"));
    }
    return QStringLiteral("lavic_px4ctbr_step_trace.log");
}

void append_lavic_px4ctbr_step_trace(const char* stage, const QString& detail)
{
    if(!lavic_px4ctbr_step_trace_enabled())
    {
        return;
    }

    static QMutex trace_mutex;
    QMutexLocker locker(&trace_mutex);

    const QString path = lavic_px4ctbr_step_trace_path();
    const QFileInfo file_info(path);
    if(!file_info.absolutePath().isEmpty())
    {
        QDir().mkpath(file_info.absolutePath());
    }

    QFile file(path);
    if(!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
    {
        return;
    }

    QTextStream stream(&file);
    const qint64 now_ms = QDateTime::currentMSecsSinceEpoch();
    stream << "[PX4CTBR_STEP_TRACE] pid=" << static_cast<qulonglong>(getpid())
           << " stage=" << QString::fromLatin1(stage)
           << " " << detail
           << " utc_ms=" << now_ms << "\n";
    stream.flush();
    file.flush();
}

void append_lavic_px4ctbr_slow_step_trace(const char* stage, const QString& detail, qint64 cost_ms)
{
    const UINT64 threshold_ms = lavic_px4ctbr_slow_step_trace_ms();
    if(threshold_ms == 0 || cost_ms < static_cast<qint64>(threshold_ms))
    {
        return;
    }

    std::stringstream str;
    str<<"px4ctbr_step_slow_stage stage="<<stage
       <<" cost_ms "<<cost_ms
       <<" "<<detail.toStdString();
    TRACE_LOG_PRINT_EX2(str);
    std::cout<<str.str()<<"\n";
}

class ScopedPx4CtbrDriverTrace
{
public:
    ScopedPx4CtbrDriverTrace(bool enabled, const char* stage, const QString& detail)
        : m_enabled(enabled)
        , m_stage(stage)
        , m_detail(detail)
        , m_begin_ms(QDateTime::currentMSecsSinceEpoch())
    {
        if(m_enabled)
        {
            append_lavic_px4ctbr_step_trace((m_stage + "_enter").c_str(), m_detail);
        }
    }

    ~ScopedPx4CtbrDriverTrace()
    {
        const qint64 cost_ms = QDateTime::currentMSecsSinceEpoch() - m_begin_ms;
        if(m_enabled)
        {
            append_lavic_px4ctbr_step_trace((m_stage + "_leave").c_str(),
                                            QStringLiteral("%1 cost_ms=%2")
                                                .arg(m_detail)
                                                .arg(cost_ms));
        }
        append_lavic_px4ctbr_slow_step_trace(m_stage.c_str(), m_detail, cost_ms);
    }

private:
    bool m_enabled;
    std::string m_stage;
    QString m_detail;
    qint64 m_begin_ms;
};
constexpr double kEchoStaleClearGapS = 2.0;

double echo_event_sim_timestamp(const BaseDataDriver::tagEventItem &eventItem)
{
    const double sensor_sim_timestamp = (double)(eventItem.m_eventinfo.m_sensorposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY;
    const double entity_sim_timestamp = (double)(eventItem.m_eventinfo.m_entityposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY;
    return sensor_sim_timestamp > entity_sim_timestamp ? sensor_sim_timestamp : entity_sim_timestamp;
}

bool should_trace_ooda_remove_smd_event(const BaseDataDriver::tagEventItem &eventItem)
{
    return LAVIC_OODA_CHAIN_LOG_COMPILED &&
           (eventItem.m_eventType == E_EVENT_MODE_REMOVE ||
            eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_usage == ifldmd::WAVE_PTY_USAGE_ECHOSENSE);
}

bool is_direct_echo_remove_event(const BaseDataDriver::tagEventItem &eventItem)
{
    return eventItem.m_eventType == E_EVENT_MODE_REMOVE &&
           eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_usage == ifldmd::WAVE_PTY_USAGE_ECHOSENSE;
}
}

AgentDataDriver::AgentDataDriver(iagnt::AgentIdType _id, const QString& agentkey, const QJsonObject &pagentjson, TransTool *pTransTool, QObject *parent)
    :BaseDataDriver(E_DRIVER_TYPE_AGENT,_id, agentkey,pagentjson, parent)
    ,m_append_runningiteminfo_func_callback(nullptr)
    ,m_update_sensingmedia_func_callback(nullptr)
    ,m_clear_runningiteminfo_func_callback(nullptr)
    ,m_deal_trigger_smd_update_by_ooda_callback(nullptr)
    ,m_pTransTool(pTransTool)
    ,m_locked_by_poi(false)
    ,m_agentEntityId(0)
    ,m_agentEntitycost(0)
    ,m_running_ncycles_count(0)
    ,m_ncycles(1)
    ,m_last_sensingmedia_pipeline_timestamp_ms(0)
    ,m_enteringCriterions(nullptr)
    ,m_exitingCriterions(nullptr)
{
    m_bdeal_sense_update_immediately_sensingmedia_ids_ptr = new tbb::concurrent_hash_map<ifldmd::SensingMediaIdType, bool>();
    qRegisterMetaType<E_EVENT_MODE>("E_EVENT_MODE");
    qRegisterMetaType<EVENT_INFO>("EVENT_INFO");
    qRegisterMetaType<BaseDataDriver::E_ULID_TYPE>("BaseDataDriver::E_ULID_TYPE");
    qRegisterMetaType<BaseDataDriver*>("BaseDataDriver*");

    m_event_step_id = gng::GengineCommon::generate_random_positive_uint64();

    //setId(gng::GengineCommon::generate_random_positive_uint64());
    m_pAgent = iagnt::InstagentPool::instance()->create_instagent(id());

    m_pAgentHandleProcessor = std::make_shared<VariablesSpace::AgentHandleProcessor>();

    initDriver();

    if (m_pAgent)
    {
        m_pAgent->set_smds_modify_sig_func_callback(std::bind(&AgentDataDriver::intagent_smds_modify_slot_call_by_instagent,this,std::placeholders::_1));
        m_pAgent->set_sense_update_immediately_func_callback(std::bind(&AgentDataDriver::deal_sense_update_immediately_func_callback, this, std::placeholders::_1,std::placeholders::_2));
        m_pAgent->set_delay_trigger_set_speed_event_func_callback(std::bind(&AgentDataDriver::set_speed_delay_trigger_event_func_callback, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4));
        m_pAgent->set_delay_trigger_set_action_func_callback(std::bind(&AgentDataDriver::set_action_delay_trigger_func_callback, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4));
        m_pAgent->set_navigate_target_update_callback(std::bind(&AgentDataDriver::navigate_target_update_callback, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4, std::placeholders::_5, std::placeholders::_6));
        m_pAgent->set_agent_lifespan_clear_func_callback(std::bind(&AgentDataDriver::set_agent_lifespan_clear_func_callback, this));
        m_pAgent->set_agent_detach_callback(std::bind(&AgentDataDriver::set_agent_detach_func_callback, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
        m_pAgent->set_action_exec_trigger_callback(std::bind(&AgentDataDriver::debug_action_exec_trigger_callback, this, std::placeholders::_1, std::placeholders::_2));
        m_pAgent->set_step_should_abort_func_callback([this]() {
            return m_active_step_runtime_control_generation.load() != geactorhub::DriverPool::getInstance().runtime_control_generation();
        });

        m_pAgent->set_dispatch_custom_msgframe_callback(std::bind(&AgentDataDriver::set_dispatch_custom_msgframe_callback, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

        switch (iagnt::InstagentScriptBase::get_script_version())
        {
        case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
        {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
            m_pAgent->varpool()->append_var_update_callback_func_list(std::bind(&AgentDataDriver::debug_userdefvar_update_trigger_callback, this, std::placeholders::_1));
#endif
        }
        break;
        case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
        {
            m_pAgentHandleProcessor->get_pAgentHandle()->append_var_update_callback_func_list(std::bind(&AgentDataDriver::debug_userdefvar_update_trigger_callback, this, std::placeholders::_1));

            VariablesSpace::AgentHandleProcessorPool::instance().set_dispatch_custom_msgframe_callback(std::bind(&AgentDataDriver::set_dispatch_custom_msgframe_callback, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
        }
        break;
        default:
            break;
        }
    }
}

AgentDataDriver::~AgentDataDriver()
{
    std::cout<<"logout"<<id()<<std::endl;
    if (m_pAgent) {

        clear_();
        m_pAgent->set_smds_modify_sig_func_callback(nullptr);
        m_pAgent->set_sense_update_immediately_func_callback(nullptr);
        m_pAgent->set_step_should_abort_func_callback(nullptr);
        remove_repeat_period_action_events();
        m_pAgent->clear_all_resource();
    }
    iagnt::InstagentPool::instance()->purge_instagent(id());
    m_pAgent = nullptr;
    if(m_enteringCriterions)
    {
        m_enteringCriterions->deleteLater();
    }
    if(m_exitingCriterions)
    {
        m_exitingCriterions->deleteLater();
    }

    if(m_bdeal_sense_update_immediately_sensingmedia_ids_ptr)
    {
        delete m_bdeal_sense_update_immediately_sensingmedia_ids_ptr;
    }

}

iagnt::Instagent *AgentDataDriver::get_agent()
{
    return m_pAgent;
}

void AgentDataDriver::initDriver()
{
    if (m_pAgent) {

        clear_();
        remove_repeat_period_action_events();
        m_pAgent->clear_reuse_resource();
    }

    m_bTrigger_intagent_smds_modify.store(false);
    m_bdeal_sense_update_immediately.store(false);
    m_http_actioncmd_latest_seq.store(0);
    m_http_actioncmd_processed_seq.store(0);
    {
        QWriteLocker locker(&m_echosenseevent_mutex);
        m_echosenseevents.clear();
        m_suppressed_echosense_smds.clear();
    }

    m_entityRuntime = (3600*24*30);
    m_entityRundistance = 1000 * 9000;

    m_bAgentValid.store(false);
    m_bTimerValid.store(false);


    m_enteringCriterions = new iagnt::ScenarioLifecycleCtrlsScript(m_pAgent,this);
    m_enteringCriterions->set_script_name("enteringCriterions");
    m_enteringCriterions->initScript();
    m_exitingCriterions = new iagnt::ScenarioLifecycleCtrlsScript(m_pAgent,this);
    m_exitingCriterions->set_script_name("exitingCriterions");
    m_exitingCriterions->initScript();
}

void AgentDataDriver::eventDataDealCallback(const EVENT_KEY_TYPE &eventtitle,
                                            const tagEventItem &tagEventItm)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    const bool trace_echosense = tagEventItm.m_eventinfo.m_sensorproprety.PARAM_wave_usage == ifldmd::WAVE_PTY_USAGE_ECHOSENSE;
    ScopedOodaChainEventLog outer_event_scope(trace_echosense,
                                              QStringLiteral("agent_event_outer"),
                                              QStringLiteral("driver_id=%1 eventtitle_sensor=%2 eventtitle_entity=%3 eventtitle_smd=%4 %5")
                                                  .arg(id())
                                                  .arg(eventtitle.sensorid)
                                                  .arg(eventtitle.entityid)
                                                  .arg(eventtitle.sensingmediaid)
                                                  .arg(describe_event_item(tagEventItm)));
    if(!runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
    {
        if(tagEventItm.m_eventinfo.m_sensorproprety.PARAM_wave_usage == ifldmd::WAVE_PTY_USAGE_ECHOSENSE)
        {
            ::msg::AgentRelationInfo::E_RELATIONTYPE  relationType = ::msg::AgentRelationInfo::E_RELATIONTYPE_DETECT;

            ::msg::AgentRelationInfo::msg_AgentInfo src;
            src.set_agentid(QString::number(tagEventItm.m_eventinfo.m_sensorid).toStdString());
            src.set_sensingmediaid(QString::number(tagEventItm.m_eventinfo.m_sensingmediaid).toStdString());
            src.set_timestamp(QString::number(tagEventItm.m_eventinfo.m_sensorposinfo.PARAM_timestamp).toStdString());
            src.set_sim_timestamp(QString::number(tagEventItm.m_eventinfo.m_sensorposinfo.PARAM_sim_timestamp).toStdString());
            src.set_lon((double)(tagEventItm.m_eventinfo.m_sensorposinfo.PARAM_longitude) / LON_LAT_ACCURACY);
            src.set_lat((double)(tagEventItm.m_eventinfo.m_sensorposinfo.PARAM_latitude) / LON_LAT_ACCURACY);
            src.set_amsl((double)(tagEventItm.m_eventinfo.m_sensorposinfo.PARAM_amsl)/1000.0f);
            src.set_ref(tagEventItm.m_eventinfo.m_sensorposinfo.PARAM_ref);
            src.set_roll(tagEventItm.m_eventinfo.m_sensorposinfo.PARAM_roll);
            src.set_pitch(tagEventItm.m_eventinfo.m_sensorposinfo.PARAM_pitch);
            src.set_yaw(tagEventItm.m_eventinfo.m_sensorposinfo.PARAM_yaw);
            src.set_speed((float)(tagEventItm.m_eventinfo.m_sensorposinfo.PARAM_speed)/1000.0f);
            src.set_iffcode(std::string(tagEventItm.m_sensor_iffcode));

            ::msg::AgentRelationInfo::msg_AgentInfo dst;
            dst.set_agentid(QString::number(tagEventItm.m_eventinfo.m_entityid).toStdString());
            dst.set_sensingmediaid(QString::number(tagEventItm.m_eventinfo.m_sensingmediaid).toStdString());
            dst.set_timestamp(QString::number(tagEventItm.m_eventinfo.m_entityposinfo.PARAM_timestamp).toStdString());
            dst.set_sim_timestamp(QString::number(tagEventItm.m_eventinfo.m_entityposinfo.PARAM_sim_timestamp).toStdString());
            dst.set_lon((double)(tagEventItm.m_eventinfo.m_entityposinfo.PARAM_longitude) / LON_LAT_ACCURACY);
            dst.set_lat((double)(tagEventItm.m_eventinfo.m_entityposinfo.PARAM_latitude) / LON_LAT_ACCURACY);
            dst.set_amsl((double)(tagEventItm.m_eventinfo.m_entityposinfo.PARAM_amsl)/1000.0f);
            dst.set_ref(tagEventItm.m_eventinfo.m_entityposinfo.PARAM_ref);
            dst.set_roll(tagEventItm.m_eventinfo.m_entityposinfo.PARAM_roll);
            dst.set_pitch(tagEventItm.m_eventinfo.m_entityposinfo.PARAM_pitch);
            dst.set_yaw(tagEventItm.m_eventinfo.m_entityposinfo.PARAM_yaw);
            dst.set_speed((float)(tagEventItm.m_eventinfo.m_entityposinfo.PARAM_speed)/1000.0f);
            dst.set_iffcode(std::string(tagEventItm.m_entity_iffcode));

            ::msg::AgentRelationInfo::E_REFRESHTYPE refreshtype = ::msg::AgentRelationInfo::E_REFRESHTYPE_UNKNOWN;
            switch (tagEventItm.m_eventType)
            {
            case E_EVENT_MODE_ADD: refreshtype = ::msg::AgentRelationInfo::E_REFRESHTYPE_ADD;break;
            case E_EVENT_MODE_REMOVE: refreshtype = ::msg::AgentRelationInfo::E_REFRESHTYPE_REMOVE;break;
            case E_EVENT_MODE_UPDATE: refreshtype = ::msg::AgentRelationInfo::E_REFRESHTYPE_UPDATE;break;
            default:
                break;
            }

            if(m_pTransTool)
            {
                m_pTransTool->updateAgentRelationInfo(/*std::move*/(src),
                                                      /*std::move*/(dst),
                                                      relationType,
                                                      refreshtype,
                                                      tagEventItm.m_eventinfo.m_distance,
                                                      tagEventItm.m_eventinfo.m_sensorproprety.PARAM_wave_usage);

                append_lavic_ooda_chain_log(QStringLiteral("agent_relation_tx"),
                                            QStringLiteral("source=event_callback driver_id=%1 sensor=%2 entity=%3 smd=%4 relation_type=%5 refreshtype=%6 usage=%7 distance=%8 event_type=%9 sensor_sim=%10 entity_sim=%11")
                                                .arg(id())
                                                .arg(tagEventItm.m_eventinfo.m_sensorid)
                                                .arg(tagEventItm.m_eventinfo.m_entityid)
                                                .arg(tagEventItm.m_eventinfo.m_sensingmediaid)
                                                .arg(static_cast<int>(relationType))
                                                .arg(static_cast<int>(refreshtype))
                                                .arg(tagEventItm.m_eventinfo.m_sensorproprety.PARAM_wave_usage)
                                                .arg(tagEventItm.m_eventinfo.m_distance)
                                                .arg(static_cast<int>(tagEventItm.m_eventType))
                                                .arg(tagEventItm.m_eventinfo.m_sensorposinfo.PARAM_sim_timestamp)
                                                .arg(tagEventItm.m_eventinfo.m_entityposinfo.PARAM_sim_timestamp));

                update_agent_relation_info(tagEventItm.m_eventinfo.m_sensorid, tagEventItm.m_eventinfo.m_entityid, tagEventItm.m_eventinfo.m_sensingmediaid, relationType, refreshtype);
            }
        }
    }
    deal_event_call_back_slot(tagEventItm);
}

#define PARSE_STRING_FROM_JSON(DST,SRC,ELE) DST.ELE = SRC.value(#ELE).toString().toStdString();

#define PARSE_DOUBLE_FROM_JSON(DST,SRC,ELE) DST.ELE = SRC.value(#ELE).toDouble();

#define PARSE_LATLNG_FROME_JSON(DST, SRC ) {\
auto array = SRC.toArray();\
    LAT_LNG latlng;\
    latlng.lng = array.at(0).toDouble();\
    latlng.lat = array.at(1).toDouble();\
    DST.emplace_back(std::move(latlng));\
}

void AgentDataDriver::initAgentData(QJsonObject &&jsonobj)
{
    EASY_FUNCTION(profiler::colors::Green)
    m_timerdrivercount = 0;
    m_agentDataObj = std::move(jsonobj);

    m_agentKeyword = m_agentDataObj.value("agentKeyword").toString();

    QString agentType;
    if(m_agentDataObj.contains("agentType") && m_agentDataObj["agentType"].isString())
    {
        agentType = m_agentDataObj["agentType"].toString();
        if(agentType == "Instagent")
        {
            m_eagentType = E_AGENT_TYPE_INSTAGENT;
        }
        else
        {
            m_eagentType = E_AGENT_TYPE_SCENE;
        }
    }

    if(m_agentDataObj.contains("modelAbstracted") && m_agentDataObj["modelAbstracted"].isArray())
    {
        m_modelAbstracted.clear();
        auto modelAbstractedarray = m_agentDataObj["modelAbstracted"].toArray();
        for(auto modelAbstracteditem : modelAbstractedarray)
        {
            auto modelAbstracteditemobj = modelAbstracteditem.toObject();

            tagmodelAbstracted modelabsitem;

            modelabsitem.abstProfileFrame = modelAbstracteditemobj.value("abstProfileFrame").toInt();
            modelabsitem.abstHeightResolution = modelAbstracteditemobj.value("abstHeightResolution").toInt();
            modelabsitem.abstProfileResolution = modelAbstracteditemobj.value("abstProfileResolution").toInt();
            UINT64 abstProfileKeyword = modelAbstracteditemobj.value("abstProfileKeyword").toString().toULongLong();

            auto abstHeights = modelAbstracteditemobj.value("abstHeights").toArray();
            modelabsitem.abstHeights.reserve(abstHeights.size());
            for(auto abstHeightsitem:abstHeights)
            {
                modelabsitem.abstHeights.push_back(abstHeightsitem.toDouble());
            }
            if(m_eagentType == E_AGENT_TYPE_INSTAGENT)
            {
                auto abstProfileCarteXY = modelAbstracteditemobj.value("abstProfileCarteXY").toArray();
                modelabsitem.abstProfileCarteXY.reserve(abstProfileCarteXY.size());
                for(auto abstProfileCarteXYitem:abstProfileCarteXY)
                {
                    auto abstProfileCarteXYitemobj = abstProfileCarteXYitem.toArray();
                    //0 x --> lng  1 y-->lat
                    LAT_LNG latlng{abstProfileCarteXYitemobj.at(1).toDouble(),abstProfileCarteXYitemobj.at(0).toDouble()};
                    modelabsitem.abstProfileCarteXY.push_back(std::move(latlng));
                }
            }
            else if(m_eagentType == E_AGENT_TYPE_SCENE)
            {
                auto abstProfileLonLat = modelAbstracteditemobj.value("abstProfileLonLat").toArray();
                modelabsitem.abstProfileLonLat.reserve(abstProfileLonLat.size());
                for(auto abstProfileLonLatitem:abstProfileLonLat)
                {
                    auto abstProfileLonLatitemarray = abstProfileLonLatitem.toArray();
                    std::vector<LAT_LNG> geolatlngs;
                    geolatlngs.reserve(abstProfileLonLatitemarray.size());
                    for(auto abstProfileLonLatitemarrayitem:abstProfileLonLatitemarray)
                    {
                        auto abstProfileLonLatitemarrayitemobj = abstProfileLonLatitemarrayitem.toArray();
                        //0 x --> lng  1 y-->lat
                        LAT_LNG latlng{abstProfileLonLatitemarrayitemobj.at(1).toDouble(),abstProfileLonLatitemarrayitemobj.at(0).toDouble()};
                        geolatlngs.push_back(std::move(latlng));
                    }
                    modelabsitem.abstProfileLonLat.push_back(std::move(geolatlngs));
                }
            }
            m_modelAbstracted.insert(std::make_pair(abstProfileKeyword, std::move(modelabsitem)));
        }
    }

    if(m_append_runningiteminfo_func_callback)
    {
        m_append_runningiteminfo_func_callback(id(),id(),0,BaseDataDriver::E_ULID_TYPE_AGENT, this,true);
    }

    auto decodegeojson =[](const QJsonObject &jsonobj,GeoJsonInfos &geoinfos){
        auto featuresarray = jsonobj.value("features").toArray();
        for (auto featuresarrayitem : featuresarray)
        {
            tagGeoJsonInfo geoinfoitem;
            auto properties = featuresarrayitem.toObject().value("properties").toObject();

            QString osm_id = QString::number(gng::GengineCommon::generate_random_positive_uint64());

            auto geometry = featuresarrayitem.toObject().value("geometry").toObject();

            auto coordinatestype = geometry.value("type").toString().toLower();

            auto coordinatesarray = geometry.value("coordinates").toArray();
            /*
                         *
                         *
                        "coordinates":
                        [
                            [
                                [
                                102.9877634,
                                25.1479308
                                ]
                            ]
                        ]
                        */
            if (coordinatestype == "multipolygon")
            {
                for (auto coordinatesitem : coordinatesarray)
                {
                    auto subarray = coordinatesitem.toArray();
                    for (auto subarrayitem : subarray)
                    {
                        std::vector<LAT_LNG> sublatlnglist;
                        auto subsubarray = subarrayitem.toArray();
                        for (auto subsubarrayitem : subsubarray)
                        {
                            PARSE_LATLNG_FROME_JSON(sublatlnglist, subsubarrayitem);
                        }
                        geoinfoitem.coordinates.emplace_back(std::move(sublatlnglist));
                    }
                }
                geoinfoitem.type = E_GEOTYPE_MULITPOLYGON;
                geoinfos.type = E_GEOTYPE_MULITPOLYGON;
            }
            else if (coordinatestype == "polygon")
            {
                for (auto coordinatesitem : coordinatesarray)
                {
                    std::vector<LAT_LNG> sublatlnglist;
                    auto subarray = coordinatesitem.toArray();
                    for (auto subarrayitem : subarray)
                    {
                        PARSE_LATLNG_FROME_JSON(sublatlnglist, subarrayitem);
                    }
                    geoinfoitem.coordinates.emplace_back(std::move(sublatlnglist));
                }
                geoinfoitem.type = E_GEOTYPE_POLYGON;
                geoinfos.type = E_GEOTYPE_POLYGON;
            }
            else if (coordinatestype == "linestring")
            {
                //                                std::vector<LAT_LNG> sublatlnglist;
                //                                for (auto coordinatesitem : coordinatesarray)
                //                                {
                //                                    PARSE_LATLNG_FROME_JSON(sublatlnglist, coordinatesitem);
                //                                }
                //                                geoinfoitem.coordinates.emplace_back(std::move(sublatlnglist));
                for (auto coordinatesitem : coordinatesarray)
                {
                    std::vector<LAT_LNG> sublatlnglist;
                    auto subarray = coordinatesitem.toArray();
                    for (auto subarrayitem : subarray)
                    {
                        PARSE_LATLNG_FROME_JSON(sublatlnglist, subarrayitem);
                    }
                    geoinfoitem.coordinates.emplace_back(std::move(sublatlnglist));
                }
                geoinfoitem.type = E_GEOTYPE_LINE;
                geoinfos.type = E_GEOTYPE_LINE;
            }
            else if (coordinatestype == "point")
            {
                //                                std::vector<LAT_LNG> sublatlnglist;
                //                                PARSE_LATLNG_FROME_JSON(sublatlnglist, geometry.value("coordinates"));
                //                                geoinfoitem.coordinates.emplace_back(std::move(sublatlnglist));

                for (auto coordinatesitem : coordinatesarray)
                {
                    auto subarray = coordinatesitem.toArray();
                    for (auto subarrayitem : subarray)
                    {
                        std::vector<LAT_LNG> sublatlnglist;
                        PARSE_LATLNG_FROME_JSON(sublatlnglist, subarrayitem);
                        geoinfoitem.coordinates.emplace_back(std::move(sublatlnglist));
                    }
                }
                geoinfoitem.type = E_GEOTYPE_POINT;
                geoinfos.type = E_GEOTYPE_POINT;
            }
            else if (coordinatestype == "multipoint")
            {
                for (auto coordinatesitem : coordinatesarray)
                {
                    std::vector<LAT_LNG> sublatlnglist;
                    auto subarray = coordinatesitem.toArray();
                    for (auto subarrayitem : subarray)
                    {
                        PARSE_LATLNG_FROME_JSON(sublatlnglist, subarrayitem);
                    }
                    geoinfoitem.coordinates.emplace_back(std::move(sublatlnglist));
                }
                geoinfoitem.type = E_GEOTYPE_MULITPOINT;
                geoinfos.type = E_GEOTYPE_MULITPOINT;
            }
            else if (coordinatestype == "multilinestring")
            {
                for (auto coordinatesitem : coordinatesarray)
                {
                    std::vector<LAT_LNG> sublatlnglist;
                    auto subarray = coordinatesitem.toArray();
                    for (auto subarrayitem : subarray)
                    {
                        PARSE_LATLNG_FROME_JSON(sublatlnglist, subarrayitem);
                    }
                    geoinfoitem.coordinates.emplace_back(std::move(sublatlnglist));
                }

                geoinfoitem.type = E_GEOTYPE_MULITLINE;
                geoinfos.type = E_GEOTYPE_MULITLINE;
            }

            geoinfos.subItem.insert(osm_id, std::move(geoinfoitem));
        }
    };

    auto decodegeojson_ex =[](const QJsonObject &jsonobj,GeoJsonInfos &geoinfos){
        auto featuresarray = jsonobj.value("features").toArray();
        for (auto featuresarrayitem : featuresarray)
        {
            tagGeoJsonInfo geoinfoitem;
            auto properties = featuresarrayitem.toObject().value("properties").toObject();

            QString osm_id = QString::number(gng::GengineCommon::generate_random_positive_uint64());

            auto geometry = featuresarrayitem.toObject().value("geometry").toObject();

            auto coordinatestype = geometry.value("type").toString().toLower();

            auto coordinatesarray = geometry.value("coordinates").toArray();
            if (coordinatestype == "multipolygon")
            {
                for (auto coordinatesitem : coordinatesarray)
                {
                    auto subarray = coordinatesitem.toArray();
                    for (auto subarrayitem : subarray)
                    {
                        std::vector<LAT_LNG> sublatlnglist;
                        auto subsubarray = subarrayitem.toArray();
                        for (auto subsubarrayitem : subsubarray)
                        {
                            PARSE_LATLNG_FROME_JSON(sublatlnglist, subsubarrayitem);
                        }
                        geoinfoitem.coordinates.emplace_back(std::move(sublatlnglist));
                    }
                }
                geoinfoitem.type = E_GEOTYPE_MULITPOLYGON;
                geoinfos.type = E_GEOTYPE_MULITPOLYGON;
            }
            else if (coordinatestype == "polygon")
            {
                for (auto coordinatesitem : coordinatesarray)
                {
                    std::vector<LAT_LNG> sublatlnglist;
                    auto subarray = coordinatesitem.toArray();
                    for (auto subarrayitem : subarray)
                    {
                        PARSE_LATLNG_FROME_JSON(sublatlnglist, subarrayitem);
                    }
                    geoinfoitem.coordinates.emplace_back(std::move(sublatlnglist));
                }
                geoinfoitem.type = E_GEOTYPE_POLYGON;
                geoinfos.type = E_GEOTYPE_POLYGON;
            }
            else if (coordinatestype == "linestring")
            {
                std::vector<LAT_LNG> sublatlnglist;
                for (auto coordinatesitem : coordinatesarray)
                {
                    PARSE_LATLNG_FROME_JSON(sublatlnglist, coordinatesitem);
                }
                geoinfoitem.coordinates.emplace_back(std::move(sublatlnglist));
                geoinfoitem.type = E_GEOTYPE_LINE;
                geoinfos.type = E_GEOTYPE_LINE;
            }
            else if (coordinatestype == "point")
            {
                std::vector<LAT_LNG> sublatlnglist;
                PARSE_LATLNG_FROME_JSON(sublatlnglist, geometry.value("coordinates"));
                geoinfoitem.coordinates.emplace_back(std::move(sublatlnglist));

                geoinfoitem.type = E_GEOTYPE_POINT;
                geoinfos.type = E_GEOTYPE_POINT;
            }
            else if (coordinatestype == "multipoint")
            {
                std::vector<LAT_LNG> sublatlnglist;
                for (auto coordinatesitem : coordinatesarray)
                {
                    PARSE_LATLNG_FROME_JSON(sublatlnglist, coordinatesitem);
                }
                geoinfoitem.coordinates.emplace_back(std::move(sublatlnglist));
                geoinfoitem.type = E_GEOTYPE_MULITPOINT;
                geoinfos.type = E_GEOTYPE_MULITPOINT;
            }
            else if (coordinatestype == "multilinestring")
            {
                for (auto coordinatesitem : coordinatesarray)
                {
                    std::vector<LAT_LNG> sublatlnglist;
                    auto subarray = coordinatesitem.toArray();
                    for (auto subarrayitem : subarray)
                    {
                        PARSE_LATLNG_FROME_JSON(sublatlnglist, subarrayitem);
                    }
                    geoinfoitem.coordinates.emplace_back(std::move(sublatlnglist));
                }

                geoinfoitem.type = E_GEOTYPE_MULITLINE;
                geoinfos.type = E_GEOTYPE_MULITLINE;
            }

            geoinfos.subItem.insert(osm_id, std::move(geoinfoitem));
        }
    };


    {
        QWriteLocker locker(&m_pois_mutex);
        m_pois.clear();
        m_res_pois.clear();
        m_res_sub_pois.clear();
    }
    auto pois = m_agentDataObj.value("pois").toArray();
    for(auto poi:pois)
    {
        auto poiobj = poi.toObject();

        GeoJsonInfos geoinfos;
        geoinfos.bNeedUpdate = true;
        geoinfos.poiKey = poiobj.value("poiKey").toString();
        geoinfos.poitype = E_POITYPE_NORMAL;
        BaseDataDriver::E_ULID_TYPE eType;
        if(m_eagentType == E_AGENT_TYPE_INSTAGENT)
        {
            eType = BaseDataDriver::E_ULID_TYPE_POI_AGENT;
        }
        else
        {
            eType = BaseDataDriver::E_ULID_TYPE_POI_SCENE;
        }
        if(poiobj.contains("poiLabels") && poiobj.value("poiLabels").isArray())
        {
            auto poiLabels = poiobj.value("poiLabels").toArray();
            for(auto poiLabel:poiLabels)
            {
                QString poiLabelstr = poiLabel.toString();
                geoinfos.poiLabels.append(poiLabel.toString());
                if(poiLabelstr.contains("res_pt"))
                {
                    geoinfos.poitype = E_POITYPE_RES;
                    if(m_eagentType == E_AGENT_TYPE_INSTAGENT)
                    {
                        eType = BaseDataDriver::E_ULID_TYPE_POI_AGENT_RES;
                    }
                    else
                    {
                        eType = BaseDataDriver::E_ULID_TYPE_POI_SCENE_RES;
                    }
                }
            }
        }
        auto keylist = geoinfos.poiKey.split("_");
        if(keylist.size() == 2)
        {
            if(poiobj.contains("poiGeoJSONstr") &&
                poiobj.value("poiGeoJSONstr").isString() &&
                !poiobj.value("poiGeoJSONstr").toString().isEmpty())
            {
                auto geojson = aos::AosKernelCommon::string_to_json_object(poiobj.value("poiGeoJSON").toString());
                decodegeojson_ex(geojson,geoinfos);
            }
            else
            {
                auto geojson = poiobj.value("poiGeoJSON").toObject();
                decodegeojson(geojson,geoinfos);
            }


            auto poipoint = poiobj.value("poiPoint").toArray();
            if(poipoint.size() == 3)
            {
                geoinfos.centerpt.lng = poipoint.at(0).toDouble();
                geoinfos.centerpt.lat = poipoint.at(1).toDouble();
            }
            geoinfos.poiFrame = poiobj.value("poiFrame").toInt();
            geoinfos.poiKeyword = poiobj.value("poiKeyword").toString();
            geoinfos.poiName = poiobj.value("poiName").toString();
            geoinfos.poiNameI18n = poiobj.value("poiNameI18n").toString();

            uint64_t poiid = keylist.at(1).toULongLong();
            geoinfos.poiid = poiid;

            switch(eType)
            {
            case BaseDataDriver::E_ULID_TYPE_POI_AGENT:
            case BaseDataDriver::E_ULID_TYPE_POI_SCENE:
            {
                if(m_append_runningiteminfo_func_callback)
                {
                    m_append_runningiteminfo_func_callback(poiid,poiid,0, eType, this,true);
                }
            }break;

            case BaseDataDriver::E_ULID_TYPE_POI_AGENT_RES:
            case BaseDataDriver::E_ULID_TYPE_POI_SCENE_RES:
            {
                PoiResInfos poiResInfos;
                poiResInfos.res_poikeyword = geoinfos.poiKeyword;
                poiResInfos.poiid = poiid;
                auto subitem_itor = geoinfos.subItem.begin();
                while(subitem_itor != geoinfos.subItem.end())
                {
                    auto coordinates_itor = subitem_itor->coordinates.begin();
                    while(coordinates_itor != subitem_itor->coordinates.end())
                    {
                        const std::vector<LAT_LNG> pts = *coordinates_itor;
                        for(int i = 0;i < pts.size();i++)
                        {
                            uint64_t resid = gng::GengineCommon::generate_random_positive_uint64();
                            poi_res_status _poi_res_status;
                            _poi_res_status.pos = pts.at(i);
                            poiResInfos.m_subreses.insert(std::make_pair(resid,  std::move(_poi_res_status)));
                            if(m_append_runningiteminfo_func_callback)
                            {
                                m_append_runningiteminfo_func_callback(resid, resid, 0, eType, this,true);
                            }
                        }
                        coordinates_itor++;
                    }
                    subitem_itor++;
                }

                {
                    QWriteLocker locker(&m_pois_mutex);
                    if(m_res_pois.find(poiid) == m_res_pois.end())
                    {
                        m_res_pois.insert(std::make_pair(poiid, std::move(poiResInfos)));
                    }
                    else
                    {
                        m_res_pois.at(poiid) = std::move(poiResInfos);
                    }

                    auto &poiResInfos = m_res_pois.at(poiid);
                    for(auto poiResInfos_itor = poiResInfos.m_subreses.begin(); poiResInfos_itor != poiResInfos.m_subreses.end(); poiResInfos_itor++)
                    {
                        m_res_sub_pois.insert(std::make_pair(poiResInfos_itor->first, &poiResInfos));
                    }
                }
            }break;
            default:break;
            }

            {
                QWriteLocker locker(&m_pois_mutex);
                m_pois.insert(std::make_pair(poiid, std::move(geoinfos)));
            }
        }
    }

    if(m_pAgent)
    {
        m_pAgent->from_json(m_agentDataObj);
    }

    //    QStringList errors;
    //    iagnt::InstagentPool::instance()->instagnt_or_null(id())->prepare(errors);
    m_bAgentValid.store(false);
    m_bTimerValid.store(false);
}

void AgentDataDriver::initPatternData(QJsonObject &&jsonobj)
{
    m_patternDataObj = std::move(jsonobj);
    EASY_FUNCTION(profiler::colors::Green)
    iagnt::InstagentKeys c;

    iagnt::InstagentWaypointsKeys cc;
    auto azimuth = m_patternDataObj.value("azimuth").toDouble();
    const bool hasRuntimeAzimuth = m_patternDataObj.contains("azimuth") && !m_patternDataObj.value("azimuth").isNull();
    const double speed0 = m_patternDataObj.value("speed0").toDouble();
    const bool applyRuntimeAzimuth = hasRuntimeAzimuth && speed0 > EPSILON_7;
    UINT32 newNcycles = 1;
    if(m_patternDataObj.contains("ncycles") && !m_patternDataObj.value("ncycles").isNull())
    {
        newNcycles = m_patternDataObj.value("ncycles").toInt(1);
    }
    setRunning_dt_defalut(true);
    setDefaultNcycles(newNcycles);
    setNcycles_deaflut(true);
    auto waypointsIndexActive = m_patternDataObj.value("waypointsIndexActive").toInt();
    auto waypoints = m_patternDataObj.value(c.key_waypoints).toArray();
    if(speed0 > EPSILON_7 || applyRuntimeAzimuth)
    {
        for(int i = 0; i < waypoints.size(); i++)
        {
            auto wpkjo = waypoints.at(i).toObject();
            auto wps = wpkjo.value(cc.key_wps).toArray();
            bool waypointPackChanged = false;

            for(int j = 0; j < wps.size(); j++)
            {
                auto wpjo = wps.at(j).toObject();
                const int useExt = wpjo.value("useExt").toInt(0);
                // useExt=0 deliberately asks the motion package to derive
                // attitude from the course geometry.  Promoting such a point
                // to useExt=1 makes the runtime pattern azimuth override the
                // actual direction of travel, and spline-refined points then
                // alternate between the two modes.  Preserve the authored
                // mode and only complete values for explicitly extended
                // waypoints.
                if(useExt == 0)
                {
                    continue;
                }
                bool waypointChanged = false;

                if(speed0 > EPSILON_7)
                {
                    const double currentSpeed = wpjo.value("speed").toDouble(0.0);
                    if(fabs(currentSpeed) < EPSILON_7)
                    {
                        wpjo.insert("speed", speed0);
                        waypointChanged = true;
                    }
                }

                if(applyRuntimeAzimuth)
                {
                    const double currentYaw = wpjo.value("yaw").toDouble(0.0);
                    const double currentYawEx = wpjo.value("yawEx").toDouble(0.0);
                    if(!wpjo.contains("yaw") || fabs(currentYaw) < EPSILON_7)
                    {
                        wpjo.insert("yaw", azimuth);
                        waypointChanged = true;
                    }
                    if(!wpjo.contains("yawEx") || fabs(currentYawEx) < EPSILON_7)
                    {
                        wpjo.insert("yawEx", azimuth);
                        waypointChanged = true;
                    }
                }

                if(waypointChanged)
                {
                    wps.replace(j, wpjo);
                    waypointPackChanged = true;
                }
            }

            if(waypointPackChanged)
            {
                wpkjo.insert(cc.key_wps, wps);
                waypoints.replace(i, wpkjo);
            }
        }
        m_patternDataObj.insert(c.key_waypoints, waypoints);
    }
    QString agentEntityId = m_patternDataObj.value("agentEntityId").toString();
    if(!agentEntityId.isEmpty())
    {
        m_agentEntityId = agentEntityId.toULongLong();
    }

    QString agentEntityLable = m_patternDataObj.value("agentLabel").toString();
    if(!agentEntityLable.isEmpty())
    {
        m_agentEntitycost = agentEntityLable.toDouble();
        auto lable_list = agentEntityLable.split("___");
        if(lable_list.size() >= 2)
        {
            m_planeNum = lable_list.at(0);
            m_planeType = lable_list.at(1);
        }
    }

    /////////////////////////////////////////////////////////////////////////////////////////////////
    QMap<QString, QJsonObject*> _waypoints;
    std::vector<std::tuple<QString, QJsonObject>> v_waypoints;
    v_waypoints.resize(waypoints.count());
    for (int i = 0; i < waypoints.count(); i++)
    {
        auto wpkjo = waypoints[i].toObject();

        auto wpk = new iagnt::InstagentWaypointPack(m_pAgent, nullptr);
        wpk->from_json(wpkjo);
        m_pAgent->add_wpk(wpk);

        auto wpsKeyword = wpkjo.value(cc.key_wpsKeyword).toString();
        QJsonArray wps = wpkjo.value(cc.key_wps).toArray();

        QJsonArray wpja2;
        iagnt::SplineTaskPackage::refine_corners(wps, wpja2);
        wpkjo.insert(cc.key_wps, wpja2);
        v_waypoints[i] = std::make_tuple(wpsKeyword, wpkjo);
        if (_waypoints.find(wpsKeyword) != _waypoints.end())
        {
            std::stringstream ss;
            ss << m_pAgent->instagent_id() << " init parttern waypoints keyword un unique \n";
            TRACE_LOG_PRINT_EX2(ss);
        }
        _waypoints.insert(wpsKeyword, &std::get<1>(v_waypoints[i]));
    }
    /////////////////////////////////////////////////////////////////////////////////////////////////
    QJsonObject* wpkjo_ptr = nullptr;
    if (m_pAgent && !_waypoints.empty() && waypointsIndexActive < _waypoints.size() && waypointsIndexActive >= 0)
    {
        m_pAgent->set_waypointsIndexActive(waypointsIndexActive);
        if (runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
        {
            int32_t runningtypeval;
            bool bok = false;
            switch (iagnt::InstagentScriptBase::get_script_version())
            {
            case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
            {
                double runningtypeval_d = 0.0;
                bok = m_pAgent->varpool()->get_var_data<double>("runningtype", runningtypeval_d);
                runningtypeval = runningtypeval_d;
            }
            break;
            case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
            {
                bok = m_pAgent->varpool()->get_var_data<int32_t>("runningtype", runningtypeval);
            }
            break;
            default:
                break;
            }
            if (bok)
            {
                if (runningtypeval == 1)
                {
                    if (_waypoints.contains("Init"))
                    {
                        wpkjo_ptr = _waypoints["Init"];
                    }
                }
                else if (runningtypeval == -1)
                {
                    if (_waypoints.contains("Tracking"))
                    {
                        wpkjo_ptr = _waypoints["Tracking"];
                    }
                }
            }
            else
            {
                wpkjo_ptr = &std::get<1>(v_waypoints[waypointsIndexActive]);
            }
        }
        else
        {
            wpkjo_ptr = &std::get<1>(v_waypoints[waypointsIndexActive]);
        }
    }

    /////////////////////////////////////////////////////////////////////////////////////////////////
    m_entityRuntime = (3600*24*30);

    m_entityRundistance = 1000 * 9000;

    double v = speed0;
    if(m_pAgent)
    {
        m_pAgent->init_pattern_data(&m_patternDataObj);

        bool isAttached = false;
        if(m_patternDataObj.contains("asmParentPath"))
        {
            auto asmParentPath = m_patternDataObj.value("asmParentPath").toString();
            m_pAgent->setAsmParentPath(asmParentPath);

            QStringList asmParentPathlist = asmParentPath.split("/");

            if(asmParentPathlist.size() > 1 && asmParentPathlist.last() == getIdStr())
            {
                isAttached = true;
            }
        }
        if(m_patternDataObj.contains("asmOffsets") && m_patternDataObj.value("asmOffsets").isObject())
        {
            auto asmOffsets = m_patternDataObj.value("asmOffsets").toObject();
            double offset_x_rt = asmOffsets.value("offsetx0").toDouble();
            double offset_y_rt = asmOffsets.value("offsety0").toDouble();
            double offset_z_rt = asmOffsets.value("offsetz0").toDouble();
            double offset_roll_rt = asmOffsets.value("offsetroll0").toDouble();
            double offset_pitch_rt = asmOffsets.value("offsetpitch0").toDouble();
            double offset_yaw_rf = asmOffsets.value("offsetyaw0").toDouble();

            m_pAgent->setOffsetRuntime(offset_x_rt,
                                       offset_y_rt,
                                       offset_z_rt,
                                       offset_roll_rt,
                                       offset_pitch_rt,
                                       offset_yaw_rf);
        }

        m_pAgent->set_azimuth0(azimuth);
        m_pAgent->set_speed(v);

        for(int index = 0;index < v_waypoints.size();index++)
        {
            m_pAgent->append_runtime_waypoints(std::get<0>(v_waypoints.at(index)), std::get<1>(v_waypoints.at(index)));
        }

        //if (waypointsIndexActive >= 0 && waypointsIndexActive < v_waypoints.size())
        //{
        //    m_pAgent->append_runtime_waypoints(std::get<0>(v_waypoints.at(waypointsIndexActive)), *wpkjo_ptr);
        //}

        if(wpkjo_ptr/* && !isAttached*/)
        {
            m_pAgent->update_current_dynamics_runtime_waypoints(*wpkjo_ptr);
        }
        else
        {
            if(m_eagentType == E_AGENT_TYPE_SCENE)
            {
                QJsonObject wpkjo_tmp;
                wpkjo_tmp.insert("wpsKey","123456789");
                wpkjo_tmp.insert("wpsUsage","123456789");
                wpkjo_tmp.insert("wpsKeyword","123456789");
                wpkjo_tmp.insert("wpsFrame",0);
                QJsonArray wps;
                QJsonObject wpsitem;
                QJsonArray wpsitemcore;
                wpsitemcore.append("0.0");
                wpsitemcore.append("0.0");
                wpsitemcore.append("0.0");
                wpsitem.insert("wpsCore", wpsitemcore);

                wpsitem.insert("useExt", 0);
                wpsitem.insert("speed", 0);
                wpsitem.insert("roll", 0);
                wpsitem.insert("pitch", 0);
                wpsitem.insert("yaw", 0);
                wpsitem.insert("yawEx", 0);
                wps.append(wpsitem);
                wpkjo_tmp.insert("wps",wps);
                m_pAgent->update_current_dynamics_runtime_waypoints(wpkjo_tmp);
            }
        }
        //agent->initialize();
        QStringList errors;
        m_pAgent->prepare(errors);
        geactorhub::DriverPool::getInstance().append_debug_agentInfo(m_pAgent);

        /////////////////////////////////////////////////////////////////////////////////////////////////
        m_pAgentHandleProcessor->initAgent(m_pAgent);
        VariablesSpace::AgentHandleProcessorPool::instance().appendAgentHandleProcessor(m_pAgentHandleProcessor);
        /////////////////////////////////////////////////////////////////////////////////////////////////
    }
#if 0
    m_starttimestamp = stdutils::OriDateTime::getTodayMicrosStart();
#else
    m_starttimestamp = SettingsConfig::getInstance().m_simparams.m_sim_timestamp * 1000;
#endif

    m_timerdrivercount = 0;
    m_bAgentValid.store(true);
    m_bTimerValid.store(true);
}

bool AgentDataDriver::initAction(const QJsonObject &jsonobj)
{
    iagnt::InstagentAxnsKeys c;
    OATPP_LOGD("Server", "recv action data %s", aos::AosKernelCommon::json_object_to_string(jsonobj).toStdString().c_str());
    auto axnKeyword = jsonobj.value(c.key_axnKeyword).toString();

    if(m_bAgentValid.load() && m_pAgent)
    {
        m_pAgent->do_action(axnKeyword);
        return true;
    }
    return false;
}

void AgentDataDriver::init_enteringcriterions(const std::list<tagCriterions::tagCriterionsExpr *> &agent_enteringcriterions)
{
    if(m_enteringCriterions && !agent_enteringcriterions.empty())
    {
        m_enteringCriterions->reset();
        for(auto itor = agent_enteringcriterions.begin(); itor != agent_enteringcriterions.end(); itor++)
        {
            tagCriterions::tagCriterionsExpr *ptagCriterionsExpr = *itor;
            if(ptagCriterionsExpr)
            {
                m_enteringCriterions->appendCriterions(ptagCriterionsExpr->m_criterionKeyword,
                                                       ptagCriterionsExpr->m_criterionType,
                                                       ptagCriterionsExpr->m_criterionVariables,
                                                       ptagCriterionsExpr->m_criterionExpr);
            }
        }
        m_enteringCriterions->init_default_value();   
    }
}

void AgentDataDriver::init_exitingcriterions(const std::list<tagCriterions::tagCriterionsExpr *> &agent_exitingcriterions)
{
    if(m_exitingCriterions && !agent_exitingcriterions.empty())
    {
        m_exitingCriterions->reset();
        for(auto itor = agent_exitingcriterions.begin(); itor != agent_exitingcriterions.end(); itor++)
        {
            tagCriterions::tagCriterionsExpr *ptagCriterionsExpr = *itor;
            if(ptagCriterionsExpr)
            {
                m_exitingCriterions->appendCriterions(ptagCriterionsExpr->m_criterionKeyword,
                                                       ptagCriterionsExpr->m_criterionType,
                                                       ptagCriterionsExpr->m_criterionVariables,
                                                       ptagCriterionsExpr->m_criterionExpr);
            }
        }
        m_exitingCriterions->init_default_value();
    }
}

std::unordered_map<QString, bool> AgentDataDriver::get_enteringcriterionKeywords_status() const
{
    if(m_enteringCriterions)
    {
        return m_enteringCriterions->get_criterionKeywords_status();
    }
    return std::unordered_map<QString, bool>();
}

std::unordered_map<QString, bool> AgentDataDriver::get_exitingcriterionKeywords_status() const
{
    if(m_exitingCriterions)
    {
        return m_exitingCriterions->get_criterionKeywords_status();
    }
    return std::unordered_map<QString, bool>();
}

void AgentDataDriver::deal_criterions()
{
    if(m_enteringCriterions)
    {
        m_enteringCriterions->deal_evaluate();
    }

    if(m_exitingCriterions)
    {
        m_exitingCriterions->deal_evaluate();
    }
}

void AgentDataDriver::append_actions_id(const UINT64 &actionid, const UINT64 &eventid)
{    
    QWriteLocker locker(&m_event_repeat_period_events_mutex);
    if(m_event_repeat_period_events.find(eventid) == m_event_repeat_period_events.end())
    {
        m_event_repeat_period_events.insert(std::make_pair(actionid,eventid));
    }
}

bool AgentDataDriver::is_action_valid(const UINT64 &actionid)
{
    QReadLocker locker(&m_event_repeat_period_events_mutex);
    if(m_event_repeat_period_events.find(actionid) != m_event_repeat_period_events.end())
    {
        return true;
    }
    return false;
}

quint64 AgentDataDriver::get_instagent_id() const
{
    return id();
}


void AgentDataDriver::deal_timer_driver(const double &dt,
                                        const uint64_t &heartbeat_one_second_sim_step_second,
                                        const UINT32 &step_interval,
                                        bool bStep)
{
    auto is_runtime_control_changed = [this]() {
        return m_active_step_runtime_control_generation.load() != geactorhub::DriverPool::getInstance().runtime_control_generation();
    };

    if(!m_bAgentValid.load())
    {
        return;
    }
    if(!m_bTimerValid.load())
    {
        set_agent_lifespan_clear_func_callback();
        return;
    }
    EASY_FUNCTION(profiler::colors::Yellow)
    if(m_pAgent)
    {
        auto trace_timer_stage=[&](const char* stage)
        {
            if(!lavic_px4ctbr_step_trace_enabled())
            {
                return;
            }
            const QString detail = QStringLiteral("driver_agent=%1 keyword=%2 runtime_t=%3 dt=%4 lifespan=%5 clear_lifespan=%6")
                                       .arg(static_cast<qulonglong>(id()))
                                       .arg(m_agentKeyword)
                                       .arg(m_pAgent ? m_pAgent->runtime_t() : 0.0)
                                       .arg(dt)
                                       .arg(m_pAgent ? static_cast<int>(m_pAgent->lifespan_status()) : -1)
                                       .arg(m_pAgent ? static_cast<int>(m_pAgent->get_lifespan_status()) : -1);
            append_lavic_px4ctbr_step_trace(stage, detail);
        };
        trace_timer_stage("driver_timer_enter");

        iagnt::AgentLifeSpan  AgentLifeSpanstatus = m_pAgent->lifespan_status();
        auto lifespan_status = m_pAgent->get_lifespan_status();
        trace_timer_stage("driver_timer_after_lifespan");
        if( (lifespan_status == iagnt::Instagent::E_LIFESPAN_STATUS_INVALID_STOP_STEP) ||
            (lifespan_status == iagnt::Instagent::E_LIFESPAN_STATUS_INVALID_STOP_STEP_CLEAR_RES) ||
            (lifespan_status == iagnt::Instagent::E_LIFESPAN_STATUS_INVALID))
        {
            auto collect_posdata=[&]()
            {
                if(runningmode::RunningModeConfig::getInstance().should_collect_agent_position_record())
                {
                    EASY_FUNCTION(profiler::colors::DarkRed)
                    double lon = 0.0;
                    double lat = 0.0;
                    double hgt = 0.0;

                    double roll = 0.0;
                    double pitch = 0.0;
                    double azimuth = 0.0;
                    int ref = 0;
                    m_pAgent->position(lon, lat, hgt, ref);
                    m_pAgent->attitude(roll, pitch, azimuth);
                    double speed = m_pAgent->speed();
                    if (m_pAgent->mounting_parent() != nullptr)
                    {
                        speed = m_pAgent->mounting_parent()->speed();
                    }

                    ::msg::DebugInfo::msg_Debug_Agent_Pos _msg_Trans_pos;
                    _msg_Trans_pos.set_time_step(dt);
                    _msg_Trans_pos.set_path_length(m_pAgent->runtime_d());
                    _msg_Trans_pos.set_longitude(lon);
                    _msg_Trans_pos.set_latitude(lat);
                    _msg_Trans_pos.set_amsl(hgt);
                    _msg_Trans_pos.set_ref(ref);
                    _msg_Trans_pos.set_roll(roll);
                    _msg_Trans_pos.set_pitch(pitch);
                    _msg_Trans_pos.set_yaw(azimuth);
                    _msg_Trans_pos.set_speed(speed);
                    _msg_Trans_pos.set_agentkeyword(m_agentKeyword.toStdString());

                    ::msg::DebugInfo::E_DEBUG_STATUS_TYPE missionable = ::msg::DebugInfo::E_DEBUG_STATUS_TYPE_UNKNOWN;
                    ::msg::DebugInfo::E_DEBUG_STATUS_TYPE isnavigating = ::msg::DebugInfo::E_DEBUG_STATUS_TYPE_UNKNOWN;
                    iagnt::AgentLifeSpan  working_AgentLifeSpanstatus = iagnt::AgentLifeSpanInValid;
                    iagnt::Instagent::E_LIFESPAN_STATUS  clear_AgentLifeSpanstatus = iagnt::Instagent::E_LIFESPAN_STATUS_INVALID;
                    if(m_pAgent)
                    {
                        missionable = m_pAgent->missionable() ? ::msg::DebugInfo::E_DEBUG_STATUS_TYPE_ENABLE : ::msg::DebugInfo::E_DEBUG_STATUS_TYPE_DISABLE;
                        auto dynamics = m_pAgent->current_dynamics_or_null();
                        if(dynamics)
                        {
                            isnavigating = dynamics->is_navigating() ? ::msg::DebugInfo::E_DEBUG_STATUS_TYPE_ENABLE : ::msg::DebugInfo::E_DEBUG_STATUS_TYPE_DISABLE;
                        }

                        working_AgentLifeSpanstatus = AgentLifeSpanstatus;
                        clear_AgentLifeSpanstatus = lifespan_status;
                    }


                    _msg_Trans_pos.set_ismissionable(missionable);
                    _msg_Trans_pos.set_isnavigating(isnavigating);

                    _msg_Trans_pos.set_working_lifespan_status(working_AgentLifeSpanstatus);
                    _msg_Trans_pos.set_clear_lifespan_status(clear_AgentLifeSpanstatus);
                    if(m_pAgent && m_pAgent->mounting_parent() != nullptr)
                    {
                        _msg_Trans_pos.set_parent(m_pAgent->mounting_parent()->instagent_id());
                    }
                    else
                    {
                        _msg_Trans_pos.set_parent(0);
                    }

                    geactorhub::DriverPool::getInstance().append_debug_postionvar(::msg::DebugInfo::E_DEBUG_MESSAGECODE_AGENT_POS, m_pAgent->instagent_id(), std::move(_msg_Trans_pos));
                }
            };
            collect_posdata();


            m_bTimerValid.store(false);
            return;
        }
        if(m_pTransTool && m_pAgent->runtime_t() < m_entityRuntime && AgentLifeSpanstatus != iagnt::AgentLifeSpanInValid)
        {
            if(m_eagentType == E_AGENT_TYPE_SCENE)
            {
                m_timerdrivercount++;
                if(m_timerdrivercount>=1)
                {
                    m_bTimerValid.store(false);
                }
            }

            double lon = 0.0;
            double lat = 0.0;
            double hgt = 0.0;

            double roll = 0.0;
            double pitch = 0.0;
            double azimuth = 0.0;
            int ref = 0;


            bool bCurSpeedZero = m_pAgent->is_curr_speed_zero();

            auto refresh_motion_telemetry = [&]()
            {
                double currentSpeed = m_pAgent->speed();
                if (m_pAgent->mounting_parent() != nullptr)
                {
                    currentSpeed = m_pAgent->mounting_parent()->speed();
                }

                double currentDistance = m_pAgent->current_total_distance();
                auto dynamics = m_pAgent->current_dynamics_or_null();
                if(dynamics)
                {
                    if(dynamics->is_navigating())
                    {
                        if (fabs(currentDistance - 0.0) < EPSILON_7)
                        {
                            currentDistance = m_pAgent->runtime_d();
                        }
                    }
                }
                return std::tuple<double, double, double>{
                    currentSpeed,
                    currentDistance,
                    m_pAgent->summary_total_distance()};
            };

            auto [speed, curdist, sumdist] = refresh_motion_telemetry();
            trace_timer_stage("driver_timer_after_refresh_motion_telemetry");


            double fuel = 0.0;
            double cost = 0.0;
            if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
            {
                m_pAgent->varpool()->get_var_data<double>("fuel",fuel);
                m_pAgent->varpool()->get_var_data<double>("planecost",cost);
            }

            QString targetidstr;
            if(m_pAgent->varpool()->get_var_data_string("targetid",targetidstr))
            {
            }

            auto is_px4ctbr_crashed=[&]()->bool
            {
                return isPx4CtbrCrash(m_pAgent);
            };

            auto px4ctbr_trace_enabled=[&]()->bool
            {
                if(lavic_px4ctbr_step_trace_enabled())
                {
                    return true;
                }
                return isPx4CtbrAgentKey(m_agentKeyword)
                    || isPx4CtbrDynamics(m_pAgent, m_pAgent->current_dynamics_or_null());
            };

            auto px4ctbr_trace_detail=[&](const char* extra = nullptr)->QString
            {
                QString detail = QStringLiteral("driver_agent=%1 keyword=%2 runtime_t=%3 dt=%4")
                                     .arg(static_cast<qulonglong>(id()))
                                     .arg(m_agentKeyword)
                                     .arg(m_pAgent ? m_pAgent->runtime_t() : 0.0)
                                     .arg(dt);
                if(extra)
                {
                    detail += QStringLiteral(" ");
                    detail += QString::fromLatin1(extra);
                }
                return detail;
            };

            auto mark_px4ctbr_crashed=[&](E_ENTITY_PROPERTY &entitytype)
            {
                if(is_px4ctbr_crashed())
                {
                    PROPERTY_SET_RESERVED(entitytype, AGENT_ENTITY_PROPERTY_RESERVED_CRASHED);
                }
            };

            std::function<bool()> transmit_px4ctbr_crash_position;

            auto deal_step=[&](bool bStepAction)
            {
                /////////////////////////////////////////////////////////////////////////////////////////////////////////////
                if(bStepAction)
                {
                    if(transmit_px4ctbr_crash_position && transmit_px4ctbr_crash_position())
                    {
                        return;
                    }
                    m_pAgent->set_runtime_delta_t(dt);
                    m_pAgent->set_one_second_sim_step_second(heartbeat_one_second_sim_step_second);
                    m_pAgent->set_step_interval(step_interval);

                    {
                        ScopedPx4CtbrDriverTrace px4ctbr_stage(px4ctbr_trace_enabled(),
                                                               "driver_agent_step",
                                                               px4ctbr_trace_detail());
                        m_pAgent->step(lon, lat, hgt, ref, roll, pitch, azimuth);
                    }
                    {
                        ScopedPx4CtbrDriverTrace px4ctbr_stage(px4ctbr_trace_enabled(),
                                                               "driver_refresh_motion_telemetry",
                                                               px4ctbr_trace_detail());
                        std::tie(speed, curdist, sumdist) = refresh_motion_telemetry();
                    }
                    if(transmit_px4ctbr_crash_position && transmit_px4ctbr_crash_position())
                    {
                        return;
                    }
#if 0
#ifndef USING_COMMCLUSTERSERVICE_EXPORT_LIB
                    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
                    {
                        gaeacomm::LocationInformationBase _locationinfo{lon,
                            lat,
                            hgt,
                            ref,
                            geactorhub::ConfigManager::getInstance().sim_timestamp(),
                            speed,
                            roll,
                            pitch,
                            azimuth,
                            true
                        };
#ifdef USING_TRANS_BY_ECAL
                        gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateAgent_location(agent->instagent_id(), _locationinfo);
#else
                        gaeacomm::ConnectionRedis::update_agent_location(agent->instagent_id(),_locationinfo);
#endif
                    }
#endif
#endif
                }
                else
                {
                    m_pAgent->position(lon, lat, hgt, ref);
                    m_pAgent->attitude(roll, pitch, azimuth);
                }

                if(is_runtime_control_changed())
                {
                    return;
                }

                const auto &running_mode = runningmode::RunningModeConfig::getInstance();
                const bool sensingmedia_pipeline_enabled =
                    running_mode.get_USING_TRANS_MODE_SENSORDATA()
                    || running_mode.get_USING_TRANS_MODE_SMDINFODATA()
                    || running_mode.get_USING_DEAL_UPDATE_EVENT()
                    || running_mode.get_USING_DEAL_GENERATE_SENSE_BY_SWEEP()
                    || running_mode.get_MODE_USING_ECHO_GENERATE_DIRECT();
                const bool high_speed_sensing_throttle =
                    running_mode.get_USING_DEAL_HIGH_TRIPLE_SPEED()
                    && !running_mode.get_MODE_USING_939_MODE()
                    && geactorhub::ConfigManager::getInstance().runningspeed() > 1.0;
                const qint64 now_ms = QDateTime::currentMSecsSinceEpoch();
                bool refresh_sensingmedia_pipeline = sensingmedia_pipeline_enabled;
                if(refresh_sensingmedia_pipeline && high_speed_sensing_throttle)
                {
                    static constexpr qint64 kHighSpeedSensingPipelineIntervalMs = 500;
                    const bool forced_refresh =
                        m_bTrigger_intagent_smds_modify.load()
                        || m_bdeal_sense_update_immediately.load();
                    refresh_sensingmedia_pipeline =
                        forced_refresh
                        || m_last_sensingmedia_pipeline_timestamp_ms <= 0
                        || (now_ms - m_last_sensingmedia_pipeline_timestamp_ms) >= kHighSpeedSensingPipelineIntervalMs;
                }

                if(refresh_sensingmedia_pipeline)
                {
                    m_last_sensingmedia_pipeline_timestamp_ms = now_ms;
                    // Keep passive sensor coverage aligned with the platform state that is
                    // about to be published. Runtime-control aborts can otherwise leave the
                    // cached SMD polygon/H3 data behind the latest entity position.
                    ScopedPx4CtbrDriverTrace px4ctbr_stage(px4ctbr_trace_enabled(),
                                                           "driver_refresh_fieldmedia",
                                                           px4ctbr_trace_detail());
                    m_pAgent->refresh_fieldmedia(lon, lat, hgt, ref, false);
                }
                //                fuel = agent->attach_runtime_d();
                //                cost = agent->runtime_d();
                /////////////////////////////////////////////////////////////////////////////////////////////////////////////

                bool isHaveSensingMedia = false;
#if 1
                auto smdlist = m_pAgent->sensingmedia_indexes();

                {
                ScopedPx4CtbrDriverTrace px4ctbr_stage(px4ctbr_trace_enabled(),
                                                       "driver_sensingmedia_summary_scan",
                                                       px4ctbr_trace_detail());
                auto sensingmedia_indexes_itor1 = smdlist.begin();
                while(sensingmedia_indexes_itor1 != smdlist.end())
                {
                    if(is_runtime_control_changed())
                    {
                        return;
                    }

                    const ifldmd::SensingMediaIdType& sensingmedia_modsig_idtmp = sensingmedia_indexes_itor1->first;
                    ifldmd::InstSensingMedia * smd = m_pAgent->sensingmedia_or_null(sensingmedia_modsig_idtmp);
                    if(smd && smd->workingmode() != ifldmd::FMD_WKMD____SLEEP___)
                    {
                        const auto &hexlist = smd->h3indexlist_ref();
                        const auto &polygon = smd->polygon_ref();

                        if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT() && smd->workingmode() == ifldmd::FMD_WKMD_REFLECTION_ && ifldmd::WAVE_PTY_USAGE_ECHOSENSE == smd->usage_type())
                        {
                            if(!polygon.empty())
                            {
                                isHaveSensingMedia |= true;
                            }
                        }
                        else
                        {
                            if(!hexlist.empty() && !polygon.empty())
                            {
                                isHaveSensingMedia |= true;
                            }

                        }
                    }
                    sensingmedia_indexes_itor1++;
                }
                }

                if(is_runtime_control_changed())
                {
                    return;
                }

                if(m_eagentType == E_AGENT_TYPE_SCENE)
                {
                    E_ENTITY_PROPERTY entitytype = isHaveSensingMedia ? AGENT_ENTITY_PROPERTY_SENSOR : AGENT_ENTITY_PROPERTY_NORMAL;
                    mark_px4ctbr_crashed(entitytype);
                    ScopedPx4CtbrDriverTrace px4ctbr_stage(px4ctbr_trace_enabled(),
                                                           "driver_transmit_posatt_primary_scene",
                                                           px4ctbr_trace_detail());
                    m_pTransTool->transmitEntityPosAttData(m_pAgent, id(),m_agentKeyword+"_"+targetidstr, m_agentEntityId, lat, lon, hgt, ref, roll, pitch, azimuth, speed, curdist, sumdist, fuel, cost, entitytype, false, (m_pAgent->mounting_parent() == nullptr ? false : true));
                }
                else
                {
                    //if (!bCurSpeedZero)
                    {
                        E_ENTITY_PROPERTY entitytype = isHaveSensingMedia ? AGENT_ENTITY_PROPERTY_SENSOR : AGENT_ENTITY_PROPERTY_NORMAL;
                        bool bAttached = (m_pAgent->mounting_parent() == nullptr) ? false : true;
                        if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
                        {
                            int32_t runningtypeval;
                            bool bok = false;
                            switch (iagnt::InstagentScriptBase::get_script_version())
                            {
                            case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
                            {
                                double runningtypeval_d = 0.0;
                                bok = m_pAgent->varpool()->get_var_data<double>("runningtype", runningtypeval_d);
                                runningtypeval = runningtypeval_d;
                            }
                            break;
                            case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
                            {
                                bok = m_pAgent->varpool()->get_var_data<int32_t>("runningtype", runningtypeval);
                            }
                            break;
                            default:
                                break;
                            }
                            if(bok)
                            {
                                if(runningtypeval == 1)
                                {
                                    PROPERTY_SET_RESERVED(entitytype, AGENT_ENTITY_PROPERTY_RESERVED_TYPE1);
                                    QString waypointsname;
                                    if(m_pAgent->varpool()->get_var_data_string("curwaypoints",waypointsname) && waypointsname == "TrackingEx")
                                    {
                                        bAttached = true;
                                    }
                                }
                                else if(runningtypeval == -1)
                                {
                                    PROPERTY_SET_RESERVED(entitytype, AGENT_ENTITY_PROPERTY_RESERVED_TYPE2);
                                }
                            }
                        }
                        mark_px4ctbr_crashed(entitytype);
                        ScopedPx4CtbrDriverTrace px4ctbr_stage(px4ctbr_trace_enabled(),
                                                               "driver_transmit_posatt_primary_agent",
                                                               px4ctbr_trace_detail());
                        m_pTransTool->transmitEntityPosAttData(m_pAgent, id(),m_agentKeyword+"_"+targetidstr, m_agentEntityId, lat, lon, hgt, ref, roll, pitch, azimuth, speed, curdist, sumdist, fuel, cost, entitytype, false, bAttached);
                    }
                }

                if(refresh_sensingmedia_pipeline)
                {
                ScopedPx4CtbrDriverTrace px4ctbr_stage(px4ctbr_trace_enabled(),
                                                       "driver_refresh_sensingmedia_pipeline",
                                                       px4ctbr_trace_detail());
                auto refresh_sensingmedia_from_current_platform = [&](ifldmd::InstSensingMedia *smd) {
                    if(!smd || !smd->fieldmedia() || !smd->fieldmedia()->passive())
                    {
                        return;
                    }

                    auto smd_settings = smd->settings();
                    if(!smd_settings)
                    {
                        return;
                    }

                    double sensor_roll = 0.0;
                    double sensor_pitch = 0.0;
                    double sensor_azimuth = 0.0;
                    iagnt::InstagentUtilities::agent_attitude_to_fieldmedia_attitude(roll,
                                                                                     pitch + smd_settings->pch(),
                                                                                     azimuth + smd_settings->azm(),
                                                                                     sensor_roll,
                                                                                     sensor_pitch,
                                                                                     sensor_azimuth);
                    smd->sense(lon, lat, hgt, ref, sensor_pitch, sensor_azimuth);
                };

                auto sensingmedia_indexes_itor = smdlist.begin();
                while(sensingmedia_indexes_itor != smdlist.end())
                {
                    if(is_runtime_control_changed())
                    {
                        return;
                    }

                    const ifldmd::SensingMediaIdType& sensingmedia_modsig_idtmp = sensingmedia_indexes_itor->first;
                    const ifldmd::FieldMediaIndexType& field_media_id = std::get<0>(sensingmedia_indexes_itor->second);
                    ifldmd::InstSensingMedia * smd = m_pAgent->sensingmedia_or_null(sensingmedia_modsig_idtmp);
                    if(smd && smd->workingmode() != ifldmd::FMD_WKMD____SLEEP___)
                    {
                        refresh_sensingmedia_from_current_platform(smd);

                        ifldmd::SensingMediaIdType sensingmedia_modsig_id = smd->modulation_sig();
                        ifldmd::WAVE_PTY_USAGE_TYPE usage_type = smd->usage_type();
                        ifldmd::SensingMediaIdType sensingmedia_instagentid_map_ulid = smd->sensingmedia_ulid();
                        //                        bool bUpdate = smd->isUpdate();
                        const bool bSensingMediaUpdated = smd->isUpdate();
                        auto hexlist = smd->h3indexlist();
                        auto polygon = smd->polygon();
                        double sensor_direction_pitch = smd->get_sensor_direction_pitch();
                        double sensor_direction_azimuth = smd->get_sensor_direction_azimuth();

                        ifldmd::InstSensingMediaSettingsBase * pInstSensingMediaSettingsBase = smd->settings();

                        if(ifldmd::WAVE_PTY_USAGE_ECHOSENSE == usage_type
                            && is_echosense_smd_removed(sensingmedia_instagentid_map_ulid, id()))
                        {
                            append_lavic_ooda_chain_log(QStringLiteral("echo_field_tx_suppressed_after_remove"),
                                                        QStringLiteral("path=timer driver_id=%1 agent=%2 source_smd=%3 modsig=%4 usage=%5 hex=%6 polygon=%7 runtime=%8")
                                                            .arg(id())
                                                            .arg(m_pAgent->instagent_id())
                                                            .arg(sensingmedia_instagentid_map_ulid)
                                                            .arg(sensingmedia_modsig_id)
                                                            .arg(static_cast<int>(usage_type))
                                                            .arg(static_cast<qulonglong>(hexlist.size()))
                                                            .arg(static_cast<qulonglong>(polygon.size()))
                                                            .arg(m_pAgent->runtime_t()));
                            HEXIDX_ARRAY empty_hex;
                            std::vector<transdata_param_seq_polygon> empty_polygon;
                            double empty_pitch = 0.0;
                            double empty_azimuth = 0.0;
                            smd->set_old_sensingmedia_data(std::move(empty_hex),
                                                           std::move(empty_polygon),
                                                           std::move(empty_pitch),
                                                           std::move(empty_azimuth));
                            smd->set_last_speed(0.0);
                            smd->set_update_timestamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
                            const int workingmode_before_sleep = static_cast<int>(smd->workingmode());
                            smd->set_workingmode(ifldmd::FMD_WKMD____SLEEP___);
                            smd->set_valid(false);
                            append_lavic_ooda_chain_log(QStringLiteral("echo_field_smd_slept_after_remove"),
                                                        QStringLiteral("path=timer driver_id=%1 agent=%2 source_smd=%3 modsig=%4 workingmode_before=%5 workingmode_after=%6 valid=%7")
                                                            .arg(id())
                                                            .arg(m_pAgent->instagent_id())
                                                            .arg(sensingmedia_instagentid_map_ulid)
                                                            .arg(sensingmedia_modsig_id)
                                                            .arg(workingmode_before_sleep)
                                                            .arg(static_cast<int>(smd->workingmode()))
                                                            .arg(smd->is_valid() ? 1 : 0));
                            sensingmedia_indexes_itor++;
                            continue;
                        }

                        auto send_last_sensor_data=[&](const int &slient_time_gap){
                            HEXIDX_ARRAY _lstHexidxlist;
                            std::vector<transdata_param_seq_polygon> _lstpolygon;
                            double _lstsensor_direction_pitch = 0;
                            double _lstsensor_direction_azimuth = 0;
                            smd->get_old_sensingmedia_data(_lstHexidxlist, _lstpolygon,_lstsensor_direction_pitch,_lstsensor_direction_azimuth);
                            m_pTransTool->transmitSensorData(id(),
                                                             sensingmedia_instagentid_map_ulid,
                                                             field_media_id,
                                                             sensingmedia_modsig_id,
                                                             lat,
                                                             lon,
                                                             _lstHexidxlist,
                                                             _lstpolygon,
                                                             _lstsensor_direction_pitch,
                                                             _lstsensor_direction_azimuth,
                                                             pInstSensingMediaSettingsBase,
                                                             (uint8_t)usage_type,
                                                             slient_time_gap,
                                                             smd);
                        };

                        auto send_cur_new_sensor_data=[&](const int &slient_time_gap){
                            m_pTransTool->transmitSensorData(id(),
                                                             sensingmedia_instagentid_map_ulid,
                                                             field_media_id,
                                                             sensingmedia_modsig_id,
                                                             lat,
                                                             lon,
                                                             hexlist,
                                                             polygon,
                                                             sensor_direction_pitch,
                                                             sensor_direction_azimuth,
                                                             pInstSensingMediaSettingsBase,
                                                             (uint8_t)usage_type,
                                                             slient_time_gap,
                                                             smd);
                        };


                        if(ifldmd::WAVE_PTY_USAGE_ECHOSENSE != usage_type)
                        {
                            if(!hexlist.empty() && !polygon.empty())
                            {
                                //当前次速度不为0
                                if(!bCurSpeedZero)
                                {
                                    //上次速度为0，则将旧的六边形索引刷新一次，将其改为超时消失的状态的，且将新的六边形索引应用
                                    if(smd->is_last_speed_zero())
                                    {
                                        if(smd->is_need_update(hexlist))
                                        {
                                            send_last_sensor_data(m_running_slient_time_gap);
                                        }
                                    }
                                    //传输场信息
                                    send_cur_new_sensor_data(m_running_slient_time_gap);

                                    smd->set_old_sensingmedia_data(std::move(hexlist), std::move(polygon),std::move(sensor_direction_pitch), std::move(sensor_direction_azimuth));
                                    smd->set_update_timestamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
                                    smd->set_last_speed(m_pAgent->speed());
                                }
                                else
                                {
                                    //当前次速度为0,上次速度不为0，则将当次六边形索引记录，且将六边形索引状态设置为超时不消失的状态的，减少重复数据的传输
                                    if(!smd->is_last_speed_zero())
                                    {
                                        if(smd->is_need_update(HEXIDX_ARRAY()))
                                        {
                                            send_last_sensor_data(SENSING_MEDIA_UNCHANGE_UPDATE_INTERVAL+300);
                                        }
                                    }
                                    else
                                    {
                                        if(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs() - smd->lst_update_timestamp() > SENSING_MEDIA_UNCHANGE_UPDATE_INTERVAL)
                                        {
                                            if(smd->is_need_update(hexlist))
                                            {
                                                send_last_sensor_data(m_running_slient_time_gap);
                                            }

                                            send_cur_new_sensor_data(SENSING_MEDIA_UNCHANGE_UPDATE_INTERVAL+300);
                                            smd->set_update_timestamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
                                        }
                                    }
                                    smd->set_old_sensingmedia_data(std::move(hexlist), std::move(polygon),std::move(sensor_direction_pitch), std::move(sensor_direction_azimuth));
                                    smd->set_last_speed(m_pAgent->speed());
                                }
                                isHaveSensingMedia |= true;
                            }
                        }
                        else
                        {
#ifndef DISABLE_STEP_REFRESH_ECHOSENCE
                            const double current_sim_timestamp = geactorhub::ConfigManager::getInstance().sim_timestamp();
                            double latest_event_sim_timestamp = 0.0;
                            size_t cached_event_count = 0;
                            bool already_suppressed = false;
                            is_echo_sensingmedia_output_stale(sensingmedia_instagentid_map_ulid,
                                                              current_sim_timestamp,
                                                              false,
                                                              latest_event_sim_timestamp,
                                                              cached_event_count,
                                                              already_suppressed);
                            if(already_suppressed)
                            {
                                sensingmedia_indexes_itor++;
                                continue;
                            }
                            if(bSensingMediaUpdated)
                            {
                                if(smd->is_last_speed_zero())
                                {
                                    //上次速度为0，则将旧的六边形索引刷新一次，将其改为超时消失的状态的，且将新的六边形索引应用
                                    if(smd->is_need_update(hexlist))
                                    {
                                        send_last_sensor_data(m_running_slient_time_gap);
                                    }
                                }
                                //传输场信息
                                send_cur_new_sensor_data(m_running_slient_time_gap);

                                smd->set_old_sensingmedia_data(std::move(hexlist), std::move(polygon),std::move(sensor_direction_pitch), std::move(sensor_direction_azimuth));
                                smd->set_last_speed(1.0);
                                smd->set_update_timestamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
                            }
                            else
                            {
                                if(!smd->is_last_speed_zero())
                                {
                                    if(smd->is_need_update(HEXIDX_ARRAY()))
                                    {
                                        send_last_sensor_data(SENSING_MEDIA_UNCHANGE_UPDATE_INTERVAL+300);
                                    }
                                }
                                else
                                {
                                    if(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs() - smd->lst_update_timestamp() > SENSING_MEDIA_UNCHANGE_UPDATE_INTERVAL)
                                    {
                                        if(smd->is_need_update(hexlist))
                                        {
                                            send_last_sensor_data(m_running_slient_time_gap);
                                        }
                                        send_cur_new_sensor_data(SENSING_MEDIA_UNCHANGE_UPDATE_INTERVAL+300);
                                        smd->set_update_timestamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
                                    }
                                }
                                smd->set_old_sensingmedia_data(std::move(hexlist), std::move(polygon),std::move(sensor_direction_pitch), std::move(sensor_direction_azimuth));
                                smd->set_last_speed(0.0);
                            }
#endif
                        }
                    }
                    sensingmedia_indexes_itor++;
                }
////////////////////////////////////////////////////////////////////////////////////////
                }
#endif
#ifdef GENERATE_SAPCE
                if(isHaveSensingMedia)
                {
                    TYPE_ULID space_id = 0x00;
                    auto mapitor = std::find_if(m_space_index_map.begin(),
                                                m_space_index_map.end(),
                                                [&](const std::unordered_map<uint64_t, uint64_t>::value_type & vt){
                                                    return  vt.first == id();
                                                });
                    if(mapitor != m_space_index_map.end())
                    {
                        space_id = mapitor->second;
                    }
                    else
                    {
                        TYPE_ULID space_id = gng::GengineCommon::generate_random_positive_uint64();

                        m_space_index_map.insert(std::make_pair(id(),space_id));
                    }
                    m_pTransTool->transmitSpaceSensorData(id(), space_id,space_id,space_id, lat, lon, hgt, ref, roll, pitch, azimuth, false);
                }
#endif
                if(!m_modelAbstracted.empty() && false)
                {
#ifdef SHOW_MODELABSTRACTED

                    //                if (!bCurSpeedZero)
                    //                {
                    auto _modelAbstracted_itor = m_modelAbstracted.begin();
                    while(_modelAbstracted_itor != m_modelAbstracted.end())
                    {
                        if(is_runtime_control_changed())
                        {
                            return;
                        }

                        TYPE_ULID modelAbstracted_id = _modelAbstracted_itor->first;
                        const tagmodelAbstracted& _modelAbstracted = _modelAbstracted_itor->second;
                        if(!_modelAbstracted.abstProfileCarteXY.empty())
                        {
                            //std::cout<<"abstProfileCarteXY size "<<_modelAbstracted.abstProfileCarteXY.size()<<std::endl;
                            auto _modelAbstractedInfos_itor = m_modelAbstractedInfos.find(modelAbstracted_id);
                            if(_modelAbstractedInfos_itor == m_modelAbstractedInfos.end())
                            {
                                modelAbstractedInfo _modelAbstractedInfotmp;
                                m_modelAbstractedInfos.insert(std::make_pair(modelAbstracted_id, std::move(_modelAbstractedInfotmp)));
                            }

                            modelAbstractedInfo &_modelAbstractedInfo = m_modelAbstractedInfos.at(modelAbstracted_id);

                            HEXIDX_ARRAY h3indexlist;
                            //                        h3indexlist.resize(_modelAbstracted.abstProfileCarteXY.size());
                            std::vector<transdata_param_seq_polygon> _polygon;

                            double sensor_direction_pitch = 0;
                            double sensor_direction_azimuth = 0;
                            ifldmd::InstSensingMediaSettingsBase * pInstSensingMediaSettingsBase = nullptr;
                            m_pTransTool->transmitCarteXYSpaceSensorListData(id(),
                                                                             modelAbstracted_id,
                                                                             modelAbstracted_id,
                                                                             modelAbstracted_id,
                                                                             ifldmd::WAVE_PTY_USAGE_SPACEOVLP-1,
                                                                             _modelAbstracted.abstProfileCarteXY,
                                                                             _modelAbstracted.abstProfileResolution,
                                                                             lat,
                                                                             lon,
                                                                             hgt,
                                                                             ref,
                                                                             roll,
                                                                             pitch,
                                                                             azimuth,
                                                                             false,
                                                                             h3indexlist,
                                                                             _polygon,
                                                                             sensor_direction_pitch,
                                                                             sensor_direction_azimuth);


                            //当前次速度不为0
                            if(!bCurSpeedZero)
                            {
                                //上次速度为0，则将旧的六边形索引刷新一次，将其改为超时消失的状态的，且将新的六边形索引应用
                                if(m_blstCurSpeedZero)
                                {
                                    _modelAbstractedInfo.isNeedUpdate(m_pTransTool, h3indexlist,id(),modelAbstracted_id, modelAbstracted_id, modelAbstracted_id, lat, lon, ifldmd::WAVE_PTY_USAGE_SPACEOVLP-1, 60);
                                }
                                //传输场信息

                                m_pTransTool->transmitSensorData(id(),
                                                                 modelAbstracted_id,
                                                                 modelAbstracted_id,
                                                                 modelAbstracted_id,
                                                                 lat,
                                                                 lon,
                                                                 h3indexlist,
                                                                 _polygon,
                                                                 sensor_direction_pitch,
                                                                 sensor_direction_azimuth,
                                                                 pInstSensingMediaSettingsBase,
                                                                 ifldmd::WAVE_PTY_USAGE_SPACEOVLP-1,
                                                                 60,
                                                                 nullptr);
                                _modelAbstractedInfo.setData(std::move(h3indexlist), std::move(_polygon),std::move(sensor_direction_pitch),std::move(sensor_direction_azimuth));
                                m_blstCurSpeedZero = bCurSpeedZero;
                                _modelAbstractedInfo.m_lstUpdateTimeStamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();

                            }
                            else
                            {
                                //当前次速度为0,上次速度不为0，则将当次六边形索引记录，且将六边形索引状态设置为超时不消失的状态的，减少重复数据的传输
                                if(!m_blstCurSpeedZero)
                                {
                                    _modelAbstractedInfo.isNeedUpdate(m_pTransTool, HEXIDX_ARRAY(),id(),modelAbstracted_id, modelAbstracted_id, modelAbstracted_id, lat, lon, ifldmd::WAVE_PTY_USAGE_SPACEOVLP-1, SENSING_MEDIA_UNCHANGE_UPDATE_INTERVAL+300);
                                }
                                else
                                {
                                    if(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs() - _modelAbstractedInfo.m_lstUpdateTimeStamp > SENSING_MEDIA_UNCHANGE_UPDATE_INTERVAL)
                                    {
                                        _modelAbstractedInfo.isNeedUpdate(m_pTransTool, h3indexlist,id(),modelAbstracted_id, modelAbstracted_id, modelAbstracted_id, lat, lon, ifldmd::WAVE_PTY_USAGE_SPACEOVLP-1, 60);
                                        m_pTransTool->transmitSensorData(id(),
                                                                         modelAbstracted_id,
                                                                         modelAbstracted_id,
                                                                         modelAbstracted_id,
                                                                         lat,
                                                                         lon,
                                                                         h3indexlist,
                                                                         _polygon,
                                                                         sensor_direction_pitch,
                                                                         sensor_direction_azimuth,
                                                                         pInstSensingMediaSettingsBase,
                                                                         ifldmd::WAVE_PTY_USAGE_SPACEOVLP-1,
                                                                         SENSING_MEDIA_UNCHANGE_UPDATE_INTERVAL+300,
                                                                         nullptr);
                                        _modelAbstractedInfo.m_lstUpdateTimeStamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
                                    }
                                }
                                _modelAbstractedInfo.setData(std::move(h3indexlist), std::move(_polygon),std::move(sensor_direction_pitch),std::move(sensor_direction_azimuth));
                                m_blstCurSpeedZero = bCurSpeedZero;
                            }

                            isHaveSensingMedia = true;
                        }

                        if (!bCurSpeedZero)
                        {
                            if(!_modelAbstracted.abstProfileLonLat.empty())
                            {
                                auto isCloseToZero=[](double value, double epsilon = 1e-8)->bool{
                                    return std::fabs(value) < epsilon;
                                };
                                bool bSet = false;
                                for(auto geolatlngs:_modelAbstracted.abstProfileLonLat)
                                {
                                    std::vector<LAT_LNG> latlngs_boundary;
                                    for (int i = 0; i < geolatlngs.size(); i++)
                                    {
                                        if(isCloseToZero(lat) && isCloseToZero(lon))
                                        {
                                            lat = geolatlngs.at(i).lat;
                                            lon = geolatlngs.at(i).lng;
                                            bSet = true;
                                        }
                                        break;
                                    }
                                    if(bSet)
                                    {
                                        break;
                                    }
                                }
                                m_pTransTool->transmitLatLngSpaceSensorListData(id(), modelAbstracted_id,modelAbstracted_id,modelAbstracted_id,ifldmd::WAVE_PTY_USAGE_SPACEOVLP-1,_modelAbstracted.abstProfileLonLat,_modelAbstracted.abstProfileResolution, lat, lon, hgt, ref, roll, pitch, azimuth, false);
                                isHaveSensingMedia = true;
                            }
                        }
                        _modelAbstracted_itor++;
                    }
                    //                }


                    if(m_eagentType == E_AGENT_TYPE_SCENE)
                    {
                        E_ENTITY_PROPERTY entitytype = isHaveSensingMedia ? AGENT_ENTITY_PROPERTY_SENSOR : AGENT_ENTITY_PROPERTY_NORMAL;
                        mark_px4ctbr_crashed(entitytype);
                        {
                            ScopedPx4CtbrDriverTrace px4ctbr_stage(px4ctbr_trace_enabled(),
                                                                   "driver_transmit_posatt_scene",
                                                                   px4ctbr_trace_detail());
                            m_pTransTool->transmitEntityPosAttData(m_pAgent, id(),m_agentKeyword, m_agentEntityId, lat, lon, hgt, ref, roll, pitch, azimuth, speed, curdist, sumdist, fuel,cost, entitytype , false, (m_pAgent->mounting_parent() == nullptr ? false : true));
                        }
                    }
                    else
                    {
                        //if (!bCurSpeedZero)
                        {
                            E_ENTITY_PROPERTY entitytype = isHaveSensingMedia ? AGENT_ENTITY_PROPERTY_SENSOR : AGENT_ENTITY_PROPERTY_NORMAL;
                            bool bAttached = m_pAgent->mounting_parent() == nullptr ? false : true;
                            if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
                            {
                                int32_t runningtypeval;
                                bool bok = false;
                                switch (iagnt::InstagentScriptBase::get_script_version())
                                {
                                case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
                                {
                                    double runningtypeval_d = 0.0;
                                    bok = m_pAgent->varpool()->get_var_data<double>("runningtype", runningtypeval_d);
                                    runningtypeval = runningtypeval_d;
                                }
                                break;
                                case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
                                {
                                    bok = m_pAgent->varpool()->get_var_data<int32_t>("runningtype", runningtypeval);
                                }
                                break;
                                default:
                                    break;
                                }
                                if(bok)
                                {
                                    if(runningtypeval == 1)
                                    {
                                        PROPERTY_SET_RESERVED(entitytype, AGENT_ENTITY_PROPERTY_RESERVED_TYPE1);
                                        QString waypointsname;
                                        if(m_pAgent->varpool()->get_var_data_string("curwaypoints",waypointsname) && waypointsname == "TrackingEx")
                                        {
                                            bAttached = true;
                                        }
                                    }
                                    else if(runningtypeval == -1)
                                    {
                                        PROPERTY_SET_RESERVED(entitytype, AGENT_ENTITY_PROPERTY_RESERVED_TYPE2);
                                    }
                                }
                            }
                            mark_px4ctbr_crashed(entitytype);
                            {
                                ScopedPx4CtbrDriverTrace px4ctbr_stage(px4ctbr_trace_enabled(),
                                                                       "driver_transmit_posatt_agent",
                                                                       px4ctbr_trace_detail());
                                m_pTransTool->transmitEntityPosAttData(m_pAgent, id(),m_agentKeyword+"_"+targetidstr, m_agentEntityId, lat, lon, hgt, ref, roll, pitch, azimuth, speed, curdist, sumdist, fuel, cost, entitytype, false, bAttached);
                            }
                        }
                    }
#else
                    m_pTransTool->transmitEntityPosAttData(id(),m_agentKeyword+"_"+targetidstr, m_agentEntityId, m_agentEntityLabel,id(), lat, lon, hgt, ref, roll, pitch, azimuth,speed, curdist, sumdist, fuel, isHaveSensingMedia, false);
#endif
                }
                else
                {
#if 0
                    if(m_eagentType == E_AGENT_TYPE_SCENE)
                    {
                        m_pTransTool->transmitEntityPosAttData(id(), m_agentEntityId, lat, lon, hgt, ref, roll, pitch, azimuth, speed, curdist, sumdist, fuel, cost, isHaveSensingMedia ? AGENT_ENTITY_PROPERTY_SENSOR : AGENT_ENTITY_PROPERTY_NORMAL, false);
                    }
                    else
                    {
                        //if (!bCurSpeedZero)
                        {
                            E_ENTITY_PROPERTY entitytype = isHaveSensingMedia ? AGENT_ENTITY_PROPERTY_SENSOR : AGENT_ENTITY_PROPERTY_NORMAL;
                            if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
                            {
                                int32_t runningtypeval;
                                bool bok = false;
                                switch (iagnt::InstagentScriptBase::get_script_version())
                                {
                                case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
                                {
                                    double runningtypeval_d = 0.0;
                                    bok = agent->varpool()->get_var_data<double>("runningtype", runningtypeval_d);
                                    runningtypeval = runningtypeval_d;
                                }
                                break;
                                case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
                                {
                                    bok = agent->varpool()->get_var_data<int32_t>("runningtype", runningtypeval);
                                }
                                break;
                                default:
                                    break;
                                }
                                if(bok)
                                {
                                    if(runningtypeval == 1)
                                    {
                                        PROPERTY_SET_RESERVED(entitytype, AGENT_ENTITY_PROPERTY_RESERVED_TYPE1);
                                    }
                                    else if(runningtypeval == -1)
                                    {
                                        PROPERTY_SET_RESERVED(entitytype, AGENT_ENTITY_PROPERTY_RESERVED_TYPE2);
                                    }
                                }
                            }
                            m_pTransTool->transmitEntityPosAttData(id(), m_agentEntityId, lat, lon, hgt, ref, roll, pitch, azimuth, speed, curdist, sumdist, fuel, cost, entitytype, false);
                        }
                    }
#endif
                }

                {
                    ScopedPx4CtbrDriverTrace px4ctbr_stage(px4ctbr_trace_enabled(),
                                                           "driver_deal_sence_poi",
                                                           px4ctbr_trace_detail());
                    deal_sence_poi(lon, lat,azimuth, ref, speed, curdist, sumdist, fuel, cost, false);
                }

                /////////////////////////////////////////////////////////////////////////////////////////////////////////////
            };

            transmit_px4ctbr_crash_position = [&]()->bool
            {
                if(!is_px4ctbr_crashed())
                {
                    return false;
                }
                m_pAgent->set_lifespan_status(iagnt::Instagent::E_LIFESPAN_STATUS_INVALID_STOP_STEP);

                bool isHaveSensingMedia = false;
                auto smdlist = m_pAgent->sensingmedia_indexes();
                auto sensingmedia_indexes_itor = smdlist.begin();
                while(sensingmedia_indexes_itor != smdlist.end())
                {
                    const ifldmd::SensingMediaIdType& sensingmedia_modsig_idtmp = sensingmedia_indexes_itor->first;
                    ifldmd::InstSensingMedia * smd = m_pAgent->sensingmedia_or_null(sensingmedia_modsig_idtmp);
                    if(smd && smd->workingmode() != ifldmd::FMD_WKMD____SLEEP___)
                    {
                        const auto &hexlist = smd->h3indexlist_ref();
                        const auto &polygon = smd->polygon_ref();
                        if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT()
                           && smd->workingmode() == ifldmd::FMD_WKMD_REFLECTION_
                           && ifldmd::WAVE_PTY_USAGE_ECHOSENSE == smd->usage_type())
                        {
                            if(!polygon.empty())
                            {
                                isHaveSensingMedia = true;
                                break;
                            }
                        }
                        else if(!hexlist.empty() && !polygon.empty())
                        {
                            isHaveSensingMedia = true;
                            break;
                        }
                    }
                    sensingmedia_indexes_itor++;
                }

                E_ENTITY_PROPERTY entitytype = isHaveSensingMedia
                    ? AGENT_ENTITY_PROPERTY_SENSOR
                    : AGENT_ENTITY_PROPERTY_NORMAL;
                PROPERTY_SET_RESERVED(entitytype, AGENT_ENTITY_PROPERTY_RESERVED_CRASHED);

                {
                    std::stringstream ss;
                    ss << "px4ctbr crash position transmit agent=" << id()
                       << " dynamics_key=" << m_pAgent->current_dynamics_keyname().toStdString()
                       << " lifespan=" << static_cast<int>(m_pAgent->lifespan_status())
                       << " clear_lifespan=" << static_cast<int>(m_pAgent->get_lifespan_status())
                       << " sensor_property=0x" << std::hex << static_cast<UINT32>(entitytype)
                       << std::dec
                       << " reserved=" << PROPERTY_GET_RESERVED(entitytype);
                    LOG_PRINT_STR_EX(QString::fromStdString(ss.str()));
                }

                m_pAgent->position(lon, lat, hgt, ref);
                m_pAgent->attitude(roll, pitch, azimuth);

                {
                    ScopedPx4CtbrDriverTrace px4ctbr_stage(px4ctbr_trace_enabled(),
                                                           "driver_transmit_px4ctbr_crash_position",
                                                           px4ctbr_trace_detail());
                    m_pTransTool->transmitEntityPosAttData(m_pAgent,
                                                           id(),
                                                           m_agentKeyword + "_" + targetidstr,
                                                           m_agentEntityId,
                                                           lat,
                                                           lon,
                                                           hgt,
                                                           ref,
                                                           roll,
                                                           pitch,
                                                           azimuth,
                                                           0.0,
                                                           curdist,
                                                           sumdist,
                                                           fuel,
                                                           cost,
                                                           entitytype,
                                                           false,
                                                           (m_pAgent->mounting_parent() != nullptr));
                }
                m_bTimerValid.store(false);
                return true;
            };

            switch (AgentLifeSpanstatus) {
            case iagnt::AgentLifeSpanExited:
            {
                trace_timer_stage("driver_timer_lifespan_exited");
                if(transmit_px4ctbr_crash_position())
                {
                    return;
                }
                if(m_eagentType == E_AGENT_TYPE_SCENE)
                {
                    m_bTimerValid.store(false);
                    deal_sence_poi(lon, lat, azimuth, ref, speed, curdist, sumdist,fuel, cost, true);
                }
                else
                {
                    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
                    {
                        int32_t runningtypeval;
                        bool bok = false;
                        switch (iagnt::InstagentScriptBase::get_script_version())
                        {
                        case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
                        {
                            double runningtypeval_d = 0.0;
                            bok = m_pAgent->varpool()->get_var_data<double>("runningtype", runningtypeval_d);
                            runningtypeval = runningtypeval_d;
                        }
                        break;
                        case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
                        {
                            bok = m_pAgent->varpool()->get_var_data<int32_t>("runningtype", runningtypeval);
                        }
                        break;
                        default:
                            break;
                        }
                        bool bTimerInvalid = true;
                        if(bok)
                        {
                            if(runningtypeval == 1)
                            {
                                QString waypointsname;
                                if(m_pAgent->varpool()->get_var_data_string("curwaypoints",waypointsname) && waypointsname == "Tracking")
                                {
                                    auto wpk = m_pAgent->wpk_by_keyword_or_null("TrackingEx");
                                    if (wpk)
                                    {
                                        auto cur_dyn = m_pAgent->current_dynamics_or_null();
                                        if (cur_dyn)
                                        {
                                            cur_dyn->load_handover_position_and_attitude();
                                            QJsonObject wpkjo;
                                            wpk->to_json(wpkjo);
//                                            qDebug()<<" wps "<<wpkjo;
                                            cur_dyn->prepare_and_shift_mode(cur_dyn->get_mode_default()+1, wpkjo);
//                                            cur_dyn->update_runtime_major_waypoints(wpkjo);
                                            QStringList errors;
                                            cur_dyn->prepare(errors);
                                            if (!errors.isEmpty())
                                            {
                                                qDebug()<<" wps prepare error";
                                            }
                                            else
                                            {
                                                bTimerInvalid = false;
                                            }
                                            m_pAgent->varpool()->set_var_data<QString>("curwaypoints","TrackingEx");
                                            double cruisespeed = 256.0;
                                            if(m_pAgent->varpool()->get_var_data<double>("cruisespeed",cruisespeed))
                                            {
                                                m_pAgent->set_speed(cruisespeed);
                                            }
                                        }
                                    }
                                    if(bTimerInvalid)
                                    {
                                        clear_();
                                        //agent->clear_all_resource();
                                        remove_repeat_period_action_events();
                                        m_pAgent->clear_reuse_resource();
                                    }
                                    else
                                    {
                                        auto smdlist = m_pAgent->sensingmedia_indexes();
                                        auto sensingmedia_indexes_itor = smdlist.begin();
                                        while(sensingmedia_indexes_itor != smdlist.end())
                                        {
                                            const ifldmd::SensingMediaIdType& sensingmedia_modsig_id = sensingmedia_indexes_itor->first;
                                            ifldmd::InstSensingMedia * smd = m_pAgent->sensingmedia_or_null(sensingmedia_modsig_id);
                                            if(smd /*&& smd->workingmode() != ifldmd::FMD_WKMD____SLEEP___*/)
                                            {
                                                smd->set_workingmode(ifldmd::FMD_WKMD____SLEEP___);
                                            }
                                            sensingmedia_indexes_itor++;
                                        }

                                        clear_sensingmedia();

                                        remove_repeat_period_action_events();
                                        m_pAgent->clear_reuse_resource_exclude_dynamics();
                                    }
                                }
                                else
                                {
                                    clear_();
                                    //agent->clear_all_resource();
                                    remove_repeat_period_action_events();
                                    m_pAgent->clear_reuse_resource();
                                }
                            }
                            else
                            {
                                clear_sensingmedia();

                                E_ENTITY_PROPERTY entitytype = AGENT_ENTITY_PROPERTY_NORMAL;
                                PROPERTY_SET_RESERVED(entitytype, AGENT_ENTITY_PROPERTY_RESERVED_TYPE2);
                                m_pAgent->position(lon, lat, hgt, ref);
                                m_pAgent->attitude(roll, pitch, azimuth);

                                m_pTransTool->transmitEntityPosAttData(m_pAgent, id(),m_agentKeyword+"_"+targetidstr, m_agentEntityId, lat, lon, hgt, ref, roll, pitch, azimuth, 0, curdist, sumdist, fuel,cost, entitytype, false, (m_pAgent->mounting_parent() == nullptr ? false : true));

                                remove_repeat_period_action_events();
                                m_pAgent->clear_reuse_resource();
                            }
                            //std::cout<<"ending timer =============================== runningtype:"<<var->data_d()<<std::endl;
                        }
                        if(bTimerInvalid)
                        {
                            m_bTimerValid.store(false);
                        }
                    }
                    else
                    {
                        auto dynamics = m_pAgent->current_dynamics_or_null();
                        if(dynamics)
                        {
                            if(!dynamics->is_navigating())
                            {
                                trace_timer_stage("driver_timer_before_deal_step_exited_non_navigating");
                                deal_step(true);
                                trace_timer_stage("driver_timer_after_deal_step_exited_non_navigating");
                            }
                            else
                            {
                                if(m_pAgent->get_lifespan_status() == iagnt::Instagent::E_LIFESPAN_STATUS_INVALID_STOP_STEP_CLEAR_RES)
                                {
                                    m_bTimerValid.store(false);
                                }
                            }
                        }
                        else
                        {
                            trace_timer_stage("driver_timer_before_deal_step_exited_no_dynamics");
                            deal_step(true);
                            trace_timer_stage("driver_timer_after_deal_step_exited_no_dynamics");
                        }
                    }
                }
            }
            break;
            case iagnt::AgentLifeSpanWorking:
            {
                trace_timer_stage("driver_timer_lifespan_working");
                if(m_eagentType != E_AGENT_TYPE_SCENE)
                {
                    m_timerdrivercount = -1;
                }
                trace_timer_stage("driver_timer_before_deal_step_working");
                deal_step(bStep);
                trace_timer_stage("driver_timer_after_deal_step_working");
            }
            break;
            default:
                break;
            }
        }
    }

//    clearInvalidSensingMedia();
//    trigger_intagent_smds_modify_slot_call_by_instagent();
}

AgentDataDriver::E_IFF_DEAL_TYPE AgentDataDriver::deal_iff_agent_threat_status(const QString &agentIdSnd,
                                                   const double& _lon,
                                                   const double& _lat,
                                                   const double& _hgt,
                                                   const int& _ref,
                                                   const double& _sim_timestamp,
                                                   const double &_speed,
                                                   const double &_roll,
                                                   const double &_pitch,
                                                   const double &_azimuth)
{
    AgentDataDriver::E_IFF_DEAL_TYPE bthratdeal = AgentDataDriver::E_IFF_DEAL_TYPE_UNKNOWN;
    if (!m_bAgentValid.load() || !m_pAgent)
    {
        return bthratdeal;
    }
    EASY_FUNCTION(profiler::colors::Yellow)

#ifdef USING_TRANS_BY_ECAL
    auto handing_infos = gaeacomm::GaeaComm::getInstance().conn_channel().get_all_target_handling_id_location(m_pAgent->instagent_id(), m_pAgent->iffcode().toStdString());
    bthratdeal = AgentDataDriver::E_IFF_DEAL_TYPE_NOT_TARGETHANDING_NEED_CHECK_IFFCODE;
    auto handing_infos_target_itor = std::find_if(handing_infos.begin(),
                                                  handing_infos.end(),[&agentIdSnd](const std::unordered_map<TARGETHANDING_KEY, std::tuple<gaeacomm::LocationInformationBase, std::unordered_set<UINT64> > >::value_type &vt){
                                                      return agentIdSnd.toULongLong() == vt.first.target_index;
                                                  });
    if(handing_infos_target_itor == handing_infos.end())
    {
        return bthratdeal;
    }

    bthratdeal = AgentDataDriver::E_IFF_DEAL_TYPE_TARGETHANDING_THREAT;
    auto handing_infos_itor = handing_infos.begin();
    while(handing_infos_itor != handing_infos.end())
    {
        const auto& handing_id = handing_infos_itor->first;
        std::tuple<gaeacomm::LocationInformationBase,std::unordered_set<UINT64>> &info = handing_infos_itor->second;
        gaeacomm::LocationInformationBase & handing_location = std::get<0>(info);
        double latlng_diff_distance = geactorhub::ConfigManager::getInstance().calc_dist(_lat, _lon,
                                                                                         handing_location.rt_target_lat_, handing_location.rt_target_lon_);

        double diff_time = fabs(_sim_timestamp - handing_location.rt_target_sim_timestamp);
        double iff_agent_speed_distance = _speed * diff_time;
        double handing_agent_speed_distance = handing_location.speed * diff_time;

        H3INDEX iff_agent_h3index_1 = 0;
        H3INDEX iff_agent_h3index_2 = 0;
        LocationHelper::getIndexInfo(iff_agent_h3index_1, _lat, _lon, INDEX_MAPPING_RESOLUTION_10);
        LocationHelper::getIndexInfo(iff_agent_h3index_2, _lat, _lon, INDEX_MAPPING_RESOLUTION_12);

        H3INDEX handing_agent_h3index_1 = 0;
        H3INDEX handing_agent_h3index_2 = 0;
        LocationHelper::getIndexInfo(handing_agent_h3index_1, handing_location.rt_target_lat_, handing_location.rt_target_lon_, INDEX_MAPPING_RESOLUTION_10);
        LocationHelper::getIndexInfo(handing_agent_h3index_2, handing_location.rt_target_lat_, handing_location.rt_target_lon_, INDEX_MAPPING_RESOLUTION_12);

        bool hexindex_match_or_neighbor = ((iff_agent_h3index_2 == handing_agent_h3index_2) ||
                                           LocationHelper::isNeighborCells(iff_agent_h3index_2, handing_agent_h3index_2) ||
                                           (iff_agent_h3index_1 == handing_agent_h3index_1) ||
                                           LocationHelper::isNeighborCells(iff_agent_h3index_1, handing_agent_h3index_1)) ? true : false;

        //        std::cout.precision(17);
        //        std::string h3index_status = hexindex_match_or_neighbor?"match +++++++++++ ":"unmatch -------------";
        //        std::cout<<"***********************\n";
        //        std::cout<<"h3index "<<h3index_status<<"\n";
        //        std::cout<<"iff_agent_h3index "<< iff_agent_h3index_1<<" "<<iff_agent_h3index_2<<" iff_agent_latlng ["<< _lat<<" , "<< _lon<<"]\n";
        //        std::cout<<"hnd_agent_h3index "<< handing_agent_h3index_1<<" "<<handing_agent_h3index_2<<" handing_agent_latlng ["<< handing_location.rt_target_lat_<<" , "<< handing_location.rt_target_lon_<<"]\n";
        //        std::cout<<"_simtime "<< _sim_timestamp<<" "<< handing_location.rt_target_sim_timestamp<<" diff "<< diff_time <<"\n";
        //        std::cout<<"_speed "<< _speed<<" m/s "<< handing_location.speed<<" m/s diff "<< fabs(_speed - handing_location.speed)<<"\n";
        //        std::cout<<"_azimuth "<< _azimuth<<" "<<handing_location.azimuth<<" diff "<< fabs(_azimuth - handing_location.azimuth)<<"\n";
        //        std::cout<<"latlng_diff_distance "<< latlng_diff_distance<<" m\n";
        //        std::cout<<"iff_agent_speed_distance "<< iff_agent_speed_distance<<" m\n";
        //        std::cout<<"handing_agent_speed_distance "<< handing_agent_speed_distance<<" m\n";
        //        std::cout<<" latlng_diff_distance -  iff_agent_speed_distance "<< fabs(latlng_diff_distance - iff_agent_speed_distance) <<" m \n";
        //        std::cout<<" latlng_diff_distance -  handing_agent_speed_distance "<< fabs(latlng_diff_distance - handing_agent_speed_distance) <<" m \n";
        //        std::cout<<" iff_agent_speed_distance -  handing_agent_speed_distance "<< fabs(iff_agent_speed_distance - handing_agent_speed_distance) <<" m \n";
        //        std::cout<<"***********************\n";
        if(/*hexindex_match_or_neighbor &&*/
                fabs(latlng_diff_distance - iff_agent_speed_distance) < 50.0 &&
            fabs(latlng_diff_distance - handing_agent_speed_distance) < 50.0 &&
            fabs(iff_agent_speed_distance - handing_agent_speed_distance) < 50.0 &&
            fabs(_speed - handing_location.speed) < 2.0 &&
            fabs(_azimuth - handing_location.azimuth) < 2.0)
        {
            //            std::cout.precision(17);
            //            std::string h3index_status = hexindex_match_or_neighbor?"match +++++++++++ ":"unmatch -------------";
            //            std::cout<<"***********************\n";
            //            std::cout<<"h3index "<<h3index_status<<"\n";
            //            std::cout<<"iff_agent_h3index "<< iff_agent_h3index_1<<" "<<iff_agent_h3index_2<<" iff_agent_latlng ["<< _lat<<" , "<< _lon<<"]\n";
            //            std::cout<<"hnd_agent_h3index "<< handing_agent_h3index_1<<" "<<handing_agent_h3index_2<<" handing_agent_latlng ["<< handing_location.rt_target_lat_<<" , "<< handing_location.rt_target_lon_<<"]\n";
            //            std::cout<<"_simtime "<< _sim_timestamp<<" "<< handing_location.rt_target_sim_timestamp<<" diff "<< diff_time <<"\n";
            //            std::cout<<"_speed "<< _speed<<" m/s "<< handing_location.speed<<" m/s diff "<< fabs(_speed - handing_location.speed)<<"\n";
            //            std::cout<<"_azimuth "<< _azimuth<<" "<<handing_location.azimuth<<" diff "<< fabs(_azimuth - handing_location.azimuth)<<"\n";
            //            std::cout<<"latlng_diff_distance "<< latlng_diff_distance<<" m\n";
            //            std::cout<<"iff_agent_speed_distance "<< iff_agent_speed_distance<<" m\n";
            //            std::cout<<"handing_agent_speed_distance "<< handing_agent_speed_distance<<" m\n";
            //            std::cout<<" latlng_diff_distance -  iff_agent_speed_distance "<< fabs(latlng_diff_distance - iff_agent_speed_distance) <<" m \n";
            //            std::cout<<" latlng_diff_distance -  handing_agent_speed_distance "<< fabs(latlng_diff_distance - handing_agent_speed_distance) <<" m \n";
            //            std::cout<<" iff_agent_speed_distance -  handing_agent_speed_distance "<< fabs(iff_agent_speed_distance - handing_agent_speed_distance) <<" m \n";
            //            std::cout<<"***********************\n";

            bthratdeal = AgentDataDriver::E_IFF_DEAL_TYPE_TARGETHANDING_NOTHREAT;
            std::unordered_set<UINT64> &targetindexs = std::get<1>(info);
            auto targetindexs_itor = targetindexs.begin();
            while(targetindexs_itor != targetindexs.end())
            {
                const UINT64& targetindex = *targetindexs_itor;
                //std::cout<<"----------iff--no threat----------- id "<<agent->instagent_id()<<" recv "<<agentIdSnd.toStdString()<<" handing_id "<< handing_id.toStdString() <<" target index "<< targetindex<<" \n";
                gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateTargetHandingThreatStatus(handing_id.target_index, handing_id.fusion_id, gaeacomm::E_THREAT_STATUS_NOTHREAT);

                {
                    QString target_fusion_id = gaeacomm::ConnectionRedis::get_tgtfsn_id_key(handing_id.target_index, handing_id.fusion_id);

                    double lon_tmp = 0.0;
                    double lat_tmp = 0.0;
                    double hgt_tmp = 0.0;
                    int ref_tmp = 0;
                    m_pAgent->position(lon_tmp, lat_tmp, hgt_tmp, ref_tmp);

                    gaeacomm::ConnectionRedis::getInstance().update_ooda_content(QString::number(this->get_instagent_id()),
                                                                                 target_fusion_id,
                                                                                 gaeacomm::ConnectionRedis::get_o2_cgntvifftransponder_nothreat(),
                                                                                 lon_tmp,
                                                                                 lat_tmp,
                                                                                 hgt_tmp,
                                                                                 ref_tmp,
                                                                                 geactorhub::ConfigManager::getInstance().sim_timestamp(),
                                                                                 handing_location.rt_target_lon_,
                                                                                 handing_location.rt_target_lat_,
                                                                                 handing_location.rt_target_hgt_,
                                                                                 handing_location.rt_target_ref_,
                                                                                 handing_location.rt_target_sim_timestamp);
                }
                targetindexs_itor++;
            }
            break;
        }
//        else
//        {
//            std::unordered_set<UINT64> &targetindexs = std::get<1>(info);
//            auto targetindexs_itor = targetindexs.begin();
//            while(targetindexs_itor != targetindexs.end())
//            {
//                const UINT64& targetindex = *targetindexs_itor;
//                auto threatstatus = gaeacomm::GaeaComm::getInstance().conn_channel().getTargetHandingThreadStatus(handing_id.target_index, handing_id.fusion_id);
//                if(threatstatus.has_value() && threatstatus.value() != gaeacomm::E_THREAT_STATUS_NOTHREAT)
//                {
//                    //std::cout<<"----------iff--threat----------- id "<<agent->instagent_id()<<" recv "<<agentIdSnd.toStdString()<<" handing_id "<< handing_id.toStdString() <<" target index "<< targetindex<<" \n";
////                    gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateTargetHandingThreatStatus(handing_id.target_index, handing_id.fusion_id, gaeacomm::E_THREAT_STATUS_UNKNOWN);
//                }
//                targetindexs_itor++;
//            }
////            std::cout<<"++++++++++++++iff++++++++++++++ id "<<agent->instagent_id()<<" recv "<<agentIdSnd.toStdString()<<"recv Iff_response frame handing_id "<< handing_id <<" ----------------- threat ----------------- \n";
//        }
        handing_infos_itor++;
    }
#else

    auto handing_infos = gaeacomm::ConnectionGraph::get_all_target_handling_id_location(agent->instagent_id(), agent->iffcode());

    bthratdeal = AgentDataDriver::E_IFF_DEAL_TYPE_TARGETHANDING_THREAT;
    auto handing_infos_itor = handing_infos.begin();
    while(handing_infos_itor != handing_infos.end())
    {
        const QString& handing_id = handing_infos_itor->first;
        std::tuple<gaeacomm::LocationInformationBase,std::unordered_set<UINT64>> &info = handing_infos_itor->second;
        gaeacomm::LocationInformationBase & handing_location = std::get<0>(info);
        double latlng_diff_distance = geactorhub::ConfigManager::getInstance().calc_dist(_lat, _lon,
                                                                                         handing_location.rt_target_lat_, handing_location.rt_target_lon_);

        double diff_time = fabs(_sim_timestamp - handing_location.rt_target_sim_timestamp);
        double iff_agent_speed_distance = _speed * diff_time;
        double handing_agent_speed_distance = handing_location.speed * diff_time;

        H3INDEX iff_agent_h3index_1 = 0;
        H3INDEX iff_agent_h3index_2 = 0;
        LocationHelper::getIndexInfo(iff_agent_h3index_1, _lat, _lon, INDEX_MAPPING_RESOLUTION_10);
        LocationHelper::getIndexInfo(iff_agent_h3index_2, _lat, _lon, INDEX_MAPPING_RESOLUTION_12);

        H3INDEX handing_agent_h3index_1 = 0;
        H3INDEX handing_agent_h3index_2 = 0;
        LocationHelper::getIndexInfo(handing_agent_h3index_1, handing_location.rt_target_lat_, handing_location.rt_target_lon_, INDEX_MAPPING_RESOLUTION_10);
        LocationHelper::getIndexInfo(handing_agent_h3index_2, handing_location.rt_target_lat_, handing_location.rt_target_lon_, INDEX_MAPPING_RESOLUTION_12);

        bool hexindex_match_or_neighbor = ((iff_agent_h3index_2 == handing_agent_h3index_2) ||
                                           LocationHelper::isNeighborCells(iff_agent_h3index_2, handing_agent_h3index_2) ||
                                           (iff_agent_h3index_1 == handing_agent_h3index_1) ||
                                           LocationHelper::isNeighborCells(iff_agent_h3index_1, handing_agent_h3index_1)) ? true : false;

        //        std::cout.precision(17);
        //        std::string h3index_status = hexindex_match_or_neighbor?"match +++++++++++ ":"unmatch -------------";
        //        std::cout<<"***********************\n";
        //        std::cout<<"h3index "<<h3index_status<<"\n";
        //        std::cout<<"iff_agent_h3index "<< iff_agent_h3index_1<<" "<<iff_agent_h3index_2<<" iff_agent_latlng ["<< _lat<<" , "<< _lon<<"]\n";
        //        std::cout<<"hnd_agent_h3index "<< handing_agent_h3index_1<<" "<<handing_agent_h3index_2<<" handing_agent_latlng ["<< handing_location.rt_target_lat_<<" , "<< handing_location.rt_target_lon_<<"]\n";
        //        std::cout<<"_simtime "<< _sim_timestamp<<" "<< handing_location.rt_target_sim_timestamp<<" diff "<< diff_time <<"\n";
        //        std::cout<<"_speed "<< _speed<<" m/s "<< handing_location.speed<<" m/s diff "<< fabs(_speed - handing_location.speed)<<"\n";
        //        std::cout<<"_azimuth "<< _azimuth<<" "<<handing_location.azimuth<<" diff "<< fabs(_azimuth - handing_location.azimuth)<<"\n";
        //        std::cout<<"latlng_diff_distance "<< latlng_diff_distance<<" m\n";
        //        std::cout<<"iff_agent_speed_distance "<< iff_agent_speed_distance<<" m\n";
        //        std::cout<<"handing_agent_speed_distance "<< handing_agent_speed_distance<<" m\n";
        //        std::cout<<" latlng_diff_distance -  iff_agent_speed_distance "<< fabs(latlng_diff_distance - iff_agent_speed_distance) <<" m \n";
        //        std::cout<<" latlng_diff_distance -  handing_agent_speed_distance "<< fabs(latlng_diff_distance - handing_agent_speed_distance) <<" m \n";
        //        std::cout<<" iff_agent_speed_distance -  handing_agent_speed_distance "<< fabs(iff_agent_speed_distance - handing_agent_speed_distance) <<" m \n";
        //        std::cout<<"***********************\n";
        if(/*hexindex_match_or_neighbor &&*/
                fabs(latlng_diff_distance - iff_agent_speed_distance) < 50.0 &&
            fabs(latlng_diff_distance - handing_agent_speed_distance) < 50.0 &&
            fabs(iff_agent_speed_distance - handing_agent_speed_distance) < 50.0 &&
            fabs(_speed - handing_location.speed) < 2.0 &&
            fabs(_azimuth - handing_location.azimuth) < 2.0)
        {
            //            std::cout.precision(17);
            //            std::string h3index_status = hexindex_match_or_neighbor?"match +++++++++++ ":"unmatch -------------";
            //            std::cout<<"***********************\n";
            //            std::cout<<"h3index "<<h3index_status<<"\n";
            //            std::cout<<"iff_agent_h3index "<< iff_agent_h3index_1<<" "<<iff_agent_h3index_2<<" iff_agent_latlng ["<< _lat<<" , "<< _lon<<"]\n";
            //            std::cout<<"hnd_agent_h3index "<< handing_agent_h3index_1<<" "<<handing_agent_h3index_2<<" handing_agent_latlng ["<< handing_location.rt_target_lat_<<" , "<< handing_location.rt_target_lon_<<"]\n";
            //            std::cout<<"_simtime "<< _sim_timestamp<<" "<< handing_location.rt_target_sim_timestamp<<" diff "<< diff_time <<"\n";
            //            std::cout<<"_speed "<< _speed<<" m/s "<< handing_location.speed<<" m/s diff "<< fabs(_speed - handing_location.speed)<<"\n";
            //            std::cout<<"_azimuth "<< _azimuth<<" "<<handing_location.azimuth<<" diff "<< fabs(_azimuth - handing_location.azimuth)<<"\n";
            //            std::cout<<"latlng_diff_distance "<< latlng_diff_distance<<" m\n";
            //            std::cout<<"iff_agent_speed_distance "<< iff_agent_speed_distance<<" m\n";
            //            std::cout<<"handing_agent_speed_distance "<< handing_agent_speed_distance<<" m\n";
            //            std::cout<<" latlng_diff_distance -  iff_agent_speed_distance "<< fabs(latlng_diff_distance - iff_agent_speed_distance) <<" m \n";
            //            std::cout<<" latlng_diff_distance -  handing_agent_speed_distance "<< fabs(latlng_diff_distance - handing_agent_speed_distance) <<" m \n";
            //            std::cout<<" iff_agent_speed_distance -  handing_agent_speed_distance "<< fabs(iff_agent_speed_distance - handing_agent_speed_distance) <<" m \n";
            //            std::cout<<"***********************\n";

            bthratdeal = AgentDataDriver::E_IFF_DEAL_TYPE_TARGETHANDING_NOTHREAT;
            std::unordered_set<UINT64> &targetindexs = std::get<1>(info);
            auto targetindexs_itor = targetindexs.begin();
            while(targetindexs_itor != targetindexs.end())
            {
                const UINT64& targetindex = *targetindexs_itor;
                //std::cout<<"----------iff--no threat----------- id "<<agent->instagent_id()<<" recv "<<agentIdSnd.toStdString()<<" handing_id "<< handing_id.toStdString() <<" target index "<< targetindex<<" \n";
                gaeacomm::ConnectionGraph::update_handing_id_key_threat_status(handing_id, false);
                targetindexs_itor++;
            }
            break;
        }
        //        else
        //        {
        //            std::cout<<"++++++++++++++iff++++++++++++++ id "<<agent->instagent_id()<<" recv "<<agentIdSnd.toStdString()<<"recv Iff_response frame handing_id "<< handing_id <<" ----------------- threat ----------------- \n";
        //        }
        handing_infos_itor++;
    }
#endif
    return bthratdeal;
}

UINT32 AgentDataDriver::ncycles()
{
    QReadLocker locker(&m_ncycles_mutex);
    return m_ncycles;
}

void AgentDataDriver::setNcycles(UINT32 newNcycles)
{
    QWriteLocker locker(&m_ncycles_mutex);
    newNcycles = newNcycles > SettingsConfig::getInstance().agent_ncycles_max() ? SettingsConfig::getInstance().agent_ncycles_max() : newNcycles;
    newNcycles = newNcycles < SettingsConfig::getInstance().agent_ncycles_min() ? SettingsConfig::getInstance().agent_ncycles_min() : newNcycles;
    m_ncycles = newNcycles;
}

void AgentDataDriver::setDefaultNcycles(UINT32 newNcycles)
{
    m_ncycles_defalut = newNcycles;
}

void AgentDataDriver::setRunning_dt_defalut(bool bdefalut)
{
    m_using_dt_defalut = bdefalut;
}

void AgentDataDriver::setNcycles_deaflut(bool bdefalut)
{
    if(bdefalut)
    {
        setNcycles(m_ncycles_defalut);
    }
    m_using_ncycles_defalut = bdefalut;
}

double AgentDataDriver::running_dt()
{
    QReadLocker locker(&m_running_dt_mutex);
    return m_running_dt;
}

void AgentDataDriver::setRunning_dt(double newRunning_dt)
{
    QWriteLocker locker(&m_running_dt_mutex);
    newRunning_dt = newRunning_dt > SettingsConfig::getInstance().agent_dt_max() ? SettingsConfig::getInstance().agent_dt_max() : newRunning_dt;
    newRunning_dt = newRunning_dt < SettingsConfig::getInstance().agent_dt_min() ? SettingsConfig::getInstance().agent_dt_min() : newRunning_dt;
    m_running_dt = newRunning_dt;
}

bool AgentDataDriver::has_pending_http_actioncmd() const
{
    return m_http_actioncmd_latest_seq.load() != m_http_actioncmd_processed_seq.load();
}

void AgentDataDriver::mark_http_actioncmd_latest_seq(UINT64 seq)
{
    UINT64 current = m_http_actioncmd_latest_seq.load();
    while(current < seq && !m_http_actioncmd_latest_seq.compare_exchange_weak(current, seq))
    {
    }
}

void AgentDataDriver::mark_http_actioncmd_processed_seq(UINT64 seq)
{
    UINT64 current = m_http_actioncmd_processed_seq.load();
    while(current < seq && !m_http_actioncmd_processed_seq.compare_exchange_weak(current, seq))
    {
    }
}

void AgentDataDriver::timer_driver(const double &dt,
                                   const uint64_t& heartbeat_one_second_sim_step_second,
                                   const UINT32 &step_interval)
{
    const UINT64 step_runtime_control_generation = geactorhub::DriverPool::getInstance().step_dispatch_runtime_control_generation();
    m_active_step_runtime_control_generation.store(step_runtime_control_generation);
    auto flush_pending_http_actioncmd = [this]() {
        if(!has_pending_http_actioncmd())
        {
            return;
        }

        UINT64 processed_seq = geactorhub::DriverPool::getInstance().flush_http_actioncmd_latest_for_agent(id());
        if(processed_seq != 0)
        {
            mark_http_actioncmd_processed_seq(processed_seq);
        }
    };
    flush_pending_http_actioncmd();
    auto is_runtime_control_changed = [&]() {
        return geactorhub::DriverPool::getInstance().runtime_control_generation() != step_runtime_control_generation;
    };
    if(is_runtime_control_changed())
    {
        return;
    }

    UINT32 _ncycles = ncycles();
    if(m_using_dt_defalut)
    {
        setRunning_dt(dt);
    }
    m_ncyclerunning_dt = _ncycles * running_dt();
    m_running_slient_time_gap = _ncycles * geactorhub::ConfigManager::getInstance().step_interval()+5;

    m_running_ncycles_count++;
    if(m_running_ncycles_count % _ncycles == 0)
    {
        flush_pending_http_actioncmd();
        if(is_runtime_control_changed())
        {
            return;
        }

        // 外层不再按速度/网格拆细分步。所有细分积分和资源动态消耗都交给动力学内部处理。
        deal_timer_driver(m_ncyclerunning_dt,
                          heartbeat_one_second_sim_step_second,
                          step_interval);
    }
}


bool AgentDataDriver::bValid() const
{
    return m_bAgentValid.load();
}

const QJsonObject &AgentDataDriver::agentDataObj() const
{
    return m_agentDataObj;
}

const QJsonObject &AgentDataDriver::patternDataObj() const
{
    return m_patternDataObj;
}

std::unordered_map<uint64_t, tagSensingMediaInfo> AgentDataDriver::getSeningMediaId()
{
    std::unordered_map<uint64_t, tagSensingMediaInfo> _sensingmedia_index_map;
    if (!m_pAgent)
    {
        return _sensingmedia_index_map;
    }


    auto smdlist = m_pAgent->sensingmedia_indexes();
    auto sensingmedia_indexes_itor = smdlist.begin();
    while(sensingmedia_indexes_itor != smdlist.end())
    {
        const ifldmd::SensingMediaIdType& sensingmedia_modsig_id = sensingmedia_indexes_itor->first;
        auto smd = m_pAgent->sensingmedia_or_null(sensingmedia_modsig_id);
        if(smd && (smd->is_valid() || smd->workingmode() != ifldmd::FMD_WKMD____SLEEP___))
        {
            tagSensingMediaInfo info = tagSensingMediaInfo{smd->get_field_media_id(),smd->fieldmedia()->key(), smd->modulation_sig(), smd->usage_type()};
            _sensingmedia_index_map.insert(std::make_pair(smd->sensingmedia_ulid(), std::move(info)));
        }
        sensingmedia_indexes_itor++;
    }

    return _sensingmedia_index_map;
}

bool AgentDataDriver::is_need_step()
{
    if(!m_bAgentValid.load())
    {
        return false;
    }
    if(!m_bTimerValid.load())
    {
        set_agent_lifespan_clear_func_callback();
        return false;
    }
    EASY_FUNCTION(profiler::colors::Yellow)

    if(m_pAgent)
    {
        iagnt::AgentLifeSpan  AgentLifeSpanstatus = m_pAgent->lifespan_status();
        if(m_pTransTool && m_pAgent->runtime_t() < m_entityRuntime && AgentLifeSpanstatus != iagnt::AgentLifeSpanInValid)
        {
            return true;
        }
    }
    return false;
}


QString AgentDataDriver::getPoiKey(uint64_t poiid)
{
    QReadLocker locker(&m_pois_mutex);
    QString poikeyword;
    auto _poisitor =  std::find_if(m_pois.begin(),
                                  m_pois.end(),[&poiid](const std::unordered_map<uint64_t, GeoJsonInfos>::value_type &vt){
                                      return vt.first == poiid;
                                  });
    if(_poisitor != m_pois.end())
    {
        poikeyword = _poisitor->second.poiKey;
    }
    return poikeyword;
}

QString AgentDataDriver::getPoiKeyWord(uint64_t poiid)
{
    QReadLocker locker(&m_pois_mutex);
    QString poikeyword;
    auto _poisitor =  std::find_if(m_pois.begin(),
                                  m_pois.end(),[&poiid](const std::unordered_map<uint64_t, GeoJsonInfos>::value_type &vt){
                                      return vt.first == poiid;
                                  });
    if(_poisitor != m_pois.end())
    {
        poikeyword = _poisitor->second.poiKeyword;
    }
    return poikeyword;
}

void AgentDataDriver::clearInvalidSensingMedia()
{
    if (!m_pAgent)
    {
        return;
    }
    auto smdlist = m_pAgent->sensingmedia_indexes();
    int scanned_count = 0;
    int sleep_count = 0;
    int valid_sleep_count = 0;
    int echosense_sleep_count = 0;
    int remove_attempt_count = 0;
    int remove_emitted_count = 0;
    //清理已经无效的感知域
    auto sensingmedia_indexes_itor = smdlist.begin();
    while(sensingmedia_indexes_itor != smdlist.end())
    {
        scanned_count++;
        const ifldmd::SensingMediaIdType &sensingmedia_modsig_id = sensingmedia_indexes_itor->first;
        auto smd = m_pAgent->sensingmedia_or_null(sensingmedia_modsig_id);
        if(smd && smd->workingmode() == ifldmd::FMD_WKMD____SLEEP___)
        {
            sleep_count++;
            ifldmd::SensingMediaIdType sensingmedia_instagentid_map_ulid = smd->sensingmedia_ulid();
            ifldmd::SensingMediaIdType sensingmedia_modsig_id = smd->modulation_sig();
            const auto& sensingmedia_fidld_id = smd->get_field_media_id();
            const auto& sensingmedia_usage_type = smd->usage_type();
            const bool smd_valid = smd->is_valid();
            const bool is_echosense = ifldmd::WAVE_PTY_USAGE_ECHOSENSE == sensingmedia_usage_type;
            const bool direct_echo_enabled = runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT();

            if(smd_valid)
            {
                valid_sleep_count++;
            }
            if(is_echosense)
            {
                echosense_sleep_count++;
            }

            append_lavic_ooda_chain_log(QStringLiteral("clear_invalid_smd_candidate"),
                                        QStringLiteral("driver_id=%1 agent=%2 source_smd=%3 modsig=%4 usage=%5 valid=%6 direct_echo=%7 echosense=%8")
                                            .arg(id())
                                            .arg(m_pAgent->instagent_id())
                                            .arg(sensingmedia_instagentid_map_ulid)
                                            .arg(sensingmedia_modsig_id)
                                            .arg(static_cast<int>(sensingmedia_usage_type))
                                            .arg(smd_valid ? 1 : 0)
                                            .arg(direct_echo_enabled ? 1 : 0)
                                            .arg(is_echosense ? 1 : 0));

            ifldmd::InstSensingMediaSettingsBase * pInstSensingMediaSettingsBase = smd->settings();
            if(smd_valid)
            {
                if(direct_echo_enabled && is_echosense)
                {
                    //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                    remove_attempt_count++;
                    const bool remove_emitted = generate_echo_event_remove(sensingmedia_modsig_id,
                                                                           smd,
                                                                           QStringLiteral("invalid_smd"),
                                                                           true,
                                                                           true);
                    if(remove_emitted)
                    {
                        remove_emitted_count++;
                    }
                    append_lavic_ooda_chain_log(QStringLiteral("clear_invalid_smd_remove_attempt"),
                                                QStringLiteral("driver_id=%1 agent=%2 source_smd=%3 modsig=%4 emitted=%5")
                                                    .arg(id())
                                                    .arg(m_pAgent->instagent_id())
                                                    .arg(sensingmedia_instagentid_map_ulid)
                                                    .arg(sensingmedia_modsig_id)
                                                    .arg(remove_emitted ? 1 : 0));
                    //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                }
                else
                {
                    append_lavic_ooda_chain_log(QStringLiteral("clear_invalid_smd_skip"),
                                                QStringLiteral("driver_id=%1 agent=%2 source_smd=%3 modsig=%4 reason=%5 usage=%6 direct_echo=%7")
                                                    .arg(id())
                                                    .arg(m_pAgent->instagent_id())
                                                    .arg(sensingmedia_instagentid_map_ulid)
                                                    .arg(sensingmedia_modsig_id)
                                                    .arg(direct_echo_enabled ? QStringLiteral("non_echosense") : QStringLiteral("direct_echo_disabled"))
                                                    .arg(static_cast<int>(sensingmedia_usage_type))
                                                    .arg(direct_echo_enabled ? 1 : 0));
                }

                if(smd->is_need_update(HEXIDX_ARRAY()))
                {
                    HEXIDX_ARRAY _lstHexidxlist;
                    std::vector<transdata_param_seq_polygon> _lstpolygon;
                    double _lstsensor_direction_pitch = 0;
                    double _lstsensor_direction_azimuth = 0;
                    smd->get_old_sensingmedia_data(_lstHexidxlist, _lstpolygon,_lstsensor_direction_pitch,_lstsensor_direction_azimuth);
                    m_pTransTool->transmitSensorData(id(),
                                                     sensingmedia_instagentid_map_ulid,
                                                     sensingmedia_fidld_id,
                                                     sensingmedia_modsig_id,
                                                     0,
                                                     0,
                                                     _lstHexidxlist,
                                                     _lstpolygon,
                                                     _lstsensor_direction_pitch,
                                                     _lstsensor_direction_azimuth,
                                                     pInstSensingMediaSettingsBase,
                                                     (uint8_t)sensingmedia_usage_type,
                                                     1,
                                                     smd);
                }
                double sensor_direction_pitch_tmp = 0;
                double sensor_direction_azimuth_tmp = 0;
                m_pTransTool->transmitSensorData(id(),
                                                 sensingmedia_instagentid_map_ulid,
                                                 sensingmedia_fidld_id,
                                                 sensingmedia_modsig_id,
                                                 0,
                                                 0,
                                                 HEXIDX_ARRAY(),
                                                 std::vector<transdata_param_seq_polygon>(),
                                                 sensor_direction_pitch_tmp,
                                                 sensor_direction_azimuth_tmp,
                                                 nullptr,
                                                 sensingmedia_usage_type,
                                                 1,
                                                 smd);


                if(m_append_runningiteminfo_func_callback)
                {
                    m_append_runningiteminfo_func_callback(id(),sensingmedia_instagentid_map_ulid,sensingmedia_modsig_id,BaseDataDriver::E_ULID_TYPE_SENSINGMEDIA, this,false);
                }

                if(m_update_sensingmedia_func_callback)
                {
                    m_update_sensingmedia_func_callback(id(),sensingmedia_instagentid_map_ulid, smd, this->iffcode(), this->clusterCodesjsa(), false);
                }
                smd->set_valid(false);
            }
            else
            {
                append_lavic_ooda_chain_log(QStringLiteral("clear_invalid_smd_skip"),
                                            QStringLiteral("driver_id=%1 agent=%2 source_smd=%3 modsig=%4 reason=already_invalid usage=%5 direct_echo=%6")
                                                .arg(id())
                                                .arg(m_pAgent->instagent_id())
                                                .arg(sensingmedia_instagentid_map_ulid)
                                                .arg(sensingmedia_modsig_id)
                                                .arg(static_cast<int>(sensingmedia_usage_type))
                                                .arg(direct_echo_enabled ? 1 : 0));
            }
        }
        sensingmedia_indexes_itor++;
    }
    if(sleep_count > 0)
    {
        append_lavic_ooda_chain_log(QStringLiteral("clear_invalid_smd_summary"),
                                    QStringLiteral("driver_id=%1 agent=%2 scanned=%3 sleep=%4 valid_sleep=%5 echosense_sleep=%6 remove_attempt=%7 remove_emitted=%8")
                                        .arg(id())
                                        .arg(m_pAgent->instagent_id())
                                        .arg(scanned_count)
                                        .arg(sleep_count)
                                        .arg(valid_sleep_count)
                                        .arg(echosense_sleep_count)
                                        .arg(remove_attempt_count)
                                        .arg(remove_emitted_count));
    }
}

void AgentDataDriver::set_trigger_smd_update_by_ooda_callback(deal_trigger_smd_update_by_ooda_callback _deal_trigger_smd_update_by_ooda_callback)
{
    m_deal_trigger_smd_update_by_ooda_callback = std::move(_deal_trigger_smd_update_by_ooda_callback);
}


void AgentDataDriver::set_append_runningiteminfo_func_callback(append_runningiteminfo_func_callback _append_runningiteminfo_func_callback)
{
    m_append_runningiteminfo_func_callback = std::move(_append_runningiteminfo_func_callback);
}

void AgentDataDriver::set_update_sensingmedia_func_callback(update_sensingmedia_func_callback _update_sensingmedia_func_callback)
{
    m_update_sensingmedia_func_callback = std::move(_update_sensingmedia_func_callback);
}

void AgentDataDriver::set_clear_runningiteminfo_func_callback(clear_runningiteminfo_func_callback _clear_runningiteminfo_func_callback)
{
    m_clear_runningiteminfo_func_callback = std::move(_clear_runningiteminfo_func_callback);
}

void AgentDataDriver::debug_userdefvar_update_trigger_callback(const QString &varkey)
{
    if(!m_pAgent)
    {
        return;
    }

    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_DEBUG_INFO())
    {
        EASY_FUNCTION(profiler::colors::DarkRed)
        ::msg::DebugInfo::msg_Debug_Element_Array debug_info_elements;

        iagnt::InstagentVariableDefs * pvardefs = m_pAgent->vardefs();
        iagnt::InstagentVariablePool *pvarpool = m_pAgent->varpool();
        if(pvardefs && pvarpool)
        {
            auto vardef = pvardefs->vardef_or_null(varkey);
            if (vardef)
            {
                switch (vardef->varType())
                {
                case iagnt::AGENT_VARDEF_NUMBER:
                {
                    double value = 1.0;
                    pvarpool->get_var_data<double>(varkey, value);

                    ::msg::DebugInfo::msg_Debug_Element _msg_Trans_Element;
                    _msg_Trans_Element.set_datatype(::msg::DebugInfo::E_DEBUG_DATATYPE_NUMBER);
                    _msg_Trans_Element.set_dataname(varkey.toStdString());
                    _msg_Trans_Element.set_double_value(std::move(value));
                    *debug_info_elements.add_elements() = std::move(_msg_Trans_Element);
                } break;
                case iagnt::AGENT_VARDEF_INTEGER:
                {
                    int32_t value = 1;
                    pvarpool->get_var_data<int32_t>(varkey, value);

                    ::msg::DebugInfo::msg_Debug_Element _msg_Trans_Element;
                    _msg_Trans_Element.set_datatype(::msg::DebugInfo::E_DEBUG_DATATYPE_INTEGER);
                    _msg_Trans_Element.set_dataname(varkey.toStdString());
                    _msg_Trans_Element.set_int_value(std::move(value));
                    *debug_info_elements.add_elements() = std::move(_msg_Trans_Element);
                } break;
                case iagnt::AGENT_VARDEF_STRING:
                {
                    QString value;
                    pvarpool->get_var_data_string(varkey, value);

                    ::msg::DebugInfo::msg_Debug_Element _msg_Trans_Element;
                    _msg_Trans_Element.set_datatype(::msg::DebugInfo::E_DEBUG_DATATYPE_STRING);
                    _msg_Trans_Element.set_dataname(varkey.toStdString());
                    _msg_Trans_Element.set_string_value(value.toStdString());
                    *debug_info_elements.add_elements() = std::move(_msg_Trans_Element);
                } break;
                case iagnt::AGENT_VARDEF_BYTES:
                {
                    //                    QString value=var_name;
                    //                    agent->varpool()->set_var_data<QString>(varkey, value);
                } break;
                case iagnt::AGENT_VARDEF_STRINGS:
                {
                    QStringList values;
                    pvarpool->get_var_data_stringlist(varkey, values);

                    ::msg::DebugInfo::msg_Debug_StringList *stringlist_value = new ::msg::DebugInfo::msg_Debug_StringList();
                    for(auto val_item:values)
                    {
                        *stringlist_value->add_list_value() = val_item.toStdString();
                    }

                    ::msg::DebugInfo::msg_Debug_Element _msg_Trans_Element;
                    _msg_Trans_Element.set_datatype(::msg::DebugInfo::E_DEBUG_DATATYPE_STRINGS);
                    _msg_Trans_Element.set_dataname(varkey.toStdString());
                    _msg_Trans_Element.set_allocated_stringlist_value(stringlist_value);
                    *debug_info_elements.add_elements() = std::move(_msg_Trans_Element);
                } break;
                case iagnt::AGENT_VARDEF_POSITION:
                {
                    double x;
                    double y;
                    double z;
                    double sim_timestamp;
                    pvarpool->get_var_data_position(varkey, x, y, z,sim_timestamp);

                    ::msg::DebugInfo::msg_Debug_Position *position_value = new ::msg::DebugInfo::msg_Debug_Position();
                    position_value->set_x(std::move(x));
                    position_value->set_y(std::move(y));
                    position_value->set_z(std::move(z));
                    position_value->set_sim_time(std::move(sim_timestamp));

                    ::msg::DebugInfo::msg_Debug_Element _msg_Trans_Element;
                    _msg_Trans_Element.set_datatype(::msg::DebugInfo::E_DEBUG_DATATYPE_POSITION);
                    _msg_Trans_Element.set_dataname(varkey.toStdString());
                    _msg_Trans_Element.set_allocated_position_val(position_value);
                    *debug_info_elements.add_elements() = std::move(_msg_Trans_Element);
                } break;
                case iagnt::AGENT_VARDEF_LOCATION:
                {
                    double lon;
                    double lat;
                    double hgt;
                    int ref;
                    double sim_timestamp;
                    pvarpool->get_var_data_location(varkey, lon, lat, hgt, ref,sim_timestamp);

                    ::msg::DebugInfo::msg_Debug_Location *location_value = new ::msg::DebugInfo::msg_Debug_Location();
                    location_value->set_lon(std::move(lon));
                    location_value->set_lat(std::move(lat));
                    location_value->set_hgt(std::move(hgt));
                    location_value->set_ref(std::move(ref));
                    location_value->set_sim_time(std::move(sim_timestamp));

                    ::msg::DebugInfo::msg_Debug_Element _msg_Trans_Element;
                    _msg_Trans_Element.set_datatype(::msg::DebugInfo::E_DEBUG_DATATYPE_LOCATION);
                    _msg_Trans_Element.set_dataname(varkey.toStdString());
                    _msg_Trans_Element.set_allocated_location_val(location_value);
                    *debug_info_elements.add_elements() = std::move(_msg_Trans_Element);
                } break;
                case iagnt::AGENT_VARDEF_WAYPOINTS:
                {
                    //                    QString value=var_name;
                    //                    agent->varpool()->set_var_data<QString>(var_name, value);
                } break;
                default:
                    break;
                }
            }


            static std::atomic<uint64_t> _info_index = 1;
            debug_info_elements.set_infoindex(_info_index++);
            geactorhub::DriverPool::getInstance().append_debug_var(::msg::DebugInfo::E_DEBUG_MESSAGECODE_USER_VAR,m_pAgent->instagent_id(), std::move(debug_info_elements));
        }
    }
}

void AgentDataDriver::debug_action_exec_trigger_callback(const UINT64 &agentid, const iagnt::InstagentAxnScript * pInstagentAxnScript)
{
    if(nullptr == pInstagentAxnScript)
    {
        return;
    }
    geactorhub::DriverPool::getInstance().append_debug_action_exec(m_pAgent->instagent_id(), pInstagentAxnScript);
}


void AgentDataDriver::slot_comm_sent_string_params(const QString& agentIdSnd,
                                                   const QString& agentIdRcv,
                                                   const QString& topic,
                                                   const QString& subtopic,
                                                   const QString& params)
{
    //std::cout<<"------inner------ comm send recv string id "<<agentIdSnd.toStdString()<<" "<<agentIdRcv.toStdString()<<" "<<getIdStr().toStdString()<<" subtopic "<< subtopic.toStdString() <<" val "<< params.toStdString()<<std::endl;
    if (!m_bAgentValid.load() || !m_pAgent)
    {
        return;
    }

    m_pAgent->slotProcessCommRecvString(agentIdSnd,
                                     agentIdRcv,
                                     topic,
                                     subtopic,
                                     params);
}

void AgentDataDriver::slot_comm_sent_double_params(const QString& agentIdSnd,
                                                   const QString& agentIdRcv,
                                                   const QString& topic,
                                                   const QString& subtopic,
                                                   const double& params)
{
    //std::cout<<"comm send recv double id "<<getIdStr().toStdString()<<" "<<agentIdRcv.toStdString()<<" subtopic "<< subtopic.toStdString() <<" val "<< params<<std::endl;

    if (!m_bAgentValid.load() || !m_pAgent)
    {
        return;
    }

    m_pAgent->slotProcessCommRecvNumber(agentIdSnd,
                                     agentIdRcv,
                                     topic,
                                     subtopic,
                                     params);

}


void AgentDataDriver::slot_comm_sent_position_params(const QString& agentIdSnd,
                                                     const QString& agentIdRcv,
                                                     const QString& topic,
                                                     const QString& subtopic,
                                                     const double& x,
                                                     const double& y,
                                                     const double& z,
                                                     const double& sim_timestamp)
{
    //std::cout<<"comm send recv position id "<<getIdStr().toStdString()<<" "<<agentIdRcv.toStdString()<<" subtopic "<< subtopic.toStdString() <<" val x "<< x <<" y "<<y <<" z "<<z<<std::endl;
    if (!m_bAgentValid.load() || !m_pAgent)
    {
        return;
    }


    m_pAgent->slotProcessCommRecvPosition(agentIdSnd,
                                       agentIdRcv,
                                       topic,
                                       subtopic,
                                       x,
                                       y,
                                       z,
                                       sim_timestamp);
}


void AgentDataDriver::slot_comm_sent_location_params(const QString& agentIdSnd,
                                                     const QString& agentIdRcv,
                                                     const QString& topic,
                                                     const QString& subtopic,
                                                     const double& lon,
                                                     const double& lat,
                                                     const double& hgt,
                                                     const int& ref,
                                                     const double& sim_timestamp)
{
    //std::cout<<"comm send recv location id "<<getIdStr().toStdString()<<" "<<agentIdRcv.toStdString()<<" subtopic "<< subtopic.toStdString() <<" val lon "<< lon <<" lat "<<lat <<" hgt "<<hgt <<" ref "<<ref<<std::endl;

    if (!m_bAgentValid.load() || !m_pAgent)
    {
        return;
    }

    if(!runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE() && m_pTransTool)
    {
        UINT64 sendagentid = agentIdSnd.toULongLong();
        UINT64 recvagentid = agentIdRcv.toULongLong();
        auto sendagent = iagnt::InstagentPool::instance()->instagnt_or_null(sendagentid);
        auto recvagent = iagnt::InstagentPool::instance()->instagnt_or_null(recvagentid);


        iagnt::AgentLifeSpan  sendagentAgentLifeSpanstatus = sendagent->lifespan_status();
        iagnt::AgentLifeSpan  recvagentAgentLifeSpanstatus = recvagent->lifespan_status();

        if (sendagent && recvagent &&
//            (sendagentAgentLifeSpanstatus == iagnt::AgentLifeSpanWorking) &&
            (recvagentAgentLifeSpanstatus == iagnt::AgentLifeSpanWorking) &&
//            sendagent->get_lifespan_status() == iagnt::Instagent::E_LIFESPAN_STATUS_VALID &&
            recvagent->get_lifespan_status() == iagnt::Instagent::E_LIFESPAN_STATUS_VALID)
        {
            UINT64 timestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
            double cur_sim_timestamp = geactorhub::ConfigManager::getInstance().sim_timestamp();
            ////////////////////////////////////////////////////////////////////////////////////
            double send_lon;
            double send_lat;
            double send_hgt;
            int send_ref;
            sendagent->position(send_lon, send_lat, send_hgt, send_ref);

            double send_roll;
            double send_pitch;
            double send_azimuth;
            sendagent->attitude(send_roll,
                          send_pitch,
                          send_azimuth);

            double send_speed = sendagent->speed();
            if (sendagent->mounting_parent() != nullptr)
            {
                send_speed = sendagent->mounting_parent()->speed();
            }
            QString send_iffcode = sendagent->iffcode();
            ////////////////////////////////////////////////////////////////////////////////////
            double recv_lon;
            double recv_lat;
            double recv_hgt;
            int recv_ref;
            recvagent->position(recv_lon, recv_lat, recv_hgt, recv_ref);

            double recv_roll;
            double recv_pitch;
            double recv_azimuth;
            recvagent->attitude(recv_roll,
                                recv_pitch,
                                recv_azimuth);

            ::msg::AgentRelationInfo::E_RELATIONTYPE  relationType = ::msg::AgentRelationInfo::E_RELATIONTYPE_COMM;
            double recv_speed = recvagent->speed();
            if (recvagent->mounting_parent() != nullptr)
            {
                recv_speed = recvagent->mounting_parent()->speed();
            }
            QString recv_iffcode = recvagent->iffcode();
            ////////////////////////////////////////////////////////////////////////////////////
            ::msg::AgentRelationInfo::msg_AgentInfo src;
            src.set_agentid(QString::number(sendagentid).toStdString());
            src.set_sensingmediaid(QString::number(relationType).toStdString());
            src.set_timestamp(QString::number(timestamp).toStdString());
            src.set_sim_timestamp(QString::number(cur_sim_timestamp).toStdString());
            src.set_lon(send_lon);
            src.set_lat(send_lat);
            src.set_amsl(send_hgt);
            src.set_ref(send_ref);
            src.set_roll(send_roll);
            src.set_pitch(send_pitch);
            src.set_yaw(send_azimuth);
            src.set_speed(send_speed);
            src.set_iffcode(send_iffcode.toStdString());

            ::msg::AgentRelationInfo::msg_AgentInfo dst;
            dst.set_agentid(QString::number(recvagentid).toStdString());
            dst.set_sensingmediaid(QString::number(relationType).toStdString());
            dst.set_timestamp(QString::number(timestamp).toStdString());
            dst.set_sim_timestamp(QString::number(cur_sim_timestamp).toStdString());
            dst.set_lon(recv_lon);
            dst.set_lat(recv_lat);
            dst.set_amsl(recv_hgt);
            dst.set_ref(recv_ref);
            dst.set_roll(recv_roll);
            dst.set_pitch(recv_pitch);
            dst.set_yaw(recv_azimuth);
            dst.set_speed(recv_speed);
            dst.set_iffcode(recv_iffcode.toStdString());

            ::msg::AgentRelationInfo::msg_AgentInfo dst_ = dst;
            ::msg::AgentRelationInfo::E_REFRESHTYPE refreshtype = is_agent_relation_info_exist(sendagentid, recvagentid, 0,relationType) ? ::msg::AgentRelationInfo::E_REFRESHTYPE_UPDATE : ::msg::AgentRelationInfo::E_REFRESHTYPE_ADD;

            double _distance = geactorhub::ConfigManager::getInstance().calc_dist(send_lat, send_lon, recv_lat, recv_lon);
            m_pTransTool->updateAgentRelationInfo(/*std::move*/(src),
                                                  /*std::move*/(dst),
                                                  relationType,
                                                  refreshtype,
                                                  _distance,
                                                  0);

            update_agent_relation_info(sendagentid, recvagentid, 0, relationType, refreshtype);

            ////////////////////////////////////////////////////////////////////////////////////
#if 1
            QString targetidval;
            bool bok = m_pAgent->varpool()->get_var_data_string("targetid",targetidval);
            if(bok)
            {
                UINT64 targetagentid = targetidval.toULongLong();
                auto targetagent = iagnt::InstagentPool::instance()->instagnt_or_null(targetagentid);
                if(targetagent)
                {
                    double target_roll;
                    double target_pitch;
                    double target_azimuth;
                    targetagent->attitude(target_roll,
                                          target_pitch,
                                          target_azimuth);

                    ::msg::AgentRelationInfo::E_RELATIONTYPE  trackrelationType = ::msg::AgentRelationInfo::E_RELATIONTYPE_TRACK;
                    double target_speed = targetagent->speed();
                    if (targetagent->mounting_parent() != nullptr)
                    {
                        target_speed = targetagent->mounting_parent()->speed();
                    }
                    QString target_iffcode = targetagent->iffcode();
                    ::msg::AgentRelationInfo::msg_AgentInfo trackdst;
                    trackdst.set_agentid(QString::number(targetagentid).toStdString());
                    trackdst.set_sensingmediaid(QString::number(trackrelationType).toStdString());
                    trackdst.set_timestamp(QString::number(timestamp).toStdString());
                    trackdst.set_sim_timestamp(QString::number(sim_timestamp).toStdString());
                    trackdst.set_lon(lon);
                    trackdst.set_lat(lat);
                    trackdst.set_amsl(hgt);
                    trackdst.set_ref(ref);
                    trackdst.set_roll(target_roll);
                    trackdst.set_pitch(target_pitch);
                    trackdst.set_yaw(target_azimuth);
                    trackdst.set_speed(target_speed);
                    trackdst.set_iffcode(target_iffcode.toStdString());

                    ::msg::AgentRelationInfo::E_REFRESHTYPE trackrefreshtype = is_agent_relation_info_exist(recvagentid, targetagentid, 0,trackrelationType) ? ::msg::AgentRelationInfo::E_REFRESHTYPE_UPDATE : ::msg::AgentRelationInfo::E_REFRESHTYPE_ADD;


                    double track_distance = geactorhub::ConfigManager::getInstance().calc_dist(lat, lon, recv_lat, recv_lon);
                    m_pTransTool->updateAgentRelationInfo(/*std::move*/(dst),
                                                          /*std::move*/(trackdst),
                                                          trackrelationType,
                                                          trackrefreshtype,
                                                          track_distance,
                                                          0);

                    update_agent_relation_info(recvagentid, targetagentid, 0, trackrelationType, trackrefreshtype);
                }
            }
#endif
            ////////////////////////////////////////////////////////////////////////////////////
        }
    }


    m_pAgent->slotProcessCommRecvLocation(agentIdSnd,
                                       agentIdRcv,
                                       topic,
                                       subtopic,
                                       lon,
                                       lat,
                                       hgt,
                                       ref,
                                       sim_timestamp);
}

void AgentDataDriver::slot_comm_stack_sent_frame_params(const QString &agentIdSnd,
                                                        const QString &agentIdRcv,
                                                        const QString &cmmstkUsage,
                                                        const QString &engineKeyedName,
                                                        const QString &frameHexTxt,
                                                        const uint64_t &i_frame_timestamp)
{
//    std::cout<<"comm stack send recv frame id "<<agentIdSnd.toStdString()<<" "<<agentIdRcv.toStdString()<<" cmmstkUsage "<< cmmstkUsage.toStdString()<<" engineKeyedName "<< engineKeyedName.toStdString()<<" frameHexTxt "<< frameHexTxt.toStdString()<<std::endl;
    EASY_FUNCTION(profiler::colors::BlueGrey)

    if (!m_bAgentValid.load() || !m_pAgent)
    {
        return;
    }

    auto update_agents_relation_info=[&](const ::msg::AgentRelationInfo::E_RELATIONTYPE& relationType, bool bExtract = true)
    {
        EASY_FUNCTION(profiler::colors::BlueGrey)

        UINT64 sendagentid = agentIdSnd.toULongLong();
        UINT64 recvagentid = agentIdRcv.toULongLong();
        auto sendagent = iagnt::InstagentPool::instance()->instagnt_or_null(sendagentid);
        auto recvagent = iagnt::InstagentPool::instance()->instagnt_or_null(recvagentid);

        iagnt::AgentLifeSpan  sendagentAgentLifeSpanstatus = sendagent->lifespan_status();
        iagnt::AgentLifeSpan  recvagentAgentLifeSpanstatus = recvagent->lifespan_status();

        if (sendagent && recvagent &&
            //            (sendagentAgentLifeSpanstatus == iagnt::AgentLifeSpanWorking) &&
            (recvagentAgentLifeSpanstatus == iagnt::AgentLifeSpanWorking) &&
            //            sendagent->get_lifespan_status() == iagnt::Instagent::E_LIFESPAN_STATUS_VALID &&
            recvagent->get_lifespan_status() == iagnt::Instagent::E_LIFESPAN_STATUS_VALID)
        {
            UINT64 timestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
            double cur_sim_timestamp = geactorhub::ConfigManager::getInstance().sim_timestamp();
            ////////////////////////////////////////////////////////////////////////////////////
            double send_lon;
            double send_lat;
            double send_hgt;
            int send_ref;
            sendagent->position(send_lon, send_lat, send_hgt, send_ref);

            double send_roll;
            double send_pitch;
            double send_azimuth;
            sendagent->attitude(send_roll,
                                send_pitch,
                                send_azimuth);

            double send_speed = sendagent->speed();
            if (sendagent->mounting_parent() != nullptr)
            {
                send_speed = sendagent->mounting_parent()->speed();
            }

            QString send_iffcode = sendagent->iffcode();
            ////////////////////////////////////////////////////////////////////////////////////
            double recv_lon;
            double recv_lat;
            double recv_hgt;
            int recv_ref;
            recvagent->position(recv_lon, recv_lat, recv_hgt, recv_ref);

            double recv_roll;
            double recv_pitch;
            double recv_azimuth;
            recvagent->attitude(recv_roll,
                                recv_pitch,
                                recv_azimuth);

            double recv_speed = recvagent->speed();
            if (recvagent->mounting_parent() != nullptr)
            {
                recv_speed = recvagent->mounting_parent()->speed();
            }
            QString recv_iffcode = recvagent->iffcode();
            ////////////////////////////////////////////////////////////////////////////////////
            ::msg::AgentRelationInfo::msg_AgentInfo src;
            src.set_agentid(QString::number(sendagentid).toStdString());
            src.set_sensingmediaid(QString::number(relationType).toStdString());
            src.set_timestamp(QString::number(timestamp).toStdString());
            src.set_sim_timestamp(QString::number(cur_sim_timestamp).toStdString());
            src.set_lon(send_lon);
            src.set_lat(send_lat);
            src.set_amsl(send_hgt);
            src.set_ref(send_ref);
            src.set_roll(send_roll);
            src.set_pitch(send_pitch);
            src.set_yaw(send_azimuth);
            src.set_speed(send_speed);
            src.set_iffcode(send_iffcode.toStdString());

            ::msg::AgentRelationInfo::msg_AgentInfo dst;
            dst.set_agentid(QString::number(recvagentid).toStdString());
            dst.set_sensingmediaid(QString::number(relationType).toStdString());
            dst.set_timestamp(QString::number(timestamp).toStdString());
            dst.set_sim_timestamp(QString::number(cur_sim_timestamp).toStdString());
            dst.set_lon(recv_lon);
            dst.set_lat(recv_lat);
            dst.set_amsl(recv_hgt);
            dst.set_ref(recv_ref);
            dst.set_roll(recv_roll);
            dst.set_pitch(recv_pitch);
            dst.set_yaw(recv_azimuth);
            dst.set_speed(recv_speed);
            dst.set_iffcode(recv_iffcode.toStdString());

            ::msg::AgentRelationInfo::E_REFRESHTYPE refreshtype = is_agent_relation_info_exist(sendagentid, recvagentid, 0,relationType) ? ::msg::AgentRelationInfo::E_REFRESHTYPE_UPDATE : ::msg::AgentRelationInfo::E_REFRESHTYPE_ADD;

            double _distance = geactorhub::ConfigManager::getInstance().calc_dist(send_lat, send_lon, recv_lat, recv_lon);
            m_pTransTool->updateAgentRelationInfo(/*std::move*/(src),
                                                  /*std::move*/(dst),
                                                  relationType,
                                                  refreshtype,
                                                  _distance,
                                                  0);

            update_agent_relation_info(sendagentid, recvagentid, 0, relationType, refreshtype);


            QString ooda_type="";

            switch(relationType)
            {
            case ::msg::AgentRelationInfo::E_RELATIONTYPE_IFF_REQUEST:ooda_type = gaeacomm::ConnectionRedis::get_o2_iffrequest();break;
            case ::msg::AgentRelationInfo::E_RELATIONTYPE_IFF_RESPONSE:ooda_type = gaeacomm::ConnectionRedis::get_o2_iffresponse();break;
            case ::msg::AgentRelationInfo::E_RELATIONTYPE_COMM:ooda_type = gaeacomm::ConnectionRedis::get_o2_commstacktargeting();break;
            default:break;
            }
            if(!ooda_type.isEmpty())
            {
                gaeacomm::ConnectionRedis::getInstance().update_ooda_content(agentIdSnd,
                                                                             agentIdRcv,
                                                                             ooda_type,
                                                                             send_lon,
                                                                             send_lat,
                                                                             send_hgt,
                                                                             send_ref,
                                                                             cur_sim_timestamp,
                                                                             recv_lon,
                                                                             recv_lat,
                                                                             recv_hgt,
                                                                             recv_ref,
                                                                             cur_sim_timestamp);
            }


            if(relationType == ::msg::AgentRelationInfo::E_RELATIONTYPE_COMM)
            {
#if 1
                ///////////////////////////////////////////////////////////////////////////////////////
                QString targetidstr;
                if(m_pAgent->varpool()->get_var_data_string("targetid",targetidstr) && targetidstr != "0")
                {

                    auto updateInfo=[&](const QString& targetfusionid, const gaeacomm::LocationInformationBase& location)
                    {
                        QStringList allmapkeywords = m_pAgent->cmmstk_rcv()->getKeywords(cmmstkUsage,engineKeyedName);

                        auto update_ooda_type_status=[&](const QString& var_name){
                            QString staus_name = var_name+"status";
                            auto vardef = m_pAgent->vardefs()->vardef_or_null(staus_name);
                            if (vardef)
                            {
                                switch (vardef->varType()) {
                                case iagnt::AGENT_VARDEF_NUMBER:
                                {
                                    double value = 1.0;
                                    m_pAgent->varpool()->set_var_data<double>(staus_name, value);
                                } break;
                                case iagnt::AGENT_VARDEF_INTEGER:
                                {
                                    int32_t value = 1;
                                    m_pAgent->varpool()->set_var_data<int32_t>(staus_name, value);
                                } break;
                                case iagnt::AGENT_VARDEF_STRING:
                                {
                                    QString value=var_name;
                                    m_pAgent->varpool()->set_var_data<QString>(var_name, value);
                                } break;
                                default:
                                    break;
                                }
                            }
                        };

                        if (allmapkeywords.contains("Navigatable"))
                        {
                            ooda_type = gaeacomm::ConnectionRedis::get_a_intercept();
                            gaeacomm::ConnectionRedis::getInstance().update_ooda_content(agentIdRcv,
                                                                                         targetfusionid,
                                                                                         ooda_type,
                                                                                         recv_lon,
                                                                                         recv_lat,
                                                                                         recv_hgt,
                                                                                         recv_ref,
                                                                                         cur_sim_timestamp,
                                                                                         location.rt_target_lon_,
                                                                                         location.rt_target_lat_,
                                                                                         location.rt_target_hgt_,
                                                                                         location.rt_target_ref_,
                                                                                         location.rt_target_sim_timestamp);

                            update_ooda_type_status("intercept");
                        }
                        else if (allmapkeywords.contains("PointTo"))
                        {
                            auto smdlist = m_pAgent->sensingmedia_indexes();

                            auto sensingmedia_indexes_itor1 = smdlist.begin();
                            while(sensingmedia_indexes_itor1 != smdlist.end())
                            {
                                const ifldmd::SensingMediaIdType& sensingmedia_modsig_idtmp = sensingmedia_indexes_itor1->first;

                                const std::tuple<ifldmd::FieldMediaIndexType, QString, ifldmd::WAVE_PTY_USAGE_TYPE> & smdtype = sensingmedia_indexes_itor1->second;
                                const ifldmd::WAVE_PTY_USAGE_TYPE & usage_type =std::get<2>(smdtype);
                                ifldmd::InstSensingMedia * smd = m_pAgent->sensingmedia_or_null(sensingmedia_modsig_idtmp);
                                if(smd && smd->workingmode() != ifldmd::FMD_WKMD____SLEEP___)
                                {
                                    switch (smd->usage_type())
                                    {
                                    case ifldmd::WAVE_PTY_USAGE_INTFERNCE:
                                    {
                                        ooda_type = gaeacomm::ConnectionRedis::get_a_interfere();
                                        update_ooda_type_status("interfere");
                                    }break;
                                    case ifldmd::WAVE_PTY_USAGE_SUPRESSOR:
                                    {
                                        ooda_type = gaeacomm::ConnectionRedis::get_a_suppress();
                                        update_ooda_type_status("suppress");
                                    }break;
                                    default:ooda_type = "";break;
                                    }
                                    if(!ooda_type.isEmpty())
                                    {
                                        gaeacomm::ConnectionRedis::getInstance().update_ooda_content(agentIdRcv,
                                                                                                     targetfusionid,
                                                                                                     ooda_type,
                                                                                                     recv_lon,
                                                                                                     recv_lat,
                                                                                                     recv_hgt,
                                                                                                     recv_ref,
                                                                                                     cur_sim_timestamp,
                                                                                                     location.rt_target_lon_,
                                                                                                     location.rt_target_lat_,
                                                                                                     location.rt_target_hgt_,
                                                                                                     location.rt_target_ref_,
                                                                                                     location.rt_target_sim_timestamp);
                                    }
                                }
                                sensingmedia_indexes_itor1++;
                            }
                        }
                    };
#ifdef USING_TRANS_BY_ECAL
                    auto targethandinglocation = gaeacomm::GaeaComm::getInstance().conn_channel().get_target_handling_id_location(agentIdSnd.toULongLong(), this->iffcode().toStdString(), targetidstr.toULongLong());

                    if(!targethandinglocation.empty())
                    {
#if 0
                        gaeacomm::ConnectionGraph::update_ooda_content(agentIdSnd,
                                                                       agentIdRcv,
                                                                       gaeacomm::ConnectionRedis::get_d_handletarget(),
                                                                       send_lon,
                                                                       send_lat,
                                                                       send_hgt,
                                                                       send_ref,
                                                                       cur_sim_timestamp,
                                                                       recv_lon,
                                                                       recv_lat,
                                                                       recv_hgt,
                                                                       recv_ref,
                                                                       cur_sim_timestamp);

#endif

                        auto itor = targethandinglocation.begin();
                        while(itor != targethandinglocation.end())
                        {
                            QString targetfusionid = gaeacomm::ConnectionRedis::get_tgtfsn_id_key(itor->first.target_index, itor->first.fusion_id);

                            updateInfo(targetfusionid, itor->second);
                            itor++;
                        }
                    }
#else
                    std::optional<QString>  targetfusionid = gaeacomm::ConnectionGraph::get_target_fusion_id(agentIdSnd.toULongLong(),
                                                                                                                   targetidstr,
                                                                                                                   this->iffcode());
                    if(targetfusionid.has_value())
                    {
#if 0
                        gaeacomm::ConnectionGraph::update_ooda_content(agentIdSnd,
                                                                       agentIdRcv,
                                                                       gaeacomm::ConnectionRedis::get_d_handletarget(),
                                                                       send_lon,
                                                                       send_lat,
                                                                       send_hgt,
                                                                       send_ref,
                                                                       cur_sim_timestamp,
                                                                       recv_lon,
                                                                       recv_lat,
                                                                       recv_hgt,
                                                                       recv_ref,
                                                                       cur_sim_timestamp);

#endif
                        std::optional<gaeacomm::LocationInformationBase> location = gaeacomm::ConnectionGraph::get_handing_id_key_location(targetfusionid.value());

                        if(location.has_value())
                        {
                            updateInfo(targetfusionid.value(), location.value());
                        }
                    }

#endif
                }
                ///////////////////////////////////////////////////////////////////////////////////////
#endif
            }
        }
    };

    if(cmmstkUsage == "Iff_request")
    {
        update_agents_relation_info(::msg::AgentRelationInfo::E_RELATIONTYPE_IFF_REQUEST);
        update_agents_relation_info(::msg::AgentRelationInfo::E_RELATIONTYPE_IFF_THREAT);
        QString iffcode = m_pAgent->iffcode();
        //        std::cout<<"++++++++++++++++++++++comm stack send recv Iff_request frame id "<<agentIdSnd.toStdString()<<" "<<agentIdRcv.toStdString()<<" cmmstkUsage "<< cmmstkUsage.toStdString()<<" engineKeyedName "<< engineKeyedName.toStdString()<<" frameHexTxt "<< frameHexTxt.toStdString()<<std::endl;
        if(iffcode == frameHexTxt)
        {
            QString commStackUsage = "Iff_response";
            QString engineKeyedName_tmp = "IFF_RESPONSE";

            UINT64 recvagentid = agentIdRcv.toULongLong();
            auto recvagent = iagnt::InstagentPool::instance()->instagnt_or_null(recvagentid);
            if(recvagent)
            {
                double _lon;
                double _lat;
                double _hgt;
                int _ref;
                double _sim_timestamp = geactorhub::ConfigManager::getInstance().sim_timestamp();
                recvagent->position(_lon, _lat, _hgt, _ref);
                double _speed = recvagent->speed();
                if (recvagent->mounting_parent() != nullptr)
                {
                    _speed = recvagent->mounting_parent()->speed();
                }
                double _roll;
                double _pitch;
                double _azimuth;
                recvagent->attitude(_roll,
                                    _pitch,
                                    _azimuth);
                QJsonObject returnframeobj;
                returnframeobj.insert("lon",_lon);
                returnframeobj.insert("lat",_lat);
                returnframeobj.insert("hgt",_hgt);
                returnframeobj.insert("ref",_ref);
                returnframeobj.insert("sim_timestamp",_sim_timestamp);
                returnframeobj.insert("speed",_speed);
                returnframeobj.insert("roll",_roll);
                returnframeobj.insert("pitch",_pitch);
                returnframeobj.insert("azimuth",_azimuth);
                returnframeobj.insert("iffcode",iffcode);
                QString frameHexTxt_tmp = aos::AosKernelCommon::json_object_to_string(returnframeobj);
                auto& comm = gaeacomm::GaeaComm::getInstance();
                comm.commStackSend(agentIdRcv, agentIdSnd, commStackUsage, engineKeyedName_tmp, frameHexTxt_tmp);
            }
        }
    }
    else if(cmmstkUsage == "Iff_response")
    {
        QJsonObject responseframeobj = aos::AosKernelCommon::string_to_json_object(frameHexTxt);
        auto response_iffcode = responseframeobj.value("iffcode").toString();
        QString iffcode = m_pAgent->iffcode();
        if(iffcode == response_iffcode)
        {
            update_agents_relation_info(::msg::AgentRelationInfo::E_RELATIONTYPE_IFF_RESPONSE);
            //        std::cout<<"***********************comm stack send recv Iff_response frame id "<<agentIdSnd.toStdString()<<" "<<agentIdRcv.toStdString()<<" cmmstkUsage "<< cmmstkUsage.toStdString()<<" engineKeyedName "<< engineKeyedName.toStdString()<<" frameHexTxt "<< frameHexTxt.toStdString()<<std::endl;

            double _lon = responseframeobj.value("lon").toDouble();
            double _lat = responseframeobj.value("lat").toDouble();
            double _hgt = responseframeobj.value("hgt").toDouble();
            int _ref = responseframeobj.value("ref").toInt();
            double _sim_timestamp = responseframeobj.value("sim_timestamp").toDouble();

            double _speed = responseframeobj.value("speed").toDouble();
            double _roll = responseframeobj.value("roll").toDouble();
            double _pitch = responseframeobj.value("pitch").toDouble();
            double _azimuth = responseframeobj.value("azimuth").toDouble();
            AgentDataDriver::E_IFF_DEAL_TYPE bnoThreat = deal_iff_agent_threat_status(agentIdSnd,
                                                                                      _lon,
                                                                                      _lat,
                                                                                      _hgt,
                                                                                      _ref,
                                                                                      _sim_timestamp,
                                                                                      _speed,
                                                                                      _roll,
                                                                                      _pitch,
                                                                                      _azimuth);

            switch (bnoThreat) {
            case AgentDataDriver::E_IFF_DEAL_TYPE_TARGETHANDING_NOTHREAT:
            {
                update_agents_relation_info(::msg::AgentRelationInfo::E_RELATIONTYPE_IFF_NOTHREAT);
            }
            break;
//            case AgentDataDriver::E_IFF_DEAL_TYPE_TARGETHANDING_THREAT:
//            {
//                update_agents_relation_info(::msg::AgentRelationInfo::E_RELATIONTYPE_IFF_THREAT);
//            }
//            break;
//            case AgentDataDriver::E_IFF_DEAL_TYPE_NOT_TARGETHANDING_NEED_CHECK_IFFCODE:
//            {
//            }
//            break;
            default:
                break;
            }
//            std::string threatstatus = bnoThreat ? "no threat":"threat";
//            std::cout<<" deal response ----------------------------------"<<agentIdSnd.toStdString()<<" "<< threatstatus <<"----------------------------------"<<(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs() - i_frame_timestamp )<<" ms\n";
        }
    }
    else
    {

        bool bExtract = m_pAgent->slotProcessCommStackRecvFrame(agentIdSnd,
                                                             agentIdRcv,
                                                             cmmstkUsage,
                                                             engineKeyedName,
                                                             frameHexTxt);

        if(!runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE() && m_pTransTool)
        {
            update_agents_relation_info(::msg::AgentRelationInfo::E_RELATIONTYPE_COMM,bExtract);
        }
    }
}


QString AgentDataDriver::agentkey() const
{
    if(m_pAgent)
    {
        return m_pAgent->agentKey();
    }
    return QString();
}


void AgentDataDriver::setagentkey(const QString &agentkey)
{
    if(m_pAgent)
    {
        m_pAgent->setAgentKey(agentkey);
    }
}

QString AgentDataDriver::iffcode() const
{
    if(m_pAgent)
    {
        return m_pAgent->iffcode();
    }
    return QString();
}

void AgentDataDriver::setIffcode(const QString &newIffcode)
{
    if(m_pAgent)
    {
        m_pAgent->setIffcode(newIffcode);
    }
}

QStringList AgentDataDriver::clusterCodesjsa() const
{
    if(m_pAgent)
    {
        return m_pAgent->clusterCodesjsa();
    }
    return QStringList();

}

void AgentDataDriver::setClusterCodesjsa(const QStringList &newClusterCodesjsa)
{
    if(m_pAgent)
    {
        m_pAgent->setClusterCodesjsa(newClusterCodesjsa);
    }
}

QString AgentDataDriver::agentLabel() const
{
    if(m_pAgent)
    {
        return m_pAgent->agentLabel();
    }
    return QString();

}
void AgentDataDriver::setagentLabel(const QString &agentLabel)
{
    ::BaseDataDriver::setagentLabel(agentLabel);
    if(m_pAgent)
    {
        m_pAgent->setagentLabel(agentLabel);
    }
}

UINT64 AgentDataDriver::getPoiEventEntityId(const QString& poiname)
{
    UINT64 iEntity_id = 0;
    if(m_bAgentValid.load() && m_pAgent)
    {

        auto poi = m_pAgent->poi_or_null_by_keyword(poiname);
        if (poi)
        {
            auto keylist = poi->poiKey().split("_");
            if(keylist.size() == 2)
            {
                uint64_t poiid = keylist.at(1).toULongLong();
                iEntity_id = m_pAgent->get_event_occupy_agent_id(poiid);
            }
        }

    }
    return iEntity_id;
}

void AgentDataDriver::record_event_to_sence(const E_EVENT_MODE &eventType, const EVENT_KEY_TYPE &eventtitle, const E_ULID_TYPE &entityulidType)
{
    if(entityulidType == E_ULID_TYPE_SENSINGMEDIA)
    {
        switch (eventType) {
        case E_EVENT_MODE_ADD:
        {
            QPair<TYPE_ULID,TYPE_ULID> pair = qMakePair(eventtitle.sensorid, eventtitle.entityid);
            QPair<TYPE_ULID,TYPE_ULID> pair2 = qMakePair(eventtitle.entityid, eventtitle.sensorid);
            QWriteLocker locker(&m_conflicts_mutex);
            auto itor = m_conflicts.find(pair);
            auto itor2 = m_conflicts.find(pair2);

            //未存在 a-->b / b-->a  两个实体间的发现事件，则将 a-->b 的发现事件 记录
            if(itor == m_conflicts.end() && itor2 == m_conflicts.end())
            {
                m_conflicts.insert(std::make_pair(pair, E_CONFLICT_TYPE_UNKOWN));
            }
            else
            {
                //a-->b 的发现事件 检查到存在 b-->a的事件 ，此处设置状态 ，表明 a-->b 且 b-->a 的状态存在
                if(itor2 != m_conflicts.end())
                {
                    QString tracestr = QString("+++++++++++++++++++++++++++++++ deal %1 %2 Conflicts").arg(eventtitle.sensorid).arg(eventtitle.entityid);
                    LOG_PRINT_STR_EX(tracestr);
                    itor2->second = E_CONFLICT_TYPE_NEED_DEAL;
                }
            }

        }break;
        case E_EVENT_MODE_REMOVE:
        {
            QWriteLocker locker(&m_conflicts_mutex);
            QPair<TYPE_ULID,TYPE_ULID> pair = qMakePair(eventtitle.sensorid, eventtitle.entityid);
            auto itor = m_conflicts.find(pair);
            if(itor != m_conflicts.end())
            {
                m_conflicts.erase(itor);
            }
            QPair<TYPE_ULID,TYPE_ULID> pair2 = qMakePair(eventtitle.entityid, eventtitle.sensorid);
            auto itor2 = m_conflicts.find(pair2);
            if(itor2 != m_conflicts.end())
            {
                m_conflicts.erase(itor2);
            }
        }break;
        default:
            break;
        }
    }
}


void AgentDataDriver::set_speed_delay_trigger_event_func_callback(const quint32 &delaytime, const iagnt::AgentIdType &agentid, const double &newspeed, bool bAdd)
{
    geactorhub::DriverPool::getInstance().set_speed_delay_trigger_event_func_callback(delaytime, agentid, newspeed, bAdd);
}

void AgentDataDriver::set_action_delay_trigger_func_callback(const quint32 &delaytime, const iagnt::AgentIdType &agentid, const QString &actionname, bool bAdd)
{
    geactorhub::DriverPool::getInstance().set_action_delay_trigger_func_callback(delaytime, agentid, actionname, bAdd);
}

void AgentDataDriver::set_dispatch_custom_msgframe_callback(const INT32 &messagecode, const UINT64 &agentId, std::vector<std::tuple<UINT32, std::string, std::string> > &&elements)
{
    geactorhub::DriverPool::getInstance().set_dispatch_custom_msgframe_callback(messagecode, agentId, std::move(elements));
}

void AgentDataDriver::set_agent_lifespan_clear_func_callback()
{
    if(m_pAgent)
    {
        deal_criterions();
        if(m_pAgent->get_lifespan_status() == iagnt::Instagent::E_LIFESPAN_STATUS_INVALID_STOP_STEP_CLEAR_RES)
        {            
            clear_();
            //agent->clear_all_resource();
            remove_repeat_period_action_events();
            m_pAgent->clear_reuse_resource();
            m_pAgent->set_lifespan_status(iagnt::Instagent::E_LIFESPAN_STATUS_INVALID);
        }
        else if(m_pAgent->get_lifespan_status() == iagnt::Instagent::E_LIFESPAN_STATUS_CLEAR_RES)
        {
//            clear_sensingmedia();
            auto smdlist = m_pAgent->sensingmedia_indexes();
            auto sensingmedia_indexes_itor = smdlist.begin();
            while(sensingmedia_indexes_itor != smdlist.end())
            {
                const ifldmd::SensingMediaIdType& sensingmedia_modsig_id = sensingmedia_indexes_itor->first;
                ifldmd::InstSensingMedia * smd = m_pAgent->sensingmedia_or_null(sensingmedia_modsig_id);
                if(smd /*&& smd->workingmode() != ifldmd::FMD_WKMD____SLEEP___*/)
                {
                    smd->set_workingmode(ifldmd::FMD_WKMD____SLEEP___);
                }
                sensingmedia_indexes_itor++;
            }

            clear_sensingmedia();
//            remove_repeat_period_action_events();
//            m_pAgent->clear_reuse_resource();
        }
    }
}

void AgentDataDriver::set_agent_detach_func_callback(const iagnt::AgentIdType &agentid, const iagnt::AgentIdType &parent_agent_id, bool bDetach)
{
    geactorhub::DriverPool::getInstance().append_debug_agent_detach(agentid, parent_agent_id, bDetach);

    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
    {
#ifdef USING_TRANS_BY_ECAL
        const auto& parentid = get_instagent_id();
        const auto& childid = agentid;
        {
            auto chids = gaeacomm::GaeaComm::getInstance().conn_channel().get_agent_childs(parentid);
            if(chids.has_value())
            {
                auto _child_itor = chids.value().find(childid);
                if(_child_itor != chids.value().end())
                {
                    auto jsonobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(_child_itor->second));
                    jsonobj.insert("attachstatus",bDetach ? false:true);
                    QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);
                    gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateAgent_content(parentid,E_AGENT_CONTENT_TYPE_CHILDDATA, QString::number(childid).toStdString(), val.toStdString());
                }
            }
        }

        {
            auto parents = gaeacomm::GaeaComm::getInstance().conn_channel().get_agent_parents(childid);
            if(parents.has_value())
            {
                auto _parent_itor = parents.value().find(parentid);
                if(_parent_itor != parents.value().end())
                {
                    auto jsonobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(_parent_itor->second));
                    jsonobj.insert("attachstatus",bDetach ? false:true);
                    QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);
                    gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateAgent_content(childid,E_AGENT_CONTENT_TYPE_PARENTDATA, QString::number(parentid).toStdString(), val.toStdString());
                }
            }
        }
#else

        auto parent_hashkey = gaeacomm::ConnectionRedis::get_attach_hash_head_key(get_instagent_id()).toStdString();
        auto child_hashkey = gaeacomm::ConnectionRedis::get_attach_hash_head_key(agentid).toStdString();
        auto fieldkey = gaeacomm::ConnectionRedis::get_attach_hash_field_head_key(agentid).toStdString();

        /////////////////////////////////////////////////////////////////////////////////////////////////////
        auto update_attach_status=[&bDetach](const std::string &key, const std::string &field)
        {
            std::string agent_bid_pattern_str;
            if(RedisManager::getInstance().get_hash(key, field, agent_bid_pattern_str))
            {
                auto jsonobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(agent_bid_pattern_str));
                jsonobj.insert("attachstatus",bDetach ? false:true);
                QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);
                RedisManager::getInstance().set_hash(key, field, val.toStdString());
            }
        };
        /////////////////////////////////////////////////////////////////////////////////////////////////////
        update_attach_status(parent_hashkey, fieldkey);
        update_attach_status(child_hashkey, parent_hashkey);
#endif
    }
}

void AgentDataDriver::navigate_target_update_callback(const iagnt::AgentIdType &agentid, const double &lon, const double &lat, const double &hgt, const int &ref, const double &sim_timestamp)
{
    if(!m_pTransTool)
    {
        return;
    }
    UINT64 recvagentid = agentid;
    auto recvagent = iagnt::InstagentPool::instance()->instagnt_or_null(recvagentid);

    if (!recvagent)
    {
        return;
    }

    QString targetidval;
    bool bok = recvagent->varpool()->get_var_data_string("targetid",targetidval);

    if(!bok)
    {
        return;
    }
    UINT64 targetagentid = targetidval.toULongLong();
    auto targetagent = iagnt::InstagentPool::instance()->instagnt_or_null(targetagentid);
    if(!targetagent)
    {
        return;
    }
    UINT64 timestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    double cur_sim_timestamp = geactorhub::ConfigManager::getInstance().sim_timestamp();

    ////////////////////////////////////////////////////////////////////////////////////
    double recv_lon;
    double recv_lat;
    double recv_hgt;
    int recv_ref;
    recvagent->position(recv_lon, recv_lat, recv_hgt, recv_ref);

    double recv_roll;
    double recv_pitch;
    double recv_azimuth;
    recvagent->attitude(recv_roll,
                        recv_pitch,
                        recv_azimuth);

    double recv_speed = recvagent->speed();
    QString recv_iffcode = recvagent->iffcode();
    ////////////////////////////////////////////////////////////////////////////////////
    ::msg::AgentRelationInfo::msg_AgentInfo src;
    src.set_agentid(QString::number(recvagentid).toStdString());
    src.set_sensingmediaid(QString::number(0).toStdString());
    src.set_timestamp(QString::number(timestamp).toStdString());
    src.set_sim_timestamp(QString::number(cur_sim_timestamp).toStdString());
    src.set_lon(recv_lon);
    src.set_lat(recv_lat);
    src.set_amsl(recv_hgt);
    src.set_ref(recv_ref);
    src.set_roll(recv_roll);
    src.set_pitch(recv_pitch);
    src.set_yaw(recv_azimuth);
    src.set_speed(recv_speed);
    src.set_iffcode(recv_iffcode.toStdString());
    ////////////////////////////////////////////////////////////////////////////////////
    double target_roll;
    double target_pitch;
    double target_azimuth;
    targetagent->attitude(target_roll,
                          target_pitch,
                          target_azimuth);
    ::msg::AgentRelationInfo::E_RELATIONTYPE  trackrelationType = ::msg::AgentRelationInfo::E_RELATIONTYPE_TRACK;

    double target_speed = targetagent->speed();
    if (targetagent->mounting_parent() != nullptr)
    {
        target_speed = targetagent->mounting_parent()->speed();
    }
    QString target_iffcode = targetagent->iffcode();
    ::msg::AgentRelationInfo::msg_AgentInfo dst;
    dst.set_agentid(QString::number(targetagentid).toStdString());
    dst.set_sensingmediaid(QString::number(trackrelationType).toStdString());
    dst.set_timestamp(QString::number(timestamp).toStdString());
    dst.set_sim_timestamp(QString::number(sim_timestamp).toStdString());
    dst.set_lon(lon);
    dst.set_lat(lat);
    dst.set_amsl(hgt);
    dst.set_ref(ref);
    dst.set_roll(target_roll);
    dst.set_pitch(target_pitch);
    dst.set_yaw(target_azimuth);
    dst.set_speed(target_speed);
    dst.set_iffcode(target_iffcode.toStdString());

    ::msg::AgentRelationInfo::E_REFRESHTYPE trackrefreshtype = is_agent_relation_info_exist(recvagentid, targetagentid, 0,trackrelationType) ? ::msg::AgentRelationInfo::E_REFRESHTYPE_UPDATE : ::msg::AgentRelationInfo::E_REFRESHTYPE_ADD;

    double track_distance = geactorhub::ConfigManager::getInstance().calc_dist(lat, lon, recv_lat, recv_lon);
    m_pTransTool->updateAgentRelationInfo(/*std::move*/(src),
                                          /*std::move*/(dst),
                                          trackrelationType,
                                          trackrefreshtype,
                                          track_distance,
                                          0);

    update_agent_relation_info(recvagentid, targetagentid, 0, trackrelationType, trackrefreshtype);
}


void AgentDataDriver::deal_event_call_back_slot(const tagEventItem &eventItem)
{
    const bool trace_echosense = eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_usage == ifldmd::WAVE_PTY_USAGE_ECHOSENSE;
    ScopedOodaChainEventLog slot_event_scope(trace_echosense,
                                             QStringLiteral("agent_event_slot"),
                                             QStringLiteral("driver_id=%1 %2")
                                                 .arg(id())
                                                 .arg(describe_event_item(eventItem)));
    if(!m_bAgentValid.load())
    {
        if(trace_echosense)
        {
            append_lavic_ooda_chain_log(QStringLiteral("agent_event_slot_skip_invalid"),
                                        QStringLiteral("driver_id=%1 %2")
                                            .arg(id())
                                            .arg(describe_event_item(eventItem)));
        }
        return;
    }
    EASY_FUNCTION(profiler::colors::BlueGrey)
    if (m_pAgent)
    {
        const TIMESTAMP_TYPE &_timestamp = eventItem.m_eventinfo.m_timestamp;

        double _starttimestampdiff = (double)(_timestamp)/1000.0f;
        if(runningmode::RunningModeConfig::getInstance().get_USING_DEAL_EVENT_BY_TIMESTAMP_ORDER())
        {
            //更新事件的时间戳必须 在 增加/移除事件的时间戳之间，否则丢弃不处理
            if(!is_update_evenet_deal(eventItem, _starttimestampdiff))
            {
                append_lavic_ooda_chain_log(QStringLiteral("event_skip_timestamp_order"),
                                            QStringLiteral("driver_id=%1 starttimestampdiff=%2 %3")
                                                .arg(id())
                                                .arg(_starttimestampdiff, 0, 'f', 6)
                                                .arg(describe_event_item(eventItem)));
                return;
            }
        }
//        std::stringstream ss;
//        ss<<"agent_deal_event "<<eventItem.m_eventinfo.m_sensorid<<" "<< eventItem.m_eventinfo.m_sensingmediaid <<" "<<eventItem.m_eventinfo.m_entityid<<" "<<eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_usage<<"\n";
//        TRACE_LOG_PRINT_EX2(ss);
        //发现者
        const transdata_entityposinfo &sensorposinfo = eventItem.m_eventinfo.m_sensorposinfo;
        //被发现者
        const transdata_entityposinfo &entityposinfo = eventItem.m_eventinfo.m_entityposinfo;
        const transdata_sensorposinfo &sensordata = eventItem.m_eventinfo.m_sensorproprety;
        const double &dis = eventItem.m_eventinfo.m_distance;
        ifldmd::WAVE_PTY_USAGE_TYPE usage_type = (ifldmd::WAVE_PTY_USAGE_TYPE)sensordata.PARAM_wave_usage;
        auto run_ooda_reevaluate_for_event = [&](const QString &branch) {
            m_pAgent->do_ooda_reevaluate(sensordata.PARAM_wave_usage);
            if(usage_type != ifldmd::WAVE_PTY_USAGE_ECHOSENSE ||
                !runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT())
            {
                return;
            }

            const int fallback_usage = static_cast<int>(ifldmd::WAVE_PTY_USAGE_DETECTION);
            append_lavic_ooda_chain_log(QStringLiteral("ooda_reevaluate_echo_detection_fallback"),
                                        QStringLiteral("driver_id=%1 branch=%2 original_usage=%3 fallback_usage=%4 %5")
                                            .arg(id())
                                            .arg(branch)
                                            .arg(sensordata.PARAM_wave_usage)
                                            .arg(fallback_usage)
                                            .arg(describe_event_item(eventItem)));

            switch (iagnt::InstagentScriptBase::get_script_version())
            {
            case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
            {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
                iagnt::EvaluatorKeys keys;
                m_pAgent->updateEvaluatorSpace(keys.key_fbb_usage, QString::number(fallback_usage));
#endif
            }
            break;
            case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
            {
                if(m_pAgentHandleProcessor && m_pAgentHandleProcessor->get_pAgentHandle())
                {
                    m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_usage(fallback_usage);
                }
            }
            break;
            default:
                break;
            }

            m_pAgent->do_ooda_reevaluate(static_cast<uint8_t>(fallback_usage));

            switch (iagnt::InstagentScriptBase::get_script_version())
            {
            case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
            {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
                iagnt::EvaluatorKeys keys;
                m_pAgent->updateEvaluatorSpace(keys.key_fbb_usage, QString::number(sensordata.PARAM_wave_usage));
#endif
            }
            break;
            case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
            {
                if(m_pAgentHandleProcessor && m_pAgentHandleProcessor->get_pAgentHandle())
                {
                    m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_usage(sensordata.PARAM_wave_usage);
                }
            }
            break;
            default:
                break;
            }
        };
        if(usage_type == ifldmd::WAVE_PTY_USAGE_ECHOSENSE ||
           usage_type == ifldmd::WAVE_PTY_USAGE_DETECTION)
        {
            append_lavic_ooda_chain_log(QStringLiteral("event_in"),
                                        QStringLiteral("driver_id=%1 %2")
                                            .arg(id())
                                            .arg(describe_event_item(eventItem)));
        }

        auto deal_update_A_alpha_B_to_sensorcluster_input=[&](){
            if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
            {
                if(eventItem.m_sensorulidType != BaseDataDriver::E_ULID_TYPE_POI_SCENE /*&&
                    (eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_usage == ifldmd::WAVE_PTY_USAGE_ECHOSENSE ||
                     eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_usage == ifldmd::WAVE_PTY_USAGE_DETECTION ||
                                                                                            eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_usage == ifldmd::WAVE_PTY_USAGE___COMM___||
                                                                                            eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_usage == ifldmd::WAVE_PTY_USAGE_INTFERNCE||
                                                                                            eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_usage == ifldmd::WAVE_PTY_USAGE_SUPRESSOR)*/)
                {
                    m_pAgent->update_A_alpha_B_to_sensorcluster_input(eventItem.m_eventinfo, _timestamp, eventItem.m_eventType);
                }
            }
        };

        switch (usage_type) {
        case ifldmd::WAVE_PTY_USAGE_SPACEOVLP:
        {
            switch (eventItem.m_eDealType) {
            case BaseDataDriver::E_EVENT_DEAL_OBJECT_TYPE_SENSOR:
            {
                if(eventItem.m_entityulidType != BaseDataDriver::E_ULID_TYPE_POI_SCENE &&
                    eventItem.m_entityulidType != BaseDataDriver::E_ULID_TYPE_POI_AGENT)
                {
                    {
                        QWriteLocker agent_ooda_locker(m_pAgent->get_oodas_mutex());
                        iagnt::EvaluatorKeys keys;
                        //发现者逻辑
                        switch (eventItem.m_sensorulidType) {
                        case BaseDataDriver::E_ULID_TYPE_AGENT:break;
                        case BaseDataDriver::E_ULID_TYPE_SENSINGMEDIA:break;
                        case BaseDataDriver::E_ULID_TYPE_POI_SCENE:
                        case BaseDataDriver::E_ULID_TYPE_POI_AGENT:
                        {
                            switch (iagnt::InstagentScriptBase::get_script_version())
                            {
                            case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
                            {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
                                m_pAgent->updateEvaluatorSpace(keys.key_fbb_blon, (double)(entityposinfo.PARAM_longitude) / LON_LAT_ACCURACY);
                                m_pAgent->updateEvaluatorSpace(keys.key_fbb_blat, (double)(entityposinfo.PARAM_latitude) / LON_LAT_ACCURACY);
                                m_pAgent->updateEvaluatorSpace(keys.key_fbb_bhgt, (double)(entityposinfo.PARAM_amsl) / 1000.0f);
                                m_pAgent->updateEvaluatorSpace(keys.key_fbb_bref, QString::number(entityposinfo.PARAM_ref));
                                m_pAgent->updateEvaluatorSpace(keys.key_fbb_bsimtime, (double)(entityposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY);
                                m_pAgent->updateEvaluatorSpace(keys.key_fbb_poi_key, getPoiKey(eventItem.m_event_sensor_id));
                                m_pAgent->updateEvaluatorSpace(keys.key_fbb_bid, QString::number(eventItem.m_entity_instagent_id));


                                m_pAgent->updateEvaluatorSpace(keys.key_fbb_a_sensingid, QString::number(eventItem.m_sensingmediaid));


                                m_pAgent->updateEvaluatorSpace(keys.key_fbb_a_iffcode, eventItem.m_sensor_iffcode);
                                m_pAgent->updateEvaluatorSpace(keys.key_fbb_b_iffcode, eventItem.m_entity_iffcode);
                                m_pAgent->updateEvaluatorSpace(keys.key_fbb_self_id, getIdStr());
                                m_pAgent->updateEvaluatorSpace(keys.key_fbb_self_iffcode, iffcode());
                                m_pAgent->updateEvaluatorSpace(keys.key_fbb_sensorulidType, eventItem.m_sensorulidType);
                                m_pAgent->updateEvaluatorSpace(keys.key_fbb_entityulidType, eventItem.m_entityulidType);
#endif
                            }
                            break;
                            case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
                            {
                                m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_blon( (double)(entityposinfo.PARAM_longitude) / LON_LAT_ACCURACY);
                                m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_blat((double)(entityposinfo.PARAM_latitude) / LON_LAT_ACCURACY);
                                m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_bhgt((double)(entityposinfo.PARAM_amsl) / 1000.0f);
                                m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_bref(entityposinfo.PARAM_ref);
                                m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_bsimtime((double)(entityposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY);
                                m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_poi_key(getPoiKey(eventItem.m_event_sensor_id).toStdString());
                                m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_bid(eventItem.m_entity_instagent_id);
                                m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_a_sensingid(eventItem.m_sensingmediaid);
                                m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_a_iffcode(eventItem.m_sensor_iffcode);
                                m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_b_iffcode(eventItem.m_entity_iffcode);
                                m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_self_id(id());
                                m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_self_iffcode( iffcode().toStdString());
                                m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_sensorulidType( eventItem.m_sensorulidType);
                                m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_entityulidType(eventItem.m_entityulidType);
                            }
                            break;
                            default:
                                break;
                            };

                        }break;
                        default:
                        break;
                        }

                        switch (iagnt::InstagentScriptBase::get_script_version())
                        {
                        case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
                        {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_event_type, (double)eventItem.m_eventType);

                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_alon, (double)(sensorposinfo.PARAM_longitude) / LON_LAT_ACCURACY);
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_alat, (double)(sensorposinfo.PARAM_latitude) / LON_LAT_ACCURACY);
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_ahgt, (double)(sensorposinfo.PARAM_amsl) / 1000.0f);
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_aref, QString::number(sensorposinfo.PARAM_ref));
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_asimtime, (double)(sensorposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY);

                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_aid, QString::number(eventItem.m_sensor_instagent_id));
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_abdist, dis);
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_usage, QString::number(sensordata.PARAM_wave_usage));
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_modsig, QString::number(sensordata.PARAM_wave_modsig_id));
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_field, QString::number(sensordata.PARAM_wave_field_media_id));
#endif
                        }
                        break;
                        case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
                        {
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_event_type(eventItem.m_eventType);

                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_alon((double)(sensorposinfo.PARAM_longitude) / LON_LAT_ACCURACY);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_alat((double)(sensorposinfo.PARAM_latitude) / LON_LAT_ACCURACY);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_ahgt((double)(sensorposinfo.PARAM_amsl) / 1000.0f);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_aref(sensorposinfo.PARAM_ref);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_asimtime((double)(sensorposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_aid(eventItem.m_sensor_instagent_id);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_abdist(dis);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_usage(sensordata.PARAM_wave_usage);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_modsig(sensordata.PARAM_wave_modsig_id);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_field(sensordata.PARAM_wave_field_media_id);
                        }
                        break;
                        default:
                            break;
                        };
#if 0
                        agent->feedback_APaB_for_spaceoverlap_only((double)(sensorposinfo.PARAM_longitude)/LON_LAT_ACCURACY,\
                                                                                                                                   (double)(sensorposinfo.PARAM_latitude)/LON_LAT_ACCURACY,\
                                                                                                                                                          (double)(sensorposinfo.PARAM_amsl)/1000.0f,
                                                                   sensorposinfo.PARAM_ref,
                                                                   getPoiKey(eventItem.m_event_sensor_id),
                                                                   id(),
                                                                   (double)(entityposinfo.PARAM_longitude)/LON_LAT_ACCURACY,
                                                                   (double)(entityposinfo.PARAM_latitude)/LON_LAT_ACCURACY,
                                                                   (double)(entityposinfo.PARAM_amsl)/1000.0f,
                                                                   entityposinfo.PARAM_ref,
                                                                   eventItem.m_counterpart_instagent_id,
                                                                   dis,
                                                                   sensordata,
                                                                   eventItem.m_eventType);
#endif

                        run_ooda_reevaluate_for_event(QStringLiteral("space_sensor"));

                        ////////////////////////////////////////////////////////////////////////////////////////////////////////
                        collect_debug_ooda_info(m_pAgent);
                        ////////////////////////////////////////////////////////////////////////////////////////////////////////

                        switch (eventItem.m_eventType)
                        {
                        case E_EVENT_MODE_ADD:
                        case E_EVENT_MODE_UPDATE:
                        case E_EVENT_MODE_REMOVE:
                        {
                            switch (iagnt::InstagentScriptBase::get_script_version())
                            {
                            case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
                            {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
                                iagnt::EvaluatorKeys keys;
                                m_pAgent->updateEvaluatorSpace(keys.key_fbb_event_type, 0.0);
#endif
                            }
                            break;
                            case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
                            {
                                iagnt::EvaluatorKeys keys;
                                m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_event_type(0);
                            }
                            break;
                            default:
                                break;
                            }
                        }break;
                        default:
                            break;
                        }
                    }
                    trigger_smd_update_by_ooda(eventItem.m_sensor_instagent_id, eventItem.m_entity_instagent_id, eventItem);
                }
            }
            break;
            case BaseDataDriver::E_EVENT_DEAL_OBJECT_TYPE_ENTITY:
            {
                deal_update_A_alpha_B_to_sensorcluster_input();
                {
                    QWriteLocker agent_ooda_locker(m_pAgent->get_oodas_mutex());
                    switch (iagnt::InstagentScriptBase::get_script_version())
                    {
                    case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
                    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK

                        iagnt::EvaluatorKeys keys;
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_a_iffcode, eventItem.m_sensor_iffcode);
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_b_iffcode, eventItem.m_entity_iffcode);

                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_self_id, getIdStr());
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_self_iffcode, iffcode());
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_sensorulidType, eventItem.m_sensorulidType);
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_entityulidType, eventItem.m_entityulidType);


                        //发现者信息
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_alon, (double)(sensorposinfo.PARAM_longitude) / LON_LAT_ACCURACY);
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_alat, (double)(sensorposinfo.PARAM_latitude) / LON_LAT_ACCURACY);
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_ahgt, (double)(sensorposinfo.PARAM_amsl) / 1000.0f);
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_aref, QString::number(sensorposinfo.PARAM_ref));
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_asimtime, (double)(sensorposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY);
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_aid, QString::number(eventItem.m_sensor_instagent_id));

                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_a_sensingid, QString::number(eventItem.m_sensingmediaid));



                        //被发现者信息
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_blon, (double)(entityposinfo.PARAM_longitude) / LON_LAT_ACCURACY);
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_blat, (double)(entityposinfo.PARAM_latitude) / LON_LAT_ACCURACY);
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_bhgt, (double)(entityposinfo.PARAM_amsl) / 1000.0f);
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_bref, QString::number(entityposinfo.PARAM_ref));
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_bsimtime, (double)(entityposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY);
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_bid, QString::number(eventItem.m_entity_instagent_id));

                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_abdist, dis);
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_event_type, (double)eventItem.m_eventType);
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_event_timestamp, _starttimestampdiff);

                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_usage, QString::number(sensordata.PARAM_wave_usage));
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_modsig, QString::number(sensordata.PARAM_wave_modsig_id));
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_field, QString::number(sensordata.PARAM_wave_field_media_id));

#endif
                    }
                    break;
                    case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
                    {
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_a_iffcode(eventItem.m_sensor_iffcode);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_b_iffcode(eventItem.m_entity_iffcode);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_self_id(id());
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_self_iffcode(iffcode().toStdString());
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_sensorulidType(eventItem.m_sensorulidType);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_entityulidType(eventItem.m_entityulidType);

                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_alon((double)(sensorposinfo.PARAM_longitude) / LON_LAT_ACCURACY);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_alat((double)(sensorposinfo.PARAM_latitude) / LON_LAT_ACCURACY);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_ahgt((double)(sensorposinfo.PARAM_amsl) / 1000.0f);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_aref(sensorposinfo.PARAM_ref);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_asimtime((double)(sensorposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_aid(eventItem.m_sensor_instagent_id);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_a_sensingid(eventItem.m_sensingmediaid);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_blon((double)(entityposinfo.PARAM_longitude) / LON_LAT_ACCURACY);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_blat((double)(entityposinfo.PARAM_latitude) / LON_LAT_ACCURACY);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_bhgt((double)(entityposinfo.PARAM_amsl) / 1000.0f);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_bref(entityposinfo.PARAM_ref);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_bsimtime((double)(entityposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_bid(eventItem.m_entity_instagent_id);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_abdist(dis);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_event_type((double)eventItem.m_eventType);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_event_timestamp(_starttimestampdiff);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_usage(sensordata.PARAM_wave_usage);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_modsig(sensordata.PARAM_wave_modsig_id);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_field(sensordata.PARAM_wave_field_media_id);
                    }
                    break;
                    default:
                        break;
                    }
                    run_ooda_reevaluate_for_event(QStringLiteral("space_entity"));


                    ////////////////////////////////////////////////////////////////////////////////////////////////////////
                    collect_debug_ooda_info(m_pAgent);
                    ////////////////////////////////////////////////////////////////////////////////////////////////////////
                    switch (eventItem.m_eventType)
                    {
                    case E_EVENT_MODE_ADD:
                    case E_EVENT_MODE_UPDATE:
                    case E_EVENT_MODE_REMOVE:
                    {
                        switch (iagnt::InstagentScriptBase::get_script_version())
                        {
                        case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
                        {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
                            iagnt::EvaluatorKeys keys;
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_event_type, 0.0);
#endif
                        }
                        break;
                        case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
                        {
                            iagnt::EvaluatorKeys keys;
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_event_type(0);
                        }
                        break;
                        default:
                            break;
                        }
                    }break;
                    default:
                        break;
                    }
                }
                trigger_smd_update_by_ooda(eventItem.m_sensor_instagent_id, eventItem.m_entity_instagent_id,eventItem);
            }
            break;
            default:break;
            }
        }
        break;
        default:
        {
            switch (eventItem.m_eDealType) {
            case BaseDataDriver::E_EVENT_DEAL_OBJECT_TYPE_SENSOR:
            {
#if 1
                const bool is_detection_target =
                    usage_type == ifldmd::WAVE_PTY_USAGE_DETECTION;
                const bool is_suppressor_agent_target =
                    usage_type == ifldmd::WAVE_PTY_USAGE_SUPRESSOR &&
                    eventItem.m_entityulidType == BaseDataDriver::E_ULID_TYPE_AGENT;
                if(is_detection_target ||
                    is_suppressor_agent_target ||
                    (eventItem.m_entityulidType == BaseDataDriver::E_ULID_TYPE_SENSINGMEDIA) ||
                    (eventItem.m_entityulidType == BaseDataDriver::E_ULID_TYPE_POI_SCENE_RES)||
                    (eventItem.m_entityulidType == BaseDataDriver::E_ULID_TYPE_POI_AGENT_RES))
                {
                    {
                        QWriteLocker agent_ooda_locker(m_pAgent->get_oodas_mutex());
                        switch (iagnt::InstagentScriptBase::get_script_version())
                        {
                        case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
                        {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK

                            iagnt::EvaluatorKeys keys;
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_a_iffcode, eventItem.m_sensor_iffcode);
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_b_iffcode, eventItem.m_entity_iffcode);

                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_self_id, getIdStr());
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_self_iffcode, iffcode());
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_sensorulidType, eventItem.m_sensorulidType);
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_entityulidType, eventItem.m_entityulidType);


                            //发现者信息
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_alon, (double)(sensorposinfo.PARAM_longitude) / LON_LAT_ACCURACY);
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_alat, (double)(sensorposinfo.PARAM_latitude) / LON_LAT_ACCURACY);
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_ahgt, (double)(sensorposinfo.PARAM_amsl) / 1000.0f);
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_aref, QString::number(sensorposinfo.PARAM_ref));
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_asimtime, (double)(sensorposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY);
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_aid, QString::number(eventItem.m_sensor_instagent_id));

                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_a_sensingid, QString::number(eventItem.m_sensingmediaid));
                            //被发现者信息
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_blon, (double)(entityposinfo.PARAM_longitude) / LON_LAT_ACCURACY);
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_blat, (double)(entityposinfo.PARAM_latitude) / LON_LAT_ACCURACY);
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_bhgt, (double)(entityposinfo.PARAM_amsl) / 1000.0f);
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_bref, QString::number(entityposinfo.PARAM_ref));
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_bsimtime, (double)(entityposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY);
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_bid, QString::number(eventItem.m_entity_instagent_id));

                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_abdist, dis);

                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_event_type, (double)eventItem.m_eventType);
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_event_timestamp, _starttimestampdiff);

                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_usage, QString::number(sensordata.PARAM_wave_usage));
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_modsig, QString::number(sensordata.PARAM_wave_modsig_id));
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_field, QString::number(sensordata.PARAM_wave_field_media_id));

#endif
                        }
                        break;
                        case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
                        {
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_a_iffcode(eventItem.m_sensor_iffcode);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_b_iffcode(eventItem.m_entity_iffcode);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_self_id(id());
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_self_iffcode(iffcode().toStdString());
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_sensorulidType(eventItem.m_sensorulidType);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_entityulidType(eventItem.m_entityulidType);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_alon((double)(sensorposinfo.PARAM_longitude) / LON_LAT_ACCURACY);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_alat((double)(sensorposinfo.PARAM_latitude) / LON_LAT_ACCURACY);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_ahgt((double)(sensorposinfo.PARAM_amsl) / 1000.0f);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_aref(sensorposinfo.PARAM_ref);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_asimtime((double)(sensorposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_aid(eventItem.m_sensor_instagent_id);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_a_sensingid(eventItem.m_sensingmediaid);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_blon((double)(entityposinfo.PARAM_longitude) / LON_LAT_ACCURACY);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_blat((double)(entityposinfo.PARAM_latitude) / LON_LAT_ACCURACY);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_bhgt((double)(entityposinfo.PARAM_amsl) / 1000.0f);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_bref(entityposinfo.PARAM_ref);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_bsimtime((double)(entityposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_bid(eventItem.m_entity_instagent_id);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_abdist(dis);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_event_type((double)eventItem.m_eventType);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_event_timestamp(_starttimestampdiff);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_usage(sensordata.PARAM_wave_usage);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_modsig(sensordata.PARAM_wave_modsig_id);
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_field(sensordata.PARAM_wave_field_media_id);
                        }
                        break;
                        default:
                            break;
                        }
                        run_ooda_reevaluate_for_event(QStringLiteral("default_sensor"));

                        ////////////////////////////////////////////////////////////////////////////////////////////////////////
                        collect_debug_ooda_info(m_pAgent);
                        ////////////////////////////////////////////////////////////////////////////////////////////////////////

                        switch (eventItem.m_eventType)
                        {
                        case E_EVENT_MODE_ADD:
                        case E_EVENT_MODE_REMOVE:
                        case E_EVENT_MODE_UPDATE:
                        {
                            switch (iagnt::InstagentScriptBase::get_script_version())
                            {
                            case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
                            {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
                                iagnt::EvaluatorKeys keys;
                                m_pAgent->updateEvaluatorSpace(keys.key_fbb_event_type, 0.0);
#endif
                            }
                            break;
                            case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
                            {
                                iagnt::EvaluatorKeys keys;
                                m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_event_type(0);
                            }
                            break;
                            default:
                                break;
                            }
                        }break;
                        default:
                            break;
                        }
                    }
                    trigger_smd_update_by_ooda(eventItem.m_sensor_instagent_id, eventItem.m_entity_instagent_id,eventItem);
                }
#endif
            }
            break;
            case BaseDataDriver::E_EVENT_DEAL_OBJECT_TYPE_ENTITY:
            {
                deal_update_A_alpha_B_to_sensorcluster_input();
#if 1
                {
                    QWriteLocker agent_ooda_locker(m_pAgent->get_oodas_mutex());
                    switch (iagnt::InstagentScriptBase::get_script_version())
                    {
                    case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
                    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK

                        iagnt::EvaluatorKeys keys;
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_a_iffcode, eventItem.m_sensor_iffcode);
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_b_iffcode, eventItem.m_entity_iffcode);

                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_self_id, getIdStr());
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_self_iffcode, iffcode());
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_sensorulidType, eventItem.m_sensorulidType);
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_entityulidType, eventItem.m_entityulidType);

                        //发现者信息
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_alon, (double)(sensorposinfo.PARAM_longitude) / LON_LAT_ACCURACY);
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_alat, (double)(sensorposinfo.PARAM_latitude) / LON_LAT_ACCURACY);
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_ahgt, (double)(sensorposinfo.PARAM_amsl) / 1000.0f);
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_aref, QString::number(sensorposinfo.PARAM_ref));
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_asimtime, (double)(sensorposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY);
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_aid, QString::number(eventItem.m_sensor_instagent_id));

                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_a_sensingid, QString::number(eventItem.m_sensingmediaid));
                        //被发现者信息
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_blon, (double)(entityposinfo.PARAM_longitude) / LON_LAT_ACCURACY);
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_blat, (double)(entityposinfo.PARAM_latitude) / LON_LAT_ACCURACY);
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_bhgt, (double)(entityposinfo.PARAM_amsl) / 1000.0f);
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_bref, QString::number(entityposinfo.PARAM_ref));
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_bsimtime, (double)(entityposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY);
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_bid, QString::number(eventItem.m_entity_instagent_id));

                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_abdist, dis);
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_event_type, (double)eventItem.m_eventType);
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_event_timestamp, _starttimestampdiff);

                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_usage, QString::number(sensordata.PARAM_wave_usage));
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_modsig, QString::number(sensordata.PARAM_wave_modsig_id));
                        m_pAgent->updateEvaluatorSpace(keys.key_fbb_field, QString::number(sensordata.PARAM_wave_field_media_id));
#endif
                    }
                    break;
                    case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
                    {
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_a_iffcode(eventItem.m_sensor_iffcode);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_b_iffcode(eventItem.m_entity_iffcode);

                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_self_id(id());
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_self_iffcode(iffcode().toStdString());
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_sensorulidType(eventItem.m_sensorulidType);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_entityulidType(eventItem.m_entityulidType);

                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_alon((double)(sensorposinfo.PARAM_longitude) / LON_LAT_ACCURACY);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_alat((double)(sensorposinfo.PARAM_latitude) / LON_LAT_ACCURACY);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_ahgt((double)(sensorposinfo.PARAM_amsl) / 1000.0f);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_aref(sensorposinfo.PARAM_ref);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_asimtime((double)(sensorposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_aid(eventItem.m_sensor_instagent_id);

                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_a_sensingid(eventItem.m_sensingmediaid);

                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_blon((double)(entityposinfo.PARAM_longitude) / LON_LAT_ACCURACY);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_blat((double)(entityposinfo.PARAM_latitude) / LON_LAT_ACCURACY);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_bhgt((double)(entityposinfo.PARAM_amsl) / 1000.0f);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_bref(entityposinfo.PARAM_ref);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_bsimtime((double)(entityposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_bid(eventItem.m_entity_instagent_id);

                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_abdist(dis);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_event_type((double)eventItem.m_eventType);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_event_timestamp(_starttimestampdiff);

                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_usage(sensordata.PARAM_wave_usage);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_modsig(sensordata.PARAM_wave_modsig_id);
                        m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_field(sensordata.PARAM_wave_field_media_id);
                    }
                    break;
                    default:
                        break;
                    }

                    run_ooda_reevaluate_for_event(QStringLiteral("default_entity"));

                    ////////////////////////////////////////////////////////////////////////////////////////////////////////
                    collect_debug_ooda_info(m_pAgent);
                    ////////////////////////////////////////////////////////////////////////////////////////////////////////
                    switch (eventItem.m_eventType)
                    {
                    case E_EVENT_MODE_ADD:
                    case E_EVENT_MODE_REMOVE:
                    case E_EVENT_MODE_UPDATE:
                    {
                        switch (iagnt::InstagentScriptBase::get_script_version())
                        {
                        case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
                        {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
                            iagnt::EvaluatorKeys keys;
                            m_pAgent->updateEvaluatorSpace(keys.key_fbb_event_type, 0.0);
#endif
                        }
                        break;
                        case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
                        {
                            iagnt::EvaluatorKeys keys;
                            m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.set_event_type(0);
                        }
                        break;
                        default:
                            break;
                        }
                    }break;
                    default:
                        break;
                    }
                }
                trigger_smd_update_by_ooda(eventItem.m_sensor_instagent_id, eventItem.m_entity_instagent_id,eventItem);
#endif

            }break;
            default:break;
            }
        }
        break;
        }
    }
}

void AgentDataDriver::intagent_smds_modify_slot_call_by_instagent(iagnt::Instagent* agent)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    if (!agent)
    {
        return;
    }

    // 所有感知域的列表
    auto smdlist = agent->sensingmedia_indexes();
    int non_sleep_count = 0;
    int sleep_count = 0;
    int valid_count = 0;
    int echosense_count = 0;
    int valid_sleep_echosense_count = 0;
    auto smd_stats_itor = smdlist.begin();
    while(smd_stats_itor != smdlist.end())
    {
        const ifldmd::SensingMediaIdType& sensingmedia_modsig_id = smd_stats_itor->first;
        auto smd = agent->sensingmedia_or_null(sensingmedia_modsig_id);
        if(smd)
        {
            const bool is_sleep = smd->workingmode() == ifldmd::FMD_WKMD____SLEEP___;
            const bool is_valid = smd->is_valid();
            const bool is_echosense = ifldmd::WAVE_PTY_USAGE_ECHOSENSE == smd->usage_type();
            if(is_sleep)
            {
                sleep_count++;
            }
            else
            {
                non_sleep_count++;
            }
            if(is_valid)
            {
                valid_count++;
            }
            if(is_echosense)
            {
                echosense_count++;
            }
            if(is_sleep && is_valid && is_echosense)
            {
                valid_sleep_echosense_count++;
            }
        }
        smd_stats_itor++;
    }

    append_lavic_ooda_chain_log(QStringLiteral("smds_modify_callback"),
                                QStringLiteral("driver_id=%1 agent=%2 smds=%3 non_sleep=%4 sleep=%5 valid=%6 echosense=%7 valid_sleep_echosense=%8 direct_echo=%9")
                                    .arg(id())
                                    .arg(agent->instagent_id())
                                    .arg(static_cast<qulonglong>(smdlist.size()))
                                    .arg(non_sleep_count)
                                    .arg(sleep_count)
                                    .arg(valid_count)
                                    .arg(echosense_count)
                                    .arg(valid_sleep_echosense_count)
                                    .arg(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT() ? 1 : 0));

    if(!smdlist.empty())
    {
        /////////////////////////////////////////////////////////////////////////////////////////////
        auto sensingmedia_indexes_itor = smdlist.begin();

        while(sensingmedia_indexes_itor != smdlist.end())
        {
            const ifldmd::SensingMediaIdType& sensingmedia_modsig_id = sensingmedia_indexes_itor->first;
            auto smd = agent->sensingmedia_or_null(sensingmedia_modsig_id);
            if(smd && smd->workingmode() != ifldmd::FMD_WKMD____SLEEP___)
            {
                ifldmd::SensingMediaIdType sensingmedia_instagentid_map_ulid = smd->sensingmedia_ulid();

                if(m_append_runningiteminfo_func_callback)
                {
                    m_append_runningiteminfo_func_callback(id(),sensingmedia_instagentid_map_ulid,sensingmedia_modsig_id,BaseDataDriver::E_ULID_TYPE_SENSINGMEDIA, this,true);
                }
                if(m_update_sensingmedia_func_callback)
                {
                    m_update_sensingmedia_func_callback(id(),sensingmedia_instagentid_map_ulid, smd, this->iffcode(), this->clusterCodesjsa(),true);
                }

                smd->set_valid(true);
            }
            sensingmedia_indexes_itor++;
        }
        /////////////////////////////////////////////////////////////////////////////////////////////
    }

//    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT())
//    {
//        //清理已经无效的感知域
//        m_bTrigger_intagent_smds_modify.store(true);
//    }
//    else
//    {
        //清理已经无效的感知域
        clearInvalidSensingMedia();
//    }
}

void AgentDataDriver::deal_sense_update_immediately_func_callback(iagnt::Instagent *agent, const ifldmd::SensingMediaIdType &sensingmedia_modsig_id)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    append_lavic_ooda_chain_log(QStringLiteral("immediate_mark"),
                                QStringLiteral("driver_id=%1 callback_agent=%2 modsig=%3 direct_echo=%4")
                                    .arg(id())
                                    .arg(agent ? agent->instagent_id() : 0)
                                    .arg(sensingmedia_modsig_id)
                                    .arg(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT() ? 1 : 0));
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT())
    {
        m_bdeal_sense_update_immediately.store(true);
        {

            tbb::concurrent_hash_map<ifldmd::SensingMediaIdType, bool> *m_bdeal_sense_update_immediately_sensingmedia_ids = reinterpret_cast<tbb::concurrent_hash_map<ifldmd::SensingMediaIdType, bool>*>(m_bdeal_sense_update_immediately_sensingmedia_ids_ptr);

            if(m_bdeal_sense_update_immediately_sensingmedia_ids)
            {
                tbb::concurrent_hash_map<ifldmd::SensingMediaIdType, bool>::accessor _bdeal_sense_update_immediately_sensingmedia_ids_accessor;
                m_bdeal_sense_update_immediately_sensingmedia_ids->insert(_bdeal_sense_update_immediately_sensingmedia_ids_accessor, sensingmedia_modsig_id);
                _bdeal_sense_update_immediately_sensingmedia_ids_accessor->second = true;
            }
        }
    }
    else
    {
        BaseDataDriver::tagEventItem _cur_eventItem;
        deal_sense_update_immediately(_cur_eventItem, sensingmedia_modsig_id);
    }
}

bool AgentDataDriver::is_echosense_smd_removed(const TYPE_ULID &sensingmedia_ulid,
                                               const TYPE_ULID &target_entity_id)
{
    QReadLocker locker(&m_echosenseevent_mutex);
    if(m_removed_echosense_smds.find(sensingmedia_ulid) != m_removed_echosense_smds.end())
    {
        return true;
    }

    if(target_entity_id == 0)
    {
        return false;
    }

    auto removed_targets_itor = m_removed_echosense_targets.find(sensingmedia_ulid);
    return removed_targets_itor != m_removed_echosense_targets.end()
        && removed_targets_itor->second.find(target_entity_id) != removed_targets_itor->second.end();
}

int AgentDataDriver::clear_associated_echo_generated_sensingmedia(const BaseDataDriver::tagEventItem &eventItem,
                                                                  const ifldmd::SensingMediaIdType &source_smd_ulid,
                                                                  const ifldmd::SensingMediaIdType &source_modsig_id,
                                                                  const QString &remove_path)
{
    if(!m_pAgent || !m_pTransTool)
    {
        append_lavic_ooda_chain_log(QStringLiteral("echo_generated_field_clear_skip"),
                                    QStringLiteral("path=%1 reason=missing_agent_or_trans driver_id=%2 source_smd=%3 modsig=%4 has_agent=%5 has_trans=%6 event=[%7]")
                                        .arg(remove_path)
                                        .arg(id())
                                        .arg(source_smd_ulid)
                                        .arg(source_modsig_id)
                                        .arg(m_pAgent ? 1 : 0)
                                        .arg(m_pTransTool ? 1 : 0)
                                        .arg(describe_event_item(eventItem)));
        return 0;
    }

    std::vector<QPair<TYPE_ULID, ifldmd::SensingMediaIdType>> association_keys;
    auto append_association_key = [&](const TYPE_ULID &agent_id,
                                      const ifldmd::SensingMediaIdType &association_modsig)
    {
        if(association_modsig == 0)
        {
            return;
        }
        const auto key = qMakePair(agent_id, association_modsig);
        for(const auto &existing_key : association_keys)
        {
            if(existing_key == key)
            {
                return;
            }
        }
        association_keys.push_back(key);
    };

    auto append_key_variants_for_agent = [&](const TYPE_ULID &agent_id)
    {
        append_association_key(agent_id, eventItem.m_eventinfo.m_sensingmediaid);
        append_association_key(agent_id, eventItem.m_eventinfo.m_sensorproprety.PARAM_source_sensingmediaid);
        append_association_key(agent_id, eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_modsig_id);
        append_association_key(agent_id, source_smd_ulid);
        append_association_key(agent_id, source_modsig_id);
    };

    append_key_variants_for_agent(eventItem.m_eventinfo.m_sensorid);
    append_key_variants_for_agent(eventItem.m_eventinfo.m_entityid);
    append_key_variants_for_agent(eventItem.m_sensor_instagent_id);
    append_key_variants_for_agent(eventItem.m_entity_instagent_id);
    append_key_variants_for_agent(static_cast<TYPE_ULID>(0));

    if(association_keys.empty())
    {
        append_lavic_ooda_chain_log(QStringLiteral("echo_generated_field_clear_skip"),
                                    QStringLiteral("path=%1 reason=no_association_keys driver_id=%2 source_smd=%3 modsig=%4 event=[%5]")
                                        .arg(remove_path)
                                        .arg(id())
                                        .arg(source_smd_ulid)
                                        .arg(source_modsig_id)
                                        .arg(describe_event_item(eventItem)));
        return 0;
    }

    auto publish_clear_for_generated_smd = [&](ifldmd::InstSensingMedia *smd,
                                               const QPair<TYPE_ULID, ifldmd::SensingMediaIdType> &matched_key,
                                               const QString &match_mode) -> bool
    {
        if(!smd)
        {
            return false;
        }

        const auto usage_type = smd->usage_type();
        const auto generated_smd_ulid = smd->sensingmedia_ulid();
        const auto generated_modsig_id = smd->modulation_sig();
        const auto generated_field_id = smd->get_field_media_id();
        HEXIDX_ARRAY empty_hex;
        std::vector<transdata_param_seq_polygon> empty_polygon;
        double empty_pitch = 0.0;
        double empty_azimuth = 0.0;
        m_pTransTool->transmitSensorData(id(),
                                         generated_smd_ulid,
                                         generated_field_id,
                                         generated_modsig_id,
                                         0,
                                         0,
                                         empty_hex,
                                         empty_polygon,
                                         empty_pitch,
                                         empty_azimuth,
                                         smd->settings(),
                                         static_cast<uint8_t>(usage_type),
                                         1,
                                         smd);

        double old_pitch = 0.0;
        double old_azimuth = 0.0;
        smd->set_old_sensingmedia_data(HEXIDX_ARRAY(),
                                       std::vector<transdata_param_seq_polygon>(),
                                       std::move(old_pitch),
                                       std::move(old_azimuth));
        smd->set_last_speed(0.0);
        smd->set_update_timestamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
        smd->set_workingmode(ifldmd::FMD_WKMD____SLEEP___);
        smd->set_valid(false);

        append_lavic_ooda_chain_log(QStringLiteral("echo_generated_field_clear_publish"),
                                    QStringLiteral("path=%1 driver_id=%2 agent=%3 source_smd=%4 source_modsig=%5 generated_smd=%6 generated_modsig=%7 generated_field=%8 usage=%9 match_agent=%10 match_assoc=%11 match_mode=%12 workingmode=%13 valid=%14 event=[%15]")
                                        .arg(remove_path)
                                        .arg(id())
                                        .arg(m_pAgent->instagent_id())
                                        .arg(source_smd_ulid)
                                        .arg(source_modsig_id)
                                        .arg(generated_smd_ulid)
                                        .arg(generated_modsig_id)
                                        .arg(generated_field_id)
                                        .arg(static_cast<int>(usage_type))
                                        .arg(matched_key.first)
                                        .arg(matched_key.second)
                                        .arg(match_mode)
                                        .arg(static_cast<int>(smd->workingmode()))
                                        .arg(smd->is_valid() ? 1 : 0)
                                        .arg(describe_event_item(eventItem)));
        return true;
    };

    int cleared_count = 0;
    int candidate_count = 0;
    const auto smdlist = m_pAgent->sensingmedia_indexes();
    auto sensingmedia_indexes_itor = smdlist.begin();
    while(sensingmedia_indexes_itor != smdlist.end())
    {
        const ifldmd::SensingMediaIdType &sensingmedia_modsig_id = sensingmedia_indexes_itor->first;
        ifldmd::InstSensingMedia *smd = m_pAgent->sensingmedia_or_null(sensingmedia_modsig_id);
        sensingmedia_indexes_itor++;

        if(!smd)
        {
            continue;
        }

        const auto usage_type = smd->usage_type();
        if(usage_type != ifldmd::WAVE_PTY_USAGE_DETECTION)
        {
            continue;
        }
        candidate_count++;

        QPair<TYPE_ULID, ifldmd::SensingMediaIdType> matched_key = qMakePair(static_cast<TYPE_ULID>(0),
                                                                             static_cast<ifldmd::SensingMediaIdType>(0));
        bool matched = false;
        for(const auto &association_key : association_keys)
        {
            if(smd->is_modsig_association(association_key.first, association_key.second))
            {
                matched_key = association_key;
                matched = true;
                break;
            }
        }

        if(!matched)
        {
            continue;
        }

        if(publish_clear_for_generated_smd(smd, matched_key, QStringLiteral("association")))
        {
            cleared_count++;
        }
    }

    if(cleared_count == 0)
    {
        append_lavic_ooda_chain_log(QStringLiteral("echo_generated_field_clear_miss"),
                                    QStringLiteral("path=%1 driver_id=%2 agent=%3 source_smd=%4 source_modsig=%5 candidate_count=%6 association_key_count=%7 event=[%8]")
                                        .arg(remove_path)
                                        .arg(id())
                                        .arg(m_pAgent->instagent_id())
                                        .arg(source_smd_ulid)
                                        .arg(source_modsig_id)
                                        .arg(candidate_count)
                                        .arg(static_cast<qulonglong>(association_keys.size()))
                                        .arg(describe_event_item(eventItem)));
    }

    return cleared_count;
}

void AgentDataDriver::erase_pending_immediate_sensingmedia(const ifldmd::SensingMediaIdType &sensingmedia_modsig_id)
{
    tbb::concurrent_hash_map<ifldmd::SensingMediaIdType, bool> *pending_smds =
        reinterpret_cast<tbb::concurrent_hash_map<ifldmd::SensingMediaIdType, bool>*>(m_bdeal_sense_update_immediately_sensingmedia_ids_ptr);

    if(!pending_smds)
    {
        return;
    }

    tbb::concurrent_hash_map<ifldmd::SensingMediaIdType, bool>::accessor accessor;
    if(pending_smds->find(accessor, sensingmedia_modsig_id))
    {
        pending_smds->erase(accessor);
    }
}

void AgentDataDriver::deal_trigger_smd_update_by_ooda(const BaseDataDriver::tagEventItem &eventItem)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)

//    trigger_intagent_smds_modify_slot_call_by_instagent();
    if(eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_usage == ifldmd::WAVE_PTY_USAGE_ECHOSENSE)
    {
        append_lavic_ooda_chain_log(QStringLiteral("trigger_by_ooda"),
                                    QStringLiteral("driver_id=%1 pending=%2 %3")
                                        .arg(id())
                                        .arg(m_bdeal_sense_update_immediately.load() ? 1 : 0)
                                        .arg(describe_event_item(eventItem)));
    }
    if(should_trace_ooda_remove_smd_event(eventItem))
    {
        LAVIC_GAEA841_TRACE_STREAM << "[GAEA-841][ooda_remove] agent_ooda_trigger_smd_update"
                  << " agent=" << id()
                  << " event_type=" << eventItem.m_eventType
                  << " usage=" << static_cast<int>(eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_usage)
                  << " sensor=" << eventItem.m_eventinfo.m_sensorid
                  << " entity=" << eventItem.m_eventinfo.m_entityid
                  << std::endl;
    }
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT() &&
       is_direct_echo_remove_event(eventItem))
    {
        const ifldmd::SensingMediaIdType sensingmedia_modsig_id = eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_modsig_id;
        const bool has_agent = m_pAgent != nullptr;
        bool has_smd = false;
        bool usage_match = false;
        bool already_suppressed = false;
        bool cleared = false;
        bool cache_cleared = false;
        double latest_event_sim_timestamp = 0.0;
        size_t cached_event_count = 0;
        const double current_sim_timestamp = geactorhub::ConfigManager::getInstance().sim_timestamp();
        if(m_pAgent)
        {
            ifldmd::InstSensingMedia *smd = m_pAgent->sensingmedia_or_null(sensingmedia_modsig_id);
            has_smd = smd != nullptr;
            usage_match = smd && smd->usage_type() == ifldmd::WAVE_PTY_USAGE_ECHOSENSE;
            if(usage_match)
            {
                double lon = 0.0;
                double lat = 0.0;
                double hgt = 0.0;
                int ref = 0;
                m_pAgent->position(lon, lat, hgt, ref);
                is_echo_sensingmedia_output_stale(smd->sensingmedia_ulid(),
                                                  current_sim_timestamp,
                                                  false,
                                                  latest_event_sim_timestamp,
                                                  cached_event_count,
                                                  already_suppressed);
                if(!already_suppressed)
                {
                    cleared = clear_echo_sensingmedia_output(sensingmedia_modsig_id,
                                                             smd,
                                                             lat,
                                                             lon,
                                                             "ooda_remove_echo_direct",
                                                             current_sim_timestamp,
                                                             latest_event_sim_timestamp,
                                                             cached_event_count);
                }
            }
            if(!cleared && !already_suppressed)
            {
                cache_cleared = clear_echo_sensingmedia_output_by_source_sensor(eventItem.m_eventinfo.m_sensorid,
                                                                                 "ooda_remove_echo_direct_cache",
                                                                                 current_sim_timestamp);
            }
        }
        LAVIC_GAEA841_TRACE_STREAM << "[GAEA-841][ooda_remove] agent_ooda_trigger_echo_direct_remove"
                  << " agent=" << id()
                  << " event_type=" << eventItem.m_eventType
                  << " usage=" << static_cast<int>(eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_usage)
                  << " sensor=" << eventItem.m_eventinfo.m_sensorid
                  << " entity=" << eventItem.m_eventinfo.m_entityid
                  << " modsig=" << sensingmedia_modsig_id
                  << " has_agent=" << (has_agent ? 1 : 0)
                  << " has_smd=" << (has_smd ? 1 : 0)
                  << " usage_match=" << (usage_match ? 1 : 0)
                  << " already_suppressed=" << (already_suppressed ? 1 : 0)
                  << " cleared=" << (cleared ? 1 : 0)
                  << " cache_cleared=" << (cache_cleared ? 1 : 0)
                  << " cached_events=" << cached_event_count
                  << " latest_event_sim=" << latest_event_sim_timestamp
                  << " cur_sim=" << current_sim_timestamp
                  << std::endl;
        if(cleared || cache_cleared || already_suppressed)
        {
            return;
        }
    }
    trigger_deal_sense_update_immediately_func_callback(eventItem);
}

void AgentDataDriver::trigger_intagent_smds_modify_slot_call_by_instagent()
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    auto deal_intagent_smds_modify_slot_call_by_instagent=[&](){
        EASY_FUNCTION(profiler::colors::BlueGrey)
        if (!m_pAgent)
        {
            return;
        }
        //清理已经无效的感知域
        clearInvalidSensingMedia();
    };
    if(m_bTrigger_intagent_smds_modify.load())
    {
        m_bTrigger_intagent_smds_modify.store(false);

        if (m_pAgent)
        {
            deal_intagent_smds_modify_slot_call_by_instagent();
        }
    }
}


void AgentDataDriver::deal_sense_update_immediately(const BaseDataDriver::tagEventItem &eventItem, const ifldmd::SensingMediaIdType &sensingmedia_modsig_id)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    if(!m_bAgentValid.load() || !m_pAgent)
    {
        append_lavic_ooda_chain_log(QStringLiteral("immediate_skip_invalid_agent"),
                                    QStringLiteral("driver_id=%1 modsig=%2 valid=%3 has_agent=%4")
                                        .arg(id())
                                        .arg(sensingmedia_modsig_id)
                                        .arg(m_bAgentValid.load() ? 1 : 0)
                                        .arg(m_pAgent ? 1 : 0));
        return;
    }
    iagnt::AgentLifeSpan  AgentLifeSpanstatus = m_pAgent->lifespan_status();
    if(m_pTransTool && m_pAgent->runtime_t() < m_entityRuntime && AgentLifeSpanstatus != iagnt::AgentLifeSpanInValid)
    {
        double lon = 0.0;
        double lat = 0.0;
        double hgt = 0.0;
        int ref = 0;

        double roll = 0.0;
        double pitch = 0.0;
        double azimuth = 0.0;

        m_pAgent->position(lon, lat, hgt, ref);
        m_pAgent->attitude(roll, pitch, azimuth);

        if(AgentLifeSpanstatus == iagnt::AgentLifeSpanWorking)
        {
            ifldmd::InstSensingMedia * smd = m_pAgent->sensingmedia_or_null(sensingmedia_modsig_id);
            if(!smd)
            {
                append_lavic_ooda_chain_log(QStringLiteral("immediate_skip_no_smd"),
                                            QStringLiteral("driver_id=%1 agent=%2 modsig=%3 runtime=%4 entity_runtime=%5")
                                                .arg(id())
                                                .arg(m_pAgent->instagent_id())
                                                .arg(sensingmedia_modsig_id)
                                                .arg(m_pAgent->runtime_t())
                                                .arg(m_entityRuntime));
                return;
            }
            if(smd /*&& smd->workingmode() != ifldmd::FMD_WKMD____SLEEP___*/)
            {
                double sensor_direction_pitch = smd->get_sensor_direction_pitch();
                double sensor_direction_azimuth = smd->get_sensor_direction_azimuth();
                ifldmd::SensingMediaIdType sensingmedia_instagentid_map_ulid = smd->sensingmedia_ulid();
                if(smd->is_valid())
                {
                    ifldmd::WAVE_PTY_USAGE_TYPE sensingmedia_usage_type = smd->usage_type();
                    const bool bDirectEchoGenerate = runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT()
                                                     && ifldmd::WAVE_PTY_USAGE_ECHOSENSE == sensingmedia_usage_type;
                    if(bDirectEchoGenerate && is_same_iff_event(eventItem))
                    {
                        append_lavic_ooda_chain_log(QStringLiteral("immediate_skip_friendly_echo"),
                                                    QStringLiteral("driver_id=%1 agent=%2 modsig=%3 event=[%4]")
                                                        .arg(id())
                                                        .arg(m_pAgent->instagent_id())
                                                        .arg(sensingmedia_modsig_id)
                                                        .arg(describe_event_item(eventItem)));
                        return;
                    }
                    append_lavic_ooda_chain_log(QStringLiteral("immediate_smd"),
                                                QStringLiteral("driver_id=%1 agent=%2 modsig=%3 smd_ulid=%4 usage=%5 valid=%6 direct_echo=%7 agent_type=%8 runtime=%9 event=[%10]")
                                                    .arg(id())
                                                    .arg(m_pAgent->instagent_id())
                                                    .arg(sensingmedia_modsig_id)
                                                    .arg(sensingmedia_instagentid_map_ulid)
                                                    .arg(static_cast<int>(sensingmedia_usage_type))
                                                    .arg(smd->is_valid() ? 1 : 0)
                                                    .arg(bDirectEchoGenerate ? 1 : 0)
                                                    .arg(static_cast<int>(m_eagentType))
                                                    .arg(m_pAgent->runtime_t())
                                                    .arg(describe_event_item(eventItem)));
                    if(m_eagentType == E_AGENT_TYPE_SCENE && !bDirectEchoGenerate)
                    {
                        append_lavic_ooda_chain_log(QStringLiteral("immediate_skip_scene_not_echo"),
                                                    QStringLiteral("driver_id=%1 agent=%2 modsig=%3 usage=%4")
                                                        .arg(id())
                                                        .arg(m_pAgent->instagent_id())
                                                        .arg(sensingmedia_modsig_id)
                                                        .arg(static_cast<int>(sensingmedia_usage_type)));
                        return;
                    }
                    if(ifldmd::WAVE_PTY_USAGE_ECHOSENSE == sensingmedia_usage_type)
                    {
                        ifldmd::FieldMediaIndexType field_media_id = smd->get_field_media_id();
                        ifldmd::InstSensingMediaSettingsBase * pInstSensingMediaSettingsBase = smd->settings();
                        ifldmd::SensingMediaIdType echo_event_modsig_id = sensingmedia_modsig_id;
                        const auto source_usage = static_cast<ifldmd::WAVE_PTY_USAGE_TYPE>(eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_usage);
                        if(bDirectEchoGenerate && source_usage == ifldmd::WAVE_PTY_USAGE_DETECTION)
                        {
                            const ifldmd::SensingMediaIdType source_modsig_id = eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_modsig_id;
                            if(source_modsig_id != 0 && source_modsig_id != sensingmedia_modsig_id)
                            {
                                std::vector<QPair<TYPE_ULID, ifldmd::SensingMediaIdType>> association_keys;
                                auto append_association_key = [&](const TYPE_ULID &agent_id,
                                                                  const ifldmd::SensingMediaIdType &association_modsig)
                                {
                                    if(association_modsig == 0)
                                    {
                                        return;
                                    }
                                    const auto key = qMakePair(agent_id, association_modsig);
                                    for(const auto &existing_key : association_keys)
                                    {
                                        if(existing_key == key)
                                        {
                                            return;
                                        }
                                    }
                                    association_keys.push_back(key);
                                };
                                auto append_key_variants_for_agent = [&](const TYPE_ULID &agent_id)
                                {
                                    append_association_key(agent_id, eventItem.m_eventinfo.m_sensingmediaid);
                                    append_association_key(agent_id, eventItem.m_eventinfo.m_sensorproprety.PARAM_source_sensingmediaid);
                                    append_association_key(agent_id, source_modsig_id);
                                };

                                append_key_variants_for_agent(eventItem.m_eventinfo.m_sensorid);
                                append_key_variants_for_agent(eventItem.m_sensor_instagent_id);
                                append_key_variants_for_agent(static_cast<TYPE_ULID>(0));

                                bool matched_source_association = false;
                                QPair<TYPE_ULID, ifldmd::SensingMediaIdType> matched_key =
                                    qMakePair(static_cast<TYPE_ULID>(0),
                                              static_cast<ifldmd::SensingMediaIdType>(0));
                                for(const auto &association_key : association_keys)
                                {
                                    if(smd->is_modsig_association(association_key.first, association_key.second))
                                    {
                                        matched_source_association = true;
                                        matched_key = association_key;
                                        break;
                                    }
                                }
                                const bool generic_echo_response =
                                    !matched_source_association && lavic_is_generic_echosense_smd(smd);

                                if(matched_source_association || generic_echo_response)
                                {
                                    echo_event_modsig_id = source_modsig_id;
                                    append_lavic_ooda_chain_log(QStringLiteral("echo_event_modsig_resolve"),
                                                                QStringLiteral("driver_id=%1 agent=%2 echo_smd=%3 echo_modsig=%4 source_modsig=%5 match_agent=%6 match_assoc=%7 reason=%8 event=[%9]")
                                                                    .arg(id())
                                                                    .arg(m_pAgent->instagent_id())
                                                                    .arg(sensingmedia_instagentid_map_ulid)
                                                                    .arg(sensingmedia_modsig_id)
                                                                    .arg(source_modsig_id)
                                                                    .arg(matched_key.first)
                                                                    .arg(matched_key.second)
                                                                    .arg(generic_echo_response ? QStringLiteral("generic") : QStringLiteral("association"))
                                                                    .arg(describe_event_item(eventItem)));
                                }
                            }
                        }

                        const bool bSensingMediaUpdated = smd->isUpdate();
                        auto hexlist = smd->h3indexlist();
                        auto polygon = smd->polygon();
                        bool bDeal = false;
                        if(!hexlist.empty() && !polygon.empty())
                        {
                            bDeal = true;
                        }
                        if(bDirectEchoGenerate)
                        {
                            //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                            transdata_sensorposinfo _transdata_sensorposinfo;
#ifdef TRANS_INDEX_TIMESTAMP
                            _transdata_sensorposinfo.PARAM_sensor_pack_index = 0;
                            _transdata_sensorposinfo.PARAM_timestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
                            _transdata_sensorposinfo.PARAM_sim_timestamp = geactorhub::ConfigManager::getInstance().sim_timestamp()*LON_LAT_ACCURACY;
#endif
                            _transdata_sensorposinfo.PARAM_source_sensingmediaid = sensingmedia_instagentid_map_ulid;
                            _transdata_sensorposinfo.PARAM_wave_silent_time_gap = m_running_slient_time_gap;
                            _transdata_sensorposinfo.PARAM_wave_field_media_id = field_media_id;
                            _transdata_sensorposinfo.PARAM_wave_modsig_id = echo_event_modsig_id;
                            _transdata_sensorposinfo.PARAM_wave_usage = (uint8_t)sensingmedia_usage_type;
                            _transdata_sensorposinfo.PARAM_wave_direction_pitch = sensor_direction_pitch;
                            _transdata_sensorposinfo.PARAM_wave_direction_azimuth = sensor_direction_azimuth;

                            if(pInstSensingMediaSettingsBase)
                            {
                                _transdata_sensorposinfo.PARAM_elecmag_wave_properties = pInstSensingMediaSettingsBase->get_emgwpty();
                                _transdata_sensorposinfo.PARAM_sound_wave_properties = pInstSensingMediaSettingsBase->get_sndwpty();
                                _transdata_sensorposinfo.PARAM_wave_freq_mean_sgnfcnt = pInstSensingMediaSettingsBase->get_wave_freq_mean_sgnfcnt()*1000;
                                _transdata_sensorposinfo.PARAM_wave_freq_std_dvtn_sgnfcnt = pInstSensingMediaSettingsBase->get_wave_freq_std_dvtn_sgnfcnt()*1000;
                                _transdata_sensorposinfo.PARAM_wave_freq_distbtn = pInstSensingMediaSettingsBase->get_wave_freq_distbtn();
                                _transdata_sensorposinfo.PARAM_wave_frequency_scale = pInstSensingMediaSettingsBase->get_wave_frequency_scale();
                                _transdata_sensorposinfo.PARAM_wave_power_in_watts = pInstSensingMediaSettingsBase->get_pwr_watts();
                                _transdata_sensorposinfo.PARAM_wave_propagation_model = pInstSensingMediaSettingsBase->get_ppgt_mdl();
                                _transdata_sensorposinfo.PARAM_wave_gaingraph = pInstSensingMediaSettingsBase->get_wave_gaingraph();
                                _transdata_sensorposinfo.PARAM_wave_snd_rcv = pInstSensingMediaSettingsBase->get_sndrcv();
                                _transdata_sensorposinfo.PARAM_wave_direction_radius = pInstSensingMediaSettingsBase->radius();
                            }
                            else
                            {
                                _transdata_sensorposinfo.PARAM_elecmag_wave_properties = 0;
                                _transdata_sensorposinfo.PARAM_sound_wave_properties = 0;
                                _transdata_sensorposinfo.PARAM_wave_freq_mean_sgnfcnt = 0;
                                _transdata_sensorposinfo.PARAM_wave_freq_std_dvtn_sgnfcnt = 0;
                                _transdata_sensorposinfo.PARAM_wave_freq_distbtn = 0;
                                _transdata_sensorposinfo.PARAM_wave_frequency_scale = 0;
                                _transdata_sensorposinfo.PARAM_wave_power_in_watts = 0;
                                _transdata_sensorposinfo.PARAM_wave_propagation_model = 0;
                                _transdata_sensorposinfo.PARAM_wave_gaingraph = 0;
                                _transdata_sensorposinfo.PARAM_wave_snd_rcv = 0;
                                _transdata_sensorposinfo.PARAM_wave_direction_radius = 0;
                            }

                            const double tombstone_event_sim_time = event_observation_sim_time(eventItem);
                            const TYPE_ULID tombstone_target_id = eventItem.m_eventinfo.m_entityid;
                            bool suppress_by_remove_tombstone = false;
                            bool duplicate_remove_event = false;
                            {
                                QWriteLocker locker(&m_echosenseevent_mutex);
                                if(eventItem.m_eventType == E_EVENT_MODE_REMOVE)
                                {
                                    if(tombstone_target_id != 0)
                                    {
                                        auto &removed_targets = m_removed_echosense_targets[sensingmedia_instagentid_map_ulid];
                                        auto existing_tombstone = removed_targets.find(tombstone_target_id);
                                        if(existing_tombstone != removed_targets.end())
                                        {
                                            duplicate_remove_event =
                                                existing_tombstone->second.observation_sim_time + EPSILON_7 >= tombstone_event_sim_time &&
                                                existing_tombstone->second.event_timestamp >= eventItem.m_eventinfo.m_timestamp;
                                        }
                                        auto &target_tombstone = removed_targets[tombstone_target_id];
                                        target_tombstone.observation_sim_time =
                                            std::max(target_tombstone.observation_sim_time, tombstone_event_sim_time);
                                        target_tombstone.event_timestamp =
                                            std::max(target_tombstone.event_timestamp, eventItem.m_eventinfo.m_timestamp);
                                    }
                                }
                                else
                                {
                                    auto can_clear_tombstone = [&](const EchosenseRemoveTombstone &tombstone) {
                                        return eventItem.m_eventType == E_EVENT_MODE_ADD ||
                                               tombstone_event_sim_time > tombstone.observation_sim_time + EPSILON_7 ||
                                               eventItem.m_eventinfo.m_timestamp > tombstone.event_timestamp;
                                    };

                                    auto removed_targets_itor = m_removed_echosense_targets.find(sensingmedia_instagentid_map_ulid);
                                    if(tombstone_target_id != 0 && removed_targets_itor != m_removed_echosense_targets.end())
                                    {
                                        auto removed_target_itor = removed_targets_itor->second.find(tombstone_target_id);
                                        if(removed_target_itor != removed_targets_itor->second.end())
                                        {
                                            if(can_clear_tombstone(removed_target_itor->second))
                                            {
                                                removed_targets_itor->second.erase(removed_target_itor);
                                                if(removed_targets_itor->second.empty())
                                                {
                                                    m_removed_echosense_targets.erase(removed_targets_itor);
                                                }
                                            }
                                            else
                                            {
                                                suppress_by_remove_tombstone = true;
                                            }
                                        }
                                    }

                                    auto removed_smd_itor = m_removed_echosense_smds.find(sensingmedia_instagentid_map_ulid);
                                    if(!suppress_by_remove_tombstone && removed_smd_itor != m_removed_echosense_smds.end())
                                    {
                                        if(can_clear_tombstone(removed_smd_itor->second))
                                        {
                                            m_removed_echosense_smds.erase(removed_smd_itor);
                                        }
                                        else
                                        {
                                            suppress_by_remove_tombstone = true;
                                        }
                                    }
                                }
                            }
                            if(duplicate_remove_event)
                            {
                                append_lavic_ooda_chain_log(QStringLiteral("echo_remove_duplicate_skip"),
                                                            QStringLiteral("driver_id=%1 source_smd=%2 target=%3 modsig=%4 event_sim=%5 event_ts=%6")
                                                                .arg(id())
                                                                .arg(sensingmedia_instagentid_map_ulid)
                                                                .arg(tombstone_target_id)
                                                                .arg(sensingmedia_modsig_id)
                                                                .arg(tombstone_event_sim_time)
                                                                .arg(eventItem.m_eventinfo.m_timestamp));
                                erase_pending_immediate_sensingmedia(sensingmedia_modsig_id);
                                return;
                            }
                            if(suppress_by_remove_tombstone)
                            {
                                append_lavic_ooda_chain_log(QStringLiteral("echo_update_suppressed_by_remove_tombstone"),
                                                            QStringLiteral("driver_id=%1 source_smd=%2 target=%3 modsig=%4 event_sim=%5 event_ts=%6")
                                                                .arg(id())
                                                                .arg(sensingmedia_instagentid_map_ulid)
                                                                .arg(tombstone_target_id)
                                                                .arg(sensingmedia_modsig_id)
                                                                .arg(tombstone_event_sim_time)
                                                                .arg(eventItem.m_eventinfo.m_timestamp));
                                erase_pending_immediate_sensingmedia(sensingmedia_modsig_id);
                                return;
                            }
                            const EVENT_KEY_TYPE echo_event_key = make_echo_event_key(sensingmedia_instagentid_map_ulid, eventItem);
                            bool bEchoRemoveClearedSensingMedia = false;
                            const double current_sim_timestamp = geactorhub::ConfigManager::getInstance().sim_timestamp();
                            const double incoming_event_sim_timestamp = echo_event_sim_timestamp(eventItem);
                            double latest_event_sim_timestamp = 0.0;
                            size_t cached_event_count = 0;
                            bool already_suppressed = false;
                            is_echo_sensingmedia_output_stale(sensingmedia_instagentid_map_ulid,
                                                              current_sim_timestamp,
                                                              false,
                                                              latest_event_sim_timestamp,
                                                              cached_event_count,
                                                              already_suppressed);
                            if(eventItem.m_eventType != E_EVENT_MODE_REMOVE &&
                               cached_event_count > 0 &&
                               incoming_event_sim_timestamp <= latest_event_sim_timestamp + EPSILON_7 &&
                               current_sim_timestamp > latest_event_sim_timestamp &&
                               (current_sim_timestamp - latest_event_sim_timestamp) > kEchoStaleClearGapS)
                            {
                                LAVIC_GAEA841_TRACE_STREAM << "[GAEA-841][agentdatadriver] stale_echo_event_input"
                                          << " agent=" << id()
                                          << " sensor=" << eventItem.m_eventinfo.m_sensorid
                                          << " entity=" << eventItem.m_eventinfo.m_entityid
                                          << " smd=" << sensingmedia_instagentid_map_ulid
                                          << " modsig=" << sensingmedia_modsig_id
                                          << " input_sim=" << incoming_event_sim_timestamp
                                          << " latest_event_sim=" << latest_event_sim_timestamp
                                          << " cur_sim=" << current_sim_timestamp
                                          << " gap=" << (current_sim_timestamp - latest_event_sim_timestamp)
                                          << " cached_events=" << cached_event_count
                                          << " suppressed=" << already_suppressed
                                          << std::endl;
                                clear_echo_sensingmedia_output(sensingmedia_modsig_id,
                                                               smd,
                                                               lat,
                                                               lon,
                                                               "stale_echo_event_input",
                                                               current_sim_timestamp,
                                                               latest_event_sim_timestamp,
                                                               cached_event_count);
                                bEchoRemoveClearedSensingMedia = true;
                            }
                            else if(eventItem.m_eventType == E_EVENT_MODE_REMOVE)
                            {
                                BaseDataDriver::tagEventItem removeEventItem = eventItem;
                                bool bGenerateRemove = false;
                                bool bHasRemainingEchoEvents = false;
                                {
                                    QWriteLocker locker(&m_echosenseevent_mutex);
                                    auto _echosenseevents_itor = m_echosenseevents.find(echo_event_key);
                                    if(_echosenseevents_itor != m_echosenseevents.end())
                                    {
                                        const double remove_sim_timestamp = echo_event_sim_timestamp(eventItem);
                                        const double cached_sim_timestamp = echo_event_sim_timestamp(_echosenseevents_itor->second);
                                        if(remove_sim_timestamp + 1e-7 >= cached_sim_timestamp)
                                        {
                                            removeEventItem = _echosenseevents_itor->second;
                                            removeEventItem.m_eventType = E_EVENT_MODE_REMOVE;
                                            m_echosenseevents.erase(_echosenseevents_itor);
                                            bGenerateRemove = true;
                                        }
                                    }
                                    else
                                    {
                                        append_lavic_ooda_chain_log(QStringLiteral("echo_remove_cache_miss_skip"),
                                                                    QStringLiteral("driver_id=%1 source_smd=%2 target=%3 modsig=%4 event_sim=%5 event_ts=%6")
                                                                        .arg(id())
                                                                        .arg(sensingmedia_instagentid_map_ulid)
                                                                        .arg(eventItem.m_eventinfo.m_entityid)
                                                                        .arg(sensingmedia_modsig_id)
                                                                        .arg(echo_event_sim_timestamp(eventItem))
                                                                        .arg(eventItem.m_eventinfo.m_timestamp));
                                    }
                                    auto _remaining_echosenseevents_itor = m_echosenseevents.begin();
                                    while(_remaining_echosenseevents_itor != m_echosenseevents.end())
                                    {
                                        const EVENT_KEY_TYPE &remaining_echo_event_key = _remaining_echosenseevents_itor->first;
                                        if(remaining_echo_event_key.sensorid == id()
                                                && remaining_echo_event_key.sensingmediaid == sensingmedia_instagentid_map_ulid)
                                        {
                                            bHasRemainingEchoEvents = true;
                                            break;
                                        }
                                        _remaining_echosenseevents_itor++;
                                    }
                                }
                                LAVIC_GAEA841_TRACE_STREAM << "[GAEA-841][agentdatadriver] echo_remove"
                                          << " agent=" << id()
                                          << " sensor=" << eventItem.m_eventinfo.m_sensorid
                                          << " entity=" << eventItem.m_eventinfo.m_entityid
                                          << " smd=" << sensingmedia_instagentid_map_ulid
                                          << " modsig=" << sensingmedia_modsig_id
                                          << " generate=" << bGenerateRemove
                                          << " remaining=" << bHasRemainingEchoEvents
                                          << " sim=" << echo_event_sim_timestamp(removeEventItem)
                                          << std::endl;
                                if(bGenerateRemove)
                                {
                                    generate_echo_event_dy_event(removeEventItem, _transdata_sensorposinfo);
                                    generate_echo_event_remove_for_extra_usage(removeEventItem,
                                                                               _transdata_sensorposinfo,
                                                                               echo_remove_extra_output_usage(removeEventItem),
                                                                               "remove_cached_echo_output");
                                    if(!bHasRemainingEchoEvents)
                                    {
                                        HEXIDX_ARRAY emptyHexidxList;
                                        std::vector<transdata_param_seq_polygon> emptyPolygon;
                                        m_pTransTool->transmitSensorData(id(),
                                                                         sensingmedia_instagentid_map_ulid,
                                                                         field_media_id,
                                                                         sensingmedia_modsig_id,
                                                                         lat,
                                                                         lon,
                                                                         emptyHexidxList,
                                                                         emptyPolygon,
                                                                         sensor_direction_pitch,
                                                                         sensor_direction_azimuth,
                                                                         pInstSensingMediaSettingsBase,
                                                                         (uint8_t)sensingmedia_usage_type,
                                                                         1,
                                                                         smd);
                                        smd->set_old_sensingmedia_data(std::move(emptyHexidxList),
                                                                       std::move(emptyPolygon),
                                                                       std::move(sensor_direction_pitch),
                                                                       std::move(sensor_direction_azimuth));
                                        smd->set_last_speed(0.0);
                                        smd->set_update_timestamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
                                        {
                                            QWriteLocker locker(&m_echosenseevent_mutex);
                                            m_suppressed_echosense_smds.insert(sensingmedia_instagentid_map_ulid);
                                        }
                                        LAVIC_GAEA841_TRACE_STREAM << "[GAEA-841][agentdatadriver] echo_remove_clear_polygon"
                                                  << " agent=" << id()
                                                  << " smd=" << sensingmedia_instagentid_map_ulid
                                                  << " modsig=" << sensingmedia_modsig_id
                                                  << std::endl;
                                        bEchoRemoveClearedSensingMedia = true;
                                    }
                                }
                            }
                            else
                            {
                                //直接依靠 感知域事件 生成 回波事件
                                generate_echo_event_dy_event(eventItem, _transdata_sensorposinfo);
                                QWriteLocker locker(&m_echosenseevent_mutex);
                                m_echosenseevents[echo_event_key] = eventItem;
                                m_suppressed_echosense_smds.erase(sensingmedia_instagentid_map_ulid);
                            }
                            //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                            if(!polygon.empty() && !bEchoRemoveClearedSensingMedia)
                            {
                                bDeal = true;
                            }
                            if(m_eagentType == E_AGENT_TYPE_SCENE)
                            {
                                append_lavic_ooda_chain_log(QStringLiteral("immediate_scene_direct_done"),
                                                            QStringLiteral("driver_id=%1 agent=%2 modsig=%3 smd_ulid=%4")
                                                                .arg(id())
                                                                .arg(m_pAgent->instagent_id())
                                                                .arg(sensingmedia_modsig_id)
                                                                .arg(sensingmedia_instagentid_map_ulid));
                                return;
                            }
                            if(bEchoRemoveClearedSensingMedia)
                            {
                                bDeal = false;
                            }
                        }

                        if(bDeal)
                        {
                            bool bUpdate = bSensingMediaUpdated;
                            if(bUpdate)
                            {
                                if(smd->is_last_speed_zero())
                                {
                                    //上次速度为0，则将旧的六边形索引刷新一次，将其改为超时消失的状态的，且将新的六边形索引应用
                                    if(smd->is_need_update(hexlist))
                                    {
                                        HEXIDX_ARRAY _lstHexidxlist;
                                        std::vector<transdata_param_seq_polygon> _lstpolygon;
                                        double _lstsensor_direction_pitch = 0;
                                        double _lstsensor_direction_azimuth = 0;
                                        smd->get_old_sensingmedia_data(_lstHexidxlist, _lstpolygon,_lstsensor_direction_pitch,_lstsensor_direction_azimuth);
                                        m_pTransTool->transmitSensorData(id(),
                                                                         sensingmedia_instagentid_map_ulid,
                                                                         field_media_id,
                                                                         sensingmedia_modsig_id,
                                                                         lat,
                                                                         lon,
                                                                         _lstHexidxlist,
                                                                         _lstpolygon,
                                                                         _lstsensor_direction_pitch,
                                                                         _lstsensor_direction_azimuth,
                                                                         pInstSensingMediaSettingsBase,
                                                                         (uint8_t)sensingmedia_usage_type,
                                                                         m_running_slient_time_gap,
                                                                         smd);
                                    }
                                }
                                //传输场信息
                                m_pTransTool->transmitSensorData(id(),
                                                                 sensingmedia_instagentid_map_ulid,
                                                                 field_media_id,
                                                                 sensingmedia_modsig_id,
                                                                 lat,
                                                                 lon,
                                                                 hexlist,
                                                                 polygon,
                                                                 sensor_direction_pitch,
                                                                 sensor_direction_azimuth,
                                                                 pInstSensingMediaSettingsBase,
                                                                 (uint8_t)sensingmedia_usage_type,
                                                                 m_running_slient_time_gap,
                                                                 smd);
                                smd->set_old_sensingmedia_data(std::move(hexlist), std::move(polygon),std::move(sensor_direction_pitch),std::move(sensor_direction_azimuth));
                                smd->set_last_speed(1.0);
                                smd->set_update_timestamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
                            }
                            else
                            {
                                if(!smd->is_last_speed_zero())
                                {
                                    if(smd->is_need_update(HEXIDX_ARRAY()))
                                    {
                                        HEXIDX_ARRAY _lstHexidxlist;
                                        std::vector<transdata_param_seq_polygon> _lstpolygon;
                                        double _lstsensor_direction_pitch = 0;
                                        double _lstsensor_direction_azimuth = 0;
                                        smd->get_old_sensingmedia_data(_lstHexidxlist, _lstpolygon,_lstsensor_direction_pitch,_lstsensor_direction_azimuth);
                                        m_pTransTool->transmitSensorData(id(),
                                                                         sensingmedia_instagentid_map_ulid,
                                                                         field_media_id,
                                                                         sensingmedia_modsig_id,
                                                                         lat,
                                                                         lon,
                                                                         _lstHexidxlist,
                                                                         _lstpolygon,
                                                                         _lstsensor_direction_pitch,
                                                                         _lstsensor_direction_azimuth,
                                                                         pInstSensingMediaSettingsBase,
                                                                         (uint8_t)sensingmedia_usage_type,
                                                                         SENSING_MEDIA_UNCHANGE_UPDATE_INTERVAL+300,
                                                                         smd);
                                    }
                                }
                                else
                                {
                                    if(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs() - smd->lst_update_timestamp() > SENSING_MEDIA_UNCHANGE_UPDATE_INTERVAL)
                                    {
                                        if(smd->is_need_update(hexlist))
                                        {
                                            HEXIDX_ARRAY _lstHexidxlist;
                                            std::vector<transdata_param_seq_polygon> _lstpolygon;
                                            double _lstsensor_direction_pitch = 0;
                                            double _lstsensor_direction_azimuth = 0;
                                            smd->get_old_sensingmedia_data(_lstHexidxlist, _lstpolygon,_lstsensor_direction_pitch,_lstsensor_direction_azimuth);
                                            m_pTransTool->transmitSensorData(id(),
                                                                             sensingmedia_instagentid_map_ulid,
                                                                             field_media_id,
                                                                             sensingmedia_modsig_id,
                                                                             lat,
                                                                             lon,
                                                                             _lstHexidxlist,
                                                                             _lstpolygon,
                                                                             _lstsensor_direction_pitch,
                                                                             _lstsensor_direction_azimuth,
                                                                             pInstSensingMediaSettingsBase,
                                                                             (uint8_t)sensingmedia_usage_type,
                                                                             m_running_slient_time_gap,
                                                                             smd);
                                        }

                                        m_pTransTool->transmitSensorData(id(),
                                                                         sensingmedia_instagentid_map_ulid,
                                                                         field_media_id,
                                                                         sensingmedia_modsig_id,
                                                                         lat,
                                                                         lon,
                                                                         hexlist,
                                                                         polygon,
                                                                         sensor_direction_pitch,
                                                                         sensor_direction_azimuth,
                                                                         pInstSensingMediaSettingsBase,
                                                                         (uint8_t)sensingmedia_usage_type,
                                                                         SENSING_MEDIA_UNCHANGE_UPDATE_INTERVAL+300,
                                                                         smd);
                                        smd->set_update_timestamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
                                    }
                                }
                                smd->set_old_sensingmedia_data(std::move(hexlist), std::move(polygon),std::move(sensor_direction_pitch),std::move(sensor_direction_azimuth));
                                smd->set_last_speed(0.0);
                            }
                        }
                    }
                }
            }
        }
        else
        {
            append_lavic_ooda_chain_log(QStringLiteral("immediate_skip_not_working"),
                                        QStringLiteral("driver_id=%1 agent=%2 modsig=%3 runtime=%4 lifespan=%5 event=[%6]")
                                            .arg(id())
                                            .arg(m_pAgent->instagent_id())
                                            .arg(sensingmedia_modsig_id)
                                            .arg(m_pAgent->runtime_t())
                                            .arg(static_cast<int>(AgentLifeSpanstatus))
                                            .arg(describe_event_item(eventItem)));
        }
    }
    else
    {
        append_lavic_ooda_chain_log(QStringLiteral("immediate_skip_runtime_gate"),
                                    QStringLiteral("driver_id=%1 modsig=%2 has_trans=%3 runtime=%4 entity_runtime=%5 lifespan=%6 event=[%7]")
                                        .arg(id())
                                        .arg(sensingmedia_modsig_id)
                                        .arg(m_pTransTool ? 1 : 0)
                                        .arg(m_pAgent ? m_pAgent->runtime_t() : -1.0)
                                        .arg(m_entityRuntime)
                                        .arg(static_cast<int>(AgentLifeSpanstatus))
                                        .arg(describe_event_item(eventItem)));
    }
}

int AgentDataDriver::trigger_direct_echo_for_detection_event(const BaseDataDriver::tagEventItem &eventItem)
{
    if(!m_pAgent)
    {
        append_lavic_ooda_chain_log(QStringLiteral("immediate_direct_detection_skip"),
                                    QStringLiteral("reason=missing_agent driver_id=%1 event=[%2]")
                                        .arg(id())
                                        .arg(describe_event_item(eventItem)));
        return 0;
    }

    const ifldmd::SensingMediaIdType source_modsig_id = eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_modsig_id;
    if(source_modsig_id == 0)
    {
        append_lavic_ooda_chain_log(QStringLiteral("immediate_direct_detection_skip"),
                                    QStringLiteral("reason=missing_source_modsig driver_id=%1 agent=%2 event=[%3]")
                                        .arg(id())
                                        .arg(m_pAgent->instagent_id())
                                        .arg(describe_event_item(eventItem)));
        return 0;
    }

    std::vector<QPair<TYPE_ULID, ifldmd::SensingMediaIdType>> association_keys;
    auto append_association_key = [&](const TYPE_ULID &agent_id,
                                      const ifldmd::SensingMediaIdType &association_modsig)
    {
        if(association_modsig == 0)
        {
            return;
        }
        const auto key = qMakePair(agent_id, association_modsig);
        for(const auto &existing_key : association_keys)
        {
            if(existing_key == key)
            {
                return;
            }
        }
        association_keys.push_back(key);
    };

    auto append_key_variants_for_agent = [&](const TYPE_ULID &agent_id)
    {
        append_association_key(agent_id, eventItem.m_eventinfo.m_sensingmediaid);
        append_association_key(agent_id, eventItem.m_eventinfo.m_sensorproprety.PARAM_source_sensingmediaid);
        append_association_key(agent_id, source_modsig_id);
    };

    append_key_variants_for_agent(eventItem.m_eventinfo.m_sensorid);
    append_key_variants_for_agent(eventItem.m_sensor_instagent_id);
    append_key_variants_for_agent(static_cast<TYPE_ULID>(0));

    int candidate_count = 0;
    int matched_count = 0;
    const auto smdlist = m_pAgent->sensingmedia_indexes();
    auto sensingmedia_indexes_itor = smdlist.begin();
    while(sensingmedia_indexes_itor != smdlist.end())
    {
        const ifldmd::SensingMediaIdType &candidate_modsig_id = sensingmedia_indexes_itor->first;
        ifldmd::InstSensingMedia *smd = m_pAgent->sensingmedia_or_null(candidate_modsig_id);
        sensingmedia_indexes_itor++;

        if(!smd || smd->usage_type() != ifldmd::WAVE_PTY_USAGE_ECHOSENSE)
        {
            continue;
        }
        candidate_count++;

        bool matched = smd->modulation_sig() == source_modsig_id;
        QString matched_reason = matched ? QStringLiteral("modsig") : QString();
        QPair<TYPE_ULID, ifldmd::SensingMediaIdType> matched_key =
            qMakePair(static_cast<TYPE_ULID>(0),
                      static_cast<ifldmd::SensingMediaIdType>(matched ? source_modsig_id : 0));
        if(!matched)
        {
            for(const auto &association_key : association_keys)
            {
                if(smd->is_modsig_association(association_key.first, association_key.second))
                {
                    matched = true;
                    matched_reason = QStringLiteral("association");
                    matched_key = association_key;
                    break;
                }
            }
        }
        if(!matched && lavic_is_generic_echosense_smd(smd))
        {
            matched = true;
            matched_reason = QStringLiteral("generic");
        }

        if(!matched)
        {
            continue;
        }

        append_lavic_ooda_chain_log(QStringLiteral("immediate_direct_detection_echo"),
                                    QStringLiteral("driver_id=%1 agent=%2 echo_modsig=%3 source_modsig=%4 match_agent=%5 match_assoc=%6 reason=%7 event=[%8]")
                                        .arg(id())
                                        .arg(m_pAgent->instagent_id())
                                        .arg(candidate_modsig_id)
                                        .arg(source_modsig_id)
                                        .arg(matched_key.first)
                                        .arg(matched_key.second)
                                        .arg(matched_reason)
                                        .arg(describe_event_item(eventItem)));
        const bool activated = lavic_activate_direct_echo_smd(smd);
        if(activated)
        {
            append_lavic_ooda_chain_log(QStringLiteral("immediate_direct_detection_echo_activate"),
                                        QStringLiteral("driver_id=%1 agent=%2 echo_modsig=%3 source_modsig=%4 workingmode=%5 valid=%6 reason=%7 event=[%8]")
                                            .arg(id())
                                            .arg(m_pAgent->instagent_id())
                                            .arg(candidate_modsig_id)
                                            .arg(source_modsig_id)
                                            .arg(static_cast<int>(smd->workingmode()))
                                            .arg(smd->is_valid() ? 1 : 0)
                                            .arg(matched_reason)
                                            .arg(describe_event_item(eventItem)));
        }
        deal_sense_update_immediately(eventItem, candidate_modsig_id);
        matched_count++;
    }

    if(matched_count == 0)
    {
        append_lavic_ooda_chain_log(QStringLiteral("immediate_direct_detection_miss"),
                                    QStringLiteral("driver_id=%1 agent=%2 source_modsig=%3 candidate_count=%4 association_key_count=%5 event=[%6]")
                                        .arg(id())
                                        .arg(m_pAgent->instagent_id())
                                        .arg(source_modsig_id)
                                        .arg(candidate_count)
                                        .arg(static_cast<qulonglong>(association_keys.size()))
                                        .arg(describe_event_item(eventItem)));
    }

    return matched_count;
}

void AgentDataDriver::trigger_deal_sense_update_immediately_func_callback(const BaseDataDriver::tagEventItem &eventItem)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    const auto source_usage = static_cast<ifldmd::WAVE_PTY_USAGE_TYPE>(eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_usage);
    const bool is_echosense_event = source_usage == ifldmd::WAVE_PTY_USAGE_ECHOSENSE;
    const bool is_detection_event = source_usage == ifldmd::WAVE_PTY_USAGE_DETECTION;
    const bool is_entity_event = eventItem.m_eDealType == BaseDataDriver::E_EVENT_DEAL_OBJECT_TYPE_ENTITY;
    const bool has_pending_smd_update = m_bdeal_sense_update_immediately.load();
    const bool direct_echo_generate = runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT();
    const bool is_remove_event = eventItem.m_eventType == E_EVENT_MODE_REMOVE;
    const ifldmd::SensingMediaIdType event_sensingmedia_modsig_id = eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_modsig_id;
    if(is_echosense_event || has_pending_smd_update)
    {
        append_lavic_ooda_chain_log(QStringLiteral("immediate_trigger"),
                                    QStringLiteral("driver_id=%1 pending=%2 %3")
                                        .arg(id())
                                        .arg(has_pending_smd_update ? 1 : 0)
                                        .arg(describe_event_item(eventItem)));
    }
    if(has_pending_smd_update)
    {
        m_bdeal_sense_update_immediately.store(false);

        if (m_pAgent)
        {
            tbb::concurrent_hash_map<ifldmd::SensingMediaIdType, bool> *m_bdeal_sense_update_immediately_sensingmedia_ids = reinterpret_cast<tbb::concurrent_hash_map<ifldmd::SensingMediaIdType, bool>*>(m_bdeal_sense_update_immediately_sensingmedia_ids_ptr);

            if(m_bdeal_sense_update_immediately_sensingmedia_ids)
            {
                std::vector<ifldmd::SensingMediaIdType> keys;
                    keys.reserve(m_bdeal_sense_update_immediately_sensingmedia_ids->size());
                tbb::concurrent_hash_map<ifldmd::SensingMediaIdType, bool>::const_iterator _exist_events_map_itor = m_bdeal_sense_update_immediately_sensingmedia_ids->begin();
                while (_exist_events_map_itor != m_bdeal_sense_update_immediately_sensingmedia_ids->end())
                {
                    keys.push_back(_exist_events_map_itor->first);
                    _exist_events_map_itor++;
                }
                append_lavic_ooda_chain_log(QStringLiteral("immediate_drain_keys"),
                                            QStringLiteral("driver_id=%1 key_count=%2 event=[%3]")
                                                .arg(id())
                                                .arg(static_cast<qulonglong>(keys.size()))
                                                .arg(describe_event_item(eventItem)));

                bool processed_event_remove = false;
                for(auto item : keys)
                {
                    if(is_remove_event && item != event_sensingmedia_modsig_id)
                    {
                        append_lavic_ooda_chain_log(QStringLiteral("immediate_remove_pending_defer"),
                                                    QStringLiteral("driver_id=%1 event_modsig=%2 deferred_modsig=%3 key_count=%4 event=[%5]")
                                                        .arg(id())
                                                        .arg(event_sensingmedia_modsig_id)
                                                        .arg(item)
                                                        .arg(static_cast<qulonglong>(keys.size()))
                                                        .arg(describe_event_item(eventItem)));
                        continue;
                    }

                    deal_sense_update_immediately(eventItem, item);
                    if(is_remove_event)
                    {
                        processed_event_remove = true;
                    }

                    {
                        tbb::concurrent_hash_map<ifldmd::SensingMediaIdType, bool>::accessor _bdeal_sense_update_immediately_sensingmedia_ids_accessor;
                        if(m_bdeal_sense_update_immediately_sensingmedia_ids->find(_bdeal_sense_update_immediately_sensingmedia_ids_accessor, item))
                        {
                            m_bdeal_sense_update_immediately_sensingmedia_ids->erase(_bdeal_sense_update_immediately_sensingmedia_ids_accessor);
                        }
                    }
                }

                if(is_remove_event && !processed_event_remove && event_sensingmedia_modsig_id != 0)
                {
                    append_lavic_ooda_chain_log(QStringLiteral("immediate_remove_direct_from_pending_context"),
                                                QStringLiteral("driver_id=%1 event_modsig=%2 key_count=%3 event=[%4]")
                                                    .arg(id())
                                                    .arg(event_sensingmedia_modsig_id)
                                                    .arg(static_cast<qulonglong>(keys.size()))
                                                    .arg(describe_event_item(eventItem)));
                    deal_sense_update_immediately(eventItem, event_sensingmedia_modsig_id);
                }

                const bool has_remaining_pending = m_bdeal_sense_update_immediately_sensingmedia_ids->size() > 0;
                if(has_remaining_pending)
                {
                    m_bdeal_sense_update_immediately.store(true);
                    append_lavic_ooda_chain_log(QStringLiteral("immediate_pending_remaining"),
                                                QStringLiteral("driver_id=%1 remaining=%2 event=[%3]")
                                                    .arg(id())
                                                    .arg(static_cast<qulonglong>(m_bdeal_sense_update_immediately_sensingmedia_ids->size()))
                                                    .arg(describe_event_item(eventItem)));
                }
            }
        }
    }
    else if(is_echosense_event)
    {
        append_lavic_ooda_chain_log(QStringLiteral("immediate_skip_no_pending"),
                                    QStringLiteral("driver_id=%1 %2")
                                        .arg(id())
                                        .arg(describe_event_item(eventItem)));
    }
    else if(direct_echo_generate && is_detection_event && is_entity_event)
    {
        const int associated_echo_count = trigger_direct_echo_for_detection_event(eventItem);
        if(associated_echo_count > 0)
        {
            return;
        }

        const ifldmd::SensingMediaIdType sensingmedia_modsig_id = eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_modsig_id;
        if(sensingmedia_modsig_id != 0)
        {
            append_lavic_ooda_chain_log(QStringLiteral("immediate_direct_event"),
                                        QStringLiteral("driver_id=%1 modsig=%2 %3")
                                            .arg(id())
                                            .arg(sensingmedia_modsig_id)
                                            .arg(describe_event_item(eventItem)));
            deal_sense_update_immediately(eventItem, sensingmedia_modsig_id);
        }
    }
}

bool AgentDataDriver::generate_echo_event_remove_for_targetinfo(const ifldmd::SensingMediaIdType& sensingmedia_modsig_id,
                                                                const UINT64& source_agent_id,
                                                                const UINT64& fusion_hash)
{
    if(!m_bAgentValid.load() || !m_pAgent)
    {
        append_lavic_ooda_chain_log(QStringLiteral("echo_remove_targetinfo_bridge_skip"),
                                    QStringLiteral("reason=invalid_agent driver_id=%1 source=%2 modsig=%3 fusion_hash=%4 valid=%5 has_agent=%6")
                                        .arg(id())
                                        .arg(source_agent_id)
                                        .arg(sensingmedia_modsig_id)
                                        .arg(fusion_hash)
                                        .arg(m_bAgentValid.load() ? 1 : 0)
                                        .arg(m_pAgent ? 1 : 0));
        return false;
    }

    ifldmd::InstSensingMedia* smd = m_pAgent->sensingmedia_or_null(sensingmedia_modsig_id);
    append_lavic_ooda_chain_log(QStringLiteral("echo_remove_targetinfo_bridge"),
                                QStringLiteral("driver_id=%1 agent=%2 source=%3 modsig=%4 fusion_hash=%5 has_smd=%6")
                                    .arg(id())
                                    .arg(m_pAgent->instagent_id())
                                    .arg(source_agent_id)
                                    .arg(sensingmedia_modsig_id)
                                    .arg(fusion_hash)
                                    .arg(smd ? 1 : 0));
    const bool emitted = generate_echo_event_remove(sensingmedia_modsig_id,
                                                   smd,
                                                   QStringLiteral("targetinfo"),
                                                   false,
                                                   true);
    append_lavic_ooda_chain_log(QStringLiteral("echo_remove_targetinfo_bridge_result"),
                                QStringLiteral("driver_id=%1 source=%2 modsig=%3 fusion_hash=%4 emitted=%5")
                                    .arg(id())
                                    .arg(source_agent_id)
                                    .arg(sensingmedia_modsig_id)
                                    .arg(fusion_hash)
                                    .arg(emitted ? 1 : 0));
    return emitted;
}


EVENT_KEY_TYPE AgentDataDriver::make_echo_event_key(const ifldmd::SensingMediaIdType &sensingmedia_instagentid_map_ulid,
                                                    const BaseDataDriver::tagEventItem &eventItem) const
{
    return EVENT_KEY_TYPE{id(), eventItem.m_eventinfo.m_sensorid, sensingmedia_instagentid_map_ulid};
}

quint8 AgentDataDriver::echo_remove_extra_output_usage(const BaseDataDriver::tagEventItem &eventItem) const
{
    const quint8 entity_usage = eventItem.m_eventinfo.m_entityproprety.PARAM_wave_usage;
    if(entity_usage != ifldmd::WAVE_PTY_USAGE_UNDEFINED &&
       entity_usage != ifldmd::WAVE_PTY_USAGE_ECHOSENSE)
    {
        return entity_usage;
    }
    return ifldmd::WAVE_PTY_USAGE_DETECTION;
}

void AgentDataDriver::generate_echo_event_remove_for_extra_usage(const BaseDataDriver::tagEventItem &eventItem,
                                                                 const transdata_sensorposinfo &_transdata_sensorposinfo,
                                                                 const quint8 &extra_output_usage,
                                                                 const QString &reason)
{
    if(extra_output_usage == ifldmd::WAVE_PTY_USAGE_UNDEFINED ||
       extra_output_usage == _transdata_sensorposinfo.PARAM_wave_usage)
    {
        return;
    }

    transdata_sensorposinfo output_remove_sensorposinfo = _transdata_sensorposinfo;
    output_remove_sensorposinfo.PARAM_wave_usage = extra_output_usage;
    generate_echo_event_dy_event(eventItem, output_remove_sensorposinfo);
    publish_echo_event_remove_sensing_connection(eventItem, output_remove_sensorposinfo, reason);

    LAVIC_GAEA841_TRACE_STREAM << "[GAEA-841][agentdatadriver] generate_echo_event_remove_extra_usage"
              << " reason=" << reason.toStdString()
              << " agent=" << id()
              << " sensor=" << eventItem.m_eventinfo.m_sensorid
              << " entity=" << eventItem.m_eventinfo.m_entityid
              << " smd=" << output_remove_sensorposinfo.PARAM_source_sensingmediaid
              << " modsig=" << output_remove_sensorposinfo.PARAM_wave_modsig_id
              << " base_usage=" << static_cast<int>(_transdata_sensorposinfo.PARAM_wave_usage)
              << " extra_usage=" << static_cast<int>(extra_output_usage)
              << " event_type=" << eventItem.m_eventType
              << std::endl;
}

void AgentDataDriver::publish_echo_event_remove_sensing_connection(const BaseDataDriver::tagEventItem &eventItem,
                                                                   const transdata_sensorposinfo &_transdata_sensorposinfo,
                                                                   const QString &reason)
{
    if(eventItem.m_eventType != E_EVENT_MODE_REMOVE)
    {
        return;
    }

    EVENT_INFO _eventinfo_new;
    _eventinfo_new.m_sensorid = id();
    _eventinfo_new.m_entityid = eventItem.m_eventinfo.m_sensorid;
    _eventinfo_new.m_sensingmediaid = _transdata_sensorposinfo.PARAM_source_sensingmediaid;
    _eventinfo_new.m_sensorposinfo = eventItem.m_eventinfo.m_entityposinfo;
    _eventinfo_new.m_entityposinfo = eventItem.m_eventinfo.m_sensorposinfo;
    _eventinfo_new.m_sensorproprety = _transdata_sensorposinfo;
    _eventinfo_new.m_entityisSensorProprety = true;
    _eventinfo_new.m_entityproprety = eventItem.m_eventinfo.m_sensorproprety;
    _eventinfo_new.m_distance = eventItem.m_eventinfo.m_distance;
    _eventinfo_new.m_timestamp = eventItem.m_eventinfo.m_timestamp;

    const auto &sensorposinfo = _eventinfo_new.m_sensorposinfo;
    const auto &entityposinfo = _eventinfo_new.m_entityposinfo;
    const auto &sensordata = _eventinfo_new.m_sensorproprety;

#ifdef USING_TRANS_BY_ECAL
    gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateSensingGraph(eventItem.m_eventType,
                                                                                 _eventinfo_new.m_sensorid,
                                                                                 _eventinfo_new.m_entityid,
                                                                                 sensordata.PARAM_wave_modsig_id,
                                                                                 sensordata.PARAM_wave_field_media_id,
                                                                                 sensordata.PARAM_wave_freq_mean_sgnfcnt,
                                                                                 sensordata.PARAM_wave_freq_std_dvtn_sgnfcnt,
                                                                                 sensordata.PARAM_wave_freq_distbtn,
                                                                                 sensordata.PARAM_wave_frequency_scale,
                                                                                 sensordata.PARAM_wave_usage,
                                                                                 sensordata.PARAM_wave_power_in_watts,
                                                                                 sensordata.PARAM_wave_propagation_model,
                                                                                 sensordata.PARAM_wave_direction_pitch,
                                                                                 sensordata.PARAM_wave_direction_azimuth,
                                                                                 sensordata.PARAM_elecmag_wave_properties,
                                                                                 sensordata.PARAM_sound_wave_properties,
                                                                                 sensordata.PARAM_wave_gaingraph,
                                                                                 sensordata.PARAM_wave_snd_rcv,
                                                                                 (double)(sensorposinfo.PARAM_longitude) / LON_LAT_ACCURACY,
                                                                                 (double)(sensorposinfo.PARAM_latitude) / LON_LAT_ACCURACY,
                                                                                 (double)(sensorposinfo.PARAM_amsl) / 1000.0f,
                                                                                 sensorposinfo.PARAM_ref,
                                                                                 sensorposinfo.PARAM_timestamp,
                                                                                 sensorposinfo.PARAM_roll,
                                                                                 sensorposinfo.PARAM_pitch,
                                                                                 sensorposinfo.PARAM_yaw,
                                                                                 (double)(sensorposinfo.PARAM_speed) / 1000.0f,
                                                                                 (double)(sensorposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY,
                                                                                 (double)(entityposinfo.PARAM_longitude) / LON_LAT_ACCURACY,
                                                                                 (double)(entityposinfo.PARAM_latitude) / LON_LAT_ACCURACY,
                                                                                 (double)(entityposinfo.PARAM_amsl) / 1000.0f,
                                                                                 entityposinfo.PARAM_ref,
                                                                                 entityposinfo.PARAM_timestamp,
                                                                                 entityposinfo.PARAM_roll,
                                                                                 entityposinfo.PARAM_pitch,
                                                                                 entityposinfo.PARAM_yaw,
                                                                                 (double)(entityposinfo.PARAM_speed) / 1000.0f,
                                                                                 (double)(entityposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY,
                                                                                 _eventinfo_new.m_distance,
                                                                                 _eventinfo_new.m_timestamp,
                                                                                 false);
#else
    gaeacomm::GaeaComm::getInstance().conn_graph().updateSensingGraph(eventItem.m_eventType,
                                                                      _eventinfo_new.m_sensorid,
                                                                      _eventinfo_new.m_entityid,
                                                                      sensordata.PARAM_wave_modsig_id,
                                                                      sensordata.PARAM_wave_field_media_id,
                                                                      sensordata.PARAM_wave_freq_mean_sgnfcnt,
                                                                      sensordata.PARAM_wave_freq_std_dvtn_sgnfcnt,
                                                                      sensordata.PARAM_wave_freq_distbtn,
                                                                      sensordata.PARAM_wave_frequency_scale,
                                                                      sensordata.PARAM_wave_usage,
                                                                      sensordata.PARAM_wave_power_in_watts,
                                                                      sensordata.PARAM_wave_propagation_model,
                                                                      sensordata.PARAM_wave_direction_pitch,
                                                                      sensordata.PARAM_wave_direction_azimuth,
                                                                      sensordata.PARAM_elecmag_wave_properties,
                                                                      sensordata.PARAM_sound_wave_properties,
                                                                      sensordata.PARAM_wave_gaingraph,
                                                                      sensordata.PARAM_wave_snd_rcv,
                                                                      (double)(sensorposinfo.PARAM_longitude) / LON_LAT_ACCURACY,
                                                                      (double)(sensorposinfo.PARAM_latitude) / LON_LAT_ACCURACY,
                                                                      (double)(sensorposinfo.PARAM_amsl) / 1000.0f,
                                                                      sensorposinfo.PARAM_ref,
                                                                      (double)(sensorposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY,
                                                                      (double)(entityposinfo.PARAM_longitude) / LON_LAT_ACCURACY,
                                                                      (double)(entityposinfo.PARAM_latitude) / LON_LAT_ACCURACY,
                                                                      (double)(entityposinfo.PARAM_amsl) / 1000.0f,
                                                                      entityposinfo.PARAM_ref,
                                                                      (double)(entityposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY,
                                                                      _eventinfo_new.m_distance,
                                                                      _eventinfo_new.m_timestamp);
#endif

    LAVIC_GAEA841_TRACE_STREAM << "[GAEA-841][agentdatadriver] publish_echo_event_remove_sensing_connection"
              << " reason=" << reason.toStdString()
              << " agent=" << id()
              << " sensor=" << _eventinfo_new.m_sensorid
              << " entity=" << _eventinfo_new.m_entityid
              << " smd=" << _eventinfo_new.m_sensingmediaid
              << " modsig=" << sensordata.PARAM_wave_modsig_id
              << " usage=" << static_cast<int>(sensordata.PARAM_wave_usage)
              << " event_type=" << eventItem.m_eventType
              << " distance=" << _eventinfo_new.m_distance
              << " sensor_sim=" << (double)(sensorposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY
              << " entity_sim=" << (double)(entityposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY
              << std::endl;
}

bool AgentDataDriver::cache_echo_sensingmedia_event_for_direct_remove(const BaseDataDriver::tagEventItem &eventItem)
{
    if(!m_pAgent ||
       !runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT() ||
       eventItem.m_eventType == E_EVENT_MODE_REMOVE ||
       eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_usage != ifldmd::WAVE_PTY_USAGE_ECHOSENSE)
    {
        return false;
    }

    const ifldmd::SensingMediaIdType sensingmedia_modsig_id = eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_modsig_id;
    ifldmd::SensingMediaIdType sensingmedia_instagentid_map_ulid = 0;
    bool has_smd = false;
    bool usage_match = false;
    if(sensingmedia_modsig_id != 0)
    {
        ifldmd::InstSensingMedia *smd = m_pAgent->sensingmedia_or_null(sensingmedia_modsig_id);
        has_smd = smd != nullptr;
        usage_match = smd && smd->usage_type() == ifldmd::WAVE_PTY_USAGE_ECHOSENSE;
        if(usage_match)
        {
            sensingmedia_instagentid_map_ulid = smd->sensingmedia_ulid();
        }
    }
    if(sensingmedia_instagentid_map_ulid == 0)
    {
        sensingmedia_instagentid_map_ulid = eventItem.m_sensingmediaid;
    }

    bool cached = false;
    size_t cache_size = 0;
    if(sensingmedia_instagentid_map_ulid != 0)
    {
        const EVENT_KEY_TYPE echo_event_key = make_echo_event_key(sensingmedia_instagentid_map_ulid, eventItem);
        QWriteLocker locker(&m_echosenseevent_mutex);
        const double incoming_observation_sim_time = event_observation_sim_time(eventItem);
        auto can_clear_tombstone = [&](const EchosenseRemoveTombstone &tombstone) {
            return eventItem.m_eventType == E_EVENT_MODE_ADD ||
                   incoming_observation_sim_time > tombstone.observation_sim_time + EPSILON_7 ||
                   eventItem.m_eventinfo.m_timestamp > tombstone.event_timestamp;
        };
        bool suppress_by_remove_tombstone = false;
        auto removed_targets_itor = m_removed_echosense_targets.find(sensingmedia_instagentid_map_ulid);
        if(eventItem.m_eventinfo.m_entityid != 0 && removed_targets_itor != m_removed_echosense_targets.end())
        {
            auto removed_target_itor = removed_targets_itor->second.find(eventItem.m_eventinfo.m_entityid);
            if(removed_target_itor != removed_targets_itor->second.end())
            {
                if(can_clear_tombstone(removed_target_itor->second))
                {
                    removed_targets_itor->second.erase(removed_target_itor);
                    if(removed_targets_itor->second.empty())
                    {
                        m_removed_echosense_targets.erase(removed_targets_itor);
                    }
                }
                else
                {
                    suppress_by_remove_tombstone = true;
                }
            }
        }
        auto removed_smd_itor = m_removed_echosense_smds.find(sensingmedia_instagentid_map_ulid);
        if(!suppress_by_remove_tombstone && removed_smd_itor != m_removed_echosense_smds.end())
        {
            if(can_clear_tombstone(removed_smd_itor->second))
            {
                m_removed_echosense_smds.erase(removed_smd_itor);
            }
            else
            {
                suppress_by_remove_tombstone = true;
            }
        }
        if(suppress_by_remove_tombstone)
        {
            append_lavic_ooda_chain_log(QStringLiteral("echo_cache_update_suppressed_by_remove_tombstone"),
                                        QStringLiteral("driver_id=%1 source_smd=%2 target=%3 event_sim=%4 event_ts=%5")
                                            .arg(id())
                                            .arg(sensingmedia_instagentid_map_ulid)
                                            .arg(eventItem.m_eventinfo.m_entityid)
                                            .arg(incoming_observation_sim_time)
                                            .arg(eventItem.m_eventinfo.m_timestamp));
            return false;
        }
        m_echosenseevents[echo_event_key] = eventItem;
        m_suppressed_echosense_smds.erase(sensingmedia_instagentid_map_ulid);
        cache_size = m_echosenseevents.size();
        cached = true;
    }

    LAVIC_GAEA841_TRACE_STREAM << "[GAEA-841][ooda_remove] agent_ooda_cache_echo_direct_update"
              << " agent=" << id()
              << " sensor=" << eventItem.m_eventinfo.m_sensorid
              << " entity=" << eventItem.m_eventinfo.m_entityid
              << " smd=" << sensingmedia_instagentid_map_ulid
              << " modsig=" << sensingmedia_modsig_id
              << " has_smd=" << (has_smd ? 1 : 0)
              << " usage_match=" << (usage_match ? 1 : 0)
              << " cached=" << (cached ? 1 : 0)
              << " cache_size=" << cache_size
              << std::endl;
    return cached;
}

bool AgentDataDriver::is_echo_sensingmedia_output_stale(const ifldmd::SensingMediaIdType &sensingmedia_instagentid_map_ulid,
                                                        const double &current_sim_timestamp,
                                                        const bool &clear_when_missing,
                                                        double &latest_event_sim_timestamp,
                                                        size_t &event_count,
                                                        bool &already_suppressed)
{
    latest_event_sim_timestamp = 0.0;
    event_count = 0;
    already_suppressed = false;
    if(!runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT())
    {
        return false;
    }

    {
        QReadLocker locker(&m_echosenseevent_mutex);
        already_suppressed = m_suppressed_echosense_smds.find(sensingmedia_instagentid_map_ulid) != m_suppressed_echosense_smds.end();
        auto _echosenseevents_itor = m_echosenseevents.begin();
        while(_echosenseevents_itor != m_echosenseevents.end())
        {
            const EVENT_KEY_TYPE &echo_event_key = _echosenseevents_itor->first;
            if(echo_event_key.sensorid == id() && echo_event_key.sensingmediaid == sensingmedia_instagentid_map_ulid)
            {
                const double event_sim_timestamp = echo_event_sim_timestamp(_echosenseevents_itor->second);
                if(event_sim_timestamp > latest_event_sim_timestamp)
                {
                    latest_event_sim_timestamp = event_sim_timestamp;
                }
                event_count++;
            }
            _echosenseevents_itor++;
        }
    }

    if(current_sim_timestamp <= 0.0)
    {
        return false;
    }

    if(event_count == 0)
    {
        return clear_when_missing;
    }

    return current_sim_timestamp > latest_event_sim_timestamp &&
           (current_sim_timestamp - latest_event_sim_timestamp) > kEchoStaleClearGapS;
}

bool AgentDataDriver::clear_echo_sensingmedia_output_by_source_sensor(const TYPE_ULID &source_sensor_id,
                                                                      const QString &reason,
                                                                      const double &current_sim_timestamp)
{
    if(!m_pAgent || !runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT())
    {
        return false;
    }

    struct EchoSmdCandidate
    {
        ifldmd::SensingMediaIdType sensingmedia_ulid = 0;
        BaseDataDriver::tagEventItem latest_event_item;
        double latest_event_sim_timestamp = 0.0;
        size_t event_count = 0;
        bool has_event_item = false;
        bool already_suppressed = false;
    };

    std::unordered_map<ifldmd::SensingMediaIdType, EchoSmdCandidate> candidates;
    {
        QReadLocker locker(&m_echosenseevent_mutex);
        auto _echosenseevents_itor = m_echosenseevents.begin();
        while(_echosenseevents_itor != m_echosenseevents.end())
        {
            const EVENT_KEY_TYPE &echo_event_key = _echosenseevents_itor->first;
            if(echo_event_key.sensorid == id() && echo_event_key.entityid == source_sensor_id)
            {
                EchoSmdCandidate &candidate = candidates[echo_event_key.sensingmediaid];
                candidate.sensingmedia_ulid = echo_event_key.sensingmediaid;
                candidate.event_count++;
                const double event_sim_timestamp = echo_event_sim_timestamp(_echosenseevents_itor->second);
                if(!candidate.has_event_item || event_sim_timestamp >= candidate.latest_event_sim_timestamp)
                {
                    candidate.latest_event_sim_timestamp = event_sim_timestamp;
                    candidate.latest_event_item = _echosenseevents_itor->second;
                    candidate.has_event_item = true;
                }
            }
            _echosenseevents_itor++;
        }

        for(auto &candidate_item : candidates)
        {
            candidate_item.second.already_suppressed =
                m_suppressed_echosense_smds.find(candidate_item.first) != m_suppressed_echosense_smds.end();
        }
    }

    size_t cleared_count = 0;
    size_t suppressed_count = 0;
    size_t missing_smd_count = 0;
    size_t cache_context_clear_count = 0;
    auto sensingmedia_infos = getSeningMediaId();
    for(auto &candidate_item : candidates)
    {
        const EchoSmdCandidate &candidate = candidate_item.second;
        if(candidate.already_suppressed)
        {
            suppressed_count++;
            continue;
        }

        auto smd_info_itor = sensingmedia_infos.find(candidate.sensingmedia_ulid);
        if(smd_info_itor == sensingmedia_infos.end())
        {
            if(candidate.has_event_item &&
               clear_echo_sensingmedia_output_from_cache(candidate.sensingmedia_ulid,
                                                         candidate.latest_event_item,
                                                         reason,
                                                         current_sim_timestamp,
                                                         candidate.latest_event_sim_timestamp,
                                                         candidate.event_count))
            {
                cleared_count++;
                cache_context_clear_count++;
                continue;
            }
            missing_smd_count++;
            continue;
        }

        const ifldmd::SensingMediaIdType sensingmedia_modsig_id = smd_info_itor->second.m_sensingmediaid;
        ifldmd::InstSensingMedia *smd = m_pAgent->sensingmedia_or_null(sensingmedia_modsig_id);
        if(!smd || smd->usage_type() != ifldmd::WAVE_PTY_USAGE_ECHOSENSE)
        {
            if(candidate.has_event_item &&
               clear_echo_sensingmedia_output_from_cache(candidate.sensingmedia_ulid,
                                                         candidate.latest_event_item,
                                                         reason,
                                                         current_sim_timestamp,
                                                         candidate.latest_event_sim_timestamp,
                                                         candidate.event_count))
            {
                cleared_count++;
                cache_context_clear_count++;
                continue;
            }
            missing_smd_count++;
            continue;
        }

        double lon = 0.0;
        double lat = 0.0;
        double hgt = 0.0;
        int ref = 0;
        m_pAgent->position(lon, lat, hgt, ref);
        if(clear_echo_sensingmedia_output(sensingmedia_modsig_id,
                                          smd,
                                          lat,
                                          lon,
                                          reason,
                                          current_sim_timestamp,
                                          candidate.latest_event_sim_timestamp,
                                          candidate.event_count))
        {
            cleared_count++;
        }
    }

    LAVIC_GAEA841_TRACE_STREAM << "[GAEA-841][ooda_remove] agent_ooda_remove_echo_cache_lookup"
              << " agent=" << id()
              << " source_sensor=" << source_sensor_id
              << " candidates=" << candidates.size()
              << " cleared=" << cleared_count
              << " suppressed=" << suppressed_count
              << " missing_smd=" << missing_smd_count
              << " cache_context=" << cache_context_clear_count
              << " cur_sim=" << current_sim_timestamp
              << std::endl;

    return cleared_count > 0 || suppressed_count > 0;
}

bool AgentDataDriver::clear_echo_sensingmedia_output(const ifldmd::SensingMediaIdType &sensingmedia_modsig_id,
                                                     ifldmd::InstSensingMedia *smd,
                                                     const double &lat,
                                                     const double &lon,
                                                     const QString &reason,
                                                     const double &current_sim_timestamp,
                                                     const double &latest_event_sim_timestamp,
                                                     const size_t &event_count)
{
    if(!m_pTransTool || smd == nullptr)
    {
        return false;
    }

    if(!runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT() ||
       ifldmd::WAVE_PTY_USAGE_ECHOSENSE != smd->usage_type())
    {
        return false;
    }

    ifldmd::FieldMediaIndexType field_media_id = smd->get_field_media_id();
    ifldmd::WAVE_PTY_USAGE_TYPE sensingmedia_usage_type = smd->usage_type();
    ifldmd::SensingMediaIdType sensingmedia_instagentid_map_ulid = smd->sensingmedia_ulid();
    ifldmd::InstSensingMediaSettingsBase *pInstSensingMediaSettingsBase = smd->settings();
    double sensor_direction_pitch = smd->get_sensor_direction_pitch();
    double sensor_direction_azimuth = smd->get_sensor_direction_azimuth();

    generate_echo_event_remove(sensingmedia_modsig_id, smd);

    HEXIDX_ARRAY emptyHexidxList;
    std::vector<transdata_param_seq_polygon> emptyPolygon;
    m_pTransTool->transmitSensorData(id(),
                                     sensingmedia_instagentid_map_ulid,
                                     field_media_id,
                                     sensingmedia_modsig_id,
                                     lat,
                                     lon,
                                     emptyHexidxList,
                                     emptyPolygon,
                                     sensor_direction_pitch,
                                     sensor_direction_azimuth,
                                     pInstSensingMediaSettingsBase,
                                     (uint8_t)sensingmedia_usage_type,
                                     1,
                                     smd);
    smd->set_old_sensingmedia_data(std::move(emptyHexidxList),
                                   std::move(emptyPolygon),
                                   std::move(sensor_direction_pitch),
                                   std::move(sensor_direction_azimuth));
    smd->set_last_speed(0.0);
    smd->set_update_timestamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());

    {
        QWriteLocker locker(&m_echosenseevent_mutex);
        m_suppressed_echosense_smds.insert(sensingmedia_instagentid_map_ulid);
    }

    LAVIC_GAEA841_TRACE_STREAM << "[GAEA-841][agentdatadriver] clear_echo_smd_output"
              << " reason=" << reason.toStdString()
              << " agent=" << id()
              << " smd=" << sensingmedia_instagentid_map_ulid
              << " modsig=" << sensingmedia_modsig_id
              << " source=runtime_smd"
              << " events=" << event_count
              << " latest_event_sim=" << latest_event_sim_timestamp
              << " cur_sim=" << current_sim_timestamp
              << std::endl;
    return true;
}

bool AgentDataDriver::clear_echo_sensingmedia_output_from_cache(const ifldmd::SensingMediaIdType &sensingmedia_instagentid_map_ulid,
                                                                const BaseDataDriver::tagEventItem &eventItem,
                                                                const QString &reason,
                                                                const double &current_sim_timestamp,
                                                                const double &latest_event_sim_timestamp,
                                                                const size_t &event_count)
{
    if(!m_pAgent || !m_pTransTool ||
       !runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT() ||
       eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_usage != ifldmd::WAVE_PTY_USAGE_ECHOSENSE)
    {
        return false;
    }

    transdata_sensorposinfo _transdata_sensorposinfo = eventItem.m_eventinfo.m_sensorproprety;
    _transdata_sensorposinfo.PARAM_source_sensingmediaid = sensingmedia_instagentid_map_ulid;
    _transdata_sensorposinfo.PARAM_wave_usage = ifldmd::WAVE_PTY_USAGE_ECHOSENSE;
    _transdata_sensorposinfo.PARAM_wave_silent_time_gap = m_running_slient_time_gap;
#ifdef TRANS_INDEX_TIMESTAMP
    _transdata_sensorposinfo.PARAM_sensor_pack_index = 0;
    _transdata_sensorposinfo.PARAM_timestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    _transdata_sensorposinfo.PARAM_sim_timestamp = geactorhub::ConfigManager::getInstance().sim_timestamp()*LON_LAT_ACCURACY;
#endif

    double lon = 0.0;
    double lat = 0.0;
    double hgt = 0.0;
    int ref = 0;
    m_pAgent->position(lon, lat, hgt, ref);

    const size_t remove_event_count = generate_echo_event_remove_from_cache(sensingmedia_instagentid_map_ulid,
                                                                            _transdata_sensorposinfo,
                                                                            echo_remove_extra_output_usage(eventItem));

    HEXIDX_ARRAY emptyHexidxList;
    std::vector<transdata_param_seq_polygon> emptyPolygon;
    m_pTransTool->transmitSensorData(id(),
                                     sensingmedia_instagentid_map_ulid,
                                     _transdata_sensorposinfo.PARAM_wave_field_media_id,
                                     _transdata_sensorposinfo.PARAM_wave_modsig_id,
                                     lat,
                                     lon,
                                     emptyHexidxList,
                                     emptyPolygon,
                                     _transdata_sensorposinfo.PARAM_wave_direction_pitch,
                                     _transdata_sensorposinfo.PARAM_wave_direction_azimuth,
                                     nullptr,
                                     (uint8_t)_transdata_sensorposinfo.PARAM_wave_usage,
                                     1,
                                     nullptr);

    {
        QWriteLocker locker(&m_echosenseevent_mutex);
        m_suppressed_echosense_smds.insert(sensingmedia_instagentid_map_ulid);
    }

    LAVIC_GAEA841_TRACE_STREAM << "[GAEA-841][agentdatadriver] clear_echo_smd_output"
              << " reason=" << reason.toStdString()
              << " agent=" << id()
              << " smd=" << sensingmedia_instagentid_map_ulid
              << " modsig=" << _transdata_sensorposinfo.PARAM_wave_modsig_id
              << " source=cache_context"
              << " events=" << event_count
              << " remove_events=" << remove_event_count
              << " latest_event_sim=" << latest_event_sim_timestamp
              << " cur_sim=" << current_sim_timestamp
              << std::endl;
    return true;
}

void AgentDataDriver::generate_echo_event_remove(const ifldmd::SensingMediaIdType& sensingmedia_modsig_id,
                                                 const ifldmd::InstSensingMedia *smd)
{
    generate_echo_event_remove(sensingmedia_modsig_id,
                               const_cast<ifldmd::InstSensingMedia*>(smd),
                               QStringLiteral("runtime"),
                               true,
                               true);
}

bool AgentDataDriver::generate_echo_event_remove(const ifldmd::SensingMediaIdType& sensingmedia_modsig_id,
                                                 ifldmd::InstSensingMedia *smd,
                                                 const QString& remove_path,
                                                 bool mark_removed_tombstone,
                                                 bool publish_field_clear)
{
    if(smd == nullptr)
    {
        append_lavic_ooda_chain_log(QStringLiteral("echo_remove_skip_no_smd"),
                                    QStringLiteral("driver_id=%1 modsig=%2")
                                        .arg(id())
                                        .arg(sensingmedia_modsig_id));
        return false;
    }

    if(!(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT() && (ifldmd::WAVE_PTY_USAGE_ECHOSENSE == smd->usage_type())))
    {
        append_lavic_ooda_chain_log(QStringLiteral("echo_remove_skip_mode_or_usage"),
                                    QStringLiteral("driver_id=%1 modsig=%2 usage=%3 direct_mode=%4")
                                        .arg(id())
                                        .arg(sensingmedia_modsig_id)
                                        .arg(static_cast<int>(smd->usage_type()))
                                        .arg(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT() ? 1 : 0));
    }

    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT() && (ifldmd::WAVE_PTY_USAGE_ECHOSENSE == smd->usage_type()))
    {
        ifldmd::FieldMediaIndexType sensingmedia_fidld_id = smd->get_field_media_id();
        ifldmd::WAVE_PTY_USAGE_TYPE sensingmedia_usage_type = smd->usage_type();
        ifldmd::SensingMediaIdType sensingmedia_instagentid_map_ulid = smd->sensingmedia_ulid();
        ifldmd::InstSensingMediaSettingsBase * pInstSensingMediaSettingsBase = smd->settings();

        //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        BaseDataDriver::tagEventItem eventItem{};
        eventItem.m_eventType = E_EVENT_MODE_NULL;
        bool found_echo_cache = false;
        E_EVENT_MODE cached_event_type = E_EVENT_MODE_NULL;
        bool inserted_removed_tombstone = false;
        const bool mark_removed_target_tombstone = !mark_removed_tombstone && remove_path == QStringLiteral("targetinfo");
        TYPE_ULID remove_target_entity_id = 0;
        bool inserted_removed_target_tombstone = false;
        std::vector<BaseDataDriver::tagEventItem> removeEventItems;
        {
            QWriteLocker locker(&m_echosenseevent_mutex);
            auto _echosenseevents_itor = m_echosenseevents.begin();
            while(_echosenseevents_itor != m_echosenseevents.end())
            {
                const EVENT_KEY_TYPE &echo_event_key = _echosenseevents_itor->first;
                if(echo_event_key.sensorid == id() && echo_event_key.sensingmediaid == sensingmedia_instagentid_map_ulid)
                {
                    found_echo_cache = true;
                    cached_event_type = _echosenseevents_itor->second.m_eventType;
                    eventItem = _echosenseevents_itor->second;
                    eventItem.m_eventType = E_EVENT_MODE_REMOVE;
                    removeEventItems.push_back(eventItem);
                    _echosenseevents_itor = m_echosenseevents.erase(_echosenseevents_itor);
                }
                else
                {
                    _echosenseevents_itor++;
                }
            }
            if(mark_removed_tombstone)
            {
                EchosenseRemoveTombstone remove_tombstone;
                remove_tombstone.observation_sim_time = event_observation_sim_time(eventItem);
                remove_tombstone.event_timestamp = eventItem.m_eventinfo.m_timestamp;
                auto removed_insert = m_removed_echosense_smds.insert(std::make_pair(sensingmedia_instagentid_map_ulid, remove_tombstone));
                inserted_removed_tombstone = removed_insert.second;
                if(!removed_insert.second)
                {
                    removed_insert.first->second = remove_tombstone;
                }
                m_removed_echosense_targets.erase(sensingmedia_instagentid_map_ulid);
            }
            if(mark_removed_target_tombstone && eventItem.m_eventType == E_EVENT_MODE_REMOVE)
            {
                remove_target_entity_id = eventItem.m_eventinfo.m_entityid;
                if(remove_target_entity_id != 0)
                {
                    EchosenseRemoveTombstone remove_tombstone;
                    remove_tombstone.observation_sim_time = event_observation_sim_time(eventItem);
                    remove_tombstone.event_timestamp = eventItem.m_eventinfo.m_timestamp;
                    auto& removed_targets = m_removed_echosense_targets[sensingmedia_instagentid_map_ulid];
                    auto removed_insert = removed_targets.insert(std::make_pair(remove_target_entity_id, remove_tombstone));
                    inserted_removed_target_tombstone = removed_insert.second;
                    if(!removed_insert.second)
                    {
                        removed_insert.first->second = remove_tombstone;
                    }
                }
            }
        }
        if(mark_removed_tombstone || publish_field_clear)
        {
            erase_pending_immediate_sensingmedia(sensingmedia_modsig_id);
        }
        append_lavic_ooda_chain_log(QStringLiteral("echo_remove_cache_lookup"),
                                    QStringLiteral("path=%1 driver_id=%2 source_smd=%3 modsig=%4 found=%5 cached_event_type=%6 output_event_type=%7 tombstone_enabled=%8 tombstone_inserted=%9 target_tombstone_enabled=%10 target_tombstone_inserted=%11 target=%12 remove_sim=%13 remove_timestamp=%14")
                                        .arg(remove_path)
                                        .arg(id())
                                        .arg(sensingmedia_instagentid_map_ulid)
                                        .arg(sensingmedia_modsig_id)
                                        .arg(found_echo_cache ? 1 : 0)
                                        .arg(static_cast<int>(cached_event_type))
                                        .arg(static_cast<int>(eventItem.m_eventType))
                                        .arg(mark_removed_tombstone ? 1 : 0)
                                        .arg(inserted_removed_tombstone ? 1 : 0)
                                        .arg(mark_removed_target_tombstone ? 1 : 0)
                                        .arg(inserted_removed_target_tombstone ? 1 : 0)
                                        .arg(remove_target_entity_id)
                                        .arg(event_observation_sim_time(eventItem))
                                        .arg(eventItem.m_eventinfo.m_timestamp));
        if(mark_removed_tombstone)
        {
            append_lavic_ooda_chain_log(QStringLiteral("echo_remove_smd_tombstone_mark"),
                                        QStringLiteral("path=%1 driver_id=%2 agent=%3 source_smd=%4 modsig=%5 inserted=%6 found_cache=%7 remove_sim=%8 remove_timestamp=%9 remove_event=[%10]")
                                            .arg(remove_path)
                                            .arg(id())
                                            .arg(m_pAgent->instagent_id())
                                            .arg(sensingmedia_instagentid_map_ulid)
                                            .arg(sensingmedia_modsig_id)
                                            .arg(inserted_removed_tombstone ? 1 : 0)
                                            .arg(found_echo_cache ? 1 : 0)
                                            .arg(event_observation_sim_time(eventItem))
                                            .arg(eventItem.m_eventinfo.m_timestamp)
                                            .arg(describe_event_item(eventItem)));
        }
        else
        {
            append_lavic_ooda_chain_log(QStringLiteral("echo_remove_smd_tombstone_skip"),
                                        QStringLiteral("path=%1 reason=mark_disabled driver_id=%2 agent=%3 source_smd=%4 modsig=%5 found_cache=%6 remove_sim=%7 remove_timestamp=%8 remove_event=[%9]")
                                            .arg(remove_path)
                                            .arg(id())
                                            .arg(m_pAgent->instagent_id())
                                            .arg(sensingmedia_instagentid_map_ulid)
                                            .arg(sensingmedia_modsig_id)
                                            .arg(found_echo_cache ? 1 : 0)
                                            .arg(event_observation_sim_time(eventItem))
                                            .arg(eventItem.m_eventinfo.m_timestamp)
                                            .arg(describe_event_item(eventItem)));
            if(mark_removed_target_tombstone && remove_target_entity_id != 0)
            {
                append_lavic_ooda_chain_log(QStringLiteral("echo_remove_target_tombstone_mark"),
                                            QStringLiteral("path=%1 driver_id=%2 agent=%3 source_smd=%4 target=%5 modsig=%6 inserted=%7 found_cache=%8 remove_sim=%9 remove_timestamp=%10 remove_event=[%11]")
                                                .arg(remove_path)
                                                .arg(id())
                                                .arg(m_pAgent->instagent_id())
                                                .arg(sensingmedia_instagentid_map_ulid)
                                                .arg(remove_target_entity_id)
                                                .arg(sensingmedia_modsig_id)
                                                .arg(inserted_removed_target_tombstone ? 1 : 0)
                                                .arg(found_echo_cache ? 1 : 0)
                                                .arg(event_observation_sim_time(eventItem))
                                                .arg(eventItem.m_eventinfo.m_timestamp)
                                                .arg(describe_event_item(eventItem)));
            }
            else if(mark_removed_target_tombstone)
            {
                append_lavic_ooda_chain_log(QStringLiteral("echo_remove_target_tombstone_skip"),
                                            QStringLiteral("path=%1 reason=%2 driver_id=%3 agent=%4 source_smd=%5 modsig=%6 found_cache=%7 remove_event_type=%8 remove_event=[%9]")
                                                .arg(remove_path)
                                                .arg(eventItem.m_eventType == E_EVENT_MODE_REMOVE ? QStringLiteral("missing_target") : QStringLiteral("missing_remove_event"))
                                                .arg(id())
                                                .arg(m_pAgent->instagent_id())
                                                .arg(sensingmedia_instagentid_map_ulid)
                                                .arg(sensingmedia_modsig_id)
                                                .arg(found_echo_cache ? 1 : 0)
                                                .arg(static_cast<int>(eventItem.m_eventType))
                                                .arg(describe_event_item(eventItem)));
            }
        }
        const bool repeated_removed_tombstone_without_cache =
            publish_field_clear
            && !found_echo_cache
            && ((mark_removed_tombstone && !inserted_removed_tombstone)
                || (mark_removed_target_tombstone && !inserted_removed_target_tombstone));
        if(repeated_removed_tombstone_without_cache)
        {
            double old_pitch = 0.0;
            double old_azimuth = 0.0;
            smd->set_old_sensingmedia_data(HEXIDX_ARRAY(),
                                           std::vector<transdata_param_seq_polygon>(),
                                           std::move(old_pitch),
                                           std::move(old_azimuth));
            smd->set_last_speed(0.0);
            smd->set_update_timestamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
            const int workingmode_before_sleep = static_cast<int>(smd->workingmode());
            smd->set_workingmode(ifldmd::FMD_WKMD____SLEEP___);
            smd->set_valid(false);
            append_lavic_ooda_chain_log(QStringLiteral("echo_field_clear_skip"),
                                        QStringLiteral("path=%1 reason=removed_tombstone_already_seen driver_id=%2 agent=%3 source_smd=%4 modsig=%5 workingmode_before=%6 workingmode_after=%7 valid=%8")
                                            .arg(remove_path)
                                            .arg(id())
                                            .arg(m_pAgent->instagent_id())
                                            .arg(sensingmedia_instagentid_map_ulid)
                                            .arg(sensingmedia_modsig_id)
                                            .arg(workingmode_before_sleep)
                                            .arg(static_cast<int>(smd->workingmode()))
                                            .arg(smd->is_valid() ? 1 : 0));
            return false;
        }
        bool emitted_remove_event = false;
        int cleared_generated_echo_fields = 0;
        if(!removeEventItems.empty())
        {
            LAVIC_GAEA841_TRACE_STREAM << "[GAEA-841][agentdatadriver] generate_echo_event_remove"
                      << " agent=" << id()
                      << " smd=" << sensingmedia_instagentid_map_ulid
                      << " modsig=" << sensingmedia_modsig_id
                      << " count=" << removeEventItems.size()
                      << std::endl;
            transdata_sensorposinfo _transdata_sensorposinfo;
#ifdef TRANS_INDEX_TIMESTAMP
            _transdata_sensorposinfo.PARAM_sensor_pack_index = 0;
            _transdata_sensorposinfo.PARAM_timestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
            _transdata_sensorposinfo.PARAM_sim_timestamp = geactorhub::ConfigManager::getInstance().sim_timestamp()*LON_LAT_ACCURACY;
#endif
            _transdata_sensorposinfo.PARAM_source_sensingmediaid = sensingmedia_instagentid_map_ulid;
            _transdata_sensorposinfo.PARAM_wave_silent_time_gap = m_running_slient_time_gap;
            _transdata_sensorposinfo.PARAM_wave_field_media_id = sensingmedia_fidld_id;
            _transdata_sensorposinfo.PARAM_wave_modsig_id = sensingmedia_modsig_id;
            _transdata_sensorposinfo.PARAM_wave_usage = (uint8_t)sensingmedia_usage_type;
            _transdata_sensorposinfo.PARAM_wave_direction_pitch = 0;
            _transdata_sensorposinfo.PARAM_wave_direction_azimuth = 0;

            if(pInstSensingMediaSettingsBase)
            {
                _transdata_sensorposinfo.PARAM_elecmag_wave_properties = pInstSensingMediaSettingsBase->get_emgwpty();
                _transdata_sensorposinfo.PARAM_sound_wave_properties = pInstSensingMediaSettingsBase->get_sndwpty();
                _transdata_sensorposinfo.PARAM_wave_freq_mean_sgnfcnt = pInstSensingMediaSettingsBase->get_wave_freq_mean_sgnfcnt()*1000;
                _transdata_sensorposinfo.PARAM_wave_freq_std_dvtn_sgnfcnt = pInstSensingMediaSettingsBase->get_wave_freq_std_dvtn_sgnfcnt()*1000;
                _transdata_sensorposinfo.PARAM_wave_freq_distbtn = pInstSensingMediaSettingsBase->get_wave_freq_distbtn();
                _transdata_sensorposinfo.PARAM_wave_frequency_scale = pInstSensingMediaSettingsBase->get_wave_frequency_scale();
                _transdata_sensorposinfo.PARAM_wave_power_in_watts = pInstSensingMediaSettingsBase->get_pwr_watts();
                _transdata_sensorposinfo.PARAM_wave_propagation_model = pInstSensingMediaSettingsBase->get_ppgt_mdl();
                _transdata_sensorposinfo.PARAM_wave_gaingraph = pInstSensingMediaSettingsBase->get_wave_gaingraph();
                _transdata_sensorposinfo.PARAM_wave_snd_rcv = pInstSensingMediaSettingsBase->get_sndrcv();
                _transdata_sensorposinfo.PARAM_wave_direction_radius = pInstSensingMediaSettingsBase->radius();
            }
            else
            {
                _transdata_sensorposinfo.PARAM_elecmag_wave_properties = 0;
                _transdata_sensorposinfo.PARAM_sound_wave_properties = 0;
                _transdata_sensorposinfo.PARAM_wave_freq_mean_sgnfcnt = 0;
                _transdata_sensorposinfo.PARAM_wave_freq_std_dvtn_sgnfcnt = 0;
                _transdata_sensorposinfo.PARAM_wave_freq_distbtn = 0;
                _transdata_sensorposinfo.PARAM_wave_frequency_scale = 0;
                _transdata_sensorposinfo.PARAM_wave_power_in_watts = 0;
                _transdata_sensorposinfo.PARAM_wave_propagation_model = 0;
                _transdata_sensorposinfo.PARAM_wave_gaingraph = 0;
                _transdata_sensorposinfo.PARAM_wave_snd_rcv = 0;
                _transdata_sensorposinfo.PARAM_wave_direction_radius = 0;
            }
            //直接依靠 感知域事件 生成 回波事件
            for(auto &removeEventItem : removeEventItems)
            {
                generate_echo_event_dy_event(removeEventItem, _transdata_sensorposinfo);
                emitted_remove_event = true;
                cleared_generated_echo_fields +=
                    clear_associated_echo_generated_sensingmedia(removeEventItem,
                                                                 sensingmedia_instagentid_map_ulid,
                                                                 sensingmedia_modsig_id,
                                                                 remove_path);
            }
        }

        if(m_pTransTool && publish_field_clear)
        {
            HEXIDX_ARRAY empty_hex;
            std::vector<transdata_param_seq_polygon> empty_polygon;
            double empty_pitch = 0.0;
            double empty_azimuth = 0.0;
            m_pTransTool->transmitSensorData(id(),
                                             sensingmedia_instagentid_map_ulid,
                                             sensingmedia_fidld_id,
                                             sensingmedia_modsig_id,
                                             0,
                                             0,
                                             empty_hex,
                                             empty_polygon,
                                             empty_pitch,
                                             empty_azimuth,
                                             pInstSensingMediaSettingsBase,
                                             (uint8_t)sensingmedia_usage_type,
                                             1,
                                             smd);
            append_lavic_ooda_chain_log(QStringLiteral("echo_field_clear_publish"),
                                        QStringLiteral("path=%1 driver_id=%2 agent=%3 source_smd=%4 modsig=%5 emitted_remove_event=%6 cleared_generated_echo_fields=%7")
                                            .arg(remove_path)
                                            .arg(id())
                                            .arg(m_pAgent->instagent_id())
                                            .arg(sensingmedia_instagentid_map_ulid)
                                            .arg(sensingmedia_modsig_id)
                                            .arg(emitted_remove_event ? 1 : 0)
                                            .arg(cleared_generated_echo_fields));

            double old_pitch = 0.0;
            double old_azimuth = 0.0;
            smd->set_old_sensingmedia_data(HEXIDX_ARRAY(),
                                           std::vector<transdata_param_seq_polygon>(),
                                           std::move(old_pitch),
                                           std::move(old_azimuth));
            smd->set_last_speed(0.0);
            smd->set_update_timestamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
            const int workingmode_before_sleep = static_cast<int>(smd->workingmode());
            smd->set_workingmode(ifldmd::FMD_WKMD____SLEEP___);
            smd->set_valid(false);
            append_lavic_ooda_chain_log(QStringLiteral("echo_field_smd_slept_after_remove"),
                                        QStringLiteral("path=%1 driver_id=%2 agent=%3 source_smd=%4 modsig=%5 workingmode_before=%6 workingmode_after=%7 valid=%8 emitted_remove_event=%9 cleared_generated_echo_fields=%10")
                                            .arg(remove_path)
                                            .arg(id())
                                            .arg(m_pAgent->instagent_id())
                                            .arg(sensingmedia_instagentid_map_ulid)
                                            .arg(sensingmedia_modsig_id)
                                            .arg(workingmode_before_sleep)
                                            .arg(static_cast<int>(smd->workingmode()))
                                            .arg(smd->is_valid() ? 1 : 0)
                                            .arg(emitted_remove_event ? 1 : 0)
                                            .arg(cleared_generated_echo_fields));
        }
        else if(!publish_field_clear)
        {
            append_lavic_ooda_chain_log(QStringLiteral("echo_field_clear_skip"),
                                        QStringLiteral("path=%1 reason=field_clear_disabled driver_id=%2 agent=%3 source_smd=%4 modsig=%5 emitted_remove_event=%6 cleared_generated_echo_fields=%7")
                                            .arg(remove_path)
                                            .arg(id())
                                            .arg(m_pAgent->instagent_id())
                                            .arg(sensingmedia_instagentid_map_ulid)
                                            .arg(sensingmedia_modsig_id)
                                            .arg(emitted_remove_event ? 1 : 0)
                                            .arg(cleared_generated_echo_fields));
        }
        return emitted_remove_event;
        //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    }
    return false;
}

size_t AgentDataDriver::generate_echo_event_remove_from_cache(const ifldmd::SensingMediaIdType &sensingmedia_instagentid_map_ulid,
                                                              const transdata_sensorposinfo &_transdata_sensorposinfo,
                                                              const quint8 &extra_output_usage)
{
    std::vector<BaseDataDriver::tagEventItem> removeEventItems;
    {
        QWriteLocker locker(&m_echosenseevent_mutex);
        auto _echosenseevents_itor = m_echosenseevents.begin();
        while(_echosenseevents_itor != m_echosenseevents.end())
        {
            const EVENT_KEY_TYPE &echo_event_key = _echosenseevents_itor->first;
            if(echo_event_key.sensorid == id() && echo_event_key.sensingmediaid == sensingmedia_instagentid_map_ulid)
            {
                BaseDataDriver::tagEventItem eventItem = _echosenseevents_itor->second;
                eventItem.m_eventType = E_EVENT_MODE_REMOVE;
                removeEventItems.push_back(std::move(eventItem));
                _echosenseevents_itor = m_echosenseevents.erase(_echosenseevents_itor);
            }
            else
            {
                _echosenseevents_itor++;
            }
        }
    }

    if(!removeEventItems.empty())
    {
        LAVIC_GAEA841_TRACE_STREAM << "[GAEA-841][agentdatadriver] generate_echo_event_remove"
                  << " agent=" << id()
                  << " smd=" << sensingmedia_instagentid_map_ulid
                  << " modsig=" << _transdata_sensorposinfo.PARAM_wave_modsig_id
                  << " source=cache_context"
                  << " count=" << removeEventItems.size()
                  << std::endl;
        for(const auto &removeEventItem : removeEventItems)
        {
            generate_echo_event_dy_event(removeEventItem, _transdata_sensorposinfo);
            generate_echo_event_remove_for_extra_usage(removeEventItem,
                                                       _transdata_sensorposinfo,
                                                       extra_output_usage,
                                                       "cache_context");
        }
    }
    return removeEventItems.size();
}

void AgentDataDriver::generate_echo_event_dy_event(const BaseDataDriver::tagEventItem &eventItem, const transdata_sensorposinfo &_transdata_sensorposinfo)
{
    if(is_same_iff_event(eventItem))
    {
        append_lavic_ooda_chain_log(QStringLiteral("echo_event_skip_friendly"),
                                    QStringLiteral("driver_id=%1 source_smd=%2 modsig=%3 event=[%4]")
                                        .arg(id())
                                        .arg(_transdata_sensorposinfo.PARAM_source_sensingmediaid)
                                        .arg(_transdata_sensorposinfo.PARAM_wave_modsig_id)
                                        .arg(describe_event_item(eventItem)));
        return;
    }
    //直接依靠 感知域事件 生成 回波事件
    EVENT_INFO _eventinfo_new;

    _eventinfo_new.m_sensorid = id();
    _eventinfo_new.m_entityid = eventItem.m_eventinfo.m_sensorid;
    _eventinfo_new.m_sensingmediaid = _transdata_sensorposinfo.PARAM_source_sensingmediaid;
    _eventinfo_new.m_sensorposinfo = eventItem.m_eventinfo.m_entityposinfo;
    _eventinfo_new.m_entityposinfo = eventItem.m_eventinfo.m_sensorposinfo;
    _eventinfo_new.m_sensorproprety = _transdata_sensorposinfo;
    _eventinfo_new.m_entityisSensorProprety = true;
    _eventinfo_new.m_entityproprety = eventItem.m_eventinfo.m_sensorproprety;
    _eventinfo_new.m_distance = eventItem.m_eventinfo.m_distance;
    _eventinfo_new.m_timestamp = eventItem.m_eventinfo.m_timestamp;

    int struct_size = sizeof(transeventlistdatasimple);

    std::vector<BYTE> buffer;
    size_t userPayloadSize = struct_size + sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(UINT32);
    buffer.resize(userPayloadSize);

    E_CHANNEL_TRANSMITDATA_TYPE channelTransmitDataType = E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_EVENT_ARRAY;
    BYTE *pDstData = static_cast<BYTE*>(buffer.data());
    memcpy(pDstData, &channelTransmitDataType, sizeof(E_CHANNEL_TRANSMITDATA_TYPE));
    memcpy(pDstData + sizeof(E_CHANNEL_TRANSMITDATA_TYPE), &struct_size, sizeof(UINT32));
    transeventlistdatasimple *pEventdata = reinterpret_cast<transeventlistdatasimple *>(pDstData + sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(UINT32));

    memset(pEventdata,0,struct_size);

    pEventdata->eventType = eventItem.m_eventType;
    pEventdata->event.eventType = eventItem.m_eventType;
    pEventdata->event.eventifo = std::move(_eventinfo_new);
    append_lavic_ooda_chain_log(QStringLiteral("echo_event_generate"),
                                QStringLiteral("driver_id=%1 new_sensor=%2 new_entity=%3 source_smd=%4 modsig=%5 event_type=%6 src_event=[%7]")
                                    .arg(id())
                                    .arg(pEventdata->event.eventifo.m_sensorid)
                                    .arg(pEventdata->event.eventifo.m_entityid)
                                    .arg(_transdata_sensorposinfo.PARAM_source_sensingmediaid)
                                    .arg(_transdata_sensorposinfo.PARAM_wave_modsig_id)
                                    .arg(static_cast<int>(eventItem.m_eventType))
                                    .arg(describe_event_item(eventItem)));

//    switch(eventItem.m_eventType)
//    {
//    case E_EVENT_MODE_ADD:
//    {
//        std::cout<<"generate echo add event\n";
//    }break;
//    case E_EVENT_MODE_REMOVE:
//    {
//        std::cout<<"generate echo remove event\n";
//    }break;
//    case E_EVENT_MODE_UPDATE:
//    {
//        std::cout<<"generate echo update event\n";
//    }break;
//    default:break;
//    }
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    geactorhub::DriverPool::getInstance().transmitDataCallback(pDstData, userPayloadSize);
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
}

void AgentDataDriver::clear_()
{
    if (!m_bAgentValid.load() || !m_pAgent) {
        return;
    }

    clear_agent_relation_info();
#if 1
    bool isHaveSensingMedia = false;
    auto smdlist = m_pAgent->sensingmedia_indexes();
    auto sensingmedia_indexes_itor = smdlist.begin();
    while(sensingmedia_indexes_itor != smdlist.end())
    {
        const ifldmd::SensingMediaIdType& sensingmedia_modsig_id = sensingmedia_indexes_itor->first;
        ifldmd::InstSensingMedia * smd = m_pAgent->sensingmedia_or_null(sensingmedia_modsig_id);
        if(smd /*&& smd->workingmode() != ifldmd::FMD_WKMD____SLEEP___*/)
        {
            ifldmd::FieldMediaIndexType sensingmedia_fidld_id = smd->get_field_media_id();
            ifldmd::WAVE_PTY_USAGE_TYPE sensingmedia_usage_type = smd->usage_type();
            ifldmd::SensingMediaIdType sensingmedia_instagentid_map_ulid = smd->sensingmedia_ulid();
            if(smd->is_valid())
            {
                auto hexlist = smd->h3indexlist();
                auto polygon = smd->polygon();
                bool bDeal = false;
                if(!hexlist.empty() && !polygon.empty())
                {
                    bDeal = true;
                }
                if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT() && (ifldmd::WAVE_PTY_USAGE_ECHOSENSE == smd->usage_type()))
                {
                    //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                    generate_echo_event_remove(sensingmedia_modsig_id,
                                               smd,
                                               QStringLiteral("clear_agent"),
                                               true,
                                               true);
                    //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                    if(!polygon.empty())
                    {
                        bDeal = true;
                    }
                }
                if(bDeal)
                {
                    if(smd->is_need_update(HEXIDX_ARRAY()))
                    {
                        HEXIDX_ARRAY _lstHexidxlist;
                        std::vector<transdata_param_seq_polygon> _lstpolygon;
                        double _lstsensor_direction_pitch = 0;
                        double _lstsensor_direction_azimuth = 0;
                        smd->get_old_sensingmedia_data(_lstHexidxlist, _lstpolygon,_lstsensor_direction_pitch,_lstsensor_direction_azimuth);
                        m_pTransTool->transmitSensorData(id(),
                                                         sensingmedia_instagentid_map_ulid,
                                                         sensingmedia_fidld_id,
                                                         sensingmedia_modsig_id,
                                                         0,
                                                         0,
                                                         _lstHexidxlist,
                                                         _lstpolygon,
                                                         _lstsensor_direction_pitch,
                                                         _lstsensor_direction_azimuth,
                                                         smd->settings(),
                                                         (uint8_t)sensingmedia_usage_type,
                                                         1,
                                                         smd);
                    }
                    //传输场信息
                    double sensor_direction_pitch_tmp = 0;
                    double sensor_direction_azimuth_tmp = 0;
                    m_pTransTool->transmitSensorData(id(),
                                                     sensingmedia_instagentid_map_ulid,
                                                     sensingmedia_fidld_id,
                                                     sensingmedia_modsig_id,
                                                     0,
                                                     0,
                                                     HEXIDX_ARRAY(),
                                                     std::vector<transdata_param_seq_polygon>(),
                                                     sensor_direction_pitch_tmp,
                                                     sensor_direction_azimuth_tmp,
                                                     smd->settings(),
                                                     sensingmedia_usage_type,
                                                     1,
                                                     smd);

                    isHaveSensingMedia =  true;
                }

                if(m_append_runningiteminfo_func_callback)
                {
                    m_append_runningiteminfo_func_callback(id(),sensingmedia_instagentid_map_ulid,sensingmedia_modsig_id,BaseDataDriver::E_ULID_TYPE_SENSINGMEDIA, this,false);
                }
                if(m_update_sensingmedia_func_callback)
                {
                    m_update_sensingmedia_func_callback(id(),sensingmedia_instagentid_map_ulid, smd, this->iffcode(), this->clusterCodesjsa(),false);
                }
                smd->set_valid(false);
            }
        }
        sensingmedia_indexes_itor++;
    }

#else

    bool isHaveSensingMedia = false;
    ifldmd::FieldMediaIndexTypes  fieldMediaList;
    {

        fieldMediaList = agent->fieldmedias_list();
    }
    if(!fieldMediaList.empty())
    {
        for(auto field_media_id : fieldMediaList)
        {
            ifldmd::InstFieldMedia* psensor = nullptr;
            {

                psensor = agent->fieldmedia_or_null(field_media_id);
            }
            if(psensor == nullptr)
            {
                continue;
            }
            auto sensingmedialist = psensor->getSensingMediaH3IndexList();

            auto sensingmedialistitor =  sensingmedialist.begin();
            while(sensingmedialistitor != sensingmedialist.end())
            {
                quint64 sensingmedia_instagentid_map_ulid = 0;
                quint64 sensingmedia_modsig_id = sensingmedialistitor->first;
                auto mapitor = std::find_if(m_sensingmedia_index_map.begin(),
                                            m_sensingmedia_index_map.end(),
                                            [&](const std::unordered_map<uint64_t, tagSensingMediaInfo>::value_type & vt){
                                                return  vt.second.m_sensingmediaid == sensingmedia_modsig_id;
                                            });
                if(mapitor != m_sensingmedia_index_map.end())
                {
                    if(mapitor->second.m_bValid)
                    {
                        sensingmedia_instagentid_map_ulid = mapitor->first;
                        if(!std::get<0>(sensingmedialistitor->second).empty() && !std::get<1>(sensingmedialistitor->second).empty())
                        {
                            //传输场信息
                            m_pTransTool->transmitSensorData(id(),sensingmedia_instagentid_map_ulid, field_media_id, sensingmedia_modsig_id, 0, 0, HEXIDX_ARRAY(), std::vector<transdata_param_seq_polygon>(), 0, 1);
                            isHaveSensingMedia =  true;
                        }
                    }
                }
                sensingmedialistitor++;
            }
        }
    }
#endif

#ifdef GENERATE_SAPCE
    if(isHaveSensingMedia)
    {
        TYPE_ULID space_id = 0x00;
        auto mapitor = std::find_if(m_space_index_map.begin(),
                                    m_space_index_map.end(),
                                    [&](const std::unordered_map<uint64_t, uint64_t>::value_type & vt){
                                        return  vt.first == id();
                                    });
        if(mapitor != m_space_index_map.end())
        {
            space_id = mapitor->second;
            m_pTransTool->transmitSpaceSensorData(id(), space_id,0,0, 0, 0, 0, 0, 0, 0, 0, false);
        }
    }
#endif
    if(!m_modelAbstracted.empty() && false)
    {
#ifdef SHOW_MODELABSTRACTED
        auto _modelAbstracted_itor = m_modelAbstracted.begin();
        while(_modelAbstracted_itor != m_modelAbstracted.end())
        {
            TYPE_ULID modelAbstracted_id = _modelAbstracted_itor->first;
            const tagmodelAbstracted& _modelAbstracted = _modelAbstracted_itor->second;
            if(!_modelAbstracted.abstProfileCarteXY.empty())
            {
                modelAbstractedInfo &_modelAbstractedInfo = m_modelAbstractedInfos.at(modelAbstracted_id);
                _modelAbstractedInfo.isNeedUpdate(m_pTransTool, HEXIDX_ARRAY(),id(),modelAbstracted_id, modelAbstracted_id, modelAbstracted_id, 0.0, 0.0, ifldmd::WAVE_PTY_USAGE_SPACEOVLP-1, 1);

                HEXIDX_ARRAY h3indexlist;
                std::vector<transdata_param_seq_polygon> _polygon;
                double _sensor_direction_pitch = 0.0;
                double _sensor_direction_azimuth = 0.0;
                m_pTransTool->transmitCarteXYSpaceSensorListData(id(), modelAbstracted_id,modelAbstracted_id,modelAbstracted_id,ifldmd::WAVE_PTY_USAGE_SPACEOVLP-1,std::vector<LAT_LNG>(),0, 0, 0, 0, 0, 0, 0, 0, true,h3indexlist,_polygon,_sensor_direction_pitch,_sensor_direction_azimuth);
            }
            if(!_modelAbstracted.abstProfileLonLat.empty())
            {
                m_pTransTool->transmitLatLngSpaceSensorListData(id(), modelAbstracted_id,modelAbstracted_id,modelAbstracted_id,ifldmd::WAVE_PTY_USAGE_SPACEOVLP-1,std::vector<std::vector<LAT_LNG> >(),0, 0, 0, 0, 0, 0, 0, 0, true);
            }
            _modelAbstracted_itor++;
        }
#endif
    }
    deal_sence_poi(0, 0, 0, 0, 0, 0, 0, 0, 0, true);


    E_ENTITY_PROPERTY entitytype = isHaveSensingMedia ? AGENT_ENTITY_PROPERTY_SENSOR : AGENT_ENTITY_PROPERTY_NORMAL;
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
    {
        int32_t runningtypeval;
        bool bok = false;
        switch (iagnt::InstagentScriptBase::get_script_version())
        {
        case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
        {
            double runningtypeval_d = 0.0;
            bok = m_pAgent->varpool()->get_var_data<double>("runningtype", runningtypeval_d);
            runningtypeval = runningtypeval_d;
        }
        break;
        case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
        {
            bok = m_pAgent->varpool()->get_var_data<int32_t>("runningtype", runningtypeval);
        }
        break;
        default:
            break;
        }
        if(bok)
        {
            if(runningtypeval == 1)
            {
                PROPERTY_SET_RESERVED(entitytype, AGENT_ENTITY_PROPERTY_RESERVED_TYPE1);
            }
            else if(runningtypeval == -1)
            {
                PROPERTY_SET_RESERVED(entitytype, AGENT_ENTITY_PROPERTY_RESERVED_TYPE2);
            }
        }
    }
    m_pTransTool->transmitEntityPosAttData(m_pAgent, id(),m_agentKeyword, m_agentEntityId, 0, 0, 0, 0, 0, 0, 0, 0, 0.0, 0.0,0.0, 0.0,entitytype,true, (m_pAgent->mounting_parent() == nullptr ? false : true));


    geactorhub::DriverPool::getInstance().agent_state_update(id(), QString(), QString(), QJsonObject(),QJsonObject(), false);
    /// \brief mapitor
    //清理已经无效的感知域
    clearInvalidSensingMedia();

}

void AgentDataDriver::clear_sensingmedia()
{
    auto smdlist = m_pAgent->sensingmedia_indexes();
    auto sensingmedia_indexes_itor = smdlist.begin();
    while(sensingmedia_indexes_itor != smdlist.end())
    {
        const ifldmd::SensingMediaIdType& sensingmedia_modsig_id = sensingmedia_indexes_itor->first;
        ifldmd::InstSensingMedia * smd = m_pAgent->sensingmedia_or_null(sensingmedia_modsig_id);
        if(smd /*&& smd->workingmode() != ifldmd::FMD_WKMD____SLEEP___*/)
        {
            ifldmd::FieldMediaIndexType sensingmedia_fidld_id = smd->get_field_media_id();
            ifldmd::WAVE_PTY_USAGE_TYPE sensingmedia_usage_type = smd->usage_type();
            ifldmd::SensingMediaIdType sensingmedia_instagentid_map_ulid = smd->sensingmedia_ulid();
            if(smd->is_valid())
            {
                auto hexlist = smd->h3indexlist();
                auto polygon = smd->polygon();
                bool bDeal = false;
                if(!hexlist.empty() && !polygon.empty())
                {
                    bDeal = true;
                }
                if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT() && (ifldmd::WAVE_PTY_USAGE_ECHOSENSE == smd->usage_type()))
                {
                    //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                    generate_echo_event_remove(sensingmedia_modsig_id,
                                               smd,
                                               QStringLiteral("clear_sensingmedia"),
                                               true,
                                               true);
                    //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                    if(!polygon.empty())
                    {
                        bDeal = true;
                    }
                }

                if(bDeal)
                {
                    if(smd->is_need_update(HEXIDX_ARRAY()))
                    {
                        HEXIDX_ARRAY _lstHexidxlist;
                        std::vector<transdata_param_seq_polygon> _lstpolygon;
                        double _lstsensor_direction_pitch = 0;
                        double _lstsensor_direction_azimuth = 0;
                        smd->get_old_sensingmedia_data(_lstHexidxlist, _lstpolygon,_lstsensor_direction_pitch,_lstsensor_direction_azimuth);
                        m_pTransTool->transmitSensorData(id(),
                                                         sensingmedia_instagentid_map_ulid,
                                                         sensingmedia_fidld_id,
                                                         sensingmedia_modsig_id,
                                                         0,
                                                         0,
                                                         _lstHexidxlist,
                                                         _lstpolygon,
                                                         _lstsensor_direction_pitch,
                                                         _lstsensor_direction_azimuth,
                                                         smd->settings(),
                                                         (uint8_t)sensingmedia_usage_type,
                                                         1,
                                                         smd);
                    }
                    //传输场信息
                    double sensor_direction_pitch_tmp = 0;
                    double sensor_direction_azimuth_tmp = 0;
                    m_pTransTool->transmitSensorData(id(),
                                                     sensingmedia_instagentid_map_ulid,
                                                     sensingmedia_fidld_id,
                                                     sensingmedia_modsig_id,
                                                     0,
                                                     0,
                                                     HEXIDX_ARRAY(),
                                                     std::vector<transdata_param_seq_polygon>(),
                                                     sensor_direction_pitch_tmp,
                                                     sensor_direction_azimuth_tmp,
                                                     smd->settings(),
                                                     sensingmedia_usage_type,
                                                     1,
                                                     smd);
                }


                if(m_append_runningiteminfo_func_callback)
                {
                    m_append_runningiteminfo_func_callback(id(),sensingmedia_instagentid_map_ulid,sensingmedia_modsig_id,BaseDataDriver::E_ULID_TYPE_SENSINGMEDIA, this,false);
                }
                smd->set_valid(false);
            }
        }
        sensingmedia_indexes_itor++;
    }

//    if(!m_modelAbstracted.empty())
//    {
//#ifdef SHOW_MODELABSTRACTED
//        auto _modelAbstracted_itor = m_modelAbstracted.begin();
//        while(_modelAbstracted_itor != m_modelAbstracted.end())
//        {
//            TYPE_ULID modelAbstracted_id = _modelAbstracted_itor->first;
//            const tagmodelAbstracted& _modelAbstracted = _modelAbstracted_itor->second;
//            if(!_modelAbstracted.abstProfileCarteXY.empty())
//            {
//                modelAbstractedInfo &_modelAbstractedInfo = m_modelAbstractedInfos.at(modelAbstracted_id);
//                _modelAbstractedInfo.isNeedUpdate(m_pTransTool, HEXIDX_ARRAY(),id(),modelAbstracted_id, modelAbstracted_id, modelAbstracted_id, 0.0, 0.0, ifldmd::WAVE_PTY_USAGE_SPACEOVLP-1, 1);

//                HEXIDX_ARRAY h3indexlist;
//                std::vector<transdata_param_seq_polygon> _polygon;
//                m_pTransTool->transmitCarteXYSpaceSensorListData(id(), modelAbstracted_id,modelAbstracted_id,modelAbstracted_id,ifldmd::WAVE_PTY_USAGE_SPACEOVLP-1,std::vector<LAT_LNG>(),0, 0, 0, 0, 0, 0, 0, 0, true,h3indexlist,_polygon);
//            }
//            if(!_modelAbstracted.abstProfileLonLat.empty())
//            {
//                m_pTransTool->transmitLatLngSpaceSensorListData(id(), modelAbstracted_id,modelAbstracted_id,modelAbstracted_id,ifldmd::WAVE_PTY_USAGE_SPACEOVLP-1,std::vector<std::vector<LAT_LNG> >(),0, 0, 0, 0, 0, 0, 0, 0, true);
//            }
//            _modelAbstracted_itor++;
//        }
//#endif
//    }

    //m_pTransTool->transmitEntityPosAttData(id(), m_agentEntityId, m_agentEntityLabel,id(), 0, 0, 0, 0, 0, 0, 0,AGENT_ENTITY_PROPERTY_NORMAL,true);
    /// \brief mapitor
    //清理已经无效的感知域
    clearInvalidSensingMedia();
}

void AgentDataDriver::collect_debug_ooda_info(iagnt::Instagent *agent)
{
//    return;
    bool battached = (agent->mounting_parent() == nullptr ? false : true);
    if(!agent || battached)
    {
        return;
    }

    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_DEBUG_INFO())
    {
        EASY_FUNCTION(profiler::colors::DarkRed)
        ::msg::DebugInfo::msg_Debug_Element_Array debug_info_elements;
        {

#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
            auto get_debug_info_double=[&agent, &debug_info_elements](const QString &statename){
                double dval = 0.0;
                agent->get_evaluator_double_val(statename, dval);

                ::msg::DebugInfo::msg_Debug_Element _msg_Trans_Element;
                _msg_Trans_Element.set_datatype(::msg::DebugInfo::E_DEBUG_DATATYPE_NUMBER);
                _msg_Trans_Element.set_dataname(statename.toStdString());
                _msg_Trans_Element.set_double_value(dval);
                *debug_info_elements.add_elements() = std::move(_msg_Trans_Element);
            };

            auto get_debug_info_string=[&agent, &debug_info_elements](const QString &statename){
                std::string sval = "";
                agent->get_evaluator_string_val(statename, sval);

                ::msg::DebugInfo::msg_Debug_Element _msg_Trans_Element;
                _msg_Trans_Element.set_datatype(::msg::DebugInfo::E_DEBUG_DATATYPE_STRING);
                _msg_Trans_Element.set_dataname(statename.toStdString());
                _msg_Trans_Element.set_string_value(std::move(sval));
                *debug_info_elements.add_elements() = std::move(_msg_Trans_Element);
            };


            iagnt::EvaluatorKeys keys;
            get_debug_info_double(keys.key_fbb_alon);
            get_debug_info_double(keys.key_fbb_alat);
            get_debug_info_double(keys.key_fbb_ahgt);
            get_debug_info_double(keys.key_fbb_abdist);
            get_debug_info_string(keys.key_fbb_aref);
            get_debug_info_double(keys.key_fbb_asimtime);
            get_debug_info_string(keys.key_fbb_aid);
            get_debug_info_string(keys.key_fbb_usage);
            get_debug_info_string(keys.key_fbb_modsig);
            get_debug_info_string(keys.key_fbb_field);

            get_debug_info_string(keys.key_fbb_poi_key);
            get_debug_info_string(keys.key_fbb_bid);

            get_debug_info_double(keys.key_fbb_blon);
            get_debug_info_double(keys.key_fbb_blat);
            get_debug_info_double(keys.key_fbb_bhgt);
            get_debug_info_string(keys.key_fbb_bref);
            get_debug_info_double(keys.key_fbb_bsimtime);

            get_debug_info_double(keys.key_fbb_event_type);
            get_debug_info_double(keys.key_fbb_event_timestamp);

            get_debug_info_string(keys.key_fbb_a_sensingid);

            get_debug_info_string(keys.key_fbb_self_id);
            get_debug_info_string(keys.key_fbb_self_iffcode);
            get_debug_info_string(keys.key_fbb_a_iffcode);
            get_debug_info_string(keys.key_fbb_b_iffcode);

            get_debug_info_double(keys.key_fbb_sensorulidType);
            get_debug_info_double(keys.key_fbb_entityulidType);
#else

            auto get_debug_info_double = [&agent, &debug_info_elements](const QString& statename,const double& dval) {
                //double dval = 0.0;
                //agent->get_evaluator_double_val(statename, dval);

                ::msg::DebugInfo::msg_Debug_Element _msg_Trans_Element;
                _msg_Trans_Element.set_datatype(::msg::DebugInfo::E_DEBUG_DATATYPE_NUMBER);
                _msg_Trans_Element.set_dataname(statename.toStdString());
                _msg_Trans_Element.set_double_value(dval);
                *debug_info_elements.add_elements() = std::move(_msg_Trans_Element);
            };

            auto get_debug_info_string = [&agent, &debug_info_elements](const QString& statename,const std::string& sval) {
   /*             std::string sval = "";
                agent->get_evaluator_string_val(statename, sval);*/

                ::msg::DebugInfo::msg_Debug_Element _msg_Trans_Element;
                _msg_Trans_Element.set_datatype(::msg::DebugInfo::E_DEBUG_DATATYPE_STRING);
                _msg_Trans_Element.set_dataname(statename.toStdString());
                _msg_Trans_Element.set_string_value(std::move(sval));
                *debug_info_elements.add_elements() = std::move(_msg_Trans_Element);
            };

            iagnt::EvaluatorKeys keys;
            get_debug_info_double(keys.key_fbb_alon, m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.get_alon());
            get_debug_info_double(keys.key_fbb_alat, m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.get_alat());
            get_debug_info_double(keys.key_fbb_ahgt, m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.get_ahgt());
            get_debug_info_double(keys.key_fbb_abdist, m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.get_abdist());
            get_debug_info_string(keys.key_fbb_aref, std::to_string(m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.get_aref()));
            get_debug_info_double(keys.key_fbb_asimtime, m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.get_asimtime());
            get_debug_info_string(keys.key_fbb_aid, std::to_string(m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.get_aid()));
            get_debug_info_string(keys.key_fbb_usage, std::to_string(m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.get_usage()));
            get_debug_info_string(keys.key_fbb_modsig, std::to_string(m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.get_modsig()));
            get_debug_info_string(keys.key_fbb_field, std::to_string(m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.get_field()));

            get_debug_info_string(keys.key_fbb_poi_key, m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.get_poi_key());
            get_debug_info_string(keys.key_fbb_bid, std::to_string(m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.get_bid()));

            get_debug_info_double(keys.key_fbb_blon, m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.get_blon());
            get_debug_info_double(keys.key_fbb_blat, m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.get_blat());
            get_debug_info_double(keys.key_fbb_bhgt, m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.get_bhgt());
            get_debug_info_string(keys.key_fbb_bref, std::to_string(m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.get_bref()));
            get_debug_info_double(keys.key_fbb_bsimtime, m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.get_bsimtime());

            get_debug_info_double(keys.key_fbb_event_type, m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.get_event_type());
            get_debug_info_double(keys.key_fbb_event_timestamp, m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.get_event_timestamp());

            get_debug_info_string(keys.key_fbb_a_sensingid, std::to_string(m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.get_a_sensingid()));

            get_debug_info_string(keys.key_fbb_self_id, std::to_string(m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.get_self_id()));
            get_debug_info_string(keys.key_fbb_self_iffcode, m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.get_self_iffcode());
            get_debug_info_string(keys.key_fbb_a_iffcode, m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.get_a_iffcode());
            get_debug_info_string(keys.key_fbb_b_iffcode, m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.get_b_iffcode());

            get_debug_info_double(keys.key_fbb_sensorulidType, m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.get_sensorulidType());
            get_debug_info_double(keys.key_fbb_entityulidType, m_pAgentHandleProcessor->get_pAgentHandle()->m_Event.get_entityulidType());

#endif
        }
        static std::atomic<uint64_t> _info_index = 1;
        debug_info_elements.set_infoindex(_info_index++);
        geactorhub::DriverPool::getInstance().append_debug_var(::msg::DebugInfo::E_DEBUG_MESSAGECODE_INTERNAL_VAR,agent->instagent_id(), std::move(debug_info_elements));
    }
}

void AgentDataDriver::deal_agent_sensingmeida_info(const UINT64 &agentId, const UINT64 &sensingmediaId,const INT32& requestRes)
{
    if(m_pAgent == nullptr)
    {
        return;
    }
    ifldmd::InstSensingMedia * smd =  getSensingMedia(sensingmediaId);

    if(smd /*&& smd->workingmode() != ifldmd::FMD_WKMD____SLEEP___*/)
    {
        ifldmd::WAVE_PTY_USAGE_TYPE sensingmedia_usage_type = smd->usage_type();
        if(smd->is_valid())
        {
            int generate_res = smd->res();
            if(requestRes == 0 || requestRes < -1 || requestRes > 15)
            {
                generate_res = generate_res + 2;
                generate_res = (std::min)(generate_res, 15);
            }
            else if(requestRes > 0 && requestRes <= 15)
            {
                generate_res = requestRes;
            }
            int res = generate_res;

            auto timecode = QDateTime::currentMSecsSinceEpoch();

            //////////////////////////////////////////////////////////////////////////////////////////////////
            //
            /* lat_lng list*/
            auto latlng_pts = smd->get_discrete_points_simple(requestRes);
            //////////////////////////////////////////////////////////////////////////////////////////////////

            auto sensor_location_params = smd->get_sensor_location_params();


            const double& sensor_parent_lon = std::get<0>(sensor_location_params);
            const double& sensor_parent_lat = std::get<1>(sensor_location_params);
            const double& sensor_parent_hgt = std::get<2>(sensor_location_params);
            const double& sensor_parent_ref = std::get<3>(sensor_location_params);
            const double& sensor_direction_pitch = std::get<4>(sensor_location_params);
            const double& sensor_direction_azimuth = std::get<5>(sensor_location_params);

            ifldmd::InstSensingMediaSettingsBase * pInstSensingMediaSettingsBase = smd->settings();
            auto pGainGraph = m_pAgent->get_gaingraph(sensingmediaId, pInstSensingMediaSettingsBase->get_wave_gaingraph());
            auto pFreqhopping = m_pAgent->get_freqhopping(sensingmediaId, pInstSensingMediaSettingsBase->get_wave_freq_distbtn());
            auto pPpropagator = m_pAgent->get_propagator(sensingmediaId, pInstSensingMediaSettingsBase->get_ppgt_mdl());

            auto pwr_watts0 = pInstSensingMediaSettingsBase->physics()->PARAM_pwr_watts;
            if(pFreqhopping)
            {

                auto frqspc = pFreqhopping->probe_frequency(timecode);
                auto frqncy = std::get<frqdst::FSI_FREQUENCY>(frqspc);

                //////////////////////////////////////////////////////////////////////////////////////////////////
                //to do
                const auto sensing_height = 100.0; // 暂时固化为100.0m
                for (auto lola : latlng_pts) {
                    auto azimuth = iagnt::InstagentUtilities::lonlat_azimuth(sensor_parent_lon,
                                                                             sensor_parent_lat,
                                                                             lola.lng,
                                                                             lola.lat);
                    auto pitch = iagnt::InstagentUtilities::lonlat_pitch(sensor_parent_lon,
                                                                         sensor_parent_lat,
                                                                         sensing_height,
                                                                         lola.lng,
                                                                         lola.lat,
                                                                         sensing_height
                                                                         );

                    if(pPpropagator && pGainGraph)
                    {
                        pPpropagator->setFrequency(frqncy);
                        pPpropagator->setTransmitterLocation(sensor_parent_lon,
                                                             sensor_parent_lat,
                                                             sensing_height);
                        pPpropagator->setReceiverLocation(lola.lng,
                                                          lola.lat,
                                                          sensing_height);
                        auto loss = -fabs(pPpropagator->get_loss_in_dB());

                        auto gain = pGainGraph->get_gain_in_db_by_pitch_and_azimuth_in_degrees(frqncy,
                                                                                               sensor_direction_azimuth,
                                                                                               sensor_direction_pitch,
                                                                                               azimuth,
                                                                                               pitch);

                        // 计算增益后功率
                        auto power_gained = pwr_watts0 * std::pow(10.0, -fabs(gain) / 10.0);

                        // 返回
                        // gain 增益，单位是dB
                        // loss 损失增益，单位是dB
                        // power_gained  损失后功率，单位是Watts
                    }
                }
            }
        }
    }
}

void AgentDataDriver::get_script_content(const QJsonObject& obj,std::vector<std::string>& validexpressions, bool& scriptActivated)
{
    QString scriptId = obj.value("scriptId").toString();
    if (scriptId.startsWith("ooda_"))
    {
        auto scriptIds = scriptId.split("_");
        if (scriptIds.size() == 2)
        {
            auto scriptId_ex = scriptIds.at(1).toULongLong();
            if (m_pAgentHandleProcessor)
            {
                VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE _eScriptType = VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE_OODA;

                auto pscript = m_pAgentHandleProcessor->get_pAgentScript()->getChaiScript(_eScriptType, scriptId_ex);
                if (pscript.has_value() && pscript.value())
                {
                    std::string validexpression = pscript.value()->expression();
                    scriptActivated = pscript.value()->script_activated();
                    QStringList val = QString::fromStdString(validexpression).split("\n");

                    validexpressions.reserve(val.size());
                    for (auto it : val)
                    {
                        validexpressions.push_back(it.toStdString());
                    }
                    std::cout << " get oodaScript_ " << id() << " " << scriptId_ex << " " << scriptActivated << " " << validexpression << std::endl;
                }
            }
        }
    }
    else if (scriptId.startsWith("action_"))
    {
        auto scriptIds = scriptId.split("_");
        if (scriptIds.size() == 2)
        {
            auto scriptId_ex = scriptIds.at(1).toULongLong();
            if (m_pAgentHandleProcessor)
            {
                VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE _eScriptType = VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE_ACTION;

                auto pscript = m_pAgentHandleProcessor->get_pAgentScript()->getChaiScript(_eScriptType, scriptId_ex);
                if (pscript.has_value() && pscript.value())
                {
                    std::string validexpression = pscript.value()->expression();
                    scriptActivated = pscript.value()->script_activated();
                    QStringList val = QString::fromStdString(validexpression).split("\n");

                    validexpressions.reserve(val.size());
                    for (auto it : val)
                    {
                        validexpressions.push_back(it.toStdString());
                    }
                    std::cout << " get actionScript_ " << id() << " " << scriptId_ex << " " << scriptActivated << " " << validexpression << std::endl;
                }
            }
        }
    }
    else if (scriptId.startsWith("exitingCriterions_"))
    {
        auto scriptIds = scriptId.split("_");
        if (scriptIds.size() == 2 && m_exitingCriterions)
        {
            auto criterionKeyword = scriptIds.at(1);
            QString validexpression;
            m_exitingCriterions->getCriterions(criterionKeyword, validexpression, scriptActivated);
            validexpressions.push_back(validexpression.toStdString());
            std::cout << " get exitingCriterions_ " << id() << " " << criterionKeyword.toStdString() << " " << scriptActivated << " " << validexpression.toStdString() << std::endl;
        }
    }
    else if (scriptId.startsWith("enteringCriterions_"))
    {
        auto scriptIds = scriptId.split("_");
        if (scriptIds.size() == 2 && m_enteringCriterions)
        {
            auto criterionKeyword = scriptIds.at(1);
            QString validexpression;
            m_enteringCriterions->getCriterions(criterionKeyword, validexpression, scriptActivated);
            validexpressions.push_back(validexpression.toStdString());
            std::cout << " get enteringCriterions_ " << id() << " " << criterionKeyword.toStdString() << " " << scriptActivated << " " << validexpression.toStdString() << std::endl;
        }
    }
}

void AgentDataDriver::deal_agent_update_script_content(const QJsonObject& obj)
{
    //UINT64 agentId = obj.value("agentId").toString().toULongLong();
    QString scriptId = obj.value("scriptId").toString();
    bool scriptActivated = obj.value("scriptActivated").toBool();
    auto scriptContent = obj.value("scriptContent").toArray();
    if (scriptId.startsWith("ooda_"))
    {
        auto scriptIds = scriptId.split("_");
        if (scriptIds.size() == 2)
        {
            auto scriptId_ex = scriptIds.at(1).toULongLong();

            if (m_pAgentHandleProcessor)
            {
                VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE _eScriptType = VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE_OODA;
                auto axnExpression_ = iagnt::InstagentCommon::json_array_to_stringlist(scriptContent);
                QString validexpression;
                if (!axnExpression_.empty())
                {
                    for (auto item : axnExpression_)
                    {
                        validexpression += item;
                        validexpression += "\n";
                    }
                }
                if (validexpression.isEmpty())
                {
                    scriptActivated = false;
                }
                std::cout << " update oodaScript_ "<< id() <<" " << scriptId_ex << " " << scriptActivated << " " << validexpression.toStdString() << std::endl;
                m_pAgentHandleProcessor->get_pAgentScript()->updateChaiScriptActived(_eScriptType, scriptId_ex, scriptActivated);
                m_pAgentHandleProcessor->get_pAgentScript()->updateChaiScriptExpression(_eScriptType, scriptId_ex, std::move(validexpression.toStdString()));
            }
        }

    }
    else if (scriptId.startsWith("action_"))
    {
        auto scriptIds = scriptId.split("_");
        if (scriptIds.size() == 2)
        {
            auto scriptId_ex = scriptIds.at(1).toULongLong();
            if (m_pAgentHandleProcessor)
            {
                VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE _eScriptType = VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE_ACTION;
                auto axnExpression_ = iagnt::InstagentCommon::json_array_to_stringlist(scriptContent);
                QString validexpression;
                if (!axnExpression_.empty())
                {
                    for (auto item : axnExpression_)
                    {
                        validexpression += item;
                        validexpression += "\n";
                    }
                }
                if (validexpression.isEmpty())
                {
                    scriptActivated = false;
                }
                std::cout << " update actionScript_ " << id() << " " << scriptId_ex << " " << scriptActivated << " " << validexpression.toStdString() << std::endl;
                m_pAgentHandleProcessor->get_pAgentScript()->updateChaiScriptActived(_eScriptType, scriptId_ex, scriptActivated);
                m_pAgentHandleProcessor->get_pAgentScript()->updateChaiScriptExpression(_eScriptType, scriptId_ex, std::move(validexpression.toStdString()));
            }
        }
    }
    else if (scriptId.startsWith("exitingCriterions_"))
    {
        auto scriptIds = scriptId.split("_");
        if (scriptIds.size() == 2 && m_exitingCriterions)
        {
            auto criterionKeyword = scriptIds.at(1);            

            QString validexpression;
            if (!scriptContent.empty())
            {
                validexpression = scriptContent.at(0).toString();
            }
            if (validexpression.isEmpty())
            {
                scriptActivated = false;
            }
            std::cout << " update exitingCriterions_ " << id() << " " << criterionKeyword.toStdString() << " " << scriptActivated << " " << validexpression.toStdString() << std::endl;
            m_exitingCriterions->updateCriterions(criterionKeyword, validexpression, scriptActivated);
        }
    }
    else if (scriptId.startsWith("enteringCriterions_"))
    {
        auto scriptIds = scriptId.split("_");
        if (scriptIds.size() == 2 && m_enteringCriterions)
        {
            auto criterionKeyword = scriptIds.at(1);
            QString validexpression;
            if (!scriptContent.empty())
            {
                validexpression = scriptContent.at(0).toString();
            }
            if (validexpression.isEmpty())
            {
                scriptActivated = false;
            }

            std::cout << " update enteringCriterions_ " << id() << " " << criterionKeyword.toStdString() <<" "<< scriptActivated << " " << validexpression.toStdString() << std::endl;
            m_enteringCriterions->updateCriterions(criterionKeyword, validexpression, scriptActivated);
        }
    }

    //else if (scriptId.startsWith("action_"))
    //{
    //}
}

ifldmd::InstSensingMedia *AgentDataDriver::getSensingMedia(const UINT64 &sensingmediaId)
{
    ifldmd::InstSensingMedia * smd =  nullptr;
#if 0
    smd = m_pAgent->sensingmedia_or_null(sensingmediaId);
#else
    auto smdlist = m_pAgent->sensingmedia_indexes();

    auto sensingmedia_indexes_itor1 = std::find_if(smdlist.begin(),
                                                   smdlist.end(),[&](const std::unordered_map<ifldmd::SensingMediaIdType, std::tuple<ifldmd::FieldMediaIndexType, QString, ifldmd::WAVE_PTY_USAGE_TYPE> >::value_type &vt){
                                                       const ifldmd::SensingMediaIdType& sensingmedia_modsig_idtmp = vt.first;
                                                       ifldmd::InstSensingMedia * psmd = m_pAgent->sensingmedia_or_null(sensingmedia_modsig_idtmp);
                                                       if(psmd /*&& psmd->workingmode() != ifldmd::FMD_WKMD____SLEEP___*/)
                                                       {
                                                           if(psmd->sensingmedia_ulid() == sensingmediaId)
                                                           {
                                                               smd = psmd;
                                                               return true;
                                                           }
                                                       }
                                                       return false;
                                                   });
    if(sensingmedia_indexes_itor1 == smdlist.end())
    {
        smd = nullptr;
    }
#endif
    return smd;
}

void AgentDataDriver::deal_sence_poi(const double& lon, const double& lat, const double &azimuth, int ref, double speed, double curdist, double sumdist, double fuel, double cost, bool bClear)
{
    QReadLocker poilocker(&m_pois_mutex);
    auto _pois_res_itor = m_res_pois.begin();
    while(_pois_res_itor != m_res_pois.end())
    {
        auto &poiResInfos = _pois_res_itor->second;
        for(auto poiResInfos_itor = poiResInfos.m_subreses.begin(); poiResInfos_itor != poiResInfos.m_subreses.end(); poiResInfos_itor++)
        {
            m_pTransTool->transmitEntityPosAttData_poi_res(poiResInfos_itor->first, poiResInfos_itor->second.pos.lat, poiResInfos_itor->second.pos.lng, 0, ref, 0, 0, 0,speed, 0, 0, AGENT_ENTITY_PROPERTY_SENSOR_RES,false);
        }
        _pois_res_itor++;
    }

    auto _pois_itor = m_pois.begin();
    while(_pois_itor != m_pois.end())
    {
        uint64_t poiid = _pois_itor->first;
        auto & geojson = _pois_itor->second;
        if(1 == geojson.poiFrame)
        {
            //传输实体信息
            if(bClear)
            {
                m_pTransTool->transmitEntityPosAttData(m_pAgent, poiid, m_agentKeyword, m_agentEntityId,poiid, 0, 0, 0, 0, 0, 0, 0, 0.0, 0.0, 0.0, 0.0, AGENT_ENTITY_PROPERTY_SPACE_ENITY,bClear,false);
            }
            else
            {
                LAT_LNG &item = geojson.centerpt;

                LAT_LNG pttmp;
                m_pTransTool->xy2lonlat(item.lng+3.5, item.lat, lon, lat, pttmp.lng, pttmp.lat);
                LAT_LNG poipos = m_pTransTool->rotatePoint(pttmp, LAT_LNG{lat,lon},270 - azimuth);
                m_pTransTool->transmitEntityPosAttData(m_pAgent, poiid, m_agentKeyword, m_agentEntityId, poipos.lat, poipos.lng, 0, ref, 0, 0, 0, speed, 0.0, 0.0, 0.0, 0.0, AGENT_ENTITY_PROPERTY_SPACE_ENITY,bClear,false);
            }
        }
        else
        {
            bool bDeal = false;
            if(!bClear)
            {
                if(geojson.bNeedUpdate)
                {
                    geojson.bNeedUpdate = false;
                    bDeal = true;
                }
            }
            else
            {
                bDeal = true;
            }

            if(bDeal)
            {
                switch (geojson.poitype)
                {
                case E_POITYPE_RES:
                {
                }
                break;
                default:
                {
                    if(!geojson.subItem.empty())
                    {
                        std::vector<transdata_param_seq_polygon> _polygon;
                        std::vector<LatLng> _polygon_latlng_rads;
                        auto subitem_itor = geojson.subItem.begin();
                        while(subitem_itor != geojson.subItem.end())
                        {
                            auto coordinates_itor = subitem_itor->coordinates.begin();
                            while(coordinates_itor != subitem_itor->coordinates.end())
                            {
                                const std::vector<LAT_LNG> pts = *coordinates_itor;
                                _polygon.reserve(_polygon.size()+pts.size());
                                _polygon_latlng_rads.reserve(_polygon_latlng_rads.size()+pts.size());
                                for(int i = 0;i < pts.size();i++)
                                {
                                    _polygon.push_back(transdata_param_seq_polygon{(LON_LAT_TYPE)(pts.at(i).lng * LON_LAT_ACCURACY), (LON_LAT_TYPE)(pts.at(i).lat * LON_LAT_ACCURACY),0,0});

                                    _polygon_latlng_rads.push_back(LatLng{LocationHelper::degreeToRadian(pts.at(i).lat ), LocationHelper::degreeToRadian(pts.at(i).lng )});
                                }
                                //data.insert(data.end(),pts.begin(),pts.end());

                                coordinates_itor++;
                            }
                            subitem_itor++;
                        }

                        HEXIDX_ARRAY hexidxslist;
                        int res = INDEX_MAPPING_RESOLUTION_AREA_POS;
                        if(!_polygon_latlng_rads.empty())
                        {
#ifdef USING_TARGET_RESOLUTION
                            LocationHelper::getPolygonResulutionIndex(hexidxslist, _polygon_latlng_rads, INDEX_MAPPING_RESOLUTION_AREA_POS);
#else
#if 1
                            res = LocationHelper::getPolygonRes(_polygon_latlng_rads);
                            LocationHelper::getPolygonResulutionIndex(hexidxslist, _polygon_latlng_rads, res);
#else
                            res = LocationHelper::getPolygonIndex(hexidxslist,_polygon_latlng_rads,INDEX_MAX_SIZE);
#endif
#endif
                        }

                        if(hexidxslist.empty())
                        {
                            std::unordered_map<H3INDEX, bool> _exist;
                            hexidxslist.reserve(_polygon_latlng_rads.size());
                            for (int i = 0; i < _polygon_latlng_rads.size(); i++)
                            {
                                auto &item = _polygon_latlng_rads.at(i);
                                H3INDEX h3index;
                                LocationHelper::getIndexInfo(h3index, item.lat, item.lng, res);
                                auto _exist_itor = _exist.find(h3index);
                                if(_exist_itor == _exist.end())
                                {
                                    hexidxslist.push_back(h3index);
                                }
                            }
                        }

                        std::cout << poiid << " " << poiid << " hexidxslist size:" << hexidxslist.size() <<" res "<<res<<" polygon size :"<<_polygon.size()<< "\n";
                        //传输场信息
                        double sensor_direction_pitch_tmp = 0;
                        double sensor_direction_azimuth_tmp = 0;
                        ifldmd::InstSensingMediaSettingsBase * pInstSensingMediaSettingsBase = nullptr;
                        m_pTransTool->transmitSensorData(poiid,
                                                         poiid,
                                                         poiid,
                                                         0,
                                                         geojson.centerpt.lat,
                                                         geojson.centerpt.lng,
                                                         hexidxslist,
                                                         _polygon,
                                                         sensor_direction_pitch_tmp,
                                                         sensor_direction_azimuth_tmp,
                                                         pInstSensingMediaSettingsBase,
                                                         (uint8_t)ifldmd::WAVE_PTY_USAGE_SPACEOVLP,
                                                         0,
                                                         nullptr);

                        //传输实体信息
                        m_pTransTool->transmitEntityPosAttData(m_pAgent, poiid,m_agentKeyword,m_agentEntityId, geojson.centerpt.lat, geojson.centerpt.lng, 0, ref, 0, 0, 0,speed, curdist, sumdist, fuel, cost, AGENT_ENTITY_PROPERTY_SENSOR_SPACE,false, false);
                    }
                }
                break;
                }
            }
        }

        _pois_itor++;
    }
}


bool AgentDataDriver::is_locked_by_poi() const
{
//    return false;//m_locked_by_poi;
    return m_locked_by_poi;
}

void AgentDataDriver::set_locked_by_poi(bool newLocked_by_poi)
{
    m_locked_by_poi = newLocked_by_poi;
}


void AgentDataDriver::deal_record_event_conflicts()
{
    std::list<QPair<TYPE_ULID,TYPE_ULID>> conflicts;
    {
        QWriteLocker locker(&m_conflicts_mutex);
        auto itor = m_conflicts.begin();
        while (itor != m_conflicts.end()) {
            if(itor->second == E_CONFLICT_TYPE_NEED_DEAL)
            {
                //itor->second = E_CONFLICT_TYPE_DEALED;
                conflicts.push_back(itor->first);
            }
            itor++;
        }
    }

    for(auto it : conflicts)
    {
        auto agent = iagnt::InstagentPool::instance()->instagnt_or_null(it.first);
        if(agent)
        {
            auto agentidstr = QString::number(agent->instagent_id());

            //                        agent->do_action(actionscriptid);
            //                        agent->clear_effects();
            auto spdlst = agent->speed_last_nonzero();
            agent->set_speed(spdlst);
#ifdef ENABLE_TRACE_LOG_LEVEL_1
            {
                std::stringstream ss;
                ss <<agent->instagent_id()<<" update_speed--  DealConflicts deal DealConflict_Resume "<<it.second<<" "<<spdlst;
                TRACE_LOG_PRINT_EX2(ss);
            }
#endif
            agent->slotProcessCommRecvString(this->getIdStr(), agentidstr, "actions", "DealConflict_Resume", "");
        }
    }
}

void AgentDataDriver::deal_agent_poi_res_status(const TYPE_ULID& sensorulid, const TYPE_ULID& subres_entityulid, const TYPE_ULID& sensingmediaid, E_EVENT_MODE eventType,const double &sim_timestamp)
{
#ifdef ENABLE_TRACE_LOG_LEVEL_POI_RES
    std::stringstream ss;
    ss<<"poi_res_set ";
#endif
    QReadLocker poilocker(&m_pois_mutex);
    auto itor = m_res_sub_pois.find(subres_entityulid);
    if(itor != m_res_sub_pois.end())
    {
        QPair<TYPE_ULID,TYPE_ULID> agent_sensingmeid_pair = qMakePair(sensorulid, sensingmediaid);
        PoiResInfos* pPoiResInfos = itor->second;

        auto target_occupyAgentqueue_itor = std::find_if( pPoiResInfos->m_occupyAgentqueue.begin(),
                                  pPoiResInfos->m_occupyAgentqueue.end(),[&agent_sensingmeid_pair](const std::list<QPair<UINT64,UINT64>> ::value_type &vt){
                                      return vt.first == agent_sensingmeid_pair.first && vt.second == agent_sensingmeid_pair.second;
                                  });
#ifdef ENABLE_TRACE_LOG_LEVEL_POI_RES
        ss<<pPoiResInfos->res_poikeyword.toStdString()<<" "<<sensorulid;
#endif
        switch (eventType) {
        case E_EVENT_MODE_ADD:
        {
#ifdef ENABLE_TRACE_LOG_LEVEL_POI_RES
            ss<<" ++++++ add event ++++++ "<<subres_entityulid<<" ";
#endif
            bool bEnqueue = true;
            //当发生agent感知域产生感测到资源poi标记点事件时，且资源点处于锁定状态
            if(pPoiResInfos->statustype == E_POI_RES_STATUS_TYPE_LOCKED && !pPoiResInfos->m_occupyAgentqueue.empty())
            {
                //判断当前agent感知域是否为锁定资源点的agent感知域,即该agent感知域是否为 该资源poi 的 资源占用等待队列的队首agent 感知域，是则不做速度为0 停止操作
                QPair<TYPE_ULID,TYPE_ULID> curfirstoccupy_pair = pPoiResInfos->m_occupyAgentqueue.front();
                if(curfirstoccupy_pair != agent_sensingmeid_pair)
                {
                    ////////////////////////////////////////////////////////////////////////////////////////////////////////
                    ////////////////////////////////////////////////////////////////////////////////////////////////////////
                    ////////////////////////////////////////////////////////////////////////////////////////////////////////

                    /*************
                    *
                    *    ...........................#....&#....#.........&GB&#PBP#GBGG#GPBGPGBPG#G##5BP#&PBBBGG#B#B##G#P#BGGB
                    *    ..........................&#....#....&&.........#PG#G5PGBBGPGBGGGPGPBPP#GGG5GBP#BG#GPPBPBG#B##GPBGPG
                    *    ..........................#....&#....#...&PBBBP#PGBGGGGBGGBGPPBGBGB&PGGG#BP#GPPGGBP#BYGY5B5Y#YYBBPP5
                    *    .........................&&....#....&&...&PBPBPGGB#GPGPBBPGPPPP5BPGBYPBP#B5#P5PGPB5B#5#55B5YBYG#PJGY
                    *    .........................&....&&....#................BPG#PY55BPGGPP5PPB5G5G5B5GGYPPG&5&PP5PB5BP#P555
                    *    ........................&G&...B....&&................&B#&#BBB&BB&#BBB&#BG#B##G#&B###.#.#BPP555P55#55
                    *    ........................G!!JPJJ#####..............................&....&#&...#....&..&&.&#BB#B##GBBB
                    *    .......................&&&5!^~~~!7J&.............................&&....#.#..&&...&PB&PP#YG#5#PBYPP&B
                    *    .............B75#......#...J~~YB#&#..............................B&...&&.&&.#.....&&&##&####&BPB55#P
                    *    ..............P!~75B..&&..P~~~#..&&.............................&GY5GB5#&&#B&.................B&PPGG
                    *    ...............&5~^~7YPB&#!~~?&..&..............................#.&GYJJYY5PB&...................&&&&
                    *    .................G?~^^~~77~~~55GGBBBGP55YJG...........GPB&.....&&..&YJ5&&.&..&&&............&&&&&&..
                    *    ##&&.............#G5?~~~~~~~~~~~~~~^^~7?5G&...........&GYYPB&..&...5JJB...#....&&&....&&&&&&.......&
                    *    &&&&&&&#BBB##&&&&&G&&G?~~~~~~~~~!7JPB&..................&GYJYPGB&.BJJY&..&.......&&##&&&.......&&&&.
                    *    .........&##B##&&&####B7~~~~!!!5&##.......................&PYJJYY5YYJ5###B#BBGGPPPG.....&&&&&.......
                    *    .............&##&&&#&&G!~~~YBYY#..&#&&...................&&#B5YJYJYYYYJJJJJJJY5PG#&.................
                    *    ..............&GPPPGB&P~~~?..&#&&&&&&#B#&...............&GP5PP55YYYYJJJYY5GB#&......................
                    *    ...............BGBGB#&7~~~5#YYB&.&&&&##BGB#&&&&&&.......&BGBB&&&YYYYPPP5PPG#........................
                    *    ...............&B.##.#~~~5Y7::^!J#&&&..........&#BBB####&&B&&&&GYYJP.&G##B&.........................
                    *    ..##&............#.&#B~~Y.#7YB##&..................&##&..&&#&BGYYYYG&BJ5#&#&........................
                    *    .&P##...........&&..B&5B&#&5B.........................##BB##.&GYYJG&&PJYB..&#&......................
                    *    ..&&............#...###&&..&..........................#GPPPGB.GJJP...&....&&&#BB#&&.................
                    *    ...............&&...#P#...&&...&......................&G##B&&.GJP##GPPB##...........................
                    *    ...............#....BG....#..........................PBPP&PPBPY#5GPYPP5.............................
                    *    &.............&&....B....&&........................5GBPBGYPPY#BP&GGGGBPPB...........................
                    *    BG............#....#&....#.............................GGGGGGG#PP#B#GGG&G...........................
                    *    B#...........&&....B....&&.............................B&G.GBBGG&...................................
                    *    .............#....#&....#............................GGBP&GPBPY##PG.................................
                    *    ............&&....B....#...............................P#PB&BG#YB&G.GG..............................
                    *    ............#....#&...&#..............................G#GG#5#GPG&G&PB...............................
                    *    ...........&&...&#....#.............................GBGPGP&PPP#5....................................
                    *    ...........#....#&...&&.............................&&&B#&&&B#&.&##.................................
                    *    ..........&&...&#....#..............................&&....#....&&...................................
                    *    ..........#....P&....#..............................#....##....#....................................
                    *    ..........&...BP&...&&.............................&&....B....&&....................................
                    *    ..........&&&#B##....#.............................#....&#....#.....................................
                    *    ...&&##&..&B&&#.B....&&...........................&&....B....&&.....................................
                    *    ...#GPPPGB##.B..#B&&..&&.........................&&....##....#......................................
                    *    ...&GGB#&&..B#.#BPPPGB&&&.......................&&....&5&...#.......................................
                    *    ##&&##...&#&B&..GB#B#&...&&...................&&&....#BB#..&&.......................................
                    *    #&&&&&&&GG5P55P&##..#&.&&&&##&&&...........&&&&....&#&#.#&&.........................................
                    *    &GGYP#&&#GBG5?JG#&...&#B&.....&&&&&&&##&&&&##GGB#&#&.#&.&B###.......................................
                    *    .J!:^^!5&B#&.&&..##&&&###B#&&...........&&&#GPPGGB&.&#.&&J7:^!JP&...................................
                    *    .B?GBG#...B.##GGB&&###B&&##B#&&&&&##&&&&&&&&GB&.....B#&..P7JYJYB....................................
                    *    ..5&.&&..#&.#GPPGGB&.##&&........&&#BBBB#&&&#&.&#BGGB&..&.J&..&&&...................................
                    *    ......B&.B..&GB&......&&&###&&&.......&&##&#####GPPPPG#P?YB&....&######&&&&&&&&&&&#G&&&&...&&.......
                    *    ......&##&&#&&&..............&&&&&####&&#GGPPB#&BB##&&&5?5#.&&#########&&&&&&&&&&B??Y####&&&&&&&&&&&
                    *    ......&BB#&............................&&BGGGGB&.#B..BJ~:^!JG&&...................&B......&&&.......
                    *    ......&5B................................&G..#...#&...J?YPPG&................................&&.....
                    *    ......&G..................................&..&#.&#...&GJ.......................................&&...
                    *    ......B.......................................#&#&.&#&.&........................................&&..
                    *    .....&#.......................................&##&#&.............................................&&.
                    *    .....B........................................&GB&................................................#.
                    *    ....&#........................................#P&..................................................#
                    *    ....B.........................................B&...................................................#
                    *    ...&#........................................&#....................................................&
                    *    ...B.........................................B.....................................................&
                    *    ..##........................................&#.....................................................&
                    *    ..B.........................................B......................................................&
                     */
                    ////////////////////////////////////////////////////////////////////////////////////////////////////////
                    ////////////////////////////////////////////////////////////////////////////////////////////////////////
                    ////////////////////////////////////////////////////////////////////////////////////////////////////////
                    //1.两条平行跑道，两架飞机,同时运行到相近的 两个资源点路口
                    //2.左跑道实体【agent_a】 感知域向前推进占据 左跑道路口 【poi_res_a】, 此时 左跑道路口 【poi_res_a】被 左跑道实体【agent_a】占据锁定 ;左跑道路口 【poi_res_a】 的 占据队列为【agent_a】,左跑道路口【poi_res_a】因为首次被实体占用，因此 左跑道实体【agent_a】可以继续运行
                    //  右跑道实体【agent_b】 感知域向前推进占据 右跑道路口 【poi_res_b】，此时 右跑道路口 【poi_res_b】被 右跑道实体【agent_b】占据锁定 ;右跑道路口 【poi_res_b】 的 占据队列为【agent_b】,右跑道路口【poi_res_b】因为首次被实体占用，因此 右跑道实体【agent_b】可以继续运行
                    //3.左跑道实体【agent_a】 在 左跑道路口 【poi_res_a】需要右转, 实行右转，该实体的感知域继续向前推进;
                    //  右跑道实体【agent_b】 在 右跑道路口 【poi_res_b】需要左转, 实行左转，该实体的感知域继续向前推进
                    /////////////////////////////////////////////////////////////////////////////////////////////////
                    //4. 3 中的运动状态在某一时刻会存在此状态，必然有一先后顺序
                    //  左跑道实体【agent_a】 感知域继续向前推进 抵达 右跑道路口 【poi_res_b】
                    //  右跑道实体【agent_b】 感知域继续向前推进 抵达 左跑道路口 【poi_res_a】
                    //5.假设 左跑道实体【agent_a】 在右转的路上 感知域继续向前推进 抵达 右跑道路口 【poi_res_b】 在先
                    //6.当 5 发生后，左跑道实体【agent_a】 是发现 右跑道路口 【poi_res_b】 处于锁定状态，且其占据队列不为空，且 左跑道实体【agent_a】 不为 右跑道路口 【poi_res_b】 占据队列的队首占据实体--> 右跑道实体【agent_b】
                    //7.获取 右跑道路口 【poi_res_b】 的占据队列的的队首--> 右跑道实体【agent_b】 所占据的队列（即【agent_b】位于其占据队列中的资源点 列表 ），此时返回 右跑道路口 【poi_res_b】
                    //  获取                                           左跑道实体【agent_a】 所占据的队列（即【agent_a】位于其占据队列中的资源点 列表 ），此时返回 左跑道路口 【poi_res_a】
                    //8.检查 7 获取的两列表是否存在重合项，不存在重合项，
                    //  则将 左跑道实体【agent_a】停止运行(因为 右跑道路口 【poi_res_b】 此时被 右跑道实体【agent_b】占据锁定), 且加入 右跑道路口 【poi_res_b】 的占据队列
                    //9.右跑道路口 【poi_res_b】此时的状态为： 首先被 右跑道实体 【agent_b】 占据锁定，其次才是 被左跑道实体【agent_a】占据锁定 占据队列为 【agent_b】 【agent_a】
                    //10.此时的状态为： 左跑道实体因为发现前进路上的 右跑道路口 【poi_res_b】 被其他实体 右跑道实体【agent_b】 占据锁定，未能获取资源，因而被停止运行；右跑道实体【agent_b】 还在继续左转的路上 感知域继续向前推进
                    /////////////////////////////////////////////////////////////////////////////////////////////////
                    //11.某一时刻, 右跑道实体【agent_b】 在左转的路上 感知域继续向前推进 抵达 左跑道路口 【poi_res_a】 在后
                    //12.当14 发生后，右跑道实体【agent_b】 是发现 左跑道路口 【poi_res_a】 处于锁定状态，且其占据队列不为空，且 右跑道实体【agent_b】 不为 左跑道路口 【poi_res_a】 占据队列的队首占据实体--> 左跑道实体【agent_a】
                    //13.获取 左跑道路口 【poi_res_a】 的占据队列的的队首--> 左跑道实体【agent_a】 所占据的队列（即【agent_a】位于其占据队列中的资源点 列表 ），此时返回 左跑道路口 【poi_res_a】 【poi_res_b】
                    //   获取                                          右跑道实体【agent_b】 所占据的队列（即【agent_b】位于其占据队列中的资源点 列表 ），此时返回 右跑道路口 【poi_res_b】
                    //14.检查 13 获取的两列表是否存在重合项，存在重合项，
                    //   则将 右跑道实体【agent_b】 继续运行(因为 左跑道路口 【poi_res_a】 此时被 左跑道实体【agent_a】占据锁定，且 左跑道实体【agent_a】 在等待 右跑道路口 【poi_res_b】 被 右跑道实体【agent_b】 释放占据),
                    //   且不加入 左跑道路口 【poi_res_a】 的占据队列
                    ////////////////////////////////////////////////////////////////////////////////////////////////////////
                    //15.如果 将 右跑道实体【agent_b】停止运行，且将其加入 左跑道路口 【poi_res_a】 的占据队列 的话，则会出现 一下 死锁状态：
                    //16.左跑道实体【agent_a】 锁定 左跑道路口 【poi_res_a】 ,等待 右跑道实体【agent_b】 释放 右跑道路口 【poi_res_b】，占据 右跑道路口 【poi_res_b】，以便获取资源继续运行
                    //   右跑道实体【agent_b】 锁定 右跑道路口 【poi_res_b】 ,等待 左跑道实体【agent_b】 释放 左跑道路口 【poi_res_a】，占据 左跑道路口 【poi_res_a】，以便获取资源继续运行
                    ////////////////////////////////////////////////////////////////////////////////////////////////////////
                    //19.按 14 继续运行，右跑道实体【agent_b】 继续运行, 其感知域继续向前推进 ，覆盖 移除脱离 释放 右跑道路口 【poi_res_b】，占据队列 由 【agent_b】 【agent_a】 队首出队列，形成新的占据队列【agent_a】 ，
                    //并设置占据队列队首的实体继续运行(即左跑道实体【agent_a】成为 右跑道路口 【poi_res_b】 的 占据队列 队首元素，获取该资源 继续运行)
                    ////////////////////////////////////////////////////////////////////////////////////////////////////////
                    ////////////////////////////////////////////////////////////////////////////////////////////////////////
                    ////////////////////////////////////////////////////////////////////////////////////////////////////////

                    auto first_locked_poi_res_list = get_locked_poi_res_by_agent(curfirstoccupy_pair);

                    auto sencond_locked_poi_res_list = get_locked_poi_res_by_agent(agent_sensingmeid_pair);
                    //需要检测是否存在相互锁定的状态
                    for(auto item : sencond_locked_poi_res_list)
                    {
                        if(item == pPoiResInfos->poiid)
                        {
                            continue;
                        }
                        auto listitor = std::find_if(first_locked_poi_res_list.begin(),
                                                     first_locked_poi_res_list.end(),[&item](const std::list<UINT64>::value_type &vt)
                                                     {
                                                         return (vt == item) ? true : false;
                                                     });
                        if(listitor != first_locked_poi_res_list.end())
                        {
#ifdef ENABLE_TRACE_LOG_LEVEL_1
                            //当前资源点poi
                            auto &cur_poi_res = pPoiResInfos->res_poikeyword;
                            auto &cycle_locked_poi_res = m_res_pois.at(item).res_poikeyword;
                            //占据当前资源点poi 的 agent
                            auto &cur_poi_res_locked_agent_id = curfirstoccupy_pair.first;

                            auto &cycle_locked_poi_res_locked_agent_id = agent_sensingmeid_pair.first;
                            {
                                ss<<" detect cycle locke by --- ";
                                ss<<" res1 "<<cur_poi_res.toStdString()<<" res2 "<<cycle_locked_poi_res.toStdString();
                                ss<<" agent1 "<<cur_poi_res_locked_agent_id<<" agent2 "<<cycle_locked_poi_res_locked_agent_id;
                                ss<<" po1_res1 ";
                                for(auto first_locked_poi_res_list_item :first_locked_poi_res_list)
                                {
                                    ss<<m_res_pois.at(first_locked_poi_res_list_item).res_poikeyword.toStdString()<<" ";
                                }
                                ss<<" po1_res2 ";
                                for(auto sencond_locked_poi_res_list_item :sencond_locked_poi_res_list)
                                {
                                    ss<<m_res_pois.at(sencond_locked_poi_res_list_item).res_poikeyword.toStdString()<<" ";
                                }

                                TRACE_LOG_PRINT_EX2(ss);
                            }
#endif
                            bEnqueue = false;
                            break;
                        }
                    }
                    ////////////////////////////////////////////////////////////////////////////////////////////////////////
                }
            }
            if(bEnqueue)
            {                
                ////////////////////////////////////////////////////////////////////////////////////////////////////////
                //记录更新资源poi标记点 的 被agent感知域发现的状态，新增资源poi标记点 被哪些agent感知域添加发现事件
                pPoiResInfos->update_subres_to_agent_record_list(subres_entityulid, agent_sensingmeid_pair, sim_timestamp);
                ////////////////////////////////////////////////////////////////////////////////////////////////////////
                //同时新增记录agent感知域发现的该资源poi标记点 的列表，因为一个资源poi存在多个标记点，因此此处新增记录agent感知域发现的该资源poi标记点 的列表
                pPoiResInfos->update_agent_to_subres_record_list(subres_entityulid, agent_sensingmeid_pair, sim_timestamp);


                //如果非上次移除占用的agent
                //if(pPoiResInfos->m_lst != agent_sensingmeid_pair)
                {
                    //agent感知域首次发现该资源poi标记点时，将其加入该资源poi 的 资源占用等待队列
                    if(target_occupyAgentqueue_itor == pPoiResInfos->m_occupyAgentqueue.end())
                    {
                        pPoiResInfos->m_occupyAgentqueue.push_back(agent_sensingmeid_pair);
                        auto agent = iagnt::InstagentPool::instance()->instagnt_or_null(agent_sensingmeid_pair.first);
                        if(agent)
                        {
                            //geactorhub::DriverPool::getInstance().update_agent_locked_status_by_poi(sensorulid, true);

                            bool is_agent_wait_other_poi = false;
                            auto _pois_res_itor = m_res_pois.begin();
                            while(_pois_res_itor != m_res_pois.end())
                            {
                                if(_pois_res_itor->first == pPoiResInfos->poiid)
                                {
                                    _pois_res_itor++;
                                    continue;
                                }
                                auto &poiResInfos = _pois_res_itor->second;
                                if(poiResInfos.is_agent_detect_pos_res(agent_sensingmeid_pair))
                                {
                                    is_agent_wait_other_poi = true;
                                    break;
                                }
                                _pois_res_itor++;
                            }
                            if(!is_agent_wait_other_poi)
                            {
                                //检查是否应该设置速度启动，未被其他队列锁住
                                bool speedzero = agent->is_curr_speed_zero();
                                if(speedzero)
                                {
                                    auto spdlst = agent->speed_last_nonzero();
                                    agent->set_speed(spdlst);
                                }
                            }
                        }
                    }
                    auto add_target_occupyAgentqueue_itor = std::find_if( pPoiResInfos->m_occupyAgentqueue.begin(),
                                                                         pPoiResInfos->m_occupyAgentqueue.end(),[&agent_sensingmeid_pair](const std::list<QPair<UINT64,UINT64>> ::value_type &vt){
                                                                             return vt.first == agent_sensingmeid_pair.first && vt.second == agent_sensingmeid_pair.second;
                                                                         });
                    if(add_target_occupyAgentqueue_itor != pPoiResInfos->m_occupyAgentqueue.begin())
                    {
                        //当前agent感知域不为 该资源poi 的 资源占用等待队列的队首agent 感知域，需要将速度设置为0 停止，等待队首agent感知域运动，释放该资源poi
                        auto agent = iagnt::InstagentPool::instance()->instagnt_or_null(sensorulid);
                        if(agent)
                        {
                            geactorhub::DriverPool::getInstance().update_agent_locked_status_by_poi(sensorulid, true);
                            agent->pause();
#ifdef ENABLE_TRACE_LOG_LEVEL_POI_RES
                            ss<<" +++++ need to stop +++++" ;
#endif
                        }
                    }

#ifdef ENABLE_TRACE_LOG_LEVEL_POI_RES
                    ss<<" enqueue "<<" queue size:"<<pPoiResInfos->m_occupyAgentqueue.size()<<" queue:";
                    for(auto _occupyAgentqueue_itor = pPoiResInfos->m_occupyAgentqueue.begin(); _occupyAgentqueue_itor != pPoiResInfos->m_occupyAgentqueue.end(); _occupyAgentqueue_itor++)
                    {
                        ss<< _occupyAgentqueue_itor->first<<" ";
                    }
                    auto _agent_using_res_status_itor = pPoiResInfos->m_agent_using_res_status.find(agent_sensingmeid_pair);
                    if(_agent_using_res_status_itor != pPoiResInfos->m_agent_using_res_status.end())
                    {

                        std::unordered_map<UINT64,TIMESTAMP_TYPE> & res_tiem = _agent_using_res_status_itor->second;
                        ss<<" sub_res_szie "<< res_tiem.size()<<" ";
                        for(auto _res_tiem_itor = res_tiem.begin(); _res_tiem_itor != res_tiem.end(); _res_tiem_itor++)
                        {
                            ss<< _res_tiem_itor->first<<" ";
                        }
                    }
#endif
                }
                if(pPoiResInfos->m_lst == agent_sensingmeid_pair)
                {
#if 0

                    //如果是上次移除占用的agent ，检查队列中是否存在，不存在则将当前队列的队首设置为暂停，且将其加入队列队首位置
                    if(target_occupyAgentqueue_itor == pPoiResInfos->m_occupyAgentqueue.end())
                    {
                        if(!pPoiResInfos->m_occupyAgentqueue.empty())
                        {
                            QPair<TYPE_ULID,TYPE_ULID> curfirstoccupy_pair = pPoiResInfos->m_occupyAgentqueue.front();
                            auto agent = iagnt::InstagentPool::instance()->instagnt_or_null(curfirstoccupy_pair.first);
                            if(agent)
                            {
                                geactorhub::DriverPool::getInstance().update_agent_locked_status_by_poi(curfirstoccupy_pair.first, true);
                                agent->pause();
//#ifdef ENABLE_TRACE_LOG_LEVEL_POI_RES
                                ss<<curfirstoccupy_pair.first<<" +++++ need to stop +++++" ;
//#endif
                            }
                        }

                        {
                            pPoiResInfos->m_occupyAgentqueue.push_front(agent_sensingmeid_pair);
                            auto agent = iagnt::InstagentPool::instance()->instagnt_or_null(agent_sensingmeid_pair.first);
                            if(agent)
                            {
                                //geactorhub::DriverPool::getInstance().update_agent_locked_status_by_poi(sensorulid, true);

                                bool is_agent_wait_other_poi = false;
                                auto _pois_res_itor = m_res_pois.begin();
                                while(_pois_res_itor != m_res_pois.end())
                                {
                                    if(_pois_res_itor->first == pPoiResInfos->poiid)
                                    {
                                        _pois_res_itor++;
                                        continue;
                                    }
                                    auto &poiResInfos = _pois_res_itor->second;
                                    if(poiResInfos.is_agent_detect_pos_res(agent_sensingmeid_pair))
                                    {
                                        is_agent_wait_other_poi = true;
                                        break;
                                    }
                                    _pois_res_itor++;
                                }
                                if(!is_agent_wait_other_poi)
                                {
                                    //检查是否应该设置速度启动，未被其他队列锁住
                                    bool speedzero = agent->is_curr_speed_zero();
                                    if(speedzero)
                                    {
                                        auto spdlst = agent->speed_last_nonzero();
                                        agent->set_speed(spdlst);
                                    }
                                }
                            }
                        }
                    }
#endif
#ifdef ENABLE_TRACE_LOG_LEVEL_POI_RES
                    ss<<" add_lst_remove enqueue front "<<" queue size:"<<pPoiResInfos->m_occupyAgentqueue.size()<<" queue:";
                    for(auto _occupyAgentqueue_itor = pPoiResInfos->m_occupyAgentqueue.begin(); _occupyAgentqueue_itor != pPoiResInfos->m_occupyAgentqueue.end(); _occupyAgentqueue_itor++)
                    {
                        ss<< _occupyAgentqueue_itor->first<<" ";
                    }
#endif
                }
            }
#ifdef ENABLE_TRACE_LOG_LEVEL_POI_RES
            TRACE_LOG_PRINT_EX2(ss);
#endif
        }break;
        case E_EVENT_MODE_UPDATE:
        {
#ifdef ENABLE_TRACE_LOG_LEVEL_POI_RES
            ss<<" ++++++ upt event ++++++ "<<subres_entityulid<<" ";
#endif
            //当发生agent感知域产生感测到资源poi标记点事件时，且资源点处于锁定状态
            //在占用队列中
            //不在占用队列队首
            //非上次释放的agent
            if(pPoiResInfos->statustype == E_POI_RES_STATUS_TYPE_LOCKED &&
                target_occupyAgentqueue_itor != pPoiResInfos->m_occupyAgentqueue.end() &&
                 target_occupyAgentqueue_itor != pPoiResInfos->m_occupyAgentqueue.begin() &&
                pPoiResInfos->m_lst != agent_sensingmeid_pair)
            {
                //判断当前agent感知域是否为锁定资源点的agent感知域,即该agent感知域是否为 该资源poi 的 资源占用等待队列的队首agent 感知域，是则不做速度为0 停止操作
                //当前agent感知域不为 该资源poi 的 资源占用等待队列的队首agent 感知域，需要将速度设置为0 停止，等待队首agent感知域运动，释放该资源poi
                auto agent = iagnt::InstagentPool::instance()->instagnt_or_null(sensorulid);
                if(agent)
                {
                    agent->pause();
                    geactorhub::DriverPool::getInstance().update_agent_locked_status_by_poi(sensorulid, true);
#ifdef ENABLE_TRACE_LOG_LEVEL_POI_RES
                    ss<<" queue size:"<<pPoiResInfos->m_occupyAgentqueue.size()<<" queue:";;
                    for(auto _occupyAgentqueue_itor = pPoiResInfos->m_occupyAgentqueue.begin(); _occupyAgentqueue_itor != pPoiResInfos->m_occupyAgentqueue.end(); _occupyAgentqueue_itor++)
                    {
                        ss<< _occupyAgentqueue_itor->first<<" ";
                    }
                    ss<<" +++++ need to stop +++++" ;
#endif
                }
            }
#ifdef ENABLE_TRACE_LOG_LEVEL_POI_RES
            TRACE_LOG_PRINT_EX2(ss);
#endif
        }
        break;
        case E_EVENT_MODE_REMOVE:
        {
#ifdef ENABLE_TRACE_LOG_LEVEL_POI_RES
            ss<<" ------ rem event ------ "<<subres_entityulid<<" ";
#endif
#if 0
        if(target_occupyAgentqueue_itor != pPoiResInfos->m_occupyAgentqueue.end())
        {
            //当移除的agent感知域为该资源poi 的 占用等待队列的队首时
            if( target_occupyAgentqueue_itor == pPoiResInfos->m_occupyAgentqueue.begin())
            {
                //记录更新资源poi标记点 的 被agent感知域发现的状态，移除资源poi标记点 被哪些agent感知域移除发现事件
                pPoiResInfos->remove_subres_to_agent_record_list(subres_entityulid, agent_sensingmeid_pair);
                //同时移除记录agent感知域发现的该资源poi标记点 的列表，因为一个资源poi存在多个标记点，因此此处移除记录agent感知域发现的该资源poi标记点 的列表
                pPoiResInfos->remove_agent_to_subres_record_list(subres_entityulid, agent_sensingmeid_pair);

#ifdef ENABLE_TRACE_LOG_LEVEL_POI_RES
                auto _agent_using_res_status_itor = pPoiResInfos->m_agent_using_res_status.find(agent_sensingmeid_pair);
                if(_agent_using_res_status_itor != pPoiResInfos->m_agent_using_res_status.end())
                {
                    std::unordered_map<UINT64,TIMESTAMP_TYPE> & res_tiem = _agent_using_res_status_itor->second;
                    ss<<" sub_res_szie "<< res_tiem.size();
                    //                for(auto _res_tiem_itor = res_tiem.begin(); _res_tiem_itor != res_tiem.end(); _res_tiem_itor++)
                    //                {
                    //                    ss<< _res_tiem_itor->first<<" ";
                    //                }
                }
#endif
                if(!pPoiResInfos->is_agent_detect_pos_res(agent_sensingmeid_pair))
                {
                    //将其从该资源poi 的 资源占用等待队列 移除
                    pPoiResInfos->m_lst = *target_occupyAgentqueue_itor;
                    //                                pPoiResInfos->m_occupyAgentqueue.pop_front();
                    pPoiResInfos->m_occupyAgentqueue.erase(target_occupyAgentqueue_itor);

#ifdef ENABLE_TRACE_LOG_LEVEL_POI_RES
                    ss<<" dequeue "<<" remove_first "<< pPoiResInfos->m_lst.first;
#endif
                    //查看该资源poi 的 资源占用等待队列是否为空
                    if(!pPoiResInfos->m_occupyAgentqueue.empty())
                    {
                        //触发该资源poi 的 资源占用等待队列的队首agent 重新激活开始运动
                        QPair<TYPE_ULID,TYPE_ULID> nextpair = pPoiResInfos->m_occupyAgentqueue.front();
                        auto agent = iagnt::InstagentPool::instance()->instagnt_or_null(nextpair.first);
                        if(agent)
                        {
                            geactorhub::DriverPool::getInstance().update_agent_locked_status_by_poi(nextpair.first, false);
                            auto spdlst = agent->speed_last_nonzero();
                            agent->set_speed(spdlst);
#ifdef ENABLE_TRACE_LOG_LEVEL_POI_RES
                            ss<<" trigger_next ";
#endif
                        }
                    }
#ifdef ENABLE_TRACE_LOG_LEVEL_POI_RES
                    ss<<" queue size:"<<pPoiResInfos->m_occupyAgentqueue.size()<<" queue:";
                    for(auto _occupyAgentqueue_itor = pPoiResInfos->m_occupyAgentqueue.begin(); _occupyAgentqueue_itor != pPoiResInfos->m_occupyAgentqueue.end(); _occupyAgentqueue_itor++)
                    {
                        ss<< _occupyAgentqueue_itor->first<<" ";
                    }
#endif
                }
            }
            else
            {
                auto agent = iagnt::InstagentPool::instance()->instagnt_or_null(sensorulid);
                if(agent)
                {
                    agent->pause();
                    geactorhub::DriverPool::getInstance().update_agent_locked_status_by_poi(sensorulid, true);
#ifdef ENABLE_TRACE_LOG_LEVEL_POI_RES
                    {
                        ss<<" ----- auto_remove_unqueue ----- need to stop "<<" queue size:"<<pPoiResInfos->m_occupyAgentqueue.size()<<" queue:";;
                        for(auto _occupyAgentqueue_itor = pPoiResInfos->m_occupyAgentqueue.begin(); _occupyAgentqueue_itor != pPoiResInfos->m_occupyAgentqueue.end(); _occupyAgentqueue_itor++)
                        {
                            ss<< _occupyAgentqueue_itor->first<<" ";
                        }
                    }
#endif
                }

            }
        }
#else
    //记录更新资源poi标记点 的 被agent感知域发现的状态，移除资源poi标记点 被哪些agent感知域移除发现事件
            pPoiResInfos->remove_subres_to_agent_record_list(subres_entityulid, agent_sensingmeid_pair);
            //同时移除记录agent感知域发现的该资源poi标记点 的列表，因为一个资源poi存在多个标记点，因此此处移除记录agent感知域发现的该资源poi标记点 的列表
            pPoiResInfos->remove_agent_to_subres_record_list(subres_entityulid, agent_sensingmeid_pair);

#ifdef ENABLE_TRACE_LOG_LEVEL_POI_RES
            auto _agent_using_res_status_itor = pPoiResInfos->m_agent_using_res_status.find(agent_sensingmeid_pair);
            if(_agent_using_res_status_itor != pPoiResInfos->m_agent_using_res_status.end())
            {
                std::unordered_map<UINT64,TIMESTAMP_TYPE> & res_tiem = _agent_using_res_status_itor->second;
                ss<<" sub_res_szie "<< res_tiem.size()<<" ";
                for(auto _res_tiem_itor = res_tiem.begin(); _res_tiem_itor != res_tiem.end(); _res_tiem_itor++)
                {
                    ss<< _res_tiem_itor->first<<" ";
                }
            }

#endif

            //当agent感知域未存在发现该资源poi的任何标记点时，移除该资源poi 的 该agent感知域的记录列表
            if(target_occupyAgentqueue_itor != pPoiResInfos->m_occupyAgentqueue.end() &&
                !pPoiResInfos->is_agent_detect_pos_res(agent_sensingmeid_pair))
            {
                //当移除的agent感知域为该资源poi 的 占用等待队列的队首时
                if( target_occupyAgentqueue_itor == pPoiResInfos->m_occupyAgentqueue.begin())
                {
                    //将其从该资源poi 的 资源占用等待队列 移除
                    pPoiResInfos->m_lst = *target_occupyAgentqueue_itor;
                    pPoiResInfos->m_occupyAgentqueue.pop_front();
                    //pPoiResInfos->m_occupyAgentqueue.erase(target_occupyAgentqueue_itor);

#ifdef ENABLE_TRACE_LOG_LEVEL_POI_RES
                    ss<<" dequeue "<<" remove_first "<< pPoiResInfos->m_lst.first;
#endif
                    //查看该资源poi 的 资源占用等待队列是否为空
                    if(!pPoiResInfos->m_occupyAgentqueue.empty())
                    {
                        //触发该资源poi 的 资源占用等待队列的队首agent 重新激活开始运动
                        QPair<TYPE_ULID,TYPE_ULID> nextpair = pPoiResInfos->m_occupyAgentqueue.front();
                        auto agent = iagnt::InstagentPool::instance()->instagnt_or_null(nextpair.first);
                        if(agent)
                        {
                            geactorhub::DriverPool::getInstance().update_agent_locked_status_by_poi(nextpair.first, false);
                            auto spdlst = agent->speed_last_nonzero();
                            agent->set_speed(spdlst);
#ifdef ENABLE_TRACE_LOG_LEVEL_POI_RES
                            ss<<" trigger_next "<<nextpair.first<<" to continue ";
#endif
                        }
                    }
#ifdef ENABLE_TRACE_LOG_LEVEL_POI_RES
                    ss<<" queue size:"<<pPoiResInfos->m_occupyAgentqueue.size()<<" queue:";
                    for(auto _occupyAgentqueue_itor = pPoiResInfos->m_occupyAgentqueue.begin(); _occupyAgentqueue_itor != pPoiResInfos->m_occupyAgentqueue.end(); _occupyAgentqueue_itor++)
                    {
                        ss<< _occupyAgentqueue_itor->first<<" ";
                    }
#endif
                }
                else
                {
                    pPoiResInfos->m_occupyAgentqueue.erase(target_occupyAgentqueue_itor);
#ifdef ENABLE_TRACE_LOG_LEVEL_POI_RES
                    {
                        ss<<" ----- auto_remove_unqueue ----- "<<" queue size:"<<pPoiResInfos->m_occupyAgentqueue.size()<<" queue:";;
                        for(auto _occupyAgentqueue_itor = pPoiResInfos->m_occupyAgentqueue.begin(); _occupyAgentqueue_itor != pPoiResInfos->m_occupyAgentqueue.end(); _occupyAgentqueue_itor++)
                        {
                            ss<< _occupyAgentqueue_itor->first<<" ";
                        }
                        TRACE_LOG_PRINT_EX2(ss);
                    }
#endif
                }
            }
#endif

#ifdef ENABLE_TRACE_LOG_LEVEL_POI_RES
            TRACE_LOG_PRINT_EX2(ss);
#endif
        }break;
        default:
            break;
        }

        if(pPoiResInfos->m_agent_using_res_status.empty())
        {
            pPoiResInfos->statustype = E_POI_RES_STATUS_TYPE_FREE;
            if(runningmode::RunningModeConfig::getInstance().get_USING_TRANS_MODE_POSDATA_POI())
            {
                for(auto poiResInfos_itor = pPoiResInfos->m_subreses.begin(); poiResInfos_itor != pPoiResInfos->m_subreses.end(); poiResInfos_itor++)
                {
                    m_pTransTool->transmitEntityPosAttData_poi_res(poiResInfos_itor->first, poiResInfos_itor->second.pos.lat, poiResInfos_itor->second.pos.lng, 0, 0, 0, 0, 0, 0, 0, 0, AGENT_ENTITY_PROPERTY_SENSOR_RES,false);
                }
            }
        }
        else
        {
            pPoiResInfos->statustype = E_POI_RES_STATUS_TYPE_LOCKED;
            if(runningmode::RunningModeConfig::getInstance().get_USING_TRANS_MODE_POSDATA_POI())
            {
                UINT64 occupyid = 0;
                if(!pPoiResInfos->m_occupyAgentqueue.empty())
                {
                    occupyid = pPoiResInfos->m_occupyAgentqueue.front().first;
                }
                for(auto poiResInfos_itor = pPoiResInfos->m_subreses.begin(); poiResInfos_itor != pPoiResInfos->m_subreses.end(); poiResInfos_itor++)
                {
                    UINT64 istatus = (poiResInfos_itor->second.m_subresoccupyagaentInfo.empty())? 1 : 2;
                    m_pTransTool->transmitEntityPosAttData_poi_res(poiResInfos_itor->first, poiResInfos_itor->second.pos.lat, poiResInfos_itor->second.pos.lng, 0, 0, 0, 0, 0, 0, istatus, occupyid, AGENT_ENTITY_PROPERTY_SENSOR_RES,false);
                }
            }
        }
    }
}

void AgentDataDriver::deal_agent_sensingmedia_sleep(const TYPE_ULID &sensorulid, const TYPE_ULID &sensingmediaid, ifldmd::SensingMediaIdType ismd)
{
    if(m_pAgent)
    {
        ifldmd::InstSensingMedia * smd = m_pAgent->sensingmedia_or_null(ismd);
        if(!smd ||
            smd->workingmode() != ifldmd::FMD_WKMD____SLEEP___ ||
            !smd->is_valid() ||
            smd->usage_type() == ifldmd::WAVE_PTY_USAGE_DETECTION ||
            smd->usage_type() == ifldmd::WAVE_PTY_USAGE__INFRARED)
        {
            if(m_sensingmedias_close_stop.find(ismd) == m_sensingmedias_close_stop.end())
            {
                m_sensingmedias_close_stop.insert(std::make_pair(ismd, true));
            }
//            smd->set_workingmode(ifldmd::FMD_WKMD____SLEEP___);
//            smd->workingmode_update_immediately();
        }
    }
}

bool AgentDataDriver::is_agent_sensingmedia_close_stop(const TYPE_ULID &sensorulid, const TYPE_ULID &sensingmediaid,ifldmd::SensingMediaIdType ismd)
{
    if(m_sensingmedias_close_stop.find(ismd) != m_sensingmedias_close_stop.end())
    {
        return true;
    }
    return false;
}

std::list<UINT64> AgentDataDriver::get_locked_poi_res_by_agent(const QPair<TYPE_ULID,TYPE_ULID>  &agentid_pair)
{
    std::list<UINT64> locked_poi_res_list;
//    QReadLocker poilocker(&m_pois_mutex);
    auto _pois_res_itor = m_res_pois.begin();
    while(_pois_res_itor != m_res_pois.end())
    {
        auto &_occupyAgentqueue = _pois_res_itor->second.m_occupyAgentqueue;

        auto iitor = std::find_if( _occupyAgentqueue.begin(),
                                  _occupyAgentqueue.end(),[&agentid_pair](const std::list<QPair<UINT64,UINT64>> ::value_type &vt){
                                      return vt.first == agentid_pair.first && vt.second == agentid_pair.second;
                                  });
        if(iitor != _occupyAgentqueue.end())
        {
            locked_poi_res_list.push_back(_pois_res_itor->first);
        }
#if 0
//        if(_occupyAgentqueue.front() == agentid_pair)
//        {
//            locked_poi_res_list.push_back(_pois_res_itor->first);
//        }
//        if(_occupyInfoqueue.front() == agentid_pair)
//        {
//            locked_poi_res_list.push_back(_pois_res_itor->first);
//        }
#endif
        _pois_res_itor++;
    }
    return locked_poi_res_list;
}

void AgentDataDriver::trigger_smd_update_by_ooda(const UINT64 &agentaid, const UINT64 &agentbid, const BaseDataDriver::tagEventItem &eventItem)
{
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT())
    {
        const bool trace_ooda_remove_smd_event = should_trace_ooda_remove_smd_event(eventItem);
        const bool direct_echo_remove_event = is_direct_echo_remove_event(eventItem);
        if(eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_usage == ifldmd::WAVE_PTY_USAGE_ECHOSENSE &&
           !direct_echo_remove_event)
        {
            const bool cached_echo_direct_update = cache_echo_sensingmedia_event_for_direct_remove(eventItem);
            if(trace_ooda_remove_smd_event)
            {
                LAVIC_GAEA841_TRACE_STREAM << "[GAEA-841][ooda_remove] agent_ooda_trigger_drop_echo_direct"
                          << " agent=" << id()
                          << " agenta=" << agentaid
                          << " agentb=" << agentbid
                          << " event_type=" << eventItem.m_eventType
                          << " usage=" << static_cast<int>(eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_usage)
                          << " sensor=" << eventItem.m_eventinfo.m_sensorid
                          << " entity=" << eventItem.m_eventinfo.m_entityid
                          << " cached=" << (cached_echo_direct_update ? 1 : 0)
                          << std::endl;
            }
            return;
        }
        if(!m_deal_trigger_smd_update_by_ooda_callback)
        {
            if(trace_ooda_remove_smd_event)
            {
                LAVIC_GAEA841_TRACE_STREAM << "[GAEA-841][ooda_remove] agent_ooda_trigger_no_callback"
                          << " agent=" << id()
                          << " agenta=" << agentaid
                          << " agentb=" << agentbid
                          << " event_type=" << eventItem.m_eventType
                          << " usage=" << static_cast<int>(eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_usage)
                          << " sensor=" << eventItem.m_eventinfo.m_sensorid
                          << " entity=" << eventItem.m_eventinfo.m_entityid
                          << std::endl;
            }
            return;
        }
        if(direct_echo_remove_event && trace_ooda_remove_smd_event)
        {
            LAVIC_GAEA841_TRACE_STREAM << "[GAEA-841][ooda_remove] agent_ooda_trigger_forward_echo_remove_direct"
                      << " agent=" << id()
                      << " agenta=" << agentaid
                      << " agentb=" << agentbid
                      << " event_type=" << eventItem.m_eventType
                      << " usage=" << static_cast<int>(eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_usage)
                      << " sensor=" << eventItem.m_eventinfo.m_sensorid
                      << " entity=" << eventItem.m_eventinfo.m_entityid
                      << std::endl;
        }
        else if(trace_ooda_remove_smd_event)
        {
            LAVIC_GAEA841_TRACE_STREAM << "[GAEA-841][ooda_remove] agent_ooda_trigger_dispatch"
                      << " agent=" << id()
                      << " agenta=" << agentaid
                      << " agentb=" << agentbid
                      << " event_type=" << eventItem.m_eventType
                      << " usage=" << static_cast<int>(eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_usage)
                      << " sensor=" << eventItem.m_eventinfo.m_sensorid
                      << " entity=" << eventItem.m_eventinfo.m_entityid
                      << std::endl;
        }
        EASY_FUNCTION(profiler::colors::BlueGrey)
        m_deal_trigger_smd_update_by_ooda_callback(agentaid,agentbid,eventItem);
    }
}


UINT64 AgentDataDriver::event_step_id() const
{
    return m_event_step_id;
}

void AgentDataDriver::remove_repeat_period_action_events()
{
    {
        QReadLocker locker(&m_event_repeat_period_events_mutex);
        auto itor = m_event_repeat_period_events.begin();
        while(itor != m_event_repeat_period_events.end())
        {
            if(itor->second != 0)
            {
                geactorhub::DriverPool::getInstance().remove_repeat_period_events(itor->second);
            }
            itor++;
        }
    }
    {
        QWriteLocker locker(&m_event_repeat_period_events_mutex);
        m_event_repeat_period_events.clear();
    }
}

bool AgentDataDriver::is_update_evenet_deal(const tagEventItem &eventItem,const double& _starttimestampdiff)
{
    bool bDeal = true;    
    QPair<TYPE_ULID,TYPE_ULID> _sensorid = qMakePair(eventItem.m_sensor_instagent_id, eventItem.m_sensingmediaid);
    switch (eventItem.m_eventType)
    {
    case E_EVENT_MODE_ADD:
    case E_EVENT_MODE_REMOVE:
    {
        //更新增加移除事件的时间戳
        QWriteLocker locker(&m_event_remove_update_timestamp_record_mutex);
        auto itor = m_event_remove_update_timestamp_record.find(_sensorid);
        if(itor != m_event_remove_update_timestamp_record.end())
        {
            itor->second = _starttimestampdiff;
        }
        else
        {
            m_event_remove_update_timestamp_record.insert(std::make_pair(_sensorid, _starttimestampdiff));
        }

    }break;
    case E_EVENT_MODE_UPDATE:
    {
        //更新事件的时间戳必须 在 增加/移除事件的时间戳之间
        QReadLocker locker(&m_event_remove_update_timestamp_record_mutex);
        auto itor = m_event_remove_update_timestamp_record.find(_sensorid);
        if(itor != m_event_remove_update_timestamp_record.end())
        {
            if((_starttimestampdiff < itor->second) || fabs(_starttimestampdiff - itor->second) < EPSILON_7)
            {
                if(lavic_runtime_step_trace_log_enabled())
                {
                    std::stringstream ss;
                    ss<<"time_order_skip_deal_event "<<_starttimestampdiff<<" "<< itor->second <<" "<<eventItem.m_eventinfo.m_sensorid<<" "<< eventItem.m_eventinfo.m_sensingmediaid <<" "<<eventItem.m_eventinfo.m_entityid<<" "<<eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_usage<<"\n";
                    TRACE_LOG_PRINT_EX2(ss);
                }
                bDeal = false;
            }
        }
    }break;
    default:
        break;
    }
    return bDeal;
}

bool AgentDataDriver::is_agent_relation_info_exist(const UINT64 &_sensorid, const UINT64 &_entityid, const UINT64 &_sensingmediaid,const ::msg::AgentRelationInfo::E_RELATIONTYPE& relationType)
{
    EVENT_KEY_TYPE event_keytype{_sensorid, _entityid, _sensingmediaid};

    QReadLocker locker(&m_agentrelation_mutex);
    auto itor = m_agentrelation.find(event_keytype);
    if(itor != m_agentrelation.end())
    {
        std::unordered_map<::msg::AgentRelationInfo::E_RELATIONTYPE ,::msg::AgentRelationInfo::E_REFRESHTYPE> &_relationsmap = itor->second;
        auto _relationsmap_itor = _relationsmap.find(relationType);
        if(_relationsmap_itor != _relationsmap.end())
        {
            return true;
        }
    }
    return false;
}

void AgentDataDriver::update_agent_relation_info(const UINT64& _sensorid,
                                                 const UINT64& _entityid,
                                                 const UINT64& _sensingmediaid,
                                                 const ::msg::AgentRelationInfo::E_RELATIONTYPE& relationType,
                                                 const ::msg::AgentRelationInfo::E_REFRESHTYPE& refreshtype)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    EVENT_KEY_TYPE event_keytype{_sensorid, _entityid, _sensingmediaid};

    QWriteLocker locker(&m_agentrelation_mutex);
    if(refreshtype == ::msg::AgentRelationInfo::E_REFRESHTYPE_REMOVE)
    {
        auto itor = m_agentrelation.find(event_keytype);
        if(itor == m_agentrelation.end())
        {
            append_lavic_ooda_chain_log(QStringLiteral("agent_relation_cache_remove"),
                                        QStringLiteral("driver_id=%1 sensor=%2 entity=%3 smd=%4 relation_type=%5 key_found=0 relation_found=0 relation_count_before=0 relation_count_after=0 key_erased=0")
                                            .arg(id())
                                            .arg(_sensorid)
                                            .arg(_entityid)
                                            .arg(_sensingmediaid)
                                            .arg(static_cast<int>(relationType)));
            return;
        }

        std::unordered_map<::msg::AgentRelationInfo::E_RELATIONTYPE ,::msg::AgentRelationInfo::E_REFRESHTYPE> &_relationsmap = itor->second;
        const std::size_t relation_count_before = _relationsmap.size();
        const std::size_t erased_count = _relationsmap.erase(relationType);
        const bool key_erased = _relationsmap.empty();
        if(_relationsmap.empty())
        {
            m_agentrelation.erase(itor);
        }
        append_lavic_ooda_chain_log(QStringLiteral("agent_relation_cache_remove"),
                                    QStringLiteral("driver_id=%1 sensor=%2 entity=%3 smd=%4 relation_type=%5 key_found=1 relation_found=%6 relation_count_before=%7 relation_count_after=%8 key_erased=%9")
                                        .arg(id())
                                        .arg(_sensorid)
                                        .arg(_entityid)
                                        .arg(_sensingmediaid)
                                        .arg(static_cast<int>(relationType))
                                        .arg(erased_count > 0 ? 1 : 0)
                                        .arg(static_cast<qulonglong>(relation_count_before))
                                        .arg(key_erased ? 0 : static_cast<qulonglong>(relation_count_before - erased_count))
                                        .arg(key_erased ? 1 : 0));
        return;
    }

    auto itor = m_agentrelation.find(event_keytype);
    if(refreshtype == ::msg::AgentRelationInfo::E_REFRESHTYPE_REMOVE)
    {
        if(itor != m_agentrelation.end())
        {
            std::unordered_map<::msg::AgentRelationInfo::E_RELATIONTYPE ,::msg::AgentRelationInfo::E_REFRESHTYPE> &_relationsmap = itor->second;
            auto _relationsmap_itor = _relationsmap.find(relationType);
            if(_relationsmap_itor != _relationsmap.end())
            {
                _relationsmap.erase(_relationsmap_itor);
            }
            if(_relationsmap.empty())
            {
                m_agentrelation.erase(itor);
            }
        }
        return;
    }

    if(itor == m_agentrelation.end())
    {
        std::unordered_map<::msg::AgentRelationInfo::E_RELATIONTYPE ,::msg::AgentRelationInfo::E_REFRESHTYPE> _relationsmap;
        _relationsmap.insert(std::make_pair(relationType,refreshtype));
        m_agentrelation.insert(std::make_pair(event_keytype, std::move(_relationsmap)));
    }
    else
    {
        std::unordered_map<::msg::AgentRelationInfo::E_RELATIONTYPE ,::msg::AgentRelationInfo::E_REFRESHTYPE> &_relationsmap = itor->second;
        auto _relationsmap_itor = _relationsmap.find(relationType);
        if(_relationsmap_itor == _relationsmap.end())
        {
            _relationsmap.insert(std::make_pair(relationType,refreshtype));
        }
        else
        {
            _relationsmap_itor->second = refreshtype;
        }
    }
}

void AgentDataDriver::clear_agent_relation_info()
{
    QWriteLocker locker(&m_agentrelation_mutex);
    std::size_t relation_count = 0;
    for(auto count_itor = m_agentrelation.begin(); count_itor != m_agentrelation.end(); ++count_itor)
    {
        relation_count += count_itor->second.size();
    }
    append_lavic_ooda_chain_log(QStringLiteral("agent_relation_clear_begin"),
                                QStringLiteral("driver_id=%1 key_count=%2 relation_count=%3")
                                    .arg(id())
                                    .arg(static_cast<qulonglong>(m_agentrelation.size()))
                                    .arg(static_cast<qulonglong>(relation_count)));

    auto itor = m_agentrelation.begin();
    while(itor != m_agentrelation.end())
    {
        const EVENT_KEY_TYPE &event_keytype = itor->first;

        std::unordered_map<::msg::AgentRelationInfo::E_RELATIONTYPE ,::msg::AgentRelationInfo::E_REFRESHTYPE> &_relationsmap = itor->second;
        auto _relationsmap_itor = _relationsmap.begin();
        while(_relationsmap_itor != _relationsmap.end())
        {
            const ::msg::AgentRelationInfo::E_RELATIONTYPE& relationType = _relationsmap_itor->first;
            const ::msg::AgentRelationInfo::E_REFRESHTYPE& refreshtype = ::msg::AgentRelationInfo::E_REFRESHTYPE_REMOVE;

            //        if((std::get<1>(itor->second) == ::msg::AgentRelationInfo::E_REFRESHTYPE_ADD) ||
            //            (std::get<1>(itor->second) == ::msg::AgentRelationInfo::E_REFRESHTYPE_UPDATE))
            {
                {
                    ::msg::AgentRelationInfo::msg_AgentInfo src;
                    src.set_agentid(QString::number(event_keytype.sensorid).toStdString());
                    src.set_sensingmediaid(QString::number(event_keytype.sensingmediaid).toStdString());

                    ::msg::AgentRelationInfo::msg_AgentInfo dst;
                    dst.set_agentid(QString::number(event_keytype.entityid).toStdString());

                    m_pTransTool->updateAgentRelationInfo(/*std::move*/(src),
                                                          /*std::move*/(dst),
                                                          relationType,
                                                          refreshtype,
                                                          0,
                                                          0);
                    append_lavic_ooda_chain_log(QStringLiteral("agent_relation_clear_tx"),
                                                QStringLiteral("driver_id=%1 mode=stored_smd sensor=%2 entity=%3 smd=%4 relation_type=%5 refreshtype=%6 usage=0")
                                                    .arg(id())
                                                    .arg(event_keytype.sensorid)
                                                    .arg(event_keytype.entityid)
                                                    .arg(event_keytype.sensingmediaid)
                                                    .arg(static_cast<int>(relationType))
                                                    .arg(static_cast<int>(refreshtype)));
                }
                if(event_keytype.sensingmediaid == 0)
                {
                    ::msg::AgentRelationInfo::msg_AgentInfo src;
                    src.set_agentid(QString::number(event_keytype.sensorid).toStdString());
                    src.set_sensingmediaid(QString::number(relationType).toStdString());

                    ::msg::AgentRelationInfo::msg_AgentInfo dst;
                    dst.set_agentid(QString::number(event_keytype.entityid).toStdString());
                    dst.set_sensingmediaid(QString::number(relationType).toStdString());

                    m_pTransTool->updateAgentRelationInfo(/*std::move*/(src),
                                                          /*std::move*/(dst),
                                                          relationType,
                                                          refreshtype,
                                                          0,
                                                          0);
                    append_lavic_ooda_chain_log(QStringLiteral("agent_relation_clear_tx"),
                                                QStringLiteral("driver_id=%1 mode=relation_type_smd sensor=%2 entity=%3 smd=%4 relation_type=%5 refreshtype=%6 usage=0")
                                                    .arg(id())
                                                    .arg(event_keytype.sensorid)
                                                    .arg(event_keytype.entityid)
                                                    .arg(relationType)
                                                    .arg(static_cast<int>(relationType))
                                                    .arg(static_cast<int>(refreshtype)));
                }
            }
            _relationsmap_itor++;
        }
        itor++;
    }
    m_agentrelation.clear();
    append_lavic_ooda_chain_log(QStringLiteral("agent_relation_clear_end"),
                                QStringLiteral("driver_id=%1 key_count=0 relation_count=0")
                                    .arg(id()));
}



std::list<UINT64> AgentDataDriver::delay_trigger_eventids() const
{
    return m_delay_trigger_eventids;
}


void AgentDataDriver::add_delay_trigger_eventid(const UINT64 &eventid)
{
    m_delay_trigger_eventids.push_back(eventid);
}

void AgentDataDriver::remove_delay_trigger_eventid(const UINT64 &eventid)
{
    m_delay_trigger_eventids.remove(eventid);
    //    auto itor = std::find_if(m_delay_trigger_eventids.begin(),
    //                             m_delay_trigger_eventids.end(),[&eventid](const std::list<UINT64>::value_type &vt){
    //                                 return vt == eventid;
    //                             });
    //    if(itor != m_delay_trigger_eventids.end())
    //    {
    //        m_delay_trigger_eventids.erase(itor);
    //    }
}

void AgentDataDriver::clear_delay_trigger_eventids()
{
    m_delay_trigger_eventids.clear();
}

AgentDataDriver::E_AGENT_TYPE AgentDataDriver::eagentType() const
{
    return m_eagentType;
}
