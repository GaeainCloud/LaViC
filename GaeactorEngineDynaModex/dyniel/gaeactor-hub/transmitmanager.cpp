#pragma execution_character_set("utf-8")
#include "RouteGraph.h"
#include "transmitmanager.h"
#include <iostream>
#include <sstream>
#include <algorithm>
#include <atomic>
#include <cstring>
#include <cstdlib>
#include <mutex>
#include <string>
#include <unordered_map>

#ifdef USING_GAEACTOR_EXPORT_LIB
#include "gaeactor_transmit_define.h"
#include "gaeactortransmitmanager.h"
#else
#endif

#include "gaeactor_transmit_interface.h"
#include <QTimer>
#include <iostream>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QJsonDocument>

#include "internal_transformdata_define.h"
#include "head_define.h"
#include "LocationHelper.h"
#include <QWebSocketServer>
#include <QWebSocket>
#include "configmanager.h"
#include "KlusterWebSocketServer.h"
#include "src/OriginalDateTime.h"
#include "src/OriginalThread.h"
#include "AosKernelCommon.h"
#include "loghelper.h"
#include "runningmodeconfig.h"
#include "./proto/protoc/AgentPositionInfo.pb.h"
#include "./proto/protoc/AgentCommSnrInfo.pb.h"
#include "./proto/protoc/AgentRelationInfo.pb.h"
#include "./proto/protoc/SimParamsInfo.pb.h"
#include "redismanager.h"

#include "easy/profiler.h"
#include "settingsconfig.h"
#include "datadriver/driverpool.h"
#include "InstagentPool.h"
#include "Instagent.h"
#include "GaeaComm.h"
#include "./datadriver/TaskThreadPoolEx.h"

#include "DemCalculator.h"

