#pragma execution_character_set("utf-8")
#include "tbb/concurrent_hash_map.h"
#include "tbb/blocked_range.h"
#include "tbb/parallel_for.h"
#include "agentdatadriver.h"
#include "driverpool.h"
#include "../../runtime-control/RuntimeControl.h"
#include "phosdatadriver.h"
#include "gaeactor_transmit_define.h"
#include "InstagentGlobals.h"
#include "gaeactorhub_globals.h"
#include "InstagentPool.h"
#include "GengineCommon.h"
#include "snowflake.h"

#include "GaeaComm.h"
#include "GaeaCommGlobals.h"
#include "../configmanager.h"
#include "../gaeactor_hub_instance.h"

#include "transmittool.h"
#include "./src/OriginalDateTime.h"
#include "InstagentVariables.h"
#include "Instagent.h"
#include "DynamicsBase.h"
#include "InstagentVariablePool.h"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "easy/profiler.h"
#include "loghelper.h"
#include "./src/OriginalThread.h"

#include "Instagent.h"
#include "InstagentScript/InstagentAxnScript.h"

#include "settingsconfig.h"
#include "InstagentVariablePool.h"
#include "InstagentVariable.h"
#include "eventdriverparamdefine.h"
#include "ConnectionGraph.h"
#include "base_define.h"
#include "runningmodeconfig.h"

#include "InstagentScript/ScenarioLifecycleCtrlsScript.h"
#include "proto/protoc/CustomTransInfo.pb.h"
#include "comm_cluster_service_manager_interface.h"
#ifdef USING_SENSORCLUSTERSERVICE_EXPORT_LIB
#include "sensor_cluster_service_manager_interface.h"
#endif
#ifdef USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB
#include "CommPhysicsLayerService_interface.h"
#endif
#include "CognitiveClusterServiceManager_interface.h"
#include "DoctrineClusterService_interface.h"
#include "InstSensingMediaSettingsBase.h"
#include "InstSensingMediaPhysics.h"
#include "InstSensingMedia.h"
#include "FreqHoppingBase.h"
#include "GainGraphBase.h"
#include "PropagatorBase.h"
#include "InstagentUtilities.h"

#include "RadioNoiseService.h"
#include "script/AgentHandle.h"
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QMutexLocker>
#include <QTextStream>
#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <limits>
#include <map>
#include <tuple>
#include <unordered_set>
#include <vector>
#include <QCryptographicHash>
#include <cmath>
#include <mutex>

#ifndef LAVIC_OODA_CHAIN_LOG_COMPILED
#define LAVIC_OODA_CHAIN_LOG_COMPILED 0
#endif

#if LAVIC_OODA_CHAIN_LOG_COMPILED
#define LAVIC_GAEA841_TRACE_STREAM std::cout
#else
#define LAVIC_GAEA841_TRACE_STREAM if(false) std::cout
#endif

namespace {
bool is_echo_remove_event(const tagEventDealItem &eventdata)
{
    return eventdata.m_process_type == E_EVENT_PROCESS_TYPE_EVENT &&
           eventdata.eventitem.m_eventType == E_EVENT_MODE_REMOVE &&
           eventdata.eventitem.m_eventinfo.m_sensorproprety.PARAM_wave_usage == ifldmd::WAVE_PTY_USAGE_ECHOSENSE;
}

bool should_trace_ooda_remove_smd_event(const BaseDataDriver::tagEventItem &eventItem)
{
    return LAVIC_OODA_CHAIN_LOG_COMPILED &&
           (eventItem.m_eventType == E_EVENT_MODE_REMOVE ||
            eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_usage == ifldmd::WAVE_PTY_USAGE_ECHOSENSE);
}
}
#ifdef WIN32 //Windows
#include <WinSock2.h>
#include <Windows.h>
#else
#include <stdio.h>
#include <unistd.h>
#endif

#ifdef Q_OS_WIN32
#elif defined(Q_OS_LINUX)
int memcpy_s(void *det, size_t detSize, const void * src, size_t srcSize)
{
    uint8_t errorcode = 0;
    if (srcSize > detSize || src == NULL || det == NULL)
    {
        if (srcSize > detSize)
        {
            memcpy(det, src, detSize-1);
        }
        else if (src == NULL || det == NULL)
        {
            errorcode = 2;
        }
        return -1;
    }
    else
    {
        memcpy(det, src, srcSize);
    }
    return 1;
}
#endif

namespace {
constexpr UINT64 kDefaultRuntimePublishIntervalMs = 33;
#ifndef LAVIC_OODA_CHAIN_LOG_COMPILED
#define LAVIC_OODA_CHAIN_LOG_COMPILED 0
#endif

UINT64 lavic_env_uint64(const char* name, UINT64 default_value, UINT64 min_value, UINT64 max_value)
{
    const char* value = std::getenv(name);
    if(value && value[0] != '\0')
    {
        char* end = nullptr;
        const unsigned long long parsed = std::strtoull(value, &end, 10);
        if(end != value)
        {
            const UINT64 clamped = static_cast<UINT64>(parsed);
            return std::min(max_value, std::max(min_value, clamped));
        }
    }
    return default_value;
}

bool lavic_env_enabled(const char* name)
{
    const char* value = std::getenv(name);
    if(value == nullptr)
    {
        return false;
    }
    const QString text = QString::fromLocal8Bit(value).trimmed().toLower();
    return !(text.isEmpty() || text == QStringLiteral("0") || text == QStringLiteral("false") || text == QStringLiteral("off"));
}

bool lavic_env_disabled(const char* name)
{
    const char* value = std::getenv(name);
    if(value == nullptr)
    {
        return false;
    }
    const QString text = QString::fromLocal8Bit(value).trimmed().toLower();
    return text == QStringLiteral("0") ||
           text == QStringLiteral("false") ||
           text == QStringLiteral("off") ||
           text == QStringLiteral("no");
}

bool lavic_runtime_event_ws_enabled()
{
    return !lavic_env_disabled("LAVIC_RUNTIME_EVENT_WS");
}

bool lavic_runtime_event_ws_throttle_enabled()
{
    return !lavic_env_disabled("LAVIC_RUNTIME_EVENT_WS_THROTTLE");
}

UINT64 lavic_runtime_event_ws_interval_ms()
{
    return lavic_env_uint64("LAVIC_RUNTIME_EVENT_WS_INTERVAL_MS", 200, 33, 2000);
}

bool lavic_event_mode_needs_immediate_ws(const E_EVENT_MODE event_type)
{
    return event_type == E_EVENT_MODE_ADD ||
           event_type == E_EVENT_MODE_REMOVE ||
           event_type == E_EVENT_MODE_NULL;
}

bool lavic_event_payload_needs_immediate_ws(const INT32 datatype, const BYTE* payload, const UINT32 payload_len)
{
    if(payload == nullptr || payload_len == 0)
    {
        return true;
    }

    if(datatype == E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_EVENT)
    {
        if(payload_len < sizeof(transeventlistdata))
        {
            return true;
        }
        const auto* event_data = reinterpret_cast<const transeventlistdata*>(payload);
        return lavic_event_mode_needs_immediate_ws(event_data->eventType);
    }

    if(datatype == E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_EVENT_ARRAY)
    {
        if(payload_len < sizeof(transeventlistdatasimple) ||
           payload_len % sizeof(transeventlistdatasimple) != 0)
        {
            return true;
        }
        const UINT32 count = payload_len / sizeof(transeventlistdatasimple);
        const auto* events = reinterpret_cast<const transeventlistdatasimple*>(payload);
        for(UINT32 index = 0; index < count; ++index)
        {
            if(lavic_event_mode_needs_immediate_ws(events[index].eventType))
            {
                return true;
            }
        }
    }

    return false;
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

ifldmd::InstSensingMedia *lavic_find_associated_echosense_smd(iagnt::Instagent *agent,
                                                              const TYPE_ULID &source_agent_id,
                                                              const ifldmd::SensingMediaIdType &source_modsig_id,
                                                              const ifldmd::SensingMediaIdType &source_smd_id)
{
    if(!agent)
    {
        return nullptr;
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

    append_association_key(source_agent_id, source_modsig_id);
    append_association_key(source_agent_id, source_smd_id);
    append_association_key(static_cast<TYPE_ULID>(0), source_modsig_id);
    append_association_key(static_cast<TYPE_ULID>(0), source_smd_id);

    ifldmd::InstSensingMedia *generic_echo_smd = nullptr;
    const auto smdlist = agent->sensingmedia_indexes();
    auto sensingmedia_indexes_itor = smdlist.begin();
    while(sensingmedia_indexes_itor != smdlist.end())
    {
        const ifldmd::SensingMediaIdType &candidate_modsig_id = sensingmedia_indexes_itor->first;
        ifldmd::InstSensingMedia *smd = agent->sensingmedia_or_null(candidate_modsig_id);
        sensingmedia_indexes_itor++;

        if(!smd || smd->usage_type() != ifldmd::WAVE_PTY_USAGE_ECHOSENSE)
        {
            continue;
        }

        if(source_modsig_id != 0 && smd->modulation_sig() == source_modsig_id)
        {
            return smd;
        }

        if(source_smd_id != 0 && smd->sensingmedia_ulid() == source_smd_id)
        {
            return smd;
        }

        for(const auto &association_key : association_keys)
        {
            if(smd->is_modsig_association(association_key.first, association_key.second))
            {
                return smd;
            }
        }

        if(!generic_echo_smd && lavic_is_generic_echosense_smd(smd))
        {
            generic_echo_smd = smd;
        }
    }

    return generic_echo_smd;
}

bool lavic_should_publish_event_ws_frame(const BYTE* frame, const UINT32 frame_len)
{
    if(!lavic_runtime_event_ws_enabled())
    {
        return false;
    }

    constexpr UINT32 frame_header_size = sizeof(INT32) + sizeof(UINT32);
    if(frame == nullptr || frame_len < frame_header_size)
    {
        return true;
    }

    INT32 datatype = 0;
    UINT32 payload_len = 0;
    memcpy(&datatype, frame, sizeof(INT32));
    memcpy(&payload_len, frame + sizeof(INT32), sizeof(UINT32));
    if(payload_len > frame_len - frame_header_size)
    {
        return true;
    }

    const BYTE* payload = frame + frame_header_size;
    if(lavic_event_payload_needs_immediate_ws(datatype, payload, payload_len) ||
       !lavic_runtime_event_ws_throttle_enabled())
    {
        return true;
    }

    static std::atomic<UINT64> last_publish_ms{0};
    const UINT64 now_ms = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    const UINT64 interval_ms = lavic_runtime_event_ws_interval_ms();
    UINT64 previous_ms = last_publish_ms.load(std::memory_order_relaxed);
    while(previous_ms == 0 || now_ms - previous_ms >= interval_ms)
    {
        if(last_publish_ms.compare_exchange_weak(previous_ms,
                                                 now_ms,
                                                 std::memory_order_relaxed,
                                                 std::memory_order_relaxed))
        {
            return true;
        }
    }
    return false;
}

bool lavic_runtime_step_trace_log_enabled()
{
    return lavic_env_enabled("LAVIC_RUNTIME_STEP_TRACE_LOG");
}

UINT64 lavic_step_force_recover_ms()
{
    static const UINT64 threshold_ms = []() {
        const char* value = std::getenv("LAVIC_STEP_FORCE_RECOVER_MS");
        if(value && value[0] != '\0')
        {
            char* end = nullptr;
            const unsigned long long parsed = std::strtoull(value, &end, 10);
            if(end != value && parsed >= 100ULL)
            {
                return static_cast<UINT64>(parsed);
            }
        }
        return static_cast<UINT64>(5000);
    }();
    return threshold_ms;
}

UINT64 lavic_runtime_output_sync_interval_ms()
{
    return lavic_env_uint64("LAVIC_RUNTIME_OUTPUT_SYNC_INTERVAL_MS",
                            kDefaultRuntimePublishIntervalMs, 10, 1000);
}

UINT64 lavic_runtime_posatt_publish_interval_ms()
{
    return lavic_env_uint64("LAVIC_RUNTIME_POSATT_PUBLISH_INTERVAL_MS",
                            kDefaultRuntimePublishIntervalMs, 10, 1000);
}

UINT64 lavic_runtime_ecal_publish_interval_ms()
{
    return lavic_env_uint64("LAVIC_RUNTIME_ECAL_PUBLISH_INTERVAL_MS",
                            kDefaultRuntimePublishIntervalMs, 10, 1000);
}

UINT64 lavic_runtime_commstack_publish_interval_ms()
{
    return lavic_env_uint64("LAVIC_RUNTIME_COMMSTACK_PUBLISH_INTERVAL_MS",
                            kDefaultRuntimePublishIntervalMs, 10, 1000);
}

UINT64 lavic_period_action_min_interval_ms(const QString& actionkeyword)
{
    if(lavic_env_disabled("LAVIC_PERIOD_ACTION_THROTTLE"))
    {
        return 0;
    }

    const UINT64 global_min =
        lavic_env_uint64("LAVIC_PERIOD_ACTION_MIN_INTERVAL_MS", 0, 0, 60000);

    UINT64 action_min = 0;
    if(actionkeyword == QStringLiteral("NavigateToTarget"))
    {
        action_min = lavic_env_uint64("LAVIC_PERIOD_ACTION_NAVIGATE_TO_TARGET_MS",
                                      250, 0, 60000);
    }
    else if(actionkeyword == QStringLiteral("ShiftNavigation"))
    {
        action_min = lavic_env_uint64("LAVIC_PERIOD_ACTION_SHIFT_NAVIGATION_MS",
                                      250, 0, 60000);
    }
    else if(actionkeyword == QStringLiteral("RefreshHitpoint"))
    {
        action_min = lavic_env_uint64("LAVIC_PERIOD_ACTION_REFRESH_HITPOINT_MS",
                                      500, 0, 60000);
    }
    else if(actionkeyword == QStringLiteral("CheckTargetHit"))
    {
        action_min = lavic_env_uint64("LAVIC_PERIOD_ACTION_CHECK_TARGET_HIT_MS",
                                      100, 0, 60000);
    }
    else if(actionkeyword == QStringLiteral("start"))
    {
        action_min = lavic_env_uint64("LAVIC_PERIOD_ACTION_START_MS",
                                      500, 0, 60000);
    }

    return std::max(global_min, action_min);
}

INT32 lavic_effective_period_action_timeout_ms(const QString& actionkeyword, INT32 requested_timeout)
{
    if(requested_timeout <= 0)
    {
        return requested_timeout;
    }

    const UINT64 min_interval = lavic_period_action_min_interval_ms(actionkeyword);
    if(min_interval == 0)
    {
        return requested_timeout;
    }

    const UINT64 requested = static_cast<UINT64>(requested_timeout);
    const UINT64 effective = std::max(requested, min_interval);
    return static_cast<INT32>(std::min<UINT64>(effective, static_cast<UINT64>(std::numeric_limits<INT32>::max())));
}

UINT64 lavic_step_unfinished_log_interval_ms()
{
    static const UINT64 interval_ms = []() {
        const char* value = std::getenv("LAVIC_STEP_UNFINISHED_LOG_INTERVAL_MS");
        if(value && value[0] != '\0')
        {
            char* end = nullptr;
            const unsigned long long parsed = std::strtoull(value, &end, 10);
            if(end != value)
            {
                return static_cast<UINT64>(parsed);
            }
        }
        return static_cast<UINT64>(1000);
    }();
    return interval_ms;
}

bool lavic_step_force_complete_on_timeout()
{
    return lavic_env_enabled("LAVIC_STEP_FORCE_COMPLETE_ON_TIMEOUT");
}

bool lavic_step_release_log_enabled()
{
    return lavic_env_enabled("LAVIC_DEBUG_STEP_RELEASE");
}

bool lavic_ooda_chain_log_enabled()
{
    if(!LAVIC_OODA_CHAIN_LOG_COMPILED)
    {
        return false;
    }
    if(lavic_env_enabled("LAVIC_OODA_CHAIN_DISABLED"))
    {
        return false;
    }
    return lavic_env_enabled("LAVIC_OODA_CHAIN_FILE_LOG") ||
           lavic_env_enabled("LAVIC_DEBUG_OODA_CHAIN") ||
           lavic_env_enabled("LAVIC_DEBUG_COVERAGE_ECHO");
}

QString lavic_ooda_chain_log_path()
{
    const char* configured = std::getenv("LAVIC_OODA_CHAIN_LOG_FILE");
    if(configured && configured[0] != '\0')
    {
        return QString::fromLocal8Bit(configured);
    }

    const char* logDir = std::getenv("GAEACTOR_LOG_DIR");
    QString dir = (logDir && logDir[0] != '\0') ? QString::fromLocal8Bit(logDir) : QDir::currentPath();
    return QDir(dir).filePath(QStringLiteral("lavic_ooda_chain.log"));
}

qulonglong lavic_process_id()
{
#ifdef WIN32
    return static_cast<qulonglong>(GetCurrentProcessId());
#else
    return static_cast<qulonglong>(getpid());
#endif
}

void append_lavic_ooda_chain_log(const QString& stage, const QString& detail)
{
    if(!lavic_ooda_chain_log_enabled())
    {
        return;
    }

    static QMutex mutex;
    QMutexLocker locker(&mutex);

    const QString path = lavic_ooda_chain_log_path();
    QFileInfo info(path);
    QDir dir = info.dir();
    if(!dir.exists())
    {
        dir.mkpath(QStringLiteral("."));
    }

    QFile file(path);
    if(!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
    {
        return;
    }

    const qint64 now_ms = QDateTime::currentMSecsSinceEpoch();
    QTextStream stream(&file);
    stream << QDateTime::fromMSecsSinceEpoch(now_ms, Qt::UTC).toString(Qt::ISODateWithMs)
           << " pid=" << lavic_process_id()
           << " [lavic_ooda_chain] stage=" << stage
           << " " << detail
           << " utc_ms=" << now_ms << "\n";
    if(lavic_env_enabled("LAVIC_OODA_CHAIN_FLUSH_EACH_LINE"))
    {
        stream.flush();
        file.flush();
    }
}

QString describe_driver_event(const TYPE_ULID& sensorulid,
                              const TYPE_ULID& entityulid,
                              const TYPE_ULID& sensingmediaid,
                              E_EVENT_MODE eventType,
                              const EVENT_INFO& eventinfo)
{
    QString detail;
    QTextStream stream(&detail);
    stream << "event_type=" << static_cast<int>(eventType)
           << " sensor_ulid=" << sensorulid
           << " entity_ulid=" << entityulid
           << " smd_ulid_arg=" << sensingmediaid
           << " sensor_id=" << eventinfo.m_sensorid
           << " entity_id=" << eventinfo.m_entityid
           << " event_smd=" << eventinfo.m_sensingmediaid
           << " modsig=" << eventinfo.m_sensorproprety.PARAM_wave_modsig_id
           << " usage=" << static_cast<int>(eventinfo.m_sensorproprety.PARAM_wave_usage)
           << " timestamp=" << eventinfo.m_timestamp
           << " sensorinfo_pack=" << eventinfo.m_sensorproprety.PARAM_sensor_pack_index
           << " sensorinfo_ts=" << eventinfo.m_sensorproprety.PARAM_timestamp
           << " sensorinfo_sim=" << static_cast<double>(eventinfo.m_sensorproprety.PARAM_sim_timestamp) / LON_LAT_ACCURACY
           << " asim=" << static_cast<double>(eventinfo.m_sensorposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY
           << " bsim=" << static_cast<double>(eventinfo.m_entityposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY
           << " sensor_hex=" << static_cast<qulonglong>(eventinfo.m_sensorposinfo.PARAM_pos_hexidx)
           << " entity_hex=" << static_cast<qulonglong>(eventinfo.m_entityposinfo.PARAM_pos_hexidx)
           << " distance=" << eventinfo.m_distance;
    return detail;
}

QString describe_driver_event_item(const BaseDataDriver::tagEventItem& eventItem)
{
    QString detail;
    QTextStream stream(&detail);
    stream << "event_type=" << static_cast<int>(eventItem.m_eventType)
           << " deal_type=" << static_cast<int>(eventItem.m_eDealType)
           << " sensor_id=" << eventItem.m_eventinfo.m_sensorid
           << " entity_id=" << eventItem.m_eventinfo.m_entityid
           << " sensor_inst=" << eventItem.m_sensor_instagent_id
           << " entity_inst=" << eventItem.m_entity_instagent_id
           << " counterpart_inst=" << eventItem.m_counterpart_instagent_id
           << " event_sensor_id=" << eventItem.m_event_sensor_id
           << " smd_ulid=" << eventItem.m_sensingmediaid
           << " modsig=" << eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_modsig_id
           << " usage=" << static_cast<int>(eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_usage)
           << " timestamp=" << eventItem.m_eventinfo.m_timestamp
           << " sensorinfo_pack=" << eventItem.m_eventinfo.m_sensorproprety.PARAM_sensor_pack_index
           << " sensorinfo_ts=" << eventItem.m_eventinfo.m_sensorproprety.PARAM_timestamp
           << " sensorinfo_sim=" << static_cast<double>(eventItem.m_eventinfo.m_sensorproprety.PARAM_sim_timestamp) / LON_LAT_ACCURACY
           << " asim=" << static_cast<double>(eventItem.m_eventinfo.m_sensorposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY
           << " bsim=" << static_cast<double>(eventItem.m_eventinfo.m_entityposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY
           << " sensor_hex=" << static_cast<qulonglong>(eventItem.m_eventinfo.m_sensorposinfo.PARAM_pos_hexidx)
           << " entity_hex=" << static_cast<qulonglong>(eventItem.m_eventinfo.m_entityposinfo.PARAM_pos_hexidx)
           << " distance=" << eventItem.m_eventinfo.m_distance
           << " sensor_ulid_type=" << static_cast<int>(eventItem.m_sensorulidType)
           << " entity_ulid_type=" << static_cast<int>(eventItem.m_entityulidType);
    return detail;
}

QString describe_event_processor_stats(const threadpoolutils::DriverPoolEventProcessor<tagEventDealItem>::EventProcessorStats& stats)
{
    return QStringLiteral("need=%1 claimed=%2 finished=%3 active=%4 max_workers=%5 can_next=%6 worker_empty=%7 cancelled=%8 pending=%9 batch_gen=%10 completion_gen=%11")
        .arg(stats.need_deal_num)
        .arg(stats.data_deal_index)
        .arg(stats.data_deal_index_finished)
        .arg(stats.active_workers)
        .arg(stats.max_workers)
        .arg(stats.can_next_step ? 1 : 0)
        .arg(stats.worker_queue_empty ? 1 : 0)
        .arg(stats.event_batch_cancelled ? 1 : 0)
        .arg(static_cast<qulonglong>(stats.pending_driver_queue_size))
        .arg(stats.batch_generation)
        .arg(stats.completion_generation);
}

void set_filter_reason(QString* reason, const QString& value)
{
    if(reason && reason->isEmpty())
    {
        *reason = value;
    }
}

struct LavicCoverageTrackKey
{
    TYPE_ULID sensor_ulid = 0;
    TYPE_ULID sensingmedia_ulid = 0;
    TYPE_ULID modsig = 0;
    quint8 usage = 0;

    bool operator<(const LavicCoverageTrackKey& other) const
    {
        return std::tie(sensor_ulid, sensingmedia_ulid, modsig, usage) <
               std::tie(other.sensor_ulid, other.sensingmedia_ulid, other.modsig, other.usage);
    }
};

struct LavicCoverageFrameId
{
    quint64 sensor_pack_index = 0;
    quint64 sensor_timestamp = 0;
    quint64 sensor_sim_timestamp = 0;

    bool operator<(const LavicCoverageFrameId& other) const
    {
        return std::tie(sensor_pack_index, sensor_timestamp, sensor_sim_timestamp) <
               std::tie(other.sensor_pack_index, other.sensor_timestamp, other.sensor_sim_timestamp);
    }

    bool operator==(const LavicCoverageFrameId& other) const
    {
        return sensor_pack_index == other.sensor_pack_index &&
               sensor_timestamp == other.sensor_timestamp &&
               sensor_sim_timestamp == other.sensor_sim_timestamp;
    }
};

struct LavicCoverageFrameKey
{
    LavicCoverageTrackKey track_key;
    LavicCoverageFrameId frame_id;

    bool operator<(const LavicCoverageFrameKey& other) const
    {
        return std::tie(track_key, frame_id) < std::tie(other.track_key, other.frame_id);
    }
};

struct LavicCoverageFrameSnapshot
{
    std::map<TYPE_ULID, EVENT_INFO> targets;
    EVENT_INFO sample_event{};
    LavicCoverageFrameId frame_id{};
    bool has_sample = false;
    bool has_frame_id = false;
};

struct LavicCoverageRemoveEvent
{
    LavicCoverageTrackKey key;
    TYPE_ULID target_ulid = 0;
    EVENT_INFO eventinfo{};
    quint64 previous_size = 0;
    quint64 current_size = 0;
    quint32 missing_frames = 0;
};

struct LavicCoveragePendingFrames
{
    std::map<LavicCoverageFrameId, LavicCoverageFrameSnapshot> frames;
    LavicCoverageFrameId last_finalized_frame_id{};
    bool has_last_finalized_frame_id = false;
};

struct LavicCoverageTargetState
{
    EVENT_INFO eventinfo{};
    quint32 missing_frames = 0;
};

constexpr quint32 kLavicCoverageRemoveConfirmFrames = 3;
constexpr size_t kLavicCoverageFrameFinalizeLag = 3;

std::map<LavicCoverageTrackKey, std::map<TYPE_ULID, LavicCoverageTargetState>>& lavic_coverage_active_targets()
{
    static std::map<LavicCoverageTrackKey, std::map<TYPE_ULID, LavicCoverageTargetState>> active_targets;
    return active_targets;
}

std::map<LavicCoverageTrackKey, LavicCoveragePendingFrames>& lavic_coverage_pending_frames()
{
    static std::map<LavicCoverageTrackKey, LavicCoveragePendingFrames> pending_frames;
    return pending_frames;
}

QMutex& lavic_coverage_active_targets_mutex()
{
    static QMutex mutex;
    return mutex;
}

bool lavic_is_echo_source_usage(const quint8 usage)
{
    return usage == static_cast<quint8>(ifldmd::WAVE_PTY_USAGE_DETECTION) ||
           usage == static_cast<quint8>(ifldmd::WAVE_PTY_USAGE__INFRARED) ||
           usage == static_cast<quint8>(ifldmd::WAVE_PTY_USAGE_SHOCKWAVE);
}

bool lavic_should_track_coverage_event(const E_EVENT_MODE eventType, const EVENT_INFO& eventinfo)
{
    if(!runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT())
    {
        return false;
    }

    const quint8 usage = static_cast<quint8>(eventinfo.m_sensorproprety.PARAM_wave_usage);
    if(!lavic_is_echo_source_usage(usage))
    {
        return false;
    }

    if(eventinfo.m_sensorproprety.PARAM_sensor_pack_index == 0)
    {
        return false;
    }

    return eventType == E_EVENT_MODE_ADD ||
           eventType == E_EVENT_MODE_UPDATE ||
           eventType == E_EVENT_MODE_REMOVE;
}

LavicCoverageTrackKey lavic_make_coverage_track_key(const TYPE_ULID& sensorulid,
                                                    const TYPE_ULID& sensingmediaid,
                                                    const EVENT_INFO& eventinfo)
{
    LavicCoverageTrackKey key;
    key.sensor_ulid = sensorulid != 0 ? sensorulid : eventinfo.m_sensorid;
    key.sensingmedia_ulid = sensingmediaid != 0 ? sensingmediaid : eventinfo.m_sensingmediaid;
    key.modsig = eventinfo.m_sensorproprety.PARAM_wave_modsig_id;
    key.usage = static_cast<quint8>(eventinfo.m_sensorproprety.PARAM_wave_usage);
    return key;
}

LavicCoverageFrameId lavic_make_coverage_frame_id(const EVENT_INFO& eventinfo)
{
    LavicCoverageFrameId frame_id;
    frame_id.sensor_pack_index = eventinfo.m_sensorproprety.PARAM_sensor_pack_index;
    frame_id.sensor_timestamp = eventinfo.m_sensorproprety.PARAM_timestamp;
    frame_id.sensor_sim_timestamp = eventinfo.m_sensorproprety.PARAM_sim_timestamp;
    return frame_id;
}

QString lavic_coverage_frame_id_detail(const LavicCoverageFrameId& frame_id)
{
    return QStringLiteral("pack=%1 ts=%2 sim=%3")
        .arg(frame_id.sensor_pack_index)
        .arg(frame_id.sensor_timestamp)
        .arg(static_cast<double>(frame_id.sensor_sim_timestamp) / LON_LAT_ACCURACY);
}

bool lavic_coverage_frame_id_newer(const LavicCoverageFrameId& incoming,
                                   const LavicCoverageFrameId& current)
{
    if(incoming.sensor_pack_index != current.sensor_pack_index)
    {
        return incoming.sensor_pack_index > current.sensor_pack_index;
    }
    if(incoming.sensor_timestamp != current.sensor_timestamp)
    {
        return incoming.sensor_timestamp > current.sensor_timestamp;
    }
    return incoming.sensor_sim_timestamp > current.sensor_sim_timestamp;
}

void lavic_remember_coverage_frame_seen(std::map<LavicCoverageFrameKey, LavicCoverageFrameSnapshot>& frames,
                                        const LavicCoverageFrameKey& frame_key,
                                        const EVENT_INFO& eventinfo)
{
    auto& frame = frames[frame_key];
    frame.frame_id = frame_key.frame_id;
    frame.has_frame_id = true;
    const bool sample_newer = !frame.has_sample ||
        eventinfo.m_sensorproprety.PARAM_timestamp > frame.sample_event.m_sensorproprety.PARAM_timestamp ||
        eventinfo.m_timestamp > frame.sample_event.m_timestamp;
    if(sample_newer)
    {
        frame.sample_event = eventinfo;
        frame.has_sample = true;
    }
}

void lavic_remember_coverage_frame_target(std::map<LavicCoverageFrameKey, LavicCoverageFrameSnapshot>& frames,
                                          const LavicCoverageFrameKey& frame_key,
                                          const TYPE_ULID& target_ulid,
                                          const EVENT_INFO& eventinfo)
{
    if(target_ulid == 0)
    {
        return;
    }

    lavic_remember_coverage_frame_seen(frames, frame_key, eventinfo);
    frames[frame_key].targets[target_ulid] = eventinfo;
}

void lavic_merge_coverage_snapshot(LavicCoverageFrameSnapshot& dst,
                                   const LavicCoverageFrameSnapshot& src)
{
    if(src.has_frame_id)
    {
        dst.frame_id = src.frame_id;
        dst.has_frame_id = true;
    }

    if(src.has_sample)
    {
        const bool sample_newer = !dst.has_sample ||
            src.sample_event.m_sensorproprety.PARAM_timestamp > dst.sample_event.m_sensorproprety.PARAM_timestamp ||
            src.sample_event.m_timestamp > dst.sample_event.m_timestamp;
        if(sample_newer)
        {
            dst.sample_event = src.sample_event;
            dst.has_sample = true;
        }
    }

    for(const auto& target_item : src.targets)
    {
        dst.targets[target_item.first] = target_item.second;
    }
}

void lavic_forget_coverage_active_target(const LavicCoverageTrackKey& key,
                                         const TYPE_ULID& target_ulid,
                                         const EVENT_INFO& eventinfo)
{
    if(target_ulid == 0)
    {
        return;
    }

    QMutexLocker locker(&lavic_coverage_active_targets_mutex());
    auto key_itor = lavic_coverage_active_targets().find(key);
    bool erased = false;
    quint64 remaining = 0;
    if(key_itor != lavic_coverage_active_targets().end())
    {
        erased = key_itor->second.erase(target_ulid) > 0;
        remaining = static_cast<quint64>(key_itor->second.size());
        if(key_itor->second.empty())
        {
            lavic_coverage_active_targets().erase(key_itor);
        }
    }

    auto pending_itor = lavic_coverage_pending_frames().find(key);
    if(pending_itor != lavic_coverage_pending_frames().end())
    {
        for(auto& pending_frame : pending_itor->second.frames)
        {
            pending_frame.second.targets.erase(target_ulid);
        }
    }

    if(erased)
    {
        append_lavic_ooda_chain_log(QStringLiteral("coverage_frame_active_forget"),
                                    QStringLiteral("sensor=%1 source_smd=%2 modsig=%3 usage=%4 target=%5 remaining=%6 event_ts=%7 sensorinfo_ts=%8")
                                        .arg(key.sensor_ulid)
                                        .arg(key.sensingmedia_ulid)
                                        .arg(key.modsig)
                                        .arg(static_cast<int>(key.usage))
                                        .arg(target_ulid)
                                        .arg(remaining)
                                        .arg(eventinfo.m_timestamp)
                                        .arg(eventinfo.m_sensorproprety.PARAM_timestamp));
    }
}

void lavic_finalize_coverage_frame_locked(const LavicCoverageTrackKey& key,
                                          const LavicCoverageFrameSnapshot& frame,
                                          std::vector<LavicCoverageRemoveEvent>& removes)
{
    auto& active_targets = lavic_coverage_active_targets()[key];
    const quint64 previous_size = static_cast<quint64>(active_targets.size());
    const quint64 current_size = static_cast<quint64>(frame.targets.size());
    const auto remove_count_before_frame = removes.size();
    quint64 missing_mark_count = 0;
    quint64 reset_count = 0;

    for(const auto& frame_target : frame.targets)
    {
        auto& state = active_targets[frame_target.first];
        if(state.missing_frames > 0)
        {
            ++reset_count;
            append_lavic_ooda_chain_log(QStringLiteral("coverage_frame_absent_reset"),
                                        QStringLiteral("sensor=%1 source_smd=%2 modsig=%3 usage=%4 target=%5 missing_frames=%6 frame=[%7]")
                                            .arg(key.sensor_ulid)
                                            .arg(key.sensingmedia_ulid)
                                            .arg(key.modsig)
                                            .arg(static_cast<int>(key.usage))
                                            .arg(frame_target.first)
                                            .arg(state.missing_frames)
                                            .arg(frame.has_frame_id ? lavic_coverage_frame_id_detail(frame.frame_id) : QStringLiteral("none")));
        }
        state.eventinfo = frame_target.second;
        state.missing_frames = 0;
    }

    std::vector<TYPE_ULID> targets_to_erase;
    for(auto& active_item : active_targets)
    {
        if(frame.targets.find(active_item.first) != frame.targets.end())
        {
            continue;
        }

        ++active_item.second.missing_frames;
        ++missing_mark_count;
        append_lavic_ooda_chain_log(QStringLiteral("coverage_frame_absent_mark"),
                                    QStringLiteral("sensor=%1 source_smd=%2 modsig=%3 usage=%4 target=%5 missing_frames=%6 confirm_frames=%7 frame=[%8] previous=%9 current=%10")
                                        .arg(key.sensor_ulid)
                                        .arg(key.sensingmedia_ulid)
                                        .arg(key.modsig)
                                        .arg(static_cast<int>(key.usage))
                                        .arg(active_item.first)
                                        .arg(active_item.second.missing_frames)
                                        .arg(kLavicCoverageRemoveConfirmFrames)
                                        .arg(frame.has_frame_id ? lavic_coverage_frame_id_detail(frame.frame_id) : QStringLiteral("none"))
                                        .arg(previous_size)
                                        .arg(current_size));
        if(active_item.second.missing_frames < kLavicCoverageRemoveConfirmFrames)
        {
            continue;
        }

        LavicCoverageRemoveEvent remove;
        remove.key = key;
        remove.target_ulid = active_item.first;
        remove.eventinfo = active_item.second.eventinfo;
        remove.previous_size = previous_size;
        remove.current_size = current_size;
        remove.missing_frames = active_item.second.missing_frames;
        if(frame.has_sample)
        {
            remove.eventinfo.m_sensorid = frame.sample_event.m_sensorid;
            remove.eventinfo.m_sensingmediaid = frame.sample_event.m_sensingmediaid;
            remove.eventinfo.m_sensorposinfo = frame.sample_event.m_sensorposinfo;
            remove.eventinfo.m_sensorproprety = frame.sample_event.m_sensorproprety;
            remove.eventinfo.m_timestamp = frame.sample_event.m_timestamp;
        }
        append_lavic_ooda_chain_log(QStringLiteral("coverage_frame_absent_confirm_remove"),
                                    QStringLiteral("sensor=%1 source_smd=%2 modsig=%3 usage=%4 target=%5 missing_frames=%6 frame=[%7]")
                                        .arg(key.sensor_ulid)
                                        .arg(key.sensingmedia_ulid)
                                        .arg(key.modsig)
                                        .arg(static_cast<int>(key.usage))
                                        .arg(active_item.first)
                                        .arg(active_item.second.missing_frames)
                                        .arg(frame.has_frame_id ? lavic_coverage_frame_id_detail(frame.frame_id) : QStringLiteral("none")));
        removes.push_back(std::move(remove));
        targets_to_erase.push_back(active_item.first);
    }

    for(const auto& target_ulid : targets_to_erase)
    {
        active_targets.erase(target_ulid);
    }

    const quint64 active_after = static_cast<quint64>(active_targets.size());
    if(active_targets.empty())
    {
        lavic_coverage_active_targets().erase(key);
    }

    append_lavic_ooda_chain_log(QStringLiteral("coverage_frame_state_update"),
                                QStringLiteral("sensor=%1 source_smd=%2 modsig=%3 usage=%4 previous=%5 current=%6 active_after=%7 absent_marks=%8 absent_resets=%9 removes=%10 confirm_frames=%11 frame=[%12] sample_ts=%13 sample_sim=%14")
                                    .arg(key.sensor_ulid)
                                    .arg(key.sensingmedia_ulid)
                                    .arg(key.modsig)
                                    .arg(static_cast<int>(key.usage))
                                    .arg(previous_size)
                                    .arg(current_size)
                                    .arg(active_after)
                                    .arg(missing_mark_count)
                                    .arg(reset_count)
                                    .arg(static_cast<qulonglong>(removes.size() - remove_count_before_frame))
                                    .arg(kLavicCoverageRemoveConfirmFrames)
                                    .arg(frame.has_frame_id ? lavic_coverage_frame_id_detail(frame.frame_id) : QStringLiteral("none"))
                                    .arg(frame.has_sample ? frame.sample_event.m_sensorproprety.PARAM_timestamp : 0)
                                    .arg(frame.has_sample ? static_cast<double>(frame.sample_event.m_sensorproprety.PARAM_sim_timestamp) / LON_LAT_ACCURACY : 0.0));
}

std::vector<LavicCoverageRemoveEvent> lavic_merge_coverage_frames_and_collect_removes(const std::map<LavicCoverageFrameKey, LavicCoverageFrameSnapshot>& frames)
{
    std::vector<LavicCoverageRemoveEvent> removes;
    if(frames.empty())
    {
        return removes;
    }

    QMutexLocker locker(&lavic_coverage_active_targets_mutex());
    for(const auto& frame_item : frames)
    {
        const auto& key = frame_item.first.track_key;
        const auto& incoming_frame = frame_item.second;
        if(!incoming_frame.has_frame_id)
        {
            continue;
        }

        auto& pending = lavic_coverage_pending_frames()[key];
        if(pending.has_last_finalized_frame_id &&
           !lavic_coverage_frame_id_newer(incoming_frame.frame_id, pending.last_finalized_frame_id))
        {
            append_lavic_ooda_chain_log(QStringLiteral("coverage_frame_stale_skip"),
                                        QStringLiteral("sensor=%1 source_smd=%2 modsig=%3 usage=%4 incoming=[%5] last_finalized=[%6] incoming_current=%7")
                                            .arg(key.sensor_ulid)
                                            .arg(key.sensingmedia_ulid)
                                            .arg(key.modsig)
                                            .arg(static_cast<int>(key.usage))
                                            .arg(lavic_coverage_frame_id_detail(incoming_frame.frame_id))
                                            .arg(lavic_coverage_frame_id_detail(pending.last_finalized_frame_id))
                                            .arg(static_cast<qulonglong>(incoming_frame.targets.size())));
            continue;
        }

        auto pending_frame_itor = pending.frames.find(incoming_frame.frame_id);
        if(pending_frame_itor == pending.frames.end())
        {
            pending.frames.emplace(incoming_frame.frame_id, incoming_frame);
            append_lavic_ooda_chain_log(QStringLiteral("coverage_frame_pending_start"),
                                        QStringLiteral("sensor=%1 source_smd=%2 modsig=%3 usage=%4 current=%5 pending_frames=%6 finalize_lag=%7 frame=[%8]")
                                            .arg(key.sensor_ulid)
                                            .arg(key.sensingmedia_ulid)
                                            .arg(key.modsig)
                                            .arg(static_cast<int>(key.usage))
                                            .arg(static_cast<qulonglong>(incoming_frame.targets.size()))
                                            .arg(static_cast<qulonglong>(pending.frames.size()))
                                            .arg(static_cast<qulonglong>(kLavicCoverageFrameFinalizeLag))
                                            .arg(lavic_coverage_frame_id_detail(incoming_frame.frame_id)));
        }
        else
        {
            const auto before_size = pending_frame_itor->second.targets.size();
            lavic_merge_coverage_snapshot(pending_frame_itor->second, incoming_frame);
            append_lavic_ooda_chain_log(QStringLiteral("coverage_frame_pending_merge"),
                                        QStringLiteral("sensor=%1 source_smd=%2 modsig=%3 usage=%4 previous_current=%5 merged_current=%6 pending_frames=%7 frame=[%8]")
                                            .arg(key.sensor_ulid)
                                            .arg(key.sensingmedia_ulid)
                                            .arg(key.modsig)
                                            .arg(static_cast<int>(key.usage))
                                            .arg(static_cast<qulonglong>(before_size))
                                            .arg(static_cast<qulonglong>(pending_frame_itor->second.targets.size()))
                                            .arg(static_cast<qulonglong>(pending.frames.size()))
                                            .arg(lavic_coverage_frame_id_detail(incoming_frame.frame_id)));
        }

        while(pending.frames.size() > kLavicCoverageFrameFinalizeLag)
        {
            auto finalize_itor = pending.frames.begin();
            const auto finalize_frame = finalize_itor->second;
            const auto newest_frame_id = pending.frames.rbegin()->first;
            append_lavic_ooda_chain_log(QStringLiteral("coverage_frame_pending_advance"),
                                        QStringLiteral("sensor=%1 source_smd=%2 modsig=%3 usage=%4 finalize=[%5] newest=[%6] finalize_current=%7 newest_current=%8 pending_frames=%9 finalize_lag=%10")
                                            .arg(key.sensor_ulid)
                                            .arg(key.sensingmedia_ulid)
                                            .arg(key.modsig)
                                            .arg(static_cast<int>(key.usage))
                                            .arg(lavic_coverage_frame_id_detail(finalize_frame.frame_id))
                                            .arg(lavic_coverage_frame_id_detail(newest_frame_id))
                                            .arg(static_cast<qulonglong>(finalize_frame.targets.size()))
                                            .arg(static_cast<qulonglong>(pending.frames.rbegin()->second.targets.size()))
                                            .arg(static_cast<qulonglong>(pending.frames.size()))
                                            .arg(static_cast<qulonglong>(kLavicCoverageFrameFinalizeLag)));
            lavic_finalize_coverage_frame_locked(key, finalize_frame, removes);
            pending.last_finalized_frame_id = finalize_frame.frame_id;
            pending.has_last_finalized_frame_id = true;
            pending.frames.erase(finalize_itor);
        }
    }

    return removes;
}

void lavic_log_coverage_diff_remove(const LavicCoverageRemoveEvent& remove_event, bool source_frame)
{
    append_lavic_ooda_chain_log(QStringLiteral("coverage_frame_diff_remove"),
                                QStringLiteral("sensor=%1 source_smd=%2 modsig=%3 usage=%4 target=%5 previous=%6 current=%7 missing_frames=%8 event_ts=%9 sensorinfo_ts=%10 source_frame=%11")
                                    .arg(remove_event.key.sensor_ulid)
                                    .arg(remove_event.key.sensingmedia_ulid)
                                    .arg(remove_event.key.modsig)
                                    .arg(static_cast<int>(remove_event.key.usage))
                                    .arg(remove_event.target_ulid)
                                    .arg(remove_event.previous_size)
                                    .arg(remove_event.current_size)
                                    .arg(remove_event.missing_frames)
                                    .arg(remove_event.eventinfo.m_timestamp)
                                    .arg(remove_event.eventinfo.m_sensorproprety.PARAM_timestamp)
                                    .arg(source_frame ? 1 : 0));
}

constexpr UINT64 kRuntimeOutputSyncIntervalMs = 100;
constexpr UINT64 kRuntimeEcalPublishIntervalMs = 100;
constexpr UINT64 kRuntimeCommStackPublishIntervalMs = 50;

constexpr const char* kPointExecutorId = "exec.uavctbr.point_flight";
constexpr const char* kPointContractId = "contract.uavctbr.point_flight.v1";
constexpr const char* kPointActionKeyword = "uavctbr_point_flight";
constexpr const char* kLegacyMixedExecutorId = "exec.legacy.mixed_params";
constexpr const char* kLegacyMixedContractId = "contract.legacy.mixed_params.v1";
constexpr const char* kLegacyLaunchExecutorId = "exec.legacy.launch";
constexpr const char* kLegacyLaunchContractId = "contract.legacy.launch.v1";
constexpr const char* kLegacyLaunchActionKeyword = "wTWpSCUl";

struct AgentCommandLedgerRecord
{
    QJsonObject status;
    QJsonArray events;
    QString agentId;
    QString dynKeyword;
    int expectedDynMode = -1;
    UINT64 acceptedAtMs = 0;
    UINT64 timeoutMs = 0;
    bool directDynamics = false;
    bool directAction = false;
    QString actionKeyword;
    QString targetId;
    bool launchTracked = false;
    bool launchInitiallyMounted = false;
    bool launchStarted = false;
    UINT64 launchConfirmationTimeoutMs = 15000;
    bool projectileTerminal = false;
    std::unordered_set<std::string> physicalHitBaselineTargetIds;
};

std::unordered_map<std::string, AgentCommandLedgerRecord>& agentCommandLedger()
{
    static std::unordered_map<std::string, AgentCommandLedgerRecord> ledger;
    return ledger;
}

std::mutex& agentCommandLedgerMutex()
{
    static std::mutex mutex;
    return mutex;
}

QString oatppToQString(const oatpp::String& value)
{
    return value ? QString::fromStdString(value->c_str()) : QString();
}

QString compactJson(const QJsonObject& obj)
{
    return QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Compact));
}

QString commandIdFromJson(const QJsonObject& command)
{
    const QString commandId = command.value("commandId").toString().trimmed();
    return commandId.isEmpty() ? QStringLiteral("unknown-command") : commandId;
}

QString currentCommandTimestamp()
{
    return QString::number(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
}

QJsonArray stringArray(std::initializer_list<const char*> values)
{
    QJsonArray result;
    for (const char* value : values) {
        result.append(QString::fromUtf8(value));
    }
    return result;
}

QJsonObject dispatchJson(const QString& kind, bool directCapable, bool legacyFallback)
{
    return QJsonObject{
        { "kind", kind },
        { "directCapable", directCapable },
        { "legacyFallback", legacyFallback }
    };
}

QJsonObject retryPolicyJson(bool agentMayRetry, bool retryRequiresNewCommandId)
{
    return QJsonObject{
        { "agentMayRetry", agentMayRetry },
        { "retryRequiresNewCommandId", retryRequiresNewCommandId }
    };
}

QJsonObject invocationJson(
    const QString& kind,
    const QString& idempotency,
    const QString& concurrency,
    int maxInvocations,
    bool requiresCompletionBeforeNext,
    bool agentMayRetry,
    bool retryRequiresNewCommandId)
{
    QJsonObject result{
        { "kind", kind },
        { "idempotency", idempotency },
        { "concurrency", concurrency },
        { "cooldownMs", 0 },
        { "requiresCompletionBeforeNext", requiresCompletionBeforeNext },
        { "retryPolicy", retryPolicyJson(agentMayRetry, retryRequiresNewCommandId) }
    };
    result.insert("maxInvocations", maxInvocations > 0 ? QJsonValue(maxInvocations) : QJsonValue(QJsonValue::Null));
    return result;
}

QJsonObject resourceBindingJson(const QString& agentId, const QString& lockPolicy)
{
    return QJsonObject{
        { "scope", "agent" },
        { "resourceIds", QJsonArray{ QString("agent:%1").arg(agentId) } },
        { "lockPolicy", lockPolicy }
    };
}

QJsonObject numberSchema(double minimum, double maximum, bool hasMaximum)
{
    QJsonObject result{
        { "type", "number" },
        { "minimum", minimum }
    };
    if (hasMaximum) {
        result.insert("maximum", maximum);
    }
    return result;
}

QJsonObject locationSchema()
{
    return QJsonObject{
        { "type", "object" },
        { "additionalProperties", false },
        { "required", stringArray({ "lon", "lat", "hgt" }) },
        { "properties", QJsonObject{
              { "lon", QJsonObject{ { "type", "number" } } },
              { "lat", QJsonObject{ { "type", "number" } } },
              { "hgt", QJsonObject{ { "type", "number" } } }
          } },
        { "lavicType", "Location" }
    };
}

QJsonObject pointParamSchema()
{
    return QJsonObject{
        { "type", "object" },
        { "additionalProperties", false },
        { "required", stringArray({ "point_lon", "point_lat", "point_hgt" }) },
        { "properties", QJsonObject{
              { "point_lon", numberSchema(-180.0, 180.0, true) },
              { "point_lat", numberSchema(-90.0, 90.0, true) },
              { "point_hgt", numberSchema(0.0, 0.0, false) }
          } }
    };
}

QJsonObject legacyMixedParamSchema()
{
    return QJsonObject{
        { "type", "object" },
        { "additionalProperties", false },
        { "required", stringArray({ "speed", "count", "mode", "tags", "blob", "pos", "loc", "wps" }) },
        { "properties", QJsonObject{
              { "speed", QJsonObject{ { "type", "number" } } },
              { "count", QJsonObject{ { "type", "integer" } } },
              { "mode", QJsonObject{ { "type", "string" }, { "enum", stringArray({ "attack", "observe", "standby" }) } } },
              { "tags", QJsonObject{ { "type", "array" }, { "items", QJsonObject{ { "type", "string" } } } } },
              { "blob", QJsonObject{ { "type", "string" }, { "contentEncoding", "base64" } } },
              { "pos", QJsonObject{
                    { "type", "object" },
                    { "additionalProperties", false },
                    { "required", stringArray({ "x", "y", "z" }) },
                    { "properties", QJsonObject{
                          { "x", QJsonObject{ { "type", "number" } } },
                          { "y", QJsonObject{ { "type", "number" } } },
                          { "z", QJsonObject{ { "type", "number" } } }
                      } }
                } },
              { "loc", locationSchema() },
              { "wps", QJsonObject{ { "type", "array" }, { "lavicType", "Waypoints" }, { "items", locationSchema() } } }
          } }
    };
}

QJsonObject legacyLaunchParamSchema()
{
    return QJsonObject{
        { "type", "object" },
        { "additionalProperties", false },
        { "required", stringArray({ "targetId", "LaunchWpk", "Location" }) },
        { "properties", QJsonObject{
              { "targetId", QJsonObject{ { "type", "string" } } },
              { "LaunchWpk", QJsonObject{ { "type", "string" } } },
              { "Location", locationSchema() }
          } }
    };
}

QJsonObject mappingJson(std::initializer_list<const char*> fields, bool legacy)
{
    QJsonObject result{
        { "normalizedFields", stringArray(fields) },
        { "orderedParams", stringArray(fields) }
    };
    if (legacy) {
        result.insert("legacyAxnVarsFields", stringArray(fields));
    }
    return result;
}

QString agentActionExecutorId(UINT64 agentId, const QString& actionKeyword)
{
    return QString("exec.agent.%1.%2").arg(agentId).arg(actionKeyword);
}

QString agentStableInstanceId(iagnt::Instagent* agent)
{
    if (!agent) {
        return QString();
    }
    const QString agentInstId = agent->agentInstId().trimmed();
    if (!agentInstId.isEmpty()) {
        return agentInstId;
    }
    const QString entitySignature = agent->entitySignature().trimmed();
    if (!entitySignature.isEmpty()) {
        return entitySignature;
    }
    return agent->agentKeyword().trimmed();
}

QJsonObject schemaForAgentVariable(const QJsonObject& vardef)
{
    const QString rawType = vardef.value("varType").toString().trimmed();
    const QString type = rawType.toLower();
    QJsonObject schema;
    if (type == "number") {
        schema = QJsonObject{ { "type", "number" } };
    } else if (type == "integer") {
        schema = QJsonObject{ { "type", "integer" } };
    } else if (type == "bool" || type == "boolean") {
        schema = QJsonObject{ { "type", "boolean" } };
    } else if (type == "strings") {
        schema = QJsonObject{
            { "type", "array" },
            { "items", QJsonObject{ { "type", "string" } } }
        };
    } else if (type == "location") {
        schema = QJsonObject{
            { "type", "array" },
            { "items", QJsonObject{ { "type", "string" } } },
            { "lavicType", "Location" }
        };
    } else if (type == "waypoints") {
        schema = QJsonObject{
            { "type", "array" },
            { "minItems", 1 },
            { "items", QJsonObject{
                  { "type", "object" },
                  { "additionalProperties", true },
                  { "required", QJsonArray{ "lon", "lat", "hgt", "speed" } },
                  { "properties", QJsonObject{
                        { "lon", QJsonObject{ { "type", "number" }, { "minimum", -180.0 }, { "maximum", 180.0 } } },
                        { "lat", QJsonObject{ { "type", "number" }, { "minimum", -90.0 }, { "maximum", 90.0 } } },
                        { "hgt", QJsonObject{ { "type", "number" }, { "minimum", 0.0 }, { "maximum", 100000.0 } } },
                        { "speed", QJsonObject{ { "type", "number" }, { "minimum", 0.1 }, { "maximum", 2000.0 } } },
                        { "roll", QJsonObject{ { "type", "number" } } },
                        { "pitch", QJsonObject{ { "type", "number" } } },
                        { "yaw", QJsonObject{ { "type", "number" } } },
                        { "yawEx", QJsonObject{ { "type", "number" } } }
                    } }
              } },
            { "lavicType", "Waypoints" }
        };
    } else {
        schema = QJsonObject{ { "type", "string" } };
    }

    const QJsonArray defaults = vardef.value("varDefault").toArray();
    if (!defaults.isEmpty()) {
        QJsonValue defaultValue = defaults.first();
        if (type == "number" || type == "integer") {
            defaultValue = QJsonValue(defaultValue.toString().toDouble());
        } else if (type == "bool" || type == "boolean") {
            const QString token = defaultValue.toString().trimmed().toLower();
            defaultValue = QJsonValue(token == "true" || token == "1" || token == "yes");
        }
        schema.insert("default", defaultValue);

        const QString keyword = vardef.value("varKeyword").toString().trimmed().toLower();
        if (keyword == "launchwpk" || keyword.startsWith("launchwpk") || keyword == "launchroutekeyword") {
            schema.insert("enum", QJsonArray{ defaultValue });
            schema.insert("x-lavic-binding", "entity_local_waypoint_pack");
        }
    }
    return schema;
}

QJsonObject agentActionParamSchema(const QJsonObject& action)
{
    QJsonObject properties;
    QJsonArray required;
    const QJsonArray vardefs = action.value("vardefs").toArray();
    for (const QJsonValue& value : vardefs) {
        const QJsonObject vardef = value.toObject();
        const QString keyword = vardef.value("varKeyword").toString().trimmed();
        if (keyword.isEmpty()) {
            continue;
        }
        properties.insert(keyword, schemaForAgentVariable(vardef));
        required.append(keyword);
    }
    return QJsonObject{
        { "type", "object" },
        { "additionalProperties", false },
        { "required", required },
        { "properties", properties },
        { "vardefs", vardefs }
    };
}

bool isDirectTargetBoundLaunchContract(const QJsonObject& contract)
{
    return contract.value("dispatch").toObject().value("kind").toString() == QStringLiteral("direct") &&
        contract.value("actionKeyword").toString() == QString::fromUtf8(kLegacyLaunchActionKeyword);
}

QJsonArray withoutStringValue(const QJsonArray& values, const QString& excluded)
{
    QJsonArray result;
    for (const QJsonValue& value : values) {
        if (value.toString() != excluded) {
            result.append(value);
        }
    }
    return result;
}

QJsonObject requestSchemaForContract(const QJsonObject& contract, const QJsonObject& executionSchema)
{
    if (!isDirectTargetBoundLaunchContract(contract)) {
        return executionSchema;
    }

    QJsonObject requestSchema = executionSchema;
    QJsonObject properties = requestSchema.value("properties").toObject();
    if (!properties.contains(QStringLiteral("targetId"))) {
        properties.insert(QStringLiteral("targetId"), QJsonObject{ { "type", "string" } });
    }
    requestSchema.insert("properties", properties);

    QJsonArray required = withoutStringValue(requestSchema.value("required").toArray(), QStringLiteral("Location"));
    if (!required.contains(QJsonValue(QStringLiteral("targetId")))) {
        required.append(QStringLiteral("targetId"));
    }
    requestSchema.insert("required", required);
    return requestSchema;
}

QString executorContractDigest(const QJsonObject& contract)
{
    const QJsonObject digestInput{
        { "actionKeyword", contract.value("actionKeyword") },
        { "dispatch", contract.value("dispatch") },
        { "requestSchema", contract.value("requestSchema") },
        { "executionSchema", contract.value("executionSchema") },
        { "resolvers", contract.value("resolvers") },
        { "paramMapping", contract.value("paramMapping") },
        { "entityReferences", contract.value("entityReferences") }
    };
    const QByteArray digest = QCryptographicHash::hash(
        QJsonDocument(digestInput).toJson(QJsonDocument::Compact),
        QCryptographicHash::Sha256).toHex();
    return QStringLiteral("sha256:") + QString::fromLatin1(digest);
}

QJsonArray executorContractErrors(const QJsonObject& contract)
{
    QJsonArray errors;
    const QJsonObject executionProperties = contract.value("executionSchema").toObject()
        .value("properties").toObject();
    for (const QJsonValue& value : contract.value("paramMapping").toObject().value("orderedParams").toArray()) {
        const QString field = value.toString();
        if (!field.isEmpty() && !executionProperties.contains(field)) {
            errors.append(QJsonObject{
                { "code", "mapping_field_missing" },
                { "field", field },
                { "message", QString("ordered parameter \"%1\" is absent from executionSchema").arg(field) }
            });
        }
    }
    return errors;
}

QJsonObject finalizeExecutorContract(QJsonObject contract)
{
    const QJsonObject executionSchema = contract.value("executionSchema").toObject().isEmpty()
        ? contract.value("paramSchema").toObject()
        : contract.value("executionSchema").toObject();
    const QJsonObject requestSchema = contract.value("requestSchema").toObject().isEmpty()
        ? requestSchemaForContract(contract, executionSchema)
        : contract.value("requestSchema").toObject();
    QJsonArray resolvers = contract.value("resolvers").toArray();
    if (resolvers.isEmpty() && isDirectTargetBoundLaunchContract(contract)) {
        resolvers.append(QJsonObject{
            { "source", "targetId" },
            { "kind", "live_agent_location" },
            { "target", "Location" }
        });
    }
    contract.insert("requestSchema", requestSchema);
    contract.insert("executionSchema", executionSchema);
    contract.insert("resolvers", resolvers);
    // V1 compatibility: callers that only understand paramSchema validate the
    // semantic request.  The engine separately validates executionSchema after
    // applying live resolvers.
    contract.insert("paramSchema", requestSchema);
    contract.insert("contractErrors", executorContractErrors(contract));
    contract.insert("contractDigest", executorContractDigest(contract));
    return contract;
}

bool isOneShotAgentAction(const QString& actionType, const QString& actionKeyword)
{
    const QString token = QString("%1 %2").arg(actionType, actionKeyword).toLower();
    return token.contains("launch") ||
        token.contains("explode") ||
        token.contains("destroy") ||
        token.contains("recycle") ||
        token.contains("lifeend") ||
        token.contains("release");
}

QJsonObject agentActionContract(UINT64 agentId, iagnt::Instagent* agent, iagnt::InstagentAxnScript* action)
{
    if (!agent || !action) {
        return QJsonObject{};
    }
    QJsonObject actionJson;
    action->to_json(actionJson);
    const QString actionKeyword = action->axnKeyword().trimmed();
    if (actionKeyword.isEmpty()) {
        return QJsonObject{};
    }
    const QString executorId = agentActionExecutorId(agentId, actionKeyword);
    const QString contractId = QString("contract.agent.%1.%2.v1").arg(agentId).arg(actionKeyword);
    const QString actionType = actionJson.value("actionTypeOODA").toString();
    const bool oneShot = isOneShotAgentAction(actionType, actionKeyword);
    bool selfDetach = false;
    for (const QJsonValue& scriptLine : actionJson.value("axnScript").toArray()) {
        const QString line = scriptLine.toString();
        const int callStart = line.indexOf("Agent._detach(");
        const int callEnd = callStart >= 0 ? line.indexOf(')', callStart) : -1;
        if (callStart < 0 || callEnd < 0) {
            continue;
        }
        const QString arguments = line.mid(callStart + 14, callEnd - callStart - 14);
        if (arguments.count(',') == 1) {
            selfDetach = true;
            break;
        }
    }
    QString name = actionJson.value("axnNameI18n").toString().trimmed();
    if (name.isEmpty()) {
        name = actionJson.value("axnName").toString().trimmed();
    }
    if (name.isEmpty()) {
        name = actionKeyword;
    }

    QJsonArray fieldNames;
    QJsonArray entityReferences;
    for (const QJsonValue& value : actionJson.value("vardefs").toArray()) {
        const QString keyword = value.toObject().value("varKeyword").toString().trimmed();
        if (!keyword.isEmpty()) {
            fieldNames.append(keyword);
            if (keyword.compare(QStringLiteral("targetId"), Qt::CaseInsensitive) == 0 ||
                keyword.endsWith(QStringLiteral("TargetId"), Qt::CaseInsensitive)) {
                entityReferences.append(QJsonObject{
                    { "path", keyword },
                    { "kind", "observed_entity" }
                });
            }
        }
    }
    const QString agentType = agent->agentKeyword().trimmed().isEmpty()
        ? agent->agentType()
        : agent->agentKeyword();
    const QString agentInstanceId = agentStableInstanceId(agent);
    const QString agentName = agent->agentName().trimmed().isEmpty()
        ? agentInstanceId
        : agent->agentName().trimmed();
    const QString agentNameI18n = agent->agentNameI18n().trimmed().isEmpty()
        ? agentName
        : agent->agentNameI18n().trimmed();
    const bool refinedWaypointAction =
        actionKeyword == QStringLiteral("flyWaypoints") &&
        agent->dynamics_or_null(QStringLiteral("refinedAircraftDynamics"));
    const bool refinedManualAction =
        actionKeyword == QStringLiteral("setAircraftSpeedHeadingHeight") &&
        agent->dynamics_or_null(QStringLiteral("refinedAircraftDynamics"));

    QJsonObject paramMapping{
        { "normalizedFields", fieldNames },
        { "orderedParams", fieldNames }
    };
    if (refinedWaypointAction) {
        paramMapping.insert("dynamicsParamTransform", "flatten_waypoints_lon_lat_hgt_speed");
    } else if (refinedManualAction) {
        paramMapping.insert("orderedParams", QJsonArray{
            "CommandHeadingDeg", "CommandHeightM", "CommandSpeedMps"
        });
        paramMapping.insert("dynamicsParamTransform", "refined_aircraft_manual");
    }

    QJsonObject contract{
        { "contractId", contractId },
        { "contractVersion", 1 },
        { "executorId", executorId },
        { "name", name },
        { "agentId", QString::number(agentId) },
        { "agentInstanceId", agentInstanceId },
        { "agentName", agentName },
        { "agentNameI18n", agentNameI18n },
        { "agentType", agentType },
        { "actionKeyword", actionKeyword },
        { "dispatch", dispatchJson("direct", true, false) },
        { "invocation", invocationJson(
              oneShot ? "one_shot" : "repeatable",
              oneShot ? "non_idempotent" : "replace_latest",
              "exclusive_per_agent",
              oneShot ? 1 : 0,
              oneShot,
              !oneShot,
              oneShot) },
        { "paramSchema", agentActionParamSchema(actionJson) },
        { "paramMapping", paramMapping },
        { "resourceBinding", resourceBindingJson(QString::number(agentId), "exclusive") },
        { "preconditions", stringArray({ "agent.alive == true", "action.activated == true" }) },
        { "effects", selfDetach
            ? QJsonArray{ QJsonObject{
                  { "type", "detach" },
                  { "resource", "self" }
              } }
            : QJsonArray{} },
        { "successCriteria", QJsonObject{
              { "type", "agent_action_completion" },
              { "events", QJsonArray{
                  actionKeyword.compare(QString::fromLatin1(kLegacyLaunchActionKeyword), Qt::CaseInsensitive) == 0
                      ? QJsonValue(QStringLiteral("launch_started"))
                      : QJsonValue(QString("action_completed:%1").arg(actionKeyword))
              } },
              { "requiredPlatformEffects", selfDetach ? QJsonArray{ "detached" } : QJsonArray{} },
              { "effectResourceId", selfDetach ? QJsonValue(QString::number(agentId)) : QJsonValue(QJsonValue::Null) },
              { "launchConfirmationTimeoutMs",
                  actionKeyword.compare(QString::fromLatin1(kLegacyLaunchActionKeyword), Qt::CaseInsensitive) == 0
                      ? 15000
                      : 0 },
              { "timeoutMs", 30000 }
          } },
        { "riskLevel", oneShot ? "high" : "low" },
        { "requiresApproval", false },
        { "source", QJsonObject{
              { "type", "generated_from_live_agent_action" },
              { "engineAgentId", QString::number(agentId) },
              { "agentInstId", agentInstanceId },
              { "entitySignature", agent->entitySignature() },
              { "agentKeyword", agent->agentKeyword() },
              { "agentName", agentName },
              { "agentNameI18n", agentNameI18n },
              { "agentDescription", agent->agentDesc() },
              { "agentLabel", agent->agentLabel() },
              { "actionTypeOODA", actionType },
              { "action", actionJson }
          } }
    };
    if (refinedWaypointAction || refinedManualAction) {
        const int dynMode = refinedWaypointAction ? 2 : 1;
        contract.insert("dynKeyword", "refinedAircraftDynamics");
        contract.insert("dynMode", dynMode);
        contract.insert("effects", QJsonArray{ QJsonObject{
            { "type", "mode_change" },
            { "target", "refinedAircraftDynamics" },
            { "mode", dynMode }
        } });
        contract.insert("successCriteria", QJsonObject{
            { "type", "state_or_event" },
            { "events", QJsonArray{ "mode_changed" } },
            { "requiredPlatformEffects", QJsonArray{} },
            { "effectResourceId", QJsonValue(QJsonValue::Null) },
            { "timeoutMs", 5000 }
        });
    }
    contract.insert("runtimeSafe", !contract.value("dynKeyword").toString().isEmpty());
    contract.insert("entityReferences", entityReferences);
    return finalizeExecutorContract(contract);
}

QJsonObject liveAgentActionContract(const QString& executorId)
{
    for (const auto agentId : iagnt::InstagentPool::instance()->instagent_ids()) {
        auto* agent = iagnt::InstagentPool::instance()->instagnt_or_null(agentId);
        if (!agent || agent->lifespan_status() != iagnt::AgentLifeSpanWorking) {
            continue;
        }
        for (const auto actionId : agent->axn_ids_ordered(true)) {
            auto* action = agent->axn_or_null(actionId);
            if (action && agentActionExecutorId(agentId, action->axnKeyword()) == executorId) {
                return agentActionContract(agentId, agent, action);
            }
        }
    }
    return QJsonObject{};
}

QJsonObject contractJson(const QString& executorId)
{
    if (executorId == kPointExecutorId) {
        return finalizeExecutorContract(QJsonObject{
            { "contractId", kPointContractId },
            { "contractVersion", 1 },
            { "executorId", kPointExecutorId },
            { "name", "Point flight" },
            { "runtimeSafe", true },
            { "entityReferences", QJsonArray{} },
            { "agentId", "10001" },
            { "agentInstanceId", "10001" },
            { "agentName", "UAVCTBR 10001" },
            { "agentNameI18n", "UAVCTBR 10001" },
            { "agentType", "UAVCTBR" },
            { "actionKeyword", kPointActionKeyword },
            { "dynKeyword", "UAVCTBR" },
            { "dynMode", 20 },
            { "dispatch", dispatchJson("direct", true, false) },
            { "invocation", invocationJson("repeatable", "replace_latest", "exclusive_per_agent", 0, false, true, false) },
            { "paramSchema", pointParamSchema() },
            { "paramMapping", mappingJson({ "point_lon", "point_lat", "point_hgt" }, false) },
            { "resourceBinding", resourceBindingJson("10001", "exclusive") },
            { "preconditions", stringArray({ "agent.alive == true" }) },
            { "effects", QJsonArray{ QJsonObject{ { "type", "mode_change" }, { "target", "UAVCTBR" }, { "mode", 20 } } } },
            { "successCriteria", QJsonObject{ { "type", "state_or_event" }, { "events", stringArray({ "mode_changed" }) }, { "timeoutMs", 5000 } } },
            { "riskLevel", "medium" },
            { "requiresApproval", false },
            { "source", QJsonObject{ { "type", "gaeactor_v1_builtin_contract" } } }
        });
    }
    if (executorId == kLegacyMixedExecutorId) {
        return finalizeExecutorContract(QJsonObject{
            { "contractId", kLegacyMixedContractId },
            { "contractVersion", 1 },
            { "executorId", kLegacyMixedExecutorId },
            { "name", "Legacy mixed params" },
            { "agentId", "plane-1" },
            { "agentInstanceId", "plane-1" },
            { "agentName", "Legacy plane-1" },
            { "agentNameI18n", "Legacy plane-1" },
            { "agentType", "LEGACY" },
            { "actionKeyword", "SET_MIXED_PARAMS" },
            { "dispatch", dispatchJson("legacy_poi_cmd", false, true) },
            { "invocation", invocationJson("script_only", "replace_latest", "exclusive_per_agent", 0, false, true, false) },
            { "paramSchema", legacyMixedParamSchema() },
            { "paramMapping", mappingJson({ "speed", "count", "mode", "tags", "blob", "pos", "loc", "wps" }, true) },
            { "resourceBinding", resourceBindingJson("plane-1", "exclusive") },
            { "preconditions", stringArray({ "agent.alive == true" }) },
            { "effects", QJsonArray{} },
            { "successCriteria", QJsonObject{ { "type", "legacy_ack" }, { "timeoutMs", 5000 } } },
            { "riskLevel", "medium" },
            { "requiresApproval", false },
            { "source", QJsonObject{ { "type", "gaeactor_v1_legacy_bridge_contract" } } }
        });
    }
    if (executorId == kLegacyLaunchExecutorId) {
        return finalizeExecutorContract(QJsonObject{
            { "contractId", kLegacyLaunchContractId },
            { "contractVersion", 1 },
            { "executorId", kLegacyLaunchExecutorId },
            { "name", "Legacy launch" },
            { "entityReferences", QJsonArray{ QJsonObject{
                  { "path", "targetId" },
                  { "kind", "observed_entity" }
              } } },
            { "agentId", "plane-1" },
            { "agentInstanceId", "plane-1" },
            { "agentName", "Legacy plane-1" },
            { "agentNameI18n", "Legacy plane-1" },
            { "agentType", "LEGACY" },
            { "actionKeyword", kLegacyLaunchActionKeyword },
            { "dispatch", dispatchJson("legacy_poi_cmd", false, true) },
            { "invocation", invocationJson("one_shot", "non_idempotent", "exclusive_per_agent", 1, true, false, true) },
            { "paramSchema", legacyLaunchParamSchema() },
            { "paramMapping", mappingJson({ "targetId", "LaunchWpk", "Location" }, true) },
            { "resourceBinding", resourceBindingJson("plane-1", "exclusive") },
            { "preconditions", stringArray({ "agent.alive == true" }) },
            { "effects", QJsonArray{ QJsonObject{ { "type", "munition" }, { "effect", "consume" }, { "amount", 1 } } } },
            { "successCriteria", QJsonObject{ { "type", "legacy_ack_or_event" }, { "events", stringArray({ "launch_completed" }) }, { "timeoutMs", 5000 } } },
            { "riskLevel", "high" },
            { "requiresApproval", true },
            { "source", QJsonObject{ { "type", "gaeactor_v1_legacy_bridge_contract" } } }
        });
    }
    return liveAgentActionContract(executorId);
}

QJsonObject catalogItemJson(const QJsonObject& contract)
{
    const QJsonArray contractErrors = contract.value("contractErrors").toArray();
    const bool available = contractErrors.isEmpty();
    return QJsonObject{
        { "executorId", contract.value("executorId").toString() },
        { "name", contract.value("name").toString() },
        { "agentId", contract.value("agentId").toString() },
        { "agentInstanceId", contract.value("agentInstanceId").toString() },
        { "agentName", contract.value("agentName").toString() },
        { "agentNameI18n", contract.value("agentNameI18n").toString() },
        { "agentType", contract.value("agentType").toString() },
        { "actionKeyword", contract.value("actionKeyword").toString() },
        { "availability", QJsonObject{
              { "available", available },
              { "reason", available
                    ? QJsonValue(QJsonValue::Null)
                    : QJsonValue(QStringLiteral("executor_contract_invalid")) }
          } },
        { "invocationKind", contract.value("invocation").toObject().value("kind").toString() },
        { "riskLevel", contract.value("riskLevel").toString() },
        { "contractRef", contract.value("contractId").toString() },
        { "contractDigest", contract.value("contractDigest").toString() }
    };
}

QJsonArray allExecutorContracts()
{
    return QJsonArray{
        contractJson(kPointExecutorId),
        contractJson(kLegacyMixedExecutorId),
        contractJson(kLegacyLaunchExecutorId)
    };
}

QJsonObject catalogJson()
{
    QJsonArray executors;
    for (const auto& contractValue : allExecutorContracts()) {
        executors.append(catalogItemJson(contractValue.toObject()));
    }
    for (const auto agentId : iagnt::InstagentPool::instance()->instagent_ids()) {
        auto* agent = iagnt::InstagentPool::instance()->instagnt_or_null(agentId);
        if (!agent || agent->lifespan_status() != iagnt::AgentLifeSpanWorking) {
            continue;
        }
        for (const auto actionId : agent->axn_ids_ordered(true)) {
            const QJsonObject contract = agentActionContract(agentId, agent, agent->axn_or_null(actionId));
            if (!contract.isEmpty()) {
                executors.append(catalogItemJson(contract));
            }
        }
    }
    const QByteArray digest = QCryptographicHash::hash(
        QJsonDocument(executors).toJson(QJsonDocument::Compact),
        QCryptographicHash::Sha256).toHex().left(16);
    const QString catalogVersion = QString("gaeactor-agent-actions-v2-%1").arg(QString::fromLatin1(digest));
    return QJsonObject{
        { "catalogVersion", catalogVersion },
        { "etag", catalogVersion },
        { "view", "flat" },
        { "executors", executors },
        { "nodes", QJsonArray{} }
    };
}

QJsonArray pathJson(const QStringList& path)
{
    QJsonArray result;
    for (const QString& item : path) {
        result.append(item);
    }
    return result;
}

QJsonObject commandErrorJson(const QString& code, const QString& message, const QStringList& path = QStringList())
{
    return QJsonObject{
        { "code", code },
        { "message", message },
        { "path", pathJson(path) }
    };
}

QString jsonTypeName(const QJsonValue& value)
{
    if (value.isArray()) return QStringLiteral("array");
    if (value.isObject()) return QStringLiteral("object");
    if (value.isString()) return QStringLiteral("string");
    if (value.isBool()) return QStringLiteral("boolean");
    if (value.isNull() || value.isUndefined()) return QStringLiteral("null");
    if (value.isDouble()) {
        const double number = value.toDouble();
        return std::floor(number) == number ? QStringLiteral("integer") : QStringLiteral("number");
    }
    return QStringLiteral("unknown");
}

bool jsonTypeMatches(const QString& expectedType, const QJsonValue& value)
{
    if (expectedType == "number") {
        return value.isDouble();
    }
    if (expectedType == "integer") {
        const double number = value.toDouble();
        return value.isDouble() && std::floor(number) == number;
    }
    if (expectedType == "string") {
        return value.isString();
    }
    if (expectedType == "array") {
        return value.isArray();
    }
    if (expectedType == "object") {
        return value.isObject();
    }
    if (expectedType == "boolean") {
        return value.isBool();
    }
    return true;
}

void validateAgainstSchema(const QJsonObject& schema, const QJsonValue& value, const QStringList& path, QJsonArray& errors)
{
    const QString expectedType = schema.value("type").toString();
    if (!expectedType.isEmpty() && !jsonTypeMatches(expectedType, value)) {
        errors.append(commandErrorJson(
            "parameter_invalid",
            QString("Expected %1, got %2").arg(expectedType, jsonTypeName(value)),
            path));
        return;
    }

    const QJsonArray enumValues = schema.value("enum").toArray();
    if (!enumValues.isEmpty()) {
        bool found = false;
        for (const QJsonValue& enumValue : enumValues) {
            if (enumValue == value) {
                found = true;
                break;
            }
        }
        if (!found) {
            errors.append(commandErrorJson("parameter_invalid", "Value is not allowed by enum", path));
        }
    }

    if (value.isDouble()) {
        const double number = value.toDouble();
        if (schema.contains("minimum") && number < schema.value("minimum").toDouble()) {
            errors.append(commandErrorJson("parameter_invalid", "Value is below minimum", path));
        }
        if (schema.contains("maximum") && number > schema.value("maximum").toDouble()) {
            errors.append(commandErrorJson("parameter_invalid", "Value is above maximum", path));
        }
    }

    if (expectedType == "object" && value.isObject()) {
        const QJsonObject record = value.toObject();
        const QJsonObject properties = schema.value("properties").toObject();
        for (const QJsonValue& requiredValue : schema.value("required").toArray()) {
            const QString required = requiredValue.toString();
            if (!record.contains(required) || record.value(required).isNull()) {
                errors.append(commandErrorJson(
                    "parameter_required",
                    QString("Required parameter \"%1\" is missing").arg(required),
                    QStringList(path) << required));
            }
        }
        if (schema.value("additionalProperties").toBool(true) == false) {
            for (const QString& key : record.keys()) {
                if (!properties.contains(key)) {
                    errors.append(commandErrorJson(
                        "parameter_unknown",
                        QString("Parameter \"%1\" is not declared by contract schema").arg(key),
                        QStringList(path) << key));
                }
            }
        }
        for (const QString& key : record.keys()) {
            const QJsonObject childSchema = properties.value(key).toObject();
            if (!childSchema.isEmpty()) {
                validateAgainstSchema(childSchema, record.value(key), QStringList(path) << key, errors);
            }
        }
    }

    if (expectedType == "array" && value.isArray()) {
        if (schema.contains("minItems") && value.toArray().size() < schema.value("minItems").toInt()) {
            errors.append(commandErrorJson("parameter_invalid", "Array has fewer items than required", path));
        }
        const QJsonObject itemSchema = schema.value("items").toObject();
        if (!itemSchema.isEmpty()) {
            int index = 0;
            for (const QJsonValue& item : value.toArray()) {
                validateAgainstSchema(itemSchema, item, QStringList(path) << QString::number(index), errors);
                ++index;
            }
        }
    }
}

QStringList fieldsFromArray(const QJsonArray& values)
{
    QStringList result;
    for (const QJsonValue& value : values) {
        const QString text = value.toString();
        if (!text.isEmpty()) {
            result.push_back(text);
        }
    }
    return result;
}

bool validLavicLocation(const QJsonValue& value)
{
    if (!value.isArray()) {
        return false;
    }
    const QJsonArray location = value.toArray();
    if (location.size() != LOCATION_ELEMENT_SIZE) {
        return false;
    }
    auto finiteNumber = [](const QJsonValue& raw, double& result) {
        bool ok = false;
        if (raw.isDouble()) {
            result = raw.toDouble();
            ok = true;
        } else if (raw.isString()) {
            result = raw.toString().toDouble(&ok);
        }
        return ok && std::isfinite(result);
    };
    double lon = 0.0;
    double lat = 0.0;
    double hgt = 0.0;
    double ref = 0.0;
    double simTimestamp = 0.0;
    return finiteNumber(location.at(0), lon) && lon >= -180.0 && lon <= 180.0 &&
           finiteNumber(location.at(1), lat) && lat >= -90.0 && lat <= 90.0 &&
           !(lon == 0.0 && lat == 0.0) &&
           finiteNumber(location.at(2), hgt) &&
           finiteNumber(location.at(3), ref) &&
           finiteNumber(location.at(4), simTimestamp);
}

QJsonArray runtimeTargetLocation(const QString& targetIdText)
{
    bool targetIdOk = false;
    const UINT64 targetId = targetIdText.trimmed().toULongLong(&targetIdOk);
    auto* target = targetIdOk
        ? iagnt::InstagentPool::instance()->instagnt_or_null(targetId)
        : nullptr;
    if (!target || target->lifespan_status() != iagnt::AgentLifeSpanWorking) {
        return QJsonArray{};
    }

    double lon = 0.0;
    double lat = 0.0;
    double hgt = 0.0;
    int ref = 0;
    target->position(lon, lat, hgt, ref);
    QJsonArray location{
        QString::number(lon, 'g', 17),
        QString::number(lat, 'g', 17),
        QString::number(hgt, 'g', 17),
        QString::number(ref),
        QString::number(geactorhub::ConfigManager::getInstance().sim_timestamp(), 'g', 17)
    };
    return validLavicLocation(location) ? location : QJsonArray{};
}

QJsonObject applySchemaDefaults(QJsonObject params, const QJsonObject& schema)
{
    const QJsonObject properties = schema.value("properties").toObject();
    for (auto it = properties.begin(); it != properties.end(); ++it) {
        const QJsonObject property = it.value().toObject();
        if (!params.contains(it.key()) && property.contains("default")) {
            params.insert(it.key(), property.value("default"));
        }
    }
    return params;
}

QJsonObject requestCommandParams(const QJsonObject& command, const QJsonObject& contract)
{
    QJsonObject flattened = command.value("params").toObject();
    const QJsonObject nested = flattened.value("params").toObject();
    if (!nested.isEmpty()) {
        flattened.remove("params");
        for (auto it = nested.begin(); it != nested.end(); ++it) {
            flattened.insert(it.key(), it.value());
        }
    }

    const QJsonObject requestSchema = contract.value("requestSchema").toObject().isEmpty()
        ? contract.value("paramSchema").toObject()
        : contract.value("requestSchema").toObject();
    const QJsonObject properties = requestSchema.value("properties").toObject();
    if (properties.contains(QStringLiteral("targetId")) && !flattened.contains(QStringLiteral("targetId")) &&
        flattened.contains(QStringLiteral("target_id"))) {
        flattened.insert(QStringLiteral("targetId"), flattened.value(QStringLiteral("target_id")));
        flattened.remove(QStringLiteral("target_id"));
    } else if (properties.contains(QStringLiteral("target_id")) && !flattened.contains(QStringLiteral("target_id")) &&
               flattened.contains(QStringLiteral("targetId"))) {
        flattened.insert(QStringLiteral("target_id"), flattened.value(QStringLiteral("targetId")));
        flattened.remove(QStringLiteral("targetId"));
    }
    return applySchemaDefaults(flattened, requestSchema);
}

QJsonObject resolvedCommandParams(
    const QJsonObject& requestParams,
    const QJsonObject& contract,
    QJsonArray& errors)
{
    QJsonObject resolved = requestParams;
    for (const QJsonValue& value : contract.value("resolvers").toArray()) {
        const QJsonObject resolver = value.toObject();
        if (resolver.value("kind").toString() != QStringLiteral("live_agent_location")) {
            errors.append(commandErrorJson(
                "resolver_unknown",
                QString("Unsupported parameter resolver \"%1\"").arg(resolver.value("kind").toString()),
                QStringList() << "resolvers"));
            continue;
        }
        const QString source = resolver.value("source").toString(QStringLiteral("targetId"));
        const QString target = resolver.value("target").toString(QStringLiteral("Location"));
        const QString targetId = resolved.value(source).toString().trimmed();
        if (targetId.isEmpty()) {
            continue;
        }
        const QJsonArray location = runtimeTargetLocation(targetId);
        if (location.isEmpty()) {
            resolved.remove(target);
            errors.append(commandErrorJson(
                "target_unavailable",
                QString("Target \"%1\" is unavailable for live parameter resolution").arg(targetId),
                QStringList() << source));
            continue;
        }
        // Engine state is authoritative and overwrites any caller supplied
        // coordinates immediately before action dispatch.
        resolved.insert(target, location);
    }
    return resolved;
}

QJsonObject executionCommandParams(const QJsonObject& resolvedParams, const QJsonObject& contract)
{
    const QJsonObject executionSchema = contract.value("executionSchema").toObject().isEmpty()
        ? contract.value("paramSchema").toObject()
        : contract.value("executionSchema").toObject();
    const QJsonObject properties = executionSchema.value("properties").toObject();
    if (properties.isEmpty() && executionSchema.value("additionalProperties").toBool(true)) {
        return applySchemaDefaults(resolvedParams, executionSchema);
    }

    QJsonObject execution;
    for (auto it = properties.begin(); it != properties.end(); ++it) {
        if (resolvedParams.contains(it.key())) {
            execution.insert(it.key(), resolvedParams.value(it.key()));
            continue;
        }
        if (it.key() == QStringLiteral("target_id") && resolvedParams.contains(QStringLiteral("targetId"))) {
            execution.insert(it.key(), resolvedParams.value(QStringLiteral("targetId")));
        } else if (it.key() == QStringLiteral("targetId") && resolvedParams.contains(QStringLiteral("target_id"))) {
            execution.insert(it.key(), resolvedParams.value(QStringLiteral("target_id")));
        }
    }
    return applySchemaDefaults(execution, executionSchema);
}

QJsonArray orderedCommandParams(const QJsonObject& normalizedParams, const QJsonObject& contract)
{
    QJsonArray result;
    const QStringList fields = fieldsFromArray(contract.value("paramMapping").toObject().value("orderedParams").toArray());
    for (const QString& field : fields) {
        result.append(normalizedParams.value(field));
    }
    return result;
}

QJsonObject dispatchPlanForContract(const QJsonObject& contract)
{
    const QString dispatchKind = contract.value("dispatch").toObject().value("kind").toString();
    const QString invocationKind = contract.value("invocation").toObject().value("kind").toString();
    const bool legacy = dispatchKind == "legacy_poi_cmd" || invocationKind == "script_only";
    return QJsonObject{
        { "adapter", legacy ? "LegacyPoiCmdAdapter" : "AgentDirectAdapter" },
        { "engineEndpoint", legacy ? "/PoiCmd" : "/AgentCommand" }
    };
}

QJsonObject validateCommandJson(const QJsonObject& command)
{
    const QString commandId = commandIdFromJson(command);
    const QString executorId = command.value("executorId").toString().trimmed();
    const QJsonObject contract = contractJson(executorId);

    QJsonObject result{
        { "valid", false },
        { "commandId", commandId },
        { "requestParams", QJsonObject{} },
        { "resolvedParams", QJsonObject{} },
        { "executionParams", QJsonObject{} },
        { "normalizedParams", QJsonObject{} },
        { "orderedParams", QJsonArray{} },
        { "errors", QJsonArray{} }
    };

    QJsonArray errors;
    if (executorId.isEmpty()) {
        errors.append(commandErrorJson("schema_invalid", "executorId is required", QStringList() << "executorId"));
        result.insert("errors", errors);
        return result;
    }
    if (contract.isEmpty()) {
        errors.append(commandErrorJson("executor_not_found", QString("Executor \"%1\" was not found").arg(executorId), QStringList() << "executorId"));
        result.insert("errors", errors);
        return result;
    }

    const QString contractId = contract.value("contractId").toString();
    const QString contractDigest = contract.value("contractDigest").toString();
    result.insert("contractId", contractId);
    result.insert("contractDigest", contractDigest);
    result.insert("dispatchPlan", dispatchPlanForContract(contract));

    const QString requestedContractId = command.value("contractId").toString().trimmed();
    if (!requestedContractId.isEmpty() && requestedContractId != contractId) {
        errors.append(commandErrorJson("contract_mismatch", QString("Command contractId \"%1\" does not match \"%2\"").arg(requestedContractId, contractId), QStringList() << "contractId"));
    }
    const QString requestedContractDigest = command.value("contractDigest").toString().trimmed();
    if (!requestedContractDigest.isEmpty() && requestedContractDigest != contractDigest) {
        errors.append(commandErrorJson(
            "contract_stale",
            QString("Command contractDigest \"%1\" does not match current \"%2\"")
                .arg(requestedContractDigest, contractDigest),
            QStringList() << "contractDigest"));
    }
    if (!contract.value("contractErrors").toArray().isEmpty()) {
        errors.append(commandErrorJson(
            "contract_invalid",
            QString("Executor \"%1\" has an invalid parameter contract").arg(executorId),
            QStringList() << "executorId"));
    }

    const bool approved = command.value("approval").toObject().value("approved").toBool(false);
    if (contract.value("requiresApproval").toBool(false) && !approved) {
        errors.append(commandErrorJson("approval_required", QString("Executor \"%1\" requires explicit approval").arg(executorId), QStringList() << "approval"));
    }

    const QJsonObject requestSchema = contract.value("requestSchema").toObject().isEmpty()
        ? contract.value("paramSchema").toObject()
        : contract.value("requestSchema").toObject();
    const QJsonObject executionSchema = contract.value("executionSchema").toObject().isEmpty()
        ? contract.value("paramSchema").toObject()
        : contract.value("executionSchema").toObject();
    const QJsonObject requestParams = requestCommandParams(command, contract);
    result.insert("requestParams", requestParams);
    validateAgainstSchema(requestSchema, requestParams, QStringList(), errors);

    const QJsonObject resolvedParams = resolvedCommandParams(requestParams, contract, errors);
    const QJsonObject executionParams = executionCommandParams(resolvedParams, contract);
    const QJsonArray orderedParams = orderedCommandParams(executionParams, contract);
    result.insert("resolvedParams", resolvedParams);
    result.insert("executionParams", executionParams);
    result.insert("normalizedParams", executionParams);
    result.insert("orderedParams", orderedParams);
    validateAgainstSchema(executionSchema, executionParams, QStringList(), errors);

    const QJsonObject dispatch = contract.value("dispatch").toObject();
    if (dispatch.value("kind").toString() == "direct") {
        QString agentId = command.value("agentId").toString().trimmed();
        if (agentId.isEmpty()) {
            agentId = contract.value("agentId").toString().trimmed();
        }
        bool numericAgentIdValid = false;
        const UINT64 numericAgentId = agentId.toULongLong(&numericAgentIdValid);
        auto* agent = numericAgentIdValid
            ? iagnt::InstagentPool::instance()->instagnt_or_null(numericAgentId)
            : nullptr;
        if (!agent || agent->lifespan_status() != iagnt::AgentLifeSpanWorking) {
            errors.append(commandErrorJson(
                "precondition_failed",
                QString("agent %1 is unavailable").arg(agentId),
                QStringList() << "agentId"));
        } else {
            const QString dynKeyword = contract.value("dynKeyword").toString();
            const QString actionKeyword = contract.value("actionKeyword").toString();
            if (!dynKeyword.isEmpty() && !agent->dynamics_or_null(dynKeyword)) {
                errors.append(commandErrorJson(
                    "dynamics_unavailable",
                    QString("dynamics %1 is unavailable on agent %2").arg(dynKeyword, agentId),
                    QStringList() << "executorId"));
            } else if (dynKeyword.isEmpty()) {
                auto* action = agent->axn_or_null(actionKeyword);
                if (!action || !action->axnActivated()) {
                    errors.append(commandErrorJson(
                        "action_unavailable",
                        QString("action %1 is unavailable on agent %2").arg(actionKeyword, agentId),
                        QStringList() << "executorId"));
                }
            }
        }
    }

    result.insert("valid", errors.isEmpty());
    result.insert("errors", errors);
    return result;
}

QJsonArray legacyLocationArray(const QJsonValue& value)
{
    auto numberAsString = [](const QJsonValue& raw, double fallback) {
        const double parsed = raw.isDouble() ? raw.toDouble() : fallback;
        return QString::number(parsed, 'g', 15);
    };
    auto arrayValue = [](const QJsonArray& values, int index) {
        return index >= 0 && index < values.size() ? values.at(index) : QJsonValue();
    };

    if (value.isArray()) {
        const QJsonArray arr = value.toArray();
        return QJsonArray{
            numberAsString(arrayValue(arr, 0), 0.0),
            numberAsString(arrayValue(arr, 1), 0.0),
            numberAsString(arrayValue(arr, 2), 0.0),
            numberAsString(arrayValue(arr, 3), 0.0),
            numberAsString(arrayValue(arr, 4), 0.0)
        };
    }

    const QJsonObject obj = value.toObject();
    return QJsonArray{
        numberAsString(obj.value("lon"), 0.0),
        numberAsString(obj.value("lat"), 0.0),
        numberAsString(obj.value("hgt"), 0.0),
        numberAsString(obj.value("ref"), 0.0),
        numberAsString(obj.value("simTime"), 0.0)
    };
}

QJsonValue legacyValueForField(const QString& field, const QJsonValue& value)
{
    if (field == "Location" || field == "loc") {
        return legacyLocationArray(value);
    }
    if (field == "wps" && value.isArray()) {
        QJsonArray result;
        for (const QJsonValue& waypoint : value.toArray()) {
            result.append(legacyLocationArray(waypoint));
        }
        return result;
    }
    return value;
}

QJsonObject legacyPoiParams(const QJsonObject& normalizedParams, const QJsonObject& contract)
{
    QJsonObject result;
    QStringList fields = fieldsFromArray(contract.value("paramMapping").toObject().value("legacyAxnVarsFields").toArray());
    if (fields.isEmpty()) {
        fields = fieldsFromArray(contract.value("paramMapping").toObject().value("orderedParams").toArray());
    }
    for (const QString& field : fields) {
        if (normalizedParams.contains(field)) {
            result.insert(field, legacyValueForField(field, normalizedParams.value(field)));
        }
    }
    return result;
}

QString agentIdForCommand(const QJsonObject& command, const QJsonObject& contract)
{
    const QString commandAgentId = command.value("agentId").toString().trimmed();
    return commandAgentId.isEmpty() ? contract.value("agentId").toString() : commandAgentId;
}

void appendCommandEvent(
    QJsonObject& status,
    QJsonArray& events,
    const QString& state,
    const QString& reason,
    const QJsonObject& error = QJsonObject(),
    const QJsonObject& evidence = QJsonObject())
{
    status.insert("state", state);
    status.insert("message", reason);

    QJsonObject event{
        { "commandId", status.value("commandId").toString() },
        { "state", state },
        { "timestamp", currentCommandTimestamp() },
        { "reason", reason }
    };
    const QString taskGoalId = status.value("taskGoalId").toString();
    if (!taskGoalId.isEmpty()) {
        event.insert("taskGoalId", taskGoalId);
    }
    if (!error.isEmpty()) {
        event.insert("error", error);
    }
    if (!evidence.isEmpty()) {
        event.insert("evidence", evidence);
        status.insert("executionEvidence", evidence);
    }
    events.append(event);
}

bool isLaunchAction(const QString& actionKeyword)
{
    return actionKeyword.compare(QString::fromLatin1(kLegacyLaunchActionKeyword), Qt::CaseInsensitive) == 0;
}

QString launchTargetId(const QJsonObject& command, const QJsonObject& normalizedParams)
{
    const QJsonObject requestParams = command.value("params").toObject();
    const QStringList keys{ "targetId", "target_id", "targetAgentId", "target_agent_id" };
    for (const QString& key : keys) {
        const QJsonValue value = requestParams.contains(key)
            ? requestParams.value(key)
            : normalizedParams.value(key);
        const QString targetId = value.isString()
            ? value.toString().trimmed()
            : value.isDouble() ? QString::number(static_cast<qulonglong>(value.toDouble())) : QString();
        if (!targetId.isEmpty()) return targetId;
    }
    return QString();
}

QJsonObject physicalLaunchEvidence(iagnt::Instagent* agent, const AgentCommandLedgerRecord& record)
{
    if (!agent || !record.launchInitiallyMounted || agent->mounting_parent() != nullptr) {
        return QJsonObject();
    }
    if (agent->lifespan_status() != iagnt::AgentLifeSpanWorking) {
        return QJsonObject();
    }
    auto* dynamics = agent->current_dynamics_or_null();
    if (!dynamics) return QJsonObject();

    double lon = 0.0, lat = 0.0, hgt = 0.0;
    int ref = 0;
    agent->position(lon, lat, hgt, ref);
    const double speed = agent->speed();
    if (!std::isfinite(lon) || !std::isfinite(lat) || !std::isfinite(hgt) ||
        !std::isfinite(speed) || (lon == 0.0 && lat == 0.0) || speed <= 0.1) {
        return QJsonObject();
    }

    QJsonObject evidence{
        { "kind", "launch_started" },
        { "evidenceSource", "engine_runtime" },
        { "projectileAgentId", record.agentId },
        { "targetId", record.targetId },
        { "position", QJsonObject{
            { "lon", lon }, { "lat", lat }, { "alt", hgt }, { "ref", ref }
        } },
        { "speed", speed },
        { "dynamicsMode", dynamics->get_current_mode() }
    };
    return evidence;
}

QJsonObject projectileTerminalEvidence(iagnt::Instagent* projectile, const AgentCommandLedgerRecord& record)
{
    if (!record.launchStarted || record.projectileTerminal) return QJsonObject();

    const UINT64 projectileId = record.agentId.toULongLong();
    iagnt::Instagent* actualTarget = nullptr;
    for (const auto agentId : iagnt::InstagentPool::instance()->instagent_ids()) {
        auto* candidate = iagnt::InstagentPool::instance()->instagnt_or_null(agentId);
        if (!candidate || candidate->lifespan_status() == iagnt::AgentLifeSpanWorking) continue;
        if (record.physicalHitBaselineTargetIds.count(QString::number(agentId).toStdString()) > 0) continue;
        if (candidate->was_destroyed_by_physical_hit() &&
            candidate->physical_hit_source_agent_id() == projectileId) {
            actualTarget = candidate;
            break;
        }
    }

    const bool projectileEnded = !projectile ||
        projectile->lifespan_status() != iagnt::AgentLifeSpanWorking;
    if (!actualTarget && !projectileEnded) return QJsonObject();

    auto* terminalAgent = actualTarget ? actualTarget : projectile;
    double lon = 0.0, lat = 0.0, hgt = 0.0;
    int ref = 0;
    if (terminalAgent) terminalAgent->position(lon, lat, hgt, ref);

    const QString actualTargetId = actualTarget
        ? QString::number(actualTarget->instagent_id())
        : QString();
    const QString outcome = actualTarget
        ? (actualTargetId == record.targetId
            ? QStringLiteral("hit_intended")
            : QStringLiteral("hit_other"))
        : QStringLiteral("lost");
    QJsonObject evidence{
        { "kind", "projectile_terminal" },
        { "evidenceSource", "engine_runtime" },
        { "projectileAgentId", record.agentId },
        { "intendedTargetId", record.targetId },
        { "outcome", outcome },
        { "terminalReason", actualTarget ? QStringLiteral("physical_hit") : QStringLiteral("lifespan_invalid") },
        { "terminalSimTime", geactorhub::ConfigManager::getInstance().sim_timestamp() },
        { "impactLocation", QJsonObject{
            { "lon", lon }, { "lat", lat }, { "alt", hgt }, { "ref", ref }
        } }
    };
    if (!actualTargetId.isEmpty()) evidence.insert("actualTargetId", actualTargetId);
    return evidence;
}

std::unordered_set<std::string> physicalHitTargetsBySource(UINT64 sourceAgentId)
{
    std::unordered_set<std::string> targets;
    if (sourceAgentId == 0) return targets;
    for (const auto agentId : iagnt::InstagentPool::instance()->instagent_ids()) {
        auto* candidate = iagnt::InstagentPool::instance()->instagnt_or_null(agentId);
        if (!candidate || !candidate->was_destroyed_by_physical_hit()) continue;
        if (candidate->physical_hit_source_agent_id() == sourceAgentId) {
            targets.insert(QString::number(agentId).toStdString());
        }
    }
    return targets;
}

QJsonObject targetEffectEvidence(const QJsonObject& terminalEvidence)
{
    const QString actualTargetId = terminalEvidence.value("actualTargetId").toString();
    if (actualTargetId.isEmpty()) return QJsonObject();
    return QJsonObject{
        { "kind", "target_effect" },
        { "evidenceSource", "engine_runtime" },
        { "effectState", "destroyed" },
        { "effectReason", "physical_hit" },
        { "targetId", actualTargetId },
        { "effectSourceAgentId", terminalEvidence.value("projectileAgentId") },
        { "simTime", terminalEvidence.value("terminalSimTime") }
    };
}

QJsonObject statusFromValidation(const QJsonObject& command, const QJsonObject& validation, bool accepted, const QString& state, const QString& message)
{
    QJsonObject status{
        { "accepted", accepted },
        { "commandId", commandIdFromJson(command) },
        { "executorId", command.value("executorId").toString() },
        { "contractId", validation.value("contractId").toString() },
        { "contractDigest", validation.value("contractDigest").toString() },
        { "state", state },
        { "message", message },
        { "requestParams", validation.value("requestParams") },
        { "resolvedParams", validation.value("resolvedParams") },
        { "executionParams", validation.value("executionParams") },
        { "normalizedParams", validation.value("normalizedParams") },
        { "orderedParams", validation.value("orderedParams") },
        { "dispatchPlan", validation.value("dispatchPlan") },
        { "errors", validation.value("errors").toArray() }
    };
    const QString taskGoalId = command.value("taskGoalId").toString();
    if (!taskGoalId.isEmpty()) {
        status.insert("taskGoalId", taskGoalId);
    }
    return status;
}

QJsonObject commandObjectFromDto(
    const std::shared_ptr<oatpp::parser::json::mapping::ObjectMapper>& mapper,
    const oatpp::Object<AgentCommandDto>& dto)
{
    if (!dto) {
        return QJsonObject{};
    }
    auto text = mapper->writeToString(dto);
    return aos::AosKernelCommon::string_to_json_object(QString::fromStdString(text));
}

template <typename DtoT>
oatpp::Object<DtoT> dtoFromJson(
    const std::shared_ptr<oatpp::parser::json::mapping::ObjectMapper>& mapper,
    const QJsonObject& obj)
{
    oatpp::String text = compactJson(obj).toStdString();
    return mapper->readFromString<oatpp::Object<DtoT>>(text);
}

QJsonObject notFoundCommandStatusJson(const QString& commandId)
{
    const QJsonArray errors{ commandErrorJson("command_not_found", QString("Command \"%1\" was not found").arg(commandId), QStringList() << "commandId") };
    return QJsonObject{
        { "accepted", false },
        { "commandId", commandId.isEmpty() ? QStringLiteral("unknown-command") : commandId },
        { "state", "rejected" },
        { "message", "command not found" },
        { "errors", errors }
    };
}
}

#define AXNRUNNINGPLAN_VALID (1)



namespace geactorhub {

bool DriverPool::dispatch_ooda_remove_echo_direct(const gaeacomm::ConnectionRedis::tagOODAItem &_oodadata)
{
    if(_oodadata.ooda_type != gaeacomm::ConnectionRedis::get_o1_senseby())
    {
        return false;
    }

    const QString target_fusion_prefix = gaeacomm::ConnectionRedis::get_tgtfsn_id_();
    if(!_oodadata.src.startsWith(target_fusion_prefix))
    {
        LAVIC_GAEA841_TRACE_STREAM << "[GAEA-841][ooda_remove] driverpool_ooda_remove_echo_direct_skip"
                  << " reason=src_not_target_fusion"
                  << " src=" << _oodadata.src.toStdString()
                  << " dst=" << _oodadata.dst.toStdString()
                  << " type=" << _oodadata.ooda_type.toStdString()
                  << std::endl;
        return false;
    }

    const QString target_fusion_suffix = _oodadata.src.mid(target_fusion_prefix.size());
    const QStringList target_fusion_parts = target_fusion_suffix.split("_");
    bool sensor_ok = false;
    bool target_ok = false;
    const UINT64 sensor_agent_id = target_fusion_parts.size() >= 1 ? target_fusion_parts.at(0).toULongLong(&sensor_ok) : 0;
    const UINT64 target_agent_id = _oodadata.dst.toULongLong(&target_ok);
    if(!sensor_ok || !target_ok || sensor_agent_id == 0 || target_agent_id == 0)
    {
        LAVIC_GAEA841_TRACE_STREAM << "[GAEA-841][ooda_remove] driverpool_ooda_remove_echo_direct_skip"
                  << " reason=parse_failed"
                  << " src=" << _oodadata.src.toStdString()
                  << " dst=" << _oodadata.dst.toStdString()
                  << " type=" << _oodadata.ooda_type.toStdString()
                  << " sensor_ok=" << (sensor_ok ? 1 : 0)
                  << " target_ok=" << (target_ok ? 1 : 0)
                  << std::endl;
        return false;
    }

    AgentDataDriver *targetDriver = dynamic_cast<AgentDataDriver*>(get_driver_by_agent_id(target_agent_id));
    LAVIC_GAEA841_TRACE_STREAM << "[GAEA-841][ooda_remove] driverpool_ooda_remove_echo_direct_dispatch"
              << " src=" << _oodadata.src.toStdString()
              << " dst=" << _oodadata.dst.toStdString()
              << " type=" << _oodadata.ooda_type.toStdString()
              << " sensor=" << sensor_agent_id
              << " target=" << target_agent_id
              << " hit_driver=" << (targetDriver ? 1 : 0)
              << " sim=" << ConfigManager::getInstance().sim_timestamp()
              << std::endl;
    if(!targetDriver)
    {
        return false;
    }

    EVENT_INFO eventinfo;
    memset(&eventinfo, 0, sizeof(EVENT_INFO));
    eventinfo.m_sensorid = sensor_agent_id;
    eventinfo.m_entityid = target_agent_id;
    eventinfo.m_sensingmediaid = 0;
    eventinfo.m_sensorposinfo.PARAM_sim_timestamp = ConfigManager::getInstance().sim_timestamp() * LON_LAT_ACCURACY;
    eventinfo.m_entityposinfo.PARAM_sim_timestamp = eventinfo.m_sensorposinfo.PARAM_sim_timestamp;
    eventinfo.m_sensorproprety.PARAM_wave_usage = static_cast<UINT8>(ifldmd::WAVE_PTY_USAGE_ECHOSENSE);
    eventinfo.m_sensorproprety.PARAM_wave_modsig_id = 0;
    eventinfo.m_sensorproprety.PARAM_source_sensingmediaid = 0;
    eventinfo.m_timestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();

    BaseDataDriver::tagEventItem eventitem{E_EVENT_MODE_REMOVE,
                                           eventinfo,
                                           BaseDataDriver::E_EVENT_DEAL_OBJECT_TYPE_ENTITY,
                                           sensor_agent_id,
                                           target_agent_id,
                                           sensor_agent_id,
                                           target_agent_id,
                                           BaseDataDriver::E_ULID_TYPE_AGENT,
                                           BaseDataDriver::E_ULID_TYPE_AGENT,
                                           0};
    memset(&eventitem.m_sensor_iffcode, 0, sizeof(eventitem.m_sensor_iffcode));
    memset(&eventitem.m_entity_iffcode, 0, sizeof(eventitem.m_entity_iffcode));

    trigger_smd_update_by_ooda_callback(sensor_agent_id, target_agent_id, eventitem);
    return true;
}

DriverPool &DriverPool::getInstance()
{
    static DriverPool driverpool;
    return driverpool;
}

DriverPool::DriverPool(QObject *parent)
    :QObject(parent),
    m_pGaeactorHubManager(nullptr),
    m_step_event_id(0),
    m_pTransTool(nullptr),
    m_peventDriver(nullptr),
    m_pStepEventDriver(nullptr),
    m_pStepProcessor(nullptr),
    m_p_action_event_processor(nullptr),
    m_p_http_event_processor(nullptr),
    m_p_heartbeat_event_processor(nullptr),
    m_p_commstacksendframe_processor(nullptr),
    m_ecal_frame_processor(nullptr),
    m_custom_msgframe_processor(nullptr),
    m_p_patterncreateinstance_processor(nullptr),
#ifndef USING_GENERATE_EVENTS_ONLY_BY_TRIGGER_REFRESH_MANAUAL
    m_generate_secondary_event_processor(nullptr),
#endif
    m_deal_event_processor(nullptr),
    m_is_experiment_running(false),
    m_enteringCriterions(nullptr),
    m_exitingCriterions(nullptr),
    m_deal_evaluate_taskflow_finished(false)
{
    m_gaeactor_hub_id = gng::GengineCommon::generate_random_positive_uint64();

    QString tracestr = QString("gaeactor_hub_id %1").arg(m_gaeactor_hub_id);
    LOG_PRINT_STR_EX(tracestr);

    update_timer_freq(1.0);
    m_jsonmapper = oatpp::parser::json::mapping::ObjectMapper::createShared();
    m_jsonmapper->getSerializer()->getConfig()->useBeautifier = false;
    m_http_actioncmd_metrics_begin_ts_ms.store(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());

    gaeacomm::ConnectionRedis::getInstance().set_deal_ooda_data_callback(std::bind(&DriverPool::collect_debugl_ooda_data_callback, this, std::placeholders::_1));

    auto& gaeacommins = gaeacomm::GaeaComm::getInstance();

    gaeacommins.conn_channel().set_targetinfo_remove_callback(std::bind(&DriverPool::deal_targetinfo_remove_callback, this, std::placeholders::_1));
    gaeacommins.set_comm_sent_string_params_callback(std::bind(&DriverPool::slot_comm_sent_string_params,this, std::placeholders::_1,std::placeholders::_2,std::placeholders::_3,std::placeholders::_4,std::placeholders::_5));
    gaeacommins.set_comm_sent_double_params_callback(std::bind(&DriverPool::slot_comm_sent_double_params,this, std::placeholders::_1,std::placeholders::_2,std::placeholders::_3,std::placeholders::_4,std::placeholders::_5));
    gaeacommins.set_comm_sent_position_params_callback(std::bind(&DriverPool::slot_comm_sent_position_params,this, std::placeholders::_1,std::placeholders::_2,std::placeholders::_3,std::placeholders::_4,std::placeholders::_5,std::placeholders::_6,std::placeholders::_7,std::placeholders::_8));
    gaeacommins.set_comm_sent_location_params_callback(std::bind(&DriverPool::slot_comm_sent_location_params,this, std::placeholders::_1,std::placeholders::_2,std::placeholders::_3,std::placeholders::_4,std::placeholders::_5,std::placeholders::_6,std::placeholders::_7,std::placeholders::_8,std::placeholders::_9));
    gaeacommins.set_comm_stack_sent_frame_params_callback(std::bind(&DriverPool::slot_comm_stack_sent_frame_params,this, std::placeholders::_1,std::placeholders::_2,std::placeholders::_3,std::placeholders::_4,std::placeholders::_5,std::placeholders::_6,std::placeholders::_7,std::placeholders::_8));
#ifdef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    // Code Anchor: UtbgxU5Drq
    commclusterservice::CommClusterServiceManagerInterface::getInstance().init();
    commclusterservice::CommClusterServiceManagerInterface::getInstance().set_commstack_frame_callback(std::bind(&gaeacomm::GaeaComm::deal_receive_protobuf_data_ex_callback, &gaeacommins, std::placeholders::_1, std::placeholders::_2));
    gaeacommins.set_comm_stack_sent_frame_callback(std::bind(&DriverPool::set_comm_stack_sent_frame, this, std::placeholders::_1));
#else
    m_agent_changed_sync_status.insert(std::make_pair(QString::fromStdString(gaeacomm::ConnectionRedis::get_commclusterservice_sets()+"_subscribe"), 0));
#endif

#ifdef USING_SENSORCLUSTERSERVICE_EXPORT_LIB
    sensorclusterservice::SensorClusterServiceManagerInterface::getInstance().init();
#else
    m_agent_sensing_changed_sync_status.insert(std::make_pair(QString::fromStdString(gaeacomm::ConnectionRedis::get_sensorclusterservice_sets()+"_subscribe"), 0));
#endif

#ifdef USING_COGNITIVECLUSTERSERVICE_EXPORT_LIB
    // Code Anchor: 5BW04pudfY
    cognitiveclusterservice::CognitiveClusterServiceManagerInterface::getInstance().init();
    cognitiveclusterservice::CognitiveClusterServiceManagerInterface::getInstance().set_deal_data_send_callback(std::bind(&DriverPool::deal_sendBinaryData, this, std::placeholders::_1, std::placeholders::_2));
#else
    m_agent_changed_sync_status.insert(std::make_pair(QString::fromStdString(gaeacomm::ConnectionRedis::get_commphysicallayerservice_sets()+"_subscribe"), 0));
    m_agent_sensing_changed_sync_status.insert(std::make_pair(QString::fromStdString(gaeacomm::ConnectionRedis::get_commphysicallayerservice_sets()+"_subscribe"), 0));
#endif


#ifdef USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB
    phylyr::CommPhysicalLayerServiceManagerInterface::getInstance().init();
#else
    m_agent_changed_sync_status.insert(std::make_pair(QString::fromStdString(gaeacomm::ConnectionRedis::get_commphysicallayerservice_sets()+"_subscribe"), 0));
#endif


#ifdef USING_DOCTRINESERVICE_EXPORT_LIB
    // Code Anchor: qyJuNCsL5q
    doctrineclusterservice::DoctrineClusterServiceManagerInterface::getInstance().init();
    doctrineclusterservice::DoctrineClusterServiceManagerInterface::getInstance().set_exec_cmd_callback(std::bind(&DriverPool::deal_agent_action_cmd, this, std::placeholders::_1));
#else
    m_agent_changed_sync_status.insert(std::make_pair(QString::fromStdString(gaeacomm::ConnectionRedis::get_doctrineclusterservice_sets()+"_subscribe"), 0));
#endif


    /*

     Code Anchor: SBU79px0gD

     m_pStepEventDriver can bind ONLY ONE callback function ,here is THE eventdriver_callback
     addevent_run eventinfo_driveralive 

     */

    m_pStepEventDriver = new eventutils::GaeactorHubUVEventDriver(this);
    m_pStepEventDriver->set_event_callback(std::bind(&DriverPool::eventdriver_callback,this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

    m_pStepEventDriver->start();

    // eventparam::event_param_base* pParam, const UINT64& event_id, const E_EVENT_TYPE_ID& eventtype;
    {
        eventutils::tagEventInfo eventinfo_driveralive;
        eventinfo_driveralive.e_update_type = eventutils::E_EVENT_UPDATE_TYPE_REPEAT_PERIOD;
        eventinfo_driveralive.m_eventId = gng::GengineCommon::generate_random_positive_uint64();
        eventinfo_driveralive.timeout = 1000;
        eventinfo_driveralive.bEnableAdjustSpeed = false;
        eventinfo_driveralive.bEnablePause = false;
        eventinfo_driveralive.repeattimes = 0;
        eventinfo_driveralive.peventpayload.m_eventtype = E_EVENT_TYPE_ID_EVENT_DRIVER_ALIVE;
        TIMESTAMP_TYPE curtimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
        eventinfo_driveralive.peventpayload.m_itime = curtimestamp+1000;

        m_pStepEventDriver->addevent_run(std::move(eventinfo_driveralive));
    }

#if 1
#if 0
    m_peventDriver = new eventutils::GaeactorHubEventDriver(this);
#else
    m_peventDriver = new eventutils::GaeactorHubUVEventDriver(this);
#endif
    /*
     
     Code Anchor: 52X2s1Bgw6

     m_peventDriver can bind ONLY ONE callback function ,here is THE eventdriver_callback
     addevent_run eventinfo_driveralive
    
     */
    m_peventDriver->set_event_callback(std::bind(&DriverPool::eventdriver_callback,this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

    m_peventDriver->start();

    m_publish_channel_debug_info = gaeactorcomm::GaeactorComm::getInstance().allocProtobufPublishTopicChannel<::msg::DebugInfo::msg_Debug_Info_Array> (SettingsConfig::getInstance().getTopicChannelFormat("debug_info").c_str());

    m_publish_channel_custom_cmd_info = gaeactorcomm::GaeactorComm::getInstance().allocPublishTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_PUBLISH_CUSTOM_CMD_INFO_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);

    m_subscribe_channel_agent_sensing_update_cluster_recv = gaeactorcomm::GaeactorComm::getInstance().allocSubscribeTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(std::string(ECAL_CHANNEL_GAEACTORHUB_AGENT_CHANGED_STR)+"_subscribe").c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);
    m_subscribe_channel_agent_update_cluster_recv = gaeactorcomm::GaeactorComm::getInstance().allocSubscribeTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(std::string(ECAL_CHANNEL_GAEACTORHUB_AGENT_SENSING_CHANGED_STR)+"_subscribe").c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);
    gaeactorcomm::GaeactorComm::getInstance().set_string_data_callback(m_subscribe_channel_agent_sensing_update_cluster_recv,std::bind(&DriverPool::deal_sync_data_return_callback,this,std::placeholders::_1,std::placeholders::_2));
    gaeactorcomm::GaeactorComm::getInstance().set_string_data_callback(m_subscribe_channel_agent_update_cluster_recv,std::bind(&DriverPool::deal_sync_data_return_callback,this,std::placeholders::_1,std::placeholders::_2));

    //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    {
        TIMESTAMP_TYPE curtimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
        eventutils::tagEventInfo eventinfo_driveralive;
        eventinfo_driveralive.e_update_type = eventutils::E_EVENT_UPDATE_TYPE_REPEAT_PERIOD;
        eventinfo_driveralive.m_eventId = gng::GengineCommon::generate_random_positive_uint64();
        eventinfo_driveralive.timeout = 1000;
        eventinfo_driveralive.bEnableAdjustSpeed = false;
        eventinfo_driveralive.bEnablePause = false;
        eventinfo_driveralive.repeattimes = 0;
        eventinfo_driveralive.peventpayload.m_eventtype = E_EVENT_TYPE_ID_EVENT_DRIVER_ALIVE;
        eventinfo_driveralive.peventpayload.m_itime = curtimestamp+1000;

        m_peventDriver->addevent_run(std::move(eventinfo_driveralive));
    }
#else
    m_peventDriver = m_pStepEventDriver;
#endif


    auto registerHearBeatEvent=[](eventutils::GaeactorHubUVEventDriver *_peventDriver,const E_EVENT_TYPE_ID &_eventtype,const UINT64 &timeout)
    {
        //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        eventutils::tagEventInfo eventinfo;
        eventinfo.e_update_type = eventutils::E_EVENT_UPDATE_TYPE_REPEAT_PERIOD;
        eventinfo.m_eventId = gng::GengineCommon::generate_random_positive_uint64();
        eventinfo.timeout = timeout;
        eventinfo.bEnableAdjustSpeed = false;
        eventinfo.repeattimes = 0;
        eventinfo.peventpayload.m_eventtype = _eventtype;
        TIMESTAMP_TYPE curtimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
        eventinfo.peventpayload.m_itime = curtimestamp + SettingsConfig::getInstance().heartbeatwebInterval();

        eventparam::event_param_trigger_heart_beat *ptrigger_heart_beat = new eventparam::event_param_trigger_heart_beat(eventinfo.peventpayload.m_itime);
        if(ptrigger_heart_beat)
        {
            eventinfo.peventpayload.append_event_param_ptr(ptrigger_heart_beat, true);
        }
        _peventDriver->addevent_run(std::move(eventinfo));

    };
    registerHearBeatEvent(m_peventDriver, E_EVENT_TYPE_ID_OODA_UPDATE, SettingsConfig::getInstance().ooda_update_period());
    registerHearBeatEvent(m_peventDriver, E_EVENT_TYPE_ID_HEARTBEAT, SettingsConfig::getInstance().heartbeatwebInterval());
    //    registerHearBeatEvent(m_peventDriver, E_EVENT_TYPE_ID_COMMSNR, SettingsConfig::getInstance().commsnrInterval());
    registerHearBeatEvent(m_peventDriver, E_EVENT_TYPE_ID_SIMPARAMS, SettingsConfig::getInstance().simparamsInterval());
    registerHearBeatEvent(m_peventDriver, E_EVENT_TYPE_ID_REFRESHEDGE, SettingsConfig::getInstance().refreshedgeInterval());
    registerHearBeatEvent(m_peventDriver, E_EVENT_TYPE_ID_SYNCBINARYDATA, lavic_runtime_output_sync_interval_ms());

    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
    {
        registerHearBeatEvent(m_peventDriver, E_EVENT_TYPE_ID_ECAL_PUBLISH_PROCESS, lavic_runtime_ecal_publish_interval_ms());
#ifndef USING_COMMCLUSTERSERVICE_EXPORT_LIB
        registerHearBeatEvent(m_peventDriver, E_EVENT_TYPE_ID_ECAL_PUBLISH_COMMSTACKFRAME, lavic_runtime_commstack_publish_interval_ms());
#endif

    }
#if 0
    eventutils::tagEventInfo action_eventinfo;
    action_eventinfo.e_update_type = eventutils::E_EVENT_UPDATE_TYPE_REPEAT_PERIOD;
    action_eventinfo.m_eventId = gng::GengineCommon::generate_random_positive_uint64();
    action_eventinfo.timeout = ACTION_TIME_OUT;
    action_eventinfo.bEnableAdjustSpeed = false;
    action_eventinfo.repeattimes = 0;
    action_eventinfo.peventpayload.m_eventtype = E_EVENT_TYPE_ID_ACTION;
    TIMESTAMP_TYPE curtimestamp_action = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    action_eventinfo.peventpayload.m_itime = curtimestamp_action + ACTION_TIME_OUT;

    eventparam::event_param_trigger_action *ptrigger_action = new eventparam::event_param_trigger_action(eventinfo.peventpayload.m_itime);
    if(ptrigger_action)
    {
        action_eventinfo.peventpayload.append_event_param_ptr(ptrigger_action, true);
    }
    m_pStepEventDriver->addevent_run(std::move(action_eventinfo));
#endif
    //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    UINT32 usingThreads = runningmode::RunningModeConfig::getInstance().get_MODE_USING_AGENT_ACTION_UPDATE_PARALLEL() ? SettingsConfig::getInstance().advanced_cfg().gaeactor_hub_action_event_threads : 1;
    std::cout<<" gaeactor_hub_action_event_threads "<< usingThreads <<"\n";
    m_p_action_event_processor = new threadpoolutils::ThreadPoolProcessor<tagEventProcessItem>(" gaeactor_hub_action_event_threads ",usingThreads);
    m_p_action_event_processor->set_deal_event_func_callback(std::bind(&DriverPool::deal_event_callback, this,std::placeholders::_1));

    usingThreads = runningmode::RunningModeConfig::getInstance().get_MODE_USING_AGENT_ACTION_UPDATE_PARALLEL() ? SettingsConfig::getInstance().advanced_cfg().gaeactor_hub_http_event_threads : 1;
    std::cout<<" gaeactor_hub_http_event_threads "<< usingThreads <<"\n";
    m_p_http_event_processor = new threadpoolutils::ThreadPoolProcessor<tagEventHttpInputItem>(" gaeactor_hub_http_event_threads ",usingThreads);
    m_p_http_event_processor->set_deal_event_func_callback(std::bind(&DriverPool::deal_http_event_callback, this,std::placeholders::_1));

    usingThreads = runningmode::RunningModeConfig::getInstance().get_MODE_USING_AGENT_ACTION_UPDATE_PARALLEL() ? SettingsConfig::getInstance().advanced_cfg().gaeactor_hub_heartbeat_event_threads : 1;
    std::cout<<" gaeactor_hub_heartbeat_event_threads "<< usingThreads <<"\n";
    m_p_heartbeat_event_processor = new threadpoolutils::ThreadPoolProcessor<tagEventHeartBeatItem>(" gaeactor_hub_heartbeat_event_threads ",usingThreads);
    m_p_heartbeat_event_processor->set_deal_event_func_callback(std::bind(&DriverPool::deal_heartbeat_event_callback, this,std::placeholders::_1));

#ifndef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    usingThreads = runningmode::RunningModeConfig::getInstance().get_MODE_USING_AGENT_ACTION_UPDATE_PARALLEL() ? SettingsConfig::getInstance().advanced_cfg().gaeactor_hub_data_commstacksendframe_threads : 1;
    std::cout<<" gaeactor_hub_data_commstacksendframe_threads "<< usingThreads <<"\n";
    m_p_commstacksendframe_processor = new threadpoolutils::ThreadPoolProcessor<tagEventCommStackSendFrameItem>(" gaeactor_hub_data_commstacksendframe_threads ",usingThreads);
    m_p_commstacksendframe_processor->set_deal_event_func_callback(std::bind(&DriverPool::deal_commstacksendframe_event_callback, this,std::placeholders::_1));
#endif

    usingThreads = runningmode::RunningModeConfig::getInstance().get_MODE_USING_AGENT_ACTION_UPDATE_PARALLEL() ? SettingsConfig::getInstance().advanced_cfg().gaeactor_hub_data_ecal_sync_frame_threads : 1;
    std::cout<<" gaeactor_hub_data_ecal_sync_frame_threads "<< usingThreads <<"\n";
    m_ecal_frame_processor = new threadpoolutils::ThreadPoolProcessor<tagEventEcalFrameItem>(" gaeactor_hub_data_ecal_sync_frame_threads ",usingThreads);
    m_ecal_frame_processor->set_deal_event_func_callback(std::bind(&DriverPool::deal_ecal_frame_event_callback, this,std::placeholders::_1));

    usingThreads = runningmode::RunningModeConfig::getInstance().get_MODE_USING_AGENT_ACTION_UPDATE_PARALLEL() ? SettingsConfig::getInstance().advanced_cfg().gaeactor_hub_data_custom_msg_frame_threads : 1;
    std::cout<<" gaeactor_hub_data_custom_msg_frame_threads "<< usingThreads <<"\n";
    m_custom_msgframe_processor = new threadpoolutils::ThreadPoolProcessor<tagEventCostomMsgFrameItem>(" gaeactor_hub_data_custom_msg_frame_threads ",usingThreads);
    m_custom_msgframe_processor->set_deal_event_func_callback(std::bind(&DriverPool::deal_custom_msgframe_event_callback, this,std::placeholders::_1));

    usingThreads = runningmode::RunningModeConfig::getInstance().get_MODE_USING_AGENT_ACTION_UPDATE_PARALLEL() ? SettingsConfig::getInstance().advanced_cfg().gaeactor_hub_patterncreateinstance_threads : 1;
    std::cout<<" gaeactor_hub_patterncreateinstance_threads "<< usingThreads <<"\n";
    m_p_patterncreateinstance_processor = new threadpoolutils::ThreadPoolProcessor<tagEventPatternCreateInstanceItem>(" gaeactor_hub_patterncreateinstance_threads ",usingThreads);
    m_p_patterncreateinstance_processor->set_deal_event_func_callback(std::bind(&DriverPool::deal_patterncreateinstance_event_callback, this,std::placeholders::_1));

    usingThreads = runningmode::RunningModeConfig::getInstance().get_MODE_USING_AGENT_ACTION_UPDATE_PARALLEL() ? SettingsConfig::getInstance().advanced_cfg().gaeactor_hub_detect_event_threads : 1;
    std::cout<<" gaeactor_hub_detect_event_threads "<< usingThreads <<"\n";

    m_deal_event_processor = new threadpoolutils::DriverPoolEventProcessor<tagEventDealItem>(threadpoolutils::E_EVENT_DEAL_LEVEL_BY_STEP, " gaeactor_hub_detect_event_threads ",usingThreads, QThread::NormalPriority);
    m_deal_event_processor->set_deal_event_func_callback(std::bind(&DriverPool::deal_event_process, this, std::placeholders::_1),
                                                         std::bind(&DriverPool::deal_event_finished_event, this, std::placeholders::_1));
#ifndef USING_GENERATE_EVENTS_ONLY_BY_TRIGGER_REFRESH_MANAUAL
    m_generate_secondary_event_processor = new threadpoolutils::DriverPoolSecondaryEventProcessor<tagEventDealItem>(threadpoolutils::E_EVENT_DEAL_LEVEL_BY_EVENT_GENERATE, " gaeactor_hub_secondary_event_threads ",usingThreads, QThread::NormalPriority);
    m_generate_secondary_event_processor->set_deal_event_func_callback(std::bind(&DriverPool::deal_event_process, this,std::placeholders::_1),
                                                                       std::bind(&DriverPool::deal_event_finished_event, this, std::placeholders::_1));
#endif
    usingThreads = runningmode::RunningModeConfig::getInstance().get_MODE_USING_AGENT_STEP_UPDATE_PARALLEL() ? SettingsConfig::getInstance().advanced_cfg().gaeactor_hub_agent_step_threads : 1;
    std::cout<<" gaeactor_hub_agent_step_threads "<< usingThreads <<"\n";
    m_pStepProcessor = new threadpoolutils::DriverPoolStepProcessor<BaseDataDriver>(" gaeactor_hub_agent_step_threads ",usingThreads, QThread::HighPriority);
    m_pStepProcessor->set_deal_event_func_callback(std::bind(&DriverPool::deal_timer_driver_func_callback, this,std::placeholders::_1),
                                                   std::bind(&DriverPool::deal_step_refresh_event, this));
    m_pStepProcessor->set_step_batch_valid_func_callback([this]() {
        return m_step_dispatch_runtime_control_generation.load() == m_runtime_control_generation.load();
    });

    if(runningmode::RunningModeConfig::getInstance().get_START_RUN_STEP())
    {
        event_ctrl(eventutils::E_RUNNING_STATUS_TYPE_START);
    }


    m_enteringCriterions = new iagnt::ScenarioLifecycleCtrlsScript(nullptr,this);
    m_exitingCriterions = new iagnt::ScenarioLifecycleCtrlsScript(nullptr,this);

}

BaseDataDriver *DriverPool::findTargetDriver(UINT64 id)
{
    BaseDataDriver* pBaseDataDriver = nullptr;
    QReadLocker locker(&m_agentdataDrivers_mutex);
    auto itor = std::find_if(m_agentDataDrivers.begin(),
                             m_agentDataDrivers.end(),
                             [&](const std::unordered_map<QString, std::unordered_map<UINT64,BaseDataDriver*>>::value_type &vt){
                                 auto listdrivers_itor = vt.second.find(id);
                                 if(listdrivers_itor != vt.second.end() && listdrivers_itor->second && listdrivers_itor->second->id() == id)
                                 {
                                     pBaseDataDriver = listdrivers_itor->second;
                                     return true;
                                 }
                                 return false;
                             });
    if(itor != m_agentDataDrivers.end())
    {
        if(pBaseDataDriver)
        {
            return pBaseDataDriver;
        }
    }
    return nullptr;
}

bool DriverPool::removeTargetDriver(UINT64 id)
{
    bool bRet = false;
    QWriteLocker locker(&m_agentdataDrivers_mutex);
    auto itor = std::find_if(m_agentDataDrivers.begin(),
                             m_agentDataDrivers.end(),
                             [&](const std::unordered_map<QString, std::unordered_map<UINT64,BaseDataDriver*>>::value_type &vt){
                                 auto listdrivers_itor = vt.second.find(id);
                                 if(listdrivers_itor != vt.second.end() && listdrivers_itor->second && listdrivers_itor->second->id() == id)
                                 {
                                     return true;
                                 }
                                 return false;
                             });
    if(itor != m_agentDataDrivers.end())
    {
        auto listdrivers_itor = itor->second.begin();
        while(listdrivers_itor != itor->second.cend())
        {
            BaseDataDriver* pBaseDataDriver = listdrivers_itor->second;
            if(pBaseDataDriver && pBaseDataDriver->id() == id)
            {
                removeagentruntimeDrivers(pBaseDataDriver, id);
                ///////////////////////////////////////////////////
                removedataDriversMap(pBaseDataDriver->getIdStr());
                ///////////////////////////////////////////////////

                switch(pBaseDataDriver->driver_type())
                {
                case BaseDataDriver::E_DRIVER_TYPE_AGENT:
                {
                    AgentDataDriver* pAgentDataDriverTmp = dynamic_cast<AgentDataDriver*>(pBaseDataDriver);
                    if(pAgentDataDriverTmp)
                    {
                        disconnect(pAgentDataDriverTmp, &AgentDataDriver::removeSig, this, &DriverPool::removeSlot);
                    }
                }break;
                case BaseDataDriver::E_DRIVER_TYPE_PHOS:
                {
                    PhosDataDriver* pPhosDataDriverTmp = dynamic_cast<PhosDataDriver*>(pBaseDataDriver);
                    if(pPhosDataDriverTmp)
                    {
                        disconnect(pPhosDataDriverTmp, &PhosDataDriver::removeSig, this, &DriverPool::removeSlot);
                    }
                }break;
                default:{}break;
                }

                {
                    QWriteLocker locker(&m_agentDrivers_mutex);
                    auto _agentDrivers_itor = std::find_if(m_agentDrivers.begin(),
                                                           m_agentDrivers.end(),[&](const std::list<BaseDataDriver*> ::value_type &vt){
                                                               return vt == pBaseDataDriver;
                                                           });
                    if(_agentDrivers_itor != m_agentDrivers.end())
                    {
                        m_agentDrivers.erase(_agentDrivers_itor);
                    }
                }

                delete pBaseDataDriver;

                listdrivers_itor = itor->second.erase(listdrivers_itor);
                bRet = true;
                break;
            }
            listdrivers_itor++;
        }
        //m_dataDrivers.erase(itor);
    }
    return bRet;
}

DriverPool::~DriverPool()
{
    if(m_p_patterncreateinstance_processor != nullptr)
    {
        delete m_p_patterncreateinstance_processor;
        m_p_patterncreateinstance_processor = nullptr;
    }
#ifndef USING_GENERATE_EVENTS_ONLY_BY_TRIGGER_REFRESH_MANAUAL
    if(m_generate_secondary_event_processor != nullptr)
    {
        delete m_generate_secondary_event_processor;
        m_generate_secondary_event_processor = nullptr;
    }
#endif
    if(m_deal_event_processor != nullptr)
    {
        delete m_deal_event_processor;
        m_deal_event_processor = nullptr;
    }

    if(m_p_action_event_processor)
    {
        delete m_p_action_event_processor;
        m_p_action_event_processor = nullptr;
    }

    if(m_p_http_event_processor)
    {
        delete m_p_http_event_processor;
        m_p_http_event_processor = nullptr;
    }

    if(m_p_heartbeat_event_processor)
    {
        delete m_p_heartbeat_event_processor;
        m_p_heartbeat_event_processor = nullptr;
    }

    if(m_ecal_frame_processor)
    {
        delete m_ecal_frame_processor;
        m_ecal_frame_processor = nullptr;
    }

    if(m_p_commstacksendframe_processor)
    {
        delete m_p_commstacksendframe_processor;
        m_p_commstacksendframe_processor = nullptr;
    }

    if(m_custom_msgframe_processor)
    {
        delete m_custom_msgframe_processor;
        m_custom_msgframe_processor = nullptr;
    }

    {
        QMutexLocker locker(&m_http_actioncmd_latest_mutex);
        m_http_actioncmd_latest_by_agent.clear();
        m_http_actioncmd_pending_agents.clear();
    }


    if(m_pStepProcessor)
    {
        delete m_pStepProcessor;
        m_pStepProcessor = nullptr;
    }

    {
        QWriteLocker locker(&m_agentdataDrivers_mutex);
        auto itor = m_agentDataDrivers.begin();
        while(itor != m_agentDataDrivers.end())
        {
            auto listdrivers_itor = itor->second.begin();
            while(listdrivers_itor != itor->second.end())
            {
                if(listdrivers_itor->second)
                {
                    switch(listdrivers_itor->second->driver_type())
                    {
                    case BaseDataDriver::E_DRIVER_TYPE_AGENT:
                    {
                        AgentDataDriver* pAgentDataDriverTmp = dynamic_cast<AgentDataDriver*>(listdrivers_itor->second);
                        if(pAgentDataDriverTmp)
                        {
                            disconnect(pAgentDataDriverTmp, &AgentDataDriver::removeSig, this, &DriverPool::removeSlot);
                        }
                    }break;
                    case BaseDataDriver::E_DRIVER_TYPE_PHOS:
                    {
                        PhosDataDriver* pPhosDataDriverTmp = dynamic_cast<PhosDataDriver*>(listdrivers_itor->second);
                        if(pPhosDataDriverTmp)
                        {
                            disconnect(pPhosDataDriverTmp, &PhosDataDriver::removeSig, this, &DriverPool::removeSlot);
                        }
                    }break;
                    default:{}break;
                    }
                    listdrivers_itor->second->deleteLater();
                }
                listdrivers_itor++;
            }
            itor++;
        }
        m_agentDataDrivers.clear();
    }
    {
        QWriteLocker locker(&m_dataDriversMap_mutex);
        m_dataDriversMap.clear();
    }
#if 0

    {
        QWriteLocker locker(&m_agent_action_period_events_mutex);
        auto _agent_action_period_events_itor = m_agent_action_period_events.begin();
        while(_agent_action_period_events_itor != m_agent_action_period_events.end())
        {
            if(_agent_action_period_events_itor->second)
            {
                delete _agent_action_period_events_itor->second;
            }
            _agent_action_period_events_itor++;
        }
        m_agent_action_period_events.clear();
    }
#endif

    {
        QWriteLocker locker(&m_criterions_eventids_mutex);
        auto itor = m_criterions_eventids.begin();
        while(itor != m_criterions_eventids.end())
        {
            m_peventDriver->stop_clearevent(itor->second);
            itor++;
        }
        m_criterions_eventids.clear();
    }

    event_ctrl(eventutils::E_RUNNING_STATUS_TYPE_STOP);

    if(m_enteringCriterions)
    {
        m_enteringCriterions->deleteLater();
    }
    if(m_exitingCriterions)
    {
        m_exitingCriterions->deleteLater();
    }

    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_publish_channel_custom_cmd_info);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_publish_channel_debug_info);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_subscribe_channel_agent_sensing_update_cluster_recv);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_subscribe_channel_agent_update_cluster_recv);
}

bool DriverPool::http_data_input(E_DATA_TYPE eDataType, const QJsonObject &obj)
{
    QJsonObject objtmp = obj;
    append_http_data_input_to_deal(std::move(eDataType), std::move(objtmp), 0, std::string());
    return true;
}

void DriverPool::deal_timer_driver_func_callback(BaseDataDriver *pBaseDataDriver)
{
    if(nullptr == pBaseDataDriver)
    {
        return;
    }

    if(m_peventDriver)
    {
        auto status = m_peventDriver->running_status();
        if(eventutils::E_RUNNING_STATUS_TYPE_START != status &&
           eventutils::E_RUNNING_STATUS_TYPE_RESUME != status)
        {
            return;
        }
    }

    AgentDataDriver* pAgentDataDriver = dynamic_cast<AgentDataDriver*>(pBaseDataDriver);
    if(pAgentDataDriver)
    {
        pAgentDataDriver->timer_driver(ConfigManager::getInstance().dt(),
                                       ConfigManager::getInstance().heartbeat_one_second_sim_step_second(),
                                       ConfigManager::getInstance().step_interval());
    }
}

void DriverPool::deal_step_refresh_event()
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
    {
        release_step_after_refresh_event();
    }
    else
    {
        //////////////////////////////////////////////////////////////////////////////////////////////////////////
        //////////////////////////////////////////////////////////////////////////////////////////////////////////
        //////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef USING_GENERATE_EVENTS_ONLY_BY_TRIGGER_REFRESH_MANAUAL
        //修改事件处理的流程，将deal_step_refresh_event生成的事件并行多线程处理，并能监控事件的完成情况
        //不在刷新生成事件的线程中处理事件
        runningmode::RunningModeConfig::getInstance().set_MODE_USING_DEAL_DETECT_EVENT_BY_GENERATE_THREAD(false);
        //并行多线程处理事件
        runningmode::RunningModeConfig::getInstance().set_MODE_USING_DEAL_DETECT_EVENT_PARALLEL(true);
//        std::cout<<"------------------------------refresh event\n";
#endif
        const bool using_incremental_detect_event =
            runningmode::RunningModeConfig::getInstance().get_MODE_USING_GENERATE_DETECT_EVENT_AFTER_AGENT_STEP_UPDATE_POS() ||
            runningmode::RunningModeConfig::getInstance().get_MODE_USING_GENERATE_DETECT_EVENT_AFTER_AGENT_STEP_UPDATE_SENSOR();

        // Incremental generation emits add/update on change. Step completion only
        // sweeps already-missing events so expired removes are not stranded.
        if(using_incremental_detect_event)
        {
            if(m_pTransTool)
            {
                m_pTransTool->sweep_stale_events();
            }
            release_step_after_refresh_event();
            return;
        }

        if(m_pTransTool)
        {
            m_pTransTool->deal_step_refresh_event();
        }
        // Event callbacks are processed by m_deal_event_processor. Keeping the
        // simulation step blocked on that async batch caused multi-agent runs to
        // pause until the 2s force-recovery path fired.
        release_step_after_refresh_event();
        //////////////////////////////////////////////////////////////////////////////////////////////////////////
        //////////////////////////////////////////////////////////////////////////////////////////////////////////
        //////////////////////////////////////////////////////////////////////////////////////////////////////////
    }
}

void DriverPool::deal_event_finished_event(const threadpoolutils::E_EVENT_DEAL_LEVEL &e_event_deal_level)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)

    auto event_processor_detail = [&]() -> QString {
        if(!m_deal_event_processor)
        {
            return QStringLiteral("processor=null direct_queue=%1")
                .arg(static_cast<qulonglong>(m_event_generate_direct_queues.size_approx()));
        }
        const auto stats = m_deal_event_processor->runtime_stats();
        return QStringLiteral("%1 is_finished=%2 direct_queue=%3")
            .arg(describe_event_processor_stats(stats))
            .arg(m_deal_event_processor->isDealEventFinished() ? 1 : 0)
            .arg(static_cast<qulonglong>(m_event_generate_direct_queues.size_approx()));
    };

    append_lavic_ooda_chain_log(QStringLiteral("driver_event_finished_callback"),
                                QStringLiteral("level=%1 %2")
                                    .arg(static_cast<int>(e_event_deal_level))
                                    .arg(event_processor_detail()));

    auto trigger_next_stop=[&](){
#ifndef USING_GENERATE_EVENTS_ONLY_BY_TRIGGER_REFRESH_MANAUAL
        m_deal_event_processor->set_is_can_next_step(true);
#endif
    };

#ifdef USING_GENERATE_EVENTS_ONLY_BY_TRIGGER_REFRESH_MANAUAL
    switch(e_event_deal_level)
    {
    case threadpoolutils::E_EVENT_DEAL_LEVEL_BY_STEP_EMPTY:
    {
        //        std::stringstream ss;
        //        ss<<"-----------------------------------------------------------------------------------------------";
        //        ss<<" E_EVENT_DEAL_LEVEL_BY_STEP_EMPTY ";

        //        ss<<" enable to next step \n";
        //        std::cout<<ss.str();
        release_step_after_refresh_event();
        trigger_next_stop();
    }
    break;
    case threadpoolutils::E_EVENT_DEAL_LEVEL_BY_STEP:
    {
        if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT())
        {
            auto qsz = this->m_event_generate_direct_queues.size_approx();
            if(m_deal_event_processor && !m_deal_event_processor->is_can_next_step())
            {
                append_lavic_ooda_chain_log(QStringLiteral("driver_event_direct_queue_wait_processor"),
                                            QStringLiteral("approx_before=%1 %2")
                                                .arg(static_cast<qulonglong>(qsz))
                                                .arg(event_processor_detail()));
                break;
            }
            std::vector<tagEventDealItem> _driver_queues_vector;
            _driver_queues_vector.reserve(qsz);
            tagEventDealItem tempItem;
            while(m_event_generate_direct_queues.try_dequeue(tempItem))
            {
                _driver_queues_vector.push_back(std::move(tempItem));
            }
            //                std::stringstream ss;
            //                ss<<"-----------------------------------------------------------------------------------------------";
            //                ss<<" E_EVENT_DEAL_LEVEL_BY_STEP ";

            //                ss<<" deal direct generate events "<<_driver_queues_vector.size()<<"\n";
            //                std::cout<<ss.str();
            if(_driver_queues_vector.empty())
            {
                release_step_after_refresh_event();
                trigger_next_stop();
            }
            else
            {
                append_lavic_ooda_chain_log(QStringLiteral("driver_event_direct_queue_drain"),
                                            QStringLiteral("approx_before=%1 dequeued=%2 %3")
                                                .arg(static_cast<qulonglong>(qsz))
                                                .arg(static_cast<qulonglong>(_driver_queues_vector.size()))
                                                .arg(event_processor_detail()));
                m_deal_event_processor->deal_step_task_with_reset_append_deal(std::move(_driver_queues_vector));
            }
        }
        else
        {
            //            std::stringstream ss;
            //            ss<<"-----------------------------------------------------------------------------------------------";
            //            ss<<" E_EVENT_DEAL_LEVEL_BY_STEP ";

            //            ss<<" trigger refresh generate events \n";
            //            std::cout<<ss.str();
            if(m_pTransTool)
            {
                m_pTransTool->deal_step_refresh_event();
            }
            // Manual refresh mode can generate a second refresh after event
            // callbacks. Release the step here as well; otherwise the agent
            // step stays blocked until the 2s force-recovery path fires.
            release_step_after_refresh_event();
        }
    }
    break;
    default:break;
    }
#else

    switch(e_event_deal_level)
    {
    case threadpoolutils::E_EVENT_DEAL_LEVEL_BY_STEP_EMPTY:
    {
        //        std::stringstream ss;
        //        ss<<"-----------------------------------------------------------------------------------------------";
        //        ss<<" E_EVENT_DEAL_LEVEL_BY_STEP_EMPTY ";
        if((m_deal_event_processor && m_deal_event_processor->isDealEventFinished() && m_deal_event_processor->is_can_next_step()) &&
            (m_generate_secondary_event_processor && m_generate_secondary_event_processor->isDealEventFinished() && !m_generate_secondary_event_processor->isDealEventRunning()))
        {
            trigger_next_stop();
            //            ss<<" enable to next step \n";
        }
        //        else
        //        {
        //            ss<<" there have some event not deal finished \n";
        //        }
        //        std::cout<<ss.str();
    }
    break;
    case threadpoolutils::E_EVENT_DEAL_LEVEL_BY_STEP:
    {
        //检查事件次级处理线程池是否处理完毕【处理完成标志 且 不处于正在处理中【其中处理个数不为0即为在处理工程中，交由E_EVENT_DEAL_LEVEL_BY_EVENT_GENERATE来检查触发启动 next step】】
        if((m_deal_event_processor  && !m_deal_event_processor->is_can_next_step() && m_deal_event_processor->isDealEventFinished()) &&
            m_generate_secondary_event_processor && m_generate_secondary_event_processor->isDealEventFinished() )
        {
            trigger_next_stop();
        }
        else
        {
            std::stringstream ss;
            ss<<"----------------------------------------------------------------------------------------------- E_EVENT_DEAL_LEVEL_BY_STEP there have some event not deal finished \n";
            std::cout<<ss.str();
        }
    }
    break;
    case threadpoolutils::E_EVENT_DEAL_LEVEL_BY_EVENT_GENERATE:
    {
        if((m_deal_event_processor  && !m_deal_event_processor->is_can_next_step() && m_deal_event_processor->isDealEventFinished()) &&
            (m_generate_secondary_event_processor && m_generate_secondary_event_processor->isDealEventRunning() && m_generate_secondary_event_processor->isDealEventFinished()))
        {
            m_generate_secondary_event_processor->reset_deal_queue_to_start();
            trigger_next_stop();

            std::stringstream ss;
            ss<<"----------------------------------------------------------------------------------------------- E_EVENT_DEAL_LEVEL_BY_EVENT_GENERATE enable to next step \n";
            std::cout<<ss.str();
        }
        else
        {
            std::stringstream ss;
            ss<<"----------------------------------------------------------------------------------------------- E_EVENT_DEAL_LEVEL_BY_EVENT_GENERATE there have some event not deal finished \n";
            std::cout<<ss.str();
        }
    }break;
    default:break;
    }
#endif
}

void DriverPool::deal_eventdata_func_callback(const QByteArray &by)
{
    deal_transmitDataCallback((const BYTE *)by.data(), by.size());
}

void DriverPool::publish_step_update_channels()
{
#ifdef USING_TRANS_BY_ECAL
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
    {
        gaeacomm::GaeaComm::getInstance().conn_channel().publish_proto_array_channel(E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_PUBLISH |
                                                                                     E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_PUBLISH);
    }
#endif
}

void DriverPool::release_step_after_refresh_event()
{
    if(m_pTransTool)
    {
        static std::atomic<UINT64> s_last_posatt_publish_ms{0};
        const UINT64 now_ms = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
        const UINT64 publish_interval_ms = lavic_runtime_posatt_publish_interval_ms();
        UINT64 last_publish_ms = s_last_posatt_publish_ms.load();
        if((last_publish_ms == 0 || now_ms - last_publish_ms >= publish_interval_ms) &&
           s_last_posatt_publish_ms.compare_exchange_strong(last_publish_ms, now_ms))
        {
            m_pTransTool->triggerEntityPosAttDataBufToSend();
        }
    }

    bool should_publish_step_update = true;
    if(m_pStepProcessor)
    {
        should_publish_step_update = m_pStepProcessor->set_is_can_next_step(true);
    }
    if(should_publish_step_update)
    {
        publish_step_update_channels();
    }
}

//#define ENABLE_TRACE_LOG_LEVEL_EVENT_DETECT
void DriverPool::deal_transmitDataCallback(const BYTE *pData, UINT32 iLen)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    std::atomic_uint32_t queue_index = 0;
    std::atomic_uint32_t raw_event_count = 0;
    std::atomic_uint32_t filter_skip_count = 0;
    std::atomic_uint32_t filter_pass_count = 0;
    std::atomic_uint32_t direct_deal_count = 0;
    std::atomic_uint32_t enqueued_event_count = 0;
    std::atomic_uint32_t queue_insert_collision_count = 0;
    std::atomic_uint32_t no_sensor_driver_count = 0;
    std::atomic_uint32_t no_entity_driver_count = 0;
    tbb::concurrent_hash_map<uint32_t, tagEventDealItem> _buffer_event_queue;
    std::map<LavicCoverageFrameKey, LavicCoverageFrameSnapshot> coverage_frames;
    QMutex coverage_frames_mutex;

    int32_t datatype = *(int32_t*)(pData);
    uint32_t datalen = *(uint32_t*)(pData+sizeof(int32_t));
    append_lavic_ooda_chain_log(QStringLiteral("driver_event_callback_begin"),
                                QStringLiteral("datatype=%1 datalen=%2 iLen=%3")
                                    .arg(datatype)
                                    .arg(datalen)
                                    .arg(iLen));

    auto disptchEvnentToDriver =[&](const TYPE_ULID& sensorulid,const TYPE_ULID& entityulid, const TYPE_ULID& sensingmediaid, E_EVENT_MODE eventType, EVENT_INFO &eventinfo)
    {

        EASY_FUNCTION(profiler::colors::BlueGrey)
        raw_event_count.fetch_add(1, std::memory_order_relaxed);
        append_lavic_ooda_chain_log(QStringLiteral("driver_event_rx"),
                                    describe_driver_event(sensorulid, entityulid, sensingmediaid, eventType, eventinfo));
        const bool track_coverage_event = lavic_should_track_coverage_event(eventType, eventinfo);
        const LavicCoverageTrackKey coverage_key = track_coverage_event
            ? lavic_make_coverage_track_key(sensorulid, sensingmediaid, eventinfo)
            : LavicCoverageTrackKey{};
        const LavicCoverageFrameKey coverage_frame_key = track_coverage_event
            ? LavicCoverageFrameKey{coverage_key, lavic_make_coverage_frame_id(eventinfo)}
            : LavicCoverageFrameKey{};
        if(track_coverage_event)
        {
            if(eventType == E_EVENT_MODE_REMOVE)
            {
                lavic_forget_coverage_active_target(coverage_key, entityulid, eventinfo);
            }
        }
#ifdef ENABLE_TRACE_LOG_LEVEL_EVENT_DETECT
        std::stringstream ss;
        switch(eventinfo.m_sensorproprety.PARAM_wave_usage)
        {
        case ifldmd::WAVE_PTY_USAGE_UNDEFINED: ss <<"WAVE_PTY_USAGE_UNDEFINED";break;
        case ifldmd::WAVE_PTY_USAGE_ECHOSENSE: ss <<"WAVE_PTY_USAGE_ECHOSENSE";break;
        case ifldmd::WAVE_PTY_USAGE_INTFERNCE: ss <<"WAVE_PTY_USAGE_INTFERNCE";break;
        case ifldmd::WAVE_PTY_USAGE_SUPRESSOR: ss <<"WAVE_PTY_USAGE_SUPRESSOR";break;
        case ifldmd::WAVE_PTY_USAGE_LASERBURN: ss <<"WAVE_PTY_USAGE_LASERBURN";break;
        case ifldmd::WAVE_PTY_USAGE_VIBRATION: ss <<"WAVE_PTY_USAGE_VIBRATION";break;
        case ifldmd::WAVE_PTY_USAGE_MCRWVBURN: ss <<"WAVE_PTY_USAGE_MCRWVBURN";break;
        case ifldmd::WAVE_PTY_USAGE_SHOCKWAVE: ss <<"WAVE_PTY_USAGE_SHOCKWAVE";break;
        case ifldmd::WAVE_PTY_USAGE_DETECTION: ss <<"WAVE_PTY_USAGE_DETECTION";break;
        case ifldmd::WAVE_PTY_USAGE_EXPLOSION: ss <<"WAVE_PTY_USAGE_EXPLOSION";break;
        case ifldmd::WAVE_PTY_USAGE_SPACEOVLP: ss <<"WAVE_PTY_USAGE_SPACEOVLP";break;
        case ifldmd::WAVE_PTY_USAGE___COMM___: ss <<"WAVE_PTY_USAGE___COMM___";break;
        case ifldmd::WAVE_PTY_USAGE__INFRARED: ss <<"WAVE_PTY_USAGE__INFRARED";break;
        }

        switch (eventType)
        {
        case E_EVENT_MODE_ADD:
        {
            ss<<" add_event_sensor id "<<eventinfo.m_sensorid<<" sensingmedia id "<<eventinfo.m_sensingmediaid<<" entity id "<<eventinfo.m_entityid<<" [ "<<eventinfo.m_entityposinfo.PARAM_longitude<<" "<<eventinfo.m_entityposinfo.PARAM_latitude<<"] \n";
            TRACE_LOG_PRINT_EX2(ss);
        }break;
        case E_EVENT_MODE_UPDATE:
        {
            ss<<" update_event_sensor id "<<eventinfo.m_sensorid<<" sensingmedia id "<<eventinfo.m_sensingmediaid<<" entity id "<<eventinfo.m_entityid<<" [ "<<eventinfo.m_entityposinfo.PARAM_longitude<<" "<<eventinfo.m_entityposinfo.PARAM_latitude<<"] \n";
            TRACE_LOG_PRINT_EX2(ss);
        }break;
        case E_EVENT_MODE_REMOVE:
        {
            ss<<" remove_event_sensor id "<<eventinfo.m_sensorid<<" sensingmedia id "<<eventinfo.m_sensingmediaid<<" entity id "<<eventinfo.m_entityid<<" [ "<<eventinfo.m_entityposinfo.PARAM_longitude<<" "<<eventinfo.m_entityposinfo.PARAM_latitude<<"] \n";
            TRACE_LOG_PRINT_EX2(ss);
        }break;
        default:
            break;
        }
#endif
        QString filter_reason;
        bool b_deal_event = deal_event_filter(sensorulid, entityulid, sensingmediaid, eventType, eventinfo, &filter_reason);


        if(!b_deal_event)
        {
            filter_skip_count.fetch_add(1, std::memory_order_relaxed);
            append_lavic_ooda_chain_log(QStringLiteral("driver_event_filter_skip"),
                                        QStringLiteral("reason=%1 %2")
                                            .arg(filter_reason.isEmpty() ? QStringLiteral("unknown") : filter_reason)
                                            .arg(describe_driver_event(sensorulid, entityulid, sensingmediaid, eventType, eventinfo)));
#ifdef ENABLE_TRACE_LOG_LEVEL_EVENT_DETECT
            if(lavic_runtime_step_trace_log_enabled())
            {
                std::stringstream ss;
                ss<<"skip_deal_event "<<sensorulid<<" "<< sensingmediaid <<" "<<entityulid<<" "<<eventinfo.m_sensorproprety.PARAM_wave_usage<<"\n";
                TRACE_LOG_PRINT_EX2(ss);
            }
#endif
            return;
        }
        else
        {
            //        std::cout<<"----------------- deal event "<<sensorulid<<" "<< sensingmediaid <<" "<<entityulid<<" "<<eventinfo.m_sensorproprety.PARAM_wave_usage<<"\n";
            filter_pass_count.fetch_add(1, std::memory_order_relaxed);
        }

        BaseDataDriver::E_ULID_TYPE sensorulidType;
        BaseDataDriver::E_ULID_TYPE entityulidType;
        BaseDataDriver* sensordriverptr = nullptr;
        BaseDataDriver* entitydriverptr = nullptr;

        getRunningItemInfo(sensorulid, sensingmediaid, sensorulidType, sensordriverptr, true);
        getRunningItemInfo(entityulid, sensingmediaid, entityulidType, entitydriverptr, false);
        if(!sensordriverptr || !entitydriverptr)
        {
            if(!sensordriverptr)
            {
                no_sensor_driver_count.fetch_add(1, std::memory_order_relaxed);
            }
            if(!entitydriverptr)
            {
                no_entity_driver_count.fetch_add(1, std::memory_order_relaxed);
            }
            append_lavic_ooda_chain_log(QStringLiteral("driver_event_missing_driver"),
                                        QStringLiteral("sensor_driver=%1 entity_driver=%2 sensor_type=%3 entity_type=%4 %5")
                                            .arg(sensordriverptr ? 1 : 0)
                                            .arg(entitydriverptr ? 1 : 0)
                                            .arg(static_cast<int>(sensorulidType))
                                            .arg(static_cast<int>(entityulidType))
                                            .arg(describe_driver_event(sensorulid, entityulid, sensingmediaid, eventType, eventinfo)));
        }

        if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
        {
            if((entityulidType == BaseDataDriver::E_ULID_TYPE_POI_SCENE_RES) || (entityulidType == BaseDataDriver::E_ULID_TYPE_POI_AGENT_RES))
            {
                if(sensorulidType  == BaseDataDriver::E_ULID_TYPE_SENSINGMEDIA)
                {
                    deal_agent_poi_res_status(sensorulid, entityulid, sensingmediaid,eventType, entityulidType, (double)(eventinfo.m_timestamp/1000.0f), entitydriverptr);
                }
                append_lavic_ooda_chain_log(QStringLiteral("driver_event_return_poi_939"),
                                            describe_driver_event(sensorulid, entityulid, sensingmediaid, eventType, eventinfo));
                return;
            }
        }
        else
        {
#if 0
        if(entityulidType == BaseDataDriver::E_ULID_TYPE_POI_SCENE_RES)
        {
            if(sensorulidType  == BaseDataDriver::E_ULID_TYPE_SENSINGMEDIA)
            {
                deal_agent_poi_res_status(sensorulid, entityulid, sensingmediaid,eventType, entityulidType, eventinfo.m_timestamp, entitydriverptr);

                AgentDataDriver* pSensorBaseDataDriver = dynamic_cast<AgentDataDriver*>(sensordriverptr);
                if(pSensorBaseDataDriver)
                {
                    pSensorBaseDataDriver->deal_agent_sensingmedia_sleep(sensorulid, sensingmediaid, eventinfo.m_sensorproprety.PARAM_wave_modsig_id);
                }
            }
            return;
        }

        AgentDataDriver* pSensorBaseDataDriver = dynamic_cast<AgentDataDriver*>(sensordriverptr);
        if(pSensorBaseDataDriver)
        {
            if(pSensorBaseDataDriver->is_agent_sensingmedia_close_stop(sensorulid, sensingmediaid, eventinfo.m_sensorproprety.PARAM_wave_modsig_id))
            {
                return;
            }
        }
#else
            if((entityulidType == BaseDataDriver::E_ULID_TYPE_POI_SCENE_RES) || (entityulidType == BaseDataDriver::E_ULID_TYPE_POI_AGENT_RES))
            {
                if(sensorulidType  == BaseDataDriver::E_ULID_TYPE_SENSINGMEDIA)
                {
                    deal_agent_poi_res_status(sensorulid, entityulid, sensingmediaid,eventType, entityulidType, (double)(eventinfo.m_timestamp/1000.0f), entitydriverptr);
                }
            }
#endif
        }

        if(entityulidType == BaseDataDriver::E_ULID_TYPE_POI_AGENT ||
            entityulidType == BaseDataDriver::E_ULID_TYPE_POI_SCENE)
        {
            append_lavic_ooda_chain_log(QStringLiteral("driver_event_return_poi"),
                                        QStringLiteral("entity_type=%1 %2")
                                            .arg(static_cast<int>(entityulidType))
                                            .arg(describe_driver_event(sensorulid, entityulid, sensingmediaid, eventType, eventinfo)));
            return;
        }

        if(track_coverage_event && eventType != E_EVENT_MODE_REMOVE && sensordriverptr && entitydriverptr)
        {
            QMutexLocker coverage_locker(&coverage_frames_mutex);
            lavic_remember_coverage_frame_target(coverage_frames, coverage_frame_key, entityulid, eventinfo);
        }

        quint64 sensor_instagent_id = sensorulid;
        quint64 entity_instagent_id = entityulid;

        QString sensor_iffcode;
        QString entity_iffcode;

        if(sensordriverptr)
        {
            sensor_instagent_id = sensordriverptr->get_instagent_id();
            sensor_iffcode = sensordriverptr->iffcode();
        }
        if(sensor_instagent_id == 0)
        {
            sensor_instagent_id = sensorulid;
        }
        if(entitydriverptr)
        {
            entity_instagent_id = entitydriverptr->get_instagent_id();
            entity_iffcode = entitydriverptr->iffcode();
        }
        if(entity_instagent_id == 0)
        {
            entity_instagent_id = entityulid;
        }

        // Sensing-media drivers may not carry the owning agent's IFF code.
        // Resolve both endpoints from their runtime agent ids before deciding
        // whether a detection is allowed to enter OODA or the websocket echo
        // stream.
        if(auto* sensor_agent = iagnt::InstagentPool::instance()->instagnt_or_null(sensor_instagent_id))
        {
            sensor_iffcode = sensor_agent->iffcode();
        }
        if(auto* entity_agent = iagnt::InstagentPool::instance()->instagnt_or_null(entity_instagent_id))
        {
            entity_iffcode = entity_agent->iffcode();
        }
        const auto sensing_usage = eventinfo.m_sensorproprety.PARAM_wave_usage;
        const bool externally_observable_contact =
            sensing_usage == ifldmd::WAVE_PTY_USAGE_DETECTION ||
            sensing_usage == ifldmd::WAVE_PTY_USAGE_ECHOSENSE ||
            sensing_usage == ifldmd::WAVE_PTY_USAGE_EXPLOSION;
        if(externally_observable_contact && !sensor_iffcode.isEmpty() && sensor_iffcode == entity_iffcode)
        {
            append_lavic_ooda_chain_log(QStringLiteral("driver_event_skip_friendly_echo"),
                                        QStringLiteral("sensor=%1 sensor_agent=%2 entity=%3 entity_agent=%4 smd=%5 usage=%6 event_type=%7")
                                            .arg(sensorulid)
                                            .arg(sensor_instagent_id)
                                            .arg(entityulid)
                                            .arg(entity_instagent_id)
                                            .arg(sensingmediaid)
                                            .arg(static_cast<int>(sensing_usage))
                                            .arg(static_cast<int>(eventType)));
            return;
        }

        EVENT_KEY_TYPE eventtitle = EVENT_KEY_TYPE{ sensorulid, entityulid, sensingmediaid };
        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        record_event_to_sence(eventType, eventtitle, entityulidType);
        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////

        auto eventdeal_func=[&](BaseDataDriver* driverptr,tagEventDealItem &&eventdata)
        {
            if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_DEAL_DETECT_EVENT_BY_GENERATE_THREAD())
            {
                direct_deal_count.fetch_add(1, std::memory_order_relaxed);
                append_lavic_ooda_chain_log(QStringLiteral("driver_event_enqueue"),
                                            QStringLiteral("mode=direct driver_id=%1 dst_inst=%2 %3")
                                                .arg(driverptr ? driverptr->id() : 0)
                                                .arg(eventdata.instagent_id)
                                                .arg(describe_driver_event_item(eventdata.eventitem)));
                driverptr->eventDataDealCallback(eventdata.eventtitle, std::move(eventdata.eventitem));
            }
            else if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_DEAL_DETECT_EVENT_QUEUE_TO_AGENT_ACTION_THREAD())
            {
                enqueued_event_count.fetch_add(1, std::memory_order_relaxed);
                const uint32_t event_queue_index = queue_index.fetch_add(1, std::memory_order_relaxed);
                const QString event_detail = describe_driver_event_item(eventdata.eventitem);
                tbb::concurrent_hash_map<uint32_t, tagEventDealItem>::accessor _buffer_event_queue_accessor;
                const bool inserted = _buffer_event_queue.insert(_buffer_event_queue_accessor, event_queue_index);
                if(!inserted)
                {
                    queue_insert_collision_count.fetch_add(1, std::memory_order_relaxed);
                }
                _buffer_event_queue_accessor->second = std::move(eventdata);
                append_lavic_ooda_chain_log(QStringLiteral("driver_event_enqueue"),
                                            QStringLiteral("mode=action_queue driver_id=%1 dst_inst=%2 queue_index=%3 inserted=%4 %5")
                                                .arg(driverptr ? driverptr->id() : 0)
                                                .arg(_buffer_event_queue_accessor->second.instagent_id)
                                                .arg(event_queue_index)
                                                .arg(inserted ? 1 : 0)
                                                .arg(event_detail));
            }
            else if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_DEAL_DETECT_EVENT_PARALLEL())
            {
                enqueued_event_count.fetch_add(1, std::memory_order_relaxed);
                const uint32_t event_queue_index = queue_index.fetch_add(1, std::memory_order_relaxed);
                const QString event_detail = describe_driver_event_item(eventdata.eventitem);
                tbb::concurrent_hash_map<uint32_t, tagEventDealItem>::accessor _buffer_event_queue_accessor;
                const bool inserted = _buffer_event_queue.insert(_buffer_event_queue_accessor, event_queue_index);
                if(!inserted)
                {
                    queue_insert_collision_count.fetch_add(1, std::memory_order_relaxed);
                }
                _buffer_event_queue_accessor->second = std::move(eventdata);
                append_lavic_ooda_chain_log(QStringLiteral("driver_event_enqueue"),
                                            QStringLiteral("mode=parallel_queue driver_id=%1 dst_inst=%2 queue_index=%3 inserted=%4 %5")
                                                .arg(driverptr ? driverptr->id() : 0)
                                                .arg(_buffer_event_queue_accessor->second.instagent_id)
                                                .arg(event_queue_index)
                                                .arg(inserted ? 1 : 0)
                                                .arg(event_detail));
            }
        };

        if(sensordriverptr)
        {
            bool bSendToSensor = true;
            if(eventinfo.m_sensorproprety.PARAM_wave_usage == ifldmd::WAVE_PTY_USAGE_ECHOSENSE)
            {
                bSendToSensor = false;
            }

            if(bSendToSensor)
            {
                BaseDataDriver::tagEventItem eventitem{eventType,
                                                       eventinfo, \
                                                       BaseDataDriver::E_EVENT_DEAL_OBJECT_TYPE_SENSOR, \
                                                       sensor_instagent_id, \
                                                       entity_instagent_id, \
                                                       entity_instagent_id, \
                                                       sensorulid,\
                                                       sensorulidType,\
                                                       entityulidType,\
                                                       sensingmediaid};

                memset(&eventitem.m_sensor_iffcode,0, sizeof(eventitem.m_sensor_iffcode));
                memcpy_s(&eventitem.m_sensor_iffcode, sizeof(eventitem.m_sensor_iffcode), sensor_iffcode.toStdString().c_str(), sensor_iffcode.toStdString().size());

                memset(&eventitem.m_entity_iffcode,0, sizeof(eventitem.m_entity_iffcode));
                memcpy_s(&eventitem.m_entity_iffcode, sizeof(eventitem.m_entity_iffcode), entity_iffcode.toStdString().c_str(), entity_iffcode.toStdString().size());

                tagEventDealItem eventdata;
                eventdata.m_process_type = E_EVENT_PROCESS_TYPE_EVENT;
                eventdata.instagent_id = sensor_instagent_id;
                eventdata.eventtitle = std::move(eventtitle);
                eventdata.eventitem = std::move(eventitem);
                eventdeal_func(sensordriverptr, std::move(eventdata));
            }
            else
            {
                append_lavic_ooda_chain_log(QStringLiteral("driver_event_skip_sensor_echosense"),
                                            describe_driver_event(sensorulid, entityulid, sensingmediaid, eventType, eventinfo));
            }
        }

        if(entitydriverptr)
        {
            BaseDataDriver::tagEventItem eventitem{eventType, \
                                                   eventinfo, \
                                                   BaseDataDriver::E_EVENT_DEAL_OBJECT_TYPE_ENTITY, \
                                                   sensor_instagent_id, \
                                                   entity_instagent_id, \
                                                   sensor_instagent_id, \
                                                   entityulid, \
                                                   sensorulidType,\
                                                   entityulidType, \
                                                   sensingmediaid};

            memset(&eventitem.m_sensor_iffcode,0, sizeof(eventitem.m_sensor_iffcode));
            memcpy_s(&eventitem.m_sensor_iffcode, sizeof(eventitem.m_sensor_iffcode), sensor_iffcode.toStdString().c_str(), sensor_iffcode.toStdString().size());

            memset(&eventitem.m_entity_iffcode,0, sizeof(eventitem.m_entity_iffcode));
            memcpy_s(&eventitem.m_entity_iffcode, sizeof(eventitem.m_entity_iffcode), entity_iffcode.toStdString().c_str(), entity_iffcode.toStdString().size());


            tagEventDealItem eventdata;
            eventdata.m_process_type = E_EVENT_PROCESS_TYPE_EVENT;
            eventdata.instagent_id = entity_instagent_id;
            eventdata.eventtitle = std::move(eventtitle);
            eventdata.eventitem = std::move(eventitem);
            eventdeal_func(entitydriverptr, std::move(eventdata));
        }
    };

    switch (datatype) {
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_EVENT:
    {
        const char * pdata = (const char *)(pData + sizeof(int32_t) + sizeof(uint32_t));
        transeventlistdata transdata;
        memcpy(&transdata, pdata, sizeof(transeventlistdata));
        transeventdata * peventlist = (transeventdata *)(pdata + sizeof(transeventlistdata));
        append_lavic_ooda_chain_log(QStringLiteral("driver_event_batch"),
                                    QStringLiteral("datatype=%1 event_count=%2 event_type=%3 datalen=%4")
                                        .arg(datatype)
                                        .arg(transdata.eventcount)
                                        .arg(static_cast<int>(transdata.eventType))
                                        .arg(datalen));

        for(int index = 0; index < transdata.eventcount; index++)
        {
            disptchEvnentToDriver(peventlist[index].eventifo.m_sensorid,
                                  peventlist[index].eventifo.m_entityid,
                                  peventlist[index].eventifo.m_sensingmediaid,
                                  transdata.eventType,
                                  peventlist[index].eventifo);
        }
    }
    break;
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_EVENT_ARRAY:
    {
        const char * pdata = (const char *)(pData + sizeof(int32_t) + sizeof(uint32_t));
        uint32_t num = datalen / sizeof(transeventlistdatasimple);
        transeventlistdatasimple* ptransdatasrc = (transeventlistdatasimple*)(pdata);
        append_lavic_ooda_chain_log(QStringLiteral("driver_event_batch"),
                                    QStringLiteral("datatype=%1 event_count=%2 datalen=%3")
                                        .arg(datatype)
                                        .arg(num)
                                        .arg(datalen));
        if(num == 1 && ptransdatasrc->eventType == E_EVENT_MODE_NULL)
        {
            append_lavic_ooda_chain_log(QStringLiteral("driver_event_batch_null"),
                                        QStringLiteral("datatype=%1 datalen=%2 %3")
                                            .arg(datatype)
                                            .arg(datalen)
                                            .arg(describe_driver_event(ptransdatasrc->event.eventifo.m_sensorid,
                                                                       ptransdatasrc->event.eventifo.m_entityid,
                                                                       ptransdatasrc->event.eventifo.m_sensingmediaid,
                                                                       ptransdatasrc->eventType,
                                                                       ptransdatasrc->event.eventifo)));
        }
        else
        {
            tbb::parallel_for(tbb::blocked_range<size_t>(0, num),
                              [&](const tbb::blocked_range<size_t>& r) {
                                  for (size_t index = r.begin(); index != r.end(); ++index)
                                  {
                                      transeventlistdatasimple* ptransdata = (ptransdatasrc + index);
                                      disptchEvnentToDriver(ptransdata->event.eventifo.m_sensorid,
                                                            ptransdata->event.eventifo.m_entityid,
                                                            ptransdata->event.eventifo.m_sensingmediaid,
                                                            ptransdata->eventType,
                                                            ptransdata->event.eventifo);
                                  }
                              });
        }
    }
    break;
    default:
        append_lavic_ooda_chain_log(QStringLiteral("driver_event_unknown_datatype"),
                                    QStringLiteral("datatype=%1 datalen=%2 iLen=%3")
                                        .arg(datatype)
                                        .arg(datalen)
                                        .arg(iLen));
        break;
    }

    std::map<LavicCoverageFrameKey, LavicCoverageFrameSnapshot> coverage_frames_snapshot;
    {
        QMutexLocker coverage_locker(&coverage_frames_mutex);
        coverage_frames_snapshot = coverage_frames;
    }
    auto coverage_remove_events = lavic_merge_coverage_frames_and_collect_removes(coverage_frames_snapshot);
    for(auto& remove_event : coverage_remove_events)
    {
        lavic_log_coverage_diff_remove(remove_event, false);
        disptchEvnentToDriver(remove_event.key.sensor_ulid,
                              remove_event.target_ulid,
                              remove_event.key.sensingmedia_ulid,
                              E_EVENT_MODE_REMOVE,
                              remove_event.eventinfo);
    }

    append_lavic_ooda_chain_log(QStringLiteral("driver_event_batch_summary"),
                                QStringLiteral("datatype=%1 datalen=%2 raw=%3 pass=%4 filter_skip=%5 direct=%6 queued=%7 buffer_size=%8 queue_insert_collision=%9 no_sensor_driver=%10 no_entity_driver=%11")
                                    .arg(datatype)
                                    .arg(datalen)
                                    .arg(raw_event_count.load(std::memory_order_relaxed))
                                    .arg(filter_pass_count.load(std::memory_order_relaxed))
                                    .arg(filter_skip_count.load(std::memory_order_relaxed))
                                    .arg(direct_deal_count.load(std::memory_order_relaxed))
                                    .arg(enqueued_event_count.load(std::memory_order_relaxed))
                                    .arg(static_cast<qulonglong>(_buffer_event_queue.size()))
                                    .arg(queue_insert_collision_count.load(std::memory_order_relaxed))
                                    .arg(no_sensor_driver_count.load(std::memory_order_relaxed))
                                    .arg(no_entity_driver_count.load(std::memory_order_relaxed)));

    auto current_event_processor_detail = [&]() -> QString {
        if(!m_deal_event_processor)
        {
            return QStringLiteral("processor=null direct_queue=%1")
                .arg(static_cast<qulonglong>(m_event_generate_direct_queues.size_approx()));
        }
        const auto stats = m_deal_event_processor->runtime_stats();
        return QStringLiteral("%1 is_finished=%2 direct_queue=%3")
            .arg(describe_event_processor_stats(stats))
            .arg(m_deal_event_processor->isDealEventFinished() ? 1 : 0)
            .arg(static_cast<qulonglong>(m_event_generate_direct_queues.size_approx()));
    };

    append_lavic_ooda_chain_log(QStringLiteral("driver_event_dispatch_state"),
                                QStringLiteral("buffer_size=%1 %2")
                                    .arg(static_cast<qulonglong>(_buffer_event_queue.size()))
                                    .arg(current_event_processor_detail()));

    if(m_deal_event_processor && !m_deal_event_processor->is_can_next_step())
    {
        const QString before_recover_detail = current_event_processor_detail();
        if(m_deal_event_processor->recover_finished_counter_stall())
        {
            append_lavic_ooda_chain_log(QStringLiteral("driver_event_processor_active_recover"),
                                        QStringLiteral("buffer_size=%1 before=[%2] after=[%3]")
                                            .arg(static_cast<qulonglong>(_buffer_event_queue.size()))
                                            .arg(before_recover_detail)
                                            .arg(current_event_processor_detail()));
            deal_event_finished_event(threadpoolutils::E_EVENT_DEAL_LEVEL_BY_STEP);
        }
    }

    if(m_deal_event_processor &&
        !m_deal_event_processor->is_can_next_step() &&
        m_deal_event_processor->isDealEventFinished())
    {
        append_lavic_ooda_chain_log(QStringLiteral("driver_event_processor_finish_recover"),
                                    QStringLiteral("buffer_size=%1 %2")
                                        .arg(static_cast<qulonglong>(_buffer_event_queue.size()))
                                        .arg(current_event_processor_detail()));
        m_deal_event_processor->set_is_can_next_step(true);
        deal_event_finished_event(threadpoolutils::E_EVENT_DEAL_LEVEL_BY_STEP);
    }

    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_DEAL_DETECT_EVENT_BY_GENERATE_THREAD())
    {
    }
    else if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_DEAL_DETECT_EVENT_QUEUE_TO_AGENT_ACTION_THREAD())
    {
        std::vector<tagEventDealItem> _driver_queues_vector;
        _driver_queues_vector.reserve(_buffer_event_queue.size());
        auto itor = _buffer_event_queue.begin();
        while(itor != _buffer_event_queue.end())
        {
            _driver_queues_vector.push_back(std::move(itor->second));
            itor++;
        }

        for(int i = 0; i < _driver_queues_vector.size(); i++)
        {
            if(m_p_action_event_processor)
            {
                tagEventProcessItem eventdata;
                eventdata.m_process_type = std::move(_driver_queues_vector[i].m_process_type);
                eventdata.instagent_id = std::move(_driver_queues_vector[i].instagent_id);
                eventdata.eventtitle = std::move(_driver_queues_vector[i].eventtitle);
                eventdata.eventitem = std::move(_driver_queues_vector[i].eventitem);
                m_p_action_event_processor->appendEvent(std::move(eventdata));
            }
        }
    }
    else if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_DEAL_DETECT_EVENT_PARALLEL())
    {
        if(_buffer_event_queue.empty())
        {
            if(m_deal_event_processor && m_deal_event_processor->is_can_next_step())
            {
                if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT() &&
                   m_event_generate_direct_queues.size_approx() > 0)
                {
                    append_lavic_ooda_chain_log(QStringLiteral("driver_event_empty_drain_direct_queue"),
                                                current_event_processor_detail());
                    deal_event_finished_event(threadpoolutils::E_EVENT_DEAL_LEVEL_BY_STEP);
                }
                else
                {
                    //std::cout<<"------------------------------no event need to deal\n";
                    deal_event_finished_event(threadpoolutils::E_EVENT_DEAL_LEVEL_BY_STEP_EMPTY);
                }
            }
            else
            {
                append_lavic_ooda_chain_log(QStringLiteral("driver_event_empty_wait"),
                                            current_event_processor_detail());
            }
        }
        else
        {
            if(m_deal_event_processor)
            {
#ifdef USING_GENERATE_EVENTS_ONLY_BY_TRIGGER_REFRESH_MANAUAL
                if(m_deal_event_processor->is_can_next_step())
                {
                    std::vector<tagEventDealItem> _driver_queues_vector;
                    _driver_queues_vector.reserve(_buffer_event_queue.size());
                    auto itor = _buffer_event_queue.begin();
                    while(itor != _buffer_event_queue.end())
                    {
                        _driver_queues_vector.push_back(std::move(itor->second));
                        itor++;
                    }

                    //std::cout<<"----------------------------------------------------------------------------------------------- event need to deal "<< _driver_queues_vector.size() <<"\n";
                    append_lavic_ooda_chain_log(QStringLiteral("driver_event_submit_processor"),
                                                QStringLiteral("submit=%1 %2")
                                                    .arg(static_cast<qulonglong>(_driver_queues_vector.size()))
                                                    .arg(current_event_processor_detail()));
                    m_deal_event_processor->deal_step_task_with_reset_append_deal(std::move(_driver_queues_vector));
                }
                else
                {
                    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT())
                    {
                        constexpr size_t kMaxDirectGeneratedEventQueue = 4096;
                        size_t incoming_count = _buffer_event_queue.size();
                        size_t pending_before = m_event_generate_direct_queues.size_approx();
                        size_t keep_skip = 0;
                        size_t dropped_oldest_count = 0;
                        if(incoming_count > kMaxDirectGeneratedEventQueue)
                        {
                            keep_skip = incoming_count - kMaxDirectGeneratedEventQueue;
                        }
                        else
                        {
                            size_t total_count = pending_before + incoming_count;
                            if(total_count > kMaxDirectGeneratedEventQueue)
                            {
                                size_t need_drop_count = total_count - kMaxDirectGeneratedEventQueue;
                                size_t scan_limit = pending_before;
                                std::vector<tagEventDealItem> preserved_echo_remove_events;
                                while(need_drop_count > 0 && scan_limit > 0)
                                {
                                    tagEventDealItem discarded_event;
                                    if(!m_event_generate_direct_queues.try_dequeue(discarded_event))
                                    {
                                        break;
                                    }
                                    scan_limit--;
                                    if(is_echo_remove_event(discarded_event))
                                    {
                                        preserved_echo_remove_events.push_back(std::move(discarded_event));
                                        continue;
                                    }
                                    dropped_oldest_count++;
                                    need_drop_count--;
                                }
                                if(!preserved_echo_remove_events.empty())
                                {
                                    LAVIC_GAEA841_TRACE_STREAM << "[GAEA-841][direct_queue] preserve_echo_remove"
                                              << " count=" << preserved_echo_remove_events.size()
                                              << " pending=" << pending_before
                                              << " incoming=" << incoming_count
                                              << std::endl;
                                    for(auto &preserved_event : preserved_echo_remove_events)
                                    {
                                        m_event_generate_direct_queues.enqueue(std::move(preserved_event));
                                    }
                                }
                            }
                        }

                        size_t queue_index = 0;
                        size_t enqueued_count = 0;
                        size_t preserved_incoming_echo_remove_count = 0;
                        auto itor = _buffer_event_queue.begin();
                        while(itor != _buffer_event_queue.end())
                        {
                            const bool keep_event = queue_index >= keep_skip || is_echo_remove_event(itor->second);
                            if(keep_event)
                            {
                                if(queue_index < keep_skip)
                                {
                                    preserved_incoming_echo_remove_count++;
                                }
                                m_event_generate_direct_queues.enqueue(std::move(itor->second));
                                enqueued_count++;
                            }
                            queue_index++;
                            itor++;
                        }
                        append_lavic_ooda_chain_log(QStringLiteral("driver_event_direct_queue_defer"),
                                                    QStringLiteral("incoming=%1 pending_before=%2 keep_skip=%3 dropped_oldest=%4 enqueued=%5 pending_after=%6 %7")
                                                        .arg(static_cast<qulonglong>(incoming_count))
                                                        .arg(static_cast<qulonglong>(pending_before))
                                                        .arg(static_cast<qulonglong>(keep_skip))
                                                        .arg(static_cast<qulonglong>(dropped_oldest_count))
                                                        .arg(static_cast<qulonglong>(enqueued_count))
                                                        .arg(static_cast<qulonglong>(m_event_generate_direct_queues.size_approx()))
                                                        .arg(current_event_processor_detail()));
                        if(preserved_incoming_echo_remove_count > 0)
                        {
                            append_lavic_ooda_chain_log(QStringLiteral("driver_event_preserve_incoming_echo_remove"),
                                                        QStringLiteral("count=%1 incoming=%2")
                                                            .arg(static_cast<qulonglong>(preserved_incoming_echo_remove_count))
                                                            .arg(static_cast<qulonglong>(incoming_count)));
                        }
                    }
                    else
                    {
                        append_lavic_ooda_chain_log(QStringLiteral("driver_event_defer_no_direct_mode"),
                                                    QStringLiteral("buffer_size=%1 %2")
                                                        .arg(static_cast<qulonglong>(_buffer_event_queue.size()))
                                                        .arg(current_event_processor_detail()));
                    }
                }
#else
                if(m_deal_event_processor->is_can_next_step())
                {
                    //                    m_generate_secondary_event_processor->reset_deal_queue_to_start();
                    //                    std::cout<<"------------------------------E_EVENT_DEAL_LEVEL_BY_STEP start reset_deal_queue_to_start \n";
                    //////////////////////////////////////////////////////////////////////////////////////////////////////////
                    //////////////////////////////////////////////////////////////////////////////////////////////////////////
                    //////////////////////////////////////////////////////////////////////////////////////////////////////////
                    //修改事件处理的流程，将事件处理过程中生成的事件交由 事件处理线程处理，能溯源 事件处理过程中衍生的事件的完成状况，能溯源一个step 迭代生成的事件完成的情况，所有事件包括事件衍生事件处理完成之后才能进入下一个step迭代
                    //在位置或场域更新后去刷新生成事件
                    runningmode::RunningModeConfig::getInstance().set_MODE_USING_GENERATE_DETECT_EVENT_AFTER_AGENT_STEP_UPDATE_POS(true);
                    runningmode::RunningModeConfig::getInstance().set_MODE_USING_GENERATE_DETECT_EVENT_AFTER_AGENT_STEP_UPDATE_SENSOR(true);
#if 0

                    //在刷新生成事件的线程中处理事件
                    runningmode::RunningModeConfig::getInstance().set_MODE_USING_DEAL_DETECT_EVENT_BY_GENERATE_THREAD(true);
                    //不并行多线程处理事件
                    runningmode::RunningModeConfig::getInstance().set_MODE_USING_DEAL_DETECT_EVENT_PARALLEL(false);
#else \
                    //不在刷新生成事件的线程中处理事件
                    runningmode::RunningModeConfig::getInstance().set_MODE_USING_DEAL_DETECT_EVENT_BY_GENERATE_THREAD(false);
                    //并行多线程处理事件
                    runningmode::RunningModeConfig::getInstance().set_MODE_USING_DEAL_DETECT_EVENT_PARALLEL(true);
#endif

                    m_deal_event_processor->deal_step_task_with_reset_append_deal(std::move(_driver_queues_vector));
                    //                    std::cout<<"------------------------------ event need to deal "<< _driver_queues_vector.size() <<"\n";
                    //////////////////////////////////////////////////////////////////////////////////////////////////////////
                    //////////////////////////////////////////////////////////////////////////////////////////////////////////
                    //////////////////////////////////////////////////////////////////////////////////////////////////////////
                    //修改事件处理的流程，将deal_step_refresh_event生成的事件并行多线程处理，并能监控事件的完成情况
                }
                else
                {
                    //////////////////////////////////////////////////////////////////////////////////////////////////////////
                    //////////////////////////////////////////////////////////////////////////////////////////////////////////
                    //////////////////////////////////////////////////////////////////////////////////////////////////////////
                    //由事件处理过程中生成的事件，交由该线程池处理， 修改事件处理的流程，将deal_step_refresh_event生成的事件并行多线程处理，并能监控事件的完成情况，【重要作用：避免事件处理过程中agent与agent之间形成死锁】
                    if(m_generate_secondary_event_processor)
                    {
                        m_generate_secondary_event_processor->appendDriver(std::move(_driver_queues_vector));
                    }
                    //////////////////////////////////////////////////////////////////////////////////////////////////////////
                    //////////////////////////////////////////////////////////////////////////////////////////////////////////
                    //////////////////////////////////////////////////////////////////////////////////////////////////////////
                }
#endif
            }
        }
    }
}

void DriverPool::noteCoverageSourceFrame(const TYPE_ULID& sensorulid,
                                         const TYPE_ULID& sensingmediaid,
                                         const TYPE_ULID& modsig,
                                         quint8 usage,
                                         const TYPE_SENSORINFO& sensorinfo,
                                         double lat,
                                         double lon)
{
    if(!runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT())
    {
        return;
    }
    if(!lavic_is_echo_source_usage(usage))
    {
        return;
    }
    if(sensorinfo.PARAM_sensor_pack_index == 0)
    {
        return;
    }

    EVENT_INFO eventinfo{};
    eventinfo.m_sensorid = sensorulid;
    eventinfo.m_entityid = 0;
    eventinfo.m_sensingmediaid = sensingmediaid;
    eventinfo.m_sensorproprety = sensorinfo;
    eventinfo.m_sensorproprety.PARAM_source_sensingmediaid = sensingmediaid;
    eventinfo.m_sensorproprety.PARAM_wave_modsig_id = modsig;
    eventinfo.m_sensorproprety.PARAM_wave_usage = usage;
    eventinfo.m_timestamp = sensorinfo.PARAM_timestamp;
    eventinfo.m_sensorposinfo.PARAM_pos_pack_index = sensorinfo.PARAM_sensor_pack_index;
    eventinfo.m_sensorposinfo.PARAM_timestamp = sensorinfo.PARAM_timestamp;
    eventinfo.m_sensorposinfo.PARAM_sim_timestamp = sensorinfo.PARAM_sim_timestamp;
    eventinfo.m_sensorposinfo.PARAM_longitude = static_cast<LON_LAT_TYPE>(lon * LON_LAT_ACCURACY);
    eventinfo.m_sensorposinfo.PARAM_latitude = static_cast<LON_LAT_TYPE>(lat * LON_LAT_ACCURACY);
    eventinfo.m_sensorposinfo.PARAM_pitch = static_cast<FLOAT32>(sensorinfo.PARAM_wave_direction_pitch);
    eventinfo.m_sensorposinfo.PARAM_yaw = static_cast<FLOAT32>(sensorinfo.PARAM_wave_direction_azimuth);

    const auto coverage_key = lavic_make_coverage_track_key(sensorulid, sensingmediaid, eventinfo);
    const auto coverage_frame_key = LavicCoverageFrameKey{coverage_key, lavic_make_coverage_frame_id(eventinfo)};
    std::map<LavicCoverageFrameKey, LavicCoverageFrameSnapshot> coverage_frames;
    lavic_remember_coverage_frame_seen(coverage_frames, coverage_frame_key, eventinfo);

    append_lavic_ooda_chain_log(QStringLiteral("coverage_source_frame_note"),
                                QStringLiteral("sensor=%1 source_smd=%2 modsig=%3 usage=%4 frame=[%5] lat=%6 lon=%7")
                                    .arg(coverage_key.sensor_ulid)
                                    .arg(coverage_key.sensingmedia_ulid)
                                    .arg(coverage_key.modsig)
                                    .arg(static_cast<int>(coverage_key.usage))
                                    .arg(lavic_coverage_frame_id_detail(coverage_frame_key.frame_id))
                                    .arg(lat)
                                    .arg(lon));

    auto coverage_remove_events = lavic_merge_coverage_frames_and_collect_removes(coverage_frames);
    if(coverage_remove_events.empty())
    {
        return;
    }

    const UINT32 datalen = static_cast<UINT32>(coverage_remove_events.size() * sizeof(transeventlistdatasimple));
    QByteArray payload(static_cast<int>(sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(UINT32) + datalen), 0);
    BYTE* data = reinterpret_cast<BYTE*>(payload.data());
    const E_CHANNEL_TRANSMITDATA_TYPE datatype = E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_EVENT_ARRAY;
    memcpy(data, &datatype, sizeof(E_CHANNEL_TRANSMITDATA_TYPE));
    memcpy(data + sizeof(E_CHANNEL_TRANSMITDATA_TYPE), &datalen, sizeof(UINT32));

    auto* events = reinterpret_cast<transeventlistdatasimple*>(data + sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(UINT32));
    for(size_t index = 0; index < coverage_remove_events.size(); ++index)
    {
        auto& remove_event = coverage_remove_events[index];
        lavic_log_coverage_diff_remove(remove_event, true);
        events[index].eventType = E_EVENT_MODE_REMOVE;
        events[index].event.eventType = E_EVENT_MODE_REMOVE;
        events[index].event.eventifo = remove_event.eventinfo;
        events[index].event.eventifo.m_sensorid = remove_event.key.sensor_ulid;
        events[index].event.eventifo.m_entityid = remove_event.target_ulid;
        events[index].event.eventifo.m_sensingmediaid = remove_event.key.sensingmedia_ulid;
    }

    append_lavic_ooda_chain_log(QStringLiteral("coverage_source_frame_dispatch_remove"),
                                QStringLiteral("sensor=%1 source_smd=%2 modsig=%3 usage=%4 remove_count=%5 datalen=%6")
                                    .arg(coverage_key.sensor_ulid)
                                    .arg(coverage_key.sensingmedia_ulid)
                                    .arg(coverage_key.modsig)
                                    .arg(static_cast<int>(coverage_key.usage))
                                    .arg(static_cast<qulonglong>(coverage_remove_events.size()))
                                    .arg(datalen));
    deal_transmitDataCallback(reinterpret_cast<const BYTE*>(payload.constData()), static_cast<UINT32>(payload.size()));
}

void DriverPool::deal_event_callback(tagEventProcessItem &&eventdata)
{
    switch(eventdata.m_process_type)
    {
    case E_EVENT_PROCESS_TYPE_EVENT:
    {
        tagEventDealItem eventdata_;
        eventdata_.m_process_type = std::move(eventdata.m_process_type);
        eventdata_.instagent_id = std::move(eventdata.instagent_id);
        eventdata_.eventtitle = std::move(eventdata.eventtitle);
        eventdata_.eventitem = std::move(eventdata.eventitem);
        this->deal_event_process(eventdata_);
    }break;
    case E_EVENT_PROCESS_TYPE_ACTION: this->deal_period_agent_action(&eventdata.m_actionparam);break;
    case E_EVENT_PROCESS_TYPE_CRITERION:this->deal_period_agent_criterion(eventdata.m_actionparam.m_agentid);break;
        //    case E_EVENT_PROCESS_TYPE_ACTION_MANAGER: this->deal_period_agent_action_manager();break;
    case E_EVENT_PROCESS_TYPE_SCRIPT: this->deal_delay_set_speed_trigger(eventdata.event_id, &eventdata.pset_speed);break;
    case E_EVENT_PROCESS_TYPE_SCRIPT_ACTION: this->deal_delay_set_action_trigger(eventdata.event_id, &eventdata.m_actionparam);break;
    default:break;
    }
}

void DriverPool::deal_http_event_callback(const tagEventHttpInputItem &eventdata)
{
    if(eventdata.m_process_type == E_EVENT_PROCESS_TYPE_HTTP_INPUT)
    {
        // For high-frequency action commands, process only the latest pending command per agent.
        if(eventdata.eDataType == E_DATA_TYPE_ACTIONCMD && eventdata.agentid != 0 && eventdata.inputjsonobj.isEmpty())
        {
            tagEventHttpInputItem latest_action_event;
            if(fetch_http_actioncmd_latest(eventdata.agentid, latest_action_event))
            {
                this->http_data_input_slot(latest_action_event.eDataType,
                                           latest_action_event.inputjsonobj,
                                           latest_action_event.agentid,
                                           latest_action_event.inputjsonstr);
                const UINT64 now_ms = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
                m_http_actioncmd_processed_count.fetch_add(1);
                m_http_actioncmd_last_processed_ts_ms.store(now_ms);
            }
            finish_http_actioncmd_latest(eventdata.agentid);
            return;
        }
        this->http_data_input_slot(eventdata.eDataType, eventdata.inputjsonobj, eventdata.agentid, eventdata.inputjsonstr);
        if(eventdata.eDataType == E_DATA_TYPE_ACTIONCMD)
        {
            const UINT64 now_ms = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
            m_http_actioncmd_processed_count.fetch_add(1);
            m_http_actioncmd_last_processed_ts_ms.store(now_ms);
        }
    }
}

void DriverPool::deal_heartbeat_event_callback(const tagEventHeartBeatItem &eventdata)
{
    if(m_pTransTool)
    {
        switch (eventdata.m_process_type) {
        case E_EVENT_PROCESS_TYPE_OODA_UPDATE:gaeacomm::ConnectionRedis::getInstance().update_ooda_trigger();break;
        case E_EVENT_PROCESS_TYPE_HEARTBEAT:m_pTransTool->transHearbeat();break;
        case E_EVENT_PROCESS_TYPE_COMMSNR:m_pTransTool->transCommSnr();break;
        case E_EVENT_PROCESS_TYPE_SIMPARAMS:m_pTransTool->transSimParams();break;
        case E_EVENT_PROCESS_TYPE_REFRESHEDGE:m_pTransTool->refreshEdge();break;
        case E_EVENT_PROCESS_TYPE_SYNCBINARYDATA:m_pTransTool->syncBinaryData();break;

        default:break;
        }
    }
}

void DriverPool::deal_commstacksendframe_event_callback(const tagEventCommStackSendFrameItem &eventdata)
{
    BaseDataDriver* pBaseDataDriver = get_driver_by_agent_idstr(eventdata.agentIdRcv);
    if(pBaseDataDriver)
    {
        //        std::cout<<"--- comm stack send recv frame id "<<eventdata.agentIdSnd.toStdString()<<" "<<eventdata.agentIdRcv.toStdString()<<" cmmstkUsage "<< eventdata.cmmstkUsage.toStdString()<<" engineKeyedName "<< eventdata.engineKeyedName.toStdString()<<" fer "<<eventdata.fer<<" ber "<< eventdata.ber <<" frameHexTxt "<< eventdata.frameHexTxt.toStdString()<<"\n";

        pBaseDataDriver->slot_comm_stack_sent_frame_params(eventdata.agentIdSnd,
                                                           eventdata.agentIdRcv,
                                                           eventdata.cmmstkUsage,
                                                           eventdata.engineKeyedName,
                                                           eventdata.frameHexTxt,
                                                           eventdata.i_frame_timestamp);

        if(!((eventdata.cmmstkUsage == "Iff_request") || (eventdata.cmmstkUsage == "Iff_response")))
        {
            ////////////////////////////////////////////////////////////////////////////////////
            ::msg::CommStackFrameResultElement::msg_CommStackFrameResultElement data;
            data.set_src_agent(eventdata.agentIdSnd.toStdString());
            data.set_dst_agent(eventdata.agentIdRcv.toStdString());
            data.set_engine_keyed_name(eventdata.engineKeyedName.toStdString());
            data.set_ber(eventdata.ber);
            data.set_fer(eventdata.fer);
            data.set_framehextext(eventdata.frameHexTxt.toStdString());
            data.set_packindex(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs()/1000);
            m_pTransTool->updateCommStackFrameResultInfo(data);

            if(eventdata.fer > 0 && eventdata.fer <= 0.5)
            {
                m_lowfber_normal_comm++;
            }
            else if(eventdata.fer>0.5)
            {
                m_highfber_error_comm++;
            }
        }
        //        std::cout<<eventdata.cmmstkUsage.toStdString()<<" deal_commstacksendframe_event_callback ++++++++++++++++ "<<(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs() - eventdata.i_frame_timestamp)<<" ms\n";
    }
}

void DriverPool::deal_custom_msgframe_event_callback(const tagEventCostomMsgFrameItem &eventdata)
{
    if(m_pTransTool)
    {
        auto ptransmitmanager = m_pTransTool->ptransmitmanager();
        if(ptransmitmanager)
        {
            ::msg::CustomTransInfo::msg_Agent_Trans_Array  _msg_Agent_Trans_Array;
            switch(eventdata.m_process_type)
            {
            case E_EVENT_PROCESS_TYPE_COSTOMMSGFRAME:
            {
                _msg_Agent_Trans_Array.set_messagecode(eventdata.messagecode);
                _msg_Agent_Trans_Array.set_agentid(QString::number(eventdata.agentId).toStdString());

                for(int i = 0; i < eventdata.elements.size();i++)
                {
                    auto &item = eventdata.elements.at(i);
                    ::msg::CustomTransInfo::msg_Trans_Element _msg_Trans_Element;
                    _msg_Trans_Element.set_datatype((::msg::CustomTransInfo::E_DATATYPE)std::get<0>(item));
                    _msg_Trans_Element.set_dataname(std::get<1>(item));
                    _msg_Trans_Element.set_datacontent(std::get<2>(item));

                    *_msg_Agent_Trans_Array.add_elements() = _msg_Trans_Element;
                }
            }
            break;
            case E_EVENT_PROCESS_TYPE_ECALPUBLISH_COSTOMMSG:
            {
                _msg_Agent_Trans_Array = std::move(eventdata.m_custom_info);
            }
            break;
            default:break;
            }

            ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            E_CHANNEL_TRANSMITDATA_TYPE datatype = E_CHANNEL_TRANSMITDATA_TYPE_CUSTOM_MSG;
            uint32_t irecvlen = _msg_Agent_Trans_Array.ByteSizeLong();
            QByteArray by;
            by.resize(sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(uint32_t) + irecvlen);
            memcpy(by.data(), &datatype, sizeof(E_CHANNEL_TRANSMITDATA_TYPE));
            memcpy(by.data() + sizeof(E_CHANNEL_TRANSMITDATA_TYPE), &irecvlen, sizeof(uint32_t));
            ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            BYTE * data = (BYTE *)(by.data()+sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(uint32_t));
            _msg_Agent_Trans_Array.SerializeToArray(data, irecvlen);
            ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            ptransmitmanager->sendBinaryData((const BYTE *)by.data(),by.size());
        }
    }
}

void DriverPool::deal_ecal_frame_event_callback(const tagEventEcalFrameItem &eventdata)
{
    if(m_pTransTool)
    {
        switch (eventdata.m_process_type) {
        case E_EVENT_PROCESS_TYPE_ECAL_PUBLISH:
        {
#ifdef USING_TRANS_BY_ECAL
            if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
            {
                gaeacomm::GaeaComm::getInstance().conn_channel().publish_proto_array_channel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH);
                deal_sync_agent_changed_data();
                deal_sync_agent_sensing_changed_data();
                deal_sync_agent_info_data();
                //                gaeacomm::GaeaComm::getInstance().conn_channel().publish_proto_array_channel(E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_PUBLISH |
                //                                                                                             E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_PUBLISH);
            }
            publish_debug_info_var();
#endif
        }break;
        case E_EVENT_PROCESS_TYPE_ECAL_COMMSTACK_FRAME:
        {
#ifdef USING_TRANS_BY_ECAL
            gaeacomm::GaeaComm::getInstance().publish_data();
#endif
        }break;
        default:break;
        }
    }
}

void DriverPool::deal_patterncreateinstance_event_callback(const tagEventPatternCreateInstanceItem &eventdata)
{
    switch (eventdata.m_process_type) {
    case E_EVENT_PROCESS_TYPE_PATTERNCREATEINSTANCE:
    {
        this->deal_patterndata_to_create_instance(eventdata.patternsig, eventdata.agentid);
    }
    break;
    case E_EVENT_PROCESS_TYPE_PATTERNCREATEINSTANCE_EX:
    {
        QJsonObject usingpatterndata = eventdata.usingpatterndata;
        QJsonObject uisngagentdata = eventdata.uisngagentdata;
        this->deal_patterndata_to_create_instance_ex(eventdata.patternsig, eventdata.agentid, std::move(usingpatterndata), std::move(uisngagentdata), eventdata.agentkey);
    }
    break;
    default:
        break;
    }
}

BaseDataDriver* DriverPool::get_driver_by_agent_id(UINT64 instagent_id)
{
    EASY_FUNCTION(profiler::colors::DarkBrown)
    BaseDataDriver* pBaseDataDriver = nullptr;
    {
        QReadLocker  _dataDriversMaplocker(&m_dataDriversMap_mutex);
        auto itor = std::find_if(m_dataDriversMap.begin(),
                                 m_dataDriversMap.end(),
                                 [&instagent_id](const std::unordered_map<QString, BaseDataDriver*>::value_type &vt){
                                     AgentDataDriver *pAgentDataDriver = dynamic_cast<AgentDataDriver*>(vt.second);
                                     if(pAgentDataDriver && pAgentDataDriver->id() == instagent_id)
                                     {
                                         return true;
                                     }
                                     return false;
                                 });
        if(itor != m_dataDriversMap.end())
        {
            pBaseDataDriver = itor->second;
        }
    }
    return pBaseDataDriver;
}

BaseDataDriver *DriverPool::get_driver_by_agent_idstr(const QString &agentIdRcv)
{
    BaseDataDriver* pBaseDataDriver = nullptr;
    {
        QReadLocker  _dataDriversMaplocker(&m_dataDriversMap_mutex);
        auto itor = std::find_if(m_dataDriversMap.begin(),
                                 m_dataDriversMap.end(),
                                 [&agentIdRcv](const std::unordered_map<QString, BaseDataDriver*>::value_type &vt){
                                     return vt.first == agentIdRcv;
                                 });
        if(itor != m_dataDriversMap.end())
        {
            pBaseDataDriver = itor->second;
        }
    }
    return pBaseDataDriver;
}

BaseDataDriver *DriverPool::get_driver_by_agent_type(AgentDataDriver::E_AGENT_TYPE instagent_type)
{
    BaseDataDriver* pBaseDataDriver = nullptr;
    {
        QReadLocker  _dataDriversMaplocker(&m_dataDriversMap_mutex);
        auto itor = std::find_if(m_dataDriversMap.begin(),
                                 m_dataDriversMap.end(),
                                 [&](const std::unordered_map<QString, BaseDataDriver*>::value_type &vt){
                                     AgentDataDriver *pAgentDataDriver = dynamic_cast<AgentDataDriver*>(vt.second);
                                     if(pAgentDataDriver && pAgentDataDriver->eagentType() == instagent_type)
                                     {
                                         return true;
                                     }
                                     return false;
                                 });
        if(itor != m_dataDriversMap.end())
        {
            pBaseDataDriver = itor->second;
        }
    }
    return pBaseDataDriver;
}

BaseDataDriver *DriverPool::get_driver_by_agent_id_type(UINT64 instagent_id, AgentDataDriver::E_AGENT_TYPE instagent_type)
{
    BaseDataDriver* pBaseDataDriver = nullptr;
    {
        QReadLocker  _dataDriversMaplocker(&m_dataDriversMap_mutex);
        auto itor = std::find_if(m_dataDriversMap.begin(),
                                 m_dataDriversMap.end(),
                                 [&](const std::unordered_map<QString, BaseDataDriver*>::value_type &vt){
                                     AgentDataDriver *pAgentDataDriver = dynamic_cast<AgentDataDriver*>(vt.second);
                                     if(pAgentDataDriver && pAgentDataDriver->id() == instagent_id && pAgentDataDriver->eagentType() == instagent_type)
                                     {
                                         return true;
                                     }
                                     return false;
                                 });
        if(itor != m_dataDriversMap.end())
        {
            pBaseDataDriver = itor->second;
        }
    }
    return pBaseDataDriver;
}

void geactorhub::DriverPool::append_http_data_input_to_deal(E_DATA_TYPE eDataType, QJsonObject &&obj, UINT64 &&agentid, std::string &&jsonstr)
{
    if(m_p_http_event_processor)
    {
        if(eDataType == E_DATA_TYPE_ACTIONCMD)
        {
            QJsonObject cache_obj = obj;
            std::string cache_jsonstr = jsonstr;
            if(cache_latest_actioncmd(std::move(cache_obj), agentid, std::move(cache_jsonstr)))
            {
                // Agent action commands are consumed by AgentDataDriver at the next
                // step boundary. Do not interrupt the in-flight step for normal
                // runtime commands; process-control paths still call
                // interrupt_current_step_batch() explicitly.
                return;
            }
        }

        tagEventHttpInputItem _tagEventHttpInputItem{E_EVENT_PROCESS_TYPE_HTTP_INPUT,
                                                     std::move(eDataType),
                                                     std::move(obj),
                                                     std::move(jsonstr),
                                                     std::move(agentid)};
        m_p_http_event_processor->appendEvent(std::move(_tagEventHttpInputItem));
    }
}

bool DriverPool::cache_latest_actioncmd(QJsonObject &&obj, UINT64 agentid, std::string &&jsonstr)
{
    const UINT64 now_ms = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    m_http_actioncmd_input_count.fetch_add(1);
    m_http_actioncmd_last_input_ts_ms.store(now_ms);

    UINT64 action_agent_id = resolve_http_actioncmd_agent_id(obj, agentid);
    if(action_agent_id == 0)
    {
        return false;
    }

    AgentDataDriver* pAgentDataDriver = dynamic_cast<AgentDataDriver*>(get_driver_by_agent_id(action_agent_id));
    if(!pAgentDataDriver)
    {
        return false;
    }

    const UINT64 action_seq = m_http_actioncmd_seq_gen.fetch_add(1) + 1;
    tagEventHttpInputItem latest_action_event{E_EVENT_PROCESS_TYPE_HTTP_INPUT,
                                              E_DATA_TYPE_ACTIONCMD,
                                              std::move(obj),
                                              std::move(jsonstr),
                                              action_agent_id,
                                              action_seq};

    bool is_overwrite = false;
    {
        QMutexLocker locker(&m_http_actioncmd_latest_mutex);
        auto it = m_http_actioncmd_latest_by_agent.find(action_agent_id);
        if(it == m_http_actioncmd_latest_by_agent.end())
        {
            m_http_actioncmd_latest_by_agent.insert(std::make_pair(action_agent_id, std::move(latest_action_event)));
        }
        else
        {
            is_overwrite = true;
            it->second = std::move(latest_action_event);
        }
    }

    if(is_overwrite)
    {
        m_http_actioncmd_overwrite_count.fetch_add(1);
    }

    pAgentDataDriver->mark_http_actioncmd_latest_seq(action_seq);
    return true;
}

UINT64 DriverPool::resolve_http_actioncmd_agent_id(const QJsonObject &obj, const UINT64 &agentid) const
{
    if(agentid != 0)
    {
        return agentid;
    }
    if(!obj.contains("agentId"))
    {
        return 0;
    }

    const QJsonValue &val = obj.value("agentId");
    if(val.isString())
    {
        return val.toString().toULongLong();
    }
    if(val.isDouble())
    {
        return static_cast<UINT64>(val.toDouble());
    }
    return 0;
}

bool DriverPool::try_begin_http_actioncmd_latest(const UINT64 &agentid)
{
    if(agentid == 0)
    {
        return false;
    }

    QMutexLocker locker(&m_http_actioncmd_latest_mutex);
    if(m_http_actioncmd_pending_agents.find(agentid) != m_http_actioncmd_pending_agents.end())
    {
        return false;
    }
    if(m_http_actioncmd_latest_by_agent.find(agentid) == m_http_actioncmd_latest_by_agent.end())
    {
        return false;
    }

    m_http_actioncmd_pending_agents.insert(agentid);
    return true;
}

UINT64 DriverPool::process_http_actioncmd_latest_for_agent_inline(const UINT64 &agentid)
{
    if(agentid == 0)
    {
        return 0;
    }

    UINT64 latest_processed_seq = 0;
    while(true)
    {
        tagEventHttpInputItem latest_action_event;
        if(fetch_http_actioncmd_latest(agentid, latest_action_event))
        {
            this->http_data_input_slot(latest_action_event.eDataType,
                                       latest_action_event.inputjsonobj,
                                       latest_action_event.agentid,
                                       latest_action_event.inputjsonstr);

            const UINT64 now_ms = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
            m_http_actioncmd_processed_count.fetch_add(1);
            m_http_actioncmd_last_processed_ts_ms.store(now_ms);
            if(latest_action_event.http_actioncmd_seq > latest_processed_seq)
            {
                latest_processed_seq = latest_action_event.http_actioncmd_seq;
            }
            continue;
        }

        QMutexLocker locker(&m_http_actioncmd_latest_mutex);
        if(m_http_actioncmd_latest_by_agent.find(agentid) == m_http_actioncmd_latest_by_agent.end())
        {
            m_http_actioncmd_pending_agents.erase(agentid);
            return latest_processed_seq;
        }
    }
}

bool DriverPool::fetch_http_actioncmd_latest(const UINT64 &agentid, tagEventHttpInputItem &eventdata)
{
    QMutexLocker locker(&m_http_actioncmd_latest_mutex);
    auto it = m_http_actioncmd_latest_by_agent.find(agentid);
    if(it == m_http_actioncmd_latest_by_agent.end())
    {
        return false;
    }
    eventdata = std::move(it->second);
    m_http_actioncmd_latest_by_agent.erase(it);
    return true;
}

void DriverPool::finish_http_actioncmd_latest(const UINT64 &agentid)
{
    bool need_schedule = false;
    {
        QMutexLocker locker(&m_http_actioncmd_latest_mutex);
        if(m_http_actioncmd_latest_by_agent.find(agentid) != m_http_actioncmd_latest_by_agent.end())
        {
            need_schedule = true;
        }
        else
        {
            m_http_actioncmd_pending_agents.erase(agentid);
        }
    }

    if(need_schedule && m_p_http_event_processor)
    {
        tagEventHttpInputItem schedule_event{E_EVENT_PROCESS_TYPE_HTTP_INPUT,
                                             E_DATA_TYPE_ACTIONCMD,
                                             QJsonObject(),
                                             std::string(),
                                             agentid};
        m_p_http_event_processor->appendEvent(std::move(schedule_event));
    }
}

void DriverPool::deal_event_process(const tagEventDealItem &eventdata)
{
    const bool trace_echosense = eventdata.eventitem.m_eventinfo.m_sensorproprety.PARAM_wave_usage == ifldmd::WAVE_PTY_USAGE_ECHOSENSE;
    const qint64 begin_ms = QDateTime::currentMSecsSinceEpoch();
    if(trace_echosense)
    {
        append_lavic_ooda_chain_log(QStringLiteral("driver_event_process_begin"),
                                    QStringLiteral("instagent_id=%1 process_type=%2 %3")
                                        .arg(eventdata.instagent_id)
                                        .arg(static_cast<int>(eventdata.m_process_type))
                                        .arg(describe_driver_event_item(eventdata.eventitem)));
    }
    AgentDataDriver* pBaseDataDriver = dynamic_cast<AgentDataDriver*>(get_driver_by_agent_id(eventdata.instagent_id));
    if(pBaseDataDriver)
    {
        pBaseDataDriver->eventDataDealCallback(eventdata.eventtitle,std::move(eventdata.eventitem));
    }
    else if(trace_echosense)
    {
        append_lavic_ooda_chain_log(QStringLiteral("driver_event_process_missing_agent"),
                                    QStringLiteral("instagent_id=%1 process_type=%2 %3")
                                        .arg(eventdata.instagent_id)
                                        .arg(static_cast<int>(eventdata.m_process_type))
                                        .arg(describe_driver_event_item(eventdata.eventitem)));
    }
    if(trace_echosense)
    {
        append_lavic_ooda_chain_log(QStringLiteral("driver_event_process_end"),
                                    QStringLiteral("instagent_id=%1 process_type=%2 cost_ms=%3 %4")
                                        .arg(eventdata.instagent_id)
                                        .arg(static_cast<int>(eventdata.m_process_type))
                                        .arg(QDateTime::currentMSecsSinceEpoch() - begin_ms)
                                        .arg(describe_driver_event_item(eventdata.eventitem)));
    }
}


void DriverPool::record_event_to_sence(const E_EVENT_MODE &eventType, const EVENT_KEY_TYPE &eventtitle, const BaseDataDriver::E_ULID_TYPE &entityulidType)
{

    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
    {
        AgentDataDriver* pBaseDataDriver = dynamic_cast<AgentDataDriver*>(get_driver_by_agent_type(AgentDataDriver::E_AGENT_TYPE_SCENE));
        if(pBaseDataDriver)
        {
            pBaseDataDriver->record_event_to_sence(eventType, eventtitle, entityulidType);
        }

    }
    else
    {
        AgentDataDriver* pBaseDataDriver = dynamic_cast<AgentDataDriver*>(get_driver_by_agent_id(eventtitle.sensorid));
        if(pBaseDataDriver)
        {
            pBaseDataDriver->record_event_to_sence(eventType, eventtitle, entityulidType);
        }
    }
}

void DriverPool::set_speed_delay_trigger_event_func_callback(const quint32 &delaytime, const UINT64 &agentid, const double &newspeed, bool bAdd)
{
    quint32 delaytime_use = delaytime;
    if(delaytime == 150)
    {
        delaytime_use = geactorhub::ConfigManager::getInstance().slient_time_gap()+3;
    }
    AgentDataDriver* pBaseDataDriver = dynamic_cast<AgentDataDriver*>(get_driver_by_agent_id(agentid));

    //只有agent没有被资源点锁住时，才能设置其速度
    if(pBaseDataDriver/* && !pBaseDataDriver->is_locked_by_poi()*/)
    {
        if(pBaseDataDriver->is_locked_by_poi())
        {
#ifdef ENABLE_TRACE_LOG
            std::stringstream ss;
            ss<<agentid<<" locked_by_poi_res" ;
            TRACE_LOG_PRINT_EX2(ss);
#endif
        }
        if(bAdd)
        {
            TIMESTAMP_TYPE exectime = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs() + delaytime_use;
            eventutils::tagEventInfo eventinfo;
            eventinfo.e_update_type = eventutils::E_EVENT_UPDATE_TYPE_ONCE;
            eventinfo.m_eventId = gng::GengineCommon::generate_random_positive_uint64();
            eventinfo.bEnableAdjustSpeed = false;
            eventinfo.timeout = delaytime_use;
            eventinfo.repeattimes = 0;
            eventinfo.peventpayload.m_itime = exectime;
            eventinfo.peventpayload.m_eventtype = E_EVENT_TYPE_ID_DELAY_SET_SPEED;

            eventparam::event_param_set_speed *pset_speed = new eventparam::event_param_set_speed(agentid, newspeed);
            if(pset_speed)
            {
                eventinfo.peventpayload.append_event_param_ptr(pset_speed, true);
            }

            pBaseDataDriver->add_delay_trigger_eventid(eventinfo.m_eventId);
            m_peventDriver->addevent_run(std::move(eventinfo));
        }
        else
        {
            auto delay_trigger_eventids = pBaseDataDriver->delay_trigger_eventids();
            for(auto item : delay_trigger_eventids)
            {
                m_peventDriver->stop_clearevent(item);
            }
            pBaseDataDriver->clear_delay_trigger_eventids();
        }
    }
}

void DriverPool::set_action_delay_trigger_func_callback(const quint32 &delaytime, const iagnt::AgentIdType &agentid, const QString &actionname, bool bAdd)
{
    quint32 delaytime_use = delaytime;
    if(delaytime == 150)
    {
        delaytime_use = geactorhub::ConfigManager::getInstance().slient_time_gap()+3;
    }
    AgentDataDriver* pBaseDataDriver = dynamic_cast<AgentDataDriver*>(get_driver_by_agent_id(agentid));
    if(pBaseDataDriver)
    {
        if(bAdd)
        {
            auto agent = pBaseDataDriver->get_agent();
            if(agent)
            {
                iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(actionname);
                if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
                {

                    UINT64 curtimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();

                    TIMESTAMP_TYPE exectime = curtimestamp + delaytime_use;
                    eventutils::tagEventInfo eventinfo;
                    eventinfo.e_update_type = eventutils::E_EVENT_UPDATE_TYPE_ONCE;
                    eventinfo.m_eventId = gng::GengineCommon::generate_random_positive_uint64();
                    eventinfo.bEnableAdjustSpeed = true;
                    eventinfo.bEnableAdjustFreq = true;
                    eventinfo.timeout = delaytime_use;
                    eventinfo.repeattimes = 0;
                    eventinfo.peventpayload.m_itime = exectime;
                    eventinfo.peventpayload.m_eventtype = E_EVENT_TYPE_ID_DELAY_SET_ACTION;

                    QString triggertype = "onece";
                    eventparam::event_param_action_call *paction_call = new eventparam::event_param_action_call(agentid,
                                                                                                                pInstagentAxnScript->script_id(),
                                                                                                                pInstagentAxnScript->axnKeyword(),
                                                                                                                triggertype,
                                                                                                                delaytime_use,
                                                                                                                curtimestamp,
                                                                                                                pInstagentAxnScript);
                    if(paction_call)
                    {
                        eventinfo.peventpayload.append_event_param_ptr(paction_call, true);
                    }
                    pBaseDataDriver->add_delay_trigger_eventid(eventinfo.m_eventId);
                    m_peventDriver->addevent_run(std::move(eventinfo));
                }
            }
        }
        else
        {

            auto delay_trigger_eventids = pBaseDataDriver->delay_trigger_eventids();
            for(auto item : delay_trigger_eventids)
            {
                m_peventDriver->stop_clearevent(item);
            }
            pBaseDataDriver->clear_delay_trigger_eventids();
        }
    }
}

void DriverPool::set_dispatch_custom_msgframe_callback(const INT32 &messagecode,
                                                       const UINT64 &agentId,
                                                       std::vector<std::tuple<UINT32, std::string, std::string>> &&elements)
{
    if(m_custom_msgframe_processor)
    {
        tagEventCostomMsgFrameItem _tagEventCostomMsgFrameFrameItem{E_EVENT_PROCESS_TYPE_COSTOMMSGFRAME,
                                                                    messagecode,
                                                                    agentId,
                                                                    std::move(elements)};
        m_custom_msgframe_processor->appendEvent(std::move(_tagEventCostomMsgFrameFrameItem));
    }
}

bool DriverPool::try_complete_finished_step_batch()
{
    if(!m_pStepProcessor || m_pStepProcessor->is_can_next_step())
    {
        return false;
    }

    const auto stats = m_pStepProcessor->runtime_stats();
    const bool step_batch_finished =
        stats.need_deal_num == stats.data_deal_index &&
        stats.active_workers == 0 &&
        stats.pending_driver_queue_size == 0 &&
        stats.worker_queue_empty;
    if(!step_batch_finished)
    {
        return false;
    }

    if(!stats.completion_callback_dispatched)
    {
        deal_step_refresh_event();
        return m_pStepProcessor->is_can_next_step();
    }

#ifdef USING_GENERATE_EVENTS_ONLY_BY_TRIGGER_REFRESH_MANAUAL
    if(!m_deal_event_processor)
    {
        m_pStepProcessor->set_is_can_next_step(true);
        return true;
    }

    if(!m_deal_event_processor->isDealEventFinished())
    {
        if(!m_deal_event_processor->complete_quiescent_batch())
        {
            return false;
        }
        if(m_pStepProcessor->is_can_next_step())
        {
            return true;
        }
        if(!m_deal_event_processor->isDealEventFinished())
        {
            return false;
        }
    }

    deal_event_finished_event(threadpoolutils::E_EVENT_DEAL_LEVEL_BY_STEP);
    return m_pStepProcessor->is_can_next_step();
#else
    if((m_deal_event_processor && !m_deal_event_processor->isDealEventFinished()) ||
       (m_generate_secondary_event_processor && !m_generate_secondary_event_processor->isDealEventFinished()))
    {
        return false;
    }

    deal_event_finished_event(threadpoolutils::E_EVENT_DEAL_LEVEL_BY_STEP_EMPTY);
    return m_pStepProcessor->is_can_next_step();
#endif
}

void DriverPool::timer_driver()
{
    EASY_FUNCTION(profiler::colors::Blue)

    std::list<threadpoolutils::DriverPoolStepProcessor<BaseDataDriver>::tagStepProcessItem> _driver_queues;
    {
        UINT64 _data_index = 0;
        QReadLocker locker(&m_agentDrivers_mutex);
        for(auto item : m_agentDrivers)
        {
            if(item && item->driver_type() == BaseDataDriver::E_DRIVER_TYPE_AGENT && item->is_need_step())
            {
                threadpoolutils::DriverPoolStepProcessor<BaseDataDriver>::tagStepProcessItem stepitem{_data_index++, item};
                _driver_queues.push_back(std::move(stepitem));
            }
        }
    }
    if(!_driver_queues.empty())
    {
        if(m_pStepProcessor &&
            m_pStepProcessor->is_can_next_step())
        {
            m_step_unfinished_since_ms.store(0);
            m_step_unfinished_last_log_ms.store(0);
            //            std::cout<<"+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++step begin\n";

            if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
            {
                //不在独立线程中定时刷新生成事件，即不定时自动刷新生成事件
                runningmode::RunningModeConfig::getInstance().set_MODE_USING_GENERATE_DETECT_EVENT_INDEPENDENT_THREAD(false);
                //在位置或场域更新后去刷新生成事件
                runningmode::RunningModeConfig::getInstance().set_MODE_USING_GENERATE_DETECT_EVENT_AFTER_AGENT_STEP_UPDATE_POS(true);
                runningmode::RunningModeConfig::getInstance().set_MODE_USING_GENERATE_DETECT_EVENT_AFTER_AGENT_STEP_UPDATE_SENSOR(true);

                runningmode::RunningModeConfig::getInstance().set_MODE_USING_DEAL_DETECT_EVENT_BY_GENERATE_THREAD(true);
                //并行多线程处理事件
                runningmode::RunningModeConfig::getInstance().set_MODE_USING_DEAL_DETECT_EVENT_PARALLEL(false);
            }
            else
            {
                //////////////////////////////////////////////////////////////////////////////////////////////////////////
                //////////////////////////////////////////////////////////////////////////////////////////////////////////
                //////////////////////////////////////////////////////////////////////////////////////////////////////////
                //高倍速下步频和实体数量会显著放大事件刷新压力。此时改用位置/感知更新时的增量事件生成，
                //避免每个仿真步都回落到一次全局 refresh_event()。
                //不在独立线程中定时刷新生成事件，即不定时自动刷新生成事件
                runningmode::RunningModeConfig::getInstance().set_MODE_USING_GENERATE_DETECT_EVENT_INDEPENDENT_THREAD(false);
                //普通速率仍沿用步末统一刷新；高倍速则开启增量刷新，避免重复全局扫描。
                bool bEnbale_trigger_event_by_refresh_pos =
                    runningmode::RunningModeConfig::getInstance().get_USING_DEAL_HIGH_TRIPLE_SPEED() &&
                    ConfigManager::getInstance().runningspeed() > 1.0;
                runningmode::RunningModeConfig::getInstance().set_MODE_USING_GENERATE_DETECT_EVENT_AFTER_AGENT_STEP_UPDATE_POS(bEnbale_trigger_event_by_refresh_pos);
                runningmode::RunningModeConfig::getInstance().set_MODE_USING_GENERATE_DETECT_EVENT_AFTER_AGENT_STEP_UPDATE_SENSOR(bEnbale_trigger_event_by_refresh_pos);

                runningmode::RunningModeConfig::getInstance().set_MODE_USING_DEAL_DETECT_EVENT_BY_GENERATE_THREAD(false);
                //并行多线程处理事件
                runningmode::RunningModeConfig::getInstance().set_MODE_USING_DEAL_DETECT_EVENT_PARALLEL(true);
                //////////////////////////////////////////////////////////////////////////////////////////////////////////
                //////////////////////////////////////////////////////////////////////////////////////////////////////////
                //////////////////////////////////////////////////////////////////////////////////////////////////////////
            }
            //更新仿真运行的仿真推演时间
            ConfigManager::getInstance().update_sim_timesttamp();
#ifdef USING_TRANS_BY_ECAL
            if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
            {
                gaeacomm::GaeaComm::getInstance().conn_channel().reset_proto_array_channel(E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_PUBLISH |
                                                                                           E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_PUBLISH);
            }
#endif
            m_step_dispatch_runtime_control_generation.store(m_runtime_control_generation.load());
            m_pStepProcessor->deal_step_task_with_reset_append_deal(std::move(_driver_queues));
        }
        else
        {
            if(try_complete_finished_step_batch())
            {
                m_step_unfinished_since_ms.store(0);
            }

            const UINT64 now_ms = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
            UINT64 unfinished_since_ms = m_step_unfinished_since_ms.load();
            if(unfinished_since_ms == 0)
            {
                UINT64 expected = 0;
                if(m_step_unfinished_since_ms.compare_exchange_strong(expected, now_ms))
                {
                    unfinished_since_ms = now_ms;
                }
                else
                {
                    unfinished_since_ms = expected;
                }
            }

            bool released_completed_step = false;
            if(m_pStepProcessor)
            {
                const auto stats = m_pStepProcessor->runtime_stats();
                const bool step_batch_drained = stats.need_deal_num <= stats.data_deal_index
                                                && stats.active_workers == 0
                                                && stats.pending_driver_queue_size == 0
                                                && stats.worker_queue_empty;
                if(step_batch_drained)
                {
                    if(lavic_step_release_log_enabled())
                    {
                        std::stringstream release_ss;
                        release_ss<<"agent_step-----release_completed_unfinished_step "
                                  <<now_ms<<" "<<ConfigManager::getInstance().sim_timestamp()
                                  <<" need "<<stats.need_deal_num
                                  <<" done "<<stats.data_deal_index
                                  <<" active "<<stats.active_workers
                                  <<" pending "<<stats.pending_driver_queue_size
                                  <<" worker_queue_empty "<<stats.worker_queue_empty
                                  <<" can_next "<<stats.can_next_step
                                  <<" cancelled "<<stats.step_batch_cancelled
                                  <<" quarantined "<<stats.quarantined_driver_size
                                  <<" batch_gen "<<stats.batch_generation
                                  <<" step_gen "<<m_step_dispatch_runtime_control_generation.load()
                                  <<" runtime_gen "<<m_runtime_control_generation.load();
                        if(!stats.quarantined_driver_summary.empty())
                        {
                            release_ss<<" quarantined_drivers ["<<stats.quarantined_driver_summary<<"]";
                        }
                        TRACE_LOG_PRINT_EX2(release_ss);
                        std::cout<<release_ss.str()<<"\n";
                    }
                    release_step_after_refresh_event();
                    m_step_unfinished_since_ms.store(0);
                    m_step_unfinished_last_log_ms.store(0);
                    released_completed_step = true;
                }
            }

            if(!released_completed_step)
            {
                const UINT64 log_interval_ms = lavic_step_unfinished_log_interval_ms();
                const UINT64 last_log_ms = m_step_unfinished_last_log_ms.load();
                if(log_interval_ms == 0 ||
                   last_log_ms == 0 ||
                   now_ms - last_log_ms >= log_interval_ms)
                {
                    m_step_unfinished_last_log_ms.store(now_ms);
                    std::stringstream ss;
                    ss<<"agent_step-----last_step_unfinished_skip "<<now_ms<<" "<<ConfigManager::getInstance().sim_timestamp();
                    if(m_pStepProcessor)
                    {
                        const auto stats = m_pStepProcessor->runtime_stats();
                        ss<<" need "<<stats.need_deal_num
                          <<" done "<<stats.data_deal_index
                          <<" active "<<stats.active_workers
                          <<" pending "<<stats.pending_driver_queue_size
                          <<" worker_queue_empty "<<stats.worker_queue_empty
                          <<" can_next "<<stats.can_next_step
                          <<" cancelled "<<stats.step_batch_cancelled
                          <<" quarantined "<<stats.quarantined_driver_size
                          <<" batch_gen "<<stats.batch_generation
                          <<" step_gen "<<m_step_dispatch_runtime_control_generation.load()
                          <<" runtime_gen "<<m_runtime_control_generation.load();
                        if(!stats.quarantined_driver_summary.empty())
                        {
                            ss<<" quarantined_drivers ["<<stats.quarantined_driver_summary<<"]";
                        }
                        if(!stats.active_driver_summary.empty())
                        {
                            ss<<" active_drivers ["<<stats.active_driver_summary<<"]";
                        }
                    }
                    TRACE_LOG_PRINT_EX2(ss);
                    std::cout<<ss.str()<<"\n";
                }

                const UINT64 elapsed_ms = unfinished_since_ms > 0 ? now_ms - unfinished_since_ms : 0;
                const UINT64 max_unfinished_step_ms = lavic_step_force_recover_ms();
                if(elapsed_ms >= max_unfinished_step_ms)
                {
                    const UINT64 recover_count = m_step_unfinished_recover_count.fetch_add(1) + 1;
                    bool force_complete = false;
                    std::stringstream recover_ss;
                    recover_ss<<"agent_step-----force_recover_unfinished_step "
                              <<now_ms<<" "<<ConfigManager::getInstance().sim_timestamp()
                              <<" elapsed_ms "<<elapsed_ms
                              <<" recover_count "<<recover_count;
                    if(m_pStepProcessor)
                    {
                        const auto stats = m_pStepProcessor->runtime_stats();
                        force_complete = (stats.active_workers == 0) || lavic_step_force_complete_on_timeout();
                        recover_ss<<" need "<<stats.need_deal_num
                                  <<" done "<<stats.data_deal_index
                                  <<" active "<<stats.active_workers
	                                  <<" pending "<<stats.pending_driver_queue_size
	                                  <<" worker_queue_empty "<<stats.worker_queue_empty
	                                  <<" can_next "<<stats.can_next_step
	                                  <<" cancelled "<<stats.step_batch_cancelled
	                                  <<" quarantined "<<stats.quarantined_driver_size
	                                  <<" batch_gen "<<stats.batch_generation
	                                  <<" step_gen "<<m_step_dispatch_runtime_control_generation.load()
	                                  <<" runtime_gen "<<m_runtime_control_generation.load();
	                        if(!stats.quarantined_driver_summary.empty())
	                        {
	                            recover_ss<<" quarantined_drivers ["<<stats.quarantined_driver_summary<<"]";
	                        }
	                        if(!stats.active_driver_summary.empty())
	                        {
	                            recover_ss<<" active_drivers ["<<stats.active_driver_summary<<"]";
                        }
                    }
                    recover_ss<<" force_complete "<<force_complete;
                    TRACE_LOG_PRINT_EX2(recover_ss);
                    std::cout<<recover_ss.str()<<"\n";
                    clear_runtime_backlog(force_complete);
                    m_step_unfinished_since_ms.store(0);
                }
            }
        }
    }

    if(!m_agentDrivers.empty())
    {
        //更新仿真运行的物理运行时间
        ConfigManager::getInstance().update_physics_timestamp();
        static UINT64 s_last_simparams_update_ts_ms = 0;
        const UINT64 now_ms = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
        const UINT64 simparams_interval = SettingsConfig::getInstance().simparamsInterval();
        if(s_last_simparams_update_ts_ms == 0 ||
                now_ms - s_last_simparams_update_ts_ms >= simparams_interval)
        {
            s_last_simparams_update_ts_ms = now_ms;
            geactorhub::ConfigManager::getInstance().update_simparams_to_redis();
        }
    }
}

bool DriverPool::deal_append_kernelinfo(const QJsonObject &itemjo)
{
    tagKernelInfo kernelInfoTmp;
    kernelInfoTmp.itemjo = itemjo;
    kernelInfoTmp.insname = kernelInfoTmp.itemjo.value(aos::instree_insname).toString();
    kernelInfoTmp.idsn = kernelInfoTmp.itemjo.value(aos::instree_idsn).toString();
    kernelInfoTmp.urls = kernelInfoTmp.itemjo .value(aos::instree_urls).toArray();
    QReadLocker locker(&m_agentdataDrivers_mutex);
    auto itor = std::find_if(m_agentDataDrivers.begin(),
                             m_agentDataDrivers.end(),
                             [&](const std::unordered_map<QString, std::unordered_map<UINT64,BaseDataDriver*>>::value_type & vt){
                                 auto listdrivers_itor = vt.second.begin();
                                 while(listdrivers_itor != vt.second.end())
                                 {
                                     if(listdrivers_itor->second && listdrivers_itor->second->driver_type() != BaseDataDriver::E_DRIVER_TYPE_AGENT)
                                     {
                                         PhosDataDriver* pPhosDataDriver  = dynamic_cast<PhosDataDriver*>(listdrivers_itor->second);
                                         if(pPhosDataDriver->idsn() == kernelInfoTmp.idsn)
                                         {
                                             return true;
                                         }
                                     }
                                     listdrivers_itor++;
                                 }
                                 return false;

                             });
    if(itor != m_agentDataDrivers.end())
    {
        return false;
    }
    UINT64 _id = gng::GengineCommon::generate_random_positive_uint64();;
    PhosDataDriver* pPhosDataDriver = new PhosDataDriver(_id,kernelInfoTmp.idsn,m_pTransTool, this);
    std::unordered_map<UINT64, BaseDataDriver*> mapdata;
    mapdata.insert(std::make_pair(_id, pPhosDataDriver));
    m_agentDataDrivers.insert(std::make_pair(kernelInfoTmp.idsn, std::unordered_map<UINT64,BaseDataDriver*>()));

    {
        QWriteLocker  _dataDriversMaplocker(&m_dataDriversMap_mutex);
        m_dataDriversMap.insert(std::make_pair(pPhosDataDriver->getIdStr(),pPhosDataDriver));
    }
    connect(pPhosDataDriver, &PhosDataDriver::removeSig, this, &DriverPool::removeSlot);
    pPhosDataDriver->init(kernelInfoTmp);
    return true;
}

void DriverPool::remove_kernelaos()
{
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////
    //clear form kernel aos info map
    BaseDataDriver* pBaseDataDriver = nullptr;
    QWriteLocker locker(&m_agentdataDrivers_mutex);
    auto itor = std::find_if(m_agentDataDrivers.begin(),
                             m_agentDataDrivers.end(),
                             [&](const std::unordered_map<QString, std::unordered_map<UINT64,BaseDataDriver*>>::value_type & vt){
                                 auto listdrivers_itor = vt.second.begin();
                                 while(listdrivers_itor != vt.second.end())
                                 {
                                     if(listdrivers_itor->second && listdrivers_itor->second->driver_type() != BaseDataDriver::E_DRIVER_TYPE_AGENT && listdrivers_itor->second == sender())
                                     {
                                         pBaseDataDriver = listdrivers_itor->second;
                                         return true;
                                     }
                                     listdrivers_itor++;
                                 }
                                 return false;
                             });
    if(itor != m_agentDataDrivers.end())
    {
        if(pBaseDataDriver)
        {
            ///////////////////////////////////////////////////
            removedataDriversMap(pBaseDataDriver->getIdStr());
            ///////////////////////////////////////////////////

            switch(pBaseDataDriver->driver_type())
            {
            case BaseDataDriver::E_DRIVER_TYPE_AGENT:
            {
                AgentDataDriver* pAgentDataDriverTmp = dynamic_cast<AgentDataDriver*>(pBaseDataDriver);
                if(pAgentDataDriverTmp)
                {
                    disconnect(pAgentDataDriverTmp, &AgentDataDriver::removeSig, this, &DriverPool::removeSlot);
                }
            }break;
            case BaseDataDriver::E_DRIVER_TYPE_PHOS:
            {
                PhosDataDriver* pPhosDataDriverTmp = dynamic_cast<PhosDataDriver*>(pBaseDataDriver);
                if(pPhosDataDriverTmp)
                {
                    disconnect(pPhosDataDriverTmp, &PhosDataDriver::removeSig, this, &DriverPool::removeSlot);
                }
            }break;
            default:{}break;
            }

            pBaseDataDriver->deleteLater();
        }
        m_agentDataDrivers.erase(itor);
    }
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////
}

void DriverPool::removeSlot(BaseDataDriver::E_DRIVER_TYPE drivertype)
{
    switch (drivertype) {
    case BaseDataDriver::E_DRIVER_TYPE_AGENT:
    {

    }
    break;
    case BaseDataDriver::E_DRIVER_TYPE_PHOS:
    {
        remove_kernelaos();
    }
    break;
    default:
        break;
    }
}

void DriverPool::trigger_input_cachedata_to_deal(E_DATA_TYPE eDataType, bool bFinished)
{
#ifdef USING_RECIVE_DATA_CACHE_DEAL_DATA_ORDER
    if(!bFinished)
    {
        switch(eDataType)
        {
        case E_DATA_TYPE_AGENT:
        {
            std::cout<<"*************request teigger to deal cache agent data"<<std::endl;;
        }
        break;
        case E_DATA_TYPE_RUNTIME_PREPARE:
        {
            std::cout<<"*************request teigger to deal cache pattern data"<<std::endl;;
        }
        break;
        case E_DATA_TYPE_EXPERIMENTCONFIG:
        {
            std::cout<<"*************request teigger to deal cache doe data"<<std::endl;
        }
        break;
        case E_DATA_TYPE_EXPERIMENTSTART:
        {
            std::cout<<"*************request teigger to deal cache EXPERIMENTSTART"<<std::endl;
        }
        break;
        case E_DATA_TYPE_DOCTRINESCONFIG:
        {
            std::cout<<"*************request teigger to deal cache doc data"<<std::endl;
        }
        break;
        default:break;
        }
        auto itor = m_data_cache_order.find(eDataType);
        if(itor != m_data_cache_order.end())
        {
            std::vector<std::tuple<QJsonObject, UINT64, std::string>>& data_deal_list = m_data_cache_order.at(eDataType);
            if(data_deal_list.empty())
            {
                switch(eDataType)
                {
                case E_DATA_TYPE_AGENT:
                {
                    trigger_input_cachedata_to_deal(E_DATA_TYPE_RUNTIME_PREPARE,false);
                }
                break;
                case E_DATA_TYPE_RUNTIME_PREPARE:
                {
                    trigger_input_cachedata_to_deal(E_DATA_TYPE_DOCTRINESCONFIG,false);
                }
                break;
                case E_DATA_TYPE_EXPERIMENTCONFIG:
                {
                    if(!runningmode::RunningModeConfig::getInstance().get_USING_EXPERIMENT_AUTO_START())
                    {
                        trigger_input_cachedata_to_deal(E_DATA_TYPE_EXPERIMENTSTART,false);
                    }
                }
                break;
                case E_DATA_TYPE_EXPERIMENTSTART:
                {
                }
                break;
                case E_DATA_TYPE_DOCTRINESCONFIG:
                {
                    trigger_input_cachedata_to_deal(E_DATA_TYPE_EXPERIMENTCONFIG,false);
                }
                break;
                default:break;
                }
            }
            else
            {
                for(int index = 0; index < data_deal_list.size(); index++)
                {
                    UINT64 agentid = (index == data_deal_list.size() - 1) ? 0xFF : 0;
                    auto item = data_deal_list.at(index);
                    switch(eDataType)
                    {
                    case E_DATA_TYPE_AGENT:
                    {
                        std::cout<<"*************teigger to deal cache agent data"<<std::endl;
                    }
                    break;
                    case E_DATA_TYPE_RUNTIME_PREPARE:
                    {
                        std::cout<<"*************teigger to deal cache pattern data"<<std::endl;;
                    }
                    break;
                    case E_DATA_TYPE_EXPERIMENTCONFIG:
                    {
                        std::cout<<"*************teigger to deal cache doe data"<<std::endl;;
                    }
                    break;

                    case E_DATA_TYPE_EXPERIMENTSTART:
                    {
                        std::cout<<"*************teigger to deal cache EXPERIMENTSTART"<<std::endl;;
                    }
                    break;
                    case E_DATA_TYPE_DOCTRINESCONFIG:
                    {
                        std::cout<<"*************teigger to deal cache doc data"<<std::endl;;
                    }
                    break;
                    default:break;
                    }
                    append_http_data_input_to_deal(eDataType, std::move(std::get<0>(item)), std::move(agentid), std::move(std::get<2>(item)));
                }
                data_deal_list.clear();
            }
        }
        else
        {
            switch(eDataType)
            {
            case E_DATA_TYPE_AGENT:
            {
                trigger_input_cachedata_to_deal(E_DATA_TYPE_RUNTIME_PREPARE,false);
            }
            break;
            case E_DATA_TYPE_RUNTIME_PREPARE:
            {
                trigger_input_cachedata_to_deal(E_DATA_TYPE_DOCTRINESCONFIG,false);
            }
            break;
            case E_DATA_TYPE_EXPERIMENTCONFIG:
            {
                if(!runningmode::RunningModeConfig::getInstance().get_USING_EXPERIMENT_AUTO_START())
                {
                    trigger_input_cachedata_to_deal(E_DATA_TYPE_EXPERIMENTSTART,false);
                }
            }
            break;
            case E_DATA_TYPE_EXPERIMENTSTART:
            {
            }
            break;
            case E_DATA_TYPE_DOCTRINESCONFIG:
            {
                trigger_input_cachedata_to_deal(E_DATA_TYPE_EXPERIMENTCONFIG,false);
            }
            break;
            default:break;
            }
        }
    }
    else
    {        
        std::cout<<"*************deal cache data finished"<<std::endl;;
    }
#endif
}

void DriverPool::append_http_data_input_to_deal_to_cache(E_DATA_TYPE eDataType, QJsonObject &&obj, UINT64 &&agentid, std::string &&jsonstr)
{
#ifdef USING_RECIVE_DATA_CACHE_DEAL_DATA_ORDER
    auto itor = m_data_cache_order.find(eDataType);
    if(itor == m_data_cache_order.end())
    {
        m_data_cache_order.insert(std::make_pair(eDataType, std::vector<std::tuple<QJsonObject, UINT64, std::string>>()));
    }
    std::vector<std::tuple<QJsonObject, UINT64, std::string>>& data_deal_list = m_data_cache_order.at(eDataType);
    data_deal_list.push_back(std::make_tuple(std::move(obj), std::move(agentid), std::move(jsonstr)));

    switch(eDataType)
    {
    case E_DATA_TYPE_AGENT:
    {
        std::cout<<"*************append agent data to deal cache"<<std::endl;
    }
    break;
    case E_DATA_TYPE_RUNTIME_PREPARE:
    {
        std::cout<<"*************append pattern data to deal cache"<<std::endl;;
    }
    break;
    case E_DATA_TYPE_EXPERIMENTCONFIG:
    {
        std::cout<<"*************append doe data to deal cache"<<std::endl;;
    }
    break;
    case E_DATA_TYPE_EXPERIMENTSTART:
    {
        std::cout<<"*************append EXPERIMENTSTART data to deal cache"<<std::endl;;
    }
    break;
    case E_DATA_TYPE_DOCTRINESCONFIG:
    {
        std::cout<<"*************append doc data to deal cache"<<std::endl;;
    }
    break;
    default:break;
    }
#endif
}

void DriverPool::http_data_input_slot(E_DATA_TYPE eDataType, const QJsonObject &obj, UINT64 agentid, const std::string &jsonstr)
{
    EASY_FUNCTION(profiler::colors::Red)
    switch(eDataType)
    {
    case E_DATA_TYPE_AGENT:
    {
        deal_agent_data(obj);
#ifdef USING_RECIVE_DATA_CACHE_DEAL_DATA_ORDER
        if(agentid == 0xFF && !runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
        {
            trigger_input_cachedata_to_deal(E_DATA_TYPE_RUNTIME_PREPARE,false);
        }
#endif
    }break;
    case E_DATA_TYPE_RUNTIME_PREPARE:
    {
        deal_agent_runtimestyle_data_prepare(obj);
#ifdef USING_RECIVE_DATA_CACHE_DEAL_DATA_ORDER

        if(agentid == 0xFF && !runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
        {
            trigger_input_cachedata_to_deal(E_DATA_TYPE_DOCTRINESCONFIG,false);
        }
#endif
    }break;
    case E_DATA_TYPE_EXPERIMENTCONFIG:
    {
        //需要最后执行
        deal_agent_experimentconfig(obj,jsonstr);
#ifdef USING_RECIVE_DATA_CACHE_DEAL_DATA_ORDER
        if(agentid == 0xFF)
        {
            if(!runningmode::RunningModeConfig::getInstance().get_USING_EXPERIMENT_AUTO_START())
            {
                trigger_input_cachedata_to_deal(E_DATA_TYPE_EXPERIMENTSTART,false);
            }
            else
            {
                trigger_input_cachedata_to_deal(E_DATA_TYPE_EXPERIMENTCONFIG,true);
            }
        }
#endif
    }
    break;
    case E_DATA_TYPE_EXPERIMENTSTART:
    {
        deal_agent_experimentconfig_start(obj,jsonstr);

#ifdef USING_RECIVE_DATA_CACHE_DEAL_DATA_ORDER
        if(agentid == 0xFF)
        {
            trigger_input_cachedata_to_deal(E_DATA_TYPE_EXPERIMENTSTART,true);
        }
#endif
    }
    break;
    case E_DATA_TYPE_DOCTRINESCONFIG:
    {
        deal_agent_doctrinesconfig(obj,jsonstr);
#ifdef USING_RECIVE_DATA_CACHE_DEAL_DATA_ORDER
        if(agentid == 0xFF)
        {
            trigger_input_cachedata_to_deal(E_DATA_TYPE_EXPERIMENTCONFIG,false);
        }
#endif
    }
    break;
    case E_DATA_TYPE_FORMATIONS:
    {
        deal_agent_formations(obj,jsonstr);
    }break;
    case E_DATA_TYPE_RUNNINGSPEED:
    {
        deal_agent_runningspeed(obj);
    }break;
    case E_DATA_TYPE_PROCESSCTRL:
    {
        deal_agent_process_ctrl(obj);
    }break;
    case E_DATA_TYPE_STEPINTERVALCTRL:
    {
        deal_agent_stepinterval_ctrl(obj);
    }break;
    case E_DATA_TYPE_POICMD:
    {
        deal_agent_poicmd(obj);
    }
    break;
    case E_DATA_TYPE_ACTIONCMD:
    {
        deal_agent_action(obj);
    }
    break;
    case E_DATA_TYPE_SWITCHTRANS:
    {
        deal_agent_switchtrans(obj);
    }
    break;
    case E_DATA_TYPE_SELECTTRANSTARGET:
    {
        deal_agent_selectranstarget(obj);
    }
    break;
    case E_DATA_TYPE_REQUESTAGENTSENSING:
    {
        deal_agent_sensingmeida_info(obj);
    }
    break;
    case E_DATA_TYPE_UPDATESCRIPTCONTENT:
    {
        deal_agent_update_script_content(obj);
    }
    break;
    default:
    {
    }
    break;
    }
}

void DriverPool::deal_agent_data(const QJsonObject &obj)
{
    EASY_FUNCTION(profiler::colors::Olive)
    iagnt::InstagentKeys c;
    auto agentsarray = obj.value("agents").toArray();
    for(auto agentsarrayitem:agentsarray)
    {
        auto _agentdata = agentsarrayitem.toObject();

        //to do now
        if(_agentdata.contains("agentType") && _agentdata["agentType"].isString())
        {
            if(_agentdata["agentType"].toString() == "Instagent")
            {

            }
            else if(_agentdata.value("agentType").toString() == "Scene")
            {
            }
        }
        std::string _jsonstr = aos::AosKernelCommon::json_object_to_string(_agentdata).toStdString();

        QString agentkey = _agentdata.value(c.key_agentKey).toString();
        agentDataInfo _agentDataInfo;
        _agentDataInfo.agentkey = agentkey;
        _agentDataInfo.m_agentData = std::move(_agentdata);
        m_patternRuntimedatas.appendNewAgentData(agentkey,std::move(_agentDataInfo),std::move(_jsonstr));
    }
}

void DriverPool::deal_agent_runtimestyle_data_prepare(const QJsonObject &jsonobj)
{
    iagnt::InstagentKeys c;
    iagnt::InstagentAxnsKeys cc;
    auto patterndatasig = jsonobj.value("patternSig").toString();

    patternDataInfo _patternInfo;
    _patternInfo.patterndatasig = patterndatasig;
    if(jsonobj.contains("patternAgents") &&
        !jsonobj.value("patternAgents").isNull() &&
        jsonobj.value("patternAgents").isArray() &&
        !jsonobj.value("patternAgents").toArray().isEmpty())
    {
        QJsonArray patternAgents = jsonobj.value(cc.key_patternAgents).toArray();
        _patternInfo.m_list_patternAgents.resize(patternAgents.size());
        for(int index = 0;index < patternAgents.size();index++)
        {
            auto patternAgentsitemobj = patternAgents[index].toObject();
            auto agentinstanceid =  patternAgentsitemobj.value(c.key_agentId).toString().toULongLong();

            auto agentkey = patternAgentsitemobj.value(c.key_agentKey).toString();
            _patternInfo.m_list_patternAgents[index] = std::move(patternAgentsitemobj);
            agentInstanceDataInfo _agentInstanceDataInfo{index, agentkey, QJsonObject()};
            _patternInfo.patternAgents.insert(std::make_pair(agentinstanceid, std::move(_agentInstanceDataInfo)));
        }
    }

    if(jsonobj.contains("timelines") &&
        !jsonobj.value("timelines").isNull() &&
        jsonobj.value("timelines").isArray() &&
        !jsonobj.value("timelines").toArray().isEmpty())
    {
        QJsonArray timelines = jsonobj.value("timelines").toArray();
        _patternInfo.m_list_timelines.resize(timelines.size());
        for(int index = 0;index < timelines.size();index++)
        {
            auto timelinesitemobj = timelines[index].toObject();
            auto timeEventAgentId =  timelinesitemobj.value("timeEventAgentId").toString().toULongLong();
            _patternInfo.m_list_timelines[index] = std::move(timelinesitemobj);
            _patternInfo.timelines.insert(std::make_pair(timeEventAgentId, index));
        }
    }


    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
    {
        const patternDataInfo& ptr_patternInfo = _patternInfo;
        iagnt::InstagentKeys c;
        auto _patternAgents_itor = ptr_patternInfo.patternAgents.begin();
        while (_patternAgents_itor != ptr_patternInfo.patternAgents.end())
        {
            UINT64 agentId = _patternAgents_itor->first;
            QJsonObject usingpatterndata = ptr_patternInfo.m_list_patternAgents[_patternAgents_itor->second.m_patternIndex];
            auto agentkey = usingpatterndata.value(c.key_agentKey).toString();
            QJsonObject uisngagentdata;

            std::optional<QJsonObject> uisngagentdata_val = m_patternRuntimedatas.getAgentData(agentkey);
            if(uisngagentdata_val.has_value())
            {
                uisngagentdata = std::move(uisngagentdata_val.value());
            }

            tagEventPatternCreateInstanceItem _tagEventPatternCreateInstanceItem{E_EVENT_PROCESS_TYPE_PATTERNCREATEINSTANCE_EX,
                                                                                 patterndatasig,
                                                                                 std::move(agentId),
                                                                                 std::move(usingpatterndata),
                                                                                 std::move(uisngagentdata),
                                                                                 agentkey};
            m_p_patterncreateinstance_processor->appendEvent(std::move(_tagEventPatternCreateInstanceItem));
            _patternAgents_itor++;
        }
    }
    else
    {
        std::string _jsonstr = aos::AosKernelCommon::json_object_to_string(jsonobj).toStdString();
        m_patternRuntimedatas.appendNewPatternData(patterndatasig, std::move(_patternInfo),std::move(_jsonstr));

        if(runningmode::RunningModeConfig::getInstance().get_USING_CREATE_BY_RUNTIMEDATA())
        {
            std::optional<patternDataInfo> _patternInfo_tmp = m_patternRuntimedatas.getTargetUsingPatterInfo(patterndatasig);
            if(_patternInfo_tmp.has_value())
            {
                patternDataInfo & _ppatternDataInfo = _patternInfo_tmp.value();
                deal_timelines_info(_ppatternDataInfo);
            }
        }
#if 0
        else
        {
            if(runningmode::RunningModeConfig::getInstance().get_USING_EXPERIMENT_AUTO_START())
            {
                if(m_is_experiment_running.load())
                {
                    std::optional<patternDataInfo*> _patternInfo_tmp = m_patternRuntimedatas.getTargetUsingPatterInfo(patterndatasig);
                    if(_patternInfo_tmp.has_value())
                    {
                        patternDataInfo* & _ppatternDataInfo = _patternInfo_tmp.value();
                        if(_ppatternDataInfo && !_ppatternDataInfo->m_bCreateInstance)
                        {
                            _ppatternDataInfo->m_bCreateInstance = true;
                            deal_timelines_info(*_ppatternDataInfo);
                        }
                    }
                }
            }
        }
#endif
    }
}

void DriverPool::deal_agent_experimentconfig(const QJsonObject &obj,const std::string &jsonstr)
{
    rapidjson::Document doc;
    doc.Parse(jsonstr.c_str());

    ////////////////////////////////////////////////////////////////////////////////////////////////////////////
    auto QJsonObject2RapidJson=[](const QJsonObject& qjsonobject, rapidjson::Document &doc_tmp){
        doc_tmp.Parse(aos::AosKernelCommon::json_object_to_string(qjsonobject).toStdString().c_str());
    };

    auto RapidJson2QJsonObject=[](const rapidjson::Document &doc_tmp)->QJsonObject{
        rapidjson::StringBuffer buffer;
        rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
        doc_tmp.Accept(writer);
        QJsonObject ret = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(buffer.GetString()));
        return ret;
    };

    ////////////////////////////////////////////////////////////////////////////////////////////////////////////

    //根据parampath 递归到最终的变量位置 修改值
    std::function<void(rapidjson::Value& curval,const QStringList& parampathlist, const std::vector<std::string> * &pParams,UINT32 index)> parseData = [&](rapidjson::Value& curval,const QStringList& parampathlist, const std::vector<std::string> * &pParams,UINT32 index)
    {
        if(index < parampathlist.size())
        {
            std::string cur_valname = parampathlist.at(index).toStdString();
            if(index != parampathlist.size() - 1)
            {
                std::cout<<cur_valname<<" / ";
                if(curval.IsObject())
                {
                    if(curval.HasMember(cur_valname.c_str()))
                    {
                        parseData(curval[cur_valname.c_str()], parampathlist, pParams, index+1);
                    }
                }
                else if(curval.IsArray())
                {
                    UINT32 objindex = parampathlist.at(index).toInt();
                    if(objindex < curval.Size())
                    {
                        parseData(curval[objindex], parampathlist, pParams, index+1);
                    }
                }
            }
            else
            {
                if(curval[cur_valname.c_str()].IsBool())
                {
                    std::cout<<cur_valname<<" : old_val "<<curval[cur_valname.c_str()].GetBool()<<" --> new_val "<<pParams->at(0)<<" \n";
                    curval[cur_valname.c_str()] = QString::fromStdString(pParams->at(0)).toInt();
                }
                else if(curval[cur_valname.c_str()].IsDouble())
                {
                    std::cout<<cur_valname<<" : old_val "<<curval[cur_valname.c_str()].GetDouble()<<" --> new_val "<<pParams->at(0)<<" \n";
                    curval[cur_valname.c_str()] = QString::fromStdString(pParams->at(0)).toDouble();
                }
                else if(curval[cur_valname.c_str()].IsInt())
                {
                    std::cout<<cur_valname<<" : old_val "<<curval[cur_valname.c_str()].GetInt()<<" --> new_val "<<pParams->at(0)<<" \n";
                    curval[cur_valname.c_str()] = QString::fromStdString(pParams->at(0)).toDouble();
                }
                else if(curval[cur_valname.c_str()].IsString())
                {
                    std::cout<<cur_valname<<" : old_val "<<curval[cur_valname.c_str()].GetString()<<" --> new_val "<<pParams->at(0)<<" \n";
                    curval[cur_valname.c_str()].SetString(pParams->at(0).c_str(),pParams->at(0).length());
                }
            }
        }
    };

    ////////////////////////////////////////////////////////////////////////////////////////////////////////////

    std::unordered_map<QString,tagAgentRuntimePattern> _agentruntimedataparamsMap;


    ////////////////////////////////////////////////////////////////////////////////////////////////////////////
    if(doc.HasMember("doeConfigSig") && doc["doeConfigSig"].IsString() &&
        doc.HasMember("doeInstance") && doc["doeInstance"].IsObject() &&
        doc.HasMember("varSelections") && doc["varSelections"].IsArray())
    {
        //首先整理 出 需要修改的变量名路径以及对应的修改值之间的关系
        ////////////////////////////////////////////////////////////////////////////////////////////////////////////
        auto doeConfigSig =  doc["doeConfigSig"].GetString();
        m_doeConfigSig = doeConfigSig;
        QString doeConfigSigstr = QString::fromStdString(doeConfigSig);

        if(m_ExperimentConfigs.find(doeConfigSigstr) == m_ExperimentConfigs.end())
        {
            m_ExperimentConfigs.insert(std::make_pair(doeConfigSigstr, tagExperimentConfig()));
        }
        tagExperimentConfig &_tagExperimentConfig = m_ExperimentConfigs.at(doeConfigSigstr);
        _tagExperimentConfig.m_original_config = jsonstr;
        _tagExperimentConfig.m_original_obj = obj;
        ////////////////////////////////////////////////////////////////////////////////////////////////////////////
        ///整理出所有 的需要修改的变量路径【输入修改变量索引/输入修改变量的修改路径信息】 按照 agentid 分类【agentid/该agentid下所有输入修改变量的修改路径信息】 建立好对应关系
        const rapidjson::Value&  varSelections = doc["varSelections"];
        for (rapidjson::SizeType i = 0; i < varSelections.Size(); i++)
        {
            if(!varSelections[i].HasMember("agentId") || !varSelections[i]["agentId"].IsString())
            {
                std::cout<<"failed param undefine\n";
                continue;
            }
            auto agentId = QString::fromStdString(varSelections[i]["agentId"].GetString()).toULongLong();
            auto _agent_InputVarSelections_itor = _tagExperimentConfig.m_agent_InputVarSelections.find(agentId);
            if(_agent_InputVarSelections_itor == _tagExperimentConfig.m_agent_InputVarSelections.end())
            {
                _tagExperimentConfig.m_agent_InputVarSelections.insert(std::make_pair(agentId, std::list<tagExperimentConfig::tagInputVarSelection*>()));
            }
            std::list<tagExperimentConfig::tagInputVarSelection*> & _agent_InputVarSelections = _tagExperimentConfig.m_agent_InputVarSelections.at(agentId);

            if(varSelections[i].HasMember("inputVarSelections") && varSelections[i]["inputVarSelections"].IsArray())
            {
                const rapidjson::Value& inputVarSelections = varSelections[i]["inputVarSelections"];
                for (rapidjson::SizeType j = 0; j < inputVarSelections.Size(); j++)
                {
                    if((!inputVarSelections[j].HasMember("varSelectionSig") || !inputVarSelections[j]["varSelectionSig"].IsString()) ||
                        (!inputVarSelections[j].HasMember("agentVarType") || !inputVarSelections[j]["agentVarType"].IsString()) ||
                        (!inputVarSelections[j].HasMember("paramPath") || !inputVarSelections[j]["paramPath"].IsString()) ||
                        (!inputVarSelections[j].HasMember("active") || !inputVarSelections[j]["active"].IsBool()))
                    {
                        std::cout<<"failed param undefine\n";
                        continue;
                    }

                    std::string agentVarType;
                    std::string paramName;
                    std::string paramPath;
                    INT32 samplingBottom;
                    INT32 samplingTop;
                    std::string samplingDist;
                    bool active;

                    agentVarType = inputVarSelections[j]["agentVarType"].GetString();
                    paramPath = inputVarSelections[j]["paramPath"].GetString();
                    active = inputVarSelections[j]["active"].GetBool();

                    if((inputVarSelections[j].HasMember("paramName") && inputVarSelections[j]["paramName"].IsString()))
                    {
                        paramName = inputVarSelections[j]["paramName"].GetString();
                    }

                    if((inputVarSelections[j].HasMember("samplingBottom") && inputVarSelections[j]["samplingBottom"].IsInt()))
                    {
                        samplingBottom = inputVarSelections[j]["samplingBottom"].GetInt();
                    }

                    if((inputVarSelections[j].HasMember("samplingTop") && inputVarSelections[j]["samplingTop"].IsInt()))
                    {
                        samplingTop = inputVarSelections[j]["samplingTop"].GetInt();
                    }

                    if((inputVarSelections[j].HasMember("samplingDist") && inputVarSelections[j]["samplingDist"].IsString()))
                    {
                        samplingDist = inputVarSelections[j]["samplingDist"].GetString();
                    }

                    std::string varSelectionSig = inputVarSelections[j]["varSelectionSig"].GetString();
                    auto _InputVarSelections_itor = _tagExperimentConfig.m_InputVarSelections.find(varSelectionSig);
                    if(_InputVarSelections_itor != _tagExperimentConfig.m_InputVarSelections.end())
                    {
                        _InputVarSelections_itor->second.agentVarType = std::move(agentVarType);
                        _InputVarSelections_itor->second.paramName = std::move(paramName);
                        _InputVarSelections_itor->second.paramPath = std::move(paramPath);
                        _InputVarSelections_itor->second.samplingBottom = std::move(samplingBottom);
                        _InputVarSelections_itor->second.samplingTop = std::move(samplingTop);
                        _InputVarSelections_itor->second.samplingDist = std::move(samplingDist);
                        _InputVarSelections_itor->second.active = std::move(active);
                        _InputVarSelections_itor->second.m_ptagVarSample = nullptr;

                    }
                    else
                    {
                        tagExperimentConfig::tagInputVarSelection _tagInputVarSelection{std::move(agentVarType),
                                                                                        std::move(paramName),
                                                                                        std::move(paramPath),
                                                                                        std::move(samplingBottom),
                                                                                        std::move(samplingTop),
                                                                                        std::move(samplingDist),
                                                                                        std::move(active),
                                                                                        nullptr};

                        _tagExperimentConfig.m_InputVarSelections.insert(std::make_pair(varSelectionSig, std::move(_tagInputVarSelection)));
                    }
                    _agent_InputVarSelections.push_back(&_tagExperimentConfig.m_InputVarSelections.at(varSelectionSig));
                }
            }
        }
        ////////////////////////////////////////////////////////////////////////////////////////////////////////////
        ///整理出所有 的修改的变量的值【修改变量值索引/修改变量值信息】 按照【varSelectionSig 将该修改值挂载到对应的输入修改变量的修改路径信息中】 建立好对应关系

        if((!doc["doeInstance"].HasMember("doeInstSignature") || !doc["doeInstance"]["doeInstSignature"].IsString()) ||
            (!doc["doeInstance"].HasMember("attachedDoEConfigSig") || !doc["doeInstance"]["attachedDoEConfigSig"].IsString()))
        {
            std::cout<<"failed param undefine\n";
            return;
        }
        _tagExperimentConfig.doeInstSignature = doc["doeInstance"]["doeInstSignature"].GetString();
        m_doeInstSignature = _tagExperimentConfig.doeInstSignature;
        _tagExperimentConfig.attachedDoEConfigSig = doc["doeInstance"]["attachedDoEConfigSig"].GetString();
        if(doc["doeInstance"].HasMember("varSamples") && doc["doeInstance"]["varSamples"].IsArray())
        {
            const rapidjson::Value&  varSamples = doc["doeInstance"]["varSamples"];
            for (rapidjson::SizeType i = 0; i < varSamples.Size(); i++)
            {
                if((!varSamples[i].HasMember("varSampleSig") || !varSamples[i]["varSampleSig"].IsString()) ||
                    (!varSamples[i].HasMember("varSelectionSig") || !varSamples[i]["varSelectionSig"].IsString()) ||
                    (!varSamples[i].HasMember("varSampleValue") || !varSamples[i]["varSampleValue"].IsArray()))
                {
                    std::cout<<"failed param undefine\n";
                    continue;
                }

                auto varSampleSig = varSamples[i]["varSampleSig"].GetString();
                auto varSelectionSig = varSamples[i]["varSelectionSig"].GetString();
                auto varSampleValue = varSamples[i]["varSampleValue"].GetArray();

                auto _varSamples_itor = _tagExperimentConfig.m_varSamples.find(varSampleSig);
                if(_varSamples_itor != _tagExperimentConfig.m_varSamples.end())
                {
                    _varSamples_itor->second.varSelectionSig = varSelectionSig;
                    _varSamples_itor->second.varSampleValue.clear();
                    _varSamples_itor->second.varSampleValue.resize(varSampleValue.Size());
                    for (rapidjson::SizeType j = 0; j < varSampleValue.Size(); j++)
                    {
                        _varSamples_itor->second.varSampleValue[j] = varSampleValue[j].GetString();
                    }
                }
                else
                {
                    tagExperimentConfig::tagVarSample _tagVarSample;
                    _tagVarSample.varSelectionSig = varSelectionSig;
                    _tagVarSample.varSampleValue.resize(varSampleValue.Size());
                    for (rapidjson::SizeType j = 0; j < varSampleValue.Size(); j++)
                    {
                        _tagVarSample.varSampleValue[j] = varSampleValue[j].GetString();
                    }
                    _tagExperimentConfig.m_varSamples.insert(std::make_pair(varSampleSig, std::move(_tagVarSample)));
                }
                ////////////////////////////////////////////////////////////////////////////////////////////////////////////
                //建立修改的变量值与变量名之间的对应关系
                auto _InputVarSelections_itor = _tagExperimentConfig.m_InputVarSelections.find(varSelectionSig);
                if(_InputVarSelections_itor != _tagExperimentConfig.m_InputVarSelections.end())
                {
                    _InputVarSelections_itor->second.m_ptagVarSample = &_tagExperimentConfig.m_varSamples.at(varSampleSig);
                }
                ////////////////////////////////////////////////////////////////////////////////////////////////////////////
            }
        }

        ////////////////////////////////////////////////////////////////////////////////////////////////////////////
        QString doeInstSignaturestr = QString::fromStdString(_tagExperimentConfig.doeInstSignature);
        //从默认运行样式模板中拷贝一份建立以doeInstSignature为索引的全新的运行样式【并将使用的运行样式切到该数据上】
        m_patternRuntimedatas.update_using_pattern_from_default(doeConfigSigstr, doeInstSignaturestr);
        ////////////////////////////////////////////////////////////////////////////////////////////////////////////
        //按照相同的patternsig 或者 相同的agentkey 整理数据【依据patternsig / agentkey 为键值，整理起修改同一对象的相关输入修改量，以便 做一次性的修改】
        auto _agent_InputVarSelections_itor = _tagExperimentConfig.m_agent_InputVarSelections.begin();
        while(_agent_InputVarSelections_itor != _tagExperimentConfig.m_agent_InputVarSelections.end())
        {
            auto agentId = _agent_InputVarSelections_itor->first;
            std::list<tagExperimentConfig::tagInputVarSelection*> & _agent_InputVarSelections_list = _agent_InputVarSelections_itor->second;

            auto _agent_InputVarSelections_list_itor = _agent_InputVarSelections_list.begin();
            while(_agent_InputVarSelections_list_itor != _agent_InputVarSelections_list.end())
            {
                tagExperimentConfig::tagInputVarSelection* ptagInputVarSelection = *_agent_InputVarSelections_list_itor;
                if(ptagInputVarSelection && ptagInputVarSelection->active && ptagInputVarSelection->m_ptagVarSample)
                {
                    auto patternsig = m_patternRuntimedatas.getpatterndatasig(agentId);

                    if((ptagInputVarSelection->agentVarType == "AgentVar") ||
                        (ptagInputVarSelection->agentVarType == "AgentPOI") ||
                        (ptagInputVarSelection->agentVarType == "AgentActionVar") ||
                        (ptagInputVarSelection->agentVarType == "AgentDynInput") ||
                        (ptagInputVarSelection->agentVarType == "AgentFieldInput") ||
                        (ptagInputVarSelection->agentVarType == "AgentSmdInput") ||
                        (ptagInputVarSelection->agentVarType == "AgentFence"))
                    {
                        // 整理出 相同的agentkey 的agentdata 中需要修改的变量名和值
                        QString paramPath = QString::fromStdString(ptagInputVarSelection->paramPath);
                        auto agentkey = m_patternRuntimedatas.getAgentKey(agentId);

                        if(agentkey.has_value())
                        {
                            if(_agentruntimedataparamsMap.find(patternsig.value()) == _agentruntimedataparamsMap.end())
                            {
                                _agentruntimedataparamsMap.insert(std::make_pair(patternsig.value(), tagAgentRuntimePattern()));
                            }

                            tagAgentKeyPattern &_tagAgentKeyPattern = _agentruntimedataparamsMap.at(patternsig.value())._agentdataparamsMap;

                            if(_tagAgentKeyPattern.m_agentkey_var.find(agentkey.value()) == _tagAgentKeyPattern.m_agentkey_var.end())
                            {
                                _tagAgentKeyPattern.m_agentkey_var.insert(std::make_pair(agentkey.value(), tagVarPattern()));
                            }
                            tagVarPattern &_tagVarPattern = _tagAgentKeyPattern.m_agentkey_var.at(agentkey.value());
                            if(_tagVarPattern.m_var_param.find(paramPath) == _tagVarPattern.m_var_param.end())
                            {
                                _tagVarPattern.m_var_param.insert(std::make_pair(paramPath, &ptagInputVarSelection->m_ptagVarSample->varSampleValue));
                            }
                        }
                    }
                    else if((ptagInputVarSelection->agentVarType == "AgentWpk") ||
                             (ptagInputVarSelection->agentVarType == "AgentWpkIndex") ||
                             (ptagInputVarSelection->agentVarType == "patternBasicSettings"))
                    {
                        // 整理出 相同的pattern 序号相同的 pattern中需要修改的变量名和值
                        QString paramPath = QString::fromStdString(ptagInputVarSelection->paramPath);
                        QStringList paramPathlist = paramPath.split("/");
                        if(paramPathlist.size() >= 4)
                        {
                            const QString &title = paramPathlist.at(1);
                            auto indexval = paramPathlist.at(2);
                            INT32 index = indexval.toInt();
                            if(patternsig.has_value())
                            {
                                if(_agentruntimedataparamsMap.find(patternsig.value()) == _agentruntimedataparamsMap.end())
                                {
                                    _agentruntimedataparamsMap.insert(std::make_pair(patternsig.value(), tagAgentRuntimePattern()));
                                }

                                tagIndexPattern &_tagIndexPattern = _agentruntimedataparamsMap.at(patternsig.value())._patterndataparamsMap;
                                if(_tagIndexPattern.m_index_var.find(index) == _tagIndexPattern.m_index_var.end())
                                {
                                    _tagIndexPattern.m_index_var.insert(std::make_pair(index, tagVarPattern()));
                                }

                                tagVarPattern &_tagVarPattern = _tagIndexPattern.m_index_var.at(index);
                                if(_tagVarPattern.m_var_param.find(paramPath) == _tagVarPattern.m_var_param.end())
                                {
                                    _tagVarPattern.m_var_param.insert(std::make_pair(paramPath, &ptagInputVarSelection->m_ptagVarSample->varSampleValue));
                                }
                            }
                        }
                    }
                }
                _agent_InputVarSelections_list_itor++;
            }
            _agent_InputVarSelections_itor++;
        }

        //在从默认运行样式模板中拷贝一份建立以doeInstSignature为索引的全新的运行样式基础上 应用实验修改数据，修改patterndata
        for(auto _agentruntimedataparamsMap_itor = _agentruntimedataparamsMap.begin(); _agentruntimedataparamsMap_itor != _agentruntimedataparamsMap.end(); _agentruntimedataparamsMap_itor++)
        {
            const QString& patternsig = _agentruntimedataparamsMap_itor->first;
            //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            ///修改patterndata
            const tagIndexPattern& _tagIndexPattern = _agentruntimedataparamsMap_itor->second._patterndataparamsMap;
            for(auto _tagIndexPattern_itor = _tagIndexPattern.m_index_var.begin(); _tagIndexPattern_itor != _tagIndexPattern.m_index_var.end(); _tagIndexPattern_itor++)
            {
                const UINT32& index = _tagIndexPattern_itor->first;
                const tagVarPattern& _tagVarPattern =  _tagIndexPattern_itor->second;
                auto _patternInfo = m_patternRuntimedatas.getDoeInstPatternData(doeInstSignaturestr, patternsig, index);
                if(_patternInfo.has_value())
                {
                    auto _patternInfo_val = _patternInfo.value();
                    rapidjson::Document doc_tmp;
                    QJsonObject2RapidJson(_patternInfo_val, doc_tmp);

                    for(auto _tagVarPattern_itor = _tagVarPattern.m_var_param.begin(); _tagVarPattern_itor != _tagVarPattern.m_var_param.end(); _tagVarPattern_itor++)
                    {
                        const QString& paramPath = _tagVarPattern_itor->first;;
                        QStringList paramPathlist = paramPath.split("/");
                        if(paramPathlist.size() >= 4)
                        {
                            const QString &title = paramPathlist.at(1);
                            auto indexval = paramPathlist.at(2);
                            int c = title.length() + indexval.length() + 2;

                            QString prevalname = paramPath.mid(0,c);

                            std::cout<<prevalname.toStdString()<<"/";
                            QString valname = paramPath.mid(c,paramPath.length() - c);

                            const std::vector<std::string> * pParams = _tagVarPattern_itor->second;
                            QStringList valnamelist = valname.split("/");
                            parseData(doc_tmp,valnamelist,pParams,1);
                        }
                    }
                    QJsonObject ret = RapidJson2QJsonObject(doc_tmp);
                    m_patternRuntimedatas.updateDoeInstPatternData(doeInstSignaturestr, patternsig, index, std::move(ret));
                }
            }
            //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            ///修改agentdata
            const tagAgentKeyPattern& _tagAgentKeyPattern = _agentruntimedataparamsMap_itor->second._agentdataparamsMap;
            for(auto _tagAgentKeyPattern_itor = _tagAgentKeyPattern.m_agentkey_var.begin(); _tagAgentKeyPattern_itor != _tagAgentKeyPattern.m_agentkey_var.end(); _tagAgentKeyPattern_itor++)
            {
                const QString& agentkey = _tagAgentKeyPattern_itor->first;
                const tagVarPattern& _tagVarPattern = _tagAgentKeyPattern_itor->second;
                //to do
                std::optional<std::string> agentdatajsonstr = m_patternRuntimedatas.getAgentDataStr(agentkey);
                if(agentdatajsonstr.has_value())
                {
                    rapidjson::Document doc_tmp;
                    doc_tmp.Parse(agentdatajsonstr.value().c_str());
                    for(auto _tagVarPattern_itor = _tagVarPattern.m_var_param.begin(); _tagVarPattern_itor != _tagVarPattern.m_var_param.end(); _tagVarPattern_itor++)
                    {
                        std::cout<<"/";
                        const QString& valname = _tagVarPattern_itor->first;
                        const std::vector<std::string> * pParams = _tagVarPattern_itor->second;
                        QStringList valnamelist = valname.split("/");
                        parseData(doc_tmp,valnamelist,pParams,1);
                    }
                    QJsonObject ret = RapidJson2QJsonObject(doc_tmp);
                    //to do
                    m_patternRuntimedatas.updateDoeInstAgentData(doeInstSignaturestr, patternsig, agentkey, std::move(ret));
                }
            }
            //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        }
    }
    m_patternRuntimedatas.update_using_pattern_data();


    {
        if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
        {
            QJsonObject jsonobj;
            jsonobj.insert("infotype","gaeactorhub_doe");
            jsonobj.insert("doeconfigsig",QString::fromStdString(m_doeConfigSig));
            jsonobj.insert("doeinstsig",QString::fromStdString(m_doeInstSignature));
            QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);

            RedisManager::getInstance().set_hash(gaeacomm::ConnectionRedis::get_gaeactorhub_sets(), m_pGaeactorHubManager->get_redis_gaeactorhub_channel().toStdString(),val.toStdString());
            gaeactorcomm::GaeactorComm::getInstance().sendData(m_pGaeactorHubManager->publish_channel_gaeactorhub_sets_changed(), val.toStdString());
        }
    }
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////
    if(doc.HasMember("scenarioLifecycleCtrls") && doc["scenarioLifecycleCtrls"].IsObject())
    {
        auto &scenarioLifecycleCtrls = doc["scenarioLifecycleCtrls"];
        deal_ScenarioLifecycleCtrls(scenarioLifecycleCtrls);
    }
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////

    if(runningmode::RunningModeConfig::getInstance().get_USING_EXPERIMENT_AUTO_START())
    {
        deal_agent_experiment_start();
    }
}

void DriverPool::deal_agent_experimentconfig_start(const QJsonObject &obj, const std::string &jsonstr)
{
    QString doeConfigSig = obj.value("doeConfigSig").toString();
    QString doeInstSignature = obj.value("doeInstSignature").toString();
    QString operate = obj.value("operate").toString();

    if(!doeConfigSig.isEmpty() && !doeInstSignature.isEmpty())
    {
        m_patternRuntimedatas.update_using_pattern(doeConfigSig, doeInstSignature);
    }
    if(!runningmode::RunningModeConfig::getInstance().get_USING_EXPERIMENT_AUTO_START())
    {
        if(operate == "start")
        {
            if(!m_is_experiment_running.load())
            {
                deal_agent_experiment_start();
            }
        }
        else if(operate == "appendToRun")
        {
            deal_agent_experiment_append_to_run();
        }
    }
    else
    {
        if(operate == "appendToRun")
        {
            std::cout<<doeConfigSig.toStdString()<<" "<<doeInstSignature.toStdString()<<" "<<operate.toStdString()<<std::endl;
            deal_agent_experiment_append_to_run();
        }
    }
}

void DriverPool::deal_agent_doctrinesconfig(const QJsonObject &obj, const std::string &jsonstr)
{
    QWriteLocker locker(&m_doctrines_mutex);
    if(obj.contains("doctrines") && obj.value("doctrines").isArray())
    {
        auto doctrines = obj.value("doctrines").toArray();
        for(int i = 0; i < doctrines.size(); i++)
        {
            auto doctrinesobj = doctrines.at(i).toObject();
            if(doctrinesobj.contains("doctOwnerAgentId") && doctrinesobj["doctOwnerAgentId"].isString() &&
                doctrinesobj.contains("doctSignature") && doctrinesobj["doctSignature"].isString())
            {
                QString doctSignature = doctrinesobj["doctSignature"].toString();
                UINT64 doctOwnerAgentId = doctrinesobj["doctOwnerAgentId"].toString().toULongLong();

                auto _doctrineitems_itor = m_doctrines.m_doctrineitems.find(doctSignature);
                if(_doctrineitems_itor != m_doctrines.m_doctrineitems.end())
                {
                    _doctrineitems_itor->second.doctSignature = doctSignature;
                    _doctrineitems_itor->second.doctOwnerAgentId = doctOwnerAgentId;
                    _doctrineitems_itor->second.doctrinesobj = std::move(doctrinesobj);
                }
                else
                {
                    tagDdoctrinesItem _tagDdoctrines{doctSignature, doctOwnerAgentId, std::move(doctrinesobj)};
                    m_doctrines.m_doctrineitems.insert(std::make_pair(_tagDdoctrines.doctSignature, std::move(_tagDdoctrines)));
                }

                auto _agent_doctrines_itor = m_doctrines.m_agent_doctrines.find(doctOwnerAgentId);
                if(_agent_doctrines_itor != m_doctrines.m_agent_doctrines.end())
                {
                    std::vector<tagDdoctrines::tagDdoctrines_ptr> & plist = _agent_doctrines_itor->second;
                    tagDdoctrines::tagDdoctrines_ptr _tagDdoctrines_ptr{doctSignature, &m_doctrines.m_doctrineitems.at(doctSignature).doctrinesobj};
                    plist.push_back(std::move(_tagDdoctrines_ptr));
                }
                else
                {
                    std::vector<tagDdoctrines::tagDdoctrines_ptr> plist;
                    tagDdoctrines::tagDdoctrines_ptr _tagDdoctrines_ptr{doctSignature, &m_doctrines.m_doctrineitems.at(doctSignature).doctrinesobj};
                    plist.push_back(std::move(_tagDdoctrines_ptr));
                    m_doctrines.m_agent_doctrines.insert(std::make_pair(doctOwnerAgentId, std::move(plist)));
                }
            }
        }
    }
}

void DriverPool::deal_agent_formations(const QJsonObject &obj, const std::string &jsonstr)
{
    rapidjson::Document doc;
    doc.Parse(jsonstr.c_str());

    std::unordered_map<QString, iagnt::InstagentFormationsPool::tagFormationsItem> _formations;

    ////////////////////////////////////////////////////////////////////////////////////////////////////////////
    if(doc.HasMember("formations") && doc["formations"].IsArray())
    {
        const rapidjson::Value&  formations = doc["formations"];
        for (rapidjson::SizeType i = 0; i < formations.Size(); i++)
        {
            if(!formations[i].HasMember("formationSig") || !formations[i]["formationSig"].IsString() ||
                !formations[i].HasMember("formationCode") || !formations[i]["formationCode"].IsString()||
                !formations[i].HasMember("formationName") || !formations[i]["formationName"].IsString()||
                !formations[i].HasMember("formationNameI18n") || !formations[i]["formationNameI18n"].IsString()||
                !formations[i].HasMember("formationPattern") || (!formations[i]["formationPattern"].IsDouble() && !formations[i]["formationPattern"].IsInt())||
                !formations[i].HasMember("formationPatternParams") || !formations[i]["formationPatternParams"].IsString()||
                !formations[i].HasMember("formationMembers") || !formations[i]["formationMembers"].IsArray())
            {
                continue;
            }

            iagnt::InstagentFormationsPool::tagFormationsItem _tagFormationsItem;

            _tagFormationsItem.m_info.m_formationSig = QString::fromStdString(formations[i]["formationSig"].GetString());
            _tagFormationsItem.m_info.m_formationCode = QString::fromStdString(formations[i]["formationCode"].GetString());
            _tagFormationsItem.m_info.m_formationName = QString::fromStdString(formations[i]["formationName"].GetString());
            _tagFormationsItem.m_info.m_formationNameI18n = QString::fromStdString(formations[i]["formationNameI18n"].GetString());
            _tagFormationsItem.m_info.m_formationPattern = formations[i]["formationPattern"].GetInt();
            _tagFormationsItem.m_info.m_formationPatternParams = QString::fromStdString(formations[i]["formationPatternParams"].GetString());

            const rapidjson::Value&  formationMembers = formations[i]["formationMembers"];
            for (rapidjson::SizeType j = 0; j < formationMembers.Size(); j++)
            {
                if(!formationMembers[j].HasMember("agentId") || !formationMembers[j]["agentId"].IsString() ||
                    !formationMembers[j].HasMember("agentOffsetx") || (!formationMembers[j]["agentOffsetx"].IsDouble() && !formationMembers[j]["agentOffsetx"].IsInt())||
                    !formationMembers[j].HasMember("agentOffsety") || (!formationMembers[j]["agentOffsety"].IsDouble() && !formationMembers[j]["agentOffsety"].IsInt())||
                    !formationMembers[j].HasMember("agentOffsetz") || (!formationMembers[j]["agentOffsetz"].IsDouble() && !formationMembers[j]["agentOffsetz"].IsInt())||
                    !formationMembers[j].HasMember("isMainRoot") || !formationMembers[j]["isMainRoot"].IsBool()||
                    !formationMembers[j].HasMember("memberLevelPath") || !formationMembers[j]["memberLevelPath"].IsString()||
                    !formationMembers[j].HasMember("memberIndex") || !formationMembers[j]["memberIndex"].IsInt())
                {
                    continue;
                }
                iagnt::InstagentFormationsPool::tagFormationMemberInfo _tagFormationMembers;
                _tagFormationMembers.agentId = QString::fromStdString(formationMembers[j]["agentId"].GetString()).toULongLong();
                _tagFormationMembers.agentOffsetx = formationMembers[j]["agentOffsetx"].GetDouble();
                _tagFormationMembers.agentOffsety = formationMembers[j]["agentOffsety"].GetDouble();
                _tagFormationMembers.agentOffsetz = formationMembers[j]["agentOffsetz"].GetDouble();
                _tagFormationMembers.isMainRoot = formationMembers[j]["isMainRoot"].GetBool();
                _tagFormationMembers.memberLevelPath = QString::fromStdString(formationMembers[j]["memberLevelPath"].GetString());
                _tagFormationMembers.memberIndex = formationMembers[j]["memberIndex"].GetInt();
                _tagFormationsItem.m_formationMembers.insert(std::make_pair(_tagFormationMembers.agentId, std::move(_tagFormationMembers)));

            }
            _formations.insert(std::make_pair(_tagFormationsItem.m_info.m_formationSig, std::move(_tagFormationsItem)));
        }
    }

    iagnt::InstagentFormationsPool::instance().init(std::move(_formations));
}

void DriverPool::deal_timelines_info(const patternDataInfo& ptr_patternInfo)
{
    iagnt::InstagentAxnsKeys cc;
    TIMESTAMP_TYPE curtimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();

    TIMESTAMP_TYPE mintimestamp = ULLONG_MAX;
    if(ptr_patternInfo.timelines.empty())
    {
        tagTimelineitem timelineitem;

        iagnt::InstagentKeys c;
        auto _patternAgents_itor = ptr_patternInfo.patternAgents.begin();
        while (_patternAgents_itor != ptr_patternInfo.patternAgents.end())
        {
            const auto &agentId = _patternAgents_itor->first;
            const auto& patternAgentsitemobj = ptr_patternInfo.m_list_patternAgents[_patternAgents_itor->second.m_patternIndex];
            auto agentkey = patternAgentsitemobj.value(c.key_agentKey).toString();

            UINT64 eventid = gng::GengineCommon::generate_random_positive_uint64();
            UINT64 timeEventAgentId = agentId;
            tagTimelineitem::tagEventAgent item = tagTimelineitem::tagEventAgent{eventid, timeEventAgentId, ptr_patternInfo.patterndatasig, curtimestamp, 10};
            timelineitem.eventidlist.push_back(item);

            TIMESTAMP_TYPE exectime = curtimestamp+item.iTimeout;

            eventutils::tagEventInfo eventinfo;
            eventinfo.e_update_type = eventutils::E_EVENT_UPDATE_TYPE_ONCE;
            eventinfo.m_eventId = gng::GengineCommon::generate_random_positive_uint64();
            eventinfo.timeout = item.iTimeout;
            eventinfo.bEnableAdjustSpeed = true;
            eventinfo.repeattimes = 0;
            eventinfo.peventpayload.m_itime = exectime;
            eventinfo.peventpayload.m_eventtype = E_EVENT_TYPE_ID_RUNTIME;
#if 0
            tagTimelineitem::tagEventAgent* pitem = &timelineitem.eventidlist.back();

            eventparam::event_param_ptr_obj *pptr_obj = new eventparam::event_param_ptr_obj(pitem);
            if(pptr_obj)
            {
                eventinfo.peventpayload.append_event_param_ptr(pptr_obj, true);
            }
#else
            eventparam::event_param_tirgger_runtime *ptirgger_runtimej = new eventparam::event_param_tirgger_runtime(item.eventid,
                                                                                                                     item.agentid,
                                                                                                                     item.patternAgentsid,
                                                                                                                     item.timestampstart,
                                                                                                                     item.iTimeout);
            if(ptirgger_runtimej)
            {
                eventinfo.peventpayload.append_event_param_ptr(ptirgger_runtimej, true);
            }
#endif

            m_peventDriver->addevent_run(std::move(eventinfo));

            timelineitem.eventtimelineinfo.insert("timeEventAgentId",QString::number(timeEventAgentId));
            timelineitem.eventtimelineinfo.insert("timeEventAgentInfo",QJsonObject());

            QJsonArray timeEventsarray;
            QJsonObject timeEventsItem;

            timeEventsItem.insert("baseEventType","AbsoluteTimeOutEvent");
            timeEventsItem.insert("timeEventId",QString::number(item.eventid));
            timeEventsItem.insert("timeEventName","Task Auto");
            timeEventsItem.insert("timeEventStart",QString::number(exectime));
            timeEventsItem.insert("timeEventEnd",QString::number(exectime+(3600*24)*1000));

            timeEventsItem.insert("timeEventDependencies",QJsonArray());
            timeEventsItem.insert("timeEventPayloads",QJsonArray());
            timeEventsItem.insert("axnsTimeOut",QJsonArray());


            timeEventsarray.append(timeEventsItem);
            timelineitem.eventtimelineinfo.insert("timeEvents",timeEventsarray);

            mintimestamp =  exectime;

            auto itor = m_events.find(mintimestamp);
            if(itor != m_events.end())
            {
                std::unordered_map<UINT64, tagTimelineitem> &info = itor->second;
                auto itor2 = info.find(timeEventAgentId);
                if(itor2 != info.end())
                {
                    tagTimelineitem &dtoval = info[timeEventAgentId];
                    dtoval = std::move(timelineitem);
                }
                else
                {
                    info.insert(std::make_pair(timeEventAgentId, std::move(timelineitem)));
                }
            }
            else
            {
                std::unordered_map<UINT64, tagTimelineitem> info;
                info.insert(std::make_pair(timeEventAgentId, std::move(timelineitem)));
                m_events.insert(std::make_pair(mintimestamp, std::move(info)));
            }
            _patternAgents_itor++;
        }
    }
    else
    {
        auto _timelines_itor = ptr_patternInfo.timelines.begin();
        while (_timelines_itor != ptr_patternInfo.timelines.end())
        {
            if(_timelines_itor->second < 0 ||
                _timelines_itor->second > ptr_patternInfo.m_list_timelines.size())
            {
                LOG_PRINT_STR_EX("EVENT AGENT UN FIND");
                _timelines_itor++;
                continue;
            }

            const UINT64& timeEventAgentId = _timelines_itor->first;
            const auto& timelinesarrayItem = ptr_patternInfo.m_list_timelines[_timelines_itor->second];
            tagTimelineitem timelineitem;
            timelineitem.eventtimelineinfo = timelinesarrayItem;

            iagnt::InstagentKeys c;
            iagnt::InstagentAxnsKeys cc;
            if(ptr_patternInfo.patternAgents.find(timeEventAgentId) == ptr_patternInfo.patternAgents.end())
            {
                LOG_PRINT_STR_EX("EVENT AGENT UN FIND");
                _timelines_itor++;
                continue;
            }

            QJsonArray timeEvents = timelinesarrayItem.value("timeEvents").toArray();

            if(timeEvents.isEmpty())
            {
                UINT64 eventid = gng::GengineCommon::generate_random_positive_uint64();
                tagTimelineitem::tagEventAgent item = tagTimelineitem::tagEventAgent{eventid, timeEventAgentId, ptr_patternInfo.patterndatasig, curtimestamp, 10};
                timelineitem.eventidlist.push_back(item);

                TIMESTAMP_TYPE exectime = curtimestamp+item.iTimeout;

                eventutils::tagEventInfo eventinfo;
                eventinfo.e_update_type = eventutils::E_EVENT_UPDATE_TYPE_ONCE;
                eventinfo.m_eventId = gng::GengineCommon::generate_random_positive_uint64();
                eventinfo.timeout = item.iTimeout;
                eventinfo.bEnableAdjustSpeed = true;
                eventinfo.repeattimes = 0;
                eventinfo.peventpayload.m_itime = exectime;
                eventinfo.peventpayload.m_eventtype = E_EVENT_TYPE_ID_RUNTIME;
#if 0
                tagTimelineitem::tagEventAgent* pitem = &timelineitem.eventidlist.back();

                eventparam::event_param_ptr_obj *pptr_obj = new eventparam::event_param_ptr_obj(pitem);
                if(pptr_obj)
                {
                    eventinfo.peventpayload.append_event_param_ptr(pptr_obj, true);
                }
#else
                eventparam::event_param_tirgger_runtime *ptirgger_runtimej = new eventparam::event_param_tirgger_runtime(item.eventid,
                                                                                                                         item.agentid,
                                                                                                                         item.patternAgentsid,
                                                                                                                         item.timestampstart,
                                                                                                                         item.iTimeout);
                if(ptirgger_runtimej)
                {
                    eventinfo.peventpayload.append_event_param_ptr(ptirgger_runtimej, true);
                }
#endif

                m_peventDriver->addevent_run(std::move(eventinfo));
            }
            else
            {
                for(int j = 0; j < timeEvents.size(); j++)
                {
                    QJsonObject timeEventsItem = timeEvents.at(j).toObject();

                    QString baseEventType = timeEventsItem.value("baseEventType").toString();
                    UINT64 eventid = gng::GengineCommon::generate_random_positive_uint64();
                    if(timeEventsItem.contains("timeEventId") && timeEventsItem["timeEventId"].toString().split("_").size() == 2)
                    {
                        eventid = timeEventsItem["timeEventId"].toString().split("_").at(1).toULongLong();
                    }
                    TIMESTAMP_TYPE timestampstart = timeEventsItem.value("timeEventStart").toString().toULongLong();
                    TIMESTAMP_TYPE timestampend = timeEventsItem.value("timeEventEnd").toString().toULongLong();
                    INT64 iTimeoutdiff = 0;
                    TIMESTAMP_TYPE iTimeout = 0;


                    TIMESTAMP_TYPE exectime = 0;
                    tagTimelineitem::tagEventAgent item;
                    if(baseEventType == "AbsoluteTimeOutEvent")
                    {
                        item = tagTimelineitem::tagEventAgent{eventid, timeEventAgentId, ptr_patternInfo.patterndatasig, timestampstart, iTimeout};
                        exectime = timestampstart;
                        iTimeoutdiff = timestampstart - curtimestamp;
                        iTimeout = iTimeoutdiff;

                    }
                    else if(baseEventType == "GaeactorEvent")
                    {
                        item = tagTimelineitem::tagEventAgent{eventid, timeEventAgentId, ptr_patternInfo.patterndatasig, curtimestamp, iTimeout};
                        exectime = curtimestamp+ timestampstart;
                        iTimeoutdiff = timestampstart;
                        iTimeout = iTimeoutdiff;
                    }
                    if(exectime < mintimestamp)
                    {
                        mintimestamp = exectime;
                    }

                    timelineitem.eventidlist.push_back(item);

                    if(iTimeoutdiff < 0)
                    {
                        LOG_PRINT_STR_EX("EVENT TIME PASS "+ QString::number(iTimeoutdiff));
                    }
                    else
                    {
                        eventutils::tagEventInfo eventinfo;
                        eventinfo.e_update_type = eventutils::E_EVENT_UPDATE_TYPE_ONCE;
                        eventinfo.m_eventId = gng::GengineCommon::generate_random_positive_uint64();
                        eventinfo.timeout = item.iTimeout;
                        eventinfo.bEnableAdjustSpeed = true;
                        eventinfo.repeattimes = 0;
                        eventinfo.peventpayload.m_itime = exectime;
                        eventinfo.peventpayload.m_eventtype = E_EVENT_TYPE_ID_RUNTIME;
#if 0
                        tagTimelineitem::tagEventAgent* pitem = &timelineitem.eventidlist.back();
                        eventparam::event_param_ptr_obj *pptr_obj = new eventparam::event_param_ptr_obj(pitem);
                        if(pptr_obj)
                        {
                            eventinfo.peventpayload.append_event_param_ptr(pptr_obj, true);
                        }
#else
                        eventparam::event_param_tirgger_runtime *ptirgger_runtimej = new eventparam::event_param_tirgger_runtime(item.eventid,
                                                                                                                                 item.agentid,
                                                                                                                                 item.patternAgentsid,
                                                                                                                                 item.timestampstart,
                                                                                                                                 item.iTimeout);
                        if(ptirgger_runtimej)
                        {
                            eventinfo.peventpayload.append_event_param_ptr(ptirgger_runtimej, true);
                        }

#endif
                        m_peventDriver->addevent_run(std::move(eventinfo));
                    }
                }
            }
            auto itor = m_events.find(mintimestamp);
            if(itor != m_events.end())
            {
                std::unordered_map<UINT64, tagTimelineitem> &info = itor->second;
                auto itor2 = info.find(timeEventAgentId);
                if(itor2 != info.end())
                {
                    tagTimelineitem &dtoval = info[timeEventAgentId];
                    dtoval = std::move(timelineitem);
                }
                else
                {
                    info.insert(std::make_pair(timeEventAgentId, std::move(timelineitem)));
                }
            }
            else
            {
                std::unordered_map<UINT64, tagTimelineitem> info;
                info.insert(std::make_pair(timeEventAgentId, std::move(timelineitem)));
                m_events.insert(std::make_pair(mintimestamp, std::move(info)));
            }
            _timelines_itor++;
        }
    }
}


void DriverPool::deal_agent_runtimestyle_data_patterndatasig(const QString &patternsig, UINT64 agentid)
{
    if(m_p_patterncreateinstance_processor)
    {
        tagEventPatternCreateInstanceItem _tagEventPatternCreateInstanceItem{E_EVENT_PROCESS_TYPE_PATTERNCREATEINSTANCE,
                                                                             patternsig,
                                                                             std::move(agentid)};
        m_p_patterncreateinstance_processor->appendEvent(std::move(_tagEventPatternCreateInstanceItem));
    }
}

void DriverPool::deal_agent_runningspeed(const QJsonObject &obj)
{
    if(obj.contains("speed"))
    {
        double fspeed = obj.value("speed").toDouble();
        double speed = fspeed;
        setRunningspeed(speed);
    }
}
void DriverPool::deal_agent_process_ctrl(const QJsonObject &obj)
{
    if(obj.contains("ctrlparam") && obj["ctrlparam"].isString())
    {
        auto ctrlparam = obj.value("ctrlparam").toString();
        eventutils::E_RUNNING_STATUS_TYPE newRunning_status = eventutils::E_RUNNING_STATUS_TYPE_FREE;
        if(ctrlparam == "start")
        {
            newRunning_status = eventutils::E_RUNNING_STATUS_TYPE_START;
        }
        else if(ctrlparam == "pause")
        {
            newRunning_status = eventutils::E_RUNNING_STATUS_TYPE_PAUSE;

        }
        else if(ctrlparam == "resume")
        {
            newRunning_status = eventutils::E_RUNNING_STATUS_TYPE_RESUME;

        }
        else if(ctrlparam == "stop")
        {
            newRunning_status = eventutils::E_RUNNING_STATUS_TYPE_STOP;
        }

        if(newRunning_status != eventutils::E_RUNNING_STATUS_TYPE_FREE)
        {
            event_ctrl(newRunning_status);
        }
    }
}

void DriverPool::deal_agent_stepinterval_ctrl(const QJsonObject &obj)
{
    if(obj.contains("stepinterval"))
    {
        UINT64 step_interval = obj.value("stepinterval").toString().toULongLong();
        setRunningstepinterval(step_interval);
    }
}

void DriverPool::deal_agent_poicmd(const QJsonObject &obj)
{
    if(!obj.value("poiname").toString().isEmpty() && !obj.value("poicmd").toString().isEmpty())
    {
        QString poiname = obj["poiname"].toString();
        QString poicmd = obj["poicmd"].toString();


        if(poicmd == "takeoff")
        {
            AgentDataDriver *pAgentDataDriver =  dynamic_cast<AgentDataDriver*>(get_driver_by_agent_type(AgentDataDriver::E_AGENT_TYPE_SCENE));
            if(pAgentDataDriver)
            {
                auto iEntity_id= pAgentDataDriver->getPoiEventEntityId(poiname);
                if(iEntity_id != 0)
                {
                    auto agent = iagnt::InstagentPool::instance()->instagnt_or_null(iEntity_id);
                    if(agent)
                    {

                        std::cout <<"succeed ********************"<<poiname.toStdString()<< " exec takeoff cmd set "<< iEntity_id<<" speed to go on"<<"\n";
                        agent->set_speed(15.0f);
                        return;
                    }
                }
                else
                {
                    std::cout <<"succeed ********************"<<poiname.toStdString()<< " exec takeoff cmd but no entity"<<"\n";
                    return;
                }
            }
            else
            {
                std::cout <<"succeed ********************"<<poiname.toStdString()<< " exec takeoff cmd but no entity"<<"\n";
                return;
            }
        }
    }
    std::cout <<"failed ++++++++++++++++++  exec poi cmd "<<"\n";
}


void DriverPool::deal_action_ooda(iagnt::Instagent * agent, const iagnt::InstagentAxnScript * axn)
{
    EASY_FUNCTION(profiler::colors::DarkBrown)
    if(!agent || !axn)
    {
        return;
    }
    if(axn)
    {
        QString actionTypeOODA = axn->actionTypeOODA();
        if(actionTypeOODA.isEmpty())
        {
            return;
        }

        QString ooda_type;
        if(actionTypeOODA == "LifeEnd")
        {
            ooda_type = gaeacomm::ConnectionRedis::get_a_lifeend();
        }
        else if(actionTypeOODA == "Explode")
        {
            ooda_type = gaeacomm::ConnectionRedis::get_a_explode();
        }
        else if(actionTypeOODA == "Launch")
        {
            ooda_type = gaeacomm::ConnectionRedis::get_a_launch();
        }
        else if(actionTypeOODA == "Intercept")
        {
            ooda_type = gaeacomm::ConnectionRedis::get_a_intercept();
        }
        else if(actionTypeOODA == "Suppress")
        {
            ooda_type = gaeacomm::ConnectionRedis::get_a_suppress();
        }
        else if(actionTypeOODA == "Interfere")
        {
            ooda_type = gaeacomm::ConnectionRedis::get_a_interfere();
        }
        if(!ooda_type.isEmpty())
        {
            double cur_sim_timestamp = geactorhub::ConfigManager::getInstance().sim_timestamp();
            ////////////////////////////////////////////////////////////////////////////////////
            double src_lon;
            double src_lat;
            double src_hgt;
            int src_ref;
            agent->position(src_lon, src_lat, src_hgt, src_ref);
            double _speed = agent->speed();
            if (agent->mounting_parent() != nullptr)
            {
                _speed = agent->mounting_parent()->speed();
            }
            double _roll;
            double _pitch;
            double _azimuth;
            agent->attitude(_roll,
                            _pitch,
                            _azimuth);
            gaeacomm::LocationInformationBase location_{src_lon, src_lat, src_hgt, src_ref,
                                                        cur_sim_timestamp,
                                                        _speed,
                                                        _roll,
                                                        _pitch,
                                                        _azimuth,
                                                        true};
            QString targetfusionid_ = QString::number(agent->instagent_id());
            QString targetidstr;
            if(agent->varpool()->get_var_data_string("targetid",targetidstr) && targetidstr != "0")
            {
#ifdef USING_TRANS_BY_ECAL
                UINT64 fusion_id_ = 0;
                std::optional<UINT64> fusion_id = gaeacomm::GaeaComm::getInstance().conn_channel().get_iffcode_fusion_id(agent->iffcode().toStdString());

                if(fusion_id.has_value())
                {
                    fusion_id_ = fusion_id.value();
                }

                QString targetfusionid = gaeacomm::ConnectionRedis::get_tgtfsn_id_key(targetidstr.toULongLong(), fusion_id_);

                std::optional<gaeacomm::LocationInformationBase> location =  gaeacomm::GaeaComm::getInstance().conn_channel().get_target_handling_id_location(targetidstr.toULongLong(),fusion_id_);
                if(location.has_value())
                {
                    location_ = location.value();
                    targetfusionid_ = targetfusionid;
                }
#else
                QString fusion_id_str = "*";
                std::optional<std::string> fusion_id = gaeacomm::ConnectionRedis::get_iffcode_fusion_id(gaeacomm::ConnectionRedis::get_iffcode_head_key(agent->iffcode()));
                if(fusion_id.has_value())
                {
                    fusion_id_str = QString::fromStdString(fusion_id.value());
                }
                QString targetfusionid = gaeacomm::ConnectionRedis::get_tgtfsn_id_() + targetidstr + "_"+fusion_id_str;

                std::string val;
                if(RedisManager::getInstance().get_hash(targetfusionid.toStdString(), std::string(VALID_STR),val))
                {
                    if(val == VAL_VALID)
                    {
                        std::optional<gaeacomm::LocationInformationBase> location = gaeacomm::ConnectionGraph::get_handing_id_key_location(targetfusionid);
                        if(location.has_value())
                        {
                            location_ = location.value();
                            targetfusionid_ = targetfusionid;
                        }
                    }
                }
#endif
            }

            gaeacomm::ConnectionRedis::getInstance().update_ooda_content(QString::number(agent->instagent_id()),
                                                                         targetfusionid_,
                                                                         ooda_type,
                                                                         src_lon,
                                                                         src_lat,
                                                                         src_hgt,
                                                                         src_ref,
                                                                         cur_sim_timestamp,
                                                                         location_.rt_target_lon_,
                                                                         location_.rt_target_lat_,
                                                                         location_.rt_target_hgt_,
                                                                         location_.rt_target_ref_,
                                                                         location_.rt_target_sim_timestamp,
                                                                         false);
            LAVIC_GAEA841_TRACE_STREAM << "[GAEA-841][ooda_remove] driverpool_action_ooda_update"
                      << " agent=" << agent->instagent_id()
                      << " target=" << targetfusionid_.toStdString()
                      << " action=" << actionTypeOODA.toStdString()
                      << " type=" << ooda_type.toStdString()
                      << " sim=" << cur_sim_timestamp
                      << std::endl;


            auto update_ooda_type_status=[&agent](const QString& var_name){
                QString staus_name = var_name+"status";
                auto vardef = agent->vardefs()->vardef_or_null(staus_name);
                if (vardef)
                {
                    switch (vardef->varType()) {
                    case iagnt::AGENT_VARDEF_NUMBER:
                    {
                        double value = 1.0;
                        agent->varpool()->set_var_data<double>(staus_name, value);
                    } break;
                    case iagnt::AGENT_VARDEF_INTEGER:
                    {
                        int32_t value = 1;
                        agent->varpool()->set_var_data<int32_t>(staus_name, value);
                    } break;
                    case iagnt::AGENT_VARDEF_STRING:
                    {
                        QString value=var_name;
                        agent->varpool()->set_var_data<QString>(var_name, value);
                    } break;
                    default:
                        break;
                    }
                }
            };

            update_ooda_type_status(actionTypeOODA.toLower());

            //            qDebug()<<agent->instagent_id()<<"do action "<<axnKeyword <<" ooda_type "<<ooda_type<<" targetfusionid_ "<<targetfusionid_;
        }
    }
}

void DriverPool::deal_agent_action(const QJsonObject &obj)
{
    if(!obj.contains("agentId") || obj.value("agentId").toString().isEmpty())
    {
        std::cout <<"failed ++++++++++++++++++  deal agent action paramters error"<<"\n";
        return;
    }

    //        qDebug()<< "recv agent action++++++ "<<obj;
    UINT64 agentId = obj.value("agentId").toString().toULongLong();
    AgentDataDriver* pBaseDataDriver = dynamic_cast<AgentDataDriver*>(get_driver_by_agent_id(agentId));
    if(!pBaseDataDriver)
    {
        std::cerr <<"failed deal agent action++++++ unkown agent id "<<agentId<<"\n";
        return;
    }

    auto agent = pBaseDataDriver->get_agent();
    if(!agent)
    {
        std::cerr <<"failed deal agent action++++++ unkown agent id "<<agentId<<"\n";
        return;
    }

    bool action_handled = false;
    auto execute_script_action = [&](const QString &axnKeyword, const QJsonObject *axnVarsOBJ, bool skip_ooda_in_939_mode)->bool {
        if(axnKeyword.isEmpty())
        {
            return false;
        }

        auto pInstagentAxnScript = agent->axn_or_null(axnKeyword);
        if (!pInstagentAxnScript)
        {
            std::cerr << "ERROR: deal_agent_action failed - Action Script NOT FOUND for Keyword: "
                      << axnKeyword.toStdString() << " AgentID: " << agentId << "\n";
            return false;
        }

        if(axnVarsOBJ)
        {
            pInstagentAxnScript->update_variables(*axnVarsOBJ);
        }
        pInstagentAxnScript->reevaluate();
        append_debug_action_exec(agent->instagent_id(), pInstagentAxnScript);
        if(!skip_ooda_in_939_mode || !runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
        {
            deal_action_ooda(agent, pInstagentAxnScript);
        }
        return true;
    };

    QJsonArray parameters = obj.value("parameters").toArray();
    if(!parameters.isEmpty())
    {
        for(auto parametersitem:parameters)
        {
            auto parametersobj = parametersitem.toObject();
            auto axnKeyword = parametersobj.value("axnKeyword").toString();
            auto axnVars = parametersobj.value("axnVars").toArray();
            QJsonObject axnVarsOBJ;
            QJsonArray positionalAxnVars;
            auto pInstagentAxnScript = agent->axn_or_null(axnKeyword);
            auto append_positional_value = [&](const QJsonValue& value)
            {
                positionalAxnVars.append(value);
            };
            auto merge_axn_vars_object = [&](const QJsonObject& paraminfo)
            {
                for(auto paramkey : paraminfo.keys())
                {
                    axnVarsOBJ.insert(paramkey, paraminfo.value(paramkey));
                }
            };
            auto append_from_json_string = [&](const QString& raw)
            {
                const QString trimmed = raw.trimmed();
                if(trimmed.isEmpty())
                {
                    append_positional_value(raw);
                    return;
                }

                QJsonParseError parse_error;
                const QJsonDocument parsed = QJsonDocument::fromJson(trimmed.toUtf8(), &parse_error);
                if(parse_error.error == QJsonParseError::NoError)
                {
                    if(parsed.isObject())
                    {
                        merge_axn_vars_object(parsed.object());
                        return;
                    }
                    if(parsed.isArray())
                    {
                        const QJsonArray arr = parsed.array();
                        for(const auto& item : arr)
                        {
                            append_positional_value(item);
                        }
                        return;
                    }
                }

                append_positional_value(raw);
            };
            auto coerce_axn_var_value = [](const QJsonValue& value,
                                           const iagnt::AgentVardefType& varType)->QJsonValue
            {
                switch(varType)
                {
                case iagnt::AGENT_VARDEF_NUMBER:
                case iagnt::AGENT_VARDEF_INTEGER:
                {
                    if(value.isDouble())
                    {
                        return value;
                    }
                    if(value.isString())
                    {
                        bool ok = false;
                        const double parsed = value.toString().toDouble(&ok);
                        if(ok)
                        {
                            return parsed;
                        }
                    }
                }
                break;
                default:
                    break;
                }
                return value;
            };
            for(auto axnVarsitem :axnVars)
            {
                if(axnVarsitem.isObject())
                {
                    merge_axn_vars_object(axnVarsitem.toObject());
                }
                else if(axnVarsitem.isArray())
                {
                    const QJsonArray arr = axnVarsitem.toArray();
                    for(const auto& item : arr)
                    {
                        append_positional_value(item);
                    }
                }
                else if(axnVarsitem.isString())
                {
                    append_from_json_string(axnVarsitem.toString());
                }
                else
                {
                    append_positional_value(axnVarsitem);
                }
            }

            // Legacy frontend bundles only submitted visible fields.  The blue-side
            // launch action keeps Location hidden and expects it to be completed
            // from targetId, so executing it with an empty Location leaves the
            // script variable uninitialised and can crash libinstagent when
            // Agent._detach consumes it.  Complete that value from authoritative
            // runtime state, and reject the action if neither source is usable.
            auto json_number = [](const QJsonValue& value, double& parsed)->bool
            {
                bool ok = false;
                if(value.isDouble())
                {
                    parsed = value.toDouble();
                    ok = true;
                }
                else if(value.isString())
                {
                    parsed = value.toString().toDouble(&ok);
                }
                return ok && std::isfinite(parsed);
            };
            auto valid_location = [&json_number](const QJsonValue& value)->bool
            {
                if(!value.isArray())
                {
                    return false;
                }
                const QJsonArray location = value.toArray();
                if(location.size() != LOCATION_ELEMENT_SIZE)
                {
                    return false;
                }
                double lon = 0.0;
                double lat = 0.0;
                double hgt = 0.0;
                double ref = 0.0;
                double sim_timestamp = 0.0;
                return json_number(location.at(0), lon) && lon >= -180.0 && lon <= 180.0 &&
                       json_number(location.at(1), lat) && lat >= -90.0 && lat <= 90.0 &&
                       !(lon == 0.0 && lat == 0.0) &&
                       json_number(location.at(2), hgt) &&
                       json_number(location.at(3), ref) &&
                       json_number(location.at(4), sim_timestamp);
            };
            auto complete_launch_location = [&](QJsonObject& variables)->bool
            {
                if(axnKeyword != QStringLiteral("wTWpSCUl") || !pInstagentAxnScript)
                {
                    return true;
                }

                auto location_vardef = pInstagentAxnScript->vardefs()->vardef_or_null(QStringLiteral("Location"));
                if(!location_vardef || location_vardef->varType() != iagnt::AGENT_VARDEF_LOCATION)
                {
                    return true;
                }
                if(valid_location(variables.value(QStringLiteral("Location"))))
                {
                    return true;
                }

                const QJsonArray default_location = location_vardef->varDefaultRawRef();
                if(valid_location(default_location))
                {
                    variables.insert(QStringLiteral("Location"), default_location);
                    return true;
                }

                const QString target_id_text = variables.value(QStringLiteral("targetId")).toString().trimmed();
                bool target_id_ok = false;
                const UINT64 target_id = target_id_text.toULongLong(&target_id_ok);
                auto target_agent = target_id_ok
                    ? iagnt::InstagentPool::instance()->instagnt_or_null(target_id)
                    : nullptr;
                if(!target_agent)
                {
                    std::cerr << "ERROR: reject launch action - missing valid Location and runtime target"
                              << " AgentID: " << agentId
                              << " TargetID: " << target_id_text.toStdString() << "\n";
                    return false;
                }

                double lon = 0.0;
                double lat = 0.0;
                double hgt = 0.0;
                int ref = 0;
                target_agent->position(lon, lat, hgt, ref);
                const double sim_timestamp = geactorhub::ConfigManager::getInstance().sim_timestamp();
                QJsonArray runtime_location;
                runtime_location.append(QString::number(lon, 'g', 17));
                runtime_location.append(QString::number(lat, 'g', 17));
                runtime_location.append(QString::number(hgt, 'g', 17));
                runtime_location.append(QString::number(ref));
                runtime_location.append(QString::number(sim_timestamp, 'g', 17));
                if(!valid_location(runtime_location))
                {
                    std::cerr << "ERROR: reject launch action - target runtime Location is invalid"
                              << " AgentID: " << agentId
                              << " TargetID: " << target_id << "\n";
                    return false;
                }

                variables.insert(QStringLiteral("Location"), runtime_location);
                std::cout << "complete launch Location from runtime target"
                          << " AgentID: " << agentId
                          << " TargetID: " << target_id << "\n";
                return true;
            };

            if(pInstagentAxnScript && !positionalAxnVars.isEmpty())
            {
                const QStringList varKeywords = pInstagentAxnScript->vardefs()->varkeywords();
                const int count = std::min(positionalAxnVars.size(), varKeywords.size());
                for(int i = 0; i < count; ++i)
                {
                    const QString& varKeyword = varKeywords.at(i);
                    if(axnVarsOBJ.contains(varKeyword))
                    {
                        continue;
                    }
                    auto vardef = pInstagentAxnScript->vardefs()->vardef_or_null(varKeyword);
                    axnVarsOBJ.insert(varKeyword,
                                      vardef
                                          ? coerce_axn_var_value(positionalAxnVars.at(i), vardef->varType())
                                          : positionalAxnVars.at(i));
                }
            }
            if(!complete_launch_location(axnVarsOBJ))
            {
                continue;
            }
            action_handled = execute_script_action(axnKeyword, &axnVarsOBJ, false) || action_handled;
        }
    }
    else
    {
        iagnt::InstagentAxnsKeys c;
        const QString axnKeyword = obj.value(c.key_axnKeyword).toString();
        action_handled = execute_script_action(axnKeyword, nullptr, true);
        if(!action_handled)
        {
            action_handled = pBaseDataDriver->initAction(obj);
        }
    }

    if(!action_handled)
    {
        std::cerr <<"failed deal agent action++++++ action not handled "<<agentId<<"\n";
    }
}

void DriverPool::deal_agent_switchtrans(const QJsonObject &obj)
{
    if(obj.contains("agentId") && obj.value("agentId").isString() &&
        obj.contains("sensingmediamodsig") && obj.value("sensingmediamodsig").isString()&&
        obj.contains("transswitch") && obj.value("transswitch").isBool())
    {
        auto agentId = obj.value("agentId").toString().toULongLong();
        auto sensingmediamodsig = obj.value("sensingmediamodsig").toString().toULongLong();
        auto transswitch = obj.value("transswitch").toBool();
        QPair<UINT64,UINT64> pair = qMakePair(agentId, sensingmediamodsig);
        {
            std::stringstream ss;

            QWriteLocker locker(&m_agentsensingmedias_mutex);
            auto itor = m_agentsensingmedias.find(pair);
            if(itor != m_agentsensingmedias.end())
            {
                std::tuple<bool,std::map<INT32, bool>> &val = itor->second;
                std::get<0>(val) = transswitch;
                std::map<INT32, bool>& targetlist = std::get<1>(val);
                if(!transswitch)
                {
                    auto targetlist_itor = targetlist.begin();
                    while(targetlist_itor != targetlist.end())
                    {
                        targetlist_itor->second = false;
                        targetlist_itor++;
                    }
                }
                ss<<" agent info switch trans "<<agentId<<" "<<sensingmediamodsig<<" "<<transswitch<<" \n";
            }
            else
            {
                ss<<" agent info switch trans failed unfind"<<agentId<<" "<<sensingmediamodsig<<" "<<transswitch<<" \n";
            }
            TRACE_LOG_PRINT_EX2(ss);
            std::cout<<ss.str();
        }
    }
}

void DriverPool::deal_agent_selectranstarget(const QJsonObject &jsonobj)
{
    if(jsonobj.contains("agentId") && jsonobj.value("agentId").isString() &&
        jsonobj.contains("sensingmediamodsig") && jsonobj.value("sensingmediamodsig").isString()&&
        jsonobj.contains("selecttargetid"))
    {

        auto agentId = jsonobj.value("agentId").toString().toULongLong();
        auto sensingmediamodsig = jsonobj.value("sensingmediamodsig").toString().toULongLong();
        auto selecttargetid = jsonobj.value("selecttargetid").toInt();

        QPair<UINT64,UINT64> pair = qMakePair(agentId, sensingmediamodsig);
        {
            std::stringstream ss;
            QWriteLocker locker(&m_agentsensingmedias_mutex);
            auto itor = m_agentsensingmedias.find(pair);
            if(itor != m_agentsensingmedias.end())
            {
                std::tuple<bool,std::map<INT32, bool>> &val = itor->second;
                std::map<INT32, bool>& targetlist = std::get<1>(val);

                auto new_select_itor = std::find_if(targetlist.begin(),
                                                    targetlist.end(),[&](const std::map<INT32, bool>::value_type &vt)
                                                    {
                                                        return vt.first == selecttargetid;
                                                    });
                if(new_select_itor != targetlist.end() || (new_select_itor == targetlist.end() && selecttargetid == -1))
                {
                    //                    auto cur_select_itor = std::find_if(targetlist.begin(),
                    //                                                        targetlist.end(),[&](const std::map<INT32, bool>::value_type &vt)
                    //                                                        {
                    //                                                            return vt.second;
                    //                                                        });
                    //                    if(cur_select_itor != targetlist.end())
                    //                    {
                    //                        cur_select_itor->second = false;
                    //                    }

                    //                    new_select_itor->second = true;
                    send_custom_cmd_process_by_ecal("select_target_id","sensorclusterservice", aos::AosKernelCommon::json_object_to_string(jsonobj));

                    ss<<" agent info selectranstarget succeed"<<agentId<<" "<<sensingmediamodsig<<" "<<selecttargetid<<" \n";
                }
                else
                {
                    ss<<" agent info selectranstarget targetid failed unfind"<<agentId<<" "<<sensingmediamodsig<<" "<<selecttargetid<<" \n";
                }
            }
            else
            {
                ss<<" agent info selectranstarget failed unfind"<<agentId<<" "<<sensingmediamodsig<<" "<<selecttargetid<<" \n";
            }
            TRACE_LOG_PRINT_EX2(ss);
            std::cout<<ss.str();
        }
    }
}

void DriverPool::deal_ScenarioLifecycleCtrls(const rapidjson::Value &scenarioLifecycleCtrls)
{
    auto parseCriterion=[](const rapidjson::Value &CriterionsExpr,
                             const rapidjson::Value &CriterionsSummary,
                             std::vector<tagCriterions::tagCriterionsExpr> & _enteringcriterionsExpr,
                             tagCriterions::tagCriterionsSummary &_enteringcriterionsSummary,
                             std::unordered_map<QString, tagCriterions::tagAgentsCriterionsListExpr> &agent_criterions,
                             std::unordered_map<QString, tagCriterions::tagCriterionsAgentsExpr> &_criterions_agent)
    {
        _enteringcriterionsSummary.m_criterionSummaryExpr = CriterionsSummary["criterionSummaryExpr"].GetString();

        _enteringcriterionsExpr.resize(CriterionsExpr.Size());
        for (rapidjson::SizeType i = 0; i < CriterionsExpr.Size(); i++)
        {
            if(CriterionsExpr[i].HasMember("criterionKeyword") && CriterionsExpr[i]["criterionKeyword"].IsString() &&
                CriterionsExpr[i].HasMember("criterionAgentId") && CriterionsExpr[i]["criterionAgentId"].IsString() &&
                CriterionsExpr[i].HasMember("criterionAgentLabel") && CriterionsExpr[i]["criterionAgentLabel"].IsString() &&
                CriterionsExpr[i].HasMember("criterionAgentFileters") && CriterionsExpr[i]["criterionAgentFileters"].IsString() &&
                CriterionsExpr[i].HasMember("criterionType") && CriterionsExpr[i]["criterionType"].IsString() &&
                CriterionsExpr[i].HasMember("criterionVariables") && CriterionsExpr[i]["criterionVariables"].IsArray() &&
                CriterionsExpr[i].HasMember("criterionExpr") && CriterionsExpr[i]["criterionExpr"].IsString())
            {
                _enteringcriterionsExpr[i].m_criterionKeyword = CriterionsExpr[i]["criterionKeyword"].GetString();
                _enteringcriterionsExpr[i].m_criterionAgentId = CriterionsExpr[i]["criterionAgentId"].GetString();
                _enteringcriterionsExpr[i].m_criterionAgentLabel = CriterionsExpr[i]["criterionAgentLabel"].GetString();
                _enteringcriterionsExpr[i].m_criterionAgentFileters = CriterionsExpr[i]["criterionAgentFileters"].GetString();
                _enteringcriterionsExpr[i].m_criterionType = CriterionsExpr[i]["criterionType"].GetString();

                const rapidjson::Value&  criterionVariables = CriterionsExpr[i]["criterionVariables"];
                for (rapidjson::SizeType j = 0; j < criterionVariables.Size(); j++)
                {
                    _enteringcriterionsExpr[i].m_criterionVariables.push_back(criterionVariables[j].GetString());
                }
                _enteringcriterionsExpr[i].m_criterionExpr = CriterionsExpr[i]["criterionExpr"].GetString();
                _enteringcriterionsExpr[i].bValid = true;
                QString criterionsAgentKeyWord = "Agent_*";
                if(_enteringcriterionsExpr[i].m_criterionAgentFileters.isEmpty() ||
                    _enteringcriterionsExpr[i].m_criterionAgentFileters == "Agent_*")
                {
                    //所有agentid
                    criterionsAgentKeyWord = "Agent_*";
                }
                else if(_enteringcriterionsExpr[i].m_criterionAgentFileters == "AgentId_Target")
                {
                    //指定agentid匹配的agent
                    criterionsAgentKeyWord = "AgentId_Target_"+_enteringcriterionsExpr[i].m_criterionAgentId;
                }
                else if(_enteringcriterionsExpr[i].m_criterionAgentFileters == "AgentLabel_Target")
                {
                    //指定agentlabel匹配的所有agent
                    criterionsAgentKeyWord = "AgentLabel_Target_"+_enteringcriterionsExpr[i].m_criterionAgentLabel;
                }


                auto agent_criterions_itor = agent_criterions.find(criterionsAgentKeyWord);
                if(agent_criterions_itor == agent_criterions.end())
                {
                    tagCriterions::tagAgentsCriterionsListExpr _tagAgentsCriterionsListExpr;
                    _tagAgentsCriterionsListExpr.criterionsExprsList.push_back(&_enteringcriterionsExpr[i]);
                    agent_criterions.insert(std::make_pair(criterionsAgentKeyWord, std::move(_tagAgentsCriterionsListExpr)));
                }
                else
                {
                    std::list<tagCriterions::tagCriterionsExpr* > &_tagCriterionsExprlist = agent_criterions_itor->second.criterionsExprsList;
                    _tagCriterionsExprlist.push_back(&_enteringcriterionsExpr[i]);
                }

                auto _criterions_agent_itor = _criterions_agent.find(_enteringcriterionsExpr[i].m_criterionKeyword);
                if(_criterions_agent_itor == _criterions_agent.end())
                {
                    tagCriterions::tagCriterionsAgentsExpr _tagCriterionsAgentsExpr;
                    _tagCriterionsAgentsExpr.criterionsExpr = &_enteringcriterionsExpr[i];
                    _criterions_agent.insert(std::make_pair(_enteringcriterionsExpr[i].m_criterionKeyword, std::move(_tagCriterionsAgentsExpr)));
                }
                else
                {
                    tagCriterions::tagCriterionsAgentsExpr &_tagCriterionsAgentsExpr = _criterions_agent_itor->second;
                    _tagCriterionsAgentsExpr.criterionsExpr = &_enteringcriterionsExpr[i];
                }
            }
            else
            {
                _enteringcriterionsExpr[i].bValid = false;
            }
        }
    };

    if(scenarioLifecycleCtrls.HasMember("sostepSig") && scenarioLifecycleCtrls["sostepSig"].IsString() &&
        scenarioLifecycleCtrls.HasMember("criterions") && scenarioLifecycleCtrls["criterions"].IsObject())
    {
        m_ScenarioLifecycleCtrls.m_sostepSig = scenarioLifecycleCtrls["sostepSig"].GetString();
        auto &criterions = scenarioLifecycleCtrls["criterions"];

        if(criterions.HasMember("enteringCriterions") && criterions["enteringCriterions"].IsArray() &&
            criterions.HasMember("enteringCriterionsSummary") && criterions["enteringCriterionsSummary"].IsObject() &&
            criterions["enteringCriterionsSummary"].HasMember("criterionSummaryExpr") && criterions["enteringCriterionsSummary"]["criterionSummaryExpr"].IsString() &&
            criterions.HasMember("exitingCriterions") && criterions["exitingCriterions"].IsArray() &&
            criterions.HasMember("exitingCriterionsSummary") && criterions["exitingCriterionsSummary"].IsObject() &&
            criterions["exitingCriterionsSummary"].HasMember("criterionSummaryExpr") && criterions["exitingCriterionsSummary"]["criterionSummaryExpr"].IsString())
        {
            parseCriterion(criterions["enteringCriterions"],
                           criterions["enteringCriterionsSummary"],
                           m_ScenarioLifecycleCtrls.m_criterions.m_enteringcriterionsExpr,
                           m_ScenarioLifecycleCtrls.m_criterions.m_enteringcriterionsSummary,
                           m_ScenarioLifecycleCtrls.m_criterions.m_agent_enteringcriterions,
                           m_ScenarioLifecycleCtrls.m_criterions.m_enteringcriterions_agent);


            parseCriterion(criterions["exitingCriterions"],
                           criterions["exitingCriterionsSummary"],
                           m_ScenarioLifecycleCtrls.m_criterions.m_exitingcriterionsExpr,
                           m_ScenarioLifecycleCtrls.m_criterions.m_exitingcriterionsSummary,
                           m_ScenarioLifecycleCtrls.m_criterions.m_agent_exitingcriterions,
                           m_ScenarioLifecycleCtrls.m_criterions.m_exitingcriterions_agent);
        }
    }
}

void DriverPool::slot_comm_sent_string_params(const QString& agentIdSnd,
                                              const QString& agentIdRcv,
                                              const QString& topic,
                                              const QString& subtopic,
                                              const QString& params)
{
    //std::cout<<"comm send recv string id "<<agentIdSnd.toStdString()<<" "<<agentIdRcv.toStdString()<<" subtopic "<< subtopic.toStdString() <<" val "<< params.toStdString()<<"\n";
    BaseDataDriver* pBaseDataDriver = get_driver_by_agent_idstr(agentIdRcv);
    if(pBaseDataDriver)
    {
        if ("actions" == topic)
        {
            //必须按照触发执行动作的先后顺序执行
            if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
            {
                AgentDataDriver *pAgentDataDriver = dynamic_cast<AgentDataDriver*>(pBaseDataDriver);
                auto agent = pAgentDataDriver->get_agent();
                if(agent)
                {
                    auto axn = agent->axn_or_null(subtopic);
                    if (axn && !axn->bExcute())
                    {
                        eventparam::event_param_action_call _actionparam;
                        _actionparam.m_agentid = pAgentDataDriver->id();
                        _actionparam.m_actionscriptid = axn->script_id();
                        _actionparam.m_actionkeyword = subtopic;
                        _actionparam.m_pInstagentAxnScript = axn;

                        if(m_p_action_event_processor)
                        {
                            tagEventProcessItem eventdata;
                            eventdata.m_process_type = E_EVENT_PROCESS_TYPE_ACTION;
                            eventdata.m_actionparam = _actionparam;

                            // actions
                            //                                std::cout<<"trigger +++++++++  do action "<<pAgentDataDriver->id()<<" "<<agentIdRcv.toULongLong()<<" "<<subtopic.toStdString()<<"\n";
                            m_p_action_event_processor->appendEvent(std::move(eventdata));
                        }
                    }
                }
                //do_action(subtopic);
            }
            else
            {
                pBaseDataDriver->slot_comm_sent_string_params(agentIdSnd,
                                                              agentIdRcv,
                                                              topic,
                                                              subtopic,
                                                              params);
            }
        }
        else
        {
            pBaseDataDriver->slot_comm_sent_string_params(agentIdSnd,
                                                          agentIdRcv,
                                                          topic,
                                                          subtopic,
                                                          params);
        }
    }
}

void DriverPool::slot_comm_sent_double_params(const QString& agentIdSnd,
                                              const QString& agentIdRcv,
                                              const QString& topic,
                                              const QString& subtopic,
                                              const double& params)
{
    BaseDataDriver* pBaseDataDriver = get_driver_by_agent_idstr(agentIdRcv);
    if(pBaseDataDriver)
    {
        pBaseDataDriver->slot_comm_sent_double_params(agentIdSnd,
                                                      agentIdRcv,
                                                      topic,
                                                      subtopic,
                                                      params);
    }
}


void DriverPool::slot_comm_sent_position_params(const QString& agentIdSnd,
                                                const QString& agentIdRcv,
                                                const QString& topic,
                                                const QString& subtopic,
                                                const double& x,
                                                const double& y,
                                                const double& z,
                                                const double& sim_timestamp)
{
    BaseDataDriver* pBaseDataDriver = get_driver_by_agent_idstr(agentIdRcv);
    if(pBaseDataDriver)
    {
        pBaseDataDriver->slot_comm_sent_position_params(agentIdSnd,
                                                        agentIdRcv,
                                                        topic,
                                                        subtopic,
                                                        x,
                                                        y,
                                                        z,
                                                        sim_timestamp);
    }
}


void DriverPool::slot_comm_sent_location_params(const QString& agentIdSnd,
                                                const QString& agentIdRcv,
                                                const QString& topic,
                                                const QString& subtopic,
                                                const double& lon,
                                                const double& lat,
                                                const double& hgt,
                                                const int& ref,
                                                const double& sim_timestamp)
{
    BaseDataDriver* pBaseDataDriver = get_driver_by_agent_idstr(agentIdRcv);
    if(pBaseDataDriver)
    {
        pBaseDataDriver->slot_comm_sent_location_params(agentIdSnd,
                                                        agentIdRcv,
                                                        topic,
                                                        subtopic,
                                                        lon,
                                                        lat,
                                                        hgt,
                                                        ref,
                                                        sim_timestamp);
    }
}

void DriverPool::slot_comm_stack_sent_frame_params(const QString &agentIdSnd,
                                                   const QString &agentIdRcv,
                                                   const QString &cmmstkUsage,
                                                   const QString &engineKeyedName,
                                                   const QString &frameHexTxt,
                                                   const uint64_t &i_frame_timestamp,
                                                   const float &ber,
                                                   const float &fer)
{

    tagEventCommStackSendFrameItem _tagEventCommStackSendFrameItem{E_EVENT_PROCESS_TYPE_COMMSTACKSENDFRAME,
                                                                   agentIdSnd,
                                                                   agentIdRcv,
                                                                   cmmstkUsage,
                                                                   engineKeyedName,
                                                                   frameHexTxt,
                                                                   i_frame_timestamp,
                                                                   ber,
                                                                   fer};

#ifdef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    deal_commstacksendframe_event_callback(_tagEventCommStackSendFrameItem);
#else
    if(m_p_commstacksendframe_processor)
    {
        m_p_commstacksendframe_processor->appendEvent(std::move(_tagEventCommStackSendFrameItem));
    }
#endif
}

void DriverPool::set_comm_stack_sent_frame(const msg::CommStackFrameElement::msg_CommStackFrameElement_Array *pdata)
{
#ifdef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    commclusterservice::CommClusterServiceManagerInterface::getInstance().deal_receive_protobuf_data_callback(COMM_CHANNEL_INFO(),pdata);
#endif
}

void DriverPool::deal_targetinfo_remove_callback(const gaeacomm::TargetInformationBase_ex& targetinfo)
{
    if(targetinfo.bvalid_)
    {
        return;
    }

    AgentDataDriver* pAgentDriver = dynamic_cast<AgentDataDriver*>(get_driver_by_agent_id(targetinfo.target_index_));
    if(!pAgentDriver)
    {
        append_lavic_ooda_chain_log(QStringLiteral("targetinfo_remove_echo_bridge_skip"),
                                    QStringLiteral("reason=no_target_driver target=%1 bid=%2 modsig=%3 sensor_core=%4 fusion_hash=%5 iff=%6")
                                        .arg(targetinfo.target_index_)
                                        .arg(targetinfo.agent_bid)
                                        .arg(targetinfo.sensor_modsig_id_)
                                        .arg(targetinfo.sensor_core_id_)
                                        .arg(targetinfo.handling_agnt_ids_hash_key)
                                        .arg(QString::fromStdString(targetinfo.iffcode)));
        return;
    }

    append_lavic_ooda_chain_log(QStringLiteral("targetinfo_remove_echo_bridge"),
                                QStringLiteral("target=%1 bid=%2 modsig=%3 sensor_core=%4 fusion_hash=%5 driver_id=%6")
                                    .arg(targetinfo.target_index_)
                                    .arg(targetinfo.agent_bid)
                                    .arg(targetinfo.sensor_modsig_id_)
                                    .arg(targetinfo.sensor_core_id_)
                                    .arg(targetinfo.handling_agnt_ids_hash_key)
                                    .arg(pAgentDriver->id()));
    const bool emitted = pAgentDriver->generate_echo_event_remove_for_targetinfo(targetinfo.sensor_modsig_id_,
                                                                                 targetinfo.agent_bid,
                                                                                 targetinfo.handling_agnt_ids_hash_key);
    append_lavic_ooda_chain_log(QStringLiteral("targetinfo_remove_echo_bridge_result"),
                                QStringLiteral("target=%1 bid=%2 modsig=%3 sensor_core=%4 fusion_hash=%5 emitted=%6")
                                    .arg(targetinfo.target_index_)
                                    .arg(targetinfo.agent_bid)
                                    .arg(targetinfo.sensor_modsig_id_)
                                    .arg(targetinfo.sensor_core_id_)
                                    .arg(targetinfo.handling_agnt_ids_hash_key)
                                    .arg(emitted ? 1 : 0));
}

void DriverPool::trigger_smd_update_by_ooda_callback(const UINT64 &agentaid, const UINT64 &agentbid,const BaseDataDriver::tagEventItem &eventItem)
{
    //    AgentDataDriver* pAgentDrivera = dynamic_cast<AgentDataDriver*>(get_driver_by_agent_id(agentaid));
    //    if(pAgentDrivera)
    //    {
    //        pAgentDrivera->deal_trigger_smd_update_by_ooda(eventItem);
    //    }

    AgentDataDriver* pAgentDriverb = dynamic_cast<AgentDataDriver*>(get_driver_by_agent_id(agentbid));
    if(should_trace_ooda_remove_smd_event(eventItem))
    {
        LAVIC_GAEA841_TRACE_STREAM << "[GAEA-841][ooda_remove] driverpool_trigger_smd_update"
                  << " agenta=" << agentaid
                  << " agentb=" << agentbid
                  << " hit_driver=" << (pAgentDriverb ? 1 : 0)
                  << " event_type=" << eventItem.m_eventType
                  << " usage=" << static_cast<int>(eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_usage)
                  << " sensor=" << eventItem.m_eventinfo.m_sensorid
                  << " entity=" << eventItem.m_eventinfo.m_entityid
                  << std::endl;
    }
    if(pAgentDriverb)
    {
        pAgentDriverb->deal_trigger_smd_update_by_ooda(eventItem);
    }

}


void DriverPool::removedataDriversMap(const QString &idstr)
{
    std::cerr << "WARNING: Removing Agent from DriverPool. ID: " << idstr.toStdString() << std::endl;
    QWriteLocker  _dataDriversMaplocker(&m_dataDriversMap_mutex);
    auto _dataDriversMap_itor = m_dataDriversMap.find(idstr);
    if(_dataDriversMap_itor != m_dataDriversMap.end())
    {
        m_dataDriversMap.erase(_dataDriversMap_itor);
    }
}

void DriverPool::removeagentruntimeDrivers(BaseDataDriver* pBaseDataDriver, const UINT64 &id)
{
    QWriteLocker locker(&m_agentruntimeDrivers_mutex);
    auto _agentruntimeDrivers_itor = std::find_if(m_agentruntimeDrivers.begin(),
                                                  m_agentruntimeDrivers.end(),[&](const std::unordered_map<QString, std::unordered_map<UINT64,BaseDataDriver*>>::value_type & vt){
                                                      auto &listdrivers = vt.second;
                                                      auto listdrivers_itor = listdrivers.find(id);
                                                      if(listdrivers_itor != listdrivers.end() && listdrivers_itor->second && listdrivers_itor->second->id() == id)
                                                      {
                                                          return true;
                                                      }
                                                      return false;
                                                  });
    if(_agentruntimeDrivers_itor != m_agentruntimeDrivers.end())
    {
        auto _BaseDataDriver_itor = _agentruntimeDrivers_itor->second.find(id);
        if(_BaseDataDriver_itor != _agentruntimeDrivers_itor->second.end() && _BaseDataDriver_itor->second && _BaseDataDriver_itor->second == pBaseDataDriver)
        {
            _agentruntimeDrivers_itor->second.erase(_BaseDataDriver_itor);
        }
    }
}

void DriverPool::appendRunningItemInfoSlot(const UINT64 &agentid, const UINT64 &id, const UINT64 &sensingmedia_modsig_id, const BaseDataDriver::E_ULID_TYPE &type, BaseDataDriver* pBaseDataDriver, bool bValid)
{
    {
        QWriteLocker locker(&m_runningitems_mutex);
        auto _runningitems_itor = m_runningitems.find(agentid);
        if(_runningitems_itor != m_runningitems.end())
        {
            auto agentrunningitem_itor = _runningitems_itor->second.find(id);
            if(agentrunningitem_itor != _runningitems_itor->second.end())
            {
                std::get<0>(agentrunningitem_itor->second) = type;
                std::get<1>(agentrunningitem_itor->second) = pBaseDataDriver;
                std::get<2>(agentrunningitem_itor->second) = bValid;
            }
            else
            {
                std::tuple<BaseDataDriver::E_ULID_TYPE, BaseDataDriver*, bool> val = std::make_tuple(type, pBaseDataDriver, bValid);
                _runningitems_itor->second.insert(std::make_pair(id, std::move(val)));
            }
        }
        else
        {
            std::tuple<BaseDataDriver::E_ULID_TYPE, BaseDataDriver*, bool> val = std::make_tuple(type, pBaseDataDriver, bValid);

            std::unordered_map<UINT64, std::tuple<BaseDataDriver::E_ULID_TYPE, BaseDataDriver*,bool>> agentrunningitem;
            agentrunningitem.insert(std::make_pair(id, std::move(val)));
            m_runningitems.insert(std::make_pair(agentid, std::move(agentrunningitem)));
        }
    }
}

void DriverPool::updateSensingmediaItemInfoSlot(const UINT64 &agentid, const UINT64 &sensingmediaid, ifldmd::InstSensingMedia *&smd,const QString& iffcode,const QStringList& _clusterCodes, bool bAppend)
{
    if(smd)
    {
        ifldmd::SensingMediaIdType smd_modsig_id = smd->modulation_sig();
        ifldmd::SensingMediaIdType smd_tmpl_modulation_sig_id = smd->tmpl_modulation_sig();

        bool bUpdate = false;
        QPair<UINT64,UINT64> pair = qMakePair(agentid, smd_modsig_id);
        {
            QWriteLocker locker(&m_agentsensingmedias_mutex);
            auto itor = m_agentsensingmedias.find(pair);
            if(itor == m_agentsensingmedias.end())
            {
                if(bAppend)
                {
                    std::stringstream ss;
                    ss<<"*************updateSensingmediaItemInfoSlot :"<<agentid<<" "<<smd_modsig_id<<"\n";
                    TRACE_LOG_PRINT_EX2(ss);
                    // std::cout<<ss.str();
                    std::tuple<bool,std::map<INT32, bool>> tuleval = std::make_tuple(false,std::map<INT32, bool>());
                    m_agentsensingmedias.insert(std::make_pair(pair, std::move(tuleval)));
                    bUpdate = true;
                }
            }
            else
            {
                if(!bAppend)
                {
                    m_agentsensingmedias.erase(itor);
                    bUpdate = true;
                }
            }
        }
        //回波感知域不处理
        if(bUpdate)
        {
            /////////////////////////////////////////////////////////////////////////////////////////////////////////////
            QJsonObject jsonobj;
            jsonobj.insert("infotype","sensingmedia_update");
            jsonobj.insert("operatetype",bAppend);
            jsonobj.insert("agentid",QString::number(agentid));
            jsonobj.insert("sensingmediaid",QString::number(sensingmediaid));
            jsonobj.insert("tmplmodsigid",QString::number(smd_tmpl_modulation_sig_id));
            jsonobj.insert("modsigid",QString::number(smd_modsig_id));
            if(bAppend)
            {
                QString sensorCorePlugin = smd->getSensorCorePlugin();
                if(sensorCorePlugin.isEmpty())
                {
                    sensorCorePlugin = "sensorcluster_direct";
                }

                QJsonObject sensorCorePluginSettings;
                auto sensorCorePluginSettingsstr = smd->getSensorCorePluginSettings();
                if(!sensorCorePluginSettingsstr.isEmpty())
                {
                    sensorCorePluginSettings = aos::AosKernelCommon::string_to_json_object(sensorCorePluginSettingsstr);
                }
                /////////////////////////////////////////////////////////////////////////////////////////////////////////////
                QString sensorFusionUnitPlugin = smd->fieldmedia()->sensorFusionUnitPlugin();
                if(sensorFusionUnitPlugin.isEmpty())
                {
                    sensorFusionUnitPlugin = "sensorfusionunit_simple_target_id_fusion";
                }

                QString sensorFusionUnitPluginSettingsstr = smd->fieldmedia()->sensorFusionUnitPluginSettings();
                QJsonObject sensorFusionUnitPluginSettings;
                if(!sensorFusionUnitPluginSettingsstr.isEmpty())
                {
                    sensorFusionUnitPluginSettings = aos::AosKernelCommon::string_to_json_object(sensorFusionUnitPluginSettingsstr);
                }
                /////////////////////////////////////////////////////////////////////////////////////////////////////////////

                QJsonArray clusterCodes;
                for(auto item:_clusterCodes)
                {
                    clusterCodes.append(item);
                }
                jsonobj.insert("usage",smd->usage_type());
                jsonobj.insert("sensorCorePlugin",sensorCorePlugin);
                jsonobj.insert("sensorCorePluginSettings",sensorCorePluginSettings);
                jsonobj.insert("sensorFusionUnitPlugin",sensorFusionUnitPlugin);
                jsonobj.insert("sensorFusionUnitPluginSettings",sensorFusionUnitPluginSettings);
                jsonobj.insert("iffcode",iffcode);
                jsonobj.insert("clusterCodes",clusterCodes);

            }
            jsonobj.insert("status","running");

            std::string modsiginfoval = aos::AosKernelCommon::json_object_to_string(jsonobj).toStdString();

            if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
            {
                auto sensingmedia_tmpmodsig_modsig_id = QString("%1_%2_%3").arg(QString::number(sensingmediaid)).arg(QString::number(smd_tmpl_modulation_sig_id)).arg(QString::number(smd_modsig_id));
                std::string sensingmedia_tmpmodsig_modsig_id_hashkey = sensingmedia_tmpmodsig_modsig_id.toStdString();
                ////////////////////////////////////////////////////////////////////////////////////////////////
                E_AGENT_CONTENT_TYPE agentdatatype_modsiginfo = E_AGENT_CONTENT_TYPE_MODSIGINFO_REMOVE;
                E_AGENT_CONTENT_TYPE agentdatatype_modsigfieldinfo = E_AGENT_CONTENT_TYPE_MODSIGINFO_REMOVE;
                std::string modsigfieldinfoval;
                if(bAppend)
                {
                    QJsonObject obj;
                    smd->to_tmpl_complete_json(obj);
                    modsigfieldinfoval = aos::AosKernelCommon::json_object_to_string(obj).toStdString();
                    agentdatatype_modsiginfo = E_AGENT_CONTENT_TYPE_MODSIGINFO_ADD;
                    agentdatatype_modsigfieldinfo = E_AGENT_CONTENT_TYPE_MODSIGFIELDINFO_ADD;
                }

                gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateAgent_content(agentid, agentdatatype_modsiginfo, sensingmedia_tmpmodsig_modsig_id_hashkey,modsiginfoval);
                gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateAgent_content(agentid, agentdatatype_modsigfieldinfo, sensingmedia_tmpmodsig_modsig_id_hashkey, modsigfieldinfoval);
                ////////////////////////////////////////////////////////////////////////////////////////////////
                ///                     std::cout<<" sensingmedia_update "<<sensingmedia_tmpmodsig_modsig_id<<"\n";

                if(m_pGaeactorHubManager && ifldmd::WAVE_PTY_USAGE_ECHOSENSE != smd->usage_type())
                {
#ifdef USING_COGNITIVECLUSTERSERVICE_EXPORT_LIB
                    //                    if(ifldmd::WAVE_PTY_USAGE_ECHOSENSE != sensingmedia_usage_type)
                    {
                        ::msg::ProcessTransInfo::msg_Agent_Sensing_Changed_array _agent_sensing_changed_sync_data;
                        *_agent_sensing_changed_sync_data.add_array_elements() = modsiginfoval;
                        _agent_sensing_changed_sync_data.mutable_publish_info()->set_publish_from_id(0);
                        _agent_sensing_changed_sync_data.mutable_publish_info()->set_time_stamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
                        _agent_sensing_changed_sync_data.mutable_publish_info()->set_sync_pack_index(1);
                        cognitiveclusterservice::CognitiveClusterServiceManagerInterface::getInstance().deal_agent_sensing_changed_data_callback(m_pGaeactorHubManager->publish_channel_agent_sensing_changed(), &_agent_sensing_changed_sync_data);
                    }
#endif
                    {
                        QWriteLocker _agent_sensing_changed_sync_data_mutex_mutex(&m_agent_sensing_changed_sync_data_mutex);
                        auto old_index = m_agent_sensing_changed_sync_data.publish_info().sync_pack_index();
                        *m_agent_sensing_changed_sync_data.add_array_elements() = std::move(modsiginfoval);
                        m_agent_sensing_changed_sync_data.mutable_publish_info()->set_publish_from_id(0);
                        m_agent_sensing_changed_sync_data.mutable_publish_info()->set_time_stamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
                        m_agent_sensing_changed_sync_data.mutable_publish_info()->set_sync_pack_index(old_index+1);

#ifdef USING_SENSORCLUSTERSERVICE_EXPORT_LIB
                        sensorclusterservice::SensorClusterServiceManagerInterface::getInstance().deal_agent_sensing_changed_data_callback(m_pGaeactorHubManager->publish_channel_agent_sensing_changed(), &m_agent_sensing_changed_sync_data);
                        if(0 != m_agent_sensing_changed_sync_data.array_elements_size())
                        {
                            m_agent_sensing_changed_sync_data.clear_array_elements();
                            //            std::cout<<" ---------------xxxxxx--------------clear ++ agent change idex "<<m_agent_sensing_changed_sync_data.sync_pack_index()<<" "<<m_agent_sensing_changed_sync_data.array_elements_size()<<"\n";
                        }
#endif
                    }
                }
            }
        }
    }
}



void DriverPool::removeRunningItemInfoSlot(const UINT64 &agentid, const UINT64 &id, const UINT64 &sensingmedia_modsig_id, const ifldmd::WAVE_PTY_USAGE_TYPE &sensingmedia_usage_type)
{
    {
        QWriteLocker locker(&m_runningitems_mutex);
        auto _runningitems_itor = m_runningitems.find(agentid);
        if(_runningitems_itor != m_runningitems.end())
        {
            auto agentrunningitem_itor = _runningitems_itor->second.find(id);
            if(agentrunningitem_itor != _runningitems_itor->second.end())
            {
                _runningitems_itor->second.erase(agentrunningitem_itor);
            }
            if(_runningitems_itor->second.empty())
            {
                m_runningitems.erase(_runningitems_itor);
            }
        }
    }

    {
        QWriteLocker _criterions_eventids_mutexlocker(&m_criterions_eventids_mutex);
        auto _criterions_eventids_itor = m_criterions_eventids.find(agentid);
        if(_criterions_eventids_itor != m_criterions_eventids.end())
        {
            m_peventDriver->stop_clearevent(_criterions_eventids_itor->second);
            m_criterions_eventids.erase(_criterions_eventids_itor);
        }
    }
}

UINT32 DriverPool::getRunningItemsNum()
{
    std::set<UINT64> iCount;
    QReadLocker locker(&m_runningitems_mutex);
    auto _runningitems_itor = m_runningitems.begin();
    while(_runningitems_itor != m_runningitems.end())
    {
        auto agentrunningitem_itor = _runningitems_itor->second.begin();
        while(agentrunningitem_itor != _runningitems_itor->second.end())
        {
            if((std::get<0>(agentrunningitem_itor->second) == BaseDataDriver::E_ULID_TYPE_AGENT ||
                 std::get<0>(agentrunningitem_itor->second) == BaseDataDriver::E_ULID_TYPE_SENSINGMEDIA) &&
                std::get<1>(agentrunningitem_itor->second) &&
                std::get<2>(agentrunningitem_itor->second))
            {
                iCount.insert(_runningitems_itor->first);
            }
            agentrunningitem_itor++;
        }
        _runningitems_itor++;
    }
    return iCount.size();
}

bool DriverPool::getRunningItemInfo(const UINT64 &agentid,\
                                    const TYPE_ULID& sensingmediaid,\
                                    BaseDataDriver::E_ULID_TYPE &type,\
                                    BaseDataDriver *&pBaseDataDriver,
                                    bool bFindSensor)
{
    QReadLocker locker(&m_runningitems_mutex);
    auto _runningitems_itor = m_runningitems.find(agentid);
    if(_runningitems_itor != m_runningitems.end())
    {
        const std::unordered_map<UINT64, std::tuple<BaseDataDriver::E_ULID_TYPE, BaseDataDriver*,bool>> &agentrunningitem = _runningitems_itor->second;
        if(bFindSensor)
        {
            //查找场相关信息
            auto agentrunningitem_itor = agentrunningitem.find(sensingmediaid);
            if(agentrunningitem_itor != agentrunningitem.end())
            {
                type = std::get<0>(agentrunningitem_itor->second);
                pBaseDataDriver = std::get<1>(agentrunningitem_itor->second);
                return true;
            }
            else
            {
                auto agentrunningitem_itor2 = agentrunningitem.find(agentid);
                if(agentrunningitem_itor2 != agentrunningitem.end())
                {
                    type = std::get<0>(agentrunningitem_itor2->second);
                    pBaseDataDriver = std::get<1>(agentrunningitem_itor2->second);
                    return true;
                }
            }
        }
        else
        {
            //查找到实体信息
            auto agentrunningitem_itor = agentrunningitem.find(agentid);
            if(agentrunningitem_itor != agentrunningitem.end())
            {
                type = std::get<0>(agentrunningitem_itor->second);
                pBaseDataDriver = std::get<1>(agentrunningitem_itor->second);
                return true;
            }

        }
    }
    return false;
}

bool DriverPool::isFriendlyDetectionEvent(const EVENT_INFO &eventinfo)
{
    const auto usage = eventinfo.m_sensorproprety.PARAM_wave_usage;
    if(usage != ifldmd::WAVE_PTY_USAGE_DETECTION &&
       usage != ifldmd::WAVE_PTY_USAGE_ECHOSENSE &&
       usage != ifldmd::WAVE_PTY_USAGE_EXPLOSION)
    {
        return false;
    }

    BaseDataDriver::E_ULID_TYPE sensor_type = BaseDataDriver::E_ULID_TYPE_AGENT;
    BaseDataDriver::E_ULID_TYPE entity_type = BaseDataDriver::E_ULID_TYPE_AGENT;
    BaseDataDriver* sensor_driver = nullptr;
    BaseDataDriver* entity_driver = nullptr;
    getRunningItemInfo(eventinfo.m_sensorid,
                       eventinfo.m_sensingmediaid,
                       sensor_type,
                       sensor_driver,
                       true);
    getRunningItemInfo(eventinfo.m_entityid,
                       eventinfo.m_sensingmediaid,
                       entity_type,
                       entity_driver,
                       false);

    UINT64 sensor_agent_id = eventinfo.m_sensorid;
    UINT64 entity_agent_id = eventinfo.m_entityid;
    QString sensor_iffcode;
    QString entity_iffcode;
    if(sensor_driver)
    {
        sensor_agent_id = sensor_driver->get_instagent_id();
        sensor_iffcode = sensor_driver->iffcode();
    }
    if(entity_driver)
    {
        entity_agent_id = entity_driver->get_instagent_id();
        entity_iffcode = entity_driver->iffcode();
    }
    if(sensor_agent_id == 0)
    {
        sensor_agent_id = eventinfo.m_sensorid;
    }
    if(entity_agent_id == 0)
    {
        entity_agent_id = eventinfo.m_entityid;
    }

    if(auto* sensor_agent = iagnt::InstagentPool::instance()->instagnt_or_null(sensor_agent_id))
    {
        sensor_iffcode = sensor_agent->iffcode();
    }
    if(auto* entity_agent = iagnt::InstagentPool::instance()->instagnt_or_null(entity_agent_id))
    {
        entity_iffcode = entity_agent->iffcode();
    }
    return !sensor_iffcode.isEmpty() && sensor_iffcode == entity_iffcode;
}

void DriverPool::eventdriver_callback(eventparam::event_param_base* pParam, const UINT64 &event_id, const E_EVENT_TYPE_ID &eventtype)
{
    switch (eventtype) {
    case E_EVENT_TYPE_ID_STEP:
    {
        eventparam::event_param_trigger_step* ptrigger_step = dynamic_cast<eventparam::event_param_trigger_step*>(pParam);
        if(ptrigger_step)
        {
            this->timer_driver();
        }
    }
    break;
    case E_EVENT_TYPE_ID_OODA_UPDATE:
    case E_EVENT_TYPE_ID_HEARTBEAT:
    case E_EVENT_TYPE_ID_COMMSNR:
    case E_EVENT_TYPE_ID_SIMPARAMS:
    case E_EVENT_TYPE_ID_REFRESHEDGE:
    case E_EVENT_TYPE_ID_SYNCBINARYDATA:
    {
        eventparam::event_param_trigger_heart_beat* ptrigger_heart_beat = dynamic_cast<eventparam::event_param_trigger_heart_beat*>(pParam);
        if(ptrigger_heart_beat && m_pTransTool && m_p_heartbeat_event_processor)
        {
            tagEventHeartBeatItem _tagEventHeartBeatItem;
            switch (eventtype) {
            case E_EVENT_TYPE_ID_OODA_UPDATE:_tagEventHeartBeatItem.m_process_type = E_EVENT_PROCESS_TYPE_OODA_UPDATE;break;
            case E_EVENT_TYPE_ID_HEARTBEAT:_tagEventHeartBeatItem.m_process_type = E_EVENT_PROCESS_TYPE_HEARTBEAT;break;
            case E_EVENT_TYPE_ID_COMMSNR:_tagEventHeartBeatItem.m_process_type = E_EVENT_PROCESS_TYPE_COMMSNR;break;
            case E_EVENT_TYPE_ID_SIMPARAMS:_tagEventHeartBeatItem.m_process_type = E_EVENT_PROCESS_TYPE_SIMPARAMS;break;
            case E_EVENT_TYPE_ID_REFRESHEDGE:_tagEventHeartBeatItem.m_process_type = E_EVENT_PROCESS_TYPE_REFRESHEDGE;break;
            case E_EVENT_TYPE_ID_SYNCBINARYDATA:_tagEventHeartBeatItem.m_process_type = E_EVENT_PROCESS_TYPE_SYNCBINARYDATA;break;
            default:break;
            }
            _tagEventHeartBeatItem.m_iTimeout = ptrigger_heart_beat->m_iTimeout;
            m_p_heartbeat_event_processor->appendEvent(std::move(_tagEventHeartBeatItem));
        }
    }
    break;
#ifndef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    case E_EVENT_TYPE_ID_ECAL_PUBLISH_COMMSTACKFRAME:
    {
#ifdef USING_TRANS_BY_ECAL
        if(m_ecal_frame_processor)
        {
            tagEventEcalFrameItem _tagEventEcalFrameItem{E_EVENT_PROCESS_TYPE_ECAL_COMMSTACK_FRAME};
            m_ecal_frame_processor->appendEvent(std::move(_tagEventEcalFrameItem));
        }
    }
    break;
#endif
#endif
    case E_EVENT_TYPE_ID_ECAL_PUBLISH_PROCESS:
    {
#ifdef USING_TRANS_BY_ECAL
        if(m_ecal_frame_processor)
        {
            tagEventEcalFrameItem _tagEventEcalFrameItem{E_EVENT_PROCESS_TYPE_ECAL_PUBLISH};
            m_ecal_frame_processor->appendEvent(std::move(_tagEventEcalFrameItem));
        }
#endif
    }
    break;
    case E_EVENT_TYPE_ID_RUNTIME:
    {
#if 0
        eventparam::event_param_ptr_obj* pptr_obj = dynamic_cast<eventparam::event_param_ptr_obj*>(pParam);
        if(pptr_obj)
        {
            deal_event_trigger_ex(pptr_obj);
        }
#else
        eventparam::event_param_tirgger_runtime* ptirgger_runtime = dynamic_cast<eventparam::event_param_tirgger_runtime*>(pParam);
        if(ptirgger_runtime)
        {
            deal_event_trigger(ptirgger_runtime);
        }
#endif
    }
    break;
    case E_EVENT_TYPE_ID_DELAY_SET_SPEED:
    {
        eventparam::event_param_set_speed* pset_speed = dynamic_cast<eventparam::event_param_set_speed*>(pParam);
        if(pset_speed)
        {
            if(m_p_action_event_processor)
            {
                tagEventProcessItem eventdata;
                eventdata.m_process_type = E_EVENT_PROCESS_TYPE_SCRIPT;
                eventdata.event_id = event_id;
                eventdata.pset_speed = *pset_speed;

                m_p_action_event_processor->appendEvent(std::move(eventdata));
            }

            //deal_delay_set_speed_trigger(event_id, pset_speed);
        }
    }
    break;
    case E_EVENT_TYPE_ID_DELAY_SET_ACTION:
    {
        eventparam::event_param_action_call* paction_call = dynamic_cast<eventparam::event_param_action_call*>(pParam);
        if(paction_call)
        {
            if(paction_call->m_pInstagentAxnScript && !paction_call->m_pInstagentAxnScript->bExcute())
            {
                if(m_p_action_event_processor)
                {
                    tagEventProcessItem eventdata;
                    eventdata.m_process_type = E_EVENT_PROCESS_TYPE_SCRIPT_ACTION;
                    eventdata.m_actionparam = *paction_call;

                    m_p_action_event_processor->appendEvent(std::move(eventdata));
                }
                //deal_period_agent_action(paction_call);
            }
        }
    }
    break;
#if 0
    case E_EVENT_TYPE_ID_ACTION:
    {
        eventparam::event_param_trigger_action* ptirgger_action = dynamic_cast<eventparam::event_param_trigger_action*>(pParam);
        if(ptirgger_action)
        {
            if(m_p_action_event_processor)
            {
                tagEventProcessItem eventdata;
                eventdata.m_process_type = E_EVENT_PROCESS_TYPE_ACTION_MANAGER;

                m_p_action_event_processor->appendEvent(std::move(eventdata));
            }
        }
    }
    break;
#endif
    case E_EVENT_TYPE_ID_INSTAGENT_ACTION:
    {
        eventparam::event_param_action_call* paction_call = dynamic_cast<eventparam::event_param_action_call*>(pParam);
        if(paction_call)
        {
            if(paction_call->m_pInstagentAxnScript && !paction_call->m_pInstagentAxnScript->bExcute())
            {
                if(m_p_action_event_processor)
                {
                    tagEventProcessItem eventdata;
                    eventdata.m_process_type = E_EVENT_PROCESS_TYPE_ACTION;
                    eventdata.m_actionparam = *paction_call;

                    m_p_action_event_processor->appendEvent(std::move(eventdata));
                }
                //deal_period_agent_action(paction_call);
            }
        }
    }
    break;
    case E_EVENT_TYPE_ID_INSTAGENT_CRITERION:
    {
        eventparam::event_param_action_call* paction_call = dynamic_cast<eventparam::event_param_action_call*>(pParam);
        if(paction_call)
        {
            if(m_p_action_event_processor)
            {
                tagEventProcessItem eventdata;
                eventdata.m_process_type = E_EVENT_PROCESS_TYPE_CRITERION;
                eventdata.m_actionparam = *paction_call;

                m_p_action_event_processor->appendEvent(std::move(eventdata));
            }
            //deal_period_agent_action(paction_call);
        }
    }
    break;
    default:break;
    }
}

void DriverPool::deal_event_trigger(const eventparam::event_param_tirgger_runtime* param)
{
    if(nullptr == param)
    {
        return;
    }
    auto& patternAgentsid = param->m_patternAgentsid;
    auto& agentid = param->m_agentid;

    deal_agent_runtimestyle_data_patterndatasig(patternAgentsid,agentid);
}



void DriverPool::deal_period_agent_action(const eventparam::event_param_action_call* param)
{
    EASY_FUNCTION(profiler::colors::DarkBrown)
    if(nullptr == param)
    {
        return;
    }
    auto& agentid = param->m_agentid;
    auto& actionscriptid = param->m_actionscriptid;

    const QString& triggertype = param->m_triggertype;
    const QString& actionkeyword = param->m_actionkeyword;
    if(actionkeyword == "DealConflicts" && triggertype == "period")
    {
        AgentDataDriver* pBaseDataDriver = dynamic_cast<AgentDataDriver*>(get_driver_by_agent_type(AgentDataDriver::E_AGENT_TYPE_SCENE));
        if(pBaseDataDriver)
        {
            pBaseDataDriver->deal_record_event_conflicts();
        }
    }
    else
    {
        AgentDataDriver* pBaseDataDriver = dynamic_cast<AgentDataDriver*>(get_driver_by_agent_id(agentid));
        if(nullptr == pBaseDataDriver)
        {
            return;
        }
        auto agent = pBaseDataDriver->get_agent();
        if(pBaseDataDriver && agent && pBaseDataDriver->is_action_valid(actionscriptid) && param->m_pInstagentAxnScript)
        {
            //            if(pBaseDataDriver->eagentType() == AgentDataDriver::E_AGENT_TYPE_INSTAGENT)
            //            {
            //                if(!pBaseDataDriver->is_need_step())
            //                {
            //                    return;
            //                }
            //            }

            bool battached = (agent->mounting_parent() == nullptr ? false : true);
            //                        if(!battached)
            {
                param->m_pInstagentAxnScript->reevaluate();
                append_debug_action_exec(agentid, param->m_pInstagentAxnScript);
            }

            if(!runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
            {
                deal_action_ooda(agent, param->m_pInstagentAxnScript);
            }
        }
    }
}

void DriverPool::deal_period_agent_criterion(const UINT64 &agentid)
{
    if(0 == agentid)
    {
        auto init_Criterions=[&](iagnt::ScenarioLifecycleCtrlsScript * _Criterions,
                                   const QString& valtitle,
                                   std::unordered_map<QString, tagCriterions::tagAgentsCriterionsListExpr> &_agent_criterions,
                                   std::unordered_map<QString, tagCriterions::tagCriterionsAgentsExpr> &_criterions_agent,
                                   bool bentering){
            bool ret = false;
            if(_Criterions)
            {
                double defaultval = 0.0;
                _Criterions->update_variable_value(valtitle, defaultval, false);

                auto itor = _agent_criterions.begin();
                while(itor != _agent_criterions.end())
                {
                    const auto &agentidlist = itor->second.usingAgents;

                    std::unordered_map<QString, bool> sumary_criterionKeywords_status;
                    auto _agentid_itor = agentidlist.begin();
                    while(_agentid_itor != agentidlist.cend())
                    {
                        auto agentid = *_agentid_itor;
                        AgentDataDriver* pBaseDataDriver = dynamic_cast<AgentDataDriver*>(get_driver_by_agent_id(agentid));
                        if(pBaseDataDriver)
                        {
                            std::unordered_map<QString, bool> criterionKeywords_status;
                            if(bentering)
                            {
                                criterionKeywords_status = pBaseDataDriver->get_enteringcriterionKeywords_status();
                            }
                            else
                            {
                                criterionKeywords_status = pBaseDataDriver->get_exitingcriterionKeywords_status();
                            }

                            for(auto ret_itor = criterionKeywords_status.begin(); ret_itor != criterionKeywords_status.end(); ret_itor++)
                            {
                                const QString &varkeyword = ret_itor->first;
                                auto sumary_criterionKeywords_status_itor = sumary_criterionKeywords_status.find(varkeyword);
                                if(sumary_criterionKeywords_status_itor == sumary_criterionKeywords_status.end())
                                {
                                    sumary_criterionKeywords_status.insert(std::make_pair(varkeyword, ret_itor->second));
                                }
                                else
                                {
                                    bool &olddata = sumary_criterionKeywords_status_itor->second;
                                    olddata |= ret_itor->second;
                                }
                            }
                        }
                        _agentid_itor++;
                    }

                    for(auto ret_itor = sumary_criterionKeywords_status.begin(); ret_itor != sumary_criterionKeywords_status.end(); ret_itor++)
                    {
                        const QString &varkeyword = ret_itor->first;
                        defaultval = ret_itor->second ? 1.0 : 0.0;
                        auto _criterions_agent_itor = _criterions_agent.find(varkeyword);
                        if(_criterions_agent_itor != _criterions_agent.end() &&
                            _criterions_agent_itor->second.criterionsExpr != nullptr)
                        {
                            _Criterions->update_variable_value(varkeyword,defaultval,false);
                        }
                    }
                    itor++;
                }
                _Criterions->reevaluate();
                ret = _Criterions->get_space_vale_to_script(valtitle);
            }
            return ret;
        };
        if(!m_ScenarioLifecycleCtrls.m_criterions.m_enteringcriterionsSummary.m_criterionSummaryExpr.isEmpty())
        {
            bool enteringstatus = init_Criterions(m_enteringCriterions,
                                                  "enteringstatus",
                                                  m_ScenarioLifecycleCtrls.m_criterions.m_agent_enteringcriterions,
                                                  m_ScenarioLifecycleCtrls.m_criterions.m_enteringcriterions_agent,
                                                  true);
            std::string enteringstatus_str = enteringstatus?"true":"false";
            std::cout<<" enteringstatus "<<enteringstatus_str<<"\n";

            if(enteringstatus)
            {
                QJsonObject jsonobj;
                jsonobj.insert("infotype","gaeactorhub_update_entering");
                jsonobj.insert("msg","environment_enter");
                jsonobj.insert("operatetype",true);
                jsonobj.insert("gaeactorhubid",QString::number(gaeactor_hub_id()));
                QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);

                std::cout<<" gaeactor_hub enteringstatus "<<enteringstatus_str<<" ----"<<val.toStdString()<<"\n";
                gaeactorcomm::GaeactorComm::getInstance().sendData(m_pGaeactorHubManager->publish_channel_gaeactorhub_sets_changed(), val.toStdString());
            }
        }

        if(!m_ScenarioLifecycleCtrls.m_criterions.m_exitingcriterionsSummary.m_criterionSummaryExpr.isEmpty())
        {
            bool exitingstatus = init_Criterions(m_exitingCriterions,
                                                 "exitingstatus",
                                                 m_ScenarioLifecycleCtrls.m_criterions.m_agent_exitingcriterions,
                                                 m_ScenarioLifecycleCtrls.m_criterions.m_exitingcriterions_agent,
                                                 false);
            std::string exitingstatus_str = exitingstatus?"true":"false";
            //std::cout<<" exitingstatus "<<exitingstatus_str<<"\n";
            if(exitingstatus)
            {
                QJsonObject jsonobj;
                jsonobj.insert("infotype","gaeactorhub_update_exiting");
                jsonobj.insert("msg","environment_exit");
                jsonobj.insert("operatetype",true);
                jsonobj.insert("anti_interference_comm",((double)(m_lowfber_normal_comm) / (double)(m_highfber_error_comm)) * 100.0f);
                jsonobj.insert("dectecprecision",m_dectecprecision);
                jsonobj.insert("resolutionratio",m_resolutionratio);
                jsonobj.insert("gaeactorhubid",QString::number(geactorhub::DriverPool::getInstance().gaeactor_hub_id()));
                QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);
                //                std::cout<<" gaeactor_hub exitingstatus "<<exitingstatus_str<<" ----"<<val.toStdString()<<"\n";
                gaeactorcomm::GaeactorComm::getInstance().sendData(m_pGaeactorHubManager->publish_channel_gaeactorhub_sets_changed(), val.toStdString());

                if(m_deal_evaluate_taskflow_finished)
                {
                    gaeacomm::ConnectionRedis::getInstance().update_status_trigger_publish("finished", m_evaluate_content);
                    std::stringstream ss;
                    std::cout<<" deal_evaluate_taskflow_finished "<<m_evaluate_content.toStdString()<<"\n";
                    TRACE_LOG_PRINT_EX2(ss);
                    std::cout<<ss.str();
                }
                else
                {
                    gaeacomm::ConnectionRedis::getInstance().update_status_trigger_publish("wait_deal_evaluate", m_evaluate_content);
                    std::stringstream ss;
                    std::cout<<" wait_deal_evaluate \n";
                    TRACE_LOG_PRINT_EX2(ss);
                    std::cout<<ss.str();
                }
            }
        }
    }
    else
    {
        AgentDataDriver* pBaseDataDriver = dynamic_cast<AgentDataDriver*>(get_driver_by_agent_id(agentid));
        if(pBaseDataDriver && pBaseDataDriver->get_agent())
        {
            if (pBaseDataDriver->get_agent()->mounting_parent() == nullptr)
            {
                pBaseDataDriver->deal_criterions();
            }
        }
    }
}

void DriverPool::deal_delay_set_action_trigger(const UINT64 &event_id, const eventparam::event_param_action_call *param)
{
    EASY_FUNCTION(profiler::colors::DarkBrown)
    if(nullptr == param)
    {
        return;
    }
    auto& agentid = param->m_agentid;
    auto& actionscriptid = param->m_actionscriptid;
    AgentDataDriver* pBaseDataDriver = dynamic_cast<AgentDataDriver*>(get_driver_by_agent_id(agentid));
    if(pBaseDataDriver)
    {
        auto agent = pBaseDataDriver->get_agent();
        if(agent  && pBaseDataDriver->is_action_valid(actionscriptid) && param->m_pInstagentAxnScript)
        {
            bool battached = (agent->mounting_parent() == nullptr ? false : true);
            //                        if(!battached)
            {
                param->m_pInstagentAxnScript->reevaluate();
                append_debug_action_exec(agentid, param->m_pInstagentAxnScript);
                deal_action_ooda(agent, param->m_pInstagentAxnScript);
            }
        }
        if(!pBaseDataDriver->delay_trigger_eventids().empty())
        {
            pBaseDataDriver->remove_delay_trigger_eventid(event_id);
        }
    }
}


void DriverPool::update_timer_freq(const double& speed)
{
    UINT64 xtime = SettingsConfig::getInstance().base_step_timeinterval();
    std::cout << "cur base step interval " << xtime << " ms \n";
    //调用间隔
    ConfigManager::getInstance().get_timer_freq_interval(xtime, speed);
}

void DriverPool::remove_repeat_period_events(UINT64 event_id)
{
    if(m_peventDriver)
    {
        m_peventDriver->stop_clearevent(event_id);
    }
}

#if 0
void DriverPool::deal_period_agent_action_manager()
{
    EASY_FUNCTION(profiler::colors::Green)
    QReadLocker locker(&m_agent_action_period_events_mutex);
    auto _agent_action_period_events_itor = m_agent_action_period_events.begin();
    while(_agent_action_period_events_itor != m_agent_action_period_events.end())
    {
        if(_agent_action_period_events_itor->second)
        {
            auto& agentid = _agent_action_period_events_itor->second->m_agentid;
            auto& actionscriptid = _agent_action_period_events_itor->second->m_actionscriptid;
            auto agent = iagnt::InstagentPool::instance()->instagnt_or_null(agentid);
            if(agent)
            {
                auto axn = agent->axn_or_null(actionscriptid);
                if (axn) {
                    if(!axn->bExcute())
                    {
                        deal_period_agent_action(_agent_action_period_events_itor->second);
                    }
                }
            }
        }
        _agent_action_period_events_itor++;
    }
}
#endif


void DriverPool::register_action_repeat_period_event(BaseDataDriver *pBaseDataDriver, const QString& runningnote)
{
    AgentDataDriver* pAgentDataDriver = dynamic_cast<AgentDataDriver*>(pBaseDataDriver);
    if(!pAgentDataDriver)
    {
        return;
    }
    auto agent = pAgentDataDriver->get_agent();
    if(agent)
    {
        auto axnlist = agent->axn_ids_ordered(true);
        for(auto axnid : axnlist)
        {
            UINT64 axn_eventid = 0;
            iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnid);
            if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
            {
                auto axnRunningPlan = pInstagentAxnScript->axnRunningPlan();
                if(fabs(axnRunningPlan) > AXNRUNNINGPLAN_VALID)
                {
                    UINT64 curtimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
                    INT32 timeout = axnRunningPlan;
                    INT32 requested_timeout = timeout;
                    eventutils::E_EVENT_UPDATE_TYPE e_update_type;
                    QString triggertype;
                    bool bEnableAdjustFreq = true;
                    bool bEnableAdjustSpeed = true;
                    if(axnRunningPlan > AXNRUNNINGPLAN_VALID)
                    {
                        timeout = axnRunningPlan;
                        requested_timeout = timeout;
                        timeout = lavic_effective_period_action_timeout_ms(pInstagentAxnScript->axnKeyword(), timeout);
                        e_update_type = eventutils::E_EVENT_UPDATE_TYPE_REPEAT_PERIOD;
                        triggertype = "period";
                        if((pInstagentAxnScript->axnKeyword() == "FuelChange")/*|| (pInstagentAxnScript->axnKeyword() == "GuideTargets")*/)
                        {
                            bEnableAdjustSpeed = true;
                        }
                        else
                        {
                            bEnableAdjustSpeed = false;
                        }
                    }
                    else
                    {
                        timeout = -axnRunningPlan;
                        requested_timeout = timeout;
                        if(INT_MIN == timeout)
                        {
                            timeout = 10;
                            requested_timeout = timeout;
                        }
                        else
                        {
                            if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
                            {
                                if(!runningnote.isEmpty())
                                {
                                    QStringList runningNotelst = runningnote.split("_");
                                    if(runningNotelst.size() == 2)
                                    {
                                        const QString &runningtype = runningNotelst.at(0);
                                        const QString &running_startengine = runningNotelst.at(1);
                                        timeout = running_startengine.toInt();
                                        requested_timeout = timeout;
                                    }
                                }
                            }
                        }

                        e_update_type = eventutils::E_EVENT_UPDATE_TYPE_ONCE;
                        triggertype = "onece";
                        bEnableAdjustFreq = false;
                    }

                    TIMESTAMP_TYPE exectime = curtimestamp + timeout;
                    eventutils::tagEventInfo eventinfo;
                    eventinfo.e_update_type = e_update_type;
                    eventinfo.m_eventId = gng::GengineCommon::generate_random_positive_uint64();
                    eventinfo.timeout = timeout;
                    eventinfo.bEnableAdjustFreq = bEnableAdjustFreq;
                    eventinfo.bEnableAdjustSpeed = bEnableAdjustSpeed;
                    eventinfo.repeattimes = 0;
                    eventinfo.peventpayload.m_itime = exectime;
                    eventinfo.peventpayload.m_eventtype = E_EVENT_TYPE_ID_INSTAGENT_ACTION;
                    axn_eventid = eventinfo.m_eventId;

                    eventparam::event_param_action_call *paction_call = new eventparam::event_param_action_call(pAgentDataDriver->id(),
                                                                                                                axnid,
                                                                                                                pInstagentAxnScript->axnKeyword(),
                                                                                                                triggertype,
                                                                                                                timeout,
                                                                                                                curtimestamp,
                                                                                                                pInstagentAxnScript);
                    if(paction_call)
                    {
                        eventinfo.peventpayload.append_event_param_ptr(paction_call, true);
                    }


                    switch (e_update_type)
                    {
                    case eventutils::E_EVENT_UPDATE_TYPE_REPEAT_PERIOD:
                    {
                        m_peventDriver->addevent_run(std::move(eventinfo));
                    }
                    break;
                    case eventutils::E_EVENT_UPDATE_TYPE_ONCE:
                    {
                        m_peventDriver->addevent_run(std::move(eventinfo));
                    }
                    break;
                    default:
                        break;
                    }
                    QString tracestr = QString("+++++++++++++++++++++ %1 register %2 action %3 %4 timeout %5 ms trigger %6 ms").arg(pAgentDataDriver->id()).arg(triggertype).arg(axnid).arg(pInstagentAxnScript->axnKeyword()).arg(timeout).arg(timeout/geactorhub::ConfigManager::getInstance().runningspeed());
                    if(requested_timeout != timeout)
                    {
                        tracestr += QString(" requested %1 ms").arg(requested_timeout);
                    }
                    LOG_PRINT_STR_EX(tracestr);
                }
            }
            pAgentDataDriver->append_actions_id(axnid, axn_eventid);
        }
    }
}

void DriverPool::register_criterion_repeat_period_event(const UINT64 &agentid, const UINT64 &_eventId)
{
    UINT64 curtimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    INT32 timeout = 3000;
    TIMESTAMP_TYPE exectime = curtimestamp + timeout;
    eventutils::tagEventInfo eventinfo;
    eventinfo.e_update_type = eventutils::E_EVENT_UPDATE_TYPE_REPEAT_PERIOD;
    eventinfo.m_eventId = _eventId;
    eventinfo.timeout = timeout;
    eventinfo.bEnableAdjustFreq = false;
    eventinfo.bEnableAdjustSpeed = false;
    eventinfo.repeattimes = 0;
    eventinfo.peventpayload.m_itime = exectime;
    eventinfo.peventpayload.m_eventtype = E_EVENT_TYPE_ID_INSTAGENT_CRITERION;

    eventparam::event_param_action_call *paction_call = new eventparam::event_param_action_call(agentid,
                                                                                                _eventId,
                                                                                                "",
                                                                                                "",
                                                                                                timeout,
                                                                                                curtimestamp,
                                                                                                nullptr);
    if(paction_call)
    {
        eventinfo.peventpayload.append_event_param_ptr(paction_call, true);
    }

    m_peventDriver->addevent_run(std::move(eventinfo));
    QString tracestr = QString("+++++++++++++++++++++ %1 register criterion timeout %2 ms trigger %3 ms \n").arg(agentid).arg(timeout).arg(timeout/geactorhub::ConfigManager::getInstance().runningspeed());
    LOG_PRINT_STR_EX(tracestr);
    std::cout<<tracestr.toStdString();
}

void DriverPool::deal_event_trigger_ex(const eventparam::event_param_ptr_obj *paramptr)
{
    if(paramptr == nullptr)
    {
        return;
    }
    tagTimelineitem::tagEventAgent* param = reinterpret_cast<tagTimelineitem::tagEventAgent*>(paramptr->m_pObject);
    if(nullptr == param)
    {
        return;
    }
    auto &patternAgentsid = param->patternAgentsid;
    auto &agentid = param->agentid;
    deal_agent_runtimestyle_data_patterndatasig(patternAgentsid,agentid);
}

void DriverPool::deal_delay_set_speed_trigger(const UINT64 &event_id, const eventparam::event_param_set_speed *param)
{
    if(nullptr == param)
    {
        return;
    }
    auto& agentid = param->m_agentid;
    const double& newspeed = param->m_setspeed;
    AgentDataDriver* pBaseDataDriver = dynamic_cast<AgentDataDriver*>(get_driver_by_agent_id(agentid));

    if(pBaseDataDriver/* && !pBaseDataDriver->is_locked_by_poi()*/)
    {
        if(pBaseDataDriver->is_locked_by_poi())
        {
#ifdef ENABLE_TRACE_LOG
            std::stringstream ss;
            ss<<agentid<<" locked_by_poi_res" ;
            TRACE_LOG_PRINT_EX2(ss);
#endif
        }
        auto agent = pBaseDataDriver->get_agent();
        if(agent)
        {

            agent->set_speed(newspeed);

#ifdef ENABLE_TRACE_LOG
            {
                std::stringstream ss;
                ss<<agent->instagent_id()<<"update_speed-- delay trigger seted speed"<<newspeed;
                TRACE_LOG_PRINT_EX2(ss);
            }
#endif
        }
        if(!pBaseDataDriver->delay_trigger_eventids().empty())
        {
            pBaseDataDriver->remove_delay_trigger_eventid(event_id);
        }
    }
}

void DriverPool::deal_agent_poi_res_status(const TYPE_ULID &sensorulid, const TYPE_ULID &entityulid, const TYPE_ULID &sensingmediaid, E_EVENT_MODE eventType, BaseDataDriver::E_ULID_TYPE entityulidType, const double &sim_timestamp , BaseDataDriver *entitydriverptr)
{
    if(nullptr == entitydriverptr ||
        (entityulidType != BaseDataDriver::E_ULID_TYPE_POI_SCENE_RES &&
         entityulidType != BaseDataDriver::E_ULID_TYPE_POI_AGENT_RES))
    {
        return;
    }

    AgentDataDriver* pBaseDataDriver = dynamic_cast<AgentDataDriver*>(entitydriverptr);
    if(pBaseDataDriver)
    {
        pBaseDataDriver->deal_agent_poi_res_status(sensorulid, entityulid,  sensingmediaid, eventType,sim_timestamp);
    }
}

bool DriverPool::deal_event_filter(const TYPE_ULID &sensorulid, const TYPE_ULID &entityulid, const TYPE_ULID &sensingmediaid, E_EVENT_MODE eventType, const EVENT_INFO &eventinfo, QString* filter_reason)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    if(eventType == E_EVENT_MODE_REMOVE)
    {
        return true;
    }

    bool b_deal_event = true;
    if(eventType == E_EVENT_MODE_REMOVE)
    {
        // Remove must drain stale OODA state even when add/update filters would reject the current geometry.
        set_filter_reason(filter_reason, QStringLiteral("remove_bypass_filter"));
        return true;
    }
    if(runningmode::RunningModeConfig::getInstance().get_USING_DEAL_SENSINGMEDIA_FILTER())
    {
        const bool event_is_echosense = eventinfo.m_sensorproprety.PARAM_wave_usage == ifldmd::WAVE_PTY_USAGE_ECHOSENSE;
        //获取场信息
        auto sensoragent = iagnt::InstagentPool::instance()->instagnt_or_null(sensorulid);
        if(sensoragent)
        {
            double _blon = (double)(eventinfo.m_entityposinfo.PARAM_longitude)/LON_LAT_ACCURACY;
            double _blat = (double)(eventinfo.m_entityposinfo.PARAM_latitude)/LON_LAT_ACCURACY;
            double _bhgt = (double)(eventinfo.m_entityposinfo.PARAM_amsl)/1000.0f;
            INT32 _bref = eventinfo.m_entityposinfo.PARAM_ref;

            ifldmd::InstSensingMedia * smd = sensoragent->sensingmedia_or_null(eventinfo.m_sensorproprety.PARAM_wave_modsig_id);
            if(event_is_echosense && (!smd || smd->usage_type() != ifldmd::WAVE_PTY_USAGE_ECHOSENSE))
            {
                ifldmd::InstSensingMedia *associated_echo_smd =
                    lavic_find_associated_echosense_smd(sensoragent,
                                                        entityulid,
                                                        eventinfo.m_sensorproprety.PARAM_wave_modsig_id,
                                                        eventinfo.m_entityproprety.PARAM_source_sensingmediaid);
                if(associated_echo_smd)
                {
                    smd = associated_echo_smd;
                }
            }
            if(smd /*&& smd->workingmode() != ifldmd::FMD_WKMD____SLEEP___*/)
            {
                if(smd->is_valid())
                {
                    const bool smd_deal_event = smd->is_deal_event(_blon, _blat, _bhgt, _bref);
                    if(!smd_deal_event)
                    {
                        set_filter_reason(filter_reason, QStringLiteral("sensingmedia_is_deal_event_false"));
                    }
                    b_deal_event = smd_deal_event;
                }
            }
        }

        auto entityagent = iagnt::InstagentPool::instance()->instagnt_or_null(entityulid);

        if(runningmode::RunningModeConfig::getInstance().get_USING_DEAL_ATTACHED_FILTER())
        {

#if 1
            if(sensoragent && entityagent)
            {
                // 过滤存在挂载关系的
                auto sensor_parent = sensoragent->mounting_parent();
                auto entity_parent = entityagent->mounting_parent();
                //感知域实体与发现实体之间存在 挂载关系
                if((sensor_parent && sensor_parent == entityagent) ||
                    (entity_parent && entity_parent == sensoragent))
                {
                    //                    std::cout<<"----------------- deal event "<<sensorulid<<" "<< sensingmediaid <<" "<<entityulid<<" "<<eventinfo.m_sensorproprety.PARAM_wave_usage<<"\n";
                    set_filter_reason(filter_reason, QStringLiteral("attached_sensor_entity_parent"));
                    b_deal_event &= false;
                }
                //感知域实体与发现实体之间不存在挂载关系，但发现实体是被挂载到其他之下的
                else if(entity_parent)
                {
                    //                    std::cout<<"----------------- deal event "<<sensorulid<<" "<< sensingmediaid <<" "<<entityulid<<" "<<eventinfo.m_sensorproprety.PARAM_wave_usage<<"\n";
                    set_filter_reason(filter_reason, QStringLiteral("attached_entity_has_parent"));
                    b_deal_event &= false;
                }
            }
#else

            auto relationship = gaeacomm::GaeaComm::getInstance().conn_channel().get_attach_relationship(sensorulid, entityulid);
            if(relationship.has_value())
            {
                b_deal_event &= false;
            }
#endif
        }

        if(event_is_echosense)
        {
            auto echosenscesrc_agent = entityagent;
            if(echosenscesrc_agent)
            {
                ifldmd::InstSensingMedia * smd = echosenscesrc_agent->sensingmedia_or_null(eventinfo.m_sensorproprety.PARAM_wave_modsig_id);
                QString echosense_filter_reason;
                if(!smd)
                {
                    echosense_filter_reason = QStringLiteral("echosense_source_no_smd");
                }
                else if(smd->workingmode() == ifldmd::FMD_WKMD____SLEEP___)
                {
                    echosense_filter_reason = QStringLiteral("echosense_source_sleep");
                }
                else if(!smd->is_valid())
                {
                    echosense_filter_reason = QStringLiteral("echosense_source_invalid");
                }
                else if(smd->usage_type() == ifldmd::WAVE_PTY_USAGE_ECHOSENSE)
                {
                    echosense_filter_reason = QStringLiteral("echosense_source_usage_echo");
                }
                else if(smd->usage_type() != ifldmd::WAVE_PTY_USAGE_DETECTION  &&
                        smd->usage_type() != ifldmd::WAVE_PTY_USAGE__INFRARED &&
                        smd->usage_type() != ifldmd::WAVE_PTY_USAGE_SHOCKWAVE)
                {
                    echosense_filter_reason = QStringLiteral("echosense_source_usage_unsupported");
                }

                if(!echosense_filter_reason.isEmpty())
                {
                    //                    std::stringstream ss;
                    //                    ss<<"skip_echosense_deal_event_modsig unmatch "<<sensorulid<<" "<< sensingmediaid <<" "<<entityulid<<" "<<eventinfo.m_sensorproprety.PARAM_wave_usage<<" modsig "<< eventinfo.m_sensorproprety.PARAM_wave_modsig_id <<"\n";
                    //                    TRACE_LOG_PRINT_EX2(ss);
                    set_filter_reason(filter_reason, echosense_filter_reason);
                    b_deal_event &= false;
                }
            }
        }
    }
    return b_deal_event;
}

void DriverPool::deal_sync_agent_changed_data()
{
#ifndef USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB

    EASY_FUNCTION(profiler::colors::BlueGrey)
    {
        QReadLocker _agent_sensing_changed_sync_data_mutex_mutex(&m_agent_changed_sync_data_mutex);
        if(m_agent_changed_sync_data.array_elements_size() == 0)
        {
            return;
        }
    }
    bool bNeedSync = false;

    UINT64 cur_index = 0 ;
    {
        QReadLocker _agent_sensing_changed_sync_data_mutex_mutex(&m_agent_changed_sync_data_mutex);
        cur_index = m_agent_changed_sync_data.publish_info().sync_pack_index();
    }

    {
        QReadLocker locker(&m_agent_changed_sync_status_mutex);
        for(auto modsigitor = m_agent_changed_sync_status.begin(); modsigitor != m_agent_changed_sync_status.end(); modsigitor++)
        {
            auto other_sync_index = modsigitor->second;
            if(cur_index != other_sync_index)
            {
                bNeedSync = true;
                break;
            }
        }
    }


    if(bNeedSync)
    {
        QReadLocker _agent_sensing_changed_sync_data_mutex_mutex(&m_agent_changed_sync_data_mutex);
        gaeactorcomm::GaeactorComm::getInstance().sendProtobufData(m_pGaeactorHubManager->publish_channel_gaeactorhub_agent_changed(), m_agent_changed_sync_data);
    }
    else
    {
        QWriteLocker _agent_changed_sync_data_mutex(&m_agent_changed_sync_data_mutex);
        if(0 != m_agent_changed_sync_data.array_elements_size())
        {
            m_agent_changed_sync_data.clear_array_elements();
        }
    }
#else
#endif
}

void DriverPool::deal_sync_agent_sensing_changed_data()
{
#ifndef USING_SENSORCLUSTERSERVICE_EXPORT_LIB
    EASY_FUNCTION(profiler::colors::BlueGrey)
    {
        QReadLocker _agent_sensing_changed_sync_data_mutex_mutex(&m_agent_sensing_changed_sync_data_mutex);
        if(m_agent_sensing_changed_sync_data.array_elements_size() == 0)
        {
            return;
        }
    }

    bool bNeedSync = false;
    UINT64 cur_index = 0 ;
    {
        QReadLocker _agent_sensing_changed_sync_data_mutex_mutex(&m_agent_sensing_changed_sync_data_mutex);
        cur_index = m_agent_sensing_changed_sync_data.publish_info().sync_pack_index();
    }
    {
        QReadLocker locker(&m_agent_sensing_changed_sync_status_mutex);
        for(auto modsigitor = m_agent_sensing_changed_sync_status.begin(); modsigitor != m_agent_sensing_changed_sync_status.end(); modsigitor++)
        {
            auto other_sync_index = modsigitor->second;
            if(cur_index != other_sync_index)
            {
                bNeedSync = true;
                break;
            }
        }
    }

    if(bNeedSync)
    {
        QReadLocker _agent_changed_sync_data_mutex(&m_agent_sensing_changed_sync_data_mutex);
        gaeactorcomm::GaeactorComm::getInstance().sendProtobufData(m_pGaeactorHubManager->publish_channel_agent_sensing_changed(), m_agent_sensing_changed_sync_data);

        //        std::cout<<" ****************************pulish ++ agent change idex "<<m_agent_sensing_changed_sync_data.sync_pack_index()<<" "<<m_agent_sensing_changed_sync_data.array_elements_size()<<"\n";
    }
    else
    {
        QWriteLocker _agent_changed_sync_data_mutex(&m_agent_sensing_changed_sync_data_mutex);
        if(0 != m_agent_sensing_changed_sync_data.array_elements_size())
        {
            m_agent_sensing_changed_sync_data.clear_array_elements();
            //            std::cout<<" ---------------xxxxxx--------------clear ++ agent change idex "<<m_agent_sensing_changed_sync_data.sync_pack_index()<<" "<<m_agent_sensing_changed_sync_data.array_elements_size()<<"\n";
        }
    }
#else
#endif
}

void DriverPool::deal_sync_agent_info_data()
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    gaeacomm::GaeaComm::getInstance().conn_channel().trigger_publish_proto_array_channel(E_TRANS_MSG_TYPE_UPDATEAGENTINFO_PUBLISH);
    gaeacomm::GaeaComm::getInstance().conn_channel().trigger_publish_proto_array_channel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH);
}

void DriverPool::deal_sync_data_return_callback(const COMM_CHANNEL_INFO &channelinfo, const std::string &pdata)
{
    QString val = QString::fromStdString(pdata);
    QJsonObject jsonobj = aos::AosKernelCommon::string_to_json_object(val);
    auto src = jsonobj.value("src").toString();
    auto syncindex = jsonobj.value("index").toInt();
    if(channelinfo.m_topic == SettingsConfig::getInstance().getTopicChannelFormat(std::string(ECAL_CHANNEL_GAEACTORHUB_AGENT_CHANGED_STR)+"_subscribe"))
    {
        QWriteLocker locker(&m_agent_changed_sync_status_mutex);
        auto itor = m_agent_changed_sync_status.find(src);
        if(itor == m_agent_changed_sync_status.end())
        {
            m_agent_changed_sync_status.insert(std::make_pair(std::move(src),std::move(syncindex)));
        }
        else
        {
            itor->second = std::move(syncindex);
        }
    }
    else if(channelinfo.m_topic == SettingsConfig::getInstance().getTopicChannelFormat(std::string(ECAL_CHANNEL_GAEACTORHUB_AGENT_SENSING_CHANGED_STR)+"_subscribe"))
    {
        QWriteLocker locker(&m_agent_sensing_changed_sync_status_mutex);
        auto itor = m_agent_sensing_changed_sync_status.find(src);
        if(itor == m_agent_sensing_changed_sync_status.end())
        {
            m_agent_sensing_changed_sync_status.insert(std::make_pair(std::move(src),std::move(syncindex)));
        }
        else
        {
            itor->second = std::move(syncindex);
        }
    }
}

void DriverPool::append_debug_info_item(msg::DebugInfo::msg_Debug_Info &&_debug_info)
{
    QWriteLocker locker(&m_debug_infos_mutex);
    _debug_info.set_packindex(m_debug_info_item_index++);
    *m_debug_infos.add_debug_info() = std::move(_debug_info);
}

void DriverPool::send_custom_cmd_process_by_ecal(const QString &infotype, const QString &dst, const QString &content)
{
    QJsonObject jsonobj;
    jsonobj.insert("infotype",infotype);
    jsonobj.insert("src","gaeactorhub");
    jsonobj.insert("dst",dst);
    jsonobj.insert("content",content);
    QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);
    const std::string &pData = val.toStdString();
    gaeactorcomm::GaeactorComm::getInstance().sendData(m_publish_channel_custom_cmd_info, pData);
    std::stringstream ss;
    std::cout<<" gaeactor_hub send_custom_cmd_process_by_ecal: "<<pData<<"\n";
    TRACE_LOG_PRINT_EX2(ss);
}

void DriverPool::deal_agent_experiment_start()
{
    deal_agent_experiment_append_to_run();
    {
        if(!m_ScenarioLifecycleCtrls.m_criterions.m_enteringcriterionsSummary.m_criterionSummaryExpr.isEmpty() ||
            !m_ScenarioLifecycleCtrls.m_criterions.m_exitingcriterionsSummary.m_criterionSummaryExpr.isEmpty())
        {
            UINT64 _eventId = gng::GengineCommon::generate_random_positive_uint64();
            register_criterion_repeat_period_event(0,_eventId);
            {
                QWriteLocker locker(&m_criterions_eventids_mutex);
                m_criterions_eventids.insert(std::make_pair(0, _eventId));
            }

            auto init_Criterions=[](iagnt::ScenarioLifecycleCtrlsScript * _Criterions,
                                      const QString& valtitle,
                                      const QString& _criterionSummaryExpr,
                                      std::unordered_map<QString, tagCriterions::tagCriterionsAgentsExpr> &_criterions_agent){
                if(_Criterions)
                {
                    _Criterions->set_script_name(valtitle.toStdString());
                    _Criterions->initScript();
                    _Criterions->reset();
                    double defaultval = 0.0;
                    _Criterions->update_variable_value(valtitle, defaultval);

                    auto itor = _criterions_agent.begin();
                    while(itor != _criterions_agent.end())
                    {
                        tagCriterions::tagCriterionsExpr *ptagCriterionsExpr = itor->second.criterionsExpr;
                        if(ptagCriterionsExpr)
                        {
                            _Criterions->update_variable_value(ptagCriterionsExpr->m_criterionKeyword,defaultval);
                        }
                        itor++;
                    }
                    _Criterions->init_expression(_criterionSummaryExpr);
                }
            };
            if(!m_ScenarioLifecycleCtrls.m_criterions.m_enteringcriterionsSummary.m_criterionSummaryExpr.isEmpty())
            {
                init_Criterions(m_enteringCriterions,
                                "enteringstatus",
                                m_ScenarioLifecycleCtrls.m_criterions.m_enteringcriterionsSummary.m_criterionSummaryExpr,
                                m_ScenarioLifecycleCtrls.m_criterions.m_enteringcriterions_agent);
            }
            if(!m_ScenarioLifecycleCtrls.m_criterions.m_exitingcriterionsSummary.m_criterionSummaryExpr.isEmpty())
            {
                init_Criterions(m_exitingCriterions,
                                "exitingstatus",
                                m_ScenarioLifecycleCtrls.m_criterions.m_exitingcriterionsSummary.m_criterionSummaryExpr,
                                m_ScenarioLifecycleCtrls.m_criterions.m_exitingcriterions_agent);
            }
        }
    }
}

void DriverPool::deal_agent_experiment_append_to_run()
{
    m_is_experiment_running = true;
    auto _allpatternInfos = m_patternRuntimedatas.getAllUsingPatternInfos();
    for(size_t index = 0; index < _allpatternInfos.size(); index++)
    {
        const patternDataInfo & _ppatternDataInfo = _allpatternInfos.at(index);
        if(m_runningpatterndata.find(_ppatternDataInfo.patterndatasig) == m_runningpatterndata.end())
        {
            m_runningpatterndata.insert(_ppatternDataInfo.patterndatasig);
            std::cout<<" deal_agent_experiment_append_to_run "<<_ppatternDataInfo.patterndatasig.toStdString()<<std::endl;
            deal_timelines_info(_ppatternDataInfo);
        }
    }
}

void DriverPool::deal_agent_sensingmeida_info(const QJsonObject &obj)
{
    if(obj.contains("agentId") && !obj.value("agentId").toString().isEmpty() && obj.contains("sensingmediaId") && !obj.value("sensingmediaId").toString().isEmpty())
    {
        UINT64 agentId = obj.value("agentId").toString().toULongLong();
        UINT64 sensingmediaId = obj.value("sensingmediaId").toString().toULongLong();

        INT32 requestRes = obj.value("requestRes").toString().toInt();
        AgentDataDriver* pBaseDataDriver = dynamic_cast<AgentDataDriver*>(get_driver_by_agent_id(agentId));
        if(pBaseDataDriver)
        {
            pBaseDataDriver->deal_agent_sensingmeida_info(agentId,sensingmediaId,requestRes);
        }
        else
        {
            std::cout <<"failed deal_agent_sensingmeida_info ++++++ unkown agent id "<<agentId<<"\n";
            return;
        }
    }
    else
    {
        std::cout <<"failed ++++++++++++++++++ deal_agent_sensingmeida_info paramters error"<<"\n";
    }
}

void DriverPool::deal_agent_update_script_content(const QJsonObject& obj)
{
    if (obj.contains("agentId") && !obj.value("agentId").toString().isEmpty() && obj.contains("scriptId") && !obj.value("scriptId").toString().isEmpty())
    {
        UINT64 agentId = obj.value("agentId").toString().toULongLong();
        QString scriptId = obj.value("scriptId").toString();
        if (scriptId == "exitingCriterionsSummary")
        {
            if (m_exitingCriterions)
            {
                m_exitingCriterions->deal_agent_update_script_content(obj);
            }
        }
        else if (scriptId == "enteringCriterionsSummary")
        {
            if (m_enteringCriterions)
            {
                m_enteringCriterions->deal_agent_update_script_content(obj);
            }
        }
        else if (scriptId.startsWith("exitingCriterions_") || scriptId.startsWith("enteringCriterions_"))
        {
            QReadLocker locker(&m_agentDrivers_mutex);
            for (auto item : m_agentDrivers)
            {
                if (item && item->driver_type() == BaseDataDriver::E_DRIVER_TYPE_AGENT)
                {
                    AgentDataDriver* pBaseDataDriver = dynamic_cast<AgentDataDriver*>(item);
                    if (pBaseDataDriver)
                    {
                        pBaseDataDriver->deal_agent_update_script_content(obj);
                    }
                }
            }
        }
        else
        {
            AgentDataDriver* pBaseDataDriver = dynamic_cast<AgentDataDriver*>(get_driver_by_agent_id(agentId));
            if (pBaseDataDriver)
            {
                pBaseDataDriver->deal_agent_update_script_content(obj);
            }
            else
            {
                std::cout << "failed deal_agent_update_script_content ++++++ unkown agent id " << agentId << "\n";
            }
        }
    }
    else
    {
        std::cout << "failed ++++++++++++++++++ deal_agent_update_script_content paramters error" << "\n";
    }
}

void DriverPool::deal_sendBinaryData(const BYTE *pOrignaldata, const UINT32 &iOrignallen)
{
    if(m_pTransTool)
    {
        m_pTransTool->sendBinaryData(pOrignaldata,iOrignallen);
    }
}

void DriverPool::deal_agent_action_cmd(const QString &obj)
{
    std::string result = obj.toStdString();
    QJsonObject jsonobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));
    //std::cout<<"*************recv agent data:"<<QString::fromStdString(result).toStdString()<<"\n";
    if(!jsonobj.value("poiname").toString().isEmpty() && !jsonobj.value("poicmd").toString().isEmpty())
    {
        append_http_data_input_to_deal(E_DATA_TYPE_POICMD, std::move(jsonobj), 0, std::move(result));
    }
    else if(!jsonobj.value("agentId").toString().isEmpty() && !jsonobj.value("parameters").toArray().isEmpty())
    {
        append_http_data_input_to_deal(E_DATA_TYPE_ACTIONCMD, std::move(jsonobj), 0, std::move(result));
    }
}

UINT64 DriverPool::gaeactor_hub_id() const
{
    return m_gaeactor_hub_id;
}

void DriverPool::deal_evaluate_taskflow_finished(const QString& evaluate_content)
{
    m_evaluate_content = evaluate_content;
    m_deal_evaluate_taskflow_finished = true;
    gaeacomm::ConnectionRedis::getInstance().update_status_trigger_publish("finished", m_evaluate_content);
    std::stringstream ss;
    std::cout<<" deal_evaluate_taskflow_finished "<<m_evaluate_content.toStdString()<<"\n";
    TRACE_LOG_PRINT_EX2(ss);
    std::cout<<ss.str();
}

void DriverPool::append_debug_postionvar(const ::msg::DebugInfo::E_DEBUG_MESSAGECODE &msgcode, const UINT64 &agentid, msg::DebugInfo::msg_Debug_Agent_Pos &&debug_info_elements)
{
    if(runningmode::RunningModeConfig::getInstance().should_collect_agent_position_record())
    {
        EASY_FUNCTION(profiler::colors::DarkRed)
        ::msg::DebugInfo::msg_Debug_Info _debug_info;
        _debug_info.set_messagecode(msgcode);
        _debug_info.set_agentid(agentid);

        _debug_info.set_doeconfigsig(m_doeConfigSig);
        _debug_info.set_doeinstsignature(m_doeInstSignature);

        _debug_info.set_timestamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
        _debug_info.set_sim_time(geactorhub::ConfigManager::getInstance().sim_timestamp());

        static std::atomic<uint64_t> _info_index = 0;
        debug_info_elements.set_infoindex(_info_index++);

        *_debug_info.mutable_agent_pos() = std::move(debug_info_elements);
        append_debug_info_item(std::move(_debug_info));
    }
}

void DriverPool::append_debug_sensorvar(const ::msg::DebugInfo::E_DEBUG_MESSAGECODE &msgcode, const UINT64 &agentid, msg::DebugInfo::msg_Debug_Agent_sensor &&debug_info_elements)
{
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_DEBUG_INFO())
    {
        EASY_FUNCTION(profiler::colors::DarkRed)
        QWriteLocker locker(&m_debug_infos_mutex);
        ::msg::DebugInfo::msg_Debug_Info _debug_info;
        _debug_info.set_messagecode(msgcode);
        _debug_info.set_agentid(agentid);

        _debug_info.set_doeconfigsig(m_doeConfigSig);
        _debug_info.set_doeinstsignature(m_doeInstSignature);

        _debug_info.set_timestamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
        _debug_info.set_sim_time(geactorhub::ConfigManager::getInstance().sim_timestamp());

        static std::atomic<uint64_t> _info_index = 0;
        debug_info_elements.set_infoindex(_info_index++);

        *_debug_info.mutable_agent_sensor() = std::move(debug_info_elements);
        append_debug_info_item(std::move(_debug_info));
    }
}

void DriverPool::append_debug_var(const ::msg::DebugInfo::E_DEBUG_MESSAGECODE& msgcode, const UINT64 &agentid, msg::DebugInfo::msg_Debug_Element_Array &&debug_info_elements)
{
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_DEBUG_INFO())
    {
        EASY_FUNCTION(profiler::colors::DarkRed)
        ::msg::DebugInfo::msg_Debug_Info _debug_info;
        _debug_info.set_messagecode(msgcode);
        _debug_info.set_agentid(agentid);

        _debug_info.set_doeconfigsig(m_doeConfigSig);
        _debug_info.set_doeinstsignature(m_doeInstSignature);

        _debug_info.set_timestamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
        _debug_info.set_sim_time(geactorhub::ConfigManager::getInstance().sim_timestamp());
        *_debug_info.mutable_elements_array() = std::move(debug_info_elements);
        append_debug_info_item(std::move(_debug_info));
    }
}

void DriverPool::append_debug_action_exec(const UINT64 &agentid, const iagnt::InstagentAxnScript * pInstagentAxnScript,const QString& content)
{
    if(pInstagentAxnScript == nullptr)
    {
        return;
    }
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_DEBUG_INFO())
    {
        const QString &actionkeyword = pInstagentAxnScript->axnKeyword();
        const bool &actived = pInstagentAxnScript->axnActivated();
        const int &axnRunningPlan = pInstagentAxnScript->axnRunningPlan();

        EASY_FUNCTION(profiler::colors::DarkRed)
        ::msg::DebugInfo::msg_Debug_Action_exec _Action_exec;
        _Action_exec.set_actionkeyword(actionkeyword.toStdString());
        _Action_exec.set_actived(actived);
        _Action_exec.set_axnrunningplan(axnRunningPlan);

        static std::atomic<uint64_t> _info_index = 1;
        _Action_exec.set_infoindex(_info_index++);
        _Action_exec.set_actioncontent(content.toStdString());

        ::msg::DebugInfo::msg_Debug_Info _debug_info;
        _debug_info.set_messagecode(::msg::DebugInfo::E_DEBUG_MESSAGECODE_ACTION);
        _debug_info.set_agentid(agentid);

        _debug_info.set_doeconfigsig(m_doeConfigSig);
        _debug_info.set_doeinstsignature(m_doeInstSignature);

        _debug_info.set_timestamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
        _debug_info.set_sim_time(geactorhub::ConfigManager::getInstance().sim_timestamp());
        *_debug_info.mutable_action_exec() = std::move(_Action_exec);
        append_debug_info_item(std::move(_debug_info));
    }
}

void DriverPool::append_debug_agent_detach(const iagnt::AgentIdType &agentid, const iagnt::AgentIdType &parent_agent_id, bool bDetach)
{
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_DEBUG_INFO())
    {
        EASY_FUNCTION(profiler::colors::DarkRed)
        ::msg::DebugInfo::msg_Debug_Agent_attach_status _Agent_attach_status;
        _Agent_attach_status.set_attachstatus(!bDetach);
        _Agent_attach_status.set_childagentid(agentid);
        _Agent_attach_status.set_parentagentid(parent_agent_id);

        static std::atomic<uint64_t> _info_index = 1;
        _Agent_attach_status.set_infoindex(_info_index++);

        ::msg::DebugInfo::msg_Debug_Info _debug_info;
        _debug_info.set_messagecode(::msg::DebugInfo::E_DEBUG_MESSAGECODE_AGENT_ATTACH_STATUS);
        _debug_info.set_agentid(agentid);

        _debug_info.set_doeconfigsig(m_doeConfigSig);
        _debug_info.set_doeinstsignature(m_doeInstSignature);

        _debug_info.set_timestamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
        _debug_info.set_sim_time(geactorhub::ConfigManager::getInstance().sim_timestamp());
        *_debug_info.mutable_agent_attach_status() = std::move(_Agent_attach_status);
        append_debug_info_item(std::move(_debug_info));
    }
}

void DriverPool::append_debug_agentInfo(const iagnt::Instagent *_pAgent)
{
    if(_pAgent == nullptr)
    {
        return;
    }

    if(runningmode::RunningModeConfig::getInstance().should_collect_agent_info_record())
    {
        const auto &agent_key = _pAgent->agentKey();
        const auto &agent_id = _pAgent->agentId();
        const auto &agent_iffcode = _pAgent->iffcode();
        const auto &agent_agentlabels = _pAgent->agentLabel();
        const auto &agent_clusterCodesjsa = _pAgent->clusterCodesjsa();
        const auto &asmParentPath = _pAgent->asmParentPath();
        const auto &agentName = _pAgent->agentName();

        EASY_FUNCTION(profiler::colors::DarkRed)
        ::msg::DebugInfo::msg_Debug_Agent_info _Agent_info;
        _Agent_info.set_agentid(agent_id);
        _Agent_info.set_agentkey(agent_key.toStdString());
        _Agent_info.set_agentiffcode(agent_iffcode.toStdString());
        _Agent_info.set_agentlabel(agent_agentlabels.toStdString());
        _Agent_info.set_agentclustercodes(agent_clusterCodesjsa.join("|").toStdString());
        _Agent_info.set_agentasmparentpath(asmParentPath.toStdString());
        _Agent_info.set_agentname(agentName.toStdString());


        static std::atomic<uint64_t> _info_index = 1;
        _Agent_info.set_infoindex(_info_index++);

        ::msg::DebugInfo::msg_Debug_Info _debug_info;
        _debug_info.set_messagecode(::msg::DebugInfo::E_DEBUG_MESSAGECODE_AGENT_INFO);
        _debug_info.set_agentid(agent_id);

        _debug_info.set_doeconfigsig(m_doeConfigSig);
        _debug_info.set_doeinstsignature(m_doeInstSignature);

        _debug_info.set_timestamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
        _debug_info.set_sim_time(geactorhub::ConfigManager::getInstance().sim_timestamp());
        *_debug_info.mutable_agent_info() = std::move(_Agent_info);
        append_debug_info_item(std::move(_debug_info));
    }
}

void DriverPool::publish_debug_info_var()
{
    if(runningmode::RunningModeConfig::getInstance().should_publish_record_stream())
    {
        EASY_FUNCTION(profiler::colors::DarkRed)
        auto status = m_peventDriver->running_status();
        if(eventutils::E_RUNNING_STATUS_TYPE_START != status &&
            eventutils::E_RUNNING_STATUS_TYPE_RESUME != status)
        {
            return;
        }

        ::msg::DebugInfo::msg_Debug_Info_Array debug_infos_to_send;
        {
            QWriteLocker locker(&m_debug_infos_mutex);
            if(m_debug_infos.debug_info_size() == 0)
            {
                return;
            }
            m_debug_infos.set_packindex(m_debug_infos_index);
            m_debug_infos_index++;
            debug_infos_to_send.Swap(&m_debug_infos);
        }
        gaeactorcomm::GaeactorComm::getInstance().sendProtobufData(m_publish_channel_debug_info, debug_infos_to_send);
    }
}

void DriverPool::collect_debugl_ooda_data_callback(const gaeacomm::ConnectionRedis::tagOODAItem &_oodadata)
{
    if(_oodadata.m_process_type == gaeacomm::ConnectionRedis::E_OODA_PROCESS_TYPE_REMOVE)
    {
        LAVIC_GAEA841_TRACE_STREAM << "[GAEA-841][ooda_remove] driverpool_debug_callback"
                  << " src=" << _oodadata.src.toStdString()
                  << " dst=" << _oodadata.dst.toStdString()
                  << " type=" << _oodadata.ooda_type.toStdString()
                  << " debug_enabled=" << (runningmode::RunningModeConfig::getInstance().get_MODE_USING_DEBUG_INFO() ? 1 : 0)
                  << " sim=" << ConfigManager::getInstance().sim_timestamp()
                  << std::endl;
        dispatch_ooda_remove_echo_direct(_oodadata);
    }
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_DEBUG_INFO())
    {
        EASY_FUNCTION(profiler::colors::DarkRed)
        ::msg::DebugInfo::msg_Debug_OODA _ooda;
        _ooda.set_src(_oodadata.src.toStdString());
        _ooda.set_dst(_oodadata.dst.toStdString());
        _ooda.set_oodatype(_oodadata.ooda_type.toStdString());
        _ooda.set_ooda_simtimestamp(ConfigManager::getInstance().sim_timestamp());

        _ooda.set_src_lon(_oodadata.src_lon);
        _ooda.set_src_lat(_oodadata.src_lat);
        _ooda.set_src_hgt(_oodadata.src_hgt);
        _ooda.set_src_ref(_oodadata.src_ref);
        _ooda.set_src_sim_timestamp(_oodadata.src_sim_timestamp);

        _ooda.set_dst_lon(_oodadata.dst_lon);
        _ooda.set_dst_lat(_oodadata.dst_lat);
        _ooda.set_dst_hgt(_oodadata.dst_hgt);
        _ooda.set_dst_ref(_oodadata.dst_ref);
        _ooda.set_dst_sim_timestamp(_oodadata.dst_sim_timestamp);

        static std::atomic<uint64_t> _info_index = 1;
        _ooda.set_infoindex(_info_index++);

        ::msg::DebugInfo::msg_Debug_Info _debug_info;
        _debug_info.set_messagecode(::msg::DebugInfo::E_DEBUG_MESSAGECODE_OODA);
        _debug_info.set_agentid(0);

        _debug_info.set_doeconfigsig(m_doeConfigSig);
        _debug_info.set_doeinstsignature(m_doeInstSignature);

        _debug_info.set_timestamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
        _debug_info.set_sim_time(geactorhub::ConfigManager::getInstance().sim_timestamp());
        *_debug_info.mutable_ooda_info() = std::move(_ooda);
        append_debug_info_item(std::move(_debug_info));
    }
}

void DriverPool::trans_custom_info(const msg::CustomTransInfo::msg_Agent_Trans_Array *pData)
{
    if(m_custom_msgframe_processor)
    {
        ::msg::CustomTransInfo::msg_Agent_Trans_Array pData_tmp;
        pData_tmp.set_messagecode(pData->messagecode());
        pData_tmp.set_agentid(pData->agentid());
        if(pData->messagecode() == ::msg::CustomTransInfo::E_MESSAGE_CODE_DETECTED_TARGETLIST)
        {
            for(int i = 0; i < pData->elements_size();i++)
            {
                const ::msg::CustomTransInfo::msg_Trans_Element &_msg_Trans_Element = pData->elements(i);
                if(_msg_Trans_Element.datatype() == ::msg::CustomTransInfo::E_DATATYPE_DOUBLE_TWO_DIMENSINAL_ARRAY)
                {
                    auto agentid = QString::fromStdString(_msg_Trans_Element.arraycontent().agentid()).toULongLong();
                    auto sensingmod_sig = QString::fromStdString(_msg_Trans_Element.arraycontent().sensingmod_sig()).toULongLong();

                    std::cout<<"---- recv targetlist "<<agentid <<" "<<sensingmod_sig<<" "<<_msg_Trans_Element.arraycontent().detect_target_ids().msg_targets_size()<<"\n";
                    QPair<UINT64,UINT64> pair = qMakePair(agentid, sensingmod_sig);
                    {
                        QWriteLocker locker(&m_agentsensingmedias_mutex);
                        auto itor = m_agentsensingmedias.find(pair);
                        if(itor != m_agentsensingmedias.end())
                        {
                            std::tuple<bool,std::map<INT32, bool>> &val = itor->second;
                            std::map<INT32, bool>& targetlist = std::get<1>(val);
                            auto &targets_list = _msg_Trans_Element.arraycontent().detect_target_ids();
                            if(targets_list.msg_targets_size() == 0)
                            {
                                targetlist.clear();
                            }
                            else
                            {
                                ////////////////////////////////////////
                                // record old_target_lsit
                                std::set<INT32> old_targetid_clear_list;
                                auto val_itor = targetlist.begin();
                                while(val_itor != targetlist.end())
                                {
                                    old_targetid_clear_list.insert(val_itor->first);
                                    val_itor++;
                                }
                                ////////////////////////////////////////
                                // update new come list to record_target_lsit. and remove the reserve target from old_target_lsit

                                for(int index = 0; index < targets_list.msg_targets_size(); index++)
                                {
                                    auto targetid_item = targets_list.msg_targets(index);
                                    // update new come list to record_target_lsit.
                                    auto new_select_itor = std::find_if(targetlist.begin(),
                                                                        targetlist.end(),[&targetid_item](const std::map<INT32, bool>::value_type &vt)
                                                                        {
                                                                            return vt.first == targetid_item;
                                                                        });
                                    if(new_select_itor == targetlist.end())
                                    {
                                        targetlist.insert(std::make_pair(targetid_item,false));
                                    }
                                    // remove the reserve target from old_target_lsit
                                    auto reserve_target_itor = std::find_if(old_targetid_clear_list.begin(),
                                                                            old_targetid_clear_list.end(),[&targetid_item](const std::set<INT32>::value_type &vt)
                                                                            {
                                                                                return vt == targetid_item;
                                                                            });
                                    if(reserve_target_itor != old_targetid_clear_list.end())
                                    {
                                        old_targetid_clear_list.erase(targetid_item);
                                    }
                                }
                                auto old_targetid_list_itor = old_targetid_clear_list.begin();
                                while(old_targetid_list_itor != old_targetid_clear_list.end())
                                {
                                    // remove old invalied target
                                    auto invaliedtarget = *old_targetid_list_itor;
                                    auto old_clear_itor = std::find_if(targetlist.begin(),
                                                                       targetlist.end(),[&invaliedtarget](const std::map<INT32, bool>::value_type &vt)
                                                                       {
                                                                           return vt.first == invaliedtarget;
                                                                       });
                                    if(old_clear_itor != targetlist.end())
                                    {
                                        targetlist.erase(old_clear_itor);
                                    }
                                    old_targetid_list_itor++;
                                }
                            }
                        }
                    }
                }
            }
        }
        else if(pData->messagecode() == ::msg::CustomTransInfo::E_MESSAGE_CODE_PPI ||
                 pData->messagecode() == ::msg::CustomTransInfo::E_MESSAGE_CODE_TARGET_INFO)
        {
            for(int i = 0; i < pData->elements_size();i++)
            {
                const ::msg::CustomTransInfo::msg_Trans_Element &_msg_Trans_Element = pData->elements(i);
                if(_msg_Trans_Element.datatype() == ::msg::CustomTransInfo::E_DATATYPE_DOUBLE_TWO_DIMENSINAL_ARRAY)
                {
                    auto agentid = QString::fromStdString(_msg_Trans_Element.arraycontent().agentid()).toULongLong();
                    auto sensingmod_sig = QString::fromStdString(_msg_Trans_Element.arraycontent().sensingmod_sig()).toULongLong();
                    QPair<UINT64,UINT64> pair = qMakePair(agentid, sensingmod_sig);
                    {
                        QReadLocker locker(&m_agentsensingmedias_mutex);
                        auto itor = m_agentsensingmedias.find(pair);
                        if(itor != m_agentsensingmedias.end())
                        {
                            const std::tuple<bool,std::map<INT32, bool>> &val = itor->second;
                            if(std::get<0>(val))
                            {
                                *pData_tmp.add_elements() = std::move(_msg_Trans_Element);
                            }
                        }
                    }
                }
            }
        }
        else
        {
            for(int i = 0; i < pData->elements_size();i++)
            {
                const ::msg::CustomTransInfo::msg_Trans_Element &_msg_Trans_Element = pData->elements(i);
                *pData_tmp.add_elements() = std::move(_msg_Trans_Element);
            }
        }
        if(pData_tmp.elements_size() != 0)
        {
            tagEventCostomMsgFrameItem _tagEventCostomMsgFrameFrameItem{E_EVENT_PROCESS_TYPE_ECALPUBLISH_COSTOMMSG,
                                                                        pData->messagecode(),
                                                                        QString::fromStdString(pData->agentid()).toULongLong(),
                                                                        std::vector<std::tuple<UINT32, std::string, std::string>>(),
                                                                        std::move(pData_tmp)};
            m_custom_msgframe_processor->appendEvent(std::move(_tagEventCostomMsgFrameFrameItem));
        }
    }
}


void DriverPool::agent_state_update(const UINT64 &agentid, const QString &agentkey, const QString &patternsig,const QJsonObject& agentdatajson,const QJsonObject& patternAgentsitemobj, bool bAppend)
{
    auto get_doctrineslist=[&]()->QJsonArray
    {
        QJsonArray retlist;
        auto _agent_doctrines_itor = m_doctrines.m_agent_doctrines.find(agentid);
        if(_agent_doctrines_itor != m_doctrines.m_agent_doctrines.end())
        {
            std::vector<tagDdoctrines::tagDdoctrines_ptr> & plist = _agent_doctrines_itor->second;
            auto _plist_itor = plist.begin();
            while(_plist_itor != plist.end())
            {
                if(_plist_itor->doctrinesobj_ptr)
                {
                    retlist.push_back(*_plist_itor->doctrinesobj_ptr);
                }
                _plist_itor++;
            }
        }
        return retlist;
    };


    QJsonObject jsonobj;
    jsonobj.insert("infotype", "agent_update");
    jsonobj.insert("operatetype", bAppend);
    jsonobj.insert("gaeactorhubid", SettingsConfig::getInstance().gaeactor_hub_http_url());
    jsonobj.insert("agentid", QString::number(agentid));
    jsonobj.insert("agentkey", agentkey);
    jsonobj.insert("patternsig", patternsig);



    if(agentdatajson.contains("commStackConfig"))
    {
        jsonobj.insert("commStackConfig", agentdatajson.value("commStackConfig"));
    }
    else
    {
        jsonobj.insert("commStackConfig", QJsonObject());
    }

    if(agentdatajson.contains("cognitiveConfig"))
    {
        jsonobj.insert("cognitiveConfig", agentdatajson.value("cognitiveConfig"));
    }
    else
    {
        jsonobj.insert("cognitiveConfig", QJsonObject());
    }

    jsonobj.insert("useIb", agentdatajson.value("useIb"));

    jsonobj.insert("doctrinesconfigs", get_doctrineslist());

    if(patternAgentsitemobj.contains("iffcode"))
    {
        jsonobj.insert("iffcode", patternAgentsitemobj.value("iffcode"));
    }
    else
    {
        jsonobj.insert("iffcode", "");
    }

    if(patternAgentsitemobj.contains("clusterCodes") && patternAgentsitemobj.value("clusterCodes").isArray())
    {
        jsonobj.insert("clusterCodes", patternAgentsitemobj.value("clusterCodes"));
    }
    else
    {
        jsonobj.insert("clusterCodes", QJsonArray());
    }

    jsonobj.insert("status", "running");

    QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
    {
        //        RedisManager::getInstance().set_hash(m_pGaeactorHubManager->get_redis_gaeactorhub_channel().toStdString(), gaeacomm::ConnectionRedis::get_agent_hash_head_key(agentid).toStdString(),val.toStdString(),bAppend);

        if(m_pGaeactorHubManager)
        {
            auto val_str = val.toStdString();
            //            QWriteLocker _agent_changed_sync_data_mutex(&m_agent_changed_sync_data_mutex);
            //            auto old_index = m_agent_changed_sync_data.publish_info().sync_pack_index();
            //            *m_agent_changed_sync_data.add_array_elements() = std::move(val_str);
            //            m_agent_changed_sync_data.mutable_publish_info()->set_publish_from_id(0);
            //            m_agent_changed_sync_data.mutable_publish_info()->set_time_stamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
            //            m_agent_changed_sync_data.mutable_publish_info()->set_sync_pack_index(old_index+1);

            {
                ::msg::ProcessTransInfo::msg_Agent_Changed_array _agent_changed_sync_data;
                *_agent_changed_sync_data.add_array_elements() = val_str;
                _agent_changed_sync_data.mutable_publish_info()->set_publish_from_id(0);
                _agent_changed_sync_data.mutable_publish_info()->set_time_stamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
                _agent_changed_sync_data.mutable_publish_info()->set_sync_pack_index(0);

#ifdef USING_COMMCLUSTERSERVICE_EXPORT_LIB
                commclusterservice::CommClusterServiceManagerInterface::getInstance().deal_agent_changed_data_callback(m_pGaeactorHubManager->publish_channel_gaeactorhub_agent_changed(), &_agent_changed_sync_data);
#endif


#ifdef USING_DOCTRINESERVICE_EXPORT_LIB
                doctrineclusterservice::DoctrineClusterServiceManagerInterface::getInstance().deal_agent_changed_data_callback(m_pGaeactorHubManager->publish_channel_gaeactorhub_agent_changed(), &_agent_changed_sync_data);

#endif

#ifdef USING_COGNITIVECLUSTERSERVICE_EXPORT_LIB
                cognitiveclusterservice::CognitiveClusterServiceManagerInterface::getInstance().deal_agent_changed_data_callback(m_pGaeactorHubManager->publish_channel_gaeactorhub_agent_changed(), &_agent_changed_sync_data);

#endif

            }

            {
                QWriteLocker _agent_changed_sync_data_mutex(&m_agent_changed_sync_data_mutex);
                auto old_index = m_agent_changed_sync_data.publish_info().sync_pack_index();
                *m_agent_changed_sync_data.add_array_elements() = std::move(val_str);
                m_agent_changed_sync_data.mutable_publish_info()->set_publish_from_id(0);
                m_agent_changed_sync_data.mutable_publish_info()->set_time_stamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
                m_agent_changed_sync_data.mutable_publish_info()->set_sync_pack_index(old_index+1);
#ifdef USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB
                phylyr::CommPhysicalLayerServiceManagerInterface::getInstance().deal_agent_changed_data_callback(m_pGaeactorHubManager->publish_channel_gaeactorhub_agent_changed(), &m_agent_changed_sync_data);
                if(0 != m_agent_changed_sync_data.array_elements_size())
                {
                    m_agent_changed_sync_data.clear_array_elements();
                }
#endif
            }
        }
    }
}

QString DriverPool::get_redis_hub_key()
{
    return SettingsConfig::getInstance().gaeactor_hub_http_url();
}

void DriverPool::update_agent_locked_status_by_poi(const UINT64 &agentid, bool bLocked)
{
    //更新agent 的状态为被资源点锁住，只有资源点释放才能解锁 重新设置速度
    AgentDataDriver* pBaseDataDriver = dynamic_cast<AgentDataDriver*>(get_driver_by_agent_id(agentid));
    if(pBaseDataDriver)
    {
        pBaseDataDriver->set_locked_by_poi(bLocked);
    }
}

void DriverPool::deal_patterndata_to_create_instance(const QString &patternsig, const UINT64& agentid)
{
    //    std::cout<<"***********************************************:"<<agentid<<"\n";
    QJsonObject usingpatterndata;
    QJsonObject uisngagentdata;
    QString agentkey;

    if(!m_patternRuntimedatas.getTargetRunningData(agentid, patternsig, usingpatterndata, uisngagentdata, agentkey))
    {
        return;
    }
    deal_patterndata_to_create_instance_ex(patternsig, agentid, std::move(usingpatterndata), std::move(uisngagentdata), agentkey);
}

void DriverPool::deal_patterndata_to_create_instance_ex(const QString &patternsig, const UINT64 &agentid, QJsonObject &&usingpatterndata, QJsonObject &&uisngagentdata, const QString &agentkey)
{
    //    std::cout<<"*********************1111**************************:"<<agentid<<"\n";
    //////////////////////////////////////////////////////////////////////////////////////////////////////////////
    typedef std::vector<std::tuple<QString,QString,bool,QJsonObject>> DYNAMIC_SETTINGS_LIST;
    typedef std::tuple<bool, DYNAMIC_SETTINGS_LIST> DYNAMIC_CFG;
    auto get_Dynamics_settings=[](const QJsonObject& jsdata, const QString & able, const QString & ableDynamics)->DYNAMIC_CFG
    {
        bool bable = false;
        DYNAMIC_SETTINGS_LIST retlist;
        if(jsdata.contains(able) &&
            jsdata.value(able).isBool() &&
            jsdata.contains(ableDynamics) &&
            jsdata.value(ableDynamics).isArray())
        {
            bable = jsdata.value(able).toBool();
            auto Dynamicsarray = jsdata.value(ableDynamics).toArray();
            if(!Dynamicsarray.empty())
            {
                retlist.resize(Dynamicsarray.size());
                for(int m = 0; m < Dynamicsarray.size(); m++)
                {
                    auto Dynamicsitem = Dynamicsarray.at(m).toObject();
                    auto dynPluginName = Dynamicsitem.value("dynPluginName").toString();
                    auto dynKeyword = Dynamicsitem.value("dynKeyword").toString();
                    auto dynAsDefault = Dynamicsitem.value("dynAsDefault").toBool();
                    auto dynSettings = Dynamicsitem.value("dynSettings").toObject();
                    std::tuple<QString,QString,bool,QJsonObject> ret = std::make_tuple(std::move(dynPluginName), std::move(dynKeyword), std::move(dynAsDefault), std::move(dynSettings));
                    retlist[m] = std::move(ret);
                }
            }
        }
        return std::make_tuple(bable,std::move(retlist));
    };
    //////////////////////////////////////////////////////////////////////////////////////////////////////////////
    //获取patterndata中的动力学配置
    DYNAMIC_CFG patterndata_freelanceable = get_Dynamics_settings(usingpatterndata, "freelanceable", "freelanceableDynamics");
    DYNAMIC_CFG patterndata_locatable = get_Dynamics_settings(usingpatterndata, "locatable", "locatableDynamics");
    DYNAMIC_CFG patterndata_navigatable = get_Dynamics_settings(usingpatterndata, "navigatable", "navigatableDynamics");
    DYNAMIC_CFG patterndata_missionable = get_Dynamics_settings(usingpatterndata, "missionable", "missionableDynamics");

    //////////////////////////////////////////////////////////////////////////////////////////////////////////////
    //获取agentdata中的动力学配置
    DYNAMIC_CFG agentdata_freelanceable = get_Dynamics_settings(usingpatterndata, "freelanceable", "freelanceableDynamics");
    DYNAMIC_CFG agentdata_locatable = get_Dynamics_settings(usingpatterndata, "locatable", "locatableDynamics");
    DYNAMIC_CFG agentdata_navigatable = get_Dynamics_settings(usingpatterndata, "navigatable", "navigatableDynamics");
    DYNAMIC_CFG agentdata_missionable = get_Dynamics_settings(usingpatterndata, "missionable", "missionableDynamics");

    auto update_Dynamics_settings=[](DYNAMIC_CFG& src, DYNAMIC_CFG& dst)
    {
        bool &srcable = std::get<0>(src);
        DYNAMIC_SETTINGS_LIST & settings_src =  std::get<1>(src);
        bool &dstable = std::get<0>(dst);
        DYNAMIC_SETTINGS_LIST & settings_dst =  std::get<1>(dst);
        if(!settings_src.empty())
        {
            dstable = srcable;
            for(int m = 0; m < settings_src.size(); m++)
            {
                QString& src_dynPluginName = std::get<0>(settings_src.at(m));
                QString& src_dynKeyword = std::get<1>(settings_src.at(m));
                bool& src_dynAsDefault = std::get<2>(settings_src.at(m));
                QJsonObject& src_dynSettings = std::get<3>(settings_src.at(m));
                auto dst_itor = std::find_if(settings_dst.begin(),
                                             settings_dst.end(),[&](const std::vector<std::tuple<QString,QString,bool,QJsonObject>>::value_type &vt){
                                                 const QString& dst_dynPluginName = std::get<0>(vt);
                                                 const QString& dst_dynKeyword = std::get<1>(vt);
                                                 return (dst_dynPluginName == src_dynPluginName && dst_dynKeyword == dst_dynKeyword);
                                             });
                if(dst_itor != settings_dst.end())
                {
                    std::get<0>(*dst_itor) = src_dynPluginName;
                    std::get<1>(*dst_itor) = src_dynKeyword;
                    std::get<2>(*dst_itor) = src_dynAsDefault;
                    std::get<3>(*dst_itor) = src_dynSettings;
                }
            }
        }
    };
    //////////////////////////////////////////////////////////////////////////////////////////////////////////////
    //使用patterndata中的动力学配置 更新 agentdata中的动力学配置
    //patterndata中的动力学配置 不为空时, 遍历 patterndata中的动力学配置中每项 与 agentdata中的动力学配置中 dynPluginName 和 dynKeyword 匹配一致  更新
    update_Dynamics_settings(patterndata_freelanceable, agentdata_freelanceable);
    update_Dynamics_settings(patterndata_locatable, agentdata_locatable);
    update_Dynamics_settings(patterndata_navigatable, agentdata_navigatable);
    update_Dynamics_settings(patterndata_missionable, agentdata_missionable);
    //////////////////////////////////////////////////////////////////////////////////////////////////////////////

    auto set_Dynamics_settings=[&uisngagentdata](const QString & able, const QString & ableDynamics, DYNAMIC_CFG& dst)
    {
        bool &dstable = std::get<0>(dst);
        DYNAMIC_SETTINGS_LIST & settings_dst =  std::get<1>(dst);
        if(!settings_dst.empty())
        {
            if(uisngagentdata.contains(able) &&
                uisngagentdata.value(able).isBool() &&
                uisngagentdata.contains(ableDynamics) &&
                uisngagentdata.value(ableDynamics).isArray())
            {
                uisngagentdata.insert(able, dstable);

                QJsonArray jsarray;
                for(int m = 0; m < settings_dst.size(); m++)
                {
                    QString& dst_dynPluginName = std::get<0>(settings_dst.at(m));
                    QString& dst_dynKeyword = std::get<1>(settings_dst.at(m));
                    bool& dst_dynAsDefault = std::get<2>(settings_dst.at(m));
                    QJsonObject& dst_dynSettings = std::get<3>(settings_dst.at(m));
                    QJsonObject jsitem;
                    jsitem.insert("dynPluginName", dst_dynPluginName);
                    jsitem.insert("dynKeyword", dst_dynKeyword);
                    jsitem.insert("dynAsDefault", dst_dynAsDefault);
                    jsitem.insert("dynSettings", dst_dynSettings);
                    jsarray.append(jsitem);
                }
                uisngagentdata.insert(ableDynamics, jsarray);
            }
        }
    };
    //////////////////////////////////////////////////////////////////////////////////////////////////////////////
    // 将更新后的 agentdata中的动力学配置  更新到 agentdata中
    set_Dynamics_settings("freelanceable", "freelanceableDynamics", agentdata_freelanceable);
    set_Dynamics_settings("locatable", "locatableDynamics", agentdata_locatable);
    set_Dynamics_settings("navigatable", "navigatableDynamics", agentdata_navigatable);
    set_Dynamics_settings("missionable", "missionableDynamics", agentdata_missionable);
    //////////////////////////////////////////////////////////////////////////////////////////////////////////////

    EASY_FUNCTION(profiler::colors::Green)
    iagnt::InstagentKeys c;
    iagnt::InstagentAxnsKeys cc;

    std::unordered_map<UINT64, BaseDataDriver*> * plist = nullptr;
    {
        QWriteLocker agentruntimeDrivers_locker(&m_agentruntimeDrivers_mutex);
        auto patternAgentsid_itor = m_agentruntimeDrivers.find(patternsig);
        if(patternAgentsid_itor != m_agentruntimeDrivers.end())
        {
            plist = &patternAgentsid_itor->second;
        }
        else
        {
            m_agentruntimeDrivers.insert(std::make_pair(patternsig, std::unordered_map<UINT64, BaseDataDriver*>()));
            plist = &m_agentruntimeDrivers.at(patternsig);
        }
    }

    AgentDataDriver* pAgentDataDriver = dynamic_cast<AgentDataDriver*>(get_driver_by_agent_idstr(QString::number(agentid)));

    bool bAppendNew = false;

    if(nullptr == pAgentDataDriver)
    {
        pAgentDataDriver = new AgentDataDriver(agentid, agentkey, uisngagentdata, m_pTransTool);
        connect(pAgentDataDriver, &AgentDataDriver::removeSig, this, &DriverPool::removeSlot);

        pAgentDataDriver->set_trigger_smd_update_by_ooda_callback(std::bind(&DriverPool::trigger_smd_update_by_ooda_callback, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
        pAgentDataDriver->set_append_runningiteminfo_func_callback(std::bind(&DriverPool::appendRunningItemInfoSlot, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4, std::placeholders::_5, std::placeholders::_6));
        pAgentDataDriver->set_update_sensingmedia_func_callback(std::bind(&DriverPool::updateSensingmediaItemInfoSlot, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4, std::placeholders::_5, std::placeholders::_6));
        {
            QWriteLocker  _dataDriversMaplocker(&m_dataDriversMap_mutex);
            m_dataDriversMap.insert(std::make_pair(pAgentDataDriver->getIdStr(),pAgentDataDriver));
        }

        bAppendNew = true;
        //        std::cout<<"=============================== create new agent:"<<_id<<"\n";
    }
    else
    {
        pAgentDataDriver->initDriver();

        bAppendNew = false;
        //        std::cout<<"=============================== reuse agent:"<<_id<<"\n";
    }
    ////////////////////////////////////////////////////////////////////////////////////////////////
    QString iffcode;
    if(usingpatterndata.contains("iffcode"))
    {
        iffcode = usingpatterndata.value("iffcode").toString();
        pAgentDataDriver->setIffcode(iffcode);
    }
    ////////////////////////////////////////////////////////////////////////////////////////////////
    pAgentDataDriver->initAgentData(std::move(uisngagentdata));

    QString runningNote;
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
    {
        runningNote = usingpatterndata.value("agentNote").toString();
        if(!runningNote.isEmpty())
        {
            QStringList runningNotelst = runningNote.split("_");
            if(runningNotelst.size() == 2)
            {
                const QString &runningtype = runningNotelst.at(0);
                int32_t runningtypeval = 0.0;
                int32_t fuelstatus = 0.0;
                double fuel = 0.0;
                if (runningtype == "Arrival")
                {
                    runningtypeval = -1;
                    fuel = 30.0;
                    fuelstatus = -1;
                }
                else if (runningtype == "Departure")
                {
                    runningtypeval = 1;
                    fuel = 10.0;
                    fuelstatus = 1;
                }
                auto agent = pAgentDataDriver->get_agent();;
                if (agent)
                {
                    agent->varpool()->set_var_data<double>("fuel", fuel);
                    switch (iagnt::InstagentScriptBase::get_script_version())
                    {
                    case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
                    {
                        double runningtypeval_d = runningtypeval;
                        double fuelstatus_d = fuelstatus;
                        agent->varpool()->set_var_data<double>("runningtype",runningtypeval_d);
                        agent->varpool()->set_var_data<double>("fuelstatus", fuelstatus_d);
                    }
                    break;
                    case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
                    {
                        agent->varpool()->set_var_data<int32_t>("runningtype", runningtypeval);
                        agent->varpool()->set_var_data<int32_t>("fuelstatus", fuelstatus);
                    }
                    break;
                    default:
                        break;
                    }         
                }
            }
        }

        QString agentEntityLable = usingpatterndata.value("agentLabel").toString();
        if(!agentEntityLable.isEmpty())
        {
            auto lable_list = agentEntityLable.split("___");
            if(lable_list.size() >= 2)
            {
                auto _planeNum = lable_list.at(0);
                auto _planeType = lable_list.at(1);

                auto agent = pAgentDataDriver->get_agent();
                if(agent)
                {

                    agent->varpool()->set_var_data<QString>("planenum",_planeNum);
                    agent->varpool()->set_var_data<QString>("planetype",_planeType);
                }
            }
        }
    }

    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
    {

////////////////////////////////////////////////////////////////////////////////////////////////

#ifdef USING_TRANS_BY_ECAL
        gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateAgent_content(agentid, E_AGENT_CONTENT_TYPE_IFFCODE, "", iffcode.toStdString());
        ////////////////////////////////////////////////////////////////////////////////////////////////

        QString patternAgentsitemobj_str = aos::AosKernelCommon::json_object_to_string(usingpatterndata);
        gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateAgent_content(agentid, E_AGENT_CONTENT_TYPE_PATTERNDATA, "", patternAgentsitemobj_str.toStdString());

        const QJsonObject& _uisngagentjson = pAgentDataDriver->agentDataObj();
        //        QString pagentjson_str = aos::AosKernelCommon::json_object_to_string(_uisngagentjson);
        //        gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateAgent_content(cur_agentid, E_AGENT_CONTENT_TYPE_AGENTDATA, "", pagentjson_str.toStdString(), false);


        if(_uisngagentjson.contains("commStackConfig") && _uisngagentjson["commStackConfig"].isObject())
        {
            auto commStackConfigobj = _uisngagentjson["commStackConfig"].toObject();

            QString commStackConfigobj_str = aos::AosKernelCommon::json_object_to_string(commStackConfigobj);
            gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateAgent_content(agentid, E_AGENT_CONTENT_TYPE_COMMSTACKCONFIG, "", commStackConfigobj_str.toStdString());
        }
#else
        RedisManager::getInstance().set_hash(gaeacomm::ConnectionRedis::get_attach_hash_head_key(cur_agentid).toStdString(), PLACEHOLDER_IFFCODE_FIELD_STR,iffcode.toStdString());
        ////////////////////////////////////////////////////////////////////////////////////////////////

        QString patternAgentsitemobj_str = aos::AosKernelCommon::json_object_to_string(usingpatterndata);
        RedisManager::getInstance().set_hash(gaeacomm::ConnectionRedis::get_attach_hash_head_key(cur_agentid).toStdString(), PLACEHOLDER_PATTERN_FIELD_STR, patternAgentsitemobj_str.toStdString());
        const QJsonObject& _uisngagentjson = pAgentDataDriver->agentDataObj();
        QString pagentjson_str = aos::AosKernelCommon::json_object_to_string(_uisngagentjson);
        RedisManager::getInstance().set_hash(gaeacomm::ConnectionRedis::get_attach_hash_head_key(cur_agentid).toStdString(), PLACEHOLDER_AGENT_FIELD_STR, pagentjson_str.toStdString());


        if(_uisngagentjson.contains("commStackConfig") && _uisngagentjson["commStackConfig"].isObject())
        {
            auto commStackConfigobj = _uisngagentjson["commStackConfig"].toObject();

            QString commStackConfigobj_str = aos::AosKernelCommon::json_object_to_string(commStackConfigobj);
            RedisManager::getInstance().set_hash(gaeacomm::ConnectionRedis::get_attach_hash_head_key(cur_agentid).toStdString(), PLACEHOLDER_COMMSTACKCFG_FIELD_STR, commStackConfigobj_str.toStdString());
        }
#endif \
        ////////////////////////////////////////////////////////////////////////////////////////////////
    }

    if(usingpatterndata.contains("asmParentPath"))
    {
        auto asmParentPath = usingpatterndata.value("asmParentPath").toString();
        QStringList asmParentPathlist = asmParentPath.split("/");

        if(!asmParentPathlist.empty())
        {
            ///////////////////////////////////////////////////////////////
            /// update agents attach maps
            for(int j = 0; j < asmParentPathlist.size() - 1; j++)
            {
                UINT64 parentid = asmParentPathlist.at(j).toULongLong();
                UINT64 childid = asmParentPathlist.at(j+1).toULongLong();

                {
                    QWriteLocker _attach_relations_mutex_locker(&m_attach_relations_mutex);
                    //建立child-->attach-->parent的挂载关系
                    m_agentChildAttachParentRelations.insert(std::make_pair(childid, parentid));
                    //建立讲child 追加到 parent 的挂载列表关系中去
                    auto parentid_attach_itor = m_agentParentAttachChildRelations.find(parentid);
                    if(parentid_attach_itor != m_agentParentAttachChildRelations.end())
                    {
                        if(parentid_attach_itor->second.find(childid) == parentid_attach_itor->second.end())
                        {
                            parentid_attach_itor->second.insert(std::make_pair(childid, true));
                        }
                    }
                    else
                    {
                        std::unordered_map<UINT64,bool> childs;
                        childs.insert(std::make_pair(childid, true));
                        m_agentParentAttachChildRelations.insert(std::make_pair(parentid,std::move(childs)));
                    }
                }
            }
        }

        {
            auto build_agent_attach=[&](const UINT64& parentid,const UINT64& childid){
                ///////////////////////////////////////////////////////////////
                QJsonArray AgentUsageLabels;
                QString AgentDesc;
                QString AgentName;

                AgentDataDriver* pchildagent = dynamic_cast<AgentDataDriver*>(get_driver_by_agent_id(childid));
                if(pchildagent)
                {
                    AgentName = pchildagent->getAgentName().replace(' ',"_");
                    AgentDesc = pchildagent->getAgentDesc().replace(' ',"_");
                    for(auto item : pchildagent->AgentUsageLabelstr())
                    {
                        AgentUsageLabels.append(item);
                    }
                }
                ///////////////////////////////////////////////////////////////

#ifdef USING_TRANS_BY_ECAL

                if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
                {
                    QJsonObject jsonobj;
                    jsonobj.insert("agentName",AgentName);
                    jsonobj.insert("agentDesc",AgentDesc);
                    jsonobj.insert("agentusagelabels",AgentUsageLabels);
                    jsonobj.insert("attachstatus",true);
                    QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);
                    gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateAgent_content(parentid, E_AGENT_CONTENT_TYPE_CHILDDATA, QString::number(childid).toStdString(), val.toStdString());
                    gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateAgent_content(childid, E_AGENT_CONTENT_TYPE_PARENTDATA, QString::number(parentid).toStdString(), val.toStdString());
                }
#else
                auto set_attach_status=[&](const std::string& key, const std::string& field){
                    QJsonObject jsonobj;
                    jsonobj.insert("agentName",AgentName);
                    jsonobj.insert("agentDesc",AgentDesc);
                    jsonobj.insert("agentusagelabels",AgentUsageLabels);
                    jsonobj.insert("attachstatus",true);
                    QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);
                    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
                    {
                        RedisManager::getInstance().set_hash(key, field, val.toStdString());
                    }
                };
                ///////////////////////////////////////////////////////////////
                set_attach_status(gaeacomm::ConnectionRedis::get_attach_hash_head_key(parentid).toStdString(), gaeacomm::ConnectionRedis::get_attach_hash_field_head_key(childid).toStdString());
                set_attach_status(gaeacomm::ConnectionRedis::get_attach_hash_head_key(childid).toStdString(), gaeacomm::ConnectionRedis::get_attach_hash_head_key(parentid).toStdString());
#endif \ \
    ///////////////////////////////////////////////////////////////
                auto pParentInstagent = iagnt::InstagentPool::instance()->instagnt_or_null(parentid);
                if(pParentInstagent)
                {
                    //QMutexLocker parentagentLocker(pParentInstagent->get_instagent_mutux());
                    iagnt::Instagent::attach(pParentInstagent->instagent_id(), childid);
                }

                //                std::cout<<"*************parent : "<<parentid <<" attach child "<<childid<<"\n";

            };
            ///////////////////////////////////////////////////////////////
            /// build agents attach releation by agents attach maps

            QReadLocker _attach_relations_mutex_locker(&m_attach_relations_mutex);
            auto agentChildAttachParent_itor = m_agentChildAttachParentRelations.find(agentid);
            if(agentChildAttachParent_itor != m_agentChildAttachParentRelations.cend())
            {
                UINT64 childid = agentChildAttachParent_itor->first;
                UINT64 parentid = agentChildAttachParent_itor->second;
                build_agent_attach(parentid, childid);
            }

            auto _agentParentAttachChildRelations_itor = m_agentParentAttachChildRelations.find(agentid);
            if(_agentParentAttachChildRelations_itor != m_agentParentAttachChildRelations.cend())
            {
                std::unordered_map<UINT64,bool> & childlist = _agentParentAttachChildRelations_itor->second;
                UINT64 parentid = agentid;
                auto childlist_itor = childlist.begin();
                while(childlist_itor != childlist.end())
                {
                    UINT64 childid = childlist_itor->first;
                    build_agent_attach(parentid, childid);
                    childlist_itor++;
                }
            }
        }
    }

    pAgentDataDriver->initPatternData(std::move(usingpatterndata));


    //////////////////////////////////////////////////////////////////////////////////////////////////
    {
        auto varnames = pAgentDataDriver->get_agent()->vardefs()->varkeywords();
        for (auto varname : varnames)
        {
            auto vardef = pAgentDataDriver->get_agent()->vardefs()->vardef_or_null(varname);
            if (vardef)
            {
                switch (vardef->varType())
                {
                case iagnt::AGENT_VARDEF_NUMBER:
                {

                    double value = 0.0;
                    if(pAgentDataDriver->get_agent()->varpool()->get_var_data<double>(varname, value))
                    {
                        if(vardef->stdCode() == "resolutionratio")
                        {
                            m_resolutionratio = value;
                        }
                        else if(vardef->stdCode() == "dectecprecision")
                        {
                            m_dectecprecision = value;
                        }
                    }

                } break;
                case iagnt::AGENT_VARDEF_INTEGER:
                {
                    int32_t value = 0.0;
                    if(pAgentDataDriver->get_agent()->varpool()->get_var_data<int32_t>(varname, value))
                    {
                        if(vardef->stdCode() == "resolutionratio")
                        {
                            m_resolutionratio = value;
                        }
                        else if(vardef->stdCode() == "dectecprecision")
                        {
                            m_dectecprecision = value;
                        }
                    }
                } break;
                case iagnt::AGENT_VARDEF_STRING:
                {
                } break;
                default:
                    break;
                }
            }
        }
    }

    //////////////////////////////////////////////////////////////////////////////////////////////////
    bool bcriterion = false;




    auto deal_bcriterion=[&](const tagCriterions::tagCriterionsSummary& _criterionsSummary,
                               std::unordered_map<QString, tagCriterions::tagAgentsCriterionsListExpr> &_agent_criterions,
                               std::unordered_map<QString, tagCriterions::tagCriterionsAgentsExpr> & _criterions_agent,
                               bool bentering)
    {
        if(!_criterionsSummary.m_criterionSummaryExpr.isEmpty())
        {
            auto match_criterions=[&](const QString& criterionsAgentKeyWord)
            {
                if(_agent_criterions.find(criterionsAgentKeyWord) != _agent_criterions.end())
                {
                    tagCriterions::tagAgentsCriterionsListExpr &_tagAgentsCriterionsListExpr = _agent_criterions.at(criterionsAgentKeyWord);

                    std::list<tagCriterions::tagCriterionsExpr *> &agent_criterionsExprsList = _tagAgentsCriterionsListExpr.criterionsExprsList;
                    if(!agent_criterionsExprsList.empty())
                    {
                        if(bentering)
                        {
                            pAgentDataDriver->init_enteringcriterions(agent_criterionsExprsList);
                        }
                        else
                        {
                            pAgentDataDriver->init_exitingcriterions(agent_criterionsExprsList);
                        }
                        bcriterion = true;

                        _tagAgentsCriterionsListExpr.usingAgents.insert(agentid);
                        auto agent_criterionsExprsList_itor = agent_criterionsExprsList.begin();
                        while(agent_criterionsExprsList_itor != agent_criterionsExprsList.end())
                        {
                            auto _enteringcriterions_agent_itor = _criterions_agent.find((*agent_criterionsExprsList_itor)->m_criterionKeyword);
                            if(_enteringcriterions_agent_itor != _criterions_agent.end())
                            {
                                _enteringcriterions_agent_itor->second.usingAgents.insert(agentid);
                            }
                            agent_criterionsExprsList_itor++;
                        }
                    }
                }
            };
            match_criterions("Agent_*");
            if(!bcriterion)
            {
                match_criterions( "AgentId_Target_"+QString::number(agentid));
            }
            if(!bcriterion)
            {
                match_criterions("AgentLabel_Target_"+pAgentDataDriver->get_agent()->agentLabel());
            }
        }
    };
    deal_bcriterion(m_ScenarioLifecycleCtrls.m_criterions.m_enteringcriterionsSummary,
                    m_ScenarioLifecycleCtrls.m_criterions.m_agent_enteringcriterions,
                    m_ScenarioLifecycleCtrls.m_criterions.m_enteringcriterions_agent,
                    true);

    deal_bcriterion(m_ScenarioLifecycleCtrls.m_criterions.m_exitingcriterionsSummary,
                    m_ScenarioLifecycleCtrls.m_criterions.m_agent_exitingcriterions,
                    m_ScenarioLifecycleCtrls.m_criterions.m_exitingcriterions_agent,
                    false);

    if(bcriterion)
    {
        UINT64 _eventId = gng::GengineCommon::generate_random_positive_uint64();

        register_criterion_repeat_period_event(agentid,_eventId);
        {
            QWriteLocker locker(&m_criterions_eventids_mutex);
            m_criterions_eventids.insert(std::make_pair(agentid, _eventId));
        }
    }
    ////////////////////////////////////////////////////////////////////////////////////////////////
    register_action_repeat_period_event(pAgentDataDriver, runningNote);
    ///////////////////////////////////////////////////////////////////////////////////////

    if(pAgentDataDriver)
    {
        if(bAppendNew)
        {
            {
                QWriteLocker locker(&m_agentdataDrivers_mutex);
                auto itor = m_agentDataDrivers.find(agentkey);
                if(itor != m_agentDataDrivers.end())
                {
                    std::unordered_map<UINT64,BaseDataDriver*> &driverslist = itor->second;
                    driverslist.insert(std::make_pair(pAgentDataDriver->id(),pAgentDataDriver));

                }
                else
                {
                    std::unordered_map<UINT64,BaseDataDriver*> driverslist;
                    driverslist.insert(std::make_pair(pAgentDataDriver->id(),pAgentDataDriver));
                    m_agentDataDrivers.insert(std::make_pair(agentkey, std::move(driverslist)));
                }
            }
            m_agentDrivers.push_back(pAgentDataDriver);

            {
                QWriteLocker agentruntimeDriverslocker(&m_agentruntimeDrivers_mutex);
                if(plist)
                {
                    plist->insert(std::make_pair(pAgentDataDriver->id(),pAgentDataDriver));
                }
            }
        }
        {
            QWriteLocker locker(&m_agentDrivers_mutex);
            auto _agentDrivers_itor = std::find_if(m_agentDrivers.begin(),
                                                   m_agentDrivers.end(),[&](const std::list<BaseDataDriver*> ::value_type &vt){
                                                       return vt == pAgentDataDriver;
                                                   });
            if(_agentDrivers_itor != m_agentDrivers.end())
            {
                m_agentDrivers.erase(_agentDrivers_itor);
            }
            m_agentDrivers.push_back(pAgentDataDriver);
        }

        {
            //std::cout<<"=============================== create new agent:"<<_id<<"\n";
            agent_state_update(agentid, agentkey, patternsig, pAgentDataDriver->agentDataObj(), pAgentDataDriver->patternDataObj(), true);
        }
    }
}

double DriverPool::runningspeed() const
{
    return ConfigManager::getInstance().runningspeed();
}

UINT64 DriverPool::runtime_control_generation() const
{
    return m_runtime_control_generation.load();
}

UINT64 DriverPool::step_dispatch_runtime_control_generation() const
{
    return m_step_dispatch_runtime_control_generation.load();
}

void DriverPool::interrupt_current_step_batch()
{
    m_runtime_control_generation.fetch_add(1);
    clear_runtime_backlog();
}

void DriverPool::clear_runtime_backlog(bool forceStepComplete)
{
    if(m_pStepProcessor)
    {
        m_pStepProcessor->interrupt_current_step_batch(forceStepComplete);
    }
    if(m_deal_event_processor)
    {
        m_deal_event_processor->discard_pending_events();
    }
    if(m_p_action_event_processor)
    {
        m_p_action_event_processor->clearEvents();
    }
    if(m_p_heartbeat_event_processor)
    {
        m_p_heartbeat_event_processor->clearEvents();
    }
    if(m_ecal_frame_processor)
    {
        m_ecal_frame_processor->clearEvents();
    }
#ifndef USING_GENERATE_EVENTS_ONLY_BY_TRIGGER_REFRESH_MANAUAL
    if(m_generate_secondary_event_processor)
    {
        m_generate_secondary_event_processor->discard_pending_events();
    }
#endif
    tagEventDealItem discarded_event;
    while(m_event_generate_direct_queues.try_dequeue(discarded_event))
    {
    }
    if(m_pTransTool)
    {
        m_pTransTool->clearRuntimeBuffers();
    }
}

void DriverPool::setRunningspeed(double newRunningspeed)
{
    interrupt_current_step_batch();
    ConfigManager::getInstance().setRunningspeed(newRunningspeed);
    update_timer_freq(newRunningspeed);
    //同步调整 定时器的 定时时间 根据 仿真速度
    m_peventDriver->set_speed_coeff(newRunningspeed);


    m_pStepEventDriver->update_event_timeout(m_step_event_id, ConfigManager::getInstance().step_interval());
    auto runningStatus = m_pStepEventDriver->running_status();
    if(runningStatus == eventutils::E_RUNNING_STATUS_TYPE_START ||
        runningStatus == eventutils::E_RUNNING_STATUS_TYPE_RESUME)
    {
        m_pStepEventDriver->start_event(m_step_event_id);
    }
}

void DriverPool::setRunningstepinterval(UINT64 step_interval)
{
    SettingsConfig::getInstance().set_base_step_timeinterval(step_interval);
    setRunningspeed(ConfigManager::getInstance().runningspeed());
}

void DriverPool::setPTransTool(TransTool *newPTransTool)
{
    m_pTransTool = newPTransTool;
}

void DriverPool::init_sync_data_index()
{
    m_agent_changed_sync_data.mutable_publish_info()->set_publish_from_id(0);
    m_agent_changed_sync_data.mutable_publish_info()->set_time_stamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
    m_agent_changed_sync_data.mutable_publish_info()->set_sync_pack_index(0);

    m_agent_sensing_changed_sync_data.mutable_publish_info()->set_publish_from_id(0);
    m_agent_sensing_changed_sync_data.mutable_publish_info()->set_time_stamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
    m_agent_sensing_changed_sync_data.mutable_publish_info()->set_sync_pack_index(0);

}

// Code Anchor: vRF5pubWfj
void DriverPool::init_step_event_driver()
{
    if(m_step_event_id != 0)
    {
        m_pStepEventDriver->stop_clearevent(m_step_event_id);
    }
    m_step_event_id = gng::GengineCommon::generate_random_positive_uint64();
    eventutils::tagEventInfo eventinfo;
    eventinfo.e_update_type = eventutils::E_EVENT_UPDATE_TYPE_REPEAT_PERIOD;
    eventinfo.m_eventId = m_step_event_id;
    eventinfo.timeout = geactorhub::ConfigManager::getInstance().step_interval();
    eventinfo.bEnableAdjustSpeed = false;
    eventinfo.repeattimes = 0;
    eventinfo.peventpayload.m_eventtype = E_EVENT_TYPE_ID_STEP;
    TIMESTAMP_TYPE curtimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    eventinfo.peventpayload.m_itime = curtimestamp + SettingsConfig::getInstance().heartbeatwebInterval();

    eventparam::event_param_trigger_step *ptrigger_step = new eventparam::event_param_trigger_step(eventinfo.peventpayload.m_itime);
    if(ptrigger_step)
    {
        eventinfo.peventpayload.append_event_param_ptr(ptrigger_step, true);
    }
    m_pStepEventDriver->addevent_unrun(std::move(eventinfo));
}

void DriverPool::start_step_event_driver()
{
    m_pStepEventDriver->start_event(m_step_event_id);
}

void DriverPool::stop_step_event_driver()
{
    m_pStepEventDriver->stop_event(m_step_event_id);
}


oatpp::Object<AgentListDto> DriverPool::inputAgentData(const oatpp::Object<AgentListDto> &dto)
{
    auto result = m_jsonmapper->writeToString(dto);
    QJsonObject jsonobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));

    if(runningmode::RunningModeConfig::getInstance().get_USING_RECORD_RECEIVE_DATA())
    {
        QString subpathinfo = SettingsConfig::getInstance().get_log_dir(SettingsConfig::E_LOG_DIR_TYPE_AGENT_DATA) + "/agentdata_" + QString::number(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs())+".json";
        QDir subfileInfo(subpathinfo);
        if (!subfileInfo.exists(subpathinfo))
        {
            aos::AosKernelCommon::write_json_file_object(subpathinfo,jsonobj);
        }
    }
    bool bCache = false;
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
    {
        bCache = false;
    }
    else
    {
#ifdef USING_RECIVE_DATA_CACHE_DEAL_DATA_ORDER
        bCache = true;
#else
        bCache = false;
#endif
    }
    if(bCache)
    {
        append_http_data_input_to_deal_to_cache(E_DATA_TYPE_AGENT, std::move(jsonobj), 0, std::move(result));

    }
    else
    {
        append_http_data_input_to_deal(E_DATA_TYPE_AGENT, std::move(jsonobj), 0, std::move(result));
    }

    //std::cout<<"*************recv agent data:"<<QString::fromStdString(result).toStdString()<<"\n";

    return dto;
}

oatpp::Object<RuntimeReturnDto> DriverPool::inputRuntimeData(const oatpp::Object<RuntimeDto> &dto)
{
    auto result = m_jsonmapper->writeToString(dto);
    QJsonObject jsonobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));

    if(runningmode::RunningModeConfig::getInstance().get_USING_RECORD_RECEIVE_DATA())
    {
        QString subpathinfo =  SettingsConfig::getInstance().get_log_dir(SettingsConfig::E_LOG_DIR_TYPE_PARTTERN_DATA) + "/partterndata_" + QString::number(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs())+".json";
        QDir subfileInfo(subpathinfo);
        if (!subfileInfo.exists(subpathinfo))
        {
            aos::AosKernelCommon::write_json_file_object(subpathinfo,jsonobj);
        }
    }
    //std::cout<<"*************recv runtime data:"<<QString::fromStdString(result).toStdString()<<"\n";



    bool bCache = false;
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
    {
        bCache = false;
    }
    else
    {
#ifdef USING_RECIVE_DATA_CACHE_DEAL_DATA_ORDER
        bCache = true;
#else
        bCache = false;
#endif
    }
    if(bCache)
    {
        append_http_data_input_to_deal_to_cache(E_DATA_TYPE_RUNTIME_PREPARE, std::move(jsonobj), 0, std::move(result));
    }
    else
    {
        append_http_data_input_to_deal(E_DATA_TYPE_RUNTIME_PREPARE, std::move(jsonobj), 0, std::move(result));
    }
    auto runtimereturn = RuntimeReturnDto::createShared();
    runtimereturn->websocketUrl = SettingsConfig::getInstance().gaeactor_hub_websocket_url().toStdString();
    return runtimereturn;
}

oatpp::Object<ExperimentReturnDto> DriverPool::inputExperimentConfig(const oatpp::Object<ExperimentConfigDto> &dto)
{
    auto _ExperimentReturnDto = ExperimentReturnDto::createShared();
    //机场仿真运行模式，不支持修改
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
    {
        _ExperimentReturnDto->status = "*************recv ExperimentConfig runningmode [flight] unsupport failed";
        return _ExperimentReturnDto;
    }

    //接收到pattern 之间创建实例模式，不支持修改
    if(runningmode::RunningModeConfig::getInstance().get_USING_CREATE_BY_RUNTIMEDATA())
    {
        _ExperimentReturnDto->status = "*************recv ExperimentConfig runningmode [running by recv patterndata] unsupport failed";
        return _ExperimentReturnDto;
    }

    //已经在运行状态，不支持修改
    if(m_is_experiment_running.load())
    {
        _ExperimentReturnDto->status = "*************recv ExperimentConfig runningmode [experiment is running] unsupport failed";
        return _ExperimentReturnDto;
    }

    auto result = m_jsonmapper->writeToString(dto);
    QJsonObject jsonobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));
    if(runningmode::RunningModeConfig::getInstance().get_USING_RECORD_RECEIVE_DATA())
    {
        QString subpathinfo = SettingsConfig::getInstance().get_log_dir(SettingsConfig::E_LOG_DIR_TYPE_EXPERMENT_CFG) + "/experimentconfig_" + QString::number(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs())+".json";
        QDir subfileInfo(subpathinfo);
        if (!subfileInfo.exists(subpathinfo))
        {
            aos::AosKernelCommon::write_json_file_object(subpathinfo,jsonobj);
        }
    }
    //std::cout<<"*************recv agent data:"<<QString::fromStdString(result).toStdString()<<"\n";
    bool bCache = false;
    {
#ifdef USING_RECIVE_DATA_CACHE_DEAL_DATA_ORDER
        bCache = true;
#else
        bCache = false;
#endif
    }
    if(bCache)
    {
        append_http_data_input_to_deal_to_cache(E_DATA_TYPE_EXPERIMENTCONFIG, std::move(jsonobj), 0, std::move(result));
        trigger_input_cachedata_to_deal(E_DATA_TYPE_AGENT, false);
    }
    else
    {
        append_http_data_input_to_deal(E_DATA_TYPE_EXPERIMENTCONFIG, std::move(jsonobj), 0, std::move(result));
    }

    _ExperimentReturnDto->status = "apply successed\n";
    return _ExperimentReturnDto;
}

oatpp::Object<ExperimentReturnDto> DriverPool::inputExperimentStart(const oatpp::Object<ExperimentStartDto> &dto)
{
    auto _ExperimentReturnDto = ExperimentReturnDto::createShared();
    //机场仿真运行模式，不支持此项启动操作
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
    {
        _ExperimentReturnDto->status = "*************recv ExperimentStart runningmode unsupport failed";
        return _ExperimentReturnDto;
    }
    std::string operate = dto->operate;
    //接收到pattern 之间创建实例模式，不支持此项启动操作
    if(operate != "appendToRun")
    {
        //接收到实验修改数据后，直接启动创建启动实例运行模式，不支持此项启动操作
        if(runningmode::RunningModeConfig::getInstance().get_USING_EXPERIMENT_AUTO_START())
        {
            _ExperimentReturnDto->status = "*************recv ExperimentStart runningmode [experment auto start] unsupport failed";
            return _ExperimentReturnDto;
        }

        if(runningmode::RunningModeConfig::getInstance().get_USING_CREATE_BY_RUNTIMEDATA())
        {
            _ExperimentReturnDto->status = "*************recv ExperimentStart runningmode [running by recv patterndata] unsupport failed";
            return _ExperimentReturnDto;
        }

        //已经在运行状态，且不是appendToRun指令 不支持修改
        if(m_is_experiment_running.load())
        {
            _ExperimentReturnDto->status = "*************recv ExperimentStart runningmode [experiment is running] unsupport failed";
            return _ExperimentReturnDto;
        }
    }
    if(operate == "appendToRun")
    {
        std::string doeConfigSig = dto->doeConfigSig;
        std::string doeInstSignature = dto->doeInstSignature;

        if(!doeConfigSig.empty() && !doeInstSignature.empty())
        {
            QString doeConfigSigstr = QString::fromStdString(doeConfigSig);
            if(m_ExperimentConfigs.find(doeConfigSigstr) == m_ExperimentConfigs.end())
            {
                _ExperimentReturnDto->status = "*************recv ExperimentStart runningmode [doeConfigSig unfind] unsupport failed\n";
                return _ExperimentReturnDto;
            }

            tagExperimentConfig &_tagExperimentConfig = m_ExperimentConfigs.at(doeConfigSigstr);
            if(_tagExperimentConfig.doeInstSignature !=  doeInstSignature)
            {
                _ExperimentReturnDto->status = "*************recv ExperimentStart runningmode [doeInstSignature unfind] unsupport failed\n";
                return _ExperimentReturnDto;
            }
        }

        auto result = m_jsonmapper->writeToString(dto);
        QJsonObject jsonobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));

        append_http_data_input_to_deal(E_DATA_TYPE_EXPERIMENTSTART, std::move(jsonobj), 0, std::move(result));
        _ExperimentReturnDto->status = "apply successed\n";
    }
    else
    {

#ifdef USING_RECIVE_DATA_CACHE_DEAL_DATA_ORDER
        auto result = m_jsonmapper->writeToString(dto);
        QJsonObject jsonobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));
        append_http_data_input_to_deal_to_cache(E_DATA_TYPE_EXPERIMENTSTART, std::move(jsonobj), 0, std::move(result));
        _ExperimentReturnDto->status = "apply to deal cache\n";
#else
        std::string doeConfigSig = dto->doeConfigSig;
        std::string doeInstSignature = dto->doeInstSignature;

        if(!doeConfigSig.empty() && !doeInstSignature.empty())
        {
            QString doeConfigSigstr = QString::fromStdString(doeConfigSig);
            if(m_ExperimentConfigs.find(doeConfigSigstr) == m_ExperimentConfigs.end())
            {
                _ExperimentReturnDto->status = "*************recv ExperimentStart runningmode [doeConfigSig unfind] unsupport failed\n";
                return _ExperimentReturnDto;
            }

            tagExperimentConfig &_tagExperimentConfig = m_ExperimentConfigs.at(doeConfigSigstr);
            if(_tagExperimentConfig.doeInstSignature !=  doeInstSignature)
            {
                _ExperimentReturnDto->status = "*************recv ExperimentStart runningmode [doeInstSignature unfind] unsupport failed\n";
                return _ExperimentReturnDto;
            }
        }

        auto result = m_jsonmapper->writeToString(dto);
        QJsonObject jsonobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));

        append_http_data_input_to_deal(E_DATA_TYPE_EXPERIMENTSTART, std::move(jsonobj), 0, std::move(result));
        _ExperimentReturnDto->status = "apply successed\n";
#endif
    }
    return _ExperimentReturnDto;

}

oatpp::Object<ExperimentDataReturnDto> DriverPool::inputExperimentDataQuery(const oatpp::Object<ExperimentStartDto> &dto)
{
    std::string doeConfigSig = dto->doeConfigSig;
    std::string doeInstSignature = dto->doeInstSignature;

    auto buildData=[&]( const QString& _doeInstSignature , const DoeInstPatternDataInfo & _DoeInstPatternDataInfo, QJsonObject &experimentData){

        experimentData.insert("doeInstSignature", _doeInstSignature);
        auto itor = std::find_if(m_ExperimentConfigs.begin(),
                                 m_ExperimentConfigs.end(),[&_doeInstSignature](const std::unordered_map<QString, tagExperimentConfig>::value_type &vt)
                                 {
                                     return vt.second.doeInstSignature == _doeInstSignature.toStdString();
                                 });
        if(itor != m_ExperimentConfigs.end())
        {
            tagExperimentConfig &_tagExperimentConfig = itor->second;
            experimentData.insert("experimentConfig",_tagExperimentConfig.m_original_obj);
        }
        ///////////////////////////////////////////////////////////////////////////////////////////
        QJsonArray patternDatas;
        auto patternDatas_itor = _DoeInstPatternDataInfo.m_patternDatas.begin();
        while(patternDatas_itor != _DoeInstPatternDataInfo.m_patternDatas.end())
        {
            const patternDataInfo &_patternDataInfo = patternDatas_itor->second;
            ///////////////////////////////////////////////////////////////////////////////////////////

            QJsonObject runtimedata;
            runtimedata.insert("patternSig", _patternDataInfo.patterndatasig);
            ///////////////////////////////////////////////////////////////////////////////////////////
            QJsonArray patternAgents;
            for(int index = 0; index < _patternDataInfo.m_list_patternAgents.size(); index++)
            {
                QJsonObject agentinstancedatainfo;
                agentinstancedatainfo.insert("patterndata",_patternDataInfo.m_list_patternAgents.at(index));

                auto _patternAgents_itor = std::find_if(_patternDataInfo.patternAgents.begin(),
                                                        _patternDataInfo.patternAgents.end(),[&index](const std::unordered_map<UINT64, agentInstanceDataInfo>::value_type &vt){
                                                            return vt.second.m_patternIndex == index;
                                                        });
                if(_patternAgents_itor != _patternDataInfo.patternAgents.end())
                {
                    agentinstancedatainfo.insert("agentdata",_patternAgents_itor->second.m_agentData);
                }
                else
                {
                    agentinstancedatainfo.insert("agentdata",QJsonObject());
                }

                patternAgents.append(agentinstancedatainfo);
            }
            runtimedata.insert("patternAgents", patternAgents);
            ///////////////////////////////////////////////////////////////////////////////////////////
            QJsonArray timelines;
            for(auto item:_patternDataInfo.m_list_timelines)
            {
                timelines.append(item);
            }
            runtimedata.insert("timelines", timelines);
            ///////////////////////////////////////////////////////////////////////////////////////////
            patternDatas.push_back(runtimedata);
            experimentData.insert("patternDatas",patternDatas);
            patternDatas_itor++;
        }
    };
    QJsonArray experimentDataArray;

    if(!doeInstSignature.empty())
    {
        std::optional<DoeInstPatternDataInfo> val = m_patternRuntimedatas.getDoeInstPatternDataInfo(QString::fromStdString(doeInstSignature));
        if(val.has_value())
        {
            const QString& _doeInstSignature = QString::fromStdString(doeInstSignature);
            const DoeInstPatternDataInfo & _DoeInstPatternDataInfo = val.value();
            QJsonObject experimentData;
            buildData(_doeInstSignature, _DoeInstPatternDataInfo, experimentData);
            experimentDataArray.push_back(experimentData);
        }
    }
    else
    {
        std::unordered_map<QString,DoeInstPatternDataInfo> vals = m_patternRuntimedatas.getDoeInstPatternDataInfos();
        auto vals_itor = vals.begin();
        while(vals_itor != vals.end())
        {
            const QString& _doeInstSignature = vals_itor->first;
            DoeInstPatternDataInfo & _DoeInstPatternDataInfo = vals_itor->second;
            QJsonObject experimentData;
            buildData(_doeInstSignature, _DoeInstPatternDataInfo, experimentData);
            experimentDataArray.push_back(experimentData);
            vals_itor++;
        }
    }
    QJsonObject resultObj;
    resultObj.insert("experimentDatas",experimentDataArray);    

    oatpp::String str = aos::AosKernelCommon::json_object_to_string(resultObj).toStdString();
    oatpp::Object<ExperimentDataReturnDto> result = m_jsonmapper->readFromString<oatpp::Object<ExperimentDataReturnDto>>(str);
    return result;
}

oatpp::Object<DoctrinesConfigDto> DriverPool::inputDoctrinesConfig(const oatpp::Object<DoctrinesConfigDto> &dto)
{
    auto result = m_jsonmapper->writeToString(dto);
    QJsonObject jsonobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));
    if(runningmode::RunningModeConfig::getInstance().get_USING_RECORD_RECEIVE_DATA())
    {
        QString subpathinfo = SettingsConfig::getInstance().get_log_dir(SettingsConfig::E_LOG_DIR_TYPE_DOCTRINES_CFG) + "/doctrinesconfig_" + QString::number(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs())+".json";
        QDir subfileInfo(subpathinfo);
        if (!subfileInfo.exists(subpathinfo))
        {
            aos::AosKernelCommon::write_json_file_object(subpathinfo,jsonobj);
        }
    }
    //std::cout<<"*************recv agent data:"<<QString::fromStdString(result).toStdString()<<"\n";
    bool bCache = false;
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
    {
        bCache = false;
    }
    else
    {
#ifdef USING_RECIVE_DATA_CACHE_DEAL_DATA_ORDER
        bCache = true;
#else
        bCache = false;
#endif
    }
    if(bCache)
    {
        append_http_data_input_to_deal_to_cache(E_DATA_TYPE_DOCTRINESCONFIG, std::move(jsonobj), 0, std::move(result));
    }
    else
    {
        append_http_data_input_to_deal(E_DATA_TYPE_DOCTRINESCONFIG, std::move(jsonobj), 0, std::move(result));
    }
    return dto;
}

oatpp::Object<TransReturnDto> DriverPool::inputAgentInfoTrans(const oatpp::Object<TransDto>& dto)
{
    auto ret = TransReturnDto::createShared();
    ret->agentId = dto->agentId;
    ret->sensingmediamodsig = dto->sensingmediamodsig;
    ret->transswitch = dto->transswitch;
    ret->bset = dto->bset;
    ret->curselectTargetId = -1;
    auto result = m_jsonmapper->writeToString(dto);
    QJsonObject jsonobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));
    if(jsonobj.contains("agentId") && jsonobj.value("agentId").isString() &&
        jsonobj.contains("sensingmediamodsig") && jsonobj.value("sensingmediamodsig").isString()&&
        jsonobj.contains("transswitch") && jsonobj.value("transswitch").isBool() &&
        jsonobj.contains("bset") && jsonobj.value("bset").isBool())
    {
        auto agentId = jsonobj.value("agentId").toString().toULongLong();
        auto sensingmediamodsig = jsonobj.value("sensingmediamodsig").toString().toULongLong();


        ret->detectedTargetIds = oatpp::Vector<oatpp::Int32>::createShared();
        {
            QReadLocker locker(&m_agentsensingmedias_mutex);
            QPair<UINT64,UINT64> pair = qMakePair(agentId, sensingmediamodsig);
            auto itor = m_agentsensingmedias.find(pair);
            if(itor != m_agentsensingmedias.end())
            {
                if(dto->bset)
                {
                    E_DATA_TYPE eDataType = E_DATA_TYPE_SWITCHTRANS;
                    append_http_data_input_to_deal(std::move(eDataType), std::move(jsonobj), 0, std::move(result));
                }

                const std::tuple<bool,std::map<INT32, bool>> &val = itor->second;
                const std::map<INT32, bool>& targetlist = std::get<1>(val);
                auto val_itor = targetlist.begin();
                while(val_itor != targetlist.end())
                {
                    ret->detectedTargetIds->push_back(val_itor->first);
                    if(val_itor->second)
                    {
                        ret->curselectTargetId = val_itor->first;
                    }
                    val_itor++;
                }
                ret->statuserror = "succeed";
            }
            else
            {
                ret->statuserror = "failed unfind";
            }
        }
    }
    return ret;
}

oatpp::Object<TransTargetReturnDto> DriverPool::inputAgentInfoTransTarget(const oatpp::Object<TransTargetDto>& dto)
{
    auto ret = TransTargetReturnDto::createShared();
    ret->agentId = dto->agentId;
    ret->sensingmediamodsig = dto->sensingmediamodsig;
    ret->selecttargetid = dto->selecttargetid;
    ret->curselectTargetId = -1;
    auto result = m_jsonmapper->writeToString(dto);
    QJsonObject jsonobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));
    if(jsonobj.contains("agentId") && jsonobj.value("agentId").isString() &&
        jsonobj.contains("sensingmediamodsig") && jsonobj.value("sensingmediamodsig").isString()&&
        jsonobj.contains("selecttargetid"))
    {
        auto agentId = jsonobj.value("agentId").toString().toULongLong();
        auto sensingmediamodsig = jsonobj.value("sensingmediamodsig").toString().toULongLong();
        auto selecttargetid = jsonobj.value("selecttargetid").toInt();

        {
            QWriteLocker locker(&m_agentsensingmedias_mutex);
            QPair<UINT64,UINT64> pair = qMakePair(agentId, sensingmediamodsig);
            auto itor = m_agentsensingmedias.find(pair);
            if(itor != m_agentsensingmedias.end())
            {
                std::tuple<bool,std::map<INT32, bool>> &val = itor->second;
                std::map<INT32, bool>& targetlist = std::get<1>(val);

                auto new_select_itor = std::find_if(targetlist.begin(),
                                                    targetlist.end(),[&](const std::map<INT32, bool>::value_type &vt)
                                                    {
                                                        return vt.first == selecttargetid;
                                                    });
                if(new_select_itor != targetlist.end() || (new_select_itor == targetlist.end() && selecttargetid == -1))
                {
                    auto cur_select_itor = std::find_if(targetlist.begin(),
                                                        targetlist.end(),[&](const std::map<INT32, bool>::value_type &vt)
                                                        {
                                                            return vt.second;
                                                        });
                    if(cur_select_itor != targetlist.end())
                    {
                        cur_select_itor->second = false;
                    }

                    new_select_itor->second = true;
                    ret->curselectTargetId = selecttargetid;
                    E_DATA_TYPE eDataType = E_DATA_TYPE_SELECTTRANSTARGET;
                    append_http_data_input_to_deal(std::move(eDataType), std::move(jsonobj), 0, std::move(result));
                    ret->statuserror = "agent sensingmedid succeed";
                }
                else
                {
                    ret->statuserror = "target failed unfind";
                }
            }
            else
            {
                ret->statuserror = "agent sensingmedid failed unfind";
            }
        }
    }
    return ret;
}

oatpp::Object<RunningSpeedDto> DriverPool::inputRunningSpeed(const oatpp::Object<RunningSpeedDto> &dto)
{
    auto _RunningSpeedDto = RunningSpeedDto::createShared();
    _RunningSpeedDto->ctrlparam = dto->ctrlparam;
    _RunningSpeedDto->ctrltype = dto->ctrltype;
    auto result = m_jsonmapper->writeToString(dto);
    QJsonObject jsonobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));
    std::cout<<"*************recv inputRunningSpeed:"<<QString::fromStdString(result).toStdString()<<"\n";

    if(jsonobj.contains("ctrlparam") && jsonobj.value("ctrlparam").isString() &&
        jsonobj.contains("ctrltype") && jsonobj.value("ctrltype").isString())
    {
        auto ctrltype = jsonobj.value("ctrltype").toString();
        E_DATA_TYPE eDataType = E_DATA_TYPE_NULL;
        if(ctrltype == "prgctrl" )
        {
            eDataType =  E_DATA_TYPE_RUNNINGSPEED;
        }
        else if(ctrltype == "processctrl" )
        {
            eDataType =  E_DATA_TYPE_PROCESSCTRL;
        }
        else if(ctrltype == "stepintervalctrl")
        {
            eDataType =  E_DATA_TYPE_STEPINTERVALCTRL;
        }

        if(eDataType != E_DATA_TYPE_NULL)
        {
            append_http_data_input_to_deal(std::move(eDataType), std::move(jsonobj), 0, std::move(result));
            _RunningSpeedDto->stepinterval = "accepted";
        }
        else
        {
            _RunningSpeedDto->stepinterval = "failed invalid ctrltype";
        }
    }
    else
    {
        _RunningSpeedDto->stepinterval = "failed invalid params";
    }
    return _RunningSpeedDto;
}

oatpp::Object<FormationsListDto> DriverPool::inputFormationsData(const oatpp::Object<FormationsListDto> &dto)
{
    auto result = m_jsonmapper->writeToString(dto);
    QJsonObject jsonobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));

    if(runningmode::RunningModeConfig::getInstance().get_USING_RECORD_RECEIVE_DATA())
    {
        QString subpathinfo = SettingsConfig::getInstance().get_log_dir(SettingsConfig::E_LOG_DIR_TYPE_FORMATIONS_DATA) + "/formationsdata_" + QString::number(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs())+".json";
        QDir subfileInfo(subpathinfo);
        if (!subfileInfo.exists(subpathinfo))
        {
            aos::AosKernelCommon::write_json_file_object(subpathinfo,jsonobj);
        }
    }


    //std::cout<<"*************recv agent data:"<<QString::fromStdString(result).toStdString()<<"\n";

    append_http_data_input_to_deal(E_DATA_TYPE_FORMATIONS, std::move(jsonobj), 0, std::move(result));
    return dto;
}

oatpp::Object<PoiCmdDto> DriverPool::inputPoiCmd(const oatpp::Object<PoiCmdDto> &dto)
{
    if (runtimecontrol::protectedBattle()) throw std::runtime_error("RUNTIME_CONTROL_OWNED");
    auto result = m_jsonmapper->writeToString(dto);
    QJsonObject jsonobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));
    //std::cout<<"*************recv agent data:"<<QString::fromStdString(result).toStdString()<<"\n";
    if(!jsonobj.value("poiname").toString().isEmpty() && !jsonobj.value("poicmd").toString().isEmpty())
    {
        dto->poiname->append("-success");
    }
    else if(!jsonobj.value("agentId").toString().isEmpty() && !jsonobj.value("parameters").toArray().isEmpty())
    {
        dto->agentId->append("-success");
    }
    if(!jsonobj.value("poiname").toString().isEmpty() && !jsonobj.value("poicmd").toString().isEmpty())
    {
        append_http_data_input_to_deal(E_DATA_TYPE_POICMD, std::move(jsonobj), 0, std::move(result));
    }
    else if(!jsonobj.value("agentId").toString().isEmpty() && !jsonobj.value("parameters").toArray().isEmpty())
    {
        append_http_data_input_to_deal(E_DATA_TYPE_ACTIONCMD, std::move(jsonobj), 0, std::move(result));
    }
    return dto;
}

oatpp::Object<AgentExecutorCatalogDto> DriverPool::queryAgentExecutors()
{
    QJsonObject catalog = catalogJson();
    QJsonArray executors = catalog.value("executors").toArray();

    for (int index = 0; index < executors.size(); ++index) {
        QJsonObject item = executors.at(index).toObject();
        if (item.value("executorId").toString() == kPointExecutorId) {
            QString availableAgentId;
            for (const auto agentId : iagnt::InstagentPool::instance()->instagent_ids()) {
                auto* agent = iagnt::InstagentPool::instance()->instagnt_or_null(agentId);
                if (agent &&
                    agent->lifespan_status() == iagnt::AgentLifeSpanWorking &&
                    agent->dynamics_or_null(QStringLiteral("UAVCTBR"))) {
                    availableAgentId = QString::number(agentId);
                    break;
                }
            }
            const bool available = !availableAgentId.isEmpty();
            item.insert("availability", QJsonObject{
                { "available", available },
                { "reason", available
                    ? QJsonValue(QJsonValue::Null)
                    : QJsonValue(QStringLiteral("no alive agent exposes UAVCTBR dynamics")) }
            });
            if (available) {
                item.insert("agentId", availableAgentId);
            }
            executors.replace(index, item);
            continue;
        }

        if (item.value("executorId").toString().startsWith("exec.agent.")) {
            item.insert("availability", QJsonObject{
                { "available", true },
                { "reason", QJsonValue(QJsonValue::Null) }
            });
            executors.replace(index, item);
            continue;
        }

        item.insert("availability", QJsonObject{
            { "available", false },
            { "reason", QStringLiteral("legacy executor requires a matching runtime agent") }
        });
        executors.replace(index, item);
    }

    catalog.insert("executors", executors);
    return dtoFromJson<AgentExecutorCatalogDto>(m_jsonmapper, catalog);
}

oatpp::Object<AgentExecutorContractDto> DriverPool::queryAgentExecutorContract(const oatpp::String& executorId)
{
    const QJsonObject contract = contractJson(oatppToQString(executorId));
    return dtoFromJson<AgentExecutorContractDto>(m_jsonmapper, contract);
}

namespace {
QString runtimeEntityRevision(iagnt::Instagent* agent) {
    auto* dynamics = agent->current_dynamics_or_null();
    return runtimecontrol::digest({{"agentId", QString::number(agent->instagent_id())}, {"iffcode", agent->iffcode()},
        {"lifespan", static_cast<int>(agent->get_lifespan_status())}, {"mode", dynamics ? dynamics->get_current_mode() : -1}});
}
QJsonObject runtimeEntityRevisions() {
    QJsonObject revisions;
    for (const auto id : iagnt::InstagentPool::instance()->instagent_ids()) {
        auto* agent = iagnt::InstagentPool::instance()->instagnt_or_null(id);
        if (agent && agent->lifespan_status() == iagnt::AgentLifeSpanWorking) revisions.insert(QString::number(id), runtimeEntityRevision(agent));
    }
    return revisions;
}
QJsonObject runtimeVisibleEntities() {
    QJsonObject visible;
    for (const auto id : iagnt::InstagentPool::instance()->instagent_ids()) {
        auto* agent = iagnt::InstagentPool::instance()->instagnt_or_null(id); if (!agent) continue;
        const auto faction = runtimecontrol::Guard::instance().factionForIff(agent->iffcode()); if (faction.isEmpty()) continue;
        auto ids = visible.value(faction).toArray();
        const auto sensed = gaeacomm::GaeaComm::getInstance().conn_channel().getSensingConnectiones(std::vector<UINT64>{id});
        for (const auto& target : sensed) for (const auto& media : target.second) for (const auto& connection : media.second) {
            const auto& report = connection.second;
            if (report.bvalid_ != E_EVENT_MODE_REMOVE) { const auto targetId = QString::number(report.agnt_aid_); if (!ids.contains(targetId)) ids.append(targetId); }
        }
        visible.insert(faction, ids);
    }
    return visible;
}
QJsonObject runtimeLiveOwners() {
    QJsonObject owners;
    for (const auto id : iagnt::InstagentPool::instance()->instagent_ids()) {
        auto* agent = iagnt::InstagentPool::instance()->instagnt_or_null(id);
        if (agent && agent->lifespan_status() == iagnt::AgentLifeSpanWorking) owners.insert(QString::number(id), agent->iffcode());
    }
    return owners;
}
}

oatpp::Object<RuntimeControlDto> DriverPool::outputRuntimeCapabilities() {
    std::lock_guard<std::recursive_mutex> serial(runtimecontrol::submissionMutex());
    return dtoFromJson<RuntimeControlDto>(m_jsonmapper, {{"data", runtimecontrol::Guard::instance().capabilities(ConfigManager::getInstance().sim_timestamp())}});
}
oatpp::Object<RuntimeControlDto> DriverPool::outputRuntimeObservation(const oatpp::String& authorization) {
    std::lock_guard<std::recursive_mutex> serial(runtimecontrol::submissionMutex());
    const auto projection = runtimecontrol::Guard::instance().observationProjection(
        oatppToQString(authorization), runtimeLiveOwners(), runtimeVisibleEntities());
    const auto allowed = projection.value("visibleEntityIds").toArray();
    const auto stateDto = queryAgentRuntimeState();
    const auto stateJson = QJsonDocument::fromJson(m_jsonmapper->writeToString(stateDto)->c_str()).object();
    QJsonArray agents;
    for (const auto& value : stateJson.value("agents").toArray()) {
        const auto agent = value.toObject();
        if (allowed.contains(agent.value("agentId"))) agents.append(agent);
    }
    const auto capabilities = runtimecontrol::Guard::instance().capabilities(ConfigManager::getInstance().sim_timestamp());
    QJsonObject data = projection;
    data.insert("agents", agents);
    data.insert("simulationTime", capabilities.value("simulationTime"));
    data.insert("engineBootId", capabilities.value("engineBootId"));
    data.insert("battleRunId", capabilities.value("battleRunId"));
    return dtoFromJson<RuntimeControlDto>(m_jsonmapper, {{"data", data}});
}
oatpp::Object<RuntimeControlDto> DriverPool::outputRuntimeEvents(const oatpp::String& after, const oatpp::String& limit, const oatpp::String& authorization) {
    std::lock_guard<std::recursive_mutex> serial(runtimecontrol::submissionMutex());
    bool validLimit = false; const int requestedLimit = oatppToQString(limit).toInt(&validLimit);
    const auto result = runtimecontrol::Guard::instance().runtimeEvents(oatppToQString(after), validLimit ? requestedLimit : 100,
        oatppToQString(authorization), ConfigManager::getInstance().sim_timestamp());
    return dtoFromJson<RuntimeControlDto>(m_jsonmapper, {{"data", result}});
}
oatpp::Object<RuntimeControlDto> DriverPool::inputRuntimeControl(const oatpp::Object<RuntimeControlDto>& dto, const oatpp::String& authorization) {
    const auto object = QJsonDocument::fromJson(m_jsonmapper->writeToString(dto)->c_str()).object();
    const auto result = runtimecontrol::Guard::instance().control(object.value("data").toObject(), oatppToQString(authorization), runtimeLiveOwners());
    return dtoFromJson<RuntimeControlDto>(m_jsonmapper, {{"data", result}});
}

oatpp::Object<AgentCommandValidateReturnDto> DriverPool::inputAgentCommandValidate(const oatpp::Object<AgentCommandDto>& dto, const oatpp::String& authorization)
{
    std::lock_guard<std::recursive_mutex> serial(runtimecontrol::submissionMutex());
    const QJsonObject command = commandObjectFromDto(m_jsonmapper, dto);
    runtimecontrol::Guard::instance().authorize(command, oatppToQString(authorization), contractJson(command.value("executorId").toString()), runtimeLiveOwners(), runtimeEntityRevisions(), runtimeVisibleEntities());
    const QJsonObject validation = validateCommandJson(command);
    return dtoFromJson<AgentCommandValidateReturnDto>(m_jsonmapper, validation);
}

oatpp::Object<AgentCommandStatusDto> DriverPool::inputAgentCommand(const oatpp::Object<AgentCommandDto>& dto, const oatpp::String& authorization)
{
    std::lock_guard<std::recursive_mutex> serial(runtimecontrol::submissionMutex());
    const QJsonObject command = commandObjectFromDto(m_jsonmapper, dto);
    const QString commandId = commandIdFromJson(command);
    auto& guard = runtimecontrol::Guard::instance();
    const QString faction = guard.authorize(command, oatppToQString(authorization), contractJson(command.value("executorId").toString()), runtimeLiveOwners(), runtimeEntityRevisions(), runtimeVisibleEntities());
    if (!faction.isEmpty()) {
        const auto previous = guard.command(commandId, oatppToQString(authorization));
        if (!previous.isEmpty()) {
            if (previous.value("digest").toString() != runtimecontrol::commandDigest(command)) throw std::runtime_error("COMMAND_ID_CONFLICT");
            return dtoFromJson<AgentCommandStatusDto>(m_jsonmapper, previous.value("status").toObject());
        }
    }


    {
        std::lock_guard<std::mutex> lock(agentCommandLedgerMutex());
        auto it = agentCommandLedger().find(commandId.toStdString());
        if (it != agentCommandLedger().end()) {
            if (!faction.isEmpty()) throw std::runtime_error("COMMAND_ID_CONFLICT");
            return dtoFromJson<AgentCommandStatusDto>(m_jsonmapper, it->second.status);
        }
    }

    runtimecontrol::Guard::instance().authorize(command, oatppToQString(authorization), contractJson(command.value("executorId").toString()), runtimeLiveOwners(), runtimeEntityRevisions(), runtimeVisibleEntities());
    const QJsonObject validation = validateCommandJson(command);
    QJsonObject status = statusFromValidation(command, validation, false, "received", "command received");
    QJsonArray events;
    appendCommandEvent(status, events, "received", "command received");

    if (!validation.value("valid").toBool(false)) {
        const QJsonArray errors = validation.value("errors").toArray();
        const QJsonObject firstError = errors.isEmpty() ? QJsonObject{} : errors.first().toObject();
        appendCommandEvent(status, events, "rejected", "command validation failed", firstError);
        status.insert("accepted", false);
        status.insert("errors", errors);
        {
            std::lock_guard<std::mutex> lock(agentCommandLedgerMutex());
            agentCommandLedger()[commandId.toStdString()] = AgentCommandLedgerRecord{ status, events };
        }
        return dtoFromJson<AgentCommandStatusDto>(m_jsonmapper, status);
    }

    appendCommandEvent(status, events, "validated", "command validated");
    appendCommandEvent(status, events, "normalized", "command normalized");

    if (command.value("dryRun").toBool(false)) {
        status.insert("accepted", true);
        status.insert("message", "dry-run command validated");
        {
            std::lock_guard<std::mutex> lock(agentCommandLedgerMutex());
            agentCommandLedger()[commandId.toStdString()] = AgentCommandLedgerRecord{ status, events };
        }
        return dtoFromJson<AgentCommandStatusDto>(m_jsonmapper, status);
    }

    const auto guardedContract = contractJson(command.value("executorId").toString());
    guard.reserve(command, faction, guardedContract);
    runtimecontrol::InvocationScope invocation(guard.controlledInstances(command, guardedContract));
    appendCommandEvent(status, events, "dispatching", "dispatching command to engine");

    const QString executorId = command.value("executorId").toString().trimmed();
    const QJsonObject contract = contractJson(executorId);
    const QJsonObject normalizedParams = validation.value("normalizedParams").toObject();
    const QJsonObject dispatchPlan = validation.value("dispatchPlan").toObject();
    const QString adapter = dispatchPlan.value("adapter").toString();
    const QString agentId = agentIdForCommand(command, contract);
    bool dispatched = false;
    QString dispatchError;
    bool directActionWasMounted = false;

    if (adapter == "LegacyPoiCmdAdapter") {
        auto poiDto = PoiCmdDto::createShared();
        poiDto->agentId = agentId.toStdString();
        poiDto->parameters = oatpp::Vector<oatpp::Object<ParametersDto>>::createShared();

        auto param = ParametersDto::createShared();
        param->axnKeyword = contract.value("actionKeyword").toString().toStdString();
        param->axnVars = oatpp::Vector<oatpp::String>::createShared();
        const QJsonObject legacyParams = legacyPoiParams(normalizedParams, contract);
        param->axnVars->push_back(compactJson(legacyParams).toStdString());
        poiDto->parameters->push_back(param);

        inputPoiCmd(poiDto);
        dispatched = true;
    } else {
        const UINT64 numericAgentId = agentId.toULongLong();
        auto* driver = dynamic_cast<AgentDataDriver*>(get_driver_by_agent_id(numericAgentId));
        auto* agent = driver ? driver->get_agent() : nullptr;
        const QString dynKeyword = contract.value("dynKeyword").toString();
        const QString actionKeyword = contract.value("actionKeyword").toString();
        auto* dynamics = agent && !dynKeyword.isEmpty() ? agent->dynamics_or_null(dynKeyword) : nullptr;
        if (!driver || !agent) {
            dispatchError = QString("agent %1 is unavailable").arg(agentId);
        } else if (dynKeyword.isEmpty()) {
            auto* action = agent->axn_or_null(actionKeyword);
            if (!action || !action->axnActivated()) {
                dispatchError = QString("action %1 is unavailable on agent %2").arg(actionKeyword, agentId);
            } else {
                directActionWasMounted = agent->mounting_parent() != nullptr;
                agent->do_action_ex(actionKeyword, normalizedParams);
                dispatched = true;
            }
        } else if (!dynamics) {
            dispatchError = QString("dynamics %1 is unavailable on agent %2").arg(dynKeyword, agentId);
        } else {
            QJsonArray dynamicsValues = validation.value("orderedParams").toArray();
            const QString transform = contract.value("paramMapping").toObject()
                .value("dynamicsParamTransform").toString();
            if (transform == "flatten_waypoints_lon_lat_hgt_speed") {
                dynamicsValues = QJsonArray{};
                const QJsonArray waypoints = normalizedParams.value("params").toArray();
                for (const QJsonValue& value : waypoints) {
                    const QJsonObject waypoint = value.toObject();
                    dynamicsValues.append(waypoint.value("lon"));
                    dynamicsValues.append(waypoint.value("lat"));
                    dynamicsValues.append(waypoint.value("hgt"));
                    dynamicsValues.append(waypoint.value("speed"));
                }
            } else if (transform == "refined_aircraft_manual") {
                dynamicsValues = QJsonArray{
                    normalizedParams.value("CommandHeadingDeg"),
                    normalizedParams.value("CommandHeightM"),
                    normalizedParams.value("CommandSpeedMps")
                };
            }
            QJsonObject dynamicsParams{
                { "params", dynamicsValues },
                { "immediately", true }
            };
            dispatched = dynamics->prepare_and_shift_mode(
                contract.value("dynMode").toInt(-1),
                dynamicsParams);
            if (!dispatched) {
                dispatchError = QString("dynamics %1 rejected mode %2")
                    .arg(dynKeyword)
                    .arg(contract.value("dynMode").toInt(-1));
            }
        }
    }

    if (dispatched) {
        status.insert("accepted", true);
        appendCommandEvent(status, events, "dynamics_accepted", "command accepted by engine");
    } else {
        QJsonObject error = commandErrorJson(
            "engine_rejected",
            dispatchError.isEmpty() ? QStringLiteral("engine rejected command") : dispatchError,
            QStringList());
        QJsonArray errors;
        errors.append(error);
        status.insert("accepted", false);
        status.insert("errors", errors);
        appendCommandEvent(status, events, "failed", "command dispatch failed", error);
    }

    {
        std::lock_guard<std::mutex> lock(agentCommandLedgerMutex());
        AgentCommandLedgerRecord record{ status, events };
        if (dispatched && adapter == "AgentDirectAdapter") {
            record.agentId = agentId;
            record.dynKeyword = contract.value("dynKeyword").toString();
            record.expectedDynMode = contract.value("dynMode").toInt(-1);
            record.acceptedAtMs = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
            record.timeoutMs = static_cast<UINT64>(
                contract.value("successCriteria").toObject().value("timeoutMs").toDouble(5000));
            record.directDynamics = !record.dynKeyword.isEmpty();
            record.directAction = record.dynKeyword.isEmpty();
            record.actionKeyword = contract.value("actionKeyword").toString();
            record.targetId = launchTargetId(command, normalizedParams);
            record.launchTracked = record.directAction && isLaunchAction(record.actionKeyword);
            record.launchInitiallyMounted = directActionWasMounted;
            if (record.launchTracked) {
                record.physicalHitBaselineTargetIds = physicalHitTargetsBySource(agentId.toULongLong());
            }
            record.launchConfirmationTimeoutMs = static_cast<UINT64>(
                contract.value("successCriteria").toObject()
                    .value("launchConfirmationTimeoutMs").toDouble(15000));
        }
        agentCommandLedger()[commandId.toStdString()] = std::move(record);
    }
    guard.update(commandId, status, events, !dispatched);
    return dtoFromJson<AgentCommandStatusDto>(m_jsonmapper, status);
}

oatpp::Object<AgentCommandStatusDto> DriverPool::queryAgentCommandStatus(const oatpp::String& commandId, const oatpp::String& authorization)
{
    std::lock_guard<std::recursive_mutex> serial(runtimecontrol::submissionMutex());
    const QString key = oatppToQString(commandId);
    auto& guard = runtimecontrol::Guard::instance();
    QJsonObject durable;
    if (runtimecontrol::protectedBattle()) {
        durable = guard.command(key, oatppToQString(authorization));
        if (durable.isEmpty()) return dtoFromJson<AgentCommandStatusDto>(m_jsonmapper, notFoundCommandStatusJson(key));
    }
    std::lock_guard<std::mutex> lock(agentCommandLedgerMutex());
    auto it = agentCommandLedger().find(key.toStdString());
    if (it == agentCommandLedger().end()) {
        return dtoFromJson<AgentCommandStatusDto>(m_jsonmapper, durable.isEmpty() ? notFoundCommandStatusJson(key) : durable.value("status").toObject());
    }
    auto& record = it->second;
    const QString state = record.status.value("state").toString();
    if (record.directDynamics && (state == "dynamics_accepted" || state == "running")) {
        auto* driver = dynamic_cast<AgentDataDriver*>(
            get_driver_by_agent_id(record.agentId.toULongLong()));
        auto* agent = driver ? driver->get_agent() : nullptr;
        auto* dynamics = agent ? agent->dynamics_or_null(record.dynKeyword) : nullptr;

        if (state == "dynamics_accepted") {
            appendCommandEvent(record.status, record.events, "running", "dynamics command is running");
        }

        if (dynamics && dynamics->get_current_mode() == record.expectedDynMode) {
            appendCommandEvent(record.status, record.events, "succeeded", "mode_changed");
        } else {
            const UINT64 now = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
            if (record.timeoutMs > 0 && now >= record.acceptedAtMs + record.timeoutMs) {
                const QJsonObject error = commandErrorJson(
                    "success_timeout",
                    QString("dynamics mode did not become %1 before timeout").arg(record.expectedDynMode),
                    QStringList());
                QJsonArray errors;
                errors.append(error);
                record.status.insert("errors", errors);
                appendCommandEvent(record.status, record.events, "timeout", "dynamics success criteria timed out", error);
            }
        }
    }
    if (record.directAction && (state == "dynamics_accepted" || state == "running")) {
        auto* driver = dynamic_cast<AgentDataDriver*>(
            get_driver_by_agent_id(record.agentId.toULongLong()));
        auto* agent = driver ? driver->get_agent() : nullptr;
        auto* action = agent ? agent->axn_or_null(record.actionKeyword) : nullptr;
        if (record.launchTracked) {
            const QJsonObject evidence = physicalLaunchEvidence(agent, record);
            if (!record.launchStarted && !evidence.isEmpty()) {
                record.launchStarted = true;
                appendCommandEvent(
                    record.status,
                    record.events,
                    "launch_started",
                    "physical launch confirmed by engine runtime",
                    QJsonObject(),
                    evidence);
                appendCommandEvent(
                    record.status,
                    record.events,
                    "running",
                    "projectile is in flight; waiting for target effect",
                    QJsonObject(),
                    evidence);
            }
            if (!record.launchStarted) {
                const UINT64 now = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
                const bool timedOut = record.launchConfirmationTimeoutMs > 0 &&
                    now >= record.acceptedAtMs + record.launchConfirmationTimeoutMs;
                const bool terminalBeforeLaunch = agent &&
                    agent->lifespan_status() != iagnt::AgentLifeSpanWorking;
                if (!agent || terminalBeforeLaunch || timedOut) {
                    const QString reason = !agent
                        ? QString("projectile agent %1 became unavailable before launch").arg(record.agentId)
                        : terminalBeforeLaunch
                            ? QString("projectile agent %1 became terminal before launch").arg(record.agentId)
                            : QString("physical launch was not established within %1 ms")
                                .arg(record.launchConfirmationTimeoutMs);
                    const QJsonObject error = commandErrorJson(
                        "launch_not_established",
                        reason,
                        QStringList());
                    QJsonArray errors;
                    errors.append(error);
                    record.status.insert("errors", errors);
                    appendCommandEvent(
                        record.status,
                        record.events,
                        "failed",
                        "physical launch was not established",
                        error);
                } else if (state == "dynamics_accepted") {
                    appendCommandEvent(
                        record.status,
                        record.events,
                        "running",
                        "action accepted; waiting for physical launch confirmation");
                }
            }
            if (record.launchStarted && !record.projectileTerminal) {
                const QJsonObject terminalEvidence = projectileTerminalEvidence(agent, record);
                if (!terminalEvidence.isEmpty()) {
                    record.projectileTerminal = true;
                    appendCommandEvent(
                        record.status,
                        record.events,
                        "projectile_terminal",
                        "projectile reached an authoritative engine terminal state",
                        QJsonObject(),
                        terminalEvidence);
                    const QJsonObject effectEvidence = targetEffectEvidence(terminalEvidence);
                    if (!effectEvidence.isEmpty()) {
                        appendCommandEvent(
                            record.status,
                            record.events,
                            "target_effect",
                            "physical hit produced an authoritative target effect",
                            QJsonObject(),
                            effectEvidence);
                    }
                    appendCommandEvent(
                        record.status,
                        record.events,
                        "succeeded",
                        "projectile attempt reached terminal state");
                }
            }
        } else if (!action) {
            const QJsonObject error = commandErrorJson(
                "action_unavailable",
                QString("action %1 became unavailable on agent %2").arg(record.actionKeyword, record.agentId),
                QStringList());
            QJsonArray errors;
            errors.append(error);
            record.status.insert("errors", errors);
            appendCommandEvent(record.status, record.events, "failed", "agent action became unavailable", error);
        } else if (action->bExcute()) {
            if (state == "dynamics_accepted") {
                appendCommandEvent(record.status, record.events, "running", "agent action is running");
            }
        } else {
            if (state == "dynamics_accepted") {
                appendCommandEvent(record.status, record.events, "running", "agent action was invoked");
            }
            appendCommandEvent(
                record.status,
                record.events,
                "succeeded",
                QString("action_completed:%1").arg(record.actionKeyword));
        }
    }
    const auto finalState = record.status.value("state").toString();
    guard.update(key, record.status, record.events, finalState == "failed" || finalState == "rejected" || finalState == "cancelled");
    return dtoFromJson<AgentCommandStatusDto>(m_jsonmapper, record.status);
}

oatpp::Object<AgentCommandEventsDto> DriverPool::queryAgentCommandEvents(const oatpp::String& commandId, const oatpp::String& authorization)
{
    std::lock_guard<std::recursive_mutex> serial(runtimecontrol::submissionMutex());
    const QString key = oatppToQString(commandId);
    auto& guard = runtimecontrol::Guard::instance();
    QJsonObject durable;
    if (runtimecontrol::protectedBattle()) {
        durable = guard.command(key, oatppToQString(authorization));
        if (durable.isEmpty()) return dtoFromJson<AgentCommandEventsDto>(m_jsonmapper, {{"commandId", key}, {"events", QJsonArray{}}});
    }
    queryAgentCommandStatus(commandId, authorization);
    QJsonObject result{
        { "commandId", key.isEmpty() ? QStringLiteral("unknown-command") : key },
        { "events", durable.value("events").toArray() }
    };
    std::lock_guard<std::mutex> lock(agentCommandLedgerMutex());
    auto it = agentCommandLedger().find(key.toStdString());
    if (it != agentCommandLedger().end()) {
        result.insert("events", it->second.events);
    }
    return dtoFromJson<AgentCommandEventsDto>(m_jsonmapper, result);
}

oatpp::Object<ScriptContentDto> DriverPool::updateScriptContent(const oatpp::Object<ScriptContentDto>& dto)
{
    auto result = m_jsonmapper->writeToString(dto);
    QJsonObject jsonobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));
    std::cout<<"*************recv update script content data:"<<QString::fromStdString(result).toStdString()<<"\n";
    append_http_data_input_to_deal(E_DATA_TYPE_UPDATESCRIPTCONTENT, std::move(jsonobj), 0, std::move(result));
    return dto;
}

oatpp::Object<ScriptContentDto> DriverPool::outputScriptContent(const oatpp::Object<ScriptContentDto>& dto)
{
    auto result = m_jsonmapper->writeToString(dto);
    QJsonObject jsonobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));

    auto ScriptContentDtoreturn = ScriptContentDto::createShared();
    ScriptContentDtoreturn->agentId = dto->agentId;
    ScriptContentDtoreturn->scriptId = dto->scriptId;

    ScriptContentDtoreturn->scriptActivated = false;
    ScriptContentDtoreturn->scriptContent = oatpp::Vector<oatpp::String>::createShared();
    if (jsonobj.contains("agentId") && !jsonobj.value("agentId").toString().isEmpty() && jsonobj.contains("scriptId") && !jsonobj.value("scriptId").toString().isEmpty())
    {
        UINT64 agentId = jsonobj.value("agentId").toString().toULongLong();
        QString scriptId = jsonobj.value("scriptId").toString();
        if (scriptId == "exitingCriterionsSummary")
        {
            if (m_exitingCriterions)
            {
                std::string validexpression = "";
                bool scriptActivated = false;
                m_exitingCriterions->get_script_content(validexpression, scriptActivated);
                ScriptContentDtoreturn->scriptActivated = scriptActivated;
                if (!validexpression.empty())
                {
                    ScriptContentDtoreturn->scriptContent->push_back(validexpression);
                }
            }
        }
        else if (scriptId == "enteringCriterionsSummary")
        {
            if (m_enteringCriterions)
            {
                std::string validexpression = "";
                bool scriptActivated = false;
                m_enteringCriterions->get_script_content(validexpression, scriptActivated);
                ScriptContentDtoreturn->scriptActivated = scriptActivated;
                if (!validexpression.empty())
                {
                    ScriptContentDtoreturn->scriptContent->push_back(validexpression);
                }
            }
        }
        else if (scriptId.startsWith("exitingCriterions_") || scriptId.startsWith("enteringCriterions_"))
        {
            QReadLocker locker(&m_agentDrivers_mutex);
            for (auto item : m_agentDrivers)
            {
                if (item && item->driver_type() == BaseDataDriver::E_DRIVER_TYPE_AGENT)
                {
                    AgentDataDriver* pBaseDataDriver = dynamic_cast<AgentDataDriver*>(item);
                    if (pBaseDataDriver)
                    {
                        std::vector<std::string> validexpressions;
                        bool scriptActivated = false;
                        pBaseDataDriver->get_script_content(jsonobj, validexpressions, scriptActivated);
                        ScriptContentDtoreturn->scriptActivated = scriptActivated;
                        if (!validexpressions.empty())
                        {
                            for (auto item : validexpressions)
                            {
                                if (!item.empty())
                                {
                                    ScriptContentDtoreturn->scriptContent->push_back(item);
                                }
                            }
                        }
                        break;
                    }
                }
            }
        }
        else
        {
            UINT64 agentId = jsonobj.value("agentId").toString().toULongLong();

            AgentDataDriver* pBaseDataDriver = dynamic_cast<AgentDataDriver*>(get_driver_by_agent_id(agentId));
            if (pBaseDataDriver)
            {
                std::vector<std::string> validexpressions;
                bool scriptActivated = false;
                pBaseDataDriver->get_script_content(jsonobj, validexpressions, scriptActivated);
                ScriptContentDtoreturn->scriptActivated = scriptActivated;
                if (!validexpressions.empty())
                {
                    for (auto item : validexpressions)
                    {
                        if (!item.empty())
                        {
                            ScriptContentDtoreturn->scriptContent->push_back(item);
                        }
                    }
                }
            }
            else
            {
                std::cout << "failed deal agent action++++++ unkown agent id " << agentId << "\n";
            }
        }
    }
    else
    {
        std::cout << "failed ++++++++++++++++++ deal_agent_sensingmeida_info paramters error" << "\n";
    }


    return ScriptContentDtoreturn;
}

oatpp::Object<AgentsDtDto> DriverPool::inputAgentsDt(const oatpp::Object<AgentsDtDto>& dto)
{
    auto result = m_jsonmapper->writeToString(dto);
    QJsonObject jsonobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));
    std::cout<<"*************recv AgentsDt data:"<<QString::fromStdString(result).toStdString()<<"\n";

    auto AgentsDtDtoreturn = AgentsDtDto::createShared();
    AgentsDtDtoreturn->agentsdt = oatpp::Vector<oatpp::Object<AgentDtDto>>::createShared();

    auto itor = dto->agentsdt->begin();
    while(itor != dto->agentsdt->end())
    {
        auto &_AgentDtDto = *itor;

        auto _AgentDtDto_return = AgentDtDto::createShared();
        _AgentDtDto->agentId = _AgentDtDto->agentId;
        _AgentDtDto_return ->type = _AgentDtDto->type;
        _AgentDtDto_return ->ncycles = _AgentDtDto->ncycles;
        _AgentDtDto_return ->dt = _AgentDtDto->dt;
        BaseDataDriver * pBaseDataDriver = findTargetDriver(QString::fromStdString(_AgentDtDto->agentId).toULongLong());
        if(pBaseDataDriver && pBaseDataDriver->driver_type() == BaseDataDriver::E_DRIVER_TYPE_AGENT)
        {
            AgentDataDriver* pAgentDataDriver = dynamic_cast<AgentDataDriver*>(pBaseDataDriver);
            if(pAgentDataDriver)
            {
                if(_AgentDtDto->type == "set_dt")
                {
                    pAgentDataDriver->setRunning_dt_defalut(false);
                    pAgentDataDriver->setRunning_dt(_AgentDtDto->dt);
                }
                if(_AgentDtDto->type == "set_ncycles")
                {
                    pAgentDataDriver->setNcycles_deaflut(false);
                    pAgentDataDriver->setNcycles(_AgentDtDto->ncycles);
                }
                if(_AgentDtDto->type == "set_dt_ncycles")
                {
                    pAgentDataDriver->setRunning_dt_defalut(false);
                    pAgentDataDriver->setNcycles_deaflut(false);
                    pAgentDataDriver->setRunning_dt(_AgentDtDto->dt);
                    pAgentDataDriver->setNcycles(_AgentDtDto->ncycles);
                }
                if(_AgentDtDto->type == "set_dt_defalut")
                {
                    pAgentDataDriver->setRunning_dt_defalut(true);
                }
                if(_AgentDtDto->type == "set_ncycles_defalut")
                {
                    pAgentDataDriver->setNcycles_deaflut(true);
                }
                if(_AgentDtDto->type == "set_dt_ncycles_defalut")
                {
                    pAgentDataDriver->setRunning_dt_defalut(true);
                    pAgentDataDriver->setNcycles_deaflut(true);
                }
                if(_AgentDtDto->type == "get")
                {
                    _AgentDtDto_return->ncycles = pAgentDataDriver->ncycles();
                    _AgentDtDto_return->dt = pAgentDataDriver->running_dt();
                }
                _AgentDtDto_return->status = "succeed";
            }
            else
            {
                _AgentDtDto_return->status = "failed";
            }
        }
        else
        {
            _AgentDtDto_return->status = "failed";
        }
        AgentsDtDtoreturn->agentsdt->push_back(std::move(_AgentDtDto));
        itor++;
    }
    return dto;
}

oatpp::Object<AgentSensingmeidaReturnDto> DriverPool::inputAgentSensingmedia(const oatpp::Object<AgentSensingmeidaDto> &dto)
{
    auto AgentSensingmeidaReturnDtoreturn = AgentSensingmeidaReturnDto::createShared();
    AgentSensingmeidaReturnDtoreturn->agentId = dto->agentId;
    AgentSensingmeidaReturnDtoreturn->sensingmediaId = dto->sensingmediaId;
    AgentSensingmeidaReturnDtoreturn->requestCode = dto->requestCode;
    AgentSensingmeidaReturnDtoreturn->requestRes = dto->requestRes;

    auto result = m_jsonmapper->writeToString(dto);
    QJsonObject jsonobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));

    std::cout<<"*************recv agent data:"<<QString::fromStdString(result).toStdString()<<"\n";

    //    append_http_data_input_to_deal(E_DATA_TYPE_REQUESTAGENTSENSING, std::move(jsonobj), 0, std::move(result));

    if(jsonobj.contains("agentId") && !jsonobj.value("agentId").toString().isEmpty() &&
        jsonobj.contains("sensingmediaId") && !jsonobj.value("sensingmediaId").toString().isEmpty())
    {
        UINT64 agentId = jsonobj.value("agentId").toString().toULongLong();
        INT32 requestRes = jsonobj.value("requestRes").toInt();
        UINT64 sensingmediaId = jsonobj.value("sensingmediaId").toString().toULongLong();

        AgentDataDriver* pBaseDataDriver = dynamic_cast<AgentDataDriver*>(get_driver_by_agent_id(agentId));
        if(pBaseDataDriver)
        {
            auto pagent = pBaseDataDriver->get_agent();
            if(pagent)
            {
                std::cout<<"*************111recv agent data:"<<agentId<<" "<<sensingmediaId<<"\n";

                ifldmd::InstSensingMedia * smd = pBaseDataDriver->getSensingMedia(sensingmediaId);
                if(smd /*&& smd->workingmode() != ifldmd::FMD_WKMD____SLEEP___*/)
                {
                    std::cout<<"*************222recv agent data:"<<agentId<<" "<<sensingmediaId<<"\n";
                    ifldmd::WAVE_PTY_USAGE_TYPE sensingmedia_usage_type = smd->usage_type();
                    if(smd->is_valid())
                    {
                        std::cout<<"*************333recv agent data:"<<agentId<<" "<<sensingmediaId<<"\n";

                        if(requestRes == 0xFF)
                        {
                            std::cout<<"*************555 request freq\n";
                            AgentSensingmeidaReturnDtoreturn->res = smd->res()+1;

                            //////////////////////////////////////////////////////////////////////////////////////////////////
                            auto sensor_location_params = smd->get_sensor_location_params();


                            const double& sensor_parent_lon = std::get<0>(sensor_location_params);
                            const double& sensor_parent_lat = std::get<1>(sensor_location_params);
                            const double& sensor_parent_hgt = std::get<2>(sensor_location_params);
                            const double& sensor_parent_ref = std::get<3>(sensor_location_params);
                            const double& sensor_direction_pitch = std::get<4>(sensor_location_params);
                            const double& sensor_direction_azimuth = std::get<5>(sensor_location_params);

                            AgentSensingmeidaReturnDtoreturn->sensorCenterLng = sensor_parent_lon;
                            AgentSensingmeidaReturnDtoreturn->sensorCenterLat = sensor_parent_lat;
                            AgentSensingmeidaReturnDtoreturn->sensorCenterHgt = sensor_parent_hgt;
                            AgentSensingmeidaReturnDtoreturn->sensorCenterRef = sensor_parent_ref;
                            AgentSensingmeidaReturnDtoreturn->sensorPitch = sensor_direction_pitch;
                            AgentSensingmeidaReturnDtoreturn->sensorAzimuth = sensor_direction_azimuth;
                            //////////////////////////////////////////////////////////////////////////////////////////////////
                            auto latlng_pts = smd->get_discrete_points_simple(AgentSensingmeidaReturnDtoreturn->res);
                            if(!latlng_pts.empty())
                            {
                                AgentSensingmeidaReturnDtoreturn->coordinateFreqs = oatpp::Vector<oatpp::Object<coordinatesFreqDto>>::createShared();
                                //////////////////////////////////////////////////////////////////////////////////////////////////
                                ifldmd::InstSensingMediaSettingsBase * pInstSensingMediaSettingsBase = smd->settings();
                                auto pGainGraph = pagent->get_gaingraph(sensingmediaId, pInstSensingMediaSettingsBase->get_wave_gaingraph());
                                auto pFreqhopping = pagent->get_freqhopping(sensingmediaId, pInstSensingMediaSettingsBase->get_wave_freq_distbtn());
                                auto pPpropagator = pagent->get_propagator(sensingmediaId, pInstSensingMediaSettingsBase->get_ppgt_mdl());
                                //////////////////////////////////////////////////////////////////////////////////////////////////

                                auto timecode = QDateTime::currentMSecsSinceEpoch();
                                auto pwr_watts0 = pInstSensingMediaSettingsBase->physics()->PARAM_pwr_watts;
                                if(pFreqhopping)
                                {

                                    auto frqspc = pFreqhopping->probe_frequency(timecode);
                                    auto frqncy = std::get<frqdst::FSI_FREQUENCY>(frqspc);
                                    const auto freqBLw = std::get<frqdst::FSI_BANDWDLOW>(frqspc);
                                    const auto freqBHg = std::get<frqdst::FSI_BANDWDHGH>(frqspc);
                                    const auto BbndWdth = fabs(freqBHg) + fabs(freqBLw);
                                    //////////////////////////////////////////////////////////////////////////////////////////////////
                                    //to do
                                    double power_after_loss_total = 0.0;
                                    double power_noise_total = 0.0;
                                    const auto sensing_height = 100.0; // 暂时固化为100.0m

                                    for(int m = 0;m < latlng_pts.size(); m++)
                                    {
                                        auto lola = latlng_pts.at(m);

                                        //////////////////////////////////////////////////////////////////////////////////////////////////

                                        //////////////////////////////////////////////////////////////////////////////////////////////////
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

                                            // 自由空间传播损失
                                            // 传播损失后功率
                                            double power_after_loss = power_gained * std::pow(10.0, loss / 10.0);

                                            // 背景噪声功率
                                            auto& rns = radionoise::RadioNoiseService::instance();
                                            double power_noise = rns.get_radio_noise_power(lola.lng,
                                                                                           lola.lat, frqncy, BbndWdth);


                                            power_after_loss_total += power_after_loss;
                                            power_noise_total += power_noise;
                                        }                                        
                                    }
                                    //////////////////////////////////////////////////////////////////////////////////////////////////
                                    if(!latlng_pts.empty())
                                    {
                                        auto _coordinatesFreqDto = coordinatesFreqDto::createShared();
                                        _coordinatesFreqDto->lng = sensor_parent_lon;
                                        _coordinatesFreqDto->lat = sensor_parent_lat;
                                        _coordinatesFreqDto->hgt = sensor_parent_hgt;
                                        _coordinatesFreqDto->ref = sensor_parent_ref;

                                        // 返回
                                        // gain 增益，单位是dB
                                        // loss 损失增益，单位是dB
                                        // power_gained  损失后功率，单位是Watts

                                        _coordinatesFreqDto->loss = power_after_loss_total / latlng_pts.size();
                                        _coordinatesFreqDto->gain = power_noise_total / latlng_pts.size();
                                        _coordinatesFreqDto->powergained = frqncy;

                                        AgentSensingmeidaReturnDtoreturn->coordinateFreqs->push_back(std::move(_coordinatesFreqDto));
                                    }
                                }
                            }

                        }
                        else
                        {
                            std::cout<<"*************555 request gain\n";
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
                            AgentSensingmeidaReturnDtoreturn->res = generate_res;

                            //////////////////////////////////////////////////////////////////////////////////////////////////
                            auto sensor_location_params = smd->get_sensor_location_params();


                            const double& sensor_parent_lon = std::get<0>(sensor_location_params);
                            const double& sensor_parent_lat = std::get<1>(sensor_location_params);
                            const double& sensor_parent_hgt = std::get<2>(sensor_location_params);
                            const double& sensor_parent_ref = std::get<3>(sensor_location_params);
                            const double& sensor_direction_pitch = std::get<4>(sensor_location_params);
                            const double& sensor_direction_azimuth = std::get<5>(sensor_location_params);

                            AgentSensingmeidaReturnDtoreturn->sensorCenterLng = sensor_parent_lon;
                            AgentSensingmeidaReturnDtoreturn->sensorCenterLat = sensor_parent_lat;
                            AgentSensingmeidaReturnDtoreturn->sensorCenterHgt = sensor_parent_hgt;
                            AgentSensingmeidaReturnDtoreturn->sensorCenterRef = sensor_parent_ref;
                            AgentSensingmeidaReturnDtoreturn->sensorPitch = sensor_direction_pitch;
                            AgentSensingmeidaReturnDtoreturn->sensorAzimuth = sensor_direction_azimuth;
                            //////////////////////////////////////////////////////////////////////////////////////////////////
                            auto latlng_pts = smd->get_discrete_points_simple(AgentSensingmeidaReturnDtoreturn->res);
                            if(!latlng_pts.empty())
                            {
                                AgentSensingmeidaReturnDtoreturn->coordinateFreqs = oatpp::Vector<oatpp::Object<coordinatesFreqDto>>::createShared();
                                //////////////////////////////////////////////////////////////////////////////////////////////////
                                ifldmd::InstSensingMediaSettingsBase * pInstSensingMediaSettingsBase = smd->settings();
                                auto pGainGraph = pagent->get_gaingraph(sensingmediaId, pInstSensingMediaSettingsBase->get_wave_gaingraph());
                                auto pFreqhopping = pagent->get_freqhopping(sensingmediaId, pInstSensingMediaSettingsBase->get_wave_freq_distbtn());
                                auto pPpropagator = pagent->get_propagator(sensingmediaId, pInstSensingMediaSettingsBase->get_ppgt_mdl());
                                //////////////////////////////////////////////////////////////////////////////////////////////////

                                auto timecode = QDateTime::currentMSecsSinceEpoch();
                                auto pwr_watts0 = pInstSensingMediaSettingsBase->physics()->PARAM_pwr_watts;
                                if(pFreqhopping)
                                {

                                    auto frqspc = pFreqhopping->probe_frequency(timecode);
                                    auto frqncy = std::get<frqdst::FSI_FREQUENCY>(frqspc);

                                    //////////////////////////////////////////////////////////////////////////////////////////////////
                                    //to do
                                    const auto sensing_height = 100.0; // 暂时固化为100.0m
                                    for(int m = 0;m < latlng_pts.size(); m++)
                                    {
                                        auto lola = latlng_pts.at(m);

                                        //////////////////////////////////////////////////////////////////////////////////////////////////
                                        auto _coordinatesFreqDto = coordinatesFreqDto::createShared();
                                        _coordinatesFreqDto->lng = latlng_pts.at(m).lng;
                                        _coordinatesFreqDto->lat = latlng_pts.at(m).lat;
                                        _coordinatesFreqDto->hgt = sensor_parent_hgt;
                                        _coordinatesFreqDto->ref = sensor_parent_ref;
                                        //////////////////////////////////////////////////////////////////////////////////////////////////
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

                                            _coordinatesFreqDto->loss = loss;
                                            _coordinatesFreqDto->gain = gain;
                                            _coordinatesFreqDto->powergained = power_gained;
                                        }
                                        //////////////////////////////////////////////////////////////////////////////////////////////////

                                        AgentSensingmeidaReturnDtoreturn->coordinateFreqs->push_back(std::move(_coordinatesFreqDto));
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    return AgentSensingmeidaReturnDtoreturn;
}

oatpp::Object<AgentsDtDto> DriverPool::outputAgentsDt()
{
    auto AgentsDtDtoreturn = AgentsDtDto::createShared();
    AgentsDtDtoreturn->agentsdt = oatpp::Vector<oatpp::Object<AgentDtDto>>::createShared();
    //    ////////////////////////////////////////////////////////
    auto agentids = iagnt::InstagentPool::instance()->instagent_ids();
    for(auto agentid:agentids)
    {
        BaseDataDriver * pBaseDataDriver = findTargetDriver(agentid);
        if(pBaseDataDriver && pBaseDataDriver->driver_type() == BaseDataDriver::E_DRIVER_TYPE_AGENT)
        {
            AgentDataDriver* pAgentDataDriver = dynamic_cast<AgentDataDriver*>(pBaseDataDriver);
            if(pAgentDataDriver)
            {
                auto _AgentDtDto = AgentDtDto::createShared();
                _AgentDtDto->agentId = QString::number(agentid).toStdString();
                _AgentDtDto->ncycles = pAgentDataDriver->ncycles();
                _AgentDtDto->dt = pAgentDataDriver->running_dt();
                AgentsDtDtoreturn->agentsdt->push_back(std::move(_AgentDtDto));
            }
        }
    }
    return AgentsDtDtoreturn;
}

oatpp::Object<ActionReturnDto> DriverPool::inputAgentAction(const oatpp::Object<ActionDto> &dto,const QJsonObject &obj)
{
    if (runtimecontrol::protectedBattle()) throw std::runtime_error("RUNTIME_CONTROL_OWNED");
    iagnt::InstagentKeys c;
    auto actionreturn = ActionReturnDto::createShared();
    actionreturn->agentAction = dto;
    const QString agentId = obj.value(c.key_agentId).toString();
    const UINT64 action_agent_id = agentId.toULongLong();
    const QString axnKeyword = obj.value(iagnt::InstagentAxnsKeys().key_axnKeyword).toString();
    BaseDataDriver * pBaseDataDriver = get_driver_by_agent_id(action_agent_id);
    if(pBaseDataDriver && pBaseDataDriver->driver_type() == BaseDataDriver::E_DRIVER_TYPE_AGENT && iagnt::InstagentPool::instance()->has_instagent_id(action_agent_id))
    {
        if(axnKeyword.isEmpty())
        {
            actionreturn->axnStatus = c_exec_failed;
            actionreturn->axnError = c_agent_action_unknown;
            return actionreturn;
        }

        QJsonObject action_obj = obj;
        std::string jsonstr = aos::AosKernelCommon::json_object_to_string(action_obj).toStdString();
        if(cache_latest_actioncmd(std::move(action_obj), action_agent_id, std::move(jsonstr)))
        {
            actionreturn->axnStatus = c_exec_succeed;
        }
        else
        {
            actionreturn->axnStatus = c_exec_failed;
            actionreturn->axnError = c_agent_action_unknown;
        }
    }
    else
    {
        actionreturn->axnStatus = c_exec_failed;
        actionreturn->axnError = c_agent_id_unknown;
    }
    return actionreturn;
}


oatpp::Object<AgentsLoadedInstancesDto> DriverPool::queryLoadInstances()
{
    auto findpatternAgents = [&](iagnt::AgentIdType agentid, QJsonObject & obj)->bool{

        BaseDataDriver * pBaseDataDriver = findTargetDriver(agentid);
        if(pBaseDataDriver && pBaseDataDriver->driver_type() == BaseDataDriver::E_DRIVER_TYPE_AGENT)
        {
            AgentDataDriver* pAgentDataDriver = dynamic_cast<AgentDataDriver*>(pBaseDataDriver);
            if(pAgentDataDriver)
            {
                obj = pAgentDataDriver->patternDataObj();
                return true;
            }
        }
        return false;
    };
    QJsonObject resultObj;
    QJsonArray agentsidarray;
    QJsonArray patternAgentarray;

    auto agentids = iagnt::InstagentPool::instance()->instagent_ids();
    for(auto agentid:agentids)
    {
        agentsidarray.append(QString::number(agentid));
        QJsonObject patternAgentObj;
        if(findpatternAgents(agentid, patternAgentObj))
        {
            patternAgentarray.append(patternAgentObj);
        }
    }
    iagnt::InstagentKeys c;
    iagnt::InstagentAxnsKeys cc;
    resultObj.insert(c.key_agentsId,agentsidarray);
    resultObj.insert(cc.key_patternAgents,patternAgentarray);

    oatpp::String str = aos::AosKernelCommon::json_object_to_string(resultObj).toStdString();
    oatpp::Object<AgentsLoadedInstancesDto> result = m_jsonmapper->readFromString<oatpp::Object<AgentsLoadedInstancesDto>>(str);
    return result;
}

oatpp::Object<LoadedExperimentConfigsDto> DriverPool::queryLoadedExperimentConfigs()
{
    QJsonArray experimentConfigs;
    auto itor = m_ExperimentConfigs.begin();
    while(itor != m_ExperimentConfigs.end())
    {
        tagExperimentConfig &_tagExperimentConfig = itor->second;
        experimentConfigs.append(_tagExperimentConfig.m_original_obj);
        itor++;
    }
    QJsonObject resultObj;
    resultObj.insert("experimentConfigs",experimentConfigs);

    oatpp::String str = aos::AosKernelCommon::json_object_to_string(resultObj).toStdString();
    oatpp::Object<LoadedExperimentConfigsDto> result = m_jsonmapper->readFromString<oatpp::Object<LoadedExperimentConfigsDto>>(str);
    return result;
}

oatpp::Object<AgentsLoadedInfosDto> DriverPool::queryLoadAgentInfos()
{
    auto findpatternAgents = [&](iagnt::AgentIdType agentid, QJsonObject & agentDataObj, QJsonObject & patternDataObj)->bool{

        BaseDataDriver * pBaseDataDriver = findTargetDriver(agentid);
        if(pBaseDataDriver && pBaseDataDriver->driver_type() == BaseDataDriver::E_DRIVER_TYPE_AGENT)
        {
            AgentDataDriver* pAgentDataDriver = dynamic_cast<AgentDataDriver*>(pBaseDataDriver);
            if(pAgentDataDriver)
            {
                agentDataObj = pAgentDataDriver->agentDataObj();
                patternDataObj = pAgentDataDriver->patternDataObj();
                return true;
            }
        }
        return false;
    };
    QJsonObject resultObj;
    QJsonArray agentsidarray;
    QJsonArray patternAgentarray;

    iagnt::InstagentKeys c;
    auto agentids = iagnt::InstagentPool::instance()->instagent_ids();
    for(auto agentid:agentids)
    {
        agentsidarray.append(QString::number(agentid));
        QJsonObject patternDataObj;
        QJsonObject agentDataObj;
        if(findpatternAgents(agentid,agentDataObj, patternDataObj))
        {
            QJsonObject agentObj;
            agentObj.insert(c.key_agentId,QString::number(agentid));
            agentObj.insert("patternData",patternDataObj);
            agentObj.insert("agentData",agentDataObj);
            patternAgentarray.append(agentObj);
        }
    }
    iagnt::InstagentAxnsKeys cc;
    resultObj.insert(c.key_agentsId,agentsidarray);
    resultObj.insert("loadedagents",patternAgentarray);
    const QString& doeConfigSig = m_patternRuntimedatas.getDoeConfigSig();
    resultObj.insert("doeConfigSig",doeConfigSig);
    resultObj.insert("doeInstSignature",m_patternRuntimedatas.getDoeInstSignature());

    if(m_ExperimentConfigs.find(doeConfigSig) != m_ExperimentConfigs.end())
    {
        tagExperimentConfig &_tagExperimentConfig = m_ExperimentConfigs.at(doeConfigSig);
        resultObj.insert("experimentConfig",aos::AosKernelCommon::string_to_json_object(QString::fromStdString(_tagExperimentConfig.m_original_config)));
    }

    oatpp::String str = aos::AosKernelCommon::json_object_to_string(resultObj).toStdString();
    oatpp::Object<AgentsLoadedInfosDto> result = m_jsonmapper->readFromString<oatpp::Object<AgentsLoadedInfosDto>>(str);
    return result;
}

oatpp::Object<patternAgentsLoadedInstancesDto> DriverPool::queryPatternLoadedInstances()
{
    QJsonArray patternAgentarray;
    {
        QReadLocker agentruntimeDrivers_locker(&m_agentruntimeDrivers_mutex);
        auto patternAgentsid_itor = m_agentruntimeDrivers.begin();
        while(patternAgentsid_itor != m_agentruntimeDrivers.end())
        {
            QJsonObject patternAgentObj;
            patternAgentObj.insert("patternSig", patternAgentsid_itor->first);
            QJsonArray agentitems;
            std::unordered_map<UINT64, BaseDataDriver*> & plist =  patternAgentsid_itor->second;
            for(auto itor = plist.begin(); itor != plist.end();itor++)
            {
                BaseDataDriver* &pBaseDataDriver = itor->second;

                if(pBaseDataDriver)
                {
                    QJsonObject agentitem;
                    AgentDataDriver* pAgentDataDriver = dynamic_cast<AgentDataDriver*>(pBaseDataDriver);
                    if(pAgentDataDriver)
                    {
                        agentitem.insert("agentId", pAgentDataDriver->getIdStr());
                        agentitem.insert("agentKey", pAgentDataDriver->agentkey());
                    }
                    agentitems.push_back(agentitem);
                }
            }
            patternAgentObj.insert("agentitems",agentitems);
            patternAgentarray.push_back(patternAgentObj);
            patternAgentsid_itor++;
        }
    }
    QJsonObject resultObj;
    resultObj.insert("patternAgents",patternAgentarray);

    oatpp::String str = aos::AosKernelCommon::json_object_to_string(resultObj).toStdString();
    oatpp::Object<patternAgentsLoadedInstancesDto> result = m_jsonmapper->readFromString<oatpp::Object<patternAgentsLoadedInstancesDto>>(str);
    return result;
}

oatpp::Object<RunningSpeedDto> DriverPool::queryRunningSpeed()
{
    QJsonObject resultObj;
    resultObj.insert("speed",runningspeed());
    oatpp::String str = aos::AosKernelCommon::json_object_to_string(resultObj).toStdString();
    oatpp::Object<RunningSpeedDto> result = m_jsonmapper->readFromString<oatpp::Object<RunningSpeedDto>>(str);
    return result;
}

oatpp::Object<EventsNumDto> DriverPool::queryEventsNum()
{
    int icount = 0;
    auto itor = m_events.begin();
    while(itor != m_events.end())
    {
        icount+= itor->second.size();
        itor++;
    }

    QJsonObject resultObj;
    resultObj.insert("num",icount);
    oatpp::String str = aos::AosKernelCommon::json_object_to_string(resultObj).toStdString();
    oatpp::Object<EventsNumDto> result = m_jsonmapper->readFromString<oatpp::Object<EventsNumDto>>(str);
    return result;

}

DriverPool::HttpActionMetricsSnapshot DriverPool::getHttpActionMetricsSnapshot()
{
    HttpActionMetricsSnapshot snapshot;
    snapshot.now_ts_ms = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    snapshot.metrics_begin_ts_ms = m_http_actioncmd_metrics_begin_ts_ms.load();
    snapshot.input_total = m_http_actioncmd_input_count.load();
    snapshot.processed_total = m_http_actioncmd_processed_count.load();
    snapshot.overwrite_total = m_http_actioncmd_overwrite_count.load();
    snapshot.last_input_ts_ms = m_http_actioncmd_last_input_ts_ms.load();
    snapshot.last_processed_ts_ms = m_http_actioncmd_last_processed_ts_ms.load();
    snapshot.process_ctrl_busy = m_process_ctrl_busy.load();

    {
        QMutexLocker locker(&m_http_actioncmd_latest_mutex);
        snapshot.pending_agents = static_cast<UINT64>(m_http_actioncmd_pending_agents.size());
        snapshot.latest_cache_agents = static_cast<UINT64>(m_http_actioncmd_latest_by_agent.size());
    }
    return snapshot;
}

UINT64 DriverPool::flush_http_actioncmd_latest_for_agent(UINT64 agentid)
{
    if(!try_begin_http_actioncmd_latest(agentid))
    {
        return 0;
    }

    return process_http_actioncmd_latest_for_agent_inline(agentid);
}

oatpp::Object<FormationsListDto> DriverPool::outputFormations()
{
    auto _FormationsListDto = FormationsListDto::createShared();
    _FormationsListDto->formations = oatpp::Vector<oatpp::Object<FormationsItemDto>>::createShared();
    auto _formations = iagnt::InstagentFormationsPool::instance().get_formations();

    for(auto itor = _formations.begin(); itor != _formations.end(); itor++)
    {
        auto _FormationsItemDto = FormationsItemDto::createShared();

        _FormationsItemDto->formationSig = itor->second.m_info.m_formationSig.toStdString();
        _FormationsItemDto->formationCode = itor->second.m_info.m_formationCode.toStdString();
        _FormationsItemDto->formationName = itor->second.m_info.m_formationName.toStdString();
        _FormationsItemDto->formationNameI18n = itor->second.m_info.m_formationNameI18n.toStdString();
        _FormationsItemDto->formationPattern = itor->second.m_info.m_formationPattern;
        _FormationsItemDto->formationPatternParams = itor->second.m_info.m_formationPatternParams.toStdString();

        const std::unordered_map<uint64_t,iagnt::InstagentFormationsPool::tagFormationMemberInfo> &_formationMembers = itor->second.m_formationMembers;
        if(!_formationMembers.empty())
        {
            _FormationsItemDto->formationMembers = oatpp::Vector<oatpp::Object<FormationMembersDto>>::createShared();
            for(auto jitor = _formationMembers.begin(); jitor != _formationMembers.end(); jitor++)
            {
                auto _FormationMembersDto = FormationMembersDto::createShared();
                _FormationMembersDto->agentId = QString::number(jitor->second.agentId).toStdString();
                _FormationMembersDto->agentOffsetx = jitor->second.agentOffsetx;
                _FormationMembersDto->agentOffsety = jitor->second.agentOffsety;
                _FormationMembersDto->agentOffsetz = jitor->second.agentOffsetz;
                _FormationMembersDto->isMainRoot = jitor->second.isMainRoot;
                _FormationMembersDto->memberLevelPath = jitor->second.memberLevelPath.toStdString();
                _FormationMembersDto->memberIndex = jitor->second.memberIndex;
                _FormationsItemDto->formationMembers->push_back(std::move(_FormationMembersDto));
            }
        }

        _FormationsListDto->formations->push_back(std::move(_FormationsItemDto));
    }
    return _FormationsListDto;
}

oatpp::Object<EdgeInfosDto> DriverPool::outputEdgeInfos()
{
    QJsonObject resultObj;
    if(m_pTransTool)
    {
        resultObj = m_pTransTool->ptransmitmanager()->get_edge_infos();
    }
    oatpp::String str = aos::AosKernelCommon::json_object_to_string(resultObj).toStdString();
    oatpp::Object<EdgeInfosDto> result = m_jsonmapper->readFromString<oatpp::Object<EdgeInfosDto>>(str);
    return result;
}

// ── Runtime Agent endpoints ────────────────────────────────────────────────

oatpp::Object<AgentRuntimeStateListDto> DriverPool::queryAgentRuntimeState()
{
    auto result = AgentRuntimeStateListDto::createShared();
    result->agents = oatpp::Vector<oatpp::Object<AgentRuntimeStateItemDto>>::createShared();

    auto agentids = iagnt::InstagentPool::instance()->instagent_ids();
    for (auto agentid : agentids)
    {
        iagnt::Instagent* pAgent = iagnt::InstagentPool::instance()->instagnt_or_null(agentid);
        if (!pAgent) continue;

        auto item = AgentRuntimeStateItemDto::createShared();

        // Static fields from Instagent
        item->agentId   = QString::number(agentid).toStdString();
        item->agentKey  = pAgent->agentKey().toStdString();
        item->agentLabel = pAgent->agentLabel().toStdString();
        item->iffcode   = pAgent->iffcode().toStdString();

        // Live position
        double lon = 0, lat = 0, hgt = 0;
        int ref = 0;
        pAgent->position(lon, lat, hgt, ref);

        auto pos = AgentRuntimePositionDto::createShared();
        pos->lon = lon;
        pos->lat = lat;
        pos->alt = hgt;
        pos->ref = ref;
        item->position = pos;

        // Live attitude
        double roll = 0, pitch = 0, azimuth = 0;
        pAgent->attitude(roll, pitch, azimuth);

        auto att = AgentRuntimeAttitudeDto::createShared();
        att->roll  = roll;
        att->pitch = pitch;
        att->yaw   = azimuth;
        item->attitude = att;

        // Live world speed. Mounted agents move with their carrier even when their
        // own configured speed is zero, so expose the carrier speed consistently
        // with the position stream and debug telemetry.
        auto* mountingParent = pAgent->mounting_parent();
        item->speed = mountingParent ? mountingParent->speed() : pAgent->speed();

        if (auto* pBaseDataDriver = findTargetDriver(agentid))
        {
            if (pBaseDataDriver->driver_type() == BaseDataDriver::E_DRIVER_TYPE_AGENT)
            {
                if (auto* pAgentDataDriver = dynamic_cast<AgentDataDriver*>(pBaseDataDriver))
                {
                    item->ncycles = static_cast<v_int32>(pAgentDataDriver->ncycles());
                }
            }
        }

        // _recycle() deliberately keeps the pooled Instagent handle addressable.
        // Expose its explicit lifecycle flag so snapshot consumers still receive
        // a durable removal signal after the one-shot bClear frame has passed.
        const auto lifespanStatus = pAgent->get_lifespan_status();
        const bool recycled =
            lifespanStatus == iagnt::Instagent::E_LIFESPAN_STATUS_INVALID_STOP_STEP ||
            lifespanStatus == iagnt::Instagent::E_LIFESPAN_STATUS_INVALID_STOP_STEP_CLEAR_RES ||
            lifespanStatus == iagnt::Instagent::E_LIFESPAN_STATUS_INVALID;
        item->status = recycled ? "removed" : "running";
        item->mode = pAgent->current_dynamics_or_null() ? QString::number(pAgent->current_dynamics_or_null()->get_current_mode()).toStdString() : "";
        item->entityRevision = runtimeEntityRevision(pAgent).toStdString();

        // Scenario scripts own the suppression truth.  Publish the live values
        // verbatim so external decision systems never need to infer a radar
        // effect from geometry or generic detection updates.
        if (auto* variables = pAgent->varpool())
        {
            // A physical-hit OODA writes these values before recycling the
            // target.  Export that engine-owned result as a durable effect so
            // decision clients never have to reinterpret a generic echo
            // REMOVE as destruction.
            QString hitLifecycle;
            QString hitSourceAgentId;
            const bool nativePhysicalHit = recycled && pAgent->was_destroyed_by_physical_hit();
            const bool legacyPhysicalHit = recycled &&
                variables->get_var_data_string(QStringLiteral("hitLifecycle"), hitLifecycle) &&
                hitLifecycle.compare(QStringLiteral("recycled"), Qt::CaseInsensitive) == 0;
            const bool destroyedByPhysicalHit = nativePhysicalHit || legacyPhysicalHit;
            if (destroyedByPhysicalHit)
            {
                const auto nativeSourceAgentId = pAgent->physical_hit_source_agent_id();
                if (nativeSourceAgentId != 0)
                {
                    hitSourceAgentId = QString::number(nativeSourceAgentId);
                }
                else
                {
                    variables->get_var_data_string(QStringLiteral("hitSourceAgentId"), hitSourceAgentId);
                }
                item->effectState = "destroyed";
                item->effectReason = "physical_hit";
                if (!hitSourceAgentId.isEmpty() && hitSourceAgentId != QStringLiteral("0"))
                {
                    item->effectSourceAgentId = hitSourceAgentId.toStdString();
                }
            }
            else if (recycled)
            {
                item->effectState = "invalid";
                item->effectReason = "lifespan_invalid";
            }

            double suppressed = 0.0;
            QString scanState;
            QString suppressionSourceAgentId;
            if (!recycled && variables->get_var_data(QStringLiteral("ewSuppressed"), suppressed))
            {
                const bool isSuppressed = suppressed == 1.0;
                item->ewSuppressed = isSuppressed;
                if (variables->get_var_data_string(QStringLiteral("radarScanState"), scanState))
                {
                    item->radarScanState = scanState.toStdString();
                }
                if (variables->get_var_data_string(QStringLiteral("suppressionSourceAgentId"), suppressionSourceAgentId))
                {
                    item->suppressionSourceAgentId = suppressionSourceAgentId.toStdString();
                }
                const bool scanInactive = isSuppressed && scanState.compare(QStringLiteral("sleep"), Qt::CaseInsensitive) == 0;
                if (scanInactive)
                {
                    item->effectState = "scan_inactive";
                    item->effectSourceAgentId = suppressionSourceAgentId.toStdString();
                    item->effectReason = "electronic_suppression";
                }
            }
        }

        result->agents->push_back(item);
    }
    return result;
}

oatpp::Object<AgentRuntimeEventListDto> DriverPool::queryAgentRuntimeEvents()
{
    auto result = AgentRuntimeEventListDto::createShared();
    result->events = oatpp::Vector<oatpp::Object<AgentRuntimeEventItemDto>>::createShared();

    // Iterate the timestamp-sorted event store (m_events: map<timestamp, map<agentid, tagTimelineitem>>)
    for (const auto& tsEntry : m_events)
    {
        const auto& agentMap = tsEntry.second;
        for (const auto& agentEntry : agentMap)
        {
            //UINT64 agentId = agentEntry.first;
            const tagTimelineitem& timeline = agentEntry.second;

            // Extract type from eventtimelineinfo
            QString baseType = timeline.eventtimelineinfo.value("baseEventType").toString("gaeactor_event");

            // Serialize full event info as description
            QString description = QString::fromUtf8(
                QJsonDocument(timeline.eventtimelineinfo).toJson(QJsonDocument::Compact));

            // Create event from each event ID in the timeline
            for (const auto& evt : timeline.eventidlist)
            {
                auto item = AgentRuntimeEventItemDto::createShared();
                item->eventId       = QString::number(evt.eventid).toStdString();
                item->timestamp     = static_cast<double>(evt.timestampstart);
                item->sourceAgentId = QString::number(evt.agentid).toStdString();
                item->targetAgentId = "";
                item->description   = description.toStdString();
                item->type          = baseType.toStdString();

                result->events->push_back(item);
            }
        }
    }

    result->hasMore = false;
    result->nextStartTime = 0.0;
    return result;
}

oatpp::Object<EdgeInfosQueryReturnDto> DriverPool::inputEdgeInfosQuery(const oatpp::Object<EdgeInfosQueryDto> &dto)
{
    auto _EdgeInfosQueryReturnDto = EdgeInfosQueryReturnDto::createShared();
    _EdgeInfosQueryReturnDto->agentstart = dto->agentstart;
    _EdgeInfosQueryReturnDto->querytype = dto->querytype;
    _EdgeInfosQueryReturnDto->results = oatpp::Vector<oatpp::String>::createShared();
    if(dto->querytype == "neighbors_src" ||
        (dto->querytype == "neighbors_dst") ||
        (dto->querytype == "neighbors_src_dst"))
    {
        INT32 e_node_type = (INT32)iagnt::RouteGraph::E_NODE_TYPE_EDGE_SRC;
        if(dto->querytype == "neighbors_dst")
        {
            e_node_type = (INT32)iagnt::RouteGraph::E_NODE_TYPE_EDGE_DST;
        }
        else if(dto->querytype == "neighbors_src_dst")
        {
            e_node_type = (INT32)iagnt::RouteGraph::E_NODE_TYPE_EDGE_BOTH;
        }


        if(m_pTransTool)
        {
            std::unordered_set<QString> ret = m_pTransTool->ptransmitmanager()->get_edge_node_neighbors(QString::fromStdString(dto->agentstart).toULongLong(), e_node_type);
            auto itor = ret.begin();
            while(itor != ret.end())
            {
                _EdgeInfosQueryReturnDto->results->push_back((*itor).toStdString());
                itor++;
            }
        }

    }
    else if(dto->querytype == "reachables")
    {
        if(m_pTransTool)
        {
            std::vector<QString> ret = m_pTransTool->ptransmitmanager()->get_edge_node_reachable(QString::fromStdString(dto->agentstart).toULongLong());
            for(int i = 0; i < ret.size(); i++)
            {
                _EdgeInfosQueryReturnDto->results->push_back(ret.at(i).toStdString());
            }
        }
    }
    return _EdgeInfosQueryReturnDto;
}

oatpp::Object<EdgeInfosPathQueryReturnDto> DriverPool::inputAgentToAgentPathQuery(const oatpp::Object<EdgeInfosPathQueryDto> &dto)
{
    auto _EdgeInfosPathQueryReturnDto = EdgeInfosPathQueryReturnDto::createShared();
    _EdgeInfosPathQueryReturnDto->agentstart = dto->agentstart;
    _EdgeInfosPathQueryReturnDto->agentend = dto->agentend;

    if(m_pTransTool)
    {
        auto ret = m_pTransTool->ptransmitmanager()->get_edge_node_path(QString::fromStdString(dto->agentstart).toULongLong(), QString::fromStdString(dto->agentend).toULongLong());
        if(ret.has_value())
        {
            _EdgeInfosPathQueryReturnDto->success = std::get<0>(ret.value());
            _EdgeInfosPathQueryReturnDto->errorMessage = std::get<1>(ret.value());
            _EdgeInfosPathQueryReturnDto->result = std::get<2>(ret.value());
            _EdgeInfosPathQueryReturnDto->path = oatpp::Vector<oatpp::String>::createShared();
            auto path = std::get<3>(ret.value());
            for(int i = 0; i < path.size(); i++)
            {
                _EdgeInfosPathQueryReturnDto->path->push_back(path.at(i));
            }
        }

    }
    return _EdgeInfosPathQueryReturnDto;
}

oatpp::Object<AgentsFormationsDto> DriverPool::inputAgentsFormationsQuery(const oatpp::Object<AgentsFormationsQueryDto>& dto)
{
    auto _AgentsFormationsDto = AgentsFormationsDto::createShared();
    _AgentsFormationsDto->agentsformations = oatpp::Vector<oatpp::Object<AgentsFormationsItemDto>>::createShared();
    auto itor = dto->agentids->begin();
    while(itor != dto->agentids->end())
    {
        auto itor_val = *itor;
        QString agentid = QString::fromStdString(itor_val);

        auto _formations = iagnt::InstagentFormationsPool::instance().get_agent_formation(agentid.toULongLong());

        if(_formations.has_value())
        {
            auto _AgentsFormationsItemDto = AgentsFormationsItemDto::createShared();
            _AgentsFormationsItemDto->agentid = itor_val;
            _AgentsFormationsItemDto->formation = FormationsItemDto::createShared();

            _AgentsFormationsItemDto->formation->formationSig = _formations.value().m_info.m_formationSig.toStdString();
            _AgentsFormationsItemDto->formation->formationCode = _formations.value().m_info.m_formationCode.toStdString();
            _AgentsFormationsItemDto->formation->formationName = _formations.value().m_info.m_formationName.toStdString();
            _AgentsFormationsItemDto->formation->formationNameI18n = _formations.value().m_info.m_formationNameI18n.toStdString();
            _AgentsFormationsItemDto->formation->formationPattern = _formations.value().m_info.m_formationPattern;
            _AgentsFormationsItemDto->formation->formationPatternParams = _formations.value().m_info.m_formationPatternParams.toStdString();

            const std::unordered_map<uint64_t,iagnt::InstagentFormationsPool::tagFormationMemberInfo> &_formationMembers = _formations.value().m_formationMembers;
            if(!_formationMembers.empty())
            {
                _AgentsFormationsItemDto->formation->formationMembers = oatpp::Vector<oatpp::Object<FormationMembersDto>>::createShared();
                for(auto jitor = _formationMembers.begin(); jitor != _formationMembers.end(); jitor++)
                {
                    auto _FormationMembersDto = FormationMembersDto::createShared();
                    _FormationMembersDto->agentId = QString::number(jitor->second.agentId).toStdString();
                    _FormationMembersDto->agentOffsetx = jitor->second.agentOffsetx;
                    _FormationMembersDto->agentOffsety = jitor->second.agentOffsety;
                    _FormationMembersDto->agentOffsetz = jitor->second.agentOffsetz;
                    _FormationMembersDto->isMainRoot = jitor->second.isMainRoot;
                    _FormationMembersDto->memberLevelPath = jitor->second.memberLevelPath.toStdString();
                    _FormationMembersDto->memberIndex = jitor->second.memberIndex;
                    _AgentsFormationsItemDto->formation->formationMembers->push_back(std::move(_FormationMembersDto));
                }
            }
            _AgentsFormationsDto->agentsformations->push_back(std::move(_AgentsFormationsItemDto));
        }
        itor++;
    }
    return _AgentsFormationsDto;
}

oatpp::Object<FormationsListDto> DriverPool::inputFormationsQuery(const oatpp::Object<FormationQueryDto>& dto)
{
    auto _FormationsListDto = FormationsListDto::createShared();
    _FormationsListDto->formations = oatpp::Vector<oatpp::Object<FormationsItemDto>>::createShared();
    auto itor = dto->formationsigs->begin();
    while(itor != dto->formationsigs->end())
    {
        auto itor_val = *itor;
        QString formationqueryinfo = QString::fromStdString(itor_val->formationqueryinfo);
        QString formationquerytype = QString::fromStdString(itor_val->formationquerytype);

        std::optional<iagnt::InstagentFormationsPool::tagFormationsItem>  _formations = std::nullopt;
        if(formationquerytype == "sig")
        {
            _formations = iagnt::InstagentFormationsPool::instance().get_formation(formationqueryinfo);
        }
        else if(formationquerytype == "code")
        {
            std::optional<QString> formationSig_opt = iagnt::InstagentFormationsPool::instance().get_formation_sig_by_code(formationqueryinfo);
            if(formationSig_opt.has_value())
            {
                QString formationSig = formationSig_opt.value();
                _formations = iagnt::InstagentFormationsPool::instance().get_formation(formationSig);
            }
        }

        if(_formations.has_value())
        {
            auto _FormationsItemDto = FormationsItemDto::createShared();

            _FormationsItemDto->formationSig = _formations.value().m_info.m_formationSig.toStdString();
            _FormationsItemDto->formationCode = _formations.value().m_info.m_formationCode.toStdString();
            _FormationsItemDto->formationName = _formations.value().m_info.m_formationName.toStdString();
            _FormationsItemDto->formationNameI18n = _formations.value().m_info.m_formationNameI18n.toStdString();
            _FormationsItemDto->formationPattern = _formations.value().m_info.m_formationPattern;
            _FormationsItemDto->formationPatternParams = _formations.value().m_info.m_formationPatternParams.toStdString();

            const std::unordered_map<uint64_t,iagnt::InstagentFormationsPool::tagFormationMemberInfo> &_formationMembers = _formations.value().m_formationMembers;
            if(!_formationMembers.empty())
            {
                _FormationsItemDto->formationMembers = oatpp::Vector<oatpp::Object<FormationMembersDto>>::createShared();
                for(auto jitor = _formationMembers.begin(); jitor != _formationMembers.end(); jitor++)
                {
                    auto _FormationMembersDto = FormationMembersDto::createShared();
                    _FormationMembersDto->agentId = QString::number(jitor->second.agentId).toStdString();
                    _FormationMembersDto->agentOffsetx = jitor->second.agentOffsetx;
                    _FormationMembersDto->agentOffsety = jitor->second.agentOffsety;
                    _FormationMembersDto->agentOffsetz = jitor->second.agentOffsetz;
                    _FormationMembersDto->isMainRoot = jitor->second.isMainRoot;
                    _FormationMembersDto->memberLevelPath = jitor->second.memberLevelPath.toStdString();
                    _FormationMembersDto->memberIndex = jitor->second.memberIndex;
                    _FormationsItemDto->formationMembers->push_back(std::move(_FormationMembersDto));
                }
            }
            _FormationsListDto->formations->push_back(std::move(_FormationsItemDto));
        }
        itor++;
    }
    return _FormationsListDto;

}

oatpp::Object<FormationAgentsDto> DriverPool::inputFormationsAgentsQuery(const oatpp::Object<FormationQueryDto>& dto)
{
    auto _FormationAgentsDto = FormationAgentsDto::createShared();
    _FormationAgentsDto->formationsagents = oatpp::Vector<oatpp::Object<FormationAgentsItemDto>>::createShared();

    auto itor = dto->formationsigs->begin();
    while(itor != dto->formationsigs->end())
    {
        auto itor_val = *itor;
        QString formationqueryinfo = QString::fromStdString(itor_val->formationqueryinfo);
        QString formationquerytype = QString::fromStdString(itor_val->formationquerytype);

        auto _FormationAgentsItemDto = FormationAgentsItemDto::createShared();
        _FormationAgentsItemDto->formationqueryinfo = formationqueryinfo.toStdString();
        _FormationAgentsItemDto->formationquerytype = formationquerytype.toStdString();

        std::vector<uint64_t>  _formationAgents;
        if(formationquerytype == "sig")
        {
            _formationAgents = iagnt::InstagentFormationsPool::instance().get_formation_agents(formationqueryinfo);
        }
        else if(formationquerytype == "code")
        {
            std::optional<QString> formationSig_opt = iagnt::InstagentFormationsPool::instance().get_formation_sig_by_code(formationqueryinfo);
            if(formationSig_opt.has_value())
            {
                QString formationSig = formationSig_opt.value();
                _formationAgents = iagnt::InstagentFormationsPool::instance().get_formation_agents(formationSig);
            }
        }

        if(!_formationAgents.empty())
        {
            _FormationAgentsItemDto->agents = oatpp::Vector<oatpp::String>::createShared();
            for(int i = 0; i < _formationAgents.size();i++)
            {
                _FormationAgentsItemDto->agents->push_back(QString::number(_formationAgents.at(i)).toStdString());
            }
        }
        _FormationAgentsDto->formationsagents->push_back(std::move(_FormationAgentsItemDto));
        itor++;
    }
    return _FormationAgentsDto;
}


oatpp::Object<FormationsAgentsChangeDto> DriverPool::inputFormationsAgentsSet(const oatpp::Object<FormationsAgentsChangeDto>& dto)
{
    auto _FormationsAgentsChangeDto = FormationsAgentsChangeDto::createShared();
    _FormationsAgentsChangeDto->formationagents = oatpp::Vector<oatpp::Object<FormationsAgentsChangeItemDto>>::createShared();

    auto itor = dto->formationagents->begin();
    while(itor != dto->formationagents->end())
    {
        auto itor_val = *itor;
        QString formationstr = QString::fromStdString(itor_val->formationstr);
        QString formationcode = QString::fromStdString(itor_val->formationcode);
        QString agentid = QString::fromStdString(itor_val->agentid);
        QString operate = QString::fromStdString(itor_val->operate);
        bool benableautocreatefromation = itor_val->benableautocreatefromation;

        auto _FormationsAgentsChangeItemDto = FormationsAgentsChangeItemDto::createShared();
        _FormationsAgentsChangeItemDto->formationstr = formationstr.toStdString();
        _FormationsAgentsChangeItemDto->formationcode = formationcode.toStdString();
        _FormationsAgentsChangeItemDto->agentid = agentid.toStdString();
        _FormationsAgentsChangeItemDto->operate = operate.toStdString();
        _FormationsAgentsChangeItemDto->benableautocreatefromation = benableautocreatefromation;
        _FormationsAgentsChangeItemDto->status = -111;
        if(operate == "moveto_sig")
        {
            _FormationsAgentsChangeItemDto->status = iagnt::InstagentFormationsPool::instance().move_agent_to_formation(agentid.toULongLong(), formationstr, benableautocreatefromation);
        }
        else if(operate == "removefrom_sig")
        {
            iagnt::InstagentFormationsPool::instance().remove_agent_from_formation_to_cycle(agentid.toULongLong(), formationstr);
            _FormationsAgentsChangeItemDto->status = 1;
        }
        else if(operate == "moveto_code")
        {
            std::optional<QString> formationSig_opt = iagnt::InstagentFormationsPool::instance().get_formation_sig_by_code(formationstr);
            if(formationSig_opt.has_value())
            {
                QString formationSig = formationSig_opt.value();
                _FormationsAgentsChangeItemDto->status = iagnt::InstagentFormationsPool::instance().move_agent_to_formation(agentid.toULongLong(), formationSig, benableautocreatefromation);
            }
        }
        else if(operate == "removefrom_code")
        {
            std::optional<QString> formationSig_opt = iagnt::InstagentFormationsPool::instance().get_formation_sig_by_code(formationstr);
            if(formationSig_opt.has_value())
            {
                QString formationSig = formationSig_opt.value();
                iagnt::InstagentFormationsPool::instance().remove_agent_from_formation_to_cycle(agentid.toULongLong(), formationSig);
                _FormationsAgentsChangeItemDto->status = 1;
            }
        }
        else if(operate == "append_formation")
        {
            iagnt::InstagentFormationsPool::instance().append_formation(formationstr,formationcode);
            _FormationsAgentsChangeItemDto->status = 1;
        }
        else if(operate == "remove_formation_by_sig")
        {
            iagnt::InstagentFormationsPool::instance().remove_formation_bysig(formationstr);
            _FormationsAgentsChangeItemDto->status = 1;
        }
        else if(operate == "remove_formation_by_code")
        {
            iagnt::InstagentFormationsPool::instance().remove_formation_bycode(formationstr);
            _FormationsAgentsChangeItemDto->status = 1;
        }

        _FormationsAgentsChangeDto->formationagents->push_back(std::move(_FormationsAgentsChangeItemDto));
        itor++;
    }
    return _FormationsAgentsChangeDto;
}


oatpp::Object<AttachAgentsDto> DriverPool::queryAttachAgents()
{
    struct parentinfo{
        parentinfo() {}
        QString AgentName;
        QString AgentDesc;
        bool bChild;
        struct childinfo{
            QString childName;
            QString childDesc;
        };
        std::unordered_map<uint64_t,childinfo> childs;
    };
    std::unordered_map<uint64_t, parentinfo> _attachInfos;
    std::unordered_map<uint64_t, uint64_t> _attachchildInfos;
    auto parent_prefix = gaeacomm::ConnectionRedis::get_parent_();
    auto matchlist = RedisManager::getInstance().get_all_match_key(parent_prefix);
    for(auto item : matchlist)
    {
        QString bidstr = QString::fromStdString(item);
        QString parentid_val = bidstr.mid(parent_prefix.size(), bidstr.size() - parent_prefix.size());

        UINT64 parent_id = parentid_val.toULongLong();

        QString AgentName;
        QString AgentDesc;
        AgentDataDriver* pchildagent = dynamic_cast<AgentDataDriver*>(get_driver_by_agent_id(parentid_val.toULongLong()));
        if(pchildagent)
        {
            AgentName = pchildagent->getAgentName();
            AgentDesc = pchildagent->getAgentDesc();
        }
        auto _attachInfo_itor = _attachInfos.find(parent_id);
        parentinfo * _pparentinfo = nullptr;
        if(_attachInfo_itor == _attachInfos.end())
        {
            parentinfo _parentinfo;
            _parentinfo.AgentName = AgentName;
            _parentinfo.AgentDesc = AgentDesc;
            _parentinfo.bChild = false;
            _attachInfos.insert(std::make_pair(parent_id, std::move(_parentinfo)));
        }
        _pparentinfo = &_attachInfos.at(parent_id);

        if(_pparentinfo)
        {
            _pparentinfo->AgentName = AgentName;
            _pparentinfo->AgentDesc = AgentDesc;

            auto child_prefix = gaeacomm::ConnectionRedis::get_child_();
            auto attach_hashmap_val = RedisManager::getInstance().get_hscan_match_key(bidstr.toStdString(),child_prefix);

            for(auto attach_hashmap_val_itor = attach_hashmap_val.begin(); attach_hashmap_val_itor != attach_hashmap_val.end(); attach_hashmap_val_itor++)
            {
                if(attach_hashmap_val_itor->first.startsWith(PLACEHOLDER_STR))
                {
                    continue;
                }
                QString modsigstr_val = attach_hashmap_val_itor->first.mid(child_prefix.size(), attach_hashmap_val_itor->first.size() - child_prefix.size());
                QJsonObject childinfo = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(attach_hashmap_val_itor->second));

                UINT64 child_id = modsigstr_val.toULongLong();

                auto _ischildattachInfo_itor = _attachInfos.find(child_id);
                if(_ischildattachInfo_itor != _attachInfos.end())
                {
                    _ischildattachInfo_itor->second.bChild = true;
                }
                _attachchildInfos.insert(std::make_pair(child_id, parent_id));
                parentinfo::childinfo _childinfo;
                _childinfo.childName = childinfo.value("agentName").toString();
                _childinfo.childDesc = childinfo.value("agentDesc").toString();
                _pparentinfo->childs.insert(std::make_pair(child_id, _childinfo));
            }
        }
    };

    auto __attachchildInfos_itor = _attachchildInfos.begin();
    while(__attachchildInfos_itor != _attachchildInfos.end())
    {
        auto _ischildattachInfo_itor = _attachInfos.find(__attachchildInfos_itor->first);
        if(_ischildattachInfo_itor != _attachInfos.end())
        {
            _ischildattachInfo_itor->second.bChild = true;
        }
        __attachchildInfos_itor++;
    }
    QJsonArray attachagents;
    auto _attachInfos_itor = _attachInfos.begin();
    while(_attachInfos_itor != _attachInfos.end())
    {
        if(!_attachInfos_itor->second.bChild)
        {
            QJsonObject attachagentitem;

            QJsonArray attachchilds;
            auto _child_itor = _attachInfos_itor->second.childs.begin();
            while(_child_itor != _attachInfos_itor->second.childs.end())
            {
                QJsonObject attachagentchilditem;
                attachagentchilditem.insert("childagentId",QString::number(_child_itor->first));
                attachagentchilditem.insert("childName",_child_itor->second.childName);
                attachagentchilditem.insert("childDesc",_child_itor->second.childDesc);
                attachchilds.append(attachagentchilditem);
                _child_itor++;
            }
            attachagentitem.insert("parentagentId",QString::number(_attachInfos_itor->first));
            attachagentitem.insert("parentName",_attachInfos_itor->second.AgentName);
            attachagentitem.insert("parentDesc",_attachInfos_itor->second.AgentDesc);
            attachagentitem.insert("attachchilds",attachchilds);
            attachagents.append(attachagentitem);
        }
        _attachInfos_itor++;
    }
    QJsonObject resultObj;
    resultObj.insert("attachagents",attachagents);
    oatpp::String str = aos::AosKernelCommon::json_object_to_string(resultObj).toStdString();
    oatpp::Object<AttachAgentsDto> result = m_jsonmapper->readFromString<oatpp::Object<AttachAgentsDto>>(str);
    return result;
}

oatpp::Object<AgentQueryStatusDto> DriverPool::queryAgentRunningStatus(const oatpp::Object<AgentQueryRunningDto> &dto)
{
    auto AgentQueryStatusdto = AgentQueryStatusDto::createShared();
    AgentQueryStatusdto->agentsStatus = oatpp::Vector<oatpp::Object<AgentStatusDto>>::createShared();

    auto itor = dto->agentsId->begin();
    while(itor != dto->agentsId->end())
    {
        auto agentstatus = AgentStatusDto::createShared();
        auto agentId = QString::fromStdString(*itor);
        agentstatus->agentId = agentId.toStdString();

        BaseDataDriver * pBaseDataDriver = findTargetDriver(agentId.toULongLong());
        iagnt::Instagent * pRuntimeAgent =
            iagnt::InstagentPool::instance()->instagnt_or_null(agentId.toULongLong());
        if(pBaseDataDriver && pBaseDataDriver->driver_type() == BaseDataDriver::E_DRIVER_TYPE_AGENT && pRuntimeAgent)
        {
            AgentDataDriver* pAgentDataDriver = dynamic_cast<AgentDataDriver*>(pBaseDataDriver);
            if(pAgentDataDriver)
            {
                agentstatus->agentKey = pAgentDataDriver->agentkey().toStdString();
                agentstatus->agentsSeningMediasStatus = oatpp::Vector<oatpp::Object<AgentSensingMediaStatusDto>>::createShared();
                const auto lifespanStatus = pRuntimeAgent->get_lifespan_status();
                const bool recycled =
                    lifespanStatus == iagnt::Instagent::E_LIFESPAN_STATUS_INVALID_STOP_STEP_CLEAR_RES ||
                    lifespanStatus == iagnt::Instagent::E_LIFESPAN_STATUS_INVALID;
                agentstatus->agentStatus = recycled ? c_unrunning : c_running;

                if(!recycled)
                {
                    auto sensingmedias = pAgentDataDriver->getSeningMediaId();
                    auto mapitor = sensingmedias.begin();
                    while(mapitor != sensingmedias.end())
                    {
                        auto sensingmediastatus = AgentSensingMediaStatusDto::createShared();
                        sensingmediastatus->sensingMediaId = QString::number(mapitor->first).toStdString();
                        sensingmediastatus->sensingMediaFieldId = QString::number(mapitor->second.m_fieldid).toStdString();
                        sensingmediastatus->sensingMediaFieldKey = mapitor->second.m_fieldkey.toStdString();
                        sensingmediastatus->sensingMediaModsig = QString::number(mapitor->second.m_sensingmediaid).toStdString();
                        agentstatus->agentsSeningMediasStatus->push_back(sensingmediastatus);
                        mapitor++;
                    }
                }
            }
        }
        else
        {
            agentstatus->agentStatus = c_unrunning;
            agentstatus->agentError = c_agent_id_unknown;
        }

        AgentQueryStatusdto->agentsStatus->push_back(agentstatus);
        itor++;
    }
    return AgentQueryStatusdto;
}

oatpp::Object<AgentOperateReturnDto> DriverPool::inputAgentOperate(const oatpp::Object<AgentOperateDto> &dto)
{
    auto agentoperatereturn = AgentOperateReturnDto::createShared();
    auto agentId = QString::fromStdString(dto->agentId);
    auto operate = QString::fromStdString(dto->operate);

    agentoperatereturn->agentOperate = dto;

    if(operate == c_logout)
    {
        if(removeTargetDriver(agentId.toULongLong()))
        {
            agentoperatereturn->operateStatus = c_exec_succeed;
        }
        else
        {
            agentoperatereturn->operateStatus = c_exec_failed;
            agentoperatereturn->operateError = c_agent_id_unknown;
        }
    }
    else if(operate == c_reset)
    {
        auto agentids = iagnt::InstagentPool::instance()->instagent_ids();
        bool bRet = true;
        for(auto agentid : agentids)
        {
            bRet &= removeTargetDriver(agentid);
        }
        if(bRet)
        {
            agentoperatereturn->operateStatus = c_exec_succeed;
        }
        else
        {
            agentoperatereturn->operateStatus = c_exec_failed;
            agentoperatereturn->operateError = c_agent_id_unknown;
        }
    }
    else
    {
        agentoperatereturn->operateStatus = c_exec_failed;
        agentoperatereturn->operateError = c_agent_operate_unknown;
    }

    return agentoperatereturn;
}

oatpp::Object<AgentRuntimeQueryReturnDto> DriverPool::inputAgentRuntimeQuery(const oatpp::Object<AgentRuntimeQueryDto> &dto)
{
    auto agentoperatereturn = AgentRuntimeQueryReturnDto::createShared();
    agentoperatereturn->agentRuntime = oatpp::Vector<oatpp::Object<AgentRuntimeQueryReturnSubDto>>::createShared();

    auto itor = dto->agentRuntimeIds->begin();
    while(itor != dto->agentRuntimeIds->end())
    {
        auto agentstatus = AgentRuntimeQueryReturnSubDto::createShared();
        auto agentRuntimeId = QString::fromStdString(*itor);
        agentstatus->agentRuntimeId = agentRuntimeId.toStdString();
        agentstatus->agentsId = oatpp::Vector<oatpp::data::mapping::type::String>::createShared();
        {
            QReadLocker locker(&m_agentruntimeDrivers_mutex);
            auto _agentruntimeDrivers_itor = std::find_if(m_agentruntimeDrivers.begin(),
                                                          m_agentruntimeDrivers.end(),[&](const std::unordered_map<QString, std::unordered_map<UINT64, BaseDataDriver*>>::value_type & vt){
                                                              return (vt.first == agentRuntimeId) ? true : false;
                                                          });
            if(_agentruntimeDrivers_itor != m_agentruntimeDrivers.end())
            {
                auto mapitor = _agentruntimeDrivers_itor->second.begin();
                while(mapitor != _agentruntimeDrivers_itor->second.end())
                {
                    if(mapitor->second)
                    {
                        agentstatus->agentsId->push_back(QString::number(mapitor->second->id()).toStdString());
                    }
                    mapitor++;
                }
                agentstatus->operateStatus = "running";
            }
            else
            {
                agentstatus->operateStatus = "unrunning";
                agentstatus->operateError = "agent_runtime_id_unknown";
            }
        }
        agentoperatereturn->agentRuntime->push_back(agentstatus);
        itor++;
    }
    return agentoperatereturn;
}

oatpp::Object<SeningMediaQueryStatusReturnDto> DriverPool::inputSensingMediaQuery(const oatpp::Object<SeningMediaQueryStatusDto> &dto)
{
    auto agentoperatereturn = SeningMediaQueryStatusReturnDto::createShared();
    agentoperatereturn->seningMediaQueryRet = oatpp::Vector<oatpp::Object<SeningMediaQueryItemReturnDto>>::createShared();

    auto itor = dto->seningMediaIds->begin();
    while(itor != dto->seningMediaIds->end())
    {
        auto sensingmediaitemtatus = SeningMediaQueryItemReturnDto::createShared();
        auto sensingmediaId = QString::fromStdString(*itor);
        sensingmediaitemtatus->seningMediaId = sensingmediaId.toStdString();

        uint64_t sensingmediaid = sensingmediaId.toULongLong();
        QString agentid;
        QString sensingMediaModsig;
        QString sensingMediaFieldId;
        QString sensingMediaFieldKey;
        {
            QReadLocker locker(&m_agentruntimeDrivers_mutex);
            auto _agentruntimeDrivers_itor = std::find_if(m_agentruntimeDrivers.begin(),
                                                          m_agentruntimeDrivers.end(),[&](const std::unordered_map<QString, std::unordered_map<UINT64, BaseDataDriver*>>::value_type & vt){
                                                              auto &listdrivers = vt.second;
                                                              auto listdrivers_itor = listdrivers.begin();
                                                              while(listdrivers_itor != listdrivers.end())
                                                              {
                                                                  if(listdrivers_itor->second)
                                                                  {
                                                                      AgentDataDriver* pAgentDataDriver = dynamic_cast<AgentDataDriver*>(listdrivers_itor->second);
                                                                      if(pAgentDataDriver)
                                                                      {
                                                                          auto sensingmedias = pAgentDataDriver->getSeningMediaId();
                                                                          auto mapitor = std::find_if(sensingmedias.begin(),
                                                                                                      sensingmedias.end(),
                                                                                                      [&](const std::unordered_map<uint64_t, tagSensingMediaInfo>::value_type & vt){
                                                                                                          return  vt.first == sensingmediaid;
                                                                                                      });
                                                                          if(mapitor != sensingmedias.end())
                                                                          {
                                                                              agentid = QString::number(pAgentDataDriver->get_instagent_id());
                                                                              sensingMediaFieldId = QString::number(mapitor->second.m_fieldid);
                                                                              sensingMediaFieldKey = mapitor->second.m_fieldkey;
                                                                              sensingMediaModsig = QString::number(mapitor->second.m_sensingmediaid);
                                                                              return true;
                                                                          }
                                                                      }
                                                                  }
                                                                  listdrivers_itor++;
                                                              }

                                                              return false;
                                                          });
            if(_agentruntimeDrivers_itor != m_agentruntimeDrivers.end())
            {
                sensingmediaitemtatus->agentId = agentid.toStdString();
                sensingmediaitemtatus->sensingMediaFieldId = sensingMediaFieldId.toStdString();
                sensingmediaitemtatus->sensingMediaFieldKey = sensingMediaFieldKey.toStdString();
                sensingmediaitemtatus->sensingMediaModsig = sensingMediaModsig.toStdString();
            }
            else
            {
                sensingmediaitemtatus->errorreason = "sensingmedia_id_unknown";
            }
        }
        agentoperatereturn->seningMediaQueryRet->push_back(sensingmediaitemtatus);
        itor++;
    }
    return agentoperatereturn;
}

oatpp::Object<EventsPageQueryReturnDto> DriverPool::inputEventsPageQuery(const oatpp::Object<EventsPageQueryDto> &dto)
{
    auto agentoperatereturn = EventsPageQueryReturnDto::createShared();
    agentoperatereturn->timelines = oatpp::Vector<oatpp::Object<Runtime_timelines_Dto>>::createShared();
    auto itor = m_events.begin();
    while(itor != m_events.end())
    {
        std::unordered_map<UINT64, tagTimelineitem> &val = itor->second;
        auto itor2 = val.begin();
        while(itor2 != val.end())
        {
            oatpp::String str = aos::AosKernelCommon::json_object_to_string(itor2->second.eventtimelineinfo).toStdString();
            agentoperatereturn->timelines ->push_back(m_jsonmapper->readFromString<oatpp::Object<Runtime_timelines_Dto>>(str));
            itor2++;
        }
        itor++;
    }
    return agentoperatereturn;
}

void DriverPool::remove_kernelaos_idsn(const QString &idsn)
{
    BaseDataDriver* pBaseDataDriver = nullptr;
    QWriteLocker locker(&m_agentdataDrivers_mutex);
    auto itor = std::find_if(m_agentDataDrivers.begin(),
                             m_agentDataDrivers.end(),
                             [&](const std::unordered_map<QString, std::unordered_map<UINT64,BaseDataDriver*>>::value_type & vt){
                                 auto listdrivers_itor = vt.second.begin();
                                 while(listdrivers_itor != vt.second.end())
                                 {
                                     if(listdrivers_itor->second && listdrivers_itor->second->driver_type() != BaseDataDriver::E_DRIVER_TYPE_AGENT)
                                     {
                                         PhosDataDriver* pPhosDataDriver  = dynamic_cast<PhosDataDriver*>(listdrivers_itor->second);
                                         if(pPhosDataDriver->idsn() == idsn)
                                         {
                                             pBaseDataDriver = listdrivers_itor->second;
                                             return true;
                                         }
                                     }
                                     listdrivers_itor++;
                                 }

                                 return false;

                             });
    if(itor != m_agentDataDrivers.end())
    {
        if(pBaseDataDriver)
        {
            ///////////////////////////////////////////////////
            removedataDriversMap(pBaseDataDriver->getIdStr());
            ///////////////////////////////////////////////////

            PhosDataDriver* pPhosDataDriverTmp = dynamic_cast<PhosDataDriver*>(pBaseDataDriver);
            if(pPhosDataDriverTmp)
            {
                disconnect(pPhosDataDriverTmp, &PhosDataDriver::removeSig, this, &DriverPool::removeSlot);
            }

            pBaseDataDriver->deleteLater();
        }
        m_agentDataDrivers.erase(itor);
    }
}

void DriverPool::setGaeactorHubManager(GaeactorHubInstance *pGaeactorHubManager)
{
    m_pGaeactorHubManager = pGaeactorHubManager;
}

void DriverPool::event_ctrl(eventutils::E_RUNNING_STATUS_TYPE newRunning_status)
{
    if(newRunning_status != eventutils::E_RUNNING_STATUS_TYPE_FREE)
    {
        interrupt_current_step_batch();
    }

    if(m_peventDriver)
    {
        m_peventDriver->setRunning_status(newRunning_status);
    }
    if(m_pStepEventDriver)
    {
        switch (newRunning_status) {
        case eventutils::E_RUNNING_STATUS_TYPE_START:
        {
            init_step_event_driver();
            start_step_event_driver();
            ConfigManager::getInstance().reset_sim_timesttamp();
            ConfigManager::getInstance().reset_physics_timestamp();
            ConfigManager::getInstance().reset_utc_timestamp_begin();
        }break;
        case eventutils::E_RUNNING_STATUS_TYPE_PAUSE:
        {
        }break;

        case eventutils::E_RUNNING_STATUS_TYPE_RESUME:
        {
        }break;
        case eventutils::E_RUNNING_STATUS_TYPE_STOP:
        {
            stop_step_event_driver();
            ConfigManager::getInstance().reset_sim_timesttamp();
            ConfigManager::getInstance().reset_physics_timestamp();
        }break;

        default:
            break;
        }
        m_pStepEventDriver->setRunning_status(newRunning_status);
    }
}

void DriverPool::transmitDataCallback(const BYTE *pData, UINT32 iLen)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    INT32 datatype = *(INT32*)(pData);
    switch (datatype) {
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_EVENT:
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_EVENT_ARRAY:
    {
        deal_transmitDataCallback(pData, iLen);

        if (lavic_should_publish_event_ws_frame(pData, iLen) && m_pTransTool) {
            auto ptransmitmanager = m_pTransTool->ptransmitmanager();
            if (ptransmitmanager) {
                ptransmitmanager->sendBinaryData(pData, iLen);
            }
        }
    }
    break;
    default:
        break;
    }
}


}
