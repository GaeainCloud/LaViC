#include "sensorcluster_direct.h"
#include "GaeaComm.h"
#include "ConnectionGraph.h"
#include "InstFieldMediaGlobals.h"
#include "easy/profiler.h"
#include "InstagentUtilities.h"
#include "src/OriginalDateTime.h"
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMutex>
#include <QTextStream>
#include <QtMath>
#include <iostream>

#include <algorithm>
#include <cstdlib>
#include <glm/glm.hpp>
#include <glm/gtx/rotate_vector.hpp>
#include <unordered_set>
#include <unistd.h>

namespace {
constexpr quint64 kTargetInfoRefreshIntervalMs = 1000;

bool should_log_targetinfo_remove_skip(quint64 count)
{
    return count <= 3 || count % 50 == 0;
}

bool lavic_env_enabled(const char* name)
{
    const char* value = std::getenv(name);
    return value && value[0] != '\0' && !(value[0] == '0' && value[1] == '\0');
}

bool lavic_ooda_chain_log_enabled()
{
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
}

sensorcluster_direct::sensorcluster_direct(QObject *parent)
    : snscr::SensorClusterBase(parent)
{
}

sensorcluster_direct::~sensorcluster_direct()
{
}

snscr::SensorClusterBase *sensorcluster_direct::create_plugin(QObject *parent)
{
    sensorcluster_direct* t(new sensorcluster_direct(parent));
    return t;
}

void sensorcluster_direct::initialize(const quint64 &agnt_bid, const quint64 &sensor_modsig_id, const quint64 &_sensorClusterId, snscr::SensorFusionUnitBase *_pSensorFusionUnitBase, const QJsonObject &sensorCorePluginSettings)
{
    snscr::SensorClusterBase::initialize(agnt_bid, sensor_modsig_id, _sensorClusterId,_pSensorFusionUnitBase,sensorCorePluginSettings);
    this->routes_.clear();
}


#define EARTH_RADIUS_  (6371007.180918475L)

void sensorcluster_direct::sense_target_route()
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    QMutexLocker locker(&sensing_conns_mtx_);


    const auto& bid = this->agnt_bid();
    const auto& modsig = this->sensor_modsig_id();



#ifdef USING_TRANS_BY_ECAL
    // 提取干扰压制信号的SensingConnections，获取A-alpha-B列表
    std::list<quint8> usages1;
    usages1.push_back(ifldmd::WAVE_PTY_USAGE_INTFERNCE);
    gaeacomm::GaeaComm::getInstance().conn_channel().getSensingConnectionHash(bid, modsig, usages1, interference_conn_list_valid,interference_conn_list_invalid);

    std::list<quint8> usages2;
    usages2.push_back(ifldmd::WAVE_PTY_USAGE_SUPRESSOR);
    gaeacomm::GaeaComm::getInstance().conn_channel().getSensingConnectionHash(bid, modsig, usages2, suppression_conn_list_valid,suppression_conn_list_invalid);
    // 提取回波信号的SensingConnections，获取A-alpha-B列表

    std::list<quint8> usages3;
    usages3.push_back(ifldmd::WAVE_PTY_USAGE_ECHOSENSE);
    gaeacomm::GaeaComm::getInstance().conn_channel().getSensingConnectionHash(bid, modsig, usages3, echosense_conn_list_valid,echosense_conn_list_invalid);
#else
    // 提取干扰压制信号的SensingConnections，获取A-alpha-B列表
    std::list<quint8> usages1;
    usages1.push_back(ifldmd::WAVE_PTY_USAGE_INTFERNCE);
    gaeacomm::GaeaComm::getInstance().conn_graph().getSensingConnectionHash(bid, modsig, usages1, interference_conn_list_valid,interference_conn_list_invalid);
    std::list<quint8> usages2;
    usages2.push_back(ifldmd::WAVE_PTY_USAGE_SUPRESSOR);
    gaeacomm::GaeaComm::getInstance().conn_graph().getSensingConnectionHash(bid, modsig, usages2, suppression_conn_list_valid,suppression_conn_list_invalid);

    // 提取回波信号的SensingConnections，获取A-alpha-B列表
    std::list<quint8> usages3;
    usages3.push_back(ifldmd::WAVE_PTY_USAGE_ECHOSENSE);
    gaeacomm::GaeaComm::getInstance().conn_graph().getSensingConnectionHash(bid, modsig, usages3, echosense_conn_list_valid,echosense_conn_list_invalid);
#endif
    const QList<quint64> echosense_valid_indices = echosense_conn_list_valid.indices();
    const QList<quint64> echosense_invalid_indices = echosense_conn_list_invalid.indices();
    std::unordered_set<quint64> echosense_valid_aids;
    echosense_valid_aids.reserve(static_cast<std::size_t>(echosense_valid_indices.size()));
    for(const auto idx : echosense_valid_indices)
    {
        auto echosensesc = echosense_conn_list_valid.get_sensing_connection(idx);
        if(echosensesc)
        {
            echosense_valid_aids.insert(echosensesc->agnt_aid_);
        }
    }
    append_lavic_ooda_chain_log(QStringLiteral("sensorcluster_echo_snapshot"),
                                QStringLiteral("bid=%1 modsig=%2 valid=%3 invalid=%4")
                                    .arg(bid)
                                    .arg(modsig)
                                    .arg(static_cast<qulonglong>(echosense_valid_indices.size()))
                                    .arg(static_cast<qulonglong>(echosense_invalid_indices.size())));
    // 一般压制要求的功率较低但频率重叠度要求较高
    const auto interference_freq_offset = 0.01;
    const auto suppression_freq_offset = 0.2;