namespace {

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

bool lavic_runtime_ws_backpressure_enabled()
{
    return !lavic_env_disabled("LAVIC_RUNTIME_WS_BACKPRESSURE");
}

bool lavic_runtime_drop_ws_frames_without_clients_enabled()
{
    return !lavic_env_disabled("LAVIC_RUNTIME_DROP_WS_FRAMES_WITHOUT_CLIENTS");
}

bool lavic_runtime_sensor_display_ws_enabled()
{
    return !lavic_env_disabled("LAVIC_RUNTIME_SENSOR_DISPLAY_WS");
}

bool lavic_is_friendly_detection_event(const transdata_eventInfo& event_info)
{
    return geactorhub::DriverPool::getInstance().isFriendlyDetectionEvent(event_info);
}

QByteArray lavic_filter_friendly_detection_events(const E_CHANNEL_TRANSMITDATA_TYPE channel_type,
                                                   const BYTE* payload,
                                                   const UINT32 payload_len)
{
    if(payload == nullptr || payload_len == 0)
    {
        return {};
    }

    if(channel_type == E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_EVENT_ARRAY)
    {
        if(payload_len % sizeof(transeventlistdatasimple) != 0)
        {
            return QByteArray(reinterpret_cast<const char*>(payload), static_cast<int>(payload_len));
        }

        const auto* source = reinterpret_cast<const transeventlistdatasimple*>(payload);
        const UINT32 count = payload_len / sizeof(transeventlistdatasimple);
        QByteArray filtered;
        filtered.reserve(static_cast<int>(payload_len));
        for(UINT32 index = 0; index < count; ++index)
        {
            if(lavic_is_friendly_detection_event(source[index].event.eventifo))
            {
                continue;
            }
            filtered.append(reinterpret_cast<const char*>(&source[index]),
                            static_cast<int>(sizeof(transeventlistdatasimple)));
        }
        return filtered;
    }

    if(channel_type == E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_EVENT)
    {
        if(payload_len < sizeof(transeventlistdata))
        {
            return QByteArray(reinterpret_cast<const char*>(payload), static_cast<int>(payload_len));
        }

        const auto* header = reinterpret_cast<const transeventlistdata*>(payload);
        const UINT32 available = (payload_len - sizeof(transeventlistdata)) / sizeof(transeventdata);
        if(header->eventcount > available)
        {
            return QByteArray(reinterpret_cast<const char*>(payload), static_cast<int>(payload_len));
        }

        QByteArray filtered;
        filtered.reserve(static_cast<int>(payload_len));
        transeventlistdata filtered_header = *header;
        filtered_header.eventcount = 0;
        filtered.append(reinterpret_cast<const char*>(&filtered_header),
                        static_cast<int>(sizeof(filtered_header)));
        const auto* events = reinterpret_cast<const transeventdata*>(payload + sizeof(transeventlistdata));
        for(UINT32 index = 0; index < header->eventcount; ++index)
        {
            if(lavic_is_friendly_detection_event(events[index].eventifo))
            {
                continue;
            }
            filtered.append(reinterpret_cast<const char*>(&events[index]),
                            static_cast<int>(sizeof(transeventdata)));
            ++filtered_header.eventcount;
        }
        if(filtered_header.eventcount == 0)
        {
            return {};
        }
        memcpy(filtered.data(), &filtered_header, sizeof(filtered_header));
        return filtered;
    }

    return QByteArray(reinterpret_cast<const char*>(payload), static_cast<int>(payload_len));
}

QByteArray lavic_build_channel_frame(const E_CHANNEL_TRANSMITDATA_TYPE channel_type,
                                     const QByteArray& payload)
{
    const UINT32 payload_len = static_cast<UINT32>(payload.size());
    QByteArray frame;
    frame.resize(static_cast<int>(sizeof(channel_type) + sizeof(payload_len) + payload_len));
    memcpy(frame.data(), &channel_type, sizeof(channel_type));
    memcpy(frame.data() + sizeof(channel_type), &payload_len, sizeof(payload_len));
    if(payload_len > 0)
    {
        memcpy(frame.data() + sizeof(channel_type) + sizeof(payload_len), payload.constData(), payload_len);
    }
    return frame;
}

UINT64 lavic_runtime_sensor_display_ws_interval_ms()
{
    return lavic_env_uint64("LAVIC_RUNTIME_SENSOR_DISPLAY_INTERVAL_MS", 1000, 10, 5000);
}

UINT64 lavic_runtime_relation_update_ws_interval_ms()
{
    return lavic_env_uint64("LAVIC_RUNTIME_RELATION_UPDATE_INTERVAL_MS", 2000, 50, 10000);
}

UINT64 lavic_runtime_comm_snr_ws_interval_ms()
{
    return lavic_env_uint64("LAVIC_RUNTIME_COMM_SNR_INTERVAL_MS", 2000, 100, 10000);
}

UINT64 lavic_runtime_position_display_ws_interval_ms()
{
    return lavic_env_uint64("LAVIC_RUNTIME_POSITION_DISPLAY_INTERVAL_MS", 200, 33, 2000);
}

bool lavic_event_mode_needs_immediate_ws(const E_EVENT_MODE event_type)
{
    return event_type == E_EVENT_MODE_ADD ||
           event_type == E_EVENT_MODE_REMOVE ||
           event_type == E_EVENT_MODE_NULL;
}

bool lavic_event_payload_needs_immediate_ws(const E_CHANNEL_TRANSMITDATA_TYPE channel_type,
                                           const BYTE* payload,
                                           const UINT32 payload_len)
{
    if(payload == nullptr || payload_len == 0)
    {
        return true;
    }

    if(channel_type == E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_EVENT)
    {
        if(payload_len < sizeof(transeventlistdata))
        {
            return true;
        }
        const auto* event_data = reinterpret_cast<const transeventlistdata*>(payload);
        return lavic_event_mode_needs_immediate_ws(event_data->eventType);
    }

    if(channel_type == E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_EVENT_ARRAY)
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

bool lavic_interval_gate(std::atomic<UINT64>& last_publish_ms, const UINT64 interval_ms)
{
    const UINT64 now_ms = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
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

UINT64 lavic_hash_mix(UINT64 hash, const UINT64 value)
{
    constexpr UINT64 fnv_prime = 1099511628211ULL;
    UINT64 data = value;
    for(int byte_index = 0; byte_index < 8; ++byte_index)
    {
        hash ^= static_cast<BYTE>(data & 0xffU);
        hash *= fnv_prime;
        data >>= 8U;
    }
    return hash;
}

UINT64 lavic_hash_bytes(UINT64 hash, const BYTE* data, const UINT32 len)
{
    constexpr UINT64 fnv_prime = 1099511628211ULL;
    if(data == nullptr)
    {
        return hash;
    }
    for(UINT32 index = 0; index < len; ++index)
    {
        hash ^= data[index];
        hash *= fnv_prime;
    }
    return hash;
}

UINT64 lavic_hash_string(UINT64 hash, const std::string& value)
{
    hash = lavic_hash_mix(hash, static_cast<UINT64>(value.size()));
    return lavic_hash_bytes(hash,
                            reinterpret_cast<const BYTE*>(value.data()),
                            static_cast<UINT32>(value.size()));
}

bool lavic_proto_read_varint(const BYTE*& ptr, const BYTE* end, UINT64& value)
{
    value = 0;
    UINT32 shift = 0;
    while(ptr < end && shift <= 63)
    {
        const BYTE byte = *ptr++;
        value |= static_cast<UINT64>(byte & 0x7fU) << shift;
        if((byte & 0x80U) == 0)
        {
            return true;
        }
        shift += 7;
    }
    return false;
}

bool lavic_proto_skip_field(const INT32 wire_type, const BYTE*& ptr, const BYTE* end)
{
    UINT64 len_or_value = 0;
    switch(wire_type)
    {
    case 0:
        return lavic_proto_read_varint(ptr, end, len_or_value);
    case 1:
        if(end - ptr < 8)
        {
            return false;
        }
        ptr += 8;
        return true;
    case 2:
        if(!lavic_proto_read_varint(ptr, end, len_or_value) ||
           static_cast<UINT64>(end - ptr) < len_or_value)
        {
            return false;
        }
        ptr += len_or_value;
        return true;
    case 5:
        if(end - ptr < 4)
        {
            return false;
        }
        ptr += 4;
        return true;
    default:
        return false;
    }
}

bool lavic_proto_read_string(const BYTE*& ptr, const BYTE* end, std::string& value)
{
    UINT64 len = 0;
    if(!lavic_proto_read_varint(ptr, end, len) ||
       static_cast<UINT64>(end - ptr) < len)
    {
        return false;
    }
    value.assign(reinterpret_cast<const char*>(ptr), static_cast<size_t>(len));
    ptr += len;
    return true;
}

struct LavicSensorInfoKey
{
    std::string source_sensingmediaid;
    std::string wave_modsig_id;
    UINT64 wave_usage = 0;
    UINT64 wave_field_media_id = 0;
    bool has_source_sensingmediaid = false;
    bool has_wave_modsig_id = false;
    bool has_wave_usage = false;
    bool has_wave_field_media_id = false;
};

bool lavic_extract_sensorinfo_key(const BYTE* payload, const UINT32 payload_len, LavicSensorInfoKey& key)
{
    const BYTE* ptr = payload;
    const BYTE* end = payload + payload_len;
    bool parsed_any = false;

    while(ptr < end)
    {
        UINT64 tag = 0;
        if(!lavic_proto_read_varint(ptr, end, tag))
        {
            return parsed_any;
        }

        const INT32 field_number = static_cast<INT32>(tag >> 3U);
        const INT32 wire_type = static_cast<INT32>(tag & 0x07U);
        if(field_number == 4 && wire_type == 2)
        {
            if(!lavic_proto_read_string(ptr, end, key.source_sensingmediaid))
            {
                return parsed_any;
            }
            key.has_source_sensingmediaid = true;
            parsed_any = true;
            continue;
        }
        if(field_number == 11 && wire_type == 0)
        {
            if(!lavic_proto_read_varint(ptr, end, key.wave_usage))
            {
                return parsed_any;
            }
            key.has_wave_usage = true;
            parsed_any = true;
            continue;
        }
        if(field_number == 14 && wire_type == 0)
        {
            if(!lavic_proto_read_varint(ptr, end, key.wave_field_media_id))
            {
                return parsed_any;
            }
            key.has_wave_field_media_id = true;
            parsed_any = true;
            continue;
        }
        if(field_number == 15 && wire_type == 2)
        {
            if(!lavic_proto_read_string(ptr, end, key.wave_modsig_id))
            {
                return parsed_any;
            }
            key.has_wave_modsig_id = true;
            parsed_any = true;
            continue;
        }
        if(!lavic_proto_skip_field(wire_type, ptr, end))
        {
            return parsed_any;
        }
    }

    return parsed_any;
}

bool lavic_sensor_hexidx_frame_key(const INT32 datatype,
                                   const BYTE* payload,
                                   const UINT32 payload_len,
                                   UINT64& key)
{
    const BYTE* ptr = payload;
    const BYTE* end = payload + payload_len;
    std::string uildsrc;
    std::string uilddst;
    LavicSensorInfoKey sensor_key;
    UINT64 display_mode = 0;
    bool has_uildsrc = false;
    bool has_uilddst = false;
    bool has_display_mode = false;
    bool has_sensor_key = false;
    bool has_coverage_payload = false;
    bool parsed_any = false;

    while(ptr < end)
    {
        UINT64 tag = 0;
        if(!lavic_proto_read_varint(ptr, end, tag))
        {
            break;
        }

        const INT32 field_number = static_cast<INT32>(tag >> 3U);
        const INT32 wire_type = static_cast<INT32>(tag & 0x07U);
        if(field_number == 1 && wire_type == 2)
        {
            if(!lavic_proto_read_string(ptr, end, uildsrc))
            {
                break;
            }
            has_uildsrc = true;
            parsed_any = true;
            continue;
        }
        if(field_number == 2 && wire_type == 2)
        {
            if(!lavic_proto_read_string(ptr, end, uilddst))
            {
                break;
            }
            has_uilddst = true;
            parsed_any = true;
            continue;
        }
        if(field_number == 3 && wire_type == 0)
        {
            if(!lavic_proto_read_varint(ptr, end, display_mode))
            {
                break;
            }
            has_display_mode = true;
            parsed_any = true;
            continue;
        }
        if(field_number == 4 && wire_type == 2)
        {
            UINT64 len = 0;
            if(!lavic_proto_read_varint(ptr, end, len) ||
               static_cast<UINT64>(end - ptr) < len)
            {
                break;
            }
            has_sensor_key = lavic_extract_sensorinfo_key(ptr, static_cast<UINT32>(len), sensor_key);
            ptr += len;
            parsed_any = true;
            continue;
        }
        if((field_number == 5 || field_number == 6) && wire_type == 2)
        {
            has_coverage_payload = true;
        }
        if(!lavic_proto_skip_field(wire_type, ptr, end))
        {
            break;
        }
    }

    if(!parsed_any)
    {
        return false;
    }

    constexpr UINT64 fnv_offset = 1469598103934665603ULL;
    key = lavic_hash_mix(fnv_offset, static_cast<UINT64>(datatype));
    key = lavic_hash_string(key, uildsrc);
    key = lavic_hash_string(key, uilddst);
    key = lavic_hash_mix(key, has_display_mode ? display_mode : 0ULL);
    key = lavic_hash_mix(key, has_uildsrc ? 1ULL : 0ULL);
    key = lavic_hash_mix(key, has_uilddst ? 1ULL : 0ULL);
    key = lavic_hash_mix(key, has_sensor_key ? 1ULL : 0ULL);
    key = lavic_hash_mix(key, has_coverage_payload ? 1ULL : 0ULL);
    key = lavic_hash_string(key, sensor_key.source_sensingmediaid);
    key = lavic_hash_string(key, sensor_key.wave_modsig_id);
    key = lavic_hash_mix(key, sensor_key.has_wave_usage ? sensor_key.wave_usage : 0ULL);
    key = lavic_hash_mix(key, sensor_key.has_wave_field_media_id ? sensor_key.wave_field_media_id : 0ULL);
    key = lavic_hash_mix(key, sensor_key.has_source_sensingmediaid ? 1ULL : 0ULL);
    key = lavic_hash_mix(key, sensor_key.has_wave_modsig_id ? 1ULL : 0ULL);
    return true;
}

bool lavic_sensor_smd_frame_key(const INT32 datatype,
                                const BYTE* payload,
                                const UINT32 payload_len,
                                UINT64& key)
{
    const BYTE* ptr = payload;
    const BYTE* end = payload + payload_len;
    std::string sensor_id;
    std::string field_id;
    std::string sensingmedia_id;
    UINT64 usage_type = 0;
    UINT64 valid_value = 1;
    bool has_usage_type = false;
    bool has_valid_value = false;
    bool parsed_any = false;

    while(ptr < end)
    {
        UINT64 tag = 0;
        if(!lavic_proto_read_varint(ptr, end, tag))
        {
            break;
        }

        const INT32 field_number = static_cast<INT32>(tag >> 3U);
        const INT32 wire_type = static_cast<INT32>(tag & 0x07U);
        if(field_number == 1 && wire_type == 2)
        {
            if(!lavic_proto_read_string(ptr, end, sensor_id))
            {
                break;
            }
            parsed_any = true;
            continue;
        }
        if(field_number == 2 && wire_type == 2)
        {
            if(!lavic_proto_read_string(ptr, end, field_id))
            {
                break;
            }
            parsed_any = true;
            continue;
        }
        if(field_number == 3 && wire_type == 2)
        {
            if(!lavic_proto_read_string(ptr, end, sensingmedia_id))
            {
                break;
            }
            parsed_any = true;
            continue;
        }
        if(field_number == 9 && wire_type == 0)
        {
            if(!lavic_proto_read_varint(ptr, end, usage_type))
            {
                break;
            }
            has_usage_type = true;
            parsed_any = true;
            continue;
        }
        if(field_number == 14 && wire_type == 0)
        {
            if(!lavic_proto_read_varint(ptr, end, valid_value))
            {
                break;
            }
            has_valid_value = true;
            parsed_any = true;
            continue;
        }
        if(!lavic_proto_skip_field(wire_type, ptr, end))
        {
            break;
        }
    }

    if(!parsed_any)
    {
        return false;
    }

    constexpr UINT64 fnv_offset = 1469598103934665603ULL;
    key = lavic_hash_mix(fnv_offset, static_cast<UINT64>(datatype));
    key = lavic_hash_string(key, sensor_id);
    key = lavic_hash_string(key, field_id);
    key = lavic_hash_string(key, sensingmedia_id);
    key = lavic_hash_mix(key, has_usage_type ? usage_type : 0ULL);
    key = lavic_hash_mix(key, has_valid_value ? valid_value : 1ULL);
    return true;
}

UINT64 lavic_sensor_fallback_frame_key(const INT32 datatype,
                                       const BYTE* payload,
                                       const UINT32 payload_len)
{
    constexpr UINT64 fnv_offset = 1469598103934665603ULL;
    constexpr UINT32 fallback_key_bytes = 64;
    UINT64 key = lavic_hash_mix(fnv_offset, static_cast<UINT64>(datatype));
    key = lavic_hash_mix(key, static_cast<UINT64>(payload_len));
    key = lavic_hash_bytes(key, payload, std::min(payload_len, fallback_key_bytes));
    return key;
}

UINT64 lavic_sensor_display_frame_key(const INT32 datatype,
                                      const BYTE* payload,
                                      const UINT32 payload_len)
{
    UINT64 key = 0;
    switch(static_cast<E_CHANNEL_TRANSMITDATA_TYPE>(datatype))
    {
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_HEXIDX:
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_HEXIDX_ARRAY:
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_INTERSECTION:
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_INTERSECTION_ARRAY:
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_ECHOWAVE:
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_ECHOWAVE_ARRAY:
        if(lavic_sensor_hexidx_frame_key(datatype, payload, payload_len, key))
        {
            return key;
        }
        break;
    case E_CHANNEL_TRANSMITDATA_TYPE_SMDINFO:
        if(lavic_sensor_smd_frame_key(datatype, payload, payload_len, key))
        {
            return key;
        }
        break;
    default:
        break;
    }
    return lavic_sensor_fallback_frame_key(datatype, payload, payload_len);
}

bool lavic_interval_gate_by_key(const UINT64 key, const UINT64 interval_ms)
{
    const UINT64 now_ms = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    static std::mutex publish_mutex;
    static std::unordered_map<UINT64, UINT64> last_publish_ms_by_key;

    std::lock_guard<std::mutex> locker(publish_mutex);
    if(last_publish_ms_by_key.size() > 4096)
    {
        const UINT64 stale_ms = std::max<UINT64>(5000, interval_ms * 20);
        for(auto itor = last_publish_ms_by_key.begin(); itor != last_publish_ms_by_key.end();)
        {
            if(now_ms >= itor->second && now_ms - itor->second > stale_ms)
            {
                itor = last_publish_ms_by_key.erase(itor);
            }
            else
            {
                ++itor;
            }
        }
        if(last_publish_ms_by_key.size() > 4096)
        {
            last_publish_ms_by_key.clear();
        }
    }

    auto itor = last_publish_ms_by_key.find(key);
    if(itor != last_publish_ms_by_key.end() &&
       now_ms >= itor->second &&
       now_ms - itor->second < interval_ms)
    {
        return false;
    }

    last_publish_ms_by_key[key] = now_ms;
    return true;
}

bool lavic_should_publish_event_ws_payload(const E_CHANNEL_TRANSMITDATA_TYPE channel_type,
                                          const BYTE* payload,
                                          const UINT32 payload_len)
{
    if(!lavic_runtime_event_ws_enabled())
    {
        return false;
    }

    if(lavic_event_payload_needs_immediate_ws(channel_type, payload, payload_len) ||
       !lavic_runtime_event_ws_throttle_enabled())
    {
        return true;
    }

    static std::atomic<UINT64> last_publish_ms{0};
    return lavic_interval_gate(last_publish_ms, lavic_runtime_event_ws_interval_ms());
}

bool lavic_should_publish_relation_ws_payload(const INT32 datatype,
                                              const BYTE* payload,
                                              const UINT32 payload_len)
{
    ::msg::AgentRelationInfo::msg_AgentRelationInfo relation;
    if(payload == nullptr || payload_len == 0 ||
       !relation.ParseFromArray(payload, static_cast<int>(payload_len)))
    {
        return true;
    }

    // ADD/REMOVE are lifecycle transitions and must never be hidden by an
    // UPDATE throttle. Only repeated snapshots of an existing relation are
    // coalesced for the browser display stream.
    if(relation.refreshtype() != ::msg::AgentRelationInfo::E_REFRESHTYPE_UPDATE)
    {
        return true;
    }

    constexpr UINT64 fnv_offset = 1469598103934665603ULL;
    UINT64 key = lavic_hash_mix(fnv_offset, static_cast<UINT64>(datatype));
    key = lavic_hash_string(key, relation.src_agent().agentid());
    key = lavic_hash_string(key, relation.src_agent().sensingmediaid());
    key = lavic_hash_string(key, relation.dst_agent().agentid());
    key = lavic_hash_string(key, relation.dst_agent().sensingmediaid());
    key = lavic_hash_mix(key, static_cast<UINT64>(relation.relationtype()));
    key = lavic_hash_mix(key, static_cast<UINT64>(relation.usage()));
    return lavic_interval_gate_by_key(key, lavic_runtime_relation_update_ws_interval_ms());
}

bool lavic_should_publish_comm_snr_ws_payload(const INT32 datatype,
                                              const BYTE* payload,
                                              const UINT32 payload_len)
{
    ::msg::AgentCommSnrInfo::msg_AgentCommSnrInfo comm_snr;
    if(payload == nullptr || payload_len == 0 ||
       !comm_snr.ParseFromArray(payload, static_cast<int>(payload_len)))
    {
        return true;
    }

    constexpr UINT64 fnv_offset = 1469598103934665603ULL;
    UINT64 key = lavic_hash_mix(fnv_offset, static_cast<UINT64>(datatype));
    key = lavic_hash_string(key, comm_snr.src_agent());
    key = lavic_hash_string(key, comm_snr.dst_agent());
    key = lavic_hash_string(key, comm_snr.sensingmediaid());
    key = lavic_hash_string(key, comm_snr.tmplmodsig());
    return lavic_interval_gate_by_key(key, lavic_runtime_comm_snr_ws_interval_ms());
}

bool lavic_should_send_binary_ws_frame(const BYTE* frame, const UINT32 frame_len)
{
    if(!lavic_runtime_ws_backpressure_enabled())
    {
        return true;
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

    switch(static_cast<E_CHANNEL_TRANSMITDATA_TYPE>(datatype))
    {
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_ATT_HEXIDX_ARRAY:
    {
        // This is the browser's full position/attitude snapshot. The engine
        // still computes and publishes internally at its original rate; only
        // the display stream is sampled to keep large scenarios responsive.
        static std::atomic<UINT64> last_position_publish_ms{0};
        return lavic_interval_gate(
            last_position_publish_ms, lavic_runtime_position_display_ws_interval_ms());
    }
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_EVENT:
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_EVENT_ARRAY:
    {
        const BYTE* payload = frame + frame_header_size;
        return lavic_should_publish_event_ws_payload(
            static_cast<E_CHANNEL_TRANSMITDATA_TYPE>(datatype), payload, payload_len);
    }
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_HEXIDX:
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_HEXIDX_ARRAY:
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_INTERSECTION:
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_INTERSECTION_ARRAY:
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_ECHOWAVE:
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_ECHOWAVE_ARRAY:
    case E_CHANNEL_TRANSMITDATA_TYPE_SMDINFO:
    {
        if(!lavic_runtime_sensor_display_ws_enabled())
        {
            return false;
        }
        const BYTE* payload = frame + frame_header_size;
        const UINT64 publish_key = lavic_sensor_display_frame_key(datatype, payload, payload_len);
        return lavic_interval_gate_by_key(publish_key, lavic_runtime_sensor_display_ws_interval_ms());
    }
    case E_CHANNEL_TRANSMITDATA_TYPE_AGENT_RELATION:
    {
        const BYTE* payload = frame + frame_header_size;
        return lavic_should_publish_relation_ws_payload(datatype, payload, payload_len);
    }
    case E_CHANNEL_TRANSMITDATA_TYPE_AGENT_SNR:
    {
        const BYTE* payload = frame + frame_header_size;
        return lavic_should_publish_comm_snr_ws_payload(datatype, payload, payload_len);
    }
    default:
        return true;
    }
}

}

static uint32_t crctab[] ={
    0x00000000, 0x77073096, 0xee0e612c, 0x990951ba, 0x076dc419, 0x706af48f, 0xe963a535, 0x9e6495a3,
    0x0edb8832, 0x79dcb8a4, 0xe0d5e91e, 0x97d2d988, 0x09b64c2b, 0x7eb17cbd, 0xe7b82d07, 0x90bf1d91,
    0x1db71064, 0x6ab020f2, 0xf3b97148, 0x84be41de, 0x1adad47d, 0x6ddde4eb, 0xf4d4b551, 0x83d385c7,
    0x136c9856, 0x646ba8c0, 0xfd62f97a, 0x8a65c9ec, 0x14015c4f, 0x63066cd9, 0xfa0f3d63, 0x8d080df5,
    0x3b6e20c8, 0x4c69105e, 0xd56041e4, 0xa2677172, 0x3c03e4d1, 0x4b04d447, 0xd20d85fd, 0xa50ab56b,
    0x35b5a8fa, 0x42b2986c, 0xdbbbc9d6, 0xacbcf940, 0x32d86ce3, 0x45df5c75, 0xdcd60dcf, 0xabd13d59,
    0x26d930ac, 0x51de003a, 0xc8d75180, 0xbfd06116, 0x21b4f4b5, 0x56b3c423, 0xcfba9599, 0xb8bda50f,
    0x2802b89e, 0x5f058808, 0xc60cd9b2, 0xb10be924, 0x2f6f7c87, 0x58684c11, 0xc1611dab, 0xb6662d3d,
    0x76dc4190, 0x01db7106, 0x98d220bc, 0xefd5102a, 0x71b18589, 0x06b6b51f, 0x9fbfe4a5, 0xe8b8d433,
    0x7807c9a2, 0x0f00f934, 0x9609a88e, 0xe10e9818, 0x7f6a0dbb, 0x086d3d2d, 0x91646c97, 0xe6635c01,
    0x6b6b51f4, 0x1c6c6162, 0x856530d8, 0xf262004e, 0x6c0695ed, 0x1b01a57b, 0x8208f4c1, 0xf50fc457,
    0x65b0d9c6, 0x12b7e950, 0x8bbeb8ea, 0xfcb9887c, 0x62dd1ddf, 0x15da2d49, 0x8cd37cf3, 0xfbd44c65,
    0x4db26158, 0x3ab551ce, 0xa3bc0074, 0xd4bb30e2, 0x4adfa541, 0x3dd895d7, 0xa4d1c46d, 0xd3d6f4fb,
    0x4369e96a, 0x346ed9fc, 0xad678846, 0xda60b8d0, 0x44042d73, 0x33031de5, 0xaa0a4c5f, 0xdd0d7cc9,
    0x5005713c, 0x270241aa, 0xbe0b1010, 0xc90c2086, 0x5768b525, 0x206f85b3, 0xb966d409, 0xce61e49f,
    0x5edef90e, 0x29d9c998, 0xb0d09822, 0xc7d7a8b4, 0x59b33d17, 0x2eb40d81, 0xb7bd5c3b, 0xc0ba6cad,
    0xedb88320, 0x9abfb3b6, 0x03b6e20c, 0x74b1d29a, 0xead54739, 0x9dd277af, 0x04db2615, 0x73dc1683,
    0xe3630b12, 0x94643b84, 0x0d6d6a3e, 0x7a6a5aa8, 0xe40ecf0b, 0x9309ff9d, 0x0a00ae27, 0x7d079eb1,
    0xf00f9344, 0x8708a3d2, 0x1e01f268, 0x6906c2fe, 0xf762575d, 0x806567cb, 0x196c3671, 0x6e6b06e7,
    0xfed41b76, 0x89d32be0, 0x10da7a5a, 0x67dd4acc, 0xf9b9df6f, 0x8ebeeff9, 0x17b7be43, 0x60b08ed5,
    0xd6d6a3e8, 0xa1d1937e, 0x38d8c2c4, 0x4fdff252, 0xd1bb67f1, 0xa6bc5767, 0x3fb506dd, 0x48b2364b,
    0xd80d2bda, 0xaf0a1b4c, 0x36034af6, 0x41047a60, 0xdf60efc3, 0xa867df55, 0x316e8eef, 0x4669be79,
    0xcb61b38c, 0xbc66831a, 0x256fd2a0, 0x5268e236, 0xcc0c7795, 0xbb0b4703, 0x220216b9, 0x5505262f,
    0xc5ba3bbe, 0xb2bd0b28, 0x2bb45a92, 0x5cb36a04, 0xc2d7ffa7, 0xb5d0cf31, 0x2cd99e8b, 0x5bdeae1d,
    0x9b64c2b0, 0xec63f226, 0x756aa39c, 0x026d930a, 0x9c0906a9, 0xeb0e363f, 0x72076785, 0x05005713,
    0x95bf4a82, 0xe2b87a14, 0x7bb12bae, 0x0cb61b38, 0x92d28e9b, 0xe5d5be0d, 0x7cdcefb7, 0x0bdbdf21,
    0x86d3d2d4, 0xf1d4e242, 0x68ddb3f8, 0x1fda836e, 0x81be16cd, 0xf6b9265b, 0x6fb077e1, 0x18b74777,
    0x88085ae6, 0xff0f6a70, 0x66063bca, 0x11010b5c, 0x8f659eff, 0xf862ae69, 0x616bffd3, 0x166ccf45,
    0xa00ae278, 0xd70dd2ee, 0x4e048354, 0x3903b3c2, 0xa7672661, 0xd06016f7, 0x4969474d, 0x3e6e77db,
    0xaed16a4a, 0xd9d65adc, 0x40df0b66, 0x37d83bf0, 0xa9bcae53, 0xdebb9ec5, 0x47b2cf7f, 0x30b5ffe9,
    0xbdbdf21c, 0xcabac28a, 0x53b39330, 0x24b4a3a6, 0xbad03605, 0xcdd70693, 0x54de5729, 0x23d967bf,
    0xb3667a2e, 0xc4614ab8, 0x5d681b02, 0x2a6f2b94, 0xb40bbe37, 0xc30c8ea1, 0x5a05df1b, 0x2d02ef8d };

static unsigned char crcpad[] = { 0xff, 0xff, 0xff, 0xff };
static UINT64 g_last_binary_send_ms = 0;

uint32_t TransmitManager::__crc32(unsigned char *bytes, int bytesLen, uint state)
{
    for(int i = 0;i < bytesLen;i++)
    {
        unsigned char data = bytes[i];
        uint index = ((state ^ data) & 0xff);
        state = crctab[index] ^ (state >> 8);
    }
    return state;
}

uint32_t TransmitManager::crc(unsigned char *fileBuffer,int fileSize,int padlen)
{
    uint32_t expect_crc = 0;
    uint32_t state = TransmitManager::__crc32(fileBuffer,fileSize, 0);

    for (int i = fileSize; i < (padlen -1); i += 4)
    {
        state = TransmitManager::__crc32(crcpad,sizeof (crcpad), state);
    }
    expect_crc = state;
    return expect_crc;
}

void TransmitManager::packdata_calc_crc(char *pdataptr, const BYTE *pOrignaldata, const UINT32 &iOrignallen)
{
    char *frame_head = (char*)pdataptr;
    frame_head[0] = 0xff;
    frame_head[1] = 0xfe;
    frame_head[2] = 0xfd;
    frame_head[3] = 0xfc;
    uint32_t *crcval = (uint32_t*)(pdataptr+sizeof(uint32_t));
    memcpy((void*)(pdataptr+sizeof(uint32_t)+sizeof(uint32_t)), (void*)pOrignaldata, iOrignallen);
    *crcval = crc((unsigned char *)pOrignaldata, iOrignallen,0);
}

void TransmitManager::cache_sendBinaryDataSlot(msg::SimParamsInfo::msg_BinaryData &&_binarydata)
{
    if(m_binanrydata_array)
    {
        QWriteLocker locker(&m_binanrydata_array_mutex);
        _binarydata.set_packindex(m_binanrydata_packindex++);
        //        _binarydata.set_timestamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
        _binarydata.set_timestamp(stdutils::OriDateTime::getCurrentUTCTimeStamp());
        *m_binanrydata_array->add_binarydatas() = std::move(_binarydata);
    }
}

TransmitManager::TransmitManager(const QString &transmit_channel_str , QObject *parent)
    : QObject(parent)
#ifdef USING_QT_WEBSOCKET
#ifndef USING_QT_WEBSOCKET_QTHREAD
    , m_binary_websocket_server(nullptr)
#else
    ,m_TransThread(nullptr)
#endif
#else
    , m_binary_websocket_server_ex(nullptr)
#endif
    ,m_binanrydata_packindex(0)
    ,m_binanrydata_array(nullptr)
#ifndef USING_GAEACTOR_EXPORT_LIB
    , m_pGaeactorTransmit(nullptr)
#endif
    , m_HeartbeatWbs(nullptr)
    ,m_data_frame_processor(nullptr)
    ,m_data_eventframe_processor(nullptr)
#ifdef USING_GAEACTOR_EXPORT_LIB
    ,m_export_transmit_processor(nullptr)
#endif
{

#ifndef USING_GAEACTOR_EXPORT_LIB
    m_pGaeactorTransmit = new gaeactortransmit::GaeactorTransmit(this);
    if(m_pGaeactorTransmit)
    {
        std::vector<std::tuple<std::string, std::string>> servicelist;
        servicelist.push_back(std::make_tuple("gaeactor", transmit_channel_str.toStdString()));
        m_pGaeactorTransmit->initDeployType(E_DEPLOYMODE_TYPE_LOCAL_RECV_SEND,servicelist);
        //    m_pGaeactorTransmit->initDeployType(E_DEPLOYMODE_TYPE_LOCAL_SEND,servicelist);

        m_pGaeactorTransmit->set_transmit_channel_id(transmit_channel_str);

        m_pGaeactorTransmit->setDataCallback(std::bind(&TransmitManager::receive_callback, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4, std::placeholders::_5, std::placeholders::_6));
        m_pGaeactorTransmit->allocShareChannel(200);
    }
#else
    GaeactorTransmitManager::getInstance().setReceive_callback(std::bind(&TransmitManager::receive_callback, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4, std::placeholders::_5));
#endif

    QString localip = SettingsConfig::getInstance().gaeactor_hub_localip();
    m_HeartbeatWbs = new KlusterWebSocketServer("heartbeat server",localip.toStdString().c_str(), SettingsConfig::getInstance().heartbeat_websocketport(),this);

    UINT32 usingThreads = runningmode::RunningModeConfig::getInstance().get_MODE_USING_AGENT_ACTION_UPDATE_PARALLEL() ? SettingsConfig::getInstance().advanced_cfg().gaeactor_hub_data_frame_threads : 1;
    std::cout<<" gaeactor_hub_data_frame_threads "<< usingThreads <<"\n";
    m_data_frame_processor = new threadpoolutils::ThreadPoolProcessor<::msg::SimParamsInfo::msg_BinaryData>(" data_frame_processor pool ",usingThreads);
    m_data_frame_processor->set_deal_event_func_callback(std::bind(&TransmitManager::deal_data_frame_event_callback, this,std::placeholders::_1));

    usingThreads = runningmode::RunningModeConfig::getInstance().get_MODE_USING_AGENT_ACTION_UPDATE_PARALLEL() ? SettingsConfig::getInstance().advanced_cfg().gaeactor_hub_event_frame_threads : 1;
    std::cout<<" gaeactor_hub_event_frame_threads "<< usingThreads <<"\n";
    m_data_eventframe_processor = new threadpoolutils::ThreadPoolProcessor<tagEventFrameItem>(" data_eventframe_processor pool ",usingThreads);
    m_data_eventframe_processor->set_deal_event_func_callback(std::bind(&TransmitManager::deal_event_frame_event_callback, this,std::placeholders::_1));

#ifdef USING_GAEACTOR_EXPORT_LIB
    m_export_transmit_processor = new threadpoolutils::ThreadPoolProcessor<tagExportTransmitItem>(" export_transmit_processor pool ",1);
    m_export_transmit_processor->set_deal_event_func_callback(std::bind(&TransmitManager::deal_export_transmit_event_callback, this,std::placeholders::_1));
#endif

#ifdef USING_QT_WEBSOCKET
#ifndef USING_QT_WEBSOCKET_QTHREAD
    m_binary_websocket_server = new QWebSocketServer(QStringLiteral("Req/Resp Server"), QWebSocketServer::NonSecureMode, this);
#else
    m_TransThread = new TransThread();

    connect(this, &TransmitManager::sendBinaryDataSignal, m_TransThread, &TransThread::sendBinaryDataSlot,Qt::UniqueConnection);
    m_TransThread->start(QThread::HighestPriority);
#endif
#else
    m_binary_websocket_server_ex = new KlusterWebSocketServer("datatrans server",localip.toStdString().c_str(), SettingsConfig::getInstance().gaeactor_hub_websocketport(),this);
    m_binary_websocket_server_ex->set_recive_data_callback_func(std::bind(&TransmitManager::websocket_receive_callback,this,std::placeholders::_1,std::placeholders::_2));
    if(SettingsConfig::getInstance().record_local_memory())
    {
        m_binanrydata_array = new ::msg::SimParamsInfo::msg_BinaryData_Array();
        m_binary_channel = gaeactorcomm::GaeactorComm::getInstance().allocProtobufPublishTopicChannel<::msg::SimParamsInfo::msg_BinaryData_Array>(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_BINARYDATA_STR).c_str());
    }
#endif

    // init dem
#if defined(_MSC_VER) || defined(WIN64) || defined(_WIN64) || defined(__WIN64__) || defined(WIN32) || defined(_WIN32) || defined(__WIN32__) || defined(__NT__)
    DemCalculator::init_demservice_elevation_path("E:/Gaea/bin/win64/data/HGT");
#else
    DemCalculator::init_demservice_elevation_path("/home/lavic/core/serviceData/data/HGT");
#endif
}

TransmitManager::~TransmitManager()
{
#ifdef USING_GAEACTOR_EXPORT_LIB
    if(m_export_transmit_processor)
    {
        delete m_export_transmit_processor;
        m_export_transmit_processor = nullptr;
    }
#endif

    if(m_data_frame_processor)
    {
        delete m_data_frame_processor;
        m_data_frame_processor = nullptr;
    }

    if(m_data_eventframe_processor)
    {
        delete m_data_eventframe_processor;
        m_data_eventframe_processor = nullptr;
    }



#ifdef USING_QT_WEBSOCKET
#ifndef USING_QT_WEBSOCKET_QTHREAD
    m_binary_websocket_server->close();
#else
    if(m_TransThread)
    {
        m_TransThread->quit();
        m_TransThread->wait();
        m_TransThread->deleteLater();
    }
#endif
#else
    if(m_binary_websocket_server_ex)
    {
        m_binary_websocket_server_ex->deleteLater();
    }
#endif

    if(m_HeartbeatWbs)
    {
        m_HeartbeatWbs->deleteLater();
    }

#ifndef USING_GAEACTOR_EXPORT_LIB
    if(m_pGaeactorTransmit)
    {
        m_pGaeactorTransmit->deleteLater();
    }
#endif
    if(SettingsConfig::getInstance().record_local_memory())
    {
        gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_binary_channel);

        if(m_binanrydata_array)
        {
            delete m_binanrydata_array;
        }
    }
}

CHANNEL_INFO* TransmitManager::applyforShareChannel()
{
#ifndef USING_GAEACTOR_EXPORT_LIB
    if(m_pGaeactorTransmit)
    {
        return m_pGaeactorTransmit->applyforShareChannel();
    }
#endif
    return nullptr;
}

void* TransmitManager::loanTransmitBuffer(const CHANNEL_INFO* channelinfo,UINT32 iLen)
{
    void * usrpayload = nullptr;

#ifndef USING_GAEACTOR_EXPORT_LIB
    if(m_pGaeactorTransmit)
    {
        usrpayload = m_pGaeactorTransmit->loanTransmitBuffer(channelinfo,iLen);
    }
#else
    size_t isize = sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(UINT32) + iLen;
    usrpayload = (void*)malloc(isize);
    memset(usrpayload,0,isize);
#endif
    return usrpayload;
}

void TransmitManager::publish(const CHANNEL_INFO* channelinfo)
{
#ifndef USING_GAEACTOR_EXPORT_LIB
    if(m_pGaeactorTransmit)
    {
        return m_pGaeactorTransmit->publish(channelinfo);
    }
#else

#endif
}

bool TransmitManager:: transmitData(const E_CHANNEL_TRANSMITDATA_TYPE &channelTransmitDataType,void *pSrcData, UINT32 iLen)
{
#ifndef USING_GAEACTOR_EXPORT_LIB
    if(m_pGaeactorTransmit)
    {
        return m_pGaeactorTransmit->transmitData(m_pGaeactorTransmit->applyforShareChannel(), channelTransmitDataType, pData, iLen);
    }
#else
    if(pSrcData == nullptr)
    {
        return false;
    }
    const BYTE *pData = nullptr;
    const BYTE *pOriginData = (const BYTE *)pSrcData;
    pData = pOriginData + sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(UINT32);
    uint32_t userPayloadSize = sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(UINT32) + iLen;

    if(channelTransmitDataType == E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_POSATT
        || channelTransmitDataType == E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_POSATT_ARRAY)
    {
        GaeactorTransmitManager::getInstance().data_receive_callback(channelTransmitDataType,
                                                                     pData,
                                                                     iLen,
                                                                     pOriginData,
                                                                     userPayloadSize);
        const bool queued = enqueue_export_posatt_display_frame(pData,
                                                                iLen,
                                                                channelTransmitDataType == E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_POSATT_ARRAY);
        free(pSrcData);
        return queued;
    }

    if(m_export_transmit_processor)
    {
        tagExportTransmitItem item;
        item.channelTransmitDataType = channelTransmitDataType;
        item.frame = QByteArray(reinterpret_cast<const char *>(pOriginData), userPayloadSize);
        m_export_transmit_processor->appendEvent(std::move(item));
        free(pSrcData);
        return true;
    }

    GaeactorTransmitManager::getInstance().data_receive_callback(channelTransmitDataType, pData, iLen, pOriginData, userPayloadSize);
    free(pSrcData);
#endif
    return false;
}

void TransmitManager::deal_step_refresh_event()
{
    GaeactorTransmitManager::getInstance().deal_step_refresh_event();
}

void TransmitManager::sweep_stale_events()
{
    GaeactorTransmitManager::getInstance().sweep_stale_events();
}

void TransmitManager::setDataCallback(receive_data_callback func)
{
    m_receive_data_callback = std::move(func);
}

void TransmitManager::receive_callback(const E_CHANNEL_TRANSMITDATA_TYPE &channelTransmitDataType, const BYTE *pdata, const UINT32 &ilen, const BYTE *pOrignaldata, const UINT32 &iOrignallen)
{
    EASY_FUNCTION(profiler::colors::Navy)
    auto set_sensorinfo=[](const transdata_sensorposinfo & _sensorinfo)->::msg::AgentPositionInfo::msg_transdata_sensorposinfo{
        ::msg::AgentPositionInfo::msg_transdata_sensorposinfo _msg_transdata_sensorposinfo;
        _msg_transdata_sensorposinfo.set_param_sensor_pack_index(QString::number(_sensorinfo.PARAM_sensor_pack_index).toStdString());
        _msg_transdata_sensorposinfo.set_param_timestamp(QString::number(_sensorinfo.PARAM_timestamp).toStdString());
        _msg_transdata_sensorposinfo.set_param_sim_timestamp(QString::number(_sensorinfo.PARAM_sim_timestamp).toStdString());
        _msg_transdata_sensorposinfo.set_param_source_sensingmediaid(QString::number(_sensorinfo.PARAM_source_sensingmediaid).toStdString());
        _msg_transdata_sensorposinfo.set_param_elecmag_wave_properties(_sensorinfo.PARAM_elecmag_wave_properties);
        _msg_transdata_sensorposinfo.set_param_sound_wave_properties(_sensorinfo.PARAM_sound_wave_properties);
        _msg_transdata_sensorposinfo.set_param_wave_freq_mean_sgnfcnt(_sensorinfo.PARAM_wave_freq_mean_sgnfcnt);
        _msg_transdata_sensorposinfo.set_param_wave_freq_std_dvtn_sgnfcnt(_sensorinfo.PARAM_wave_freq_std_dvtn_sgnfcnt);
        _msg_transdata_sensorposinfo.set_param_wave_freq_distbtn(_sensorinfo.PARAM_wave_freq_distbtn);
        _msg_transdata_sensorposinfo.set_param_wave_frequency_scale(_sensorinfo.PARAM_wave_frequency_scale);
        _msg_transdata_sensorposinfo.set_param_wave_usage(_sensorinfo.PARAM_wave_usage);
        _msg_transdata_sensorposinfo.set_param_wave_snd_rcv(_sensorinfo.PARAM_wave_snd_rcv);
        _msg_transdata_sensorposinfo.set_param_wave_silent_time_gap(_sensorinfo.PARAM_wave_silent_time_gap);
        _msg_transdata_sensorposinfo.set_param_wave_field_media_id(_sensorinfo.PARAM_wave_field_media_id);
        _msg_transdata_sensorposinfo.set_param_wave_modsig_id(QString::number(_sensorinfo.PARAM_wave_modsig_id).toStdString());
        _msg_transdata_sensorposinfo.set_param_wave_power_in_watts(_sensorinfo.PARAM_wave_power_in_watts);
        _msg_transdata_sensorposinfo.set_param_wave_propagation_model(_sensorinfo.PARAM_wave_propagation_model);
        _msg_transdata_sensorposinfo.set_param_wave_direction_pitch(_sensorinfo.PARAM_wave_direction_pitch);
        _msg_transdata_sensorposinfo.set_param_wave_direction_azimuth(_sensorinfo.PARAM_wave_direction_azimuth);
        _msg_transdata_sensorposinfo.set_param_wave_gaingraph(_sensorinfo.PARAM_wave_gaingraph);
        return _msg_transdata_sensorposinfo;
    };

    auto set_posinfo=[](const transdata_entityposinfo & _entityinfo)->::msg::AgentPositionInfo::msg_transdata_entityposinfo{
        ::msg::AgentPositionInfo::msg_transdata_entityposinfo _msg_transdata_entityposinfo;
        _msg_transdata_entityposinfo.set_param_pos_pack_index(QString::number(_entityinfo.PARAM_pos_pack_index).toStdString());
        _msg_transdata_entityposinfo.set_param_timestamp(QString::number(_entityinfo.PARAM_timestamp).toStdString());
        _msg_transdata_entityposinfo.set_param_sim_timestamp(QString::number(_entityinfo.PARAM_sim_timestamp).toStdString());
        _msg_transdata_entityposinfo.set_param_sensor_property(_entityinfo.PARAM_sensor_property);
        _msg_transdata_entityposinfo.set_param_pos_hexidx(QString::number(_entityinfo.PARAM_pos_hexidx).toStdString());
        _msg_transdata_entityposinfo.set_param_longitude(_entityinfo.PARAM_longitude);
        _msg_transdata_entityposinfo.set_param_latitude(_entityinfo.PARAM_latitude);
        _msg_transdata_entityposinfo.set_param_amsl(_entityinfo.PARAM_amsl);
        //TO DO SET terrain_elevation                            
        {
            double PARAM_longitude = _entityinfo.PARAM_longitude / LON_LAT_ACCURACY;
            double PARAM_latitude = _entityinfo.PARAM_latitude / LON_LAT_ACCURACY;
            double terrain_elevation = 0.0;//DemCalculator::get_elevation(PARAM_longitude, PARAM_latitude);
            _msg_transdata_entityposinfo.set_param_terrain_elevation(terrain_elevation);
        }
        _msg_transdata_entityposinfo.set_param_ref(_entityinfo.PARAM_ref);
        _msg_transdata_entityposinfo.set_param_roll(_entityinfo.PARAM_roll);
        _msg_transdata_entityposinfo.set_param_pitch(_entityinfo.PARAM_pitch);
        _msg_transdata_entityposinfo.set_param_yaw(_entityinfo.PARAM_yaw);
        _msg_transdata_entityposinfo.set_param_speed(_entityinfo.PARAM_speed);
        int32_t attached_value = _entityinfo.PARAM_attached ? 1 : 0;
        _msg_transdata_entityposinfo.set_param_attached(attached_value);
        _msg_transdata_entityposinfo.set_param_attached_agentid(QString::number(_entityinfo.PARAM_attached_parent_agentid).toStdString());
        _msg_transdata_entityposinfo.set_param_reserved1(_entityinfo.PARAM_reserved[0]);
        _msg_transdata_entityposinfo.set_param_reserved2(_entityinfo.PARAM_reserved[1]);
        _msg_transdata_entityposinfo.set_param_reserved3(_entityinfo.PARAM_reserved[2]);
        _msg_transdata_entityposinfo.set_param_reserved4(_entityinfo.PARAM_reserved[3]);
        _msg_transdata_entityposinfo.set_param_reserved5(_entityinfo.PARAM_reserved[4]);
        _msg_transdata_entityposinfo.set_param_reserved6(_entityinfo.PARAM_reserved[5]);
        return _msg_transdata_entityposinfo;
    };

#if 0
    switch (channelTransmitDataType) {
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_HEXIDX:
    {
        BYTE *_pdata = const_cast<BYTE *>(pdata);
        const transentityhexidxdata *ptransdata = reinterpret_cast<transentityhexidxdata *>(_pdata);
        if(ptransdata)
        {
            HEXIDX_ARRAY hexidxslist;
            POLYGON_LIST polygonlist;

            if (ptransdata->buffersize != 0)
            {
                BYTE* pBuf = (BYTE*)(pdata + sizeof(transentityhexidxdata));
                /////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                UINT16  PARAM_qty_hexidx = TRANSMIT_GET_HEXIDX_NUM(pBuf);
                if (PARAM_qty_hexidx != 0)
                {
                    transentityhexidxlistdata * ptransentityhexidxlistdata = TRANSMIT_GET_HEXIDX_STRUCT_PTR(pBuf);
                    for(int index = 0; index < ptransentityhexidxlistdata->flexarrycount; index++)
                    {
                        hexidxslist.push_back(ptransentityhexidxlistdata->hexidxlist[index]);
                    }
                }
                /////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                UINT16  PARAM_qty_polygon = TRANSMIT_GET_POLYGON_NUM(pBuf);
                if (PARAM_qty_polygon != 0)
                {
                    transentitypolygonlistdata *ptransentitypolygonlistdata = TRANSMIT_GET_POLYGON_STRUCT_PTR(pBuf);
                    for(int index = 0; index < ptransentitypolygonlistdata->flexarrycount; index++)
                    {
                        polygonlist.push_back(TYPE_POLYGON_PT{ptransentitypolygonlistdata->polygonlist[index].PARAM_longitude,
                                                              ptransentitypolygonlistdata->polygonlist[index].PARAM_latitude,
                                                              ptransentitypolygonlistdata->polygonlist[index].PARAM_amsl,
                                                              ptransentitypolygonlistdata->polygonlist[index].PARAM_ref});
                    }
                }
            }

            ::msg::AgentPositionInfo::msg_transentityhexidxdata _AgentRelationInfo = gaeactortransmit::GaeactorTransmit::SerializeHexidxData(*ptransdata, hexidxslist, polygonlist);

            ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            E_CHANNEL_TRANSMITDATA_TYPE datatype = channelTransmitDataType;
            uint32_t irecvlen = _AgentRelationInfo.ByteSizeLong();
            QByteArray by;
            by.resize(sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(uint32_t) + irecvlen);
            memcpy(by.data(), &datatype, sizeof(E_CHANNEL_TRANSMITDATA_TYPE));
            memcpy(by.data() + sizeof(E_CHANNEL_TRANSMITDATA_TYPE), &irecvlen, sizeof(uint32_t));
            ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            BYTE * data = (BYTE *)(by.data()+sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(uint32_t));
            _AgentRelationInfo.SerializeToArray(data, irecvlen);
            ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            this->sendBinaryData((const BYTE *)by.data(),by.size());
        }
    }
    break;
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_ATT_HEXIDX:
    {
        BYTE *_pdata = const_cast<BYTE *>(pdata);
        const transentityhexidxpostdata *ptransdata = reinterpret_cast<transentityhexidxpostdata *>(_pdata);
        if(ptransdata)
        {
            ::msg::AgentPositionInfo::msg_transentityhexidxpostdata _AgentpositionInfo = gaeactortransmit::GaeactorTransmit::SerializePositionData(*ptransdata);
            ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            E_CHANNEL_TRANSMITDATA_TYPE datatype = channelTransmitDataType;
            uint32_t irecvlen = _AgentpositionInfo.ByteSizeLong();
            QByteArray by;
            by.resize(sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(uint32_t) + irecvlen);
            memcpy(by.data(), &datatype, sizeof(E_CHANNEL_TRANSMITDATA_TYPE));
            memcpy(by.data() + sizeof(E_CHANNEL_TRANSMITDATA_TYPE), &irecvlen, sizeof(uint32_t));
            ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            BYTE * data = (BYTE *)(by.data()+sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(uint32_t));
            _AgentpositionInfo.SerializeToArray(data, irecvlen);
            ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            this->sendBinaryData((const BYTE *)by.data(),by.size());
        }
    }
    break;
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_INTERSECTION:
    {
        sendBinaryData(pOrignaldata, iOrignallen);
    }
    break;
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_ECHOWAVE:
    {
        sendBinaryData(pOrignaldata, iOrignallen);
    }
    break;
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_ATT_HEXIDX_ARRAY:
    {
        uint32_t num = ilen / sizeof(transentityhexidxpostdata);
        //	std::cout << "recv pos data num " << num << std::endl;

        ::msg::AgentPositionInfo::msg_transentityhexidxpostdata_array _AgentPositionInfo_array;
        transentityhexidxpostdata* ptransdatasrc = (transentityhexidxpostdata*)(pdata);
        for (int index = 0; index < num; index++)
        {
            transentityhexidxpostdata* ptransdata = (ptransdatasrc + index);
            if(ptransdata)
            {
                ::msg::AgentPositionInfo::msg_transentityhexidxpostdata _AgentPositionInfo_item = gaeactortransmit::GaeactorTransmit::SerializePositionData(*ptransdata);
                *_AgentPositionInfo_array.add_transentityhexidxpostdata() = _AgentPositionInfo_item;
            }
        }

        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        E_CHANNEL_TRANSMITDATA_TYPE datatype = channelTransmitDataType;
        uint32_t irecvlen = _AgentPositionInfo_array.ByteSizeLong();
        QByteArray by;
        by.resize(sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(uint32_t) + irecvlen);
        memcpy(by.data(), &datatype, sizeof(E_CHANNEL_TRANSMITDATA_TYPE));
        memcpy(by.data() + sizeof(E_CHANNEL_TRANSMITDATA_TYPE), &irecvlen, sizeof(uint32_t));
        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        BYTE * data = (BYTE *)(by.data()+sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(uint32_t));
        _AgentPositionInfo_array.SerializeToArray(data, irecvlen);
        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        this->sendBinaryData((const BYTE *)by.data(),by.size());

    }
    break;
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_EVENT:
    {
        const QByteArray filtered_payload = lavic_filter_friendly_detection_events(channelTransmitDataType, pdata, ilen);
        if(filtered_payload.isEmpty())
        {
            break;
        }
        const QByteArray filtered_frame = lavic_build_channel_frame(channelTransmitDataType, filtered_payload);
        m_receive_data_callback(reinterpret_cast<const BYTE*>(filtered_frame.constData()),
                                static_cast<UINT32>(filtered_frame.size()));
        if(lavic_should_publish_event_ws_payload(channelTransmitDataType,
                                                 reinterpret_cast<const BYTE*>(filtered_payload.constData()),
                                                 static_cast<UINT32>(filtered_payload.size())))
        {
            sendBinaryData(reinterpret_cast<const BYTE*>(filtered_frame.constData()),
                           static_cast<UINT32>(filtered_frame.size()));
        }
    }
    break;
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_EVENT_ARRAY:
    {
        const QByteArray filtered_payload = lavic_filter_friendly_detection_events(channelTransmitDataType, pdata, ilen);
        if(filtered_payload.isEmpty())
        {
            break;
        }
        const QByteArray filtered_frame = lavic_build_channel_frame(channelTransmitDataType, filtered_payload);
        m_receive_data_callback(reinterpret_cast<const BYTE*>(filtered_frame.constData()),
                                static_cast<UINT32>(filtered_frame.size()));
        if(lavic_should_publish_event_ws_payload(channelTransmitDataType,
                                                 reinterpret_cast<const BYTE*>(filtered_payload.constData()),
                                                 static_cast<UINT32>(filtered_payload.size())))
        {
            sendBinaryData(reinterpret_cast<const BYTE*>(filtered_frame.constData()),
                           static_cast<UINT32>(filtered_frame.size()));
        }
    }break;
    default:
        break;
    }
#else

    switch (channelTransmitDataType) {
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_HEXIDX:
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_ATT_HEXIDX:
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_INTERSECTION:
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_ECHOWAVE:
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_ATT_HEXIDX_ARRAY:
    {
#if 0
        sendBinaryData(pOrignaldata, iOrignallen);
#else
        if(ilen > 0)
        {
            if(m_data_eventframe_processor)
            {
                tagEventFrameItem _tagEventFrameItem;
                QByteArray by((const char *)pOrignaldata, iOrignallen);
                _tagEventFrameItem.by = std::move(by);
                _tagEventFrameItem.channelTransmitDataType = channelTransmitDataType;
                m_data_eventframe_processor->appendEvent(std::move(_tagEventFrameItem));
            }
        }
#endif
    }
    break;
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_EVENT:
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_EVENT_ARRAY:
    {
        const QByteArray filtered_payload = lavic_filter_friendly_detection_events(channelTransmitDataType, pdata, ilen);
        if(filtered_payload.isEmpty())
        {
            break;
        }
        const QByteArray filtered_frame = lavic_build_channel_frame(channelTransmitDataType, filtered_payload);
        m_receive_data_callback(reinterpret_cast<const BYTE*>(filtered_frame.constData()),
                                static_cast<UINT32>(filtered_frame.size()));
        if(lavic_should_publish_event_ws_payload(channelTransmitDataType,
                                                 reinterpret_cast<const BYTE*>(filtered_payload.constData()),
                                                 static_cast<UINT32>(filtered_payload.size())))
        {
            if(!filtered_payload.isEmpty())
            {
                if(m_data_eventframe_processor)
                {
                    tagEventFrameItem _tagEventFrameItem;
                    QByteArray by(filtered_payload);
                    _tagEventFrameItem.by = std::move(by);
                    _tagEventFrameItem.channelTransmitDataType = channelTransmitDataType;
                    m_data_eventframe_processor->appendEvent(std::move(_tagEventFrameItem));
                }
            }
        }
    }
    break;
    default:
        break;
    }
#endif
}

void TransmitManager::websocket_receive_callback(const BYTE *pOriginData, const UINT32 &userPayloadSize)
{
    const BYTE *pData = pOriginData + sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(UINT32);

    E_CHANNEL_TRANSMITDATA_TYPE channelTransmitDataType;
    UINT32 iLen = 0;

    memcpy(&channelTransmitDataType, pOriginData, sizeof(E_CHANNEL_TRANSMITDATA_TYPE));
    memcpy(&iLen, pOriginData + sizeof(E_CHANNEL_TRANSMITDATA_TYPE), sizeof(UINT32));

    GaeactorTransmitManager::getInstance().data_receive_callback(channelTransmitDataType, pData, iLen, pOriginData, userPayloadSize);
}

void TransmitManager::deal_data_frame_event_callback(::msg::SimParamsInfo::msg_BinaryData &&by)
{
    EASY_FUNCTION(profiler::colors::Navy)
    sendBinaryDataSlot(std::move(by));
}

void TransmitManager::deal_event_frame_event_callback(const tagEventFrameItem &item)
{
    if(item.by.isEmpty())
    {
        return;
    }
    switch (item.channelTransmitDataType)
    {
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_HEXIDX:
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_ATT_HEXIDX:
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_INTERSECTION:
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_ECHOWAVE:
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_ATT_HEXIDX_ARRAY:
    {
        sendBinaryData((const BYTE*)item.by.data(), item.by.size());
    }
    break;
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_EVENT:
    {
        BYTE* pdata = (BYTE*)item.by.data();
        const transeventlistdata *ptransdata = reinterpret_cast<transeventlistdata *>(pdata);

        transeventdata * peventlist = (transeventdata *)(pdata + sizeof(transeventlistdata));
        if(ptransdata && peventlist)
        {
            ::msg::AgentPositionInfo::msg_transeventlistdata _transeventlistdata;
            _transeventlistdata.set_eventtype((::msg::AgentPositionInfo::E_EVENT_MODE)ptransdata->eventType);
            for(int index = 0; index <ptransdata->eventcount; index++)
            {
                *_transeventlistdata.add_eventlist() = gaeactortransmit::GaeactorTransmit::SerializeEventData(peventlist[index]);
            }
            ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            E_CHANNEL_TRANSMITDATA_TYPE datatype = item.channelTransmitDataType;
            uint32_t irecvlen = _transeventlistdata.ByteSizeLong();
            QByteArray by;
            by.resize(sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(uint32_t) + irecvlen);
            memcpy(by.data(), &datatype, sizeof(E_CHANNEL_TRANSMITDATA_TYPE));
            memcpy(by.data() + sizeof(E_CHANNEL_TRANSMITDATA_TYPE), &irecvlen, sizeof(uint32_t));
            ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            BYTE * data = (BYTE *)(by.data()+sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(uint32_t));
            _transeventlistdata.SerializeToArray(data, irecvlen);
            ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            this->sendBinaryData((const BYTE *)by.data(),by.size());
        }
    }break;
    case E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_EVENT_ARRAY:
    {
        UINT32 ilen = item.by.size();
        BYTE* pdata = (BYTE*)item.by.data();
        uint32_t num = ilen / sizeof(transeventlistdatasimple);
        //  std::cout << "recv pos data num " << num << std::endl;

        ::msg::AgentPositionInfo::msg_transeventlistdatasimple_array _AgentPositionInfo_array;
        transeventlistdatasimple* ptransdatasrc = (transeventlistdatasimple*)(pdata);
        for (int index = 0; index < num; index++)
        {
            transeventlistdatasimple* ptransdata = (ptransdatasrc + index);
            if(ptransdata)
            {
                ::msg::AgentPositionInfo::msg_transeventlistdatasimple _AgentPositionInfo_item;
                _AgentPositionInfo_item.set_eventtype((::msg::AgentPositionInfo::E_EVENT_MODE)ptransdata->eventType);

                *_AgentPositionInfo_item.mutable_event() = gaeactortransmit::GaeactorTransmit::SerializeEventData(ptransdata->event);
                *_AgentPositionInfo_array.add_transeventlistdatasimple() = _AgentPositionInfo_item;
            }
        }

        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        E_CHANNEL_TRANSMITDATA_TYPE datatype = item.channelTransmitDataType;
        uint32_t irecvlen = _AgentPositionInfo_array.ByteSizeLong();
        QByteArray by;
        by.resize(sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(uint32_t) + irecvlen);
        memcpy(by.data(), &datatype, sizeof(E_CHANNEL_TRANSMITDATA_TYPE));
        memcpy(by.data() + sizeof(E_CHANNEL_TRANSMITDATA_TYPE), &irecvlen, sizeof(uint32_t));
        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        BYTE * data = (BYTE *)(by.data()+sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(uint32_t));
        _AgentPositionInfo_array.SerializeToArray(data, irecvlen);
        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        this->sendBinaryData((const BYTE *)by.data(),by.size());
    }break;

    default:
        break;
    }
}

#ifdef USING_GAEACTOR_EXPORT_LIB
void TransmitManager::deal_export_transmit_event_callback(tagExportTransmitItem &&item)
{
    static const UINT32 frameHeaderSize = sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(UINT32);
    if(item.frame.size() < static_cast<int>(frameHeaderSize))
    {
        return;
    }

    const BYTE *pOriginData = reinterpret_cast<const BYTE *>(item.frame.constData());
    E_CHANNEL_TRANSMITDATA_TYPE channelTransmitDataType = item.channelTransmitDataType;
    UINT32 iLen = 0;
    memcpy(&channelTransmitDataType, pOriginData, sizeof(E_CHANNEL_TRANSMITDATA_TYPE));
    memcpy(&iLen, pOriginData + sizeof(E_CHANNEL_TRANSMITDATA_TYPE), sizeof(UINT32));

    const UINT32 frameSize = static_cast<UINT32>(item.frame.size());
    if(iLen > frameSize || frameHeaderSize > frameSize - iLen)
    {
        std::stringstream ss;
        ss<<"transmit_manager-----drop_invalid_export_frame"
          <<" type "<<static_cast<int>(channelTransmitDataType)
          <<" payload_len "<<iLen
          <<" frame_size "<<frameSize;
        TRACE_LOG_PRINT_EX2(ss);
        return;
    }

    const BYTE *pData = pOriginData + frameHeaderSize;
    const UINT64 beginMs = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    GaeactorTransmitManager::getInstance().data_receive_callback(channelTransmitDataType, pData, iLen, pOriginData, frameSize);
    const UINT64 costMs = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs() - beginMs;
    if(costMs >= 500)
    {
        std::stringstream ss;
        ss<<"transmit_manager-----slow_export_callback"
          <<" stage data_receive_callback"
          <<" cost_ms "<<costMs
          <<" type "<<static_cast<int>(channelTransmitDataType)
          <<" payload_len "<<iLen
          <<" frame_size "<<frameSize;
        TRACE_LOG_PRINT_EX2(ss);
    }
}
#endif

#ifdef USING_GAEACTOR_EXPORT_LIB
bool TransmitManager::enqueue_export_posatt_display_frame(const BYTE *pdata,
                                                         UINT32 ilen,
                                                         bool is_array)
{
    if(pdata == nullptr || ilen == 0 || m_data_eventframe_processor == nullptr)
    {
        return false;
    }

    const UINT32 itemSize = sizeof(transdata_posatt_hexidx);
    if(ilen < itemSize)
    {
        return false;
    }

    UINT32 itemCount = 1;
    if(is_array)
    {
        if(ilen % itemSize != 0)
        {
            std::stringstream ss;
            ss<<"transmit_manager-----drop_invalid_posatt_export_frame"
              <<" payload_len "<<ilen
              <<" item_size "<<itemSize;
            TRACE_LOG_PRINT_EX2(ss);
            return false;
        }
        itemCount = ilen / itemSize;
    }

    ::msg::AgentPositionInfo::msg_transentityhexidxpostdata_array positionArray;
    const transdata_posatt_hexidx *posattData = reinterpret_cast<const transdata_posatt_hexidx *>(pdata);
    for(UINT32 index = 0; index < itemCount; ++index)
    {
        const transdata_posatt_hexidx &src = posattData[index];
        transentityhexidxpostdata positionData;
        memset(&positionData, 0, sizeof(transentityhexidxpostdata));
        positionData.uildsrc = src.PARAM_protocol_head.PARAM_source_ulid;
        positionData.uilddst = 0;
        positionData.eDdisplayMode = E_DISPLAY_MODE_ENTITY;
        positionData.entityinfo = src.PARAM_payload_pos_hexidx.m_entityposinfo;
        *positionArray.add_transentityhexidxpostdata() = gaeactortransmit::GaeactorTransmit::SerializePositionData(positionData);
    }

    const E_CHANNEL_TRANSMITDATA_TYPE datatype = E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_ATT_HEXIDX_ARRAY;
    const uint32_t payloadLen = positionArray.ByteSizeLong();
    QByteArray frame;
    frame.resize(sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(uint32_t) + payloadLen);
    memcpy(frame.data(), &datatype, sizeof(E_CHANNEL_TRANSMITDATA_TYPE));
    memcpy(frame.data() + sizeof(E_CHANNEL_TRANSMITDATA_TYPE), &payloadLen, sizeof(uint32_t));

    BYTE *data = reinterpret_cast<BYTE *>(frame.data() + sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(uint32_t));
    if(!positionArray.SerializeToArray(data, payloadLen))
    {
        return false;
    }

    tagEventFrameItem item;
    item.channelTransmitDataType = datatype;
    item.by = std::move(frame);
    m_data_eventframe_processor->appendEvent(std::move(item));
    return true;
}
#endif

void TransmitManager::clearRuntimeBuffers()
{
    if(m_data_frame_processor)
    {
        m_data_frame_processor->clearEvents();
    }
    if(m_data_eventframe_processor)
    {
        m_data_eventframe_processor->clearEvents();
    }
#ifdef USING_GAEACTOR_EXPORT_LIB
    if(m_export_transmit_processor)
    {
        m_export_transmit_processor->clearEvents();
    }
#endif
}


QJsonObject getHexidxInfoJsonobj(const H3INDEX & hexidxsrc)
{
    QJsonObject hexidxinfo;
    hexidxinfo.insert("hexidx",(qint64)hexidxsrc);
    LatLng latlng;
    LocationHelper::doCell(latlng, hexidxsrc);
    hexidxinfo.insert("lat", LocationHelper::radianToDegree(latlng.lat));
    hexidxinfo.insert("lng", LocationHelper::radianToDegree(latlng.lng));
    return hexidxinfo;
}


void TransmitManager::sendBinaryData(const BYTE *pOrignaldata, const UINT32 &iOrignallen)
{
    EASY_FUNCTION(profiler::colors::Navy)
    const BYTE* outgoing_data = pOrignaldata;
    UINT32 outgoing_len = iOrignallen;
    QByteArray filtered_frame;
    constexpr UINT32 frame_header_size = sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(UINT32);
    if(pOrignaldata && iOrignallen >= frame_header_size)
    {
        E_CHANNEL_TRANSMITDATA_TYPE channel_type;
        UINT32 payload_len = 0;
        memcpy(&channel_type, pOrignaldata, sizeof(channel_type));
        memcpy(&payload_len, pOrignaldata + sizeof(channel_type), sizeof(payload_len));
        if(payload_len <= iOrignallen - frame_header_size &&
           (channel_type == E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_EVENT ||
            channel_type == E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_EVENT_ARRAY))
        {
            const BYTE* payload = pOrignaldata + frame_header_size;
            const QByteArray filtered_payload =
                lavic_filter_friendly_detection_events(channel_type, payload, payload_len);
            if(filtered_payload.isEmpty())
            {
                return;
            }
            if(static_cast<UINT32>(filtered_payload.size()) != payload_len)
            {
                filtered_frame = lavic_build_channel_frame(channel_type, filtered_payload);
                outgoing_data = reinterpret_cast<const BYTE*>(filtered_frame.constData());
                outgoing_len = static_cast<UINT32>(filtered_frame.size());
            }
        }
    }
    if(shouldDropBinaryFrameWithoutConsumer())
    {
        return;
    }
    if(!lavic_should_send_binary_ws_frame(outgoing_data, outgoing_len))
    {
        return;
    }

    int itotalsize = sizeof(uint32_t)+sizeof(uint32_t)+outgoing_len;
#if 1
    if(m_data_frame_processor)
    {
        // UINT64 now = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
        // if(g_last_binary_send_ms != 0 && (now - g_last_binary_send_ms) < 1000)
        // {
        //     return;
        // }
        // g_last_binary_send_ms = now;

        //    emit sendBinaryDataSignal(by);

        ::msg::SimParamsInfo::msg_BinaryData _binarydata;
        _binarydata.set_binarysize(itotalsize);
        _binarydata.mutable_binarydata()->resize(itotalsize);
        char* pdataptr = _binarydata.mutable_binarydata()->data();
        packdata_calc_crc(pdataptr, outgoing_data, outgoing_len);
        m_data_frame_processor->appendEvent(std::move(_binarydata));
    }
#else


#ifdef USING_QT_WEBSOCKET
    if(!m_binary_websocket_clients_.empty())
    {        
        QByteArray byarray;
        byarray.resize(itotalsize);
        char* pdataptr = byarray.data();
        packdata_calc_crc(pdataptr, pOrignaldata, iOrignallen);
        for(QWebSocket* client : m_binary_websocket_clients_)
        {
            client->sendBinaryMessage(byarray);
            client->flush();
        }
    }
#else
    QByteArray byarray;
    byarray.resize(itotalsize);
    char* pdataptr = byarray.data();
    packdata_calc_crc(pdataptr, pOrignaldata, iOrignallen);
    if(m_binary_websocket_server_ex)
    {
        m_binary_websocket_server_ex->SendBinaryMessage(byarray.data(), byarray.size());
    }
#endif
#endif
}

bool TransmitManager::shouldDropBinaryFrameWithoutConsumer() const
{
    if(!lavic_runtime_drop_ws_frames_without_clients_enabled() ||
       SettingsConfig::getInstance().record_local_memory())
    {
        return false;
    }

#ifdef USING_QT_WEBSOCKET
#ifndef USING_QT_WEBSOCKET_QTHREAD
    return m_binary_websocket_clients_.empty();
#else
    return false;
#endif
#else
    return m_binary_websocket_server_ex == nullptr ||
           m_binary_websocket_server_ex->isConnectedNum() <= 0;
#endif
}

QJsonObject TransmitManager::get_edge_infos()
{
    return iagnt::RouteGraph::getInstance().getNodeEdges();
}

std::unordered_set<QString> TransmitManager::get_edge_node_neighbors(const UINT64 &node_agent, const INT32 &e_node_type)
{
    auto neighbors = iagnt::RouteGraph::getInstance().get_node_neighbors(node_agent, (iagnt::RouteGraph::E_NODE_TYPE)e_node_type);
    return neighbors;
}

std::vector<QString> TransmitManager::get_edge_node_reachable(const UINT64 &node_agent)
{
    auto neighbors = iagnt::RouteGraph::getInstance().breadth_first_search(node_agent);
//    auto neighbors = iagnt::RouteGraph::getInstance().depth_first_search(node_agent);

    std::vector<QString> neighborsja;
    if(neighbors.has_value())
    {
        auto itor = neighbors.value().begin();
        while(itor != neighbors.value().end())
        {
            neighborsja.push_back(QString::fromStdString(itor->getUserId()));
            itor++;
        }
    }

    return neighborsja;
}

std::optional<std::tuple<bool, std::string, double, std::vector<std::string>>> TransmitManager::get_edge_node_path(const UINT64 &node_agent_a, const UINT64 &node_agent_b)
{
    std::vector<QPair<UINT64, UINT64> > pairnodes;
    pairnodes.push_back(qMakePair(node_agent_a, node_agent_b));

    auto paths = iagnt::RouteGraph::getInstance().generate_graph_paths(pairnodes);
    if(paths.size() != 1)
    {
        return std::nullopt;
    }
    CXXGraph::DijkstraResult& ret = paths.at(0);

    return std::make_tuple(std::move(ret.success), std::move(ret.errorMessage), std::move(ret.result), std::move(ret.path));
}

#ifdef USING_QT_WEBSOCKET
#ifndef USING_QT_WEBSOCKET_QTHREAD
void TransmitManager::on_new_req_resp_connection()
{
    auto pSocket = m_binary_websocket_server->nextPendingConnection();
    std::cout << "req/resp connected @" << pSocket << std::endl;
    connect(pSocket, &QWebSocket::textMessageReceived, this, &TransmitManager::process_req_text_message, Qt::QueuedConnection);
    connect(pSocket, &QWebSocket::disconnected, this, &TransmitManager::socket_req_disconnected, Qt::QueuedConnection);
    m_binary_websocket_clients_ << pSocket;
}

void TransmitManager::process_cmdsrv_error(QWebSocketProtocol::CloseCode closeCode)
{
    qDebug() << "req/resp socket server setup error["
             << closeCode << ":"
             << this->m_binary_websocket_server->errorString()
             << "]";
}

void TransmitManager::process_req_text_message(const QString &message)
{

}

void TransmitManager::socket_req_disconnected()
{
    QWebSocket *pClient = qobject_cast<QWebSocket *>(sender());
    if (pClient)
    {
        m_binary_websocket_clients_.removeAll(pClient);
        pClient->deleteLater();
    }
}

void TransmitManager::req_closed()
{

}
#endif
#endif

void TransmitManager::sendBinaryDataSlot(msg::SimParamsInfo::msg_BinaryData &&_binarydata)
{
    if(shouldDropBinaryFrameWithoutConsumer())
    {
        return;
    }

    if(_binarydata.binarysize() != _binarydata.binarydata().size())
    {
        return;
    }

    // UINT64 now = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    // if(g_last_binary_send_ms != 0 && (now - g_last_binary_send_ms) < 1000)
    // {
    //     return;
    // }
    // g_last_binary_send_ms = now;

    if(SettingsConfig::getInstance().record_local_memory())
    {
        const char *message = _binarydata.binarydata().data();
        int isize =_binarydata.binarysize();

        if(m_binary_websocket_server_ex)
        {
            m_binary_websocket_server_ex->SendBinaryMessage(message, isize);
        }
        cache_sendBinaryDataSlot(std::move(_binarydata));
    }
    else
    {
        const char *message = _binarydata.binarydata().data();
        int isize =_binarydata.binarysize();

#ifdef USING_QT_WEBSOCKET
#ifndef USING_QT_WEBSOCKET_QTHREAD
        QByteArray byarray(message, isize);
        for(QWebSocket* client : m_binary_websocket_clients_)
        {
            client->sendBinaryMessage(byarray);
            client->flush();
        }
#endif
#else
        if(m_binary_websocket_server_ex)
        {
            m_binary_websocket_server_ex->SendBinaryMessage(message, isize);
        }
#endif
    }
}

void TransmitManager::transHearbeat()
{
    QJsonObject json;
    json.insert("timestamp",QString::number(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs()));
    if(m_HeartbeatWbs)
    {
        m_HeartbeatWbs->SendTextMessage(aos::AosKernelCommon::json_object_to_string(json));
    }
}

void TransmitManager::transCommSnr()
{
    EASY_FUNCTION(profiler::colors::BlueGrey)

#ifdef USING_TRANS_BY_ECAL
    auto edgelist = gaeacomm::GaeaComm::getInstance().conn_channel().getEdgeInfoList();

    for(int index = 0; index < edgelist.size(); index++)
    {
        const gaeacomm::EdgeInformation & edgeInfo = edgelist.at(index);
        if(/*!edgeInfo.bvalid ||*/ !edgeInfo.bpositive)
        {
            continue;
        }


        switch(edgeInfo.frqusage)
        {
            case ifldmd::WAVE_PTY_USAGE_DETECTION:
            case ifldmd::WAVE_PTY_USAGE___COMM___:
            case ifldmd::WAVE_PTY_USAGE_ECHOSENSE:
            {
                refreshCommsnr(&edgeInfo);
            }
        }
    }
#else
    static uint32_t packindex = 0;

    auto edge_head = gaeacomm::ConnectionGraph::get_edge_hash_head();
    auto edgelist = RedisManager::getInstance().get_all_match_key(edge_head.toStdString());

    for(int index = 0; index < edgelist.size(); index++)
    {
        auto key = edgelist.at(index);
        std::unordered_map<QString,std::string> _hashmap_val;
        if(RedisManager::getInstance().get_hash_map(key,_hashmap_val))
        {
            auto  itor = _hashmap_val.begin();
            while(itor != _hashmap_val.end())
            {
                auto edgrkey = itor->first;
                if(!itor->second.empty())
                {
                    auto edge_json = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(itor->second));
                    //                        qDebug()<<" edge_json "<<edge_json;

                    QJsonObject js;
                    if(edge_json.contains("positive") && edge_json.value("positive").isObject())
                    {
                        js = edge_json.value("positive").toObject();
                    }
                    else if(edge_json.contains("negative") && edge_json.value("negative").isObject())
                    {
                        js = edge_json.value("negative").toObject();
                        itor++;
                        continue;
                    }

                    auto frqusage = js.value("frqusage").toInt();

                    switch(frqusage)
                    {
                    case ifldmd::WAVE_PTY_USAGE_DETECTION:
                    case ifldmd::WAVE_PTY_USAGE___COMM___:
                    case ifldmd::WAVE_PTY_USAGE_ECHOSENSE:
                    {
                        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                        gaeacomm::EdgeInformation _edgeinfo;
                        _edgeinfo.n1 = edge_json.value("n1").toString().toULongLong();
                        _edgeinfo.n2 = edge_json.value("n2").toString().toULongLong();
                        _edgeinfo.bvalid = true;
                        _edgeinfo.snr = js.value("snr").toDouble();
                        _edgeinfo.sinr = js.value("sinr").toDouble();
                        _edgeinfo.bandwidth = js.value("bandwidth").toDouble();
                        _edgeinfo.frqusage = frqusage;
                        _edgeinfo.modsig_id = js.value("modsig").toString().toULongLong();
                        _edgeinfo.tmplmodsig = js.value("tmplmodsig").toString().toULongLong();
                        _edgeinfo.b_iffcode = js.value("b_iffcode").toString().toStdString();
                        _edgeinfo.a_iffcode = js.value("a_iffcode").toString().toStdString();
                        _edgeinfo.transfreqhzbtmp = js.value("freqHzB").toDouble();
                        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////

                        QJsonObject clusterCodesjsa_ajsobj;
                        clusterCodesjsa_ajsobj.insert("a_clusterCodes",js.value("a_clusterCodes"));
                        _edgeinfo.a_clustercodes = aos::AosKernelCommon::json_object_to_string(clusterCodesjsa_ajsobj).toStdString();

                        QJsonObject clusterCodesjsa_bjsobj;
                        clusterCodesjsa_bjsobj.insert("b_clusterCodes",js.value("b_clusterCodes"));
                        _edgeinfo.b_clustercodes = aos::AosKernelCommon::json_object_to_string(clusterCodesjsa_bjsobj).toStdString();

                        refreshCommsnr(&_edgeinfo);

                        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                    }
                    break;
                    default:break;
                    }
                }
                itor++;
            }
        }
    }
    packindex++;
#endif

}

void TransmitManager::transSimParams()
{
    ::msg::SimParamsInfo::msg_SimParamsInfo _SimParamsInfo;
    _SimParamsInfo.set_step_dt(geactorhub::ConfigManager::getInstance().dt());
    _SimParamsInfo.set_step_interval(geactorhub::ConfigManager::getInstance().step_interval());
    _SimParamsInfo.set_step_freq(geactorhub::ConfigManager::getInstance().step_freq());
    _SimParamsInfo.set_one_second_sim_step_second(geactorhub::ConfigManager::getInstance().heartbeat_one_second_sim_step_second());
    _SimParamsInfo.set_speed(geactorhub::ConfigManager::getInstance().runningspeed());
    UINT32 irunningitemcount = geactorhub::DriverPool::getInstance().getRunningItemsNum();
    _SimParamsInfo.set_agentinstance_num(irunningitemcount);

    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    ::msg::SimParamsInfo::msg_SimTimestampInfo _SimTimestampInfo;
    _SimTimestampInfo.set_utc_timestamp_begin(QString::number(geactorhub::ConfigManager::getInstance().utc_timestamp_begin()).toStdString());
    _SimTimestampInfo.set_utc_timestamp_cur(QString::number(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs()).toStdString());
    _SimTimestampInfo.set_physics_timestamp(geactorhub::ConfigManager::getInstance().physics_timestamp());
    _SimTimestampInfo.set_sim_timestamp(geactorhub::ConfigManager::getInstance().sim_timestamp());
    _SimTimestampInfo.set_step_pos_update_cost(geactorhub::ConfigManager::getInstance().step_pos_update_cost());
    _SimTimestampInfo.set_step_complete_update_cost(geactorhub::ConfigManager::getInstance().step_complete_update_cost());
    _SimTimestampInfo.set_step_call_freq_dt(geactorhub::ConfigManager::getInstance().step_call_freq_dt());


    _SimTimestampInfo.set_step_pos_update_cost_avg(geactorhub::ConfigManager::getInstance().step_pos_update_cost_avg());
    _SimTimestampInfo.set_step_complete_update_avg(geactorhub::ConfigManager::getInstance().step_complete_update_cost_avg());
    _SimTimestampInfo.set_step_call_freq_avg(geactorhub::ConfigManager::getInstance().step_call_freq_dt_avg());

    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    *_SimParamsInfo.mutable_simtimestamp() = _SimTimestampInfo;
    E_CHANNEL_TRANSMITDATA_TYPE datatype = E_CHANNEL_TRANSMITDATA_TYPE_SIMPARAMS;
    uint32_t irecvlen = _SimParamsInfo.ByteSizeLong();
    QByteArray by;
    by.resize(sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(uint32_t) + irecvlen);
    memcpy(by.data(), &datatype, sizeof(E_CHANNEL_TRANSMITDATA_TYPE));
    memcpy(by.data() + sizeof(E_CHANNEL_TRANSMITDATA_TYPE), &irecvlen, sizeof(uint32_t));
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    BYTE * data = (BYTE *)(by.data()+sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(uint32_t));
    _SimParamsInfo.SerializeToArray(data, irecvlen);
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    this->sendBinaryData((const BYTE *)by.data(),by.size());
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    //    geactorhub::ConfigManager::getInstance().update_simparams_to_redis();
}