    auto publish_invalid_echosense_target = [&](const gaeacomm::SensingConnection *echosensesc,
                                                const QString &reason,
                                                const double jsr)->bool {
        if (!echosensesc || !m_pSensorFusionUnitBase)
        {
            return false;
        }

        QString target_fusion_id = m_pSensorFusionUnitBase->register_target(sensorCoreId(),
                                                                            echosensesc->agnt_aid_,
                                                                            echosensesc->modsig_,
                                                                            echosensesc->agnt_aid_,
                                                                            echosensesc->alon_,
                                                                            echosensesc->alat_,
                                                                            echosensesc->ahgt_,
                                                                            echosensesc->aref_);
        QStringList target_fusion_id_parts = target_fusion_id.split("_");
        if (target_fusion_id_parts.size() != 4)
        {
            return false;
        }

        auto handling_agnt_ids_hash_key = target_fusion_id_parts[3].toULongLong();
        QPair<uint64_t,uint64_t> key = qMakePair(handling_agnt_ids_hash_key, echosensesc->agnt_aid_);
        double invalid_sim_time = echosensesc->timestamp_ > 0
                                      ? (double)echosensesc->timestamp_ / 1000.0
                                      : echosensesc->asim_timestamp_;
        auto extras_itor = m_extras.find(key);
        if (extras_itor != m_extras.end())
        {
            const double last_published_sim_timestamp = extras_itor->second.prev_published_sim_timestamp_;
            if (last_published_sim_timestamp > 0.0 && invalid_sim_time <= last_published_sim_timestamp)
            {
                invalid_sim_time = last_published_sim_timestamp + EPSILON_7;
            }
            m_extras.erase(extras_itor);
        }
        m_invalid_echo_input_sim_timestamps[key] = echosensesc->asim_timestamp_;

        std::cout << "[GAEA-841][sensorcluster_direct] invalid_echosense"
                  << " reason=" << reason.toStdString()
                  << " sensorCoreId=" << sensorCoreId()
                  << " target=" << echosensesc->agnt_aid_
                  << " agent_bid=" << echosensesc->agnt_bid_
                  << " modsig=" << echosensesc->modsig_
                  << " handling=" << handling_agnt_ids_hash_key
                  << " sim=" << invalid_sim_time
                  << " input_sim=" << echosensesc->asim_timestamp_
                  << " guard_sim=" << m_invalid_echo_input_sim_timestamps[key]
                  << " jsr=" << jsr
                  << std::endl;

#ifdef USING_TRANS_BY_ECAL
        gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateTargetInfoList(target_fusion_id,
                                                                        sensorCoreId(),
                                                                        echosensesc->agnt_aid_,
                                                                        echosensesc->modsig_,
                                                                        echosensesc->agnt_aid_,
                                                                        echosensesc->agnt_bid_,
                                                                        echosensesc->alon_,
                                                                        echosensesc->alat_,
                                                                        echosensesc->ahgt_,
                                                                        echosensesc->aref_,
                                                                        invalid_sim_time,
                                                                        echosensesc->blon_,
                                                                        echosensesc->blat_,
                                                                        echosensesc->bhgt_,
                                                                        echosensesc->bref_,
                                                                        echosensesc->bsim_timestamp_,
                                                                        2000,
                                                                        QDateTime::currentMSecsSinceEpoch(),
                                                                        false);
#else
        gaeacomm::GaeaComm::getInstance().conn_graph().updateTargetInfoList(target_fusion_id,
                                                                        sensorCoreId(),
                                                                        echosensesc->agnt_aid_,
                                                                        echosensesc->modsig_,
                                                                        echosensesc->agnt_aid_,
                                                                        echosensesc->agnt_bid_,
                                                                        echosensesc->alon_,
                                                                        echosensesc->alat_,
                                                                        echosensesc->ahgt_,
                                                                        echosensesc->aref_,
                                                                        invalid_sim_time,
                                                                        echosensesc->blon_,
                                                                        echosensesc->blat_,
                                                                        echosensesc->bhgt_,
                                                                        echosensesc->bref_,
                                                                        echosensesc->bsim_timestamp_,
                                                                        2000,
                                                                        QDateTime::currentMSecsSinceEpoch(),
                                                                        false);
#endif
        return true;
    };