void TransmitManager::syncBinaryData()
{
    if(!m_binanrydata_array)
    {
        return;
    }

    ::msg::SimParamsInfo::msg_BinaryData_Array pending_binarydata_array;
    {
        QWriteLocker locker(&m_binanrydata_array_mutex);
        if(0 == m_binanrydata_array->binarydatas_size())
        {
            return;
        }

        auto old_index = m_binanrydata_array->packindex();
        pending_binarydata_array.Swap(m_binanrydata_array);
        pending_binarydata_array.set_packindex(old_index + 1);
        m_binanrydata_array->set_packindex(old_index + 1);
    }

    gaeactorcomm::GaeactorComm::getInstance().sendProtobufData(m_binary_channel, pending_binarydata_array);
}


void TransmitManager::refreshCommsnr(const gaeacomm::EdgeInformation * edgeInfo)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    if(edgeInfo == nullptr)
    {
        return;
    }

    static std::atomic<UINT64> last_time_stamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    UINT64 current_time_stamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();

    if(fabs(current_time_stamp - last_time_stamp) >= SettingsConfig::getInstance().commsnrInterval())
    {
        last_time_stamp.store(current_time_stamp);
        static uint32_t packindex = 0;
        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        ::msg::AgentCommSnrInfo::msg_AgentCommSnrInfo  _AgentpositionInfo;

        _AgentpositionInfo.set_src_agent(QString::number(edgeInfo->n1).toStdString());
        _AgentpositionInfo.set_dst_agent(QString::number(edgeInfo->n2).toStdString());
        _AgentpositionInfo.set_packindex(packindex);
        _AgentpositionInfo.set_bandwidth(edgeInfo->bandwidth);
        _AgentpositionInfo.set_snr(edgeInfo->snr);
        _AgentpositionInfo.set_sinr(edgeInfo->sinr);
        _AgentpositionInfo.set_sensingmediaid(QString::number(edgeInfo->modsig_id).toStdString());
        _AgentpositionInfo.set_tmplmodsig(QString::number(edgeInfo->tmplmodsig).toStdString());
        _AgentpositionInfo.set_b_iffcode(edgeInfo->b_iffcode);
        _AgentpositionInfo.set_a_iffcode(edgeInfo->a_iffcode);
        _AgentpositionInfo.set_freqhzb(edgeInfo->transfreqhzbtmp);

        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        E_CHANNEL_TRANSMITDATA_TYPE datatype = E_CHANNEL_TRANSMITDATA_TYPE_AGENT_SNR;
        uint32_t irecvlen = _AgentpositionInfo.ByteSizeLong();
        QByteArray by;
        by.resize(sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(uint32_t) + irecvlen);
        memcpy(by.data(), &datatype, sizeof(E_CHANNEL_TRANSMITDATA_TYPE));
        memcpy(by.data() + sizeof(E_CHANNEL_TRANSMITDATA_TYPE), &irecvlen, sizeof(uint32_t));
        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        BYTE * data = (BYTE *)(by.data()+sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(uint32_t));
        _AgentpositionInfo.SerializeToArray(data, irecvlen);
        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        this->sendBinaryData((const BYTE *)by.data(),by.size());
        packindex++;
        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    }
}