    //处理有效列表
    for (auto idx : echosense_valid_indices)
    {
        auto echosensesc = echosense_conn_list_valid.get_sensing_connection(idx);
        if (echosensesc)
        {
            // target real agent id
            const auto& aid = echosensesc->agnt_aid_;

            // 检查是否存在电磁干扰
            if (this->interference_conn_list_valid.has_index(aid)) {
                auto interfsc = this->interference_conn_list_valid.get_sensing_connection(aid);

                // 计算干信比
                auto jsr = this->jsr(interfsc, echosensesc);
                if (jsr > 10.0) {
                    append_lavic_ooda_chain_log(QStringLiteral("sensorcluster_echo_skip_interference"),
                                                QStringLiteral("bid=%1 modsig=%2 aid=%3 target=%4 jsr=%5")
                                                    .arg(bid)
                                                    .arg(modsig)
                                                    .arg(echosensesc->agnt_aid_)
                                                    .arg(echosensesc->agnt_bid_)
                                                    .arg(jsr));
                    // 干信比超过10db，此时应显式发布 invalid，避免旧回波目标残留。
                    publish_invalid_echosense_target(echosensesc, "interference_jsr", jsr);
                    continue;
                }

//                if (interfsc->pwr0_watts_ > echosensesc->pwr0_watts_ * 0.1
//                    &&
//                    gaeacomm::ConnectionGraph::is_freq_overlapping(*echosensesc, *interfsc, interference_freq_offset)) {
//                    // 噪声功率大于10%，回波信号信噪比足够低，可能已经被干扰，此时检查干扰频率是否重叠
//                    // 如果有重叠，那么说明有干扰
//                    continue;
//                }
            }

            // 检查是否有电磁压制
            if (this->suppression_conn_list_valid.has_index(aid)) {
                auto supprsc = this->suppression_conn_list_valid.get_sensing_connection(aid);

                // 计算干信比
                auto jsr = this->jsr(supprsc, echosensesc);
                if (jsr > 10.0) {
                    append_lavic_ooda_chain_log(QStringLiteral("sensorcluster_echo_skip_suppression"),
                                                QStringLiteral("bid=%1 modsig=%2 aid=%3 target=%4 jsr=%5")
                                                    .arg(bid)
                                                    .arg(modsig)
                                                    .arg(echosensesc->agnt_aid_)
                                                    .arg(echosensesc->agnt_bid_)
                                                    .arg(jsr));
                    // 干信比超过10db，此时应显式发布 invalid，避免旧回波目标残留。
                    publish_invalid_echosense_target(echosensesc, "suppression_jsr", jsr);
                    continue;
                }

//                if (supprsc->pwr0_watts_ > echosensesc->pwr0_watts_ * 0.1
//                    &&
//                    gaeacomm::ConnectionGraph::is_freq_overlapping(*echosensesc, *supprsc, suppression_freq_offset)) {
//                    // 噪声功率大于10%，回波信号信噪比足够低，可能已经被压制，此时检查压制频率是否重叠
//                    // 如果有重叠，那么说明有压制
//                    continue;
//                }
            }

            QString target_fusion_id;
            if(m_pSensorFusionUnitBase)
            {
                target_fusion_id = m_pSensorFusionUnitBase->register_target(sensorCoreId(),
                                                                            echosensesc->agnt_aid_,
                                                                            echosensesc->modsig_,
                                                                            echosensesc->agnt_aid_,
                                                                            echosensesc->alon_,
                                                                            echosensesc->alat_,
                                                                            echosensesc->ahgt_,
                                                                            echosensesc->aref_);
            }
            // 如果没有什么对抗干扰，此时认为目标信息可以加入到目标列表中
#if 0

#ifdef USING_TRANS_BY_ECAL
            gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateTargetInfoList(target_fusion_id,
                                           sensorCoreId(),
                                           echosensesc->agnt_aid_,
                                           echosensesc->modsig_,
                                           echosensesc->agnt_aid_,
                                           echosensesc->alon_,
                                           echosensesc->alat_,
                                           echosensesc->ahgt_,
                                           echosensesc->aref_,
                                           echosensesc->asim_timestamp_,
                                           2000, // target residence lifespan
                                           QDateTime::currentMSecsSinceEpoch(),
                                           true);
#else
            gaeacomm::GaeaComm::getInstance().conn_graph().updateTargetInfoList(target_fusion_id,
                                           sensorCoreId(),
                                           echosensesc->agnt_aid_,
                                           echosensesc->modsig_,
                                           echosensesc->agnt_aid_,
                                           echosensesc->alon_,
                                           echosensesc->alat_,
                                           echosensesc->ahgt_,
                                           echosensesc->aref_,
                                           echosensesc->asim_timestamp_,
                                           2000, // target residence lifespan
                                           QDateTime::currentMSecsSinceEpoch(),
                                           true);
#endif
#else
            QStringList target_fusion_id_parts = target_fusion_id.split("_");
            if (target_fusion_id_parts.size() != 4)
            {
                return;
            }
            auto fusion_id_str= target_fusion_id_parts[3];
            auto handling_agnt_ids_hash_key = fusion_id_str.toULongLong();
            QPair<uint64_t,uint64_t> key = qMakePair(handling_agnt_ids_hash_key, echosensesc->agnt_aid_);
            const double echosense_input_sim_timestamp = echosensesc->asim_timestamp_;
            auto invalid_echo_input_itor = m_invalid_echo_input_sim_timestamps.find(key);
            if(invalid_echo_input_itor != m_invalid_echo_input_sim_timestamps.end())
            {
                if(echosense_input_sim_timestamp <= invalid_echo_input_itor->second + EPSILON_7)
                {
                    std::cout << "[GAEA-841][sensorcluster_direct] skip_stale_echosense_revalid"
                              << " sensorCoreId=" << sensorCoreId()
                              << " target=" << echosensesc->agnt_aid_
                              << " agent_bid=" << echosensesc->agnt_bid_
                              << " modsig=" << echosensesc->modsig_
                              << " handling=" << handling_agnt_ids_hash_key
                              << " sim=" << echosense_input_sim_timestamp
                              << std::endl;
                    continue;
                }
                m_invalid_echo_input_sim_timestamps.erase(invalid_echo_input_itor);
            }
             auto _extras_itor = m_extras.find(key);
            if(_extras_itor == m_extras.end())
            {
                tagExtra _tagExtra;
                _tagExtra.prev_initialized = false;
                _tagExtra.prev_tim = 0.0;
                m_extras.insert(std::make_pair(key, std::move(_tagExtra)));
            }

            tagExtra &p_cur_tagExtra = m_extras.at(key);
            // 每次迭代刷新目标位置处理
            double cur_lon = 0.0;
            double cur_lat = 0.0;
            double cur_hgt = 0.0;
            double cur_sim_time = 0.0;
            const double observation_sim_time = std::max(echosensesc->asim_timestamp_, echosensesc->bsim_timestamp_);
            const bool target_sample_updated = echosensesc->asim_timestamp_ > p_cur_tagExtra.prev_tim;
            const bool observation_updated = observation_sim_time > p_cur_tagExtra.prev_publish_tim ||
                                             echosensesc->timestamp_ > p_cur_tagExtra.prev_event_timestamp;
            const quint64 prev_publish_wall_ms = p_cur_tagExtra.prev_publish_wall_ms;
            const quint64 publish_wall_ms = static_cast<quint64>(QDateTime::currentMSecsSinceEpoch());
            const bool targetinfo_refresh_due = prev_publish_wall_ms == 0 ||
                                                publish_wall_ms < prev_publish_wall_ms ||
                                                publish_wall_ms - prev_publish_wall_ms >= kTargetInfoRefreshIntervalMs;
            QString targetinfo_publish_reason = QStringLiteral("skip");
            if(target_sample_updated)
            {
                targetinfo_publish_reason = QStringLiteral("target_update");
            }
            else if(observation_updated)
            {
                targetinfo_publish_reason = QStringLiteral("observation_update");
            }
            else if(targetinfo_refresh_due)
            {
                targetinfo_publish_reason = QStringLiteral("refresh");
            }
            const auto gate_simparam = gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams();
            const double stale_sim_age = gate_simparam.sim_timestamp - observation_sim_time;
            append_lavic_ooda_chain_log(QStringLiteral("sensorcluster_echo_gate"),
                                        QStringLiteral("bid=%1 modsig=%2 aid=%3 target=%4 target_updated=%5 observation_updated=%6 refresh_due=%7 reason=%8 asim=%9 bsim=%10 obs_sim=%11 prev_tim=%12 prev_publish=%13 event_ts=%14 prev_event_ts=%15 sim_now=%16 stale_sim_age=%17 prev_wall=%18 now_wall=%19 refresh_ms=%20")
                                            .arg(bid)
                                            .arg(modsig)
                                            .arg(echosensesc->agnt_aid_)
                                            .arg(echosensesc->agnt_bid_)
                                            .arg(target_sample_updated ? 1 : 0)
                                            .arg(observation_updated ? 1 : 0)
                                            .arg(targetinfo_refresh_due ? 1 : 0)
                                            .arg(targetinfo_publish_reason)
                                            .arg(echosensesc->asim_timestamp_)
                                            .arg(echosensesc->bsim_timestamp_)
                                            .arg(observation_sim_time)
                                            .arg(p_cur_tagExtra.prev_tim)
                                            .arg(p_cur_tagExtra.prev_publish_tim)
                                            .arg(echosensesc->timestamp_)
                                            .arg(p_cur_tagExtra.prev_event_timestamp)
                                            .arg(gate_simparam.sim_timestamp)
                                            .arg(stale_sim_age)
                                            .arg(prev_publish_wall_ms)
                                            .arg(publish_wall_ms)
                                            .arg(kTargetInfoRefreshIntervalMs));
            constexpr double stale_invalid_grace_s = 2.0;
            if(p_cur_tagExtra.prev_initialized &&
               echosense_input_sim_timestamp <= p_cur_tagExtra.prev_tim + EPSILON_7 &&
               gate_simparam.sim_timestamp > p_cur_tagExtra.prev_tim &&
               (gate_simparam.sim_timestamp - p_cur_tagExtra.prev_tim) > stale_invalid_grace_s)
            {
                append_lavic_ooda_chain_log(QStringLiteral("sensorcluster_echo_stale_invalid"),
                                            QStringLiteral("bid=%1 modsig=%2 aid=%3 target=%4 input_sim=%5 prev_sim=%6 sim_now=%7 grace=%8")
                                                .arg(bid)
                                                .arg(modsig)
                                                .arg(echosensesc->agnt_aid_)
                                                .arg(echosensesc->agnt_bid_)
                                                .arg(echosense_input_sim_timestamp)
                                                .arg(p_cur_tagExtra.prev_tim)
                                                .arg(gate_simparam.sim_timestamp)
                                                .arg(stale_invalid_grace_s));
                publish_invalid_echosense_target(echosensesc, "stale_echosense_timestamp", 0.0);
                continue;
            }
            if(p_cur_tagExtra.remove_tombstone
                && echosensesc->bvalid_ != static_cast<INT32>(E_EVENT_MODE_REMOVE)
                && echosensesc->bvalid_ == static_cast<INT32>(E_EVENT_MODE_ADD))
            {
                append_lavic_ooda_chain_log(QStringLiteral("targetinfo_remove_tombstone_clear"),
                                            QStringLiteral("bid=%1 modsig=%2 aid=%3 target=%4 event_type=%5 reason=%6 obs_sim=%7 remove_obs=%8 event_ts=%9 remove_event_ts=%10")
                                                .arg(bid)
                                                .arg(modsig)
                                                .arg(echosensesc->agnt_aid_)
                                                .arg(echosensesc->agnt_bid_)
                                                .arg(echosensesc->bvalid_)
                                                .arg(QStringLiteral("add"))
                                                .arg(observation_sim_time)
                                                .arg(p_cur_tagExtra.remove_observation_sim_time)
                                                .arg(echosensesc->timestamp_)
                                                .arg(p_cur_tagExtra.remove_event_timestamp));
                p_cur_tagExtra.remove_tombstone = false;
                p_cur_tagExtra.remove_reassert_count = 0;
            }
            if(p_cur_tagExtra.remove_tombstone)
            {
                p_cur_tagExtra.remove_reassert_count++;
                p_cur_tagExtra.prev_publish_tim = std::max(p_cur_tagExtra.prev_publish_tim, observation_sim_time);
                p_cur_tagExtra.prev_event_timestamp = std::max(p_cur_tagExtra.prev_event_timestamp, echosensesc->timestamp_);
                append_lavic_ooda_chain_log(QStringLiteral("targetinfo_update_suppressed_after_remove"),
                                            QStringLiteral("bid=%1 modsig=%2 aid=%3 target=%4 event_type=%5 obs_sim=%6 remove_obs=%7 event_ts=%8 remove_event_ts=%9 reassert_count=%10")
                                                .arg(bid)
                                                .arg(modsig)
                                                .arg(echosensesc->agnt_aid_)
                                                .arg(echosensesc->agnt_bid_)
                                                .arg(echosensesc->bvalid_)
                                                .arg(observation_sim_time)
                                                .arg(p_cur_tagExtra.remove_observation_sim_time)
                                                .arg(echosensesc->timestamp_)
                                                .arg(p_cur_tagExtra.remove_event_timestamp)
                                                .arg(p_cur_tagExtra.remove_reassert_count));
#ifdef USING_TRANS_BY_ECAL
                gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateSensingGraph(E_EVENT_MODE_REMOVE,
                                                                                            echosensesc->agnt_aid_,
                                                                                            echosensesc->agnt_bid_,
                                                                                            echosensesc->modsig_,
                                                                                            echosensesc->fldmd_id_,
                                                                                            echosensesc->frq_mnv_,
                                                                                            echosensesc->frq_sdv_,
                                                                                            echosensesc->frq_dst_,
                                                                                            echosensesc->frq_scl_,
                                                                                            echosensesc->frq_usg_,
                                                                                            echosensesc->pwr0_watts_,
                                                                                            echosensesc->ppgt_mdl_,
                                                                                            echosensesc->direction_pitch_,
                                                                                            echosensesc->direction_azimuth_,
                                                                                            echosensesc->emgwpty_,
                                                                                            echosensesc->sndwpty_,
                                                                                            echosensesc->gaingraph_,
                                                                                            echosensesc->sndrcv_,
                                                                                            echosensesc->alon_,
                                                                                            echosensesc->alat_,
                                                                                            echosensesc->ahgt_,
                                                                                            echosensesc->aref_,
                                                                                            echosensesc->aphysical_timestamp,
                                                                                            echosensesc->a_roll,
                                                                                            echosensesc->a_pitch,
                                                                                            echosensesc->a_yaw,
                                                                                            echosensesc->a_speed,
                                                                                            echosensesc->asim_timestamp_,
                                                                                            echosensesc->blon_,
                                                                                            echosensesc->blat_,
                                                                                            echosensesc->bhgt_,
                                                                                            echosensesc->bref_,
                                                                                            echosensesc->bphysical_timestamp,
                                                                                            echosensesc->b_roll,
                                                                                            echosensesc->b_pitch,
                                                                                            echosensesc->b_yaw,
                                                                                            echosensesc->b_speed,
                                                                                            echosensesc->bsim_timestamp_,
                                                                                            echosensesc->distab_,
                                                                                            QDateTime::currentMSecsSinceEpoch(),
                                                                                            false);
                append_lavic_ooda_chain_log(QStringLiteral("targetinfo_sensing_remove_reassert"),
                                            QStringLiteral("bid=%1 modsig=%2 aid=%3 target=%4 obs_sim=%5 event_ts=%6")
                                                .arg(bid)
                                                .arg(modsig)
                                                .arg(echosensesc->agnt_aid_)
                                                .arg(echosensesc->agnt_bid_)
                                                .arg(observation_sim_time)
                                                .arg(echosensesc->timestamp_));
#endif
                continue;
            }
            if(target_sample_updated || observation_updated || targetinfo_refresh_due)
            {
#if 1
                if (!p_cur_tagExtra.prev_initialized) {
                    p_cur_tagExtra.prev_lon = echosensesc->alon_;
                    p_cur_tagExtra.prev_lat = echosensesc->alat_;
                    p_cur_tagExtra.prev_hgt = echosensesc->ahgt_;
                    p_cur_tagExtra.prev_tim = echosensesc->asim_timestamp_;

                    p_cur_tagExtra.history_lon_.set_size(2);
                    p_cur_tagExtra.history_lat_.set_size(2);
                    p_cur_tagExtra.history_hgt_.set_size(2);
                    p_cur_tagExtra.history_tim_.set_size(2);

                    p_cur_tagExtra.prev_initialized = true;

                    cur_lon = echosensesc->alon_;
                    cur_lat = echosensesc->alat_;
                    cur_hgt = echosensesc->ahgt_;
                    cur_sim_time = observation_sim_time;



                    p_cur_tagExtra.prev_alon_ = echosensesc->alon_;
                    p_cur_tagExtra.prev_alat_ = echosensesc->alat_;
                    p_cur_tagExtra.prev_ahgt_ = echosensesc->ahgt_;
                    p_cur_tagExtra.prev_aref_ = echosensesc->aref_;
                    p_cur_tagExtra.prev_aphysical_timestamp = echosensesc->aphysical_timestamp;
                    p_cur_tagExtra.prev_asim_timestamp_ = echosensesc->asim_timestamp_;

                    // use current target position
                }
                else if(target_sample_updated)
                {

                    uint64_t cur_time_stamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();

                    double time_interval_s = fabs((double)cur_time_stamp - (double)echosensesc->aphysical_timestamp) / 1000.0;

                    //依照仿真加速比 计算提前量
                    double ahead_timeoffset1 = (double)(time_interval_s ) / (1.0/(double)gate_simparam.one_second_sim_step_second);
                    double ahead_timeoffset2 = gate_simparam.sim_timestamp - echosensesc->asim_timestamp_;


                    auto time_offset = ahead_timeoffset1 + echosensesc->asim_timestamp_;
                    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                    // prev values initialized, use prev data and current data to make the interpolation
                    p_cur_tagExtra.history_lon_(0) = p_cur_tagExtra.prev_lon;
                    p_cur_tagExtra.history_lat_(0) = p_cur_tagExtra.prev_lat;
                    p_cur_tagExtra.history_hgt_(0) = p_cur_tagExtra.prev_hgt;
                    p_cur_tagExtra.history_tim_(0) = p_cur_tagExtra.prev_tim;
                    //
                    p_cur_tagExtra.history_lon_(1) = echosensesc->alon_;
                    p_cur_tagExtra.history_lat_(1) = echosensesc->alat_;
                    p_cur_tagExtra.history_hgt_(1) = echosensesc->ahgt_;
                    p_cur_tagExtra.history_tim_(1) = echosensesc->asim_timestamp_;

                    // use the barycentric to compute the extrapolation position



                    auto hgt_extra = iagnt::InstagentUtilities::barycentric_interpolation(p_cur_tagExtra.history_tim_, p_cur_tagExtra.history_hgt_, time_offset);
                    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

                    // update previous data
                    p_cur_tagExtra.prev_lon = echosensesc->alon_;
                    p_cur_tagExtra.prev_lat = echosensesc->alat_;
                    p_cur_tagExtra.prev_hgt = echosensesc->ahgt_;
                    p_cur_tagExtra.prev_tim = echosensesc->asim_timestamp_;

#if 1
                    auto lon_extra = iagnt::InstagentUtilities::barycentric_interpolation(p_cur_tagExtra.history_tim_, p_cur_tagExtra.history_lon_, time_offset);
                    auto lat_extra = iagnt::InstagentUtilities::barycentric_interpolation(p_cur_tagExtra.history_tim_, p_cur_tagExtra.history_lat_, time_offset);

                    cur_lon = lon_extra;
                    cur_lat = lat_extra;
#else

                    auto calc_dist=[](const double &lat1, const double &lon1, const double &lat2, const double &lon2)->double{
                        double radLat1 = (lat1)* M_PI / 180.0;
                        double radLat2 = (lat2)* M_PI / 180.0;
                        double a = radLat1 - radLat2;
                        double b = (lon1)* M_PI / 180.0 - (lon2)* M_PI / 180.0;
                        double s = 2 * asin(sqrt(pow(sin(a / 2), 2) + cos(radLat1) * cos(radLat2) * pow(sin(b / 2), 2)));
                        s = s * (EARTH_RADIUS_);
                        s = round(s * 10000) / 10000;
                        return s;
                    };


                    auto calculateVector=[](const LAT_LNG& p1, const LAT_LNG& p2) ->glm::dvec3
                    {

                        double R = EARTH_RADIUS_ / 1000; // 地球平均半径，单位：公里

                        double lat1 = glm::radians(p1.lat);
                        double lon1 = glm::radians(p1.lng);
                        double lat2 = glm::radians(p2.lat);
                        double lon2 = glm::radians(p2.lng);

                        double x1 = R * cos(lat1) * cos(lon1);
                        double y1 = R * cos(lat1) * sin(lon1);
                        double z1 = R * sin(lat1);

                        double x2 = R * cos(lat2) * cos(lon2);
                        double y2 = R * cos(lat2) * sin(lon2);
                        double z2 = R * sin(lat2);

                        glm::dvec3 vec;
                        vec.x = x1 - x2;
                        vec.y = y1 - y2;
                        vec.z = z1 - z2;

                        return vec;
                    };


                    auto calculateDirectionExtendPoint=[](const LAT_LNG& srcpt, const glm::dvec3& directionVector, double distance)->LAT_LNG
                    {
                        // 将经纬度转换为三维坐标系中的点
                        auto toCartesian = [](double longitude, double latitude, double radius)->glm::dvec3 {
                            double x = radius * cos(glm::radians(latitude)) * cos(glm::radians(longitude));
                            double y = radius * cos(glm::radians(latitude)) * sin(glm::radians(longitude));
                            double z = radius * sin(glm::radians(latitude));
                            return glm::dvec3(x, y, z);
                        };

                        // 将三维坐标系中的点转换为经纬度
                        auto toGeographic = [](const glm::dvec3& cartesian)->LAT_LNG {
                            double longitude = glm::degrees(atan2(cartesian.y, cartesian.x));
                            double latitude = glm::degrees(asin(cartesian.z / glm::length(cartesian)));
                            return LAT_LNG{ latitude,longitude };
                        };

                        double longitude = srcpt.lng; // 经度
                        double latitude = srcpt.lat; // 纬度
                        double radius = EARTH_RADIUS_ / 1000; // 地球半径，单位为公里
                        double distancekm = distance / 1000.0f; // 扩展距离，单位为公里
                        double heading = 45.0f; // 航向角，单位为度

                        // 将经纬度转换为笛卡尔坐标系中的三维点
                        glm::dvec3 startPoint = toCartesian(longitude, latitude, radius);

                        // 将扩展向量转换为笛卡尔坐标系中的三维向量
                        //glm::vec3 directionVector = glm::rotateZ(glm::rotateY(glm::vec3(1, 0, 0), glm::radians(90.0f - latitude)), glm::radians(-longitude));

                        // 辅助函数，将 glm::vec3 与 double 相乘
                        auto multiply = [](const glm::dvec3& vector, double scalar)->glm::dvec3 {
                            return glm::dvec3(vector.x * scalar, vector.y * scalar, vector.z * scalar);
                        };

                        glm::dvec3  extenddirectionVector = multiply(-directionVector, (distancekm / glm::length(directionVector)));

                        // 计算扩展点的笛卡尔坐标系中的坐标
                        glm::dvec3 extendedPointCartesian = startPoint + extenddirectionVector;

                        // 将扩展点的笛卡尔坐标系中的坐标转换为经纬度
                        LAT_LNG extendedPointGeographic = toGeographic(extendedPointCartesian);

                        return extendedPointGeographic;
                        //std::cout << "Extended point: (" << extendedPointGeographic.x << ", " << extendedPointGeographic.y << ")" << std::endl;
                    };

                    double diff_time = echosensesc->asim_timestamp_ - p_cur_tagExtra.prev_asim_timestamp_;
                    double _distance = calc_dist(echosensesc->alat_,
                                                 echosensesc->alon_,
                                                 p_cur_tagExtra.prev_alat_,
                                                 p_cur_tagExtra.prev_alon_);

                    if(fabs(diff_time - 0.0) > EPSILON_7)
                    {
                        p_cur_tagExtra.speed  = _distance / diff_time;
                    }

                    double extra_dis = p_cur_tagExtra.speed * ahead_timeoffset2;

                    LAT_LNG prev_pt{p_cur_tagExtra.prev_alat_, p_cur_tagExtra.prev_alon_};
                    LAT_LNG cur_pt{echosensesc->alat_, echosensesc->alon_};

                    glm::dvec3 directionVector = calculateVector(prev_pt, cur_pt);

                    LAT_LNG currentextendpt = calculateDirectionExtendPoint(cur_pt, directionVector, extra_dis);

                    p_cur_tagExtra.prev_alon_ = echosensesc->alon_;
                    p_cur_tagExtra.prev_alat_ = echosensesc->alat_;
                    p_cur_tagExtra.prev_ahgt_ = echosensesc->ahgt_;
                    p_cur_tagExtra.prev_aref_ = echosensesc->aref_;
                    p_cur_tagExtra.prev_aphysical_timestamp = echosensesc->aphysical_timestamp;
                    p_cur_tagExtra.prev_asim_timestamp_ = echosensesc->asim_timestamp_;

                    const double &lon_extra_ = currentextendpt.lng;
                    const double &lat_extra_ = currentextendpt.lat;

                    //                    std::cout.precision(17);


                    cur_lon = lon_extra_;
                    cur_lat = lat_extra_;
//                    std::cout<<" sense_target_route sim_time ahead ------------- 1s / "<< simparam.one_second_sim_step_second<<" cut_t"<<cur_time_stamp <<" frame_t"<<echosensesc->aphysical_timestamp <<" diff "<<time_interval_s<<" s pass: "<<ahead_timeoffset2<<" s sim_ahead:"<< ahead_timeoffset2<<" s "<< p_cur_tagExtra.speed<<" m/s "<< extra_dis <<" m "<<diff_time<<" s \n";
#endif

                    cur_hgt = hgt_extra;
                    cur_sim_time = time_offset;
                    //cur_sim_time = echosensesc->asim_timestamp_;

//                    std::cout<<" sense_target_route sim_time ahead ------------- 1s / "<< simparam.one_second_sim_step_second<<" cut_t"<<cur_time_stamp <<" frame_t"<<echosensesc->aphysical_timestamp <<" diff "<<time_interval_s<<" s pass: "<<ahead_timeoffset2<<" s sim_ahead:"<< ahead_timeoffset2<<" s "<< p_cur_tagExtra.speed<<" m/s \n";

                }
                else
                {
                    cur_lon = echosensesc->alon_;
                    cur_lat = echosensesc->alat_;
                    cur_hgt = echosensesc->ahgt_;
                    cur_sim_time = observation_sim_time;
                }
#else
                cur_lon = echosensesc->alon_;
                cur_lat = echosensesc->alat_;
                cur_hgt = echosensesc->ahgt_;
                cur_sim_time = echosensesc->asim_timestamp_;
#endif


                if (cur_sim_time > 0.0)
                {
                    p_cur_tagExtra.prev_published_sim_timestamp_ = cur_sim_time;
                }


#ifdef USING_TRANS_BY_ECAL
                gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateTargetInfoList(target_fusion_id,
                                                                                    sensorCoreId(),
                                                                                    echosensesc->agnt_aid_,
                                                                                    echosensesc->modsig_,
                                                                                    echosensesc->agnt_aid_,
                                                                                    echosensesc->agnt_bid_,
                                                                                    cur_lon,
                                                                                    cur_lat,
                                                                                    cur_hgt,
                                                                                    echosensesc->aref_,
                                                                                    cur_sim_time,
                                                                                    echosensesc->blon_,
                                                                                    echosensesc->blat_,
                                                                                    echosensesc->bhgt_,
                                                                                    echosensesc->bref_,
	                                                                                    echosensesc->bsim_timestamp_,
	                                                                                    2000, // target residence lifespan
	                                                                                    publish_wall_ms,
	                                                                                    true);
#else
	                gaeacomm::GaeaComm::getInstance().conn_graph().updateTargetInfoList(target_fusion_id,
                                                                                    sensorCoreId(),
                                                                                    echosensesc->agnt_aid_,
                                                                                    echosensesc->modsig_,
                                                                                    echosensesc->agnt_aid_,
                                                                                    echosensesc->agnt_bid_,
                                                                                    cur_lon,
                                                                                    cur_lat,
                                                                                    cur_hgt,
                                                                                    echosensesc->aref_,
                                                                                    cur_sim_time,
                                                                                    echosensesc->blon_,
                                                                                    echosensesc->blat_,
                                                                                    echosensesc->bhgt_,
                                                                                    echosensesc->bref_,
	                                                                                    echosensesc->bsim_timestamp_,
	                                                                                    2000, // target residence lifespan
	                                                                                    publish_wall_ms,
	                                                                                    true);
#endif
                p_cur_tagExtra.prev_publish_tim = std::max(p_cur_tagExtra.prev_publish_tim, cur_sim_time);
                p_cur_tagExtra.prev_event_timestamp = std::max(p_cur_tagExtra.prev_event_timestamp, echosensesc->timestamp_);
                p_cur_tagExtra.prev_publish_wall_ms = publish_wall_ms;
                append_lavic_ooda_chain_log(QStringLiteral("targetinfo_publish"),
                                            QStringLiteral("bid=%1 modsig=%2 aid=%3 target=%4 reason=%5 target_updated=%6 observation_updated=%7 refresh_due=%8 cur_lon=%9 cur_lat=%10 cur_hgt=%11 cur_sim=%12 event_ts=%13 prev_wall=%14 now_wall=%15 refresh_ms=%16")
                                                .arg(bid)
                                                .arg(modsig)
                                                .arg(echosensesc->agnt_aid_)
                                                .arg(echosensesc->agnt_bid_)
                                                .arg(targetinfo_publish_reason)
                                                .arg(target_sample_updated ? 1 : 0)
                                                .arg(observation_updated ? 1 : 0)
                                                .arg(targetinfo_refresh_due ? 1 : 0)
                                                .arg(cur_lon)
                                                .arg(cur_lat)
                                                .arg(cur_hgt)
                                                .arg(cur_sim_time)
                                                .arg(echosensesc->timestamp_)
                                                .arg(prev_publish_wall_ms)
                                                .arg(publish_wall_ms)
                                                .arg(kTargetInfoRefreshIntervalMs));
            }
            else
            {
                append_lavic_ooda_chain_log(QStringLiteral("targetinfo_skip_gate"),
                                            QStringLiteral("bid=%1 modsig=%2 aid=%3 target=%4 target_updated=%5 observation_updated=%6 refresh_due=%7 reason=%8 asim=%9 bsim=%10 event_ts=%11 prev_publish=%12 prev_event_ts=%13 prev_wall=%14 now_wall=%15 refresh_ms=%16")
                                                .arg(bid)
                                                .arg(modsig)
                                                .arg(echosensesc->agnt_aid_)
                                                .arg(echosensesc->agnt_bid_)
                                                .arg(target_sample_updated ? 1 : 0)
                                                .arg(observation_updated ? 1 : 0)
                                                .arg(targetinfo_refresh_due ? 1 : 0)
                                                .arg(targetinfo_publish_reason)
                                                .arg(echosensesc->asim_timestamp_)
                                                .arg(echosensesc->bsim_timestamp_)
                                                .arg(echosensesc->timestamp_)
                                                .arg(p_cur_tagExtra.prev_publish_tim)
                                                .arg(p_cur_tagExtra.prev_event_timestamp)
                                                .arg(prev_publish_wall_ms)
                                                .arg(publish_wall_ms)
                                                .arg(kTargetInfoRefreshIntervalMs));
            }
#endif

        }
    }
    //处理无效列表
    for (auto idx : echosense_invalid_indices)
    {
        auto echosensesc = echosense_conn_list_invalid.get_sensing_connection(idx);
        if (echosensesc)
        {
            if(echosense_valid_aids.find(echosensesc->agnt_aid_) != echosense_valid_aids.end())
            {
                append_lavic_ooda_chain_log(QStringLiteral("targetinfo_remove_skip_valid_present"),
                                            QStringLiteral("bid=%1 modsig=%2 aid=%3 target=%4 asim=%5 bsim=%6 event_ts=%7")
                                                .arg(bid)
                                                .arg(modsig)
                                                .arg(echosensesc->agnt_aid_)
                                                .arg(echosensesc->agnt_bid_)
                                                .arg(echosensesc->asim_timestamp_)
                                                .arg(echosensesc->bsim_timestamp_)
                                                .arg(echosensesc->timestamp_));
                continue;
            }
            QString target_fusion_id;
            if(m_pSensorFusionUnitBase)
            {
                target_fusion_id = m_pSensorFusionUnitBase->register_target(sensorCoreId(),
                                                                            echosensesc->agnt_aid_,
                                                                            echosensesc->modsig_,
                                                                            echosensesc->agnt_aid_,
                                                                            echosensesc->alon_,
                                                                            echosensesc->alat_,
	                                                                            echosensesc->ahgt_,
	                                                                            echosensesc->aref_);
	            }
	            const double remove_observation_sim_time = std::max(echosensesc->asim_timestamp_, echosensesc->bsim_timestamp_);
	            QStringList target_fusion_id_parts = target_fusion_id.split("_");
	            if(target_fusion_id_parts.size() == 4)
	            {
	                const auto fusion_id_str = target_fusion_id_parts[3];
	                const auto handling_agnt_ids_hash_key = fusion_id_str.toULongLong();
	                QPair<uint64_t,uint64_t> key = qMakePair(handling_agnt_ids_hash_key, echosensesc->agnt_aid_);
	                auto extras_itor = m_extras.find(key);
	                if(extras_itor == m_extras.end())
	                {
	                    tagExtra tag_extra;
	                    m_extras.insert(std::make_pair(key, std::move(tag_extra)));
	                }
                    tagExtra& remove_extra = m_extras.at(key);
                    const bool duplicate_remove = remove_extra.remove_tombstone
                                                  && remove_observation_sim_time <= remove_extra.remove_observation_sim_time
                                                  && echosensesc->timestamp_ <= remove_extra.remove_event_timestamp;
                    if(duplicate_remove)
                    {
                        remove_extra.remove_reassert_count++;
                        if(should_log_targetinfo_remove_skip(remove_extra.remove_reassert_count))
                        {
                            append_lavic_ooda_chain_log(QStringLiteral("targetinfo_remove_skip_duplicate"),
                                                        QStringLiteral("bid=%1 modsig=%2 aid=%3 target=%4 target_fusion_id=%5 remove_obs=%6 remove_event_ts=%7 tombstone_obs=%8 tombstone_event_ts=%9 skip_count=%10")
                                                            .arg(bid)
                                                            .arg(modsig)
                                                            .arg(echosensesc->agnt_aid_)
                                                            .arg(echosensesc->agnt_bid_)
                                                            .arg(target_fusion_id)
                                                            .arg(remove_observation_sim_time)
                                                            .arg(echosensesc->timestamp_)
                                                            .arg(remove_extra.remove_observation_sim_time)
                                                            .arg(remove_extra.remove_event_timestamp)
                                                            .arg(remove_extra.remove_reassert_count));
                        }
                        continue;
                    }

                    const bool remove_not_newer_than_last_valid = remove_extra.prev_event_timestamp != 0
                                                                  && remove_observation_sim_time <= remove_extra.prev_publish_tim
                                                                  && echosensesc->timestamp_ <= remove_extra.prev_event_timestamp;
                    if(remove_not_newer_than_last_valid)
                    {
                        const auto remove_gate_simparam = gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams();
                        append_lavic_ooda_chain_log(QStringLiteral("targetinfo_remove_allow_recent_valid"),
                                                    QStringLiteral("bid=%1 modsig=%2 aid=%3 target=%4 target_fusion_id=%5 valid_count=%6 remove_obs=%7 remove_event_ts=%8 prev_publish=%9 prev_event_ts=%10 sim_now=%11 stale_age=%12")
                                                        .arg(bid)
                                                        .arg(modsig)
                                                        .arg(echosensesc->agnt_aid_)
                                                        .arg(echosensesc->agnt_bid_)
                                                        .arg(target_fusion_id)
                                                        .arg(static_cast<qulonglong>(echosense_valid_aids.size()))
                                                        .arg(remove_observation_sim_time)
                                                        .arg(echosensesc->timestamp_)
                                                        .arg(remove_extra.prev_publish_tim)
                                                        .arg(remove_extra.prev_event_timestamp)
                                                        .arg(remove_gate_simparam.sim_timestamp)
                                                        .arg(remove_gate_simparam.sim_timestamp - remove_extra.prev_publish_tim));
                    }
		                remove_extra.remove_tombstone = true;
		                remove_extra.remove_observation_sim_time = std::max(remove_extra.remove_observation_sim_time, remove_observation_sim_time);
		                remove_extra.remove_event_timestamp = std::max(remove_extra.remove_event_timestamp, echosensesc->timestamp_);
		                remove_extra.prev_publish_tim = std::max(remove_extra.prev_publish_tim, remove_observation_sim_time);
		                remove_extra.prev_event_timestamp = std::max(remove_extra.prev_event_timestamp, echosensesc->timestamp_);
		                remove_extra.remove_reassert_count = 0;
	                append_lavic_ooda_chain_log(QStringLiteral("targetinfo_remove_tombstone_mark"),
	                                            QStringLiteral("bid=%1 modsig=%2 aid=%3 target=%4 target_fusion_id=%5 obs_sim=%6 event_ts=%7")
	                                                .arg(bid)
	                                                .arg(modsig)
	                                                .arg(echosensesc->agnt_aid_)
	                                                .arg(echosensesc->agnt_bid_)
	                                                .arg(target_fusion_id)
	                                                .arg(remove_observation_sim_time)
	                                                .arg(echosensesc->timestamp_));
	            }
	            else
	            {
	                append_lavic_ooda_chain_log(QStringLiteral("targetinfo_remove_tombstone_skip"),
	                                            QStringLiteral("reason=bad_target_fusion_id bid=%1 modsig=%2 aid=%3 target=%4 target_fusion_id=%5 obs_sim=%6 event_ts=%7")
	                                                .arg(bid)
	                                                .arg(modsig)
	                                                .arg(echosensesc->agnt_aid_)
	                                                .arg(echosensesc->agnt_bid_)
	                                                .arg(target_fusion_id)
	                                                .arg(remove_observation_sim_time)
	                                                .arg(echosensesc->timestamp_));
	            }
	            // 如果没有什么对抗干扰，此时认为目标信息可以加入到目标列表中
#ifdef USING_TRANS_BY_ECAL
            gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateTargetInfoList(target_fusion_id,
                                                                                sensorCoreId(),
                                                                                echosensesc->agnt_aid_,
                                                                                echosensesc->modsig_,
                                                                                echosensesc->agnt_aid_,
                                                                                echosensesc->agnt_bid_,
                                                                                echosensesc->alon_,
                                                                                echosensesc->alat_,
                                                                                echosensesc->ahgt_,
                                                                                echosensesc->aref_,
                                                                                echosensesc->asim_timestamp_,
                                                                                echosensesc->blon_,
                                                                                echosensesc->blat_,
                                                                                echosensesc->bhgt_,
                                                                                echosensesc->bref_,
                                                                                echosensesc->bsim_timestamp_,
                                                                                2000, // target residence lifespan
                                                                                static_cast<qint64>(echosensesc->timestamp_),
                                                                                false,
                                                                                false);
#else
            gaeacomm::GaeaComm::getInstance().conn_graph().updateTargetInfoList(target_fusion_id,
                                                                                sensorCoreId(),
                                                                                echosensesc->agnt_aid_,
                                                                                echosensesc->modsig_,
                                                                                echosensesc->agnt_aid_,
                                                                                echosensesc->agnt_bid_,
                                                                                echosensesc->alon_,
                                                                                echosensesc->alat_,
                                                                                echosensesc->ahgt_,
                                                                                echosensesc->aref_,
                                                                                echosensesc->asim_timestamp_,
                                                                                echosensesc->blon_,
                                                                                echosensesc->blat_,
                                                                                echosensesc->bhgt_,
                                                                                echosensesc->bref_,
                                                                                echosensesc->bsim_timestamp_,
                                                                                2000, // target residence lifespan
                                                                                QDateTime::currentMSecsSinceEpoch(),
                                                                                false);
#endif
            append_lavic_ooda_chain_log(QStringLiteral("targetinfo_remove_publish"),
                                        QStringLiteral("bid=%1 modsig=%2 aid=%3 target=%4 target_fusion_id=%5 valid=0 asim=%6 bsim=%7 event_ts=%8")
                                            .arg(bid)
                                            .arg(modsig)
                                            .arg(echosensesc->agnt_aid_)
                                            .arg(echosensesc->agnt_bid_)
                                            .arg(target_fusion_id)
                                            .arg(echosensesc->asim_timestamp_)
                                            .arg(echosensesc->bsim_timestamp_)
                                            .arg(echosensesc->timestamp_));
        }
    }

}

QList<quint64> sensorcluster_direct::route_ids_ordered()
{
    return this->routes_.keys();
}

const QList<arma::vec4>& sensorcluster_direct::get_route(quint64 route_id)
{
    if (this->routes_.contains(route_id)) {
        return this->routes_[route_id];
    } else {
        return this->rt_route_;
    }
}