void TransmitManager::refreshEdge()
{
    EASY_FUNCTION(profiler::colors::BlueGrey)

#ifdef USING_TRANS_BY_ECAL
#if 1
//    iagnt::RouteGraph::getInstance().reset_edge_status();
    auto edgelist = gaeacomm::GaeaComm::getInstance().conn_channel().getEdgeInfoList();
    if(!edgelist.empty())
    {
//        iagnt::RouteGraph::getInstance().reset_edge_status();
        for(int index = 0; index < edgelist.size(); index++)
        {
            gaeacomm::EdgeInformation & edgeInfo = edgelist.at(index);
#else
    gaeacomm::EDGE_INFOS _edges;
    gaeacomm::GaeaComm::getInstance().conn_channel().getEdgeInfoList_move(_edges);
    if(!_edges.empty())
    {
//        iagnt::RouteGraph::getInstance().reset_edge_status();
        for(auto itor = _edges.begin(); itor != _edges.end(); itor++)
        {
                gaeacomm::EdgeInformation & edgeInfo = itor->second;
#endif

            if(!edgeInfo.bpositive)
            {
                continue;
            }

            switch(edgeInfo.frqusage)
            {
            case ifldmd::WAVE_PTY_USAGE_DETECTION:
            case ifldmd::WAVE_PTY_USAGE___COMM___:
            case ifldmd::WAVE_PTY_USAGE_ECHOSENSE:
            {
                refreshCommsnr(&edgeInfo);
                ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////

                iagnt::RouteGraph::getInstance().update_edge_info(std::move(edgeInfo));
            }
            break;
            default:break;
            }
        }
        //iagnt::RouteGraph::getInstance().refresh_edge_info();
    }
    iagnt::RouteGraph::getInstance().refresh_edge_info();
#else
    iagnt::RouteGraph::getInstance().reset_edge_status();

    auto edge_head = gaeacomm::ConnectionGraph::get_edge_hash_head();
    auto edgelist = RedisManager::getInstance().get_all_match_key(edge_head.toStdString());

    for(int index = 0; index < edgelist.size(); index++)
    {
        auto key = edgelist.at(index);
        std::unordered_map<QString,std::string> _hashmap_val;
        if(RedisManager::getInstance().get_hash_map(key,_hashmap_val))
        {
            auto  itor = _hashmap_val.begin();
            while(itor != _hashmap_val.end())
            {
                auto edgrkey = itor->first;
                if(!itor->second.empty())
                {
                    auto edge_json = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(itor->second));

                    QJsonObject js;
                    if(edge_json.contains("positive") && edge_json.value("positive").isObject())
                    {
                        js = edge_json.value("positive").toObject();
                    }
                    else if(edge_json.contains("negative") && edge_json.value("negative").isObject())
                    {
                        js = edge_json.value("negative").toObject();
                        itor++;
                        continue;
                    }

                    auto frqusage = js.value("frqusage").toInt();

                    switch(frqusage)
                    {
                    case ifldmd::WAVE_PTY_USAGE_DETECTION:
                    case ifldmd::WAVE_PTY_USAGE___COMM___:
                    case ifldmd::WAVE_PTY_USAGE_ECHOSENSE:
                    {
                        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                        gaeacomm::EdgeInformation _edgeinfo;
                        _edgeinfo.n1 = edge_json.value("n1").toString().toULongLong();
                        _edgeinfo.n2 = edge_json.value("n2").toString().toULongLong();
                        _edgeinfo.bvalid = true;
                        _edgeinfo.snr = js.value("snr").toDouble();
                        _edgeinfo.sinr = js.value("sinr").toDouble();
                        _edgeinfo.bandwidth = js.value("bandwidth").toDouble();
                        _edgeinfo.frqusage = frqusage;
                        _edgeinfo.modsig_id = js.value("modsig").toString().toULongLong();
                        _edgeinfo.tmplmodsig = js.value("tmplmodsig").toString().toULongLong();
                        _edgeinfo.b_iffcode = js.value("b_iffcode").toString().toStdString();
                        _edgeinfo.a_iffcode = js.value("a_iffcode").toString().toStdString();
                        _edgeinfo.transfreqhzbtmp = js.value("freqHzB").toDouble();
                        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////


                        QJsonObject clusterCodesjsa_ajsobj;
                        clusterCodesjsa_ajsobj.insert("a_clusterCodes",js.value("a_clusterCodes"));
                        _edgeinfo.a_clustercodes = aos::AosKernelCommon::json_object_to_string(clusterCodesjsa_ajsobj).toStdString();

                        QJsonObject clusterCodesjsa_bjsobj;
                        clusterCodesjsa_bjsobj.insert("b_clusterCodes",js.value("b_clusterCodes"));
                        _edgeinfo.b_clustercodes = aos::AosKernelCommon::json_object_to_string(clusterCodesjsa_bjsobj).toStdString();

                        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////

                        iagnt::RouteGraph::getInstance().update_edge_info(_edgeinfo.n1, _edgeinfo.n2, _edgeinfo.modsig_id, std::move(edgeInfo));
                    }
                    break;
                    default:break;
                    }
                }
                itor++;
            }
        }
    }
    iagnt::RouteGraph::getInstance().refresh_edge_info();
#endif
}

void TransmitManager::start(quint16 port)
{
    if(m_HeartbeatWbs)
    {
        m_HeartbeatWbs->listen();
    }
#ifdef USING_QT_WEBSOCKET

#ifndef USING_QT_WEBSOCKET_QTHREAD
#ifdef _MSC_VER
    if (m_binary_websocket_server && m_binary_websocket_server->listen(QHostAddress::Any, port)) {
#else
    QString localip = geactorhub::ConfigManager::getInstance().localip();
    QHostAddress addr(localip);
    if (m_binary_websocket_server->listen(addr, port)) {
#endif
        connect(m_binary_websocket_server, &QWebSocketServer::newConnection, this, &TransmitManager::on_new_req_resp_connection);
        connect(m_binary_websocket_server, &QWebSocketServer::serverError, this, &TransmitManager::process_cmdsrv_error);
        connect(m_binary_websocket_server, &QWebSocketServer::closed, this, &TransmitManager::req_closed);
    }
    connect(this, &TransmitManager::sendBinaryDataSignal, this, &TransmitManager::sendBinaryDataSlot);
#else
    connect(this, &TransmitManager::sendBinaryDataSignal, m_TransThread, &TransThread::sendBinaryDataSlot,Qt::UniqueConnection);
#endif
#else
    if(m_binary_websocket_server_ex)
    {
        m_binary_websocket_server_ex->listen();
    }
#if 0
    connect(this, &TransmitManager::sendBinaryDataSignal, this, &TransmitManager::sendBinaryDataSlot);
#endif
#endif
}

void TransmitManager::stop()
{
#ifdef USING_QT_WEBSOCKET
#ifndef USING_QT_WEBSOCKET_QTHREAD
    disconnect(m_binary_websocket_server, &QWebSocketServer::newConnection, this, &TransmitManager::on_new_req_resp_connection);
    disconnect(m_binary_websocket_server, &QWebSocketServer::closed, this, & TransmitManager::req_closed);
    disconnect(this, &TransmitManager::sendBinaryDataSignal, this, &TransmitManager::sendBinaryDataSlot);
#else
    disconnect(this, &TransmitManager::sendBinaryDataSignal, m_TransThread, &TransThread::sendBinaryDataSlot);
#endif
#else
#if 0
    disconnect(this, &TransmitManager::sendBinaryDataSignal, this, &TransmitManager::sendBinaryDataSlot);
#endif
#endif
}

void TransmitManager::appendActorTypes(uint64_t idsnnum, const QString &nametype)
{
    if(m_actorsType.find(idsnnum) == m_actorsType.end())
    {
        m_actorsType.insert(std::make_pair(idsnnum,nametype));
    }
}




void TransThread::init()
{
    m_binary_websocket_server = new QWebSocketServer(QStringLiteral("Req/Resp Server"), QWebSocketServer::NonSecureMode, this);

    quint16 port = SettingsConfig::getInstance().gaeactor_hub_websocketport();
#ifdef _MSC_VER
    if (m_binary_websocket_server && m_binary_websocket_server->listen(QHostAddress::Any, port)) {
#else
    QString localip = SettingsConfig::getInstance().gaeactor_hub_localip();
    QHostAddress addr(localip);
    if (m_binary_websocket_server->listen(addr, port)) {
#endif
        connect(m_binary_websocket_server, &QWebSocketServer::newConnection, this, &TransThread::on_new_req_resp_connection);
        connect(m_binary_websocket_server, &QWebSocketServer::serverError, this, &TransThread::process_cmdsrv_error);
        connect(m_binary_websocket_server, &QWebSocketServer::closed, this, &TransThread::req_closed);
    }
}

TransThread::TransThread()
{
    connect(this, &QThread::started, this, &TransThread::init);
}

TransThread::~TransThread()
{

}



void TransThread::sendBinaryDataSlot(const QByteArray &by)
{
    static UINT64 datasize = 0;
    UINT64 currentTimeStamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    static UINT64 lasttimestampmap = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    static UINT64 lasttimestampmapms = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    UINT64 interval = fabs(currentTimeStamp - lasttimestampmap);
    UINT64 intervalms = fabs(currentTimeStamp - lasttimestampmapms);
    lasttimestampmap = currentTimeStamp;
    datasize+=by.size();
    if(intervalms > 1000)
    {
        lasttimestampmapms = currentTimeStamp;
        QString trscestr = QString("++++++++++++++++++++++++++++++++ %1 ms transfer datasize:%2 bytes --- %3 kb/s  --- %4 mb/s ").arg(QString::number(intervalms)).arg(QString::number(datasize)).arg(QString::number(datasize/1024)).arg(QString::number(datasize/1024/1024));
        LOG_PRINT_STR_EX(trscestr);
        datasize = 0;
    }
    QString trscestr2 = QString("--------------trans interval %1 ms").arg(QString::number(interval));
    LOG_PRINT_STR_EX(trscestr2);

    QByteArray byarray;
    byarray.resize(sizeof(uint32_t)+sizeof(uint32_t)+by.size());
    char *frame_head = (char*)byarray.data();
    frame_head[0] = 0xff;
    frame_head[1] = 0xfe;
    frame_head[2] = 0xfd;
    frame_head[3] = 0xfc;
    uint32_t *crcval = (uint32_t*)(byarray.data()+sizeof(uint32_t));
    memcpy((void*)(byarray.data()+sizeof(uint32_t)+sizeof(uint32_t)), (void*)by.data(), by.size());
    *crcval = TransmitManager::crc((unsigned char *)by.data(), by.size(),0);

    for(QWebSocket* client : m_binary_websocket_clients_)
    {
        client->sendBinaryMessage(byarray);
        client->flush();
    }
}


void TransThread::on_new_req_resp_connection()
{
    auto pSocket = m_binary_websocket_server->nextPendingConnection();
    std::cout << "req/resp connected @" << pSocket << std::endl;
    connect(pSocket, &QWebSocket::textMessageReceived, this, &TransThread::process_req_text_message, Qt::QueuedConnection);
    connect(pSocket, &QWebSocket::disconnected, this, &TransThread::socket_req_disconnected, Qt::QueuedConnection);
    m_binary_websocket_clients_ << pSocket;
}

void TransThread::process_cmdsrv_error(QWebSocketProtocol::CloseCode closeCode)
{
    qDebug() << "req/resp socket server setup error["
             << closeCode << ":"
             << this->m_binary_websocket_server->errorString()
             << "]";
}

void TransThread::process_req_text_message(const QString &message)
{

}

void TransThread::socket_req_disconnected()
{
    QWebSocket *pClient = qobject_cast<QWebSocket *>(sender());
    if (pClient)
    {
        m_binary_websocket_clients_.removeAll(pClient);
        pClient->deleteLater();
    }
}

void TransThread::req_closed()
{

}

void TransThread::dealData()
{

}
