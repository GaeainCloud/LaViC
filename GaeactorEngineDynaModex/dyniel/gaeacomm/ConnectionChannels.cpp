#include "tbb/concurrent_hash_map.h"
#include "tbb/blocked_range.h"
#include "tbb/parallel_for.h"
#include "ConnectionChannels.h"

#include "easy/profiler.h"

#include "./proto/protoc/ProcessTransInfo.pb.h"

#include "ConnectionRedis.h"
#include <QtMath>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMutex>
#include <QTextStream>
#include <algorithm>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <unistd.h>
#include "AosKernelCommon.h"
#include <iostream>


#define THREAT_STR ("threat")
#define NO_THREAT_STR ("no threat")
#define UNKNOWN_STR ("unknown")

namespace {
bool should_trace_gaea841_targetinfo(const quint64 target_index,
                                     const quint64 agent_bid,
                                     const bool bvalid)
{
    Q_UNUSED(target_index);
    Q_UNUSED(agent_bid);
    return !bvalid;
}

int compare_sensing_connection_version(const gaeacomm::SensingConnection& lhs,
                                       const gaeacomm::SensingConnection& rhs)
{
    if(lhs.timestamp_ != rhs.timestamp_)
    {
        return lhs.timestamp_ < rhs.timestamp_ ? -1 : 1;
    }
    if(lhs.asim_timestamp_ != rhs.asim_timestamp_)
    {
        return lhs.asim_timestamp_ < rhs.asim_timestamp_ ? -1 : 1;
    }
    if(lhs.bsim_timestamp_ != rhs.bsim_timestamp_)
    {
        return lhs.bsim_timestamp_ < rhs.bsim_timestamp_ ? -1 : 1;
    }
    return 0;
}

bool should_replace_sensing_connection(const gaeacomm::SensingConnection& existing,
                                       const gaeacomm::SensingConnection& incoming)
{
    const int version_order = compare_sensing_connection_version(incoming, existing);
    if(version_order != 0)
    {
        return version_order > 0;
    }

    const bool existing_is_remove = existing.bvalid_ == E_EVENT_MODE_REMOVE;
    const bool incoming_is_remove = incoming.bvalid_ == E_EVENT_MODE_REMOVE;
    return incoming_is_remove || !existing_is_remove;
}

int count_active_agentdetects(const gaeacomm::targethandinghandleinfo& targethandinghandleinfo)
{
    int active_count = 0;
    for(const auto& agentdetect : targethandinghandleinfo.agentdetects)
    {
        if(std::get<1>(agentdetect.second))
        {
            ++active_count;
        }
    }
    return active_count;
}
}

#define SERIALIZE(VARNAME) \
    dst->set_##VARNAME(src.VARNAME);

namespace {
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





//#define DISABLE_PUBLISH


template<typename T,typename U>
static void remove_map_key(T& _haspmap, const U& _key)
{
    auto _itor = _haspmap.find(_key);
    if( _itor != _haspmap.end())
    {
        _haspmap.erase(_itor);
    }
}

template<typename T,typename U>
static void remove_map_key_ex(T* _haspmap, const U& _key)
{
    typename  T::accessor  _dst_accessor;
    if(_haspmap->find(_dst_accessor, _key))
    {
        _haspmap->erase(_dst_accessor);
    }
}

static bool remove_sensing_connection(AGENTB_MODSIG_AGENTA_SENSINGCONNCTIONS& sensingconnections,
                                      const gaeacomm::SensingConnection& sc)
{
    auto bid_itor = sensingconnections.find(sc.agnt_bid_);
    if(bid_itor == sensingconnections.end())
    {
        return false;
    }

    auto& modsig_connections = bid_itor->second;
    auto modsig_itor = modsig_connections.find(sc.modsig_);
    if(modsig_itor == modsig_connections.end())
    {
        return false;
    }

    auto& agent_connections = modsig_itor->second;
    const auto connection_key = gaeacomm::make_sensing_connection_key(sc);
    auto agent_itor = agent_connections.find(connection_key);
    if(agent_itor == agent_connections.end())
    {
        return false;
    }

    agent_connections.erase(agent_itor);
    if(agent_connections.empty())
    {
        modsig_connections.erase(modsig_itor);
    }
    if(modsig_connections.empty())
    {
        sensingconnections.erase(bid_itor);
    }
    return true;
}

#ifdef USING_CONCURRENT_HASH_MAP_EX
static bool remove_sensing_connection_ex(tbb::concurrent_hash_map<UINT64, MODSIG_AGENTA_SENSINGCONNCTIONS>* sensingconnections,
                                         const gaeacomm::SensingConnection& sc)
{
    if(!sensingconnections)
    {
        return false;
    }

    tbb::concurrent_hash_map<UINT64, MODSIG_AGENTA_SENSINGCONNCTIONS>::accessor accessor;
    if(!sensingconnections->find(accessor, sc.agnt_bid_))
    {
        return false;
    }

    auto& modsig_connections = accessor->second;
    auto modsig_itor = modsig_connections.find(sc.modsig_);
    if(modsig_itor == modsig_connections.end())
    {
        return false;
    }

    auto& agent_connections = modsig_itor->second;
    const auto connection_key = gaeacomm::make_sensing_connection_key(sc);
    auto agent_itor = agent_connections.find(connection_key);
    if(agent_itor == agent_connections.end())
    {
        return false;
    }

    agent_connections.erase(agent_itor);
    if(agent_connections.empty())
    {
        modsig_connections.erase(modsig_itor);
    }
    if(modsig_connections.empty())
    {
        sensingconnections->erase(accessor);
    }
    return true;
}
#endif

template<typename T,typename U,typename M>
static void append_map_key(T& _haspmap, const U& _key, const M& ptargetinfo)
{
    auto _itor = _haspmap.find(_key);
    if( _itor == _haspmap.end())
    {
        _haspmap.insert(std::make_pair(_key, ptargetinfo));
    }
    else
    {
        _itor->second = ptargetinfo;
    }
}


template<typename T,typename U,typename M>
void append_map_key_ex(T *_haspmap, const U& _key, const M& ptargetinfo)
{
    typename  T::accessor  _dst_accessor;

    if(_haspmap->find(_dst_accessor, _key))
    {
        _dst_accessor->second = ptargetinfo;
    }
    else
    {
        _haspmap->insert(_dst_accessor,_key);
        _dst_accessor->second = ptargetinfo;
    }
};



template<typename T,typename U,typename M>
static void remove_search_map(T& _haspmap, const U& _key, const M& ptargetinfo)
{
    auto _itor = _haspmap.find(_key);
    if( _itor != _haspmap.end())
    {
        std::set<gaeacomm::TargetInformationBase_ex*> &_sets = _itor->second;
        auto _sets_itor = _sets.find(ptargetinfo);
        if(_sets_itor != _sets.end())
        {
            _sets.erase(_sets_itor);
        }
        if(_sets.empty())
        {
            _haspmap.erase(_itor);
        }
    }
}


template<typename T,typename U,typename M>
static void remove_search_map_ex(T* _haspmap, const U& _key, const M& ptargetinfo)
{
    typename  T::accessor  _dst_accessor;
    if(_haspmap->find(_dst_accessor,_key))
    {
        std::set<gaeacomm::TargetInformationBase_ex*> &_sets = _dst_accessor->second;
        auto _sets_itor = _sets.find(ptargetinfo);
        if(_sets_itor != _sets.end())
        {
            _sets.erase(_sets_itor);
        }
        if(_sets.empty())
        {
            _haspmap->erase(_dst_accessor);
        }
    }
}

template<typename T,typename U,typename M>
static void append_search_map(T& _haspmap, const U& _key, const M& ptargetinfo)
{
    auto _itor = _haspmap.find(_key);
    if( _itor == _haspmap.end())
    {
        std::set<gaeacomm::TargetInformationBase_ex*> _sets;
        _sets.insert(ptargetinfo);
        _haspmap.insert(std::make_pair(_key, std::move(_sets)));
    }
    else
    {
        std::set<gaeacomm::TargetInformationBase_ex*> &_sets = _itor->second;
        _sets.insert(ptargetinfo);
    }
}

template<typename T,typename U,typename M>
static void append_search_map_ex(T* _haspmap, const U& _key, const M& ptargetinfo)
{
    typename  T::accessor  _dst_accessor;

    if(_haspmap->find(_dst_accessor, _key))
    {
        std::set<gaeacomm::TargetInformationBase_ex*> &_sets = _dst_accessor->second;
        _sets.insert(ptargetinfo);
    }
    else
    {
        std::set<gaeacomm::TargetInformationBase_ex*> _sets;
        _sets.insert(ptargetinfo);
        _haspmap->insert(_dst_accessor,_key);
        _dst_accessor->second = std::move(_sets);
    }
}

namespace gaeacomm {

namespace {
bool lavic_should_log_sensing_connection(const gaeacomm::SensingConnection& sc)
{
    return sc.bvalid_ == E_EVENT_MODE_REMOVE
        || sc.frq_usg_ == 0x01
        || sc.frq_usg_ == 0x08;
}

QString describe_sensing_connection(const gaeacomm::SensingConnection& sc)
{
    QString detail;
    QTextStream stream(&detail);
    stream << "event_type=" << static_cast<int>(sc.bvalid_)
           << " aid=" << sc.agnt_aid_
           << " bid=" << sc.agnt_bid_
           << " modsig=" << sc.modsig_
           << " usage=" << static_cast<int>(sc.frq_usg_)
           << " timestamp=" << sc.timestamp_
           << " aphysical=" << sc.aphysical_timestamp
           << " bphysical=" << sc.bphysical_timestamp
           << " asim=" << sc.asim_timestamp_
           << " bsim=" << sc.bsim_timestamp_
           << " dist=" << sc.distab_
           << " alon=" << sc.alon_
           << " alat=" << sc.alat_
           << " blon=" << sc.blon_
           << " blat=" << sc.blat_;
    return detail;
}

bool lavic_sensing_remove_tombstone_enabled(const gaeacomm::SensingConnection& sc)
{
    const char* disabled = std::getenv("LAVIC_SENSING_REMOVE_TOMBSTONE_DISABLED");
    if(disabled && disabled[0] != '\0' && !(disabled[0] == '0' && disabled[1] == '\0'))
    {
        return false;
    }
    return sc.frq_usg_ == 0x01 || sc.frq_usg_ == 0x08;
}

struct LavicSensingRemoveTombstone
{
    double observation_sim_time = 0.0;
    quint64 event_timestamp = 0;
};

double lavic_sensing_observation_sim_time(const gaeacomm::SensingConnection& sc)
{
    return std::max(sc.asim_timestamp_, sc.bsim_timestamp_);
}

std::string lavic_sensing_remove_tombstone_key(const gaeacomm::SensingConnection& sc)
{
    const quint64 first_agent = std::min(sc.agnt_aid_, sc.agnt_bid_);
    const quint64 second_agent = std::max(sc.agnt_aid_, sc.agnt_bid_);
    return QStringLiteral("%1:%2:%3:%4")
        .arg(first_agent)
        .arg(sc.modsig_)
        .arg(static_cast<int>(sc.frq_usg_))
        .arg(second_agent)
        .toStdString();
}

std::map<std::string, LavicSensingRemoveTombstone>& lavic_sensing_remove_tombstones()
{
    static std::map<std::string, LavicSensingRemoveTombstone> tombstones;
    return tombstones;
}

std::map<std::string, gaeacomm::SensingConnection>& lavic_sensing_pending_removes()
{
    static std::map<std::string, gaeacomm::SensingConnection> pending_removes;
    return pending_removes;
}

QMutex& lavic_sensing_remove_tombstone_mutex()
{
    static QMutex mutex;
    return mutex;
}

bool lavic_mark_sensing_removed(const gaeacomm::SensingConnection& sc)
{
    if(!lavic_sensing_remove_tombstone_enabled(sc))
    {
        return false;
    }
    QMutexLocker locker(&lavic_sensing_remove_tombstone_mutex());
    LavicSensingRemoveTombstone tombstone;
    tombstone.observation_sim_time = lavic_sensing_observation_sim_time(sc);
    tombstone.event_timestamp = sc.timestamp_;

    auto& tombstones = lavic_sensing_remove_tombstones();
    const std::string key = lavic_sensing_remove_tombstone_key(sc);
    auto itor = tombstones.find(key);
    if(itor == tombstones.end())
    {
        tombstones.insert(std::make_pair(key, tombstone));
        return true;
    }

    itor->second.observation_sim_time = std::max(itor->second.observation_sim_time, tombstone.observation_sim_time);
    itor->second.event_timestamp = std::max(itor->second.event_timestamp, tombstone.event_timestamp);
    return false;
}

bool lavic_clear_sensing_removed(const gaeacomm::SensingConnection& sc)
{
    if(!lavic_sensing_remove_tombstone_enabled(sc))
    {
        return false;
    }
    QMutexLocker locker(&lavic_sensing_remove_tombstone_mutex());
    return lavic_sensing_remove_tombstones().erase(lavic_sensing_remove_tombstone_key(sc)) > 0;
}

std::string lavic_sensing_pending_remove_key(const quint64 bid,
                                             const quint64 modsig,
                                             const quint8 usage,
                                             const quint64 aid)
{
    return QStringLiteral("%1:%2:%3:%4")
        .arg(bid)
        .arg(modsig)
        .arg(static_cast<int>(usage))
        .arg(aid)
        .toStdString();
}

bool lavic_mark_sensing_pending_remove(const gaeacomm::SensingConnection& sc)
{
    if(!lavic_sensing_remove_tombstone_enabled(sc))
    {
        return false;
    }

    QMutexLocker locker(&lavic_sensing_remove_tombstone_mutex());
    const std::string key = lavic_sensing_pending_remove_key(sc.agnt_bid_,
                                                            sc.modsig_,
                                                            sc.frq_usg_,
                                                            sc.agnt_aid_);
    auto& pending_removes = lavic_sensing_pending_removes();
    auto itor = pending_removes.find(key);
    if(itor == pending_removes.end())
    {
        pending_removes.insert(std::make_pair(key, sc));
        return true;
    }

    const bool incoming_newer = lavic_sensing_observation_sim_time(sc) > lavic_sensing_observation_sim_time(itor->second)
        || sc.timestamp_ > itor->second.timestamp_;
    if(incoming_newer)
    {
        itor->second = sc;
    }
    return false;
}

bool lavic_clear_sensing_pending_remove(const gaeacomm::SensingConnection& sc)
{
    if(!lavic_sensing_remove_tombstone_enabled(sc))
    {
        return false;
    }

    QMutexLocker locker(&lavic_sensing_remove_tombstone_mutex());
    return lavic_sensing_pending_removes().erase(lavic_sensing_pending_remove_key(sc.agnt_bid_,
                                                                                  sc.modsig_,
                                                                                  sc.frq_usg_,
                                                                                  sc.agnt_aid_)) > 0;
}

std::vector<gaeacomm::SensingConnection> lavic_take_sensing_pending_removes(const quint64 bid,
                                                                            const quint64 modsig,
                                                                            const std::list<quint8>& usages)
{
    std::vector<gaeacomm::SensingConnection> removes;
    QMutexLocker locker(&lavic_sensing_remove_tombstone_mutex());
    auto& pending_removes = lavic_sensing_pending_removes();
    auto itor = pending_removes.begin();
    while(itor != pending_removes.end())
    {
        const gaeacomm::SensingConnection& sc = itor->second;
        const bool usage_match = std::find(usages.begin(), usages.end(), sc.frq_usg_) != usages.end();
        if(sc.agnt_bid_ == bid && sc.modsig_ == modsig && usage_match)
        {
            removes.push_back(sc);
            itor = pending_removes.erase(itor);
            continue;
        }
        ++itor;
    }
    return removes;
}

bool lavic_get_sensing_removed(const gaeacomm::SensingConnection& sc,
                               LavicSensingRemoveTombstone* tombstone)
{
    if(!lavic_sensing_remove_tombstone_enabled(sc))
    {
        return false;
    }

    QMutexLocker locker(&lavic_sensing_remove_tombstone_mutex());
    const auto itor = lavic_sensing_remove_tombstones().find(lavic_sensing_remove_tombstone_key(sc));
    if(itor == lavic_sensing_remove_tombstones().end())
    {
        return false;
    }
    if(tombstone)
    {
        *tombstone = itor->second;
    }
    return true;
}

}


template<typename T>
void publish_sync_data(ConnectionChannels*pObject , const std::string& topic, const E_TRANS_MSG_TYPE& _E_TRANS_MSG_TYPE, T& array_pack, QReadWriteLock& _mutex,bool bClear)
{
    {
        QReadLocker locker(&_mutex);
        if(array_pack.array_elements_size() == 0)
        {
            return;
        }

        pObject->update_publish_sync_pack_index_to_redis(topic, array_pack);

        pObject->publish_proto_data_array(_E_TRANS_MSG_TYPE, array_pack);
        stdutils::OriDateTime::sleep(1);
    }

    if(bClear)
    {
        QWriteLocker locker(&_mutex);
        if(0 != array_pack.array_elements_size())
        {
            array_pack.clear_array_elements();
        }
    }
}


void ConnectionChannels::SensingConnectionSerializeProto(::msg::ProcessTransInfo::msg_SensingConnection *dst, const SensingConnection& src)
{

    if(dst == nullptr)
    {
        return;
    }

    SERIALIZE(id);
    SERIALIZE(agnt_aid_);
    SERIALIZE(agnt_bid_);
    SERIALIZE(modsig_);
    SERIALIZE(fldmd_id_);
    SERIALIZE(frq_mnv_);
    SERIALIZE(frq_sdv_);
    SERIALIZE(frq_dst_);
    SERIALIZE(frq_scl_);
    SERIALIZE(frq_usg_);
    SERIALIZE(pwr0_watts_);
    SERIALIZE(ppgt_mdl_);
    SERIALIZE(direction_pitch_);
    SERIALIZE(direction_azimuth_);
    SERIALIZE(emgwpty_);
    SERIALIZE(sndwpty_);
    SERIALIZE(gaingraph_);
    SERIALIZE(sndrcv_);
    SERIALIZE(alon_);
    SERIALIZE(alat_);
    SERIALIZE(ahgt_);
    SERIALIZE(aref_);
    SERIALIZE(aphysical_timestamp);
    SERIALIZE(a_roll);
    SERIALIZE(a_pitch);
    SERIALIZE(a_yaw);
    SERIALIZE(a_speed);
    SERIALIZE(asim_timestamp_);
    SERIALIZE(blon_);
    SERIALIZE(blat_);
    SERIALIZE(bhgt_);
    SERIALIZE(bref_);
    SERIALIZE(bphysical_timestamp);
    SERIALIZE(b_roll);
    SERIALIZE(b_pitch);
    SERIALIZE(b_yaw);
    SERIALIZE(b_speed);
    SERIALIZE(bsim_timestamp_);
    SERIALIZE(distab_);
    SERIALIZE(timestamp_);
    SERIALIZE(bvalid_);
}

void ConnectionChannels::SensingConnectionDeSerializeProto(gaeacomm::SensingConnection &dst, const ::msg::ProcessTransInfo::msg_SensingConnection* src)
{
    if(src == nullptr)
    {
        return;
    }
    dst = gaeacomm::SensingConnection{src->id(),
        src->agnt_aid_(),
        src->agnt_bid_(),
        src->modsig_(),
        (quint16)src->fldmd_id_(),
        src->frq_mnv_(),
        src->frq_sdv_(),
        (quint8)src->frq_dst_(),
        (quint8)src->frq_scl_(),
        (quint8)src->frq_usg_(),
        src->pwr0_watts_(),
        src->ppgt_mdl_(),
        src->direction_pitch_(),
        src->direction_azimuth_(),
        (quint8)src->emgwpty_(),
        (quint8)src->sndwpty_(),
        (quint8)src->gaingraph_(),
        (quint8)src->sndrcv_(),
        src->alon_(),
        src->alat_(),
        src->ahgt_(),
        src->aref_(),
        src->aphysical_timestamp(),
        src->a_roll(),
        src->a_pitch(),
        src->a_yaw(),
        src->a_speed(),
        src->asim_timestamp_(),
        src->blon_(),
        src->blat_(),
        src->bhgt_(),
        src->bref_(),
        src->bphysical_timestamp(),
        src->b_roll(),
        src->b_pitch(),
        src->b_yaw(),
        src->b_speed(),
        src->bsim_timestamp_(),
        src->distab_(),
        src->timestamp_(),
        src->bvalid_()
    };
}

void ConnectionChannels::TargetInformationBase_exSerializeProto(::msg::ProcessTransInfo::msg_TargetInformationBase *dst, const gaeacomm::TargetInformationBase_ex& src)
{
    if(dst == nullptr)
    {
        return;
    }
    SERIALIZE(id);
    SERIALIZE(target_index_);
    SERIALIZE(sensor_modsig_id_);
    SERIALIZE(sensor_route_id_);
    SERIALIZE(sensor_core_id_);
    SERIALIZE(agent_bid);
    SERIALIZE(rt_target_lon_);
    SERIALIZE(rt_target_lat_);
    SERIALIZE(rt_target_hgt_);
    SERIALIZE(rt_target_ref_);
    SERIALIZE(rt_target_sim_timestamp);
    SERIALIZE(handling_agnt_ids_hash_key);
    SERIALIZE(lifespan_ms_);
    SERIALIZE(update_timestamp_);
    SERIALIZE(bvalid_);
    SERIALIZE(iffcode);
}

void ConnectionChannels::TargetInformationBase_exDeSerializeProto(gaeacomm::TargetInformationBase_ex &dst, const ::msg::ProcessTransInfo::msg_TargetInformationBase* src)
{

    if(src == nullptr)
    {
        return;
    }
    dst = gaeacomm::TargetInformationBase_ex{src->id(),
            src->target_index_(),
        src->sensor_modsig_id_(),
        src->sensor_route_id_(),
        src->sensor_core_id_(),
        src->agent_bid(),
        src->rt_target_lon_(),
        src->rt_target_lat_(),
        src->rt_target_hgt_(),
        src->rt_target_ref_(),
        src->rt_target_sim_timestamp(),
        src->handling_agnt_ids_hash_key(),
        src->lifespan_ms_(),
        src->update_timestamp_(),
        src->bvalid_(),
        src->iffcode()
    };
}

void ConnectionChannels::EdgeInformationSerializeProto(::msg::ProcessTransInfo::msg_EdgeInformation *dst, const gaeacomm::EdgeInformation& src)
{
    if(dst == nullptr)
    {
        return;
    }
    SERIALIZE(id);
    SERIALIZE(n1);
    SERIALIZE(n2);
    SERIALIZE(bpositive);
    SERIALIZE(n1status);
    SERIALIZE(n2status);
    SERIALIZE(tmplmodsig);
    SERIALIZE(modsig_id);
    SERIALIZE(snr);
    SERIALIZE(sinr);
    SERIALIZE(frqusage);
    SERIALIZE(b_iffcode);
    SERIALIZE(a_iffcode);
    SERIALIZE(b_clustercodes);
    SERIALIZE(a_clustercodes);
    SERIALIZE(bandwidth);
    SERIALIZE(transfreqhzbtmp);
    SERIALIZE(vardefs);
    SERIALIZE(varpools);
    SERIALIZE(bvalid);
};


void ConnectionChannels::EdgeInformationDeSerializeProto(gaeacomm::EdgeInformation &dst, const ::msg::ProcessTransInfo::msg_EdgeInformation* src)
{
    if(src == nullptr)
    {
        return;
    }
    dst = gaeacomm::EdgeInformation{src->id(),
        src->n1(),
        src->n2(),
        src->bpositive(),
        src->n1status(),
        src->n2status(),
        src->tmplmodsig(),
        src->modsig_id(),
        src->snr(),
        src->sinr(),
        (UINT8)src->frqusage(),
        src->b_iffcode(),
        src->a_iffcode(),
        src->b_clustercodes(),
        src->a_clustercodes(),
        src->bandwidth(),
        src->transfreqhzbtmp(),
        src->vardefs(),
        src->varpools(),
        src->bvalid()
    };
}


void ConnectionChannels::TargetHandingInformationBase_content_SerializeProto(::msg::ProcessTransInfo::msg_TargetHandingInformation_content *dst, const TargetHandingInformationBase_content& src)
{
    if(dst == nullptr)
    {
        return;
    }
    SERIALIZE(id);
    SERIALIZE(bvalid_);
    SERIALIZE(handling_agnt_ids_hash_key);
    SERIALIZE(targetindex);
    SERIALIZE(rt_target_lon_);
    SERIALIZE(rt_target_lat_);
    SERIALIZE(rt_target_hgt_);
    SERIALIZE(rt_target_ref_);
    SERIALIZE(rt_target_sim_timestamp);
    SERIALIZE(speed);
    SERIALIZE(roll);
    SERIALIZE(pitch);
    SERIALIZE(azimuth);
    SERIALIZE(blocationvalid_);
    SERIALIZE(location_type);
};


void ConnectionChannels::TargetHandingInformationBase_threatstatus_SerializeProto(::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus *dst, const TargetHandingInformationBase_threatstatus& src)
{
    if(dst == nullptr)
    {
        return;
    }
    SERIALIZE(id);
    SERIALIZE(bvalid_);
    SERIALIZE(handling_agnt_ids_hash_key);
    SERIALIZE(targetindex);
    SERIALIZE(threatstatus);
    SERIALIZE(threat_begin_timestamp);
    SERIALIZE(threatstatus_type);
}

void ConnectionChannels::TargetHandingInformationBase_agentdetect_SerializeProto(::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct *dst, const TargetHandingInformationBase_agentdetect& src)
{
    if(dst == nullptr)
    {
        return;
    }
    SERIALIZE(id);
    SERIALIZE(bvalid_);
    SERIALIZE(handling_agnt_ids_hash_key);
    SERIALIZE(targetindex);
    SERIALIZE(agentdetect);
    SERIALIZE(agentdetectiffcode);
    SERIALIZE(agentdetect_type);
};



void ConnectionChannels::TargetHandingInformationBase_followagent_SerializeProto(::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent *dst, const TargetHandingInformationBase_followagent& src)
{
    if(dst == nullptr)
    {
        return;
    }
    SERIALIZE(id);
    SERIALIZE(bvalid_);
    SERIALIZE(handling_agnt_ids_hash_key);
    SERIALIZE(targetindex);
    SERIALIZE(followagentid);
    SERIALIZE(followagentid_type);
};



void ConnectionChannels::TargetHandingInformationBase_cognitiveplugin_SerializeProto(::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin *dst, const TargetHandingInformationBase_cognitiveplugin& src)
{
    if(dst == nullptr)
    {
        return;
    }
    SERIALIZE(id);
    SERIALIZE(bvalid_);
    SERIALIZE(handling_agnt_ids_hash_key);
    SERIALIZE(targetindex);
    SERIALIZE(cognitivepluginname);
    SERIALIZE(cognitivepluginreason);
    SERIALIZE(cognitiveplugin_type);
};


void ConnectionChannels::TargetHandingInformationBase_content_DeSerializeProto(TargetHandingInformationBase_content& dst, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_content *src)
{
    if(src == nullptr)
    {
        return;
    }
    dst = gaeacomm::TargetHandingInformationBase_content{src->id(),
        src->bvalid_(),
        src->handling_agnt_ids_hash_key(),
        src->targetindex(),
        src->rt_target_lon_(),
        src->rt_target_lat_(),
        src->rt_target_hgt_(),
        src->rt_target_ref_(),
        src->rt_target_sim_timestamp(),
        src->speed(),
        src->roll(),
        src->pitch(),
        src->azimuth(),
        src->blocationvalid_(),
        src->location_type()
    };
}


void ConnectionChannels::TargetHandingInformationBase_threatstatus_DeSerializeProto(TargetHandingInformationBase_threatstatus& dst, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus *src)
{
    if(src == nullptr)
    {
        return;
    }
    dst = gaeacomm::TargetHandingInformationBase_threatstatus{src->id(),
                                                             src->bvalid_(),
                                                             src->handling_agnt_ids_hash_key(),
                                                             src->targetindex(),
                                                             src->threatstatus(),
                                                             src->threat_begin_timestamp(),
                                                             src->threatstatus_type()
                                                             };
}


void ConnectionChannels::TargetHandingInformationBase_agentdetect_DeSerializeProto(TargetHandingInformationBase_agentdetect& dst, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct *src)
{
    if(src == nullptr)
    {
        return;
    }
    dst = gaeacomm::TargetHandingInformationBase_agentdetect{src->id(),
                                                             src->bvalid_(),
                                                             src->handling_agnt_ids_hash_key(),
                                                             src->targetindex(),
                                                             src->agentdetect(),
                                                             src->agentdetectiffcode(),
                                                             src->agentdetect_type(),
                                                             };
}

void ConnectionChannels::TargetHandingInformationBase_followagent_DeSerializeProto(TargetHandingInformationBase_followagent& dst, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent *src)
{
    if(src == nullptr)
    {
        return;
    }
    dst = gaeacomm::TargetHandingInformationBase_followagent{src->id(),
                                                            src->bvalid_(),
                                                            src->handling_agnt_ids_hash_key(),
                                                            src->targetindex(),
                                                            src->followagentid(),
                                                            src->followagentid_type()
    };
}

void ConnectionChannels::TargetHandingInformationBase_cognitiveplugin_DeSerializeProto(TargetHandingInformationBase_cognitiveplugin& dst, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin *src)
{
    if(src == nullptr)
    {
        return;
    }
    dst = gaeacomm::TargetHandingInformationBase_cognitiveplugin{src->id(),
                                                                 src->bvalid_(),
                                                                 src->handling_agnt_ids_hash_key(),
                                                                 src->targetindex(),
                                                                 src->cognitivepluginname(),
                                                                 src->cognitivepluginreason(),
                                                                 src->cognitiveplugin_type(),
                                                                 };
}

void ConnectionChannels::AgentInfo_SerializeProto(::msg::ProcessTransInfo::msg_AgentInfo *dst, const AgentInfo_item& src)
{
    if(dst == nullptr)
    {
        return;
    }
    SERIALIZE(agntid_);
    SERIALIZE(datatype);
    SERIALIZE(datakey);
    SERIALIZE(datacontent);
}
void ConnectionChannels::AgentLocation_SerializeProto(::msg::ProcessTransInfo::msg_AgentLocation *dst, const AgentLocation_item& src)
{
    if(dst == nullptr)
    {
        return;
    }
    SERIALIZE(agntid_);
    SERIALIZE(rt_target_lon_);
    SERIALIZE(rt_target_lat_);
    SERIALIZE(rt_target_hgt_);
    SERIALIZE(rt_target_ref_);
    SERIALIZE(rt_target_sim_timestamp);
    SERIALIZE(speed);
    SERIALIZE(roll);
    SERIALIZE(pitch);
    SERIALIZE(azimuth);
    SERIALIZE(blocationvalid_);
}

void ConnectionChannels::deal_sync_data_return_callback(const COMM_CHANNEL_INFO &channelinfo, const std::string &pdata)
{
    QString val = QString::fromStdString(pdata);
    QJsonObject jsonobj = aos::AosKernelCommon::string_to_json_object(val);
    auto src = jsonobj.value("src").toString();
    auto syncindex = jsonobj.value("index").toInt();
    if(channelinfo.m_topic == SettingsConfig::getInstance().getTopicChannelFormat(std::string(ECAL_CHANNEL_UPDATETARGETHANDING_FOLLOWAGENT_STR)+"_subscribe"))
    {
        QWriteLocker locker(&m_updatetargethanding_followagent_sync_status_mutex);
        auto itor = m_updatetargethanding_followagent_sync_status.find(src);
        if(itor == m_updatetargethanding_followagent_sync_status.end())
        {
            m_updatetargethanding_followagent_sync_status.insert(std::make_pair(std::move(src),std::move(syncindex)));
        }
        else
        {
            itor->second = std::move(syncindex);
        }
    }
    else if(channelinfo.m_topic == SettingsConfig::getInstance().getTopicChannelFormat(std::string(ECAL_CHANNEL_UPDATETARGETHANDING_COGNITIVEPLUGIN_STR)+"_subscribe"))
    {
        QWriteLocker locker(&m_updatetargethanding_cognitiveplugin_sync_mutex);
        auto itor = m_updatetargethanding_cognitiveplugin_sync_status.find(src);
        if(itor == m_updatetargethanding_cognitiveplugin_sync_status.end())
        {
            m_updatetargethanding_cognitiveplugin_sync_status.insert(std::make_pair(std::move(src),std::move(syncindex)));
        }
        else
        {
            itor->second = std::move(syncindex);
        }
    }
    else if(channelinfo.m_topic == SettingsConfig::getInstance().getTopicChannelFormat(std::string(ECAL_CHANNEL_UPDATEAGENT_CONTENT_STR)+"_subscribe"))
    {
        QWriteLocker locker(&m_agent_content_status_mutex);
        auto itor = m_agent_content_sync_status.find(src);
        if(itor == m_agent_content_sync_status.end())
        {
            m_agent_content_sync_status.insert(std::make_pair(std::move(src),std::move(syncindex)));
        }
        else
        {
            itor->second = std::move(syncindex);
        }
    }

}

void ConnectionChannels::reset_agent_infos()
{
#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<UINT64, agentinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, agentinfo>*>(m_agent_instance_infos_ptr);
    if(pdst)
    {
        for (tbb::concurrent_hash_map<UINT64, agentinfo>::iterator it = pdst->begin(); it != pdst->end(); ++it)
        {
            tbb::concurrent_hash_map<UINT64, agentinfo>::accessor accessor;
            if(pdst->find(accessor, it->first))
            {
                gaeacomm::agentinfo &_targethandinghandleinfo = accessor->second;
                _targethandinghandleinfo.modsig_infos.clear();
                _targethandinghandleinfo.modsig_field_infos.clear();
            }
        }
    }
#else
    QWriteLocker locker(&m_agent_instance_infos_mutex);

    auto _targethanding_infos_itor = m_agent_instance_infos.begin();
    while(_targethanding_infos_itor != m_agent_instance_infos.end())
    {
        gaeacomm::agentinfo &_targethandinghandleinfo = _targethanding_infos_itor->second;
        _targethandinghandleinfo.modsig_infos.clear();
        _targethandinghandleinfo.modsig_field_infos.clear();

        _targethanding_infos_itor++;
    }
#endif
}

void ConnectionChannels::publish_proto_array_channel(const UINT64 &_channelmask, bool bClear)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    if(_channelmask& E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_PUBLISH)
    {
        bool bSend = false;
        ::msg::ProcessTransInfo::msg_SensingConnection_array _dst;
        {
            QWriteLocker _array_mutex_locker(&m_sensingConnections_array_mutex);
            if(!m_sensingConnections_array.empty())
            {
                auto itor = m_sensingConnections_array.cbegin();
                while(itor != m_sensingConnections_array.cend())
                {
                    ::msg::ProcessTransInfo::msg_SensingConnection msg;
                    SensingConnectionSerializeProto(&msg, itor->second);
                    *_dst.add_array_elements() = msg;
                    bSend = true;
                    itor++;
                }
                m_sensingConnections_array.clear();
            }
        }
        if(bSend)
        {
            publish_proto_data_array(E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_PUBLISH, _dst);
        }
    }
    if(_channelmask&  E_TRANS_MSG_TYPE_UPDATETARGETINFO_PUBLISH)
    {
        bool bSend = false;
        ::msg::ProcessTransInfo::msg_TargetInformationBase_array _dst;
        {
            QWriteLocker _array_mutex_locker(&m_targetInformationBases_array_mutex);
            if(!m_targetInformationBases_array.empty())
            {
                auto itor = m_targetInformationBases_array.cbegin();
                while(itor != m_targetInformationBases_array.cend())
                {
                    ::msg::ProcessTransInfo::msg_TargetInformationBase msg;
                    TargetInformationBase_exSerializeProto(&msg, itor->second);
                    *_dst.add_array_elements() = msg;
                    bSend = true;
                    itor++;
                }
                m_targetInformationBases_array.clear();
            }
        }
        if(bSend)
        {
            publish_proto_data_array(E_TRANS_MSG_TYPE_UPDATETARGETINFO_PUBLISH, _dst);
            stdutils::OriDateTime::sleep(1);
        }
    }
    if(_channelmask& E_TRANS_MSG_TYPE_UPDATEEDGE_PUBLISH)
    {
        bool bSend = false;
        ::msg::ProcessTransInfo::msg_EdgeInformation_array _dst;
        {
            QWriteLocker _array_mutex_locker(&m_edgeInformations_array_mutex);
            if(!m_edgeInformations_array.empty())
            {
                auto itor = m_edgeInformations_array.cbegin();
                while(itor != m_edgeInformations_array.cend())
                {
                    ::msg::ProcessTransInfo::msg_EdgeInformation msg;
                  EdgeInformationSerializeProto(&msg, itor->second);
                    *_dst.add_array_elements() = msg;
                    bSend = true;
                    itor++;
                }
                m_edgeInformations_array.clear();
            }
        }
        if(bSend)
        {
            publish_proto_data_array(E_TRANS_MSG_TYPE_UPDATEEDGE_PUBLISH, _dst);
            stdutils::OriDateTime::sleep(1);
        }
    }
    if(_channelmask& E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_PUBLISH)
    {
        bool bSend = false;
        ::msg::ProcessTransInfo::msg_TargetHandingInformation_content_array _dst;
        {
            QWriteLocker _array_mutex_locker(&m_targetHandingInformation_contents_array_mutex);

            if(!m_targetHandingInformation_contents_array.empty())
            {
                auto itor = m_targetHandingInformation_contents_array.cbegin();
                while(itor != m_targetHandingInformation_contents_array.cend())
                {
                    ::msg::ProcessTransInfo::msg_TargetHandingInformation_content msg;
                    TargetHandingInformationBase_content_SerializeProto(&msg, itor->second);
                    *_dst.add_array_elements() = msg;
                    bSend = true;
                    itor++;
                }
                m_targetHandingInformation_contents_array.clear();
            }
        }
        if(bSend)
        {
            publish_proto_data_array(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_PUBLISH, _dst);
            stdutils::OriDateTime::sleep(1);
        }
    }
    if(_channelmask& E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH)
    {
        bool bSend = false;
        ::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus_array _dst;
        {
            QWriteLocker _array_mutex_locker(&m_targetHandingInformation_threatstatuss_array_mutex);

            if(!m_targetHandingInformation_threatstatuss_array.empty())
            {
                auto itor = m_targetHandingInformation_threatstatuss_array.cbegin();
                while(itor != m_targetHandingInformation_threatstatuss_array.cend())
                {
                    ::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus msg;
                     TargetHandingInformationBase_threatstatus_SerializeProto(&msg, itor->second);
                    *_dst.add_array_elements() = msg;
                    bSend = true;
                    itor++;
                }
                m_targetHandingInformation_threatstatuss_array.clear();
            }
        }
        if(bSend)
        {
            publish_proto_data_array(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH, _dst);
            stdutils::OriDateTime::sleep(1);
        }
    }
    if(_channelmask& E_TRANS_MSG_TYPE_UPDATETARGETHANDING_AGENTDECT_PUBLISH)
    {
        bool bSend = false;
        ::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct_array _dst;
        {
            QWriteLocker _array_mutex_locker(&m_targetHandingInformation_agentdetcts_array_mutex);

            if(!m_targetHandingInformation_agentdetcts_array.empty())
            {
                auto itor = m_targetHandingInformation_agentdetcts_array.cbegin();
                while(itor != m_targetHandingInformation_agentdetcts_array.cend())
                {
                    ::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct msg;
                    TargetHandingInformationBase_agentdetect_SerializeProto(&msg, itor->second);
                    *_dst.add_array_elements() = msg;
                    bSend = true;
                    itor++;
                }
                m_targetHandingInformation_agentdetcts_array.clear();
            }
        }
        if(bSend)
        {
            publish_proto_data_array(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_AGENTDECT_PUBLISH, _dst);
            stdutils::OriDateTime::sleep(1);
        }
    }
    if(_channelmask& E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_PUBLISH)
    {
        publish_sync_data(this,ECAL_CHANNEL_UPDATETARGETHANDING_FOLLOWAGENT_STR, E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_PUBLISH, *m_targetHandingInformation_followagents_array, m_targetHandingInformation_followagents_array_mutex, bClear);
    }
    if(_channelmask&  E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_PUBLISH)
    {
        publish_sync_data(this,ECAL_CHANNEL_UPDATETARGETHANDING_COGNITIVEPLUGIN_STR, E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_PUBLISH, *m_targetHandingInformation_cognitiveplugins_array, m_targetHandingInformation_cognitiveplugins_array_mutex, bClear);
    }
    if(_channelmask& E_TRANS_MSG_TYPE_UPDATEAGENTINFO_PUBLISH)
    {
        publish_sync_data(this,ECAL_CHANNEL_UPDATEAGENT_CONTENT_STR, E_TRANS_MSG_TYPE_UPDATEAGENTINFO_PUBLISH, *m_agentInfo_array, m_agentInfo_array_mutex, bClear);
    }
    if(_channelmask&  E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_PUBLISH)
    {
        bool bSend = false;
        ::msg::ProcessTransInfo::msg_AgentLocation_array _dst;
        {
            QWriteLocker _array_mutex_locker(&m_agentLocations_array_mutex);

            if(!m_agentLocations_array.empty())
            {
                auto itor = m_agentLocations_array.cbegin();
                while(itor != m_agentLocations_array.cend())
                {
                    ::msg::ProcessTransInfo::msg_AgentLocation msg;
                    AgentLocation_SerializeProto(&msg, itor->second);
                    *_dst.add_array_elements() = msg;
                    bSend = true;
                    itor++;
                }
                m_agentLocations_array.clear();
            }
        }
        if(bSend)
        {
            publish_proto_data_array(E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_PUBLISH, _dst);
        }
    }
}

void ConnectionChannels::reset_proto_array_channel(const UINT64 &_channelmask)
{
    if(_channelmask&  E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_PUBLISH)
    {
        QWriteLocker _array_mutex_locker(&m_sensingConnections_array_mutex);
        m_sensingConnections_array.clear();
    }
    if(_channelmask&   E_TRANS_MSG_TYPE_UPDATETARGETINFO_PUBLISH)
    {
        QWriteLocker _array_mutex_locker(&m_targetInformationBases_array_mutex);
        m_targetInformationBases_array.clear();
    }
    if(_channelmask&  E_TRANS_MSG_TYPE_UPDATEEDGE_PUBLISH)
    {
        QWriteLocker _array_mutex_locker(&m_edgeInformations_array_mutex);
        m_edgeInformations_array.clear();
    }
    if(_channelmask&  E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_PUBLISH)
    {
        QWriteLocker _array_mutex_locker(&m_targetHandingInformation_contents_array_mutex);
        m_targetHandingInformation_contents_array.clear();
    }
    if(_channelmask&  E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH)
    {
        QWriteLocker _array_mutex_locker(&m_targetHandingInformation_threatstatuss_array_mutex);
        m_targetHandingInformation_threatstatuss_array.clear();
    }
    if(_channelmask&  E_TRANS_MSG_TYPE_UPDATETARGETHANDING_AGENTDECT_PUBLISH)
    {
        QWriteLocker _array_mutex_locker(&m_targetHandingInformation_agentdetcts_array_mutex);
        m_targetHandingInformation_agentdetcts_array.clear();
    }
    if(_channelmask&  E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_PUBLISH)
    {
        clear_array_elements(*m_targetHandingInformation_followagents_array, m_targetHandingInformation_followagents_array_mutex);
    }
    if(_channelmask&  E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_PUBLISH)
    {
        clear_array_elements(*m_targetHandingInformation_cognitiveplugins_array, m_targetHandingInformation_cognitiveplugins_array_mutex);
    }
    if(_channelmask&  E_TRANS_MSG_TYPE_UPDATEAGENTINFO_PUBLISH)
    {
        clear_array_elements(*m_agentInfo_array, m_agentInfo_array_mutex);
    }
    if(_channelmask&  E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_PUBLISH)
    {
        QWriteLocker _array_mutex_locker(&m_agentLocations_array_mutex);
        m_agentLocations_array.clear();
    }
}


ConnectionChannels::ConnectionChannels(QObject *parent)
    : QObject(nullptr),
    m_channelmask(0)
{
#ifdef USING_CONCURRENT_HASH_MAP_EX
    m_target_infos_ptr = new tbb::concurrent_hash_map<TARGET_KEY, gaeacomm::TargetInformationBase_ex>();
    m_target_infos_targetindex_bid_iffcode_ptr = new tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>();
    m_target_infos_bid_iffcode_ptr = new tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>();
    m_target_infos_targetindex_modsig_ptr = new tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>();
    m_target_infos_targetindex_ptr = new tbb::concurrent_hash_map<UINT64, std::set<gaeacomm::TargetInformationBase_ex*>>();
    m_target_infos_modsig_ptr = new tbb::concurrent_hash_map<UINT64, std::set<gaeacomm::TargetInformationBase_ex*>>();

    m_edge_infos_ptr = new tbb::concurrent_hash_map<EDGE_KEY, gaeacomm::EdgeInformation>();

    m_sensingconnections_ptr = new tbb::concurrent_hash_map<UINT64, MODSIG_AGENTA_SENSINGCONNCTIONS>();
    m_targethanding_infos_ptr = new tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>();
    m_agent_instance_infos_ptr = new tbb::concurrent_hash_map<UINT64, agentinfo>();
    m_agent_instance_locationinfos_ptr = new tbb::concurrent_hash_map<UINT64, LocationInformationBase>();
    m_iffcode_fusion_id_ptr = new tbb::concurrent_hash_map<std::string, iffcodeinfo>();
    m_fusion_id_iffcode_ptr = new tbb::concurrent_hash_map<UINT64, std::string>();
    m_agentdetect_targethandings_ptr = new tbb::concurrent_hash_map<TARGET_KEY, std::unordered_map<TARGETHANDING_KEY, bool>>();
#endif

    m_targetHandingInformation_followagents_array = new ::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent_array();
    m_targetHandingInformation_cognitiveplugins_array = new ::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin_array();
    m_agentInfo_array = new ::msg::ProcessTransInfo::msg_AgentInfo_array();

    resetdb();
}

void ConnectionChannels::set_targetinfo_remove_callback(ConnectionChannels::targetinfo_remove_callback callback)
{
    QWriteLocker locker(&m_targetinfo_remove_callback_mutex);
    m_targetinfo_remove_callback = std::move(callback);
}

ConnectionChannels::~ConnectionChannels()
{

#ifdef USING_CONCURRENT_HASH_MAP_EX
    {
        tbb::concurrent_hash_map<TARGET_KEY, gaeacomm::TargetInformationBase_ex>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, gaeacomm::TargetInformationBase_ex>*>(m_target_infos_ptr);
        if(pdst)
        {
            delete pdst;
        }
    }

    {
        tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>*>(m_target_infos_targetindex_bid_iffcode_ptr);
        if(pdst)
        {
            delete pdst;
        }
    }


    {
        tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>*>(m_target_infos_bid_iffcode_ptr);
        if(pdst)
        {
            delete pdst;
        }
    }

    {
        tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>*>(m_target_infos_targetindex_modsig_ptr);
        if(pdst)
        {
            delete pdst;
        }
    }

    {
        tbb::concurrent_hash_map<UINT64, std::set<gaeacomm::TargetInformationBase_ex*>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, std::set<gaeacomm::TargetInformationBase_ex*>>*>(m_target_infos_targetindex_ptr);
        if(pdst)
        {
            delete pdst;
        }
    }

    {
        tbb::concurrent_hash_map<UINT64, std::set<gaeacomm::TargetInformationBase_ex*>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, std::set<gaeacomm::TargetInformationBase_ex*>>*>(m_target_infos_modsig_ptr);
        if(pdst)
        {
            delete pdst;
        }
    }

    {
        tbb::concurrent_hash_map<EDGE_KEY, gaeacomm::EdgeInformation>* pdst = reinterpret_cast<tbb::concurrent_hash_map<EDGE_KEY, gaeacomm::EdgeInformation>*>(m_edge_infos_ptr);
        if(pdst)
        {
            delete pdst;
        }
    }

    {
        tbb::concurrent_hash_map<UINT64, MODSIG_AGENTA_SENSINGCONNCTIONS>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, MODSIG_AGENTA_SENSINGCONNCTIONS>*>(m_sensingconnections_ptr);
        if(pdst)
        {
            delete pdst;
        }
    }

    {
        tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>*>(m_targethanding_infos_ptr);
        if(pdst)
        {
            delete pdst;
        }
    }

    {
        tbb::concurrent_hash_map<UINT64, agentinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, agentinfo>*>(m_agent_instance_infos_ptr);
        if(pdst)
        {
            delete pdst;
        }
    }

    {
        tbb::concurrent_hash_map<UINT64, LocationInformationBase>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, LocationInformationBase>*>(m_agent_instance_locationinfos_ptr);
        if(pdst)
        {
            delete pdst;
        }
    }

    {
        tbb::concurrent_hash_map<std::string, iffcodeinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<std::string, iffcodeinfo>*>(m_iffcode_fusion_id_ptr);
        if(pdst)
        {
            delete pdst;
        }
    }

    {
        tbb::concurrent_hash_map<UINT64, std::string>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, std::string>*>(m_fusion_id_iffcode_ptr);
        if(pdst)
        {
            delete pdst;
        }
    }

    {
        tbb::concurrent_hash_map<TARGET_KEY, std::unordered_map<TARGETHANDING_KEY, bool>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, std::unordered_map<TARGETHANDING_KEY, bool>>*>(m_agentdetect_targethandings_ptr);
        if(pdst)
        {
            delete pdst;
        }
    }

#endif
    if(m_targetHandingInformation_followagents_array)
    {
        delete m_targetHandingInformation_followagents_array;
    }

    if(m_targetHandingInformation_cognitiveplugins_array)
    {
        delete m_targetHandingInformation_cognitiveplugins_array;
    }

    if(m_agentInfo_array)
    {
        delete m_agentInfo_array;
    }

    auto _info_sync_channels_itor = m_info_sync_channels.begin();
    while(_info_sync_channels_itor != m_info_sync_channels.end())
    {
        gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(_info_sync_channels_itor->second);
        _info_sync_channels_itor++;
    }

    auto _info_sync_return_channels_itor = m_info_sync_return_channels.begin();
    while(_info_sync_return_channels_itor != m_info_sync_return_channels.end())
    {
        gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(_info_sync_return_channels_itor->second);
        _info_sync_return_channels_itor++;
    }

}




void ConnectionChannels::initTransChannel(const UINT64 &channelmask_)
{
    auto isAllocChannel=[&](const E_TRANS_MSG_TYPE & _E_TRANS_MSG_TYPE)->bool
    {
        if(!(m_channelmask & _E_TRANS_MSG_TYPE) && (channelmask_ & _E_TRANS_MSG_TYPE))
        {
            return true;
        }
        return false;
    };
#ifdef USING_ECAL_SUB_WITH_ECAL_PUB

    if(channelmask_&E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_PUBLISH)
    {
        m_channelmask |= E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_SUBSCRIBE;
    }

    if(channelmask_&E_TRANS_MSG_TYPE_UPDATETARGETINFO_PUBLISH)
    {
        m_channelmask |= E_TRANS_MSG_TYPE_UPDATETARGETINFO_SUBSCRIBE;
    }

    if(channelmask_&E_TRANS_MSG_TYPE_UPDATEEDGE_PUBLISH)
    {
        m_channelmask |= E_TRANS_MSG_TYPE_UPDATEEDGE_SUBSCRIBE;
    }

    if(channelmask_&E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_PUBLISH)
    {
        m_channelmask |= E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_SUBSCRIBE;
    }

    if(channelmask_&E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH)
    {
        m_channelmask |= E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_SUBSCRIBE;
    }

    if(channelmask_&E_TRANS_MSG_TYPE_UPDATETARGETHANDING_AGENTDECT_PUBLISH)
    {
        m_channelmask |= E_TRANS_MSG_TYPE_UPDATETARGETHANDING_AGENTDECT_SUBSCRIBE;
    }

    if(channelmask_&E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_PUBLISH)
    {
        m_channelmask |= E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_SUBSCRIBE;
    }

    if(channelmask_&E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_PUBLISH)
    {
        m_channelmask |= E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_SUBSCRIBE;
    }
#endif
#ifdef USING_PROTO_ARRAY

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_PUBLISH))
    {
        this->appendProtoPublishChannel<::msg::ProcessTransInfo::msg_SensingConnection_array>(E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_PUBLISH,
                                                                                              SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATESENSINGGRAPH_STR).c_str());
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_SUBSCRIBE))
    {
        this->appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_SensingConnection_array>(E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_SUBSCRIBE,
                                                                                                SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATESENSINGGRAPH_STR).c_str(),
                                                                                          std::bind(&gaeacomm::ConnectionChannels::subscribe_updateSensingGraph_Array_callback,
                                                                                                    this,
                                                                                                    std::placeholders::_1,
                                                                                                    std::placeholders::_2));
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATETARGETINFO_PUBLISH))
    {
        this->appendProtoPublishChannel<::msg::ProcessTransInfo::msg_TargetInformationBase_array>(E_TRANS_MSG_TYPE_UPDATETARGETINFO_PUBLISH,
                                                                                                  SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETINFO_STR).c_str());
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATETARGETINFO_SUBSCRIBE))
    {
        this->appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetInformationBase_array>(E_TRANS_MSG_TYPE_UPDATETARGETINFO_SUBSCRIBE,
                                                                                                    SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETINFO_STR).c_str(),
                                                                                              std::bind(&gaeacomm::ConnectionChannels::subscribe_updateTargetInfoList_Array_callback,
                                                                                                        this,
                                                                                                        std::placeholders::_1,
                                                                                                        std::placeholders::_2));
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATEEDGE_PUBLISH))
    {
        this->appendProtoPublishChannel<::msg::ProcessTransInfo::msg_EdgeInformation_array>(E_TRANS_MSG_TYPE_UPDATEEDGE_PUBLISH,
                                                                                            SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATEEDGE_STR).c_str());
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATEEDGE_SUBSCRIBE))
    {
        this->appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_EdgeInformation_array>(E_TRANS_MSG_TYPE_UPDATEEDGE_SUBSCRIBE,
                                                                                              SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATEEDGE_STR).c_str(),
                                                                                        std::bind(&gaeacomm::ConnectionChannels::subscribe_updateEdgeInfoList_Array_callback,
                                                                                                  this,
                                                                                                  std::placeholders::_1,
                                                                                                  std::placeholders::_2));
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_PUBLISH))
    {
        this->appendProtoPublishChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_content_array>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_PUBLISH,
                                                                                                             SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_CONTENT_STR).c_str());
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_SUBSCRIBE))
    {
        this->appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_content_array>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_SUBSCRIBE,
                                                                                                               SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_CONTENT_STR).c_str(),
                                                                                                         std::bind(&gaeacomm::ConnectionChannels::subscribe_TargetHandingInformation_content_Array_callback,
                                                                                                                   this,
                                                                                                                   std::placeholders::_1,
                                                                                                                   std::placeholders::_2));
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH))
    {
        this->appendProtoPublishChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus_array>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH,
                                                                                                                  SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_THREATSTATUS_STR).c_str());
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_SUBSCRIBE))
    {
        this->appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus_array>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_SUBSCRIBE,
                                                                                                                    SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_THREATSTATUS_STR).c_str(),
                                                                                                              std::bind(&gaeacomm::ConnectionChannels::subscribe_TargetHandingInformation_threatstatus_Array_callback,
                                                                                                                        this,
                                                                                                                        std::placeholders::_1,
                                                                                                                        std::placeholders::_2));
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_AGENTDECT_PUBLISH))
    {
        this->appendProtoPublishChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct_array>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_AGENTDECT_PUBLISH,
                                                                                                                SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_AGENTDECT_STR).c_str());
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_AGENTDECT_SUBSCRIBE))
    {
        this->appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct_array>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_AGENTDECT_SUBSCRIBE,
                                                                                                                  SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_AGENTDECT_STR).c_str(),
                                                                                                            std::bind(&gaeacomm::ConnectionChannels::subscribe_TargetHandingInformation_agentdetect_Array_callback,
                                                                                                                      this,
                                                                                                                      std::placeholders::_1,
                                                                                                                      std::placeholders::_2));
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_PUBLISH))
    {
        init_publish_sync_pack_index_to_return(ECAL_CHANNEL_UPDATETARGETHANDING_FOLLOWAGENT_STR, *m_targetHandingInformation_followagents_array);
        if(QCoreApplication::applicationName() == "gaeactor-hub-manager")
        {
            m_updatetargethanding_followagent_sync_status.insert(std::make_pair("gaeactor-hub_subscribe",0));
        }
        else if(QCoreApplication::applicationName() == "gaeactor-hub")
        {
            m_updatetargethanding_followagent_sync_status.insert(std::make_pair("gaeactor-hub-manager_subscribe",0));
        }
        this->appendProtoPublishChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent_array>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_PUBLISH,
                                                                                                                 SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_FOLLOWAGENT_STR).c_str());
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_SUBSCRIBE))
    {
        update_subscribe_sync_pack_index_to_src(ECAL_CHANNEL_UPDATETARGETHANDING_FOLLOWAGENT_STR, m_targetHandingInformation_followagents_array_sync_pack_index, 0);
        this->appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent_array>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_SUBSCRIBE,
                                                                                                                   SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_FOLLOWAGENT_STR).c_str(),
                                                                                                             std::bind(&gaeacomm::ConnectionChannels::subscribe_TargetHandingInformation_followagent_Array_callback,
                                                                                                                       this,
                                                                                                                       std::placeholders::_1,
                                                                                                                       std::placeholders::_2));
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_PUBLISH))
    {
        init_publish_sync_pack_index_to_return(ECAL_CHANNEL_UPDATETARGETHANDING_COGNITIVEPLUGIN_STR, *m_targetHandingInformation_cognitiveplugins_array);
        m_updatetargethanding_cognitiveplugin_sync_status.insert(std::make_pair("gaeactor-hub-manager_subscribe",0));
        this->appendProtoPublishChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin_array>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_PUBLISH,
                                                                                                                     SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_COGNITIVEPLUGIN_STR).c_str());
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_SUBSCRIBE))
    {
        update_subscribe_sync_pack_index_to_src(ECAL_CHANNEL_UPDATETARGETHANDING_COGNITIVEPLUGIN_STR, m_targetHandingInformation_cognitiveplugins_array_sync_pack_index, 0);
        this->appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin_array>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_SUBSCRIBE,
                                                                                                                       SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_COGNITIVEPLUGIN_STR).c_str(),
                                                                                                                 std::bind(&gaeacomm::ConnectionChannels::subscribe_TargetHandingInformation_cognitiveplugin_Array_callback,
                                                                                                                           this,
                                                                                                                           std::placeholders::_1,
                                                                                                                           std::placeholders::_2));
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATEAGENTINFO_PUBLISH))
    {
        init_publish_sync_pack_index_to_return(ECAL_CHANNEL_UPDATEAGENT_CONTENT_STR, *m_agentInfo_array);
        m_agent_content_sync_status.insert(std::make_pair("gaeactor-hub-manager_subscribe",0));
        m_agent_content_sync_status.insert(std::make_pair("SensorClusterService_subscribe",0));
        m_agent_content_sync_status.insert(std::make_pair("CommPhysicsLayerService_subscribe",0));
        this->appendProtoPublishChannel<::msg::ProcessTransInfo::msg_AgentInfo_array>(E_TRANS_MSG_TYPE_UPDATEAGENTINFO_PUBLISH,
                                                                                      SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATEAGENT_CONTENT_STR).c_str());
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATEAGENTINFO_SUBSCRIBE))
    {
        update_subscribe_sync_pack_index_to_src(ECAL_CHANNEL_UPDATEAGENT_CONTENT_STR, m_agentInfo_array_sync_pack_index, 0);

        this->appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_AgentInfo_array>(E_TRANS_MSG_TYPE_UPDATEAGENTINFO_SUBSCRIBE,
                                                                                        SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATEAGENT_CONTENT_STR).c_str(),
                                                                                  std::bind(&gaeacomm::ConnectionChannels::subscribe_Agent_content_Array_callback,
                                                                                            this,
                                                                                            std::placeholders::_1,
                                                                                            std::placeholders::_2));
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_PUBLISH))
    {
        this->appendProtoPublishChannel<::msg::ProcessTransInfo::msg_AgentLocation_array>(E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_PUBLISH,
                                                                                          SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATEAGENT_LOCATION_STR).c_str());
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_SUBSCRIBE))
    {
        this->appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_AgentLocation_array>(E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_SUBSCRIBE,
                                                                                            SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATEAGENT_LOCATION_STR).c_str(),
                                                                                      std::bind(&gaeacomm::ConnectionChannels::subscribe_Agent_location_Array_callback,
                                                                                                this,
                                                                                                std::placeholders::_1,
                                                                                                std::placeholders::_2));
    }
#else

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_PUBLISH))
    {
        this->appendProtoPublishChannel<::msg::ProcessTransInfo::msg_SensingConnection>(E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_PUBLISH,
                                                                                        SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATESENSINGGRAPH_STR).c_str());
        //        this->appendStructPublishChannel<gaeacomm::SensingConnection>(E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_PUBLISH,SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATESENSINGGRAPH_STR).c_str());
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_SUBSCRIBE))
    {
        this->appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_SensingConnection>(E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_SUBSCRIBE,
                                                                                          SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATESENSINGGRAPH_STR).c_str(),
                                                                                          std::bind(&gaeacomm::ConnectionChannels::subscribe_updateSensingGraph_callback,
                                                                                                    this,
                                                                                                    std::placeholders::_1,
                                                                                                    std::placeholders::_2));
        //        this->appendStructSubscribeChannel<gaeacomm::SensingConnection>(E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_SUBSCRIBE,
        //                                                                                  SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATESENSINGGRAPH_STR).c_str(),
        //                                                                        std::bind(&gaeacomm::ConnectionChannels::subscribe_updateSensingGraph_callback,
        //                                                                                  this,
        //                                                                                  std::placeholders::_1,
        //                                                                                  std::placeholders::_2));
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATETARGETINFO_PUBLISH))
    {
        this->appendProtoPublishChannel<::msg::ProcessTransInfo::msg_TargetInformationBase>(E_TRANS_MSG_TYPE_UPDATETARGETINFO_PUBLISH,
                                                                                            SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETINFO_STR).c_str());
        //        this->appendStructPublishChannel<gaeacomm::TargetInformationBase_ex>(E_TRANS_MSG_TYPE_UPDATETARGETINFO_PUBLISH,
        //                                                                              SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETINFO_STR).c_str());
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATETARGETINFO_SUBSCRIBE))
    {
        this->appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetInformationBase>(E_TRANS_MSG_TYPE_UPDATETARGETINFO_SUBSCRIBE,
                                                                                              SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETINFO_STR).c_str(),
                                                                                              std::bind(&gaeacomm::ConnectionChannels::subscribe_updateTargetInfoList_callback,
                                                                                                        this,
                                                                                                        std::placeholders::_1,
                                                                                                        std::placeholders::_2));
        //        this->appendStructSubscribeChannel<gaeacomm::TargetInformationBase_ex>(E_TRANS_MSG_TYPE_UPDATETARGETINFO_SUBSCRIBE,
        //                                                                               SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETINFO_STR).c_str(),
        //                                                                               std::bind(&gaeacomm::ConnectionChannels::subscribe_updateTargetInfoList_callback,
        //                                                                                         this,
        //                                                                                         std::placeholders::_1,
        //                                                                                         std::placeholders::_2));
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATEEDGE_PUBLISH))
    {
        this->appendProtoPublishChannel<::msg::ProcessTransInfo::msg_EdgeInformation>(E_TRANS_MSG_TYPE_UPDATEEDGE_PUBLISH,
                                                                                      SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATEEDGE_STR).c_str());
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATEEDGE_SUBSCRIBE))
    {
        this->appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_EdgeInformation>(E_TRANS_MSG_TYPE_UPDATEEDGE_SUBSCRIBE,
                                                                                        SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATEEDGE_STR).c_str(),
                                                                                        std::bind(&gaeacomm::ConnectionChannels::subscribe_updateEdgeInfoList_callback,
                                                                                                  this,
                                                                                                  std::placeholders::_1,
                                                                                                  std::placeholders::_2));
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_PUBLISH))
    {
        this->appendProtoPublishChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_content>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_PUBLISH,
                                                                                                       SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_CONTENT_STR).c_str());
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_SUBSCRIBE))
    {
        this->appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_content>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_SUBSCRIBE,
                                                                                                         SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_CONTENT_STR).c_str(),
                                                                                                         std::bind(&gaeacomm::ConnectionChannels::subscribe_TargetHandingInformation_content_callback,
                                                                                                                   this,
                                                                                                                   std::placeholders::_1,
                                                                                                                   std::placeholders::_2));
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH))
    {
        this->appendProtoPublishChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH,
                                                                                                            SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_THREATSTATUS_STR).c_str());
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_SUBSCRIBE))
    {
        this->appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_SUBSCRIBE,
                                                                                                              SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_THREATSTATUS_STR).c_str(),
                                                                                                              std::bind(&gaeacomm::ConnectionChannels::subscribe_TargetHandingInformation_threatstatus_callback,
                                                                                                                        this,
                                                                                                                        std::placeholders::_1,
                                                                                                                        std::placeholders::_2));
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_AGENTDECT_PUBLISH))
    {
        this->appendProtoPublishChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_AGENTDECT_PUBLISH,
                                                                                                          SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_AGENTDECT_STR).c_str());
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_AGENTDECT_SUBSCRIBE))
    {
        this->appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_AGENTDECT_SUBSCRIBE,
                                                                                                            SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_AGENTDECT_STR).c_str(),
                                                                                                            std::bind(&gaeacomm::ConnectionChannels::subscribe_TargetHandingInformation_agentdetect_callback,
                                                                                                                      this,
                                                                                                                      std::placeholders::_1,
                                                                                                                      std::placeholders::_2));
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_PUBLISH))
    {
        this->appendProtoPublishChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_PUBLISH,
                                                                                                           SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_FOLLOWAGENT_STR).c_str());
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_SUBSCRIBE))
    {
        this->appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_SUBSCRIBE,
                                                                                                             SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_FOLLOWAGENT_STR).c_str(),
                                                                                                             std::bind(&gaeacomm::ConnectionChannels::subscribe_TargetHandingInformation_followagent_callback,
                                                                                                                       this,
                                                                                                                       std::placeholders::_1,
                                                                                                                       std::placeholders::_2));
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_PUBLISH))
    {
        this->appendProtoPublishChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_PUBLISH,
                                                                                                               SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_COGNITIVEPLUGIN_STR).c_str());
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_SUBSCRIBE))
    {
        this->appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_SUBSCRIBE,
                                                                                                                 SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_COGNITIVEPLUGIN_STR).c_str(),
                                                                                                                 std::bind(&gaeacomm::ConnectionChannels::subscribe_TargetHandingInformation_cognitiveplugin_callback,
                                                                                                                           this,
                                                                                                                           std::placeholders::_1,
                                                                                                                           std::placeholders::_2));
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATEAGENTINFO_PUBLISH))
    {
        this->appendProtoPublishChannel<::msg::ProcessTransInfo::msg_AgentInfo>(E_TRANS_MSG_TYPE_UPDATEAGENTINFO_PUBLISH,
                                                                                SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATEAGENT_CONTENT_STR).c_str());
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATEAGENTINFO_SUBSCRIBE))
    {
        this->appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_AgentInfo>(E_TRANS_MSG_TYPE_UPDATEAGENTINFO_SUBSCRIBE,
                                                                                  SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATEAGENT_CONTENT_STR).c_str(),
                                                                                  std::bind(&gaeacomm::ConnectionChannels::subscribe_Agent_content_callback,
                                                                                            this,
                                                                                            std::placeholders::_1,
                                                                                            std::placeholders::_2));
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_PUBLISH))
    {
        this->appendProtoPublishChannel<::msg::ProcessTransInfo::msg_AgentLocation>(E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_PUBLISH,
                                                                                    SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATEAGENT_LOCATION_STR).c_str());
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_SUBSCRIBE))
    {
        this->appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_AgentLocation>(E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_SUBSCRIBE,
                                                                                      SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATEAGENT_LOCATION_STR).c_str(),
                                                                                      std::bind(&gaeacomm::ConnectionChannels::subscribe_Agent_location_callback,
                                                                                                this,
                                                                                                std::placeholders::_1,
                                                                                                std::placeholders::_2));
    }
#endif

    if(isAllocChannel(E_TRANS_MSG_TYPE_SIMPARAMS_PUBLISH))
    {
        this->appendProtoPublishChannel<::msg::ProcessTransInfo::msg_SimParams>(E_TRANS_MSG_TYPE_SIMPARAMS_PUBLISH,
                                                                                SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATE_SIMPARAMS_STR).c_str());
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_SIMPARAMS_SUBSCRIBE))
    {
        this->appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_SimParams>(E_TRANS_MSG_TYPE_SIMPARAMS_SUBSCRIBE,
                                                                                  SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATE_SIMPARAMS_STR).c_str(),
                                                                                  std::bind(&gaeacomm::ConnectionChannels::subscribe_Simparams_callback,
                                                                                            this,
                                                                                            std::placeholders::_1,
                                                                                            std::placeholders::_2));
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_IFFCODE_PUBLISH))
    {
        this->appendProtoPublishChannel<::msg::ProcessTransInfo::msg_Iffcode>(E_TRANS_MSG_TYPE_IFFCODE_PUBLISH,
                                                                              SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATE_IFFCODE_STR).c_str());
    }

    if(isAllocChannel(E_TRANS_MSG_TYPE_IFFCODE_SUBSCRIBE))
    {
        this->appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_Iffcode>(E_TRANS_MSG_TYPE_IFFCODE_SUBSCRIBE,
                                                                                SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATE_IFFCODE_STR).c_str(),
                                                                                      std::bind(&gaeacomm::ConnectionChannels::subscribe_Iffcode_callback,
                                                                                                this,
                                                                                                std::placeholders::_1,
                                                                                                std::placeholders::_2));
    }

#if 0
    //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    if(channelmask&E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_PUBLISH_BY_GAEACTOR_HUB_MANAGER))
    {
        std::string chl_topicname = std::string(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_FOLLOWAGENT_STR).c_str())+"_by_gaeactor_hub_manager";
        this->appendProtoPublishChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_PUBLISH_BY_GAEACTOR_HUB_MANAGER,SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_FOLLOWAGENT_STR).c_str());
    }

    if(channelmask&E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_SUBSCRIBE_GAEACTOR_HUB_MANAGER))
    {
        std::string chl_topicname = std::string(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_FOLLOWAGENT_STR).c_str())+"_by_gaeactor_hub_manager";
        this->appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_SUBSCRIBE_GAEACTOR_HUB_MANAGER,SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_FOLLOWAGENT_STR).c_str(),
                                                                                                             std::bind(&gaeacomm::ConnectionChannels::subscribe_TargetHandingInformation_followagent_callback,
                                                                                                                       this,
                                                                                                                       std::placeholders::_1,
                                                                                                                       std::placeholders::_2));
    }


    if(channelmask&E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_PUBLISH_BY_GAEACTOR_HUB))
    {
        std::string chl_topicname = std::string(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_FOLLOWAGENT_STR).c_str())+"_by_gaeactor_hub";
        this->appendProtoPublishChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_PUBLISH_BY_GAEACTOR_HUB,chl_topicname.c_str());
    }

    if(channelmask&E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_SUBSCRIBE_BY_GAEACTOR_HUB))
    {
        std::string chl_topicname = std::string(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_FOLLOWAGENT_STR).c_str())+"_by_gaeactor_hub";
        this->appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_SUBSCRIBE_BY_GAEACTOR_HUB,chl_topicname.c_str(),
                                                                                                             std::bind(&gaeacomm::ConnectionChannels::subscribe_TargetHandingInformation_followagent_callback,
                                                                                                                       this,
                                                                                                                       std::placeholders::_1,
                                                                                                                       std::placeholders::_2));
    }

    //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    if(channelmask&E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH_BY_SENSORSERVICE))
    {
        std::string chl_topicname = std::string(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_THREATSTATUS_STR).c_str())+"_by_sensorservice";
        this->appendProtoPublishChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH_BY_SENSORSERVICE,chl_topicname.c_str());
    }

    if(channelmask&E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_SUBSCRIBE_BY_SENSORSERVICE))
    {
        std::string chl_topicname = std::string(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_THREATSTATUS_STR).c_str())+"_by_sensorservice";
        this->appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_SUBSCRIBE_BY_SENSORSERVICE,chl_topicname.c_str(),
                                                                                                              std::bind(&gaeacomm::ConnectionChannels::subscribe_TargetHandingInformation_threatstatus_callback,
                                                                                                                        this,
                                                                                                                        std::placeholders::_1,
                                                                                                                        std::placeholders::_2));
    }

    if(channelmask&E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH_BY_GAEACTOR_HUB))
    {
        std::string chl_topicname = std::string(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_THREATSTATUS_STR).c_str())+"_by_gaeactor_hub";
        this->appendProtoPublishChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH_BY_GAEACTOR_HUB,chl_topicname.c_str());
    }

    if(channelmask&E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_SUBSCRIBE_BY_GAEACTOR_HUB))
    {
        std::string chl_topicname = std::string(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_THREATSTATUS_STR).c_str())+"_by_gaeactor_hub";
        this->appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_SUBSCRIBE_BY_GAEACTOR_HUB,chl_topicname.c_str(),
                                                                                                              std::bind(&gaeacomm::ConnectionChannels::subscribe_TargetHandingInformation_threatstatus_callback,
                                                                                                                        this,
                                                                                                                        std::placeholders::_1,
                                                                                                                        std::placeholders::_2));
    }

    //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif

    m_channelmask |= channelmask_;

}

#define CLEAR_TABLE(TABLE_INSTANCE,DATATYPE)\
    {\
        auto _size = TABLE_INSTANCE.count<DATATYPE>();\
        if (_size > 0)\
        {\
            TABLE_INSTANCE.begin_transaction();\
            TABLE_INSTANCE.remove_all<DATATYPE>();\
            TABLE_INSTANCE.commit();\
        }\
    }

void ConnectionChannels::resetdb()
{
    {
        QWriteLocker locker(&m_sensingconnection_versions_mutex);
        m_sensingconnection_versions.clear();
    }
#ifdef USING_CONCURRENT_HASH_MAP_EX
    {
        tbb::concurrent_hash_map<TARGET_KEY, gaeacomm::TargetInformationBase_ex>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, gaeacomm::TargetInformationBase_ex>*>(m_target_infos_ptr);
        if(pdst)
        {
            pdst->clear();
        }
    }

    {
        tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>*>(m_target_infos_targetindex_bid_iffcode_ptr);
        if(pdst)
        {
            pdst->clear();
        }
    }


    {
        tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>*>(m_target_infos_bid_iffcode_ptr);
        if(pdst)
        {
            pdst->clear();
        }
    }

    {
        tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>*>(m_target_infos_targetindex_modsig_ptr);
        if(pdst)
        {
            pdst->clear();
        }
    }

    {
        tbb::concurrent_hash_map<UINT64, std::set<gaeacomm::TargetInformationBase_ex*>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, std::set<gaeacomm::TargetInformationBase_ex*>>*>(m_target_infos_targetindex_ptr);
        if(pdst)
        {
            pdst->clear();
        }
    }

    {
        tbb::concurrent_hash_map<UINT64, std::set<gaeacomm::TargetInformationBase_ex*>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, std::set<gaeacomm::TargetInformationBase_ex*>>*>(m_target_infos_modsig_ptr);
        if(pdst)
        {
            pdst->clear();
        }
    }

    {
        tbb::concurrent_hash_map<EDGE_KEY, gaeacomm::EdgeInformation>* pdst = reinterpret_cast<tbb::concurrent_hash_map<EDGE_KEY, gaeacomm::EdgeInformation>*>(m_edge_infos_ptr);
        if(pdst)
        {
            pdst->clear();
        }
    }

    {
        tbb::concurrent_hash_map<UINT64, MODSIG_AGENTA_SENSINGCONNCTIONS>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, MODSIG_AGENTA_SENSINGCONNCTIONS>*>(m_sensingconnections_ptr);
        if(pdst)
        {
            pdst->clear();
        }
    }

    {
        tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>*>(m_targethanding_infos_ptr);
        if(pdst)
        {
            pdst->clear();
        }
    }

    {
        tbb::concurrent_hash_map<UINT64, agentinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, agentinfo>*>(m_agent_instance_infos_ptr);
        if(pdst)
        {
            pdst->clear();
        }
    }

    {
        tbb::concurrent_hash_map<UINT64, LocationInformationBase>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, LocationInformationBase>*>(m_agent_instance_locationinfos_ptr);
        if(pdst)
        {
            pdst->clear();
        }
    }

    {
        tbb::concurrent_hash_map<std::string, iffcodeinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<std::string, iffcodeinfo>*>(m_iffcode_fusion_id_ptr);
        if(pdst)
        {
            pdst->clear();
        }
    }

    {
        tbb::concurrent_hash_map<UINT64, std::string>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, std::string>*>(m_fusion_id_iffcode_ptr);
        if(pdst)
        {
            pdst->clear();
        }
    }

    {
        tbb::concurrent_hash_map<TARGET_KEY, std::unordered_map<TARGETHANDING_KEY, bool>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, std::unordered_map<TARGETHANDING_KEY, bool>>*>(m_agentdetect_targethandings_ptr);
        if(pdst)
        {
            pdst->clear();
        }
    }

#else
    {
        QWriteLocker locker(&m_sensingconnections_mutex);
        m_sensingconnections.clear();
    }
    {
        QWriteLocker locker(&m_edge_infos_mutex);
        m_edge_infos.clear();
    }
    {
        QWriteLocker locker(&m_target_infos_mutex);
        m_target_infos.clear();
    }
    {
        QWriteLocker locker(&m_target_infos_targetindex_bid_iffcode_mutex);
        m_target_infos_targetindex_bid_iffcode.clear();
    }
    {
        QWriteLocker locker(&m_target_infos_bid_iffcode_mutex);
        m_target_infos_bid_iffcode.clear();
    }
    {
        QWriteLocker locker(&m_target_infos_targetindex_modsig_mutex);
        m_target_infos_targetindex_modsig.clear();
    }
    {
        QWriteLocker locker(&m_target_infos_targetindex_mutex);
        m_target_infos_targetindex.clear();
    }
    {
        QWriteLocker locker(&m_target_infos_modsig_mutex);
        m_target_infos_modsig.clear();
    }
    {
        QWriteLocker locker(&m_targethanding_infos_mutex);
        m_targethanding_infos.clear();
    }

    {
        QWriteLocker locker(&m_agent_instance_infos_mutex);
        m_agent_instance_infos.clear();
    }


    {
        QWriteLocker locker(&m_iffcodes_mutex);
        m_iffcode_fusion_id.clear();
        m_fusion_id_iffcode.clear();
    }
#endif

    if(m_channelmask&E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_PUBLISH)
    {
        update_subscribe_sync_pack_index_to_src(ECAL_CHANNEL_UPDATETARGETHANDING_FOLLOWAGENT_STR, m_targetHandingInformation_followagents_array_sync_pack_index, 0);
    }

    if(m_channelmask&E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_PUBLISH)
    {
        update_subscribe_sync_pack_index_to_src(ECAL_CHANNEL_UPDATETARGETHANDING_COGNITIVEPLUGIN_STR, m_targetHandingInformation_cognitiveplugins_array_sync_pack_index, 0);
    }


    if(m_channelmask&E_TRANS_MSG_TYPE_UPDATEAGENTINFO_SUBSCRIBE)
    {
        update_subscribe_sync_pack_index_to_src(ECAL_CHANNEL_UPDATEAGENT_CONTENT_STR, m_agentInfo_array_sync_pack_index, 0);
    }

    std::cout<<"reset db data\n";
}

void ConnectionChannels::cleardb()
{

}



void ConnectionChannels::trigger_publish_proto_array_channel(const UINT64 &_channelmask)
{
    if(_channelmask& E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_PUBLISH)
    {
        deal_sync_array_pack_publish(ECAL_CHANNEL_UPDATETARGETHANDING_FOLLOWAGENT_STR, *m_targetHandingInformation_followagents_array, m_targetHandingInformation_followagents_array_mutex,E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_PUBLISH);
    }

    if(_channelmask& E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_PUBLISH)
    {
        deal_sync_array_pack_publish(ECAL_CHANNEL_UPDATETARGETHANDING_COGNITIVEPLUGIN_STR,*m_targetHandingInformation_cognitiveplugins_array, m_targetHandingInformation_cognitiveplugins_array_mutex,E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_PUBLISH);
    }

    if(_channelmask& E_TRANS_MSG_TYPE_UPDATEAGENTINFO_PUBLISH)
    {
        deal_sync_array_pack_publish(ECAL_CHANNEL_UPDATEAGENT_CONTENT_STR,*m_agentInfo_array, m_agentInfo_array_mutex,E_TRANS_MSG_TYPE_UPDATEAGENTINFO_PUBLISH);
    }
}

void ConnectionChannels::publish_updateSensingGraph(E_EVENT_MODE bValid,
                                            const quint64 &agntaid,
                                            const quint64 &agntbid,
                                            const quint64 &modsig,
                                            const quint16 &fldmdid,
                                            const qint32 &frq_mnv,
                                            const qint32 &frq_sdv,
                                            const quint8 &frq_dst,
                                            const quint8 &frq_scl,
                                            const quint8 &frq_usg,
                                            const double &pwr0_watts,
                                            const quint32 &ppgt_mdl,
                                            const double &direction_pitch,
                                            const double &direction_azimuth,
                                            const quint8 &emgwpty,
                                            const quint8 &sndwpty,
                                            const quint8 &gaingraph,
                                            const quint8 &sndrcv,
                                            const double &alon,
                                            const double &alat,
                                            const double &ahgt,
                                            const int &aref,
                                            const uint64_t &aphysical_timestamp,
                                            const double & a_roll,
                                            const double & a_pitch,
                                            const double & a_yaw,
                                            const double & a_speed,
                                            const double &asim_timestamp,
                                            const double &blon,
                                            const double &blat,
                                            const double &bhgt,
                                            const int &bref,
                                            const uint64_t &bphysical_timestamp,
                                            const double & b_roll,
                                            const double & b_pitch,
                                            const double & b_yaw,
                                            const double & b_speed,
                                            const double &bsim_timestamp,
                                            const double &distab,
                                            const quint64& timestamp, bool bInArraySend)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)

	    gaeacomm::SensingConnection _data{0,
	        agntaid,
	        agntbid,
        modsig,
        fldmdid,
        frq_mnv,
        frq_sdv,
        frq_dst,
        frq_scl,
        frq_usg,
        pwr0_watts,
        ppgt_mdl,
        direction_pitch,
        direction_azimuth,
        emgwpty,
        sndwpty,
        gaingraph,
        sndrcv,
        alon,
        alat,
        ahgt,
        aref,
        aphysical_timestamp,
        a_roll,
        a_pitch,
        a_yaw,
        a_speed,
        asim_timestamp,
        blon,
        blat,
        bhgt,
        bref,
        bphysical_timestamp,
        b_roll,
        b_pitch,
        b_yaw,
        b_speed,
        bsim_timestamp,
        distab,
        timestamp,
        (INT32)bValid
    };
    LavicSensingRemoveTombstone remove_tombstone;
    if(_data.bvalid_ != static_cast<INT32>(E_EVENT_MODE_ADD)
        && _data.bvalid_ != static_cast<INT32>(E_EVENT_MODE_REMOVE)
        && lavic_get_sensing_removed(_data, &remove_tombstone))
    {
        append_lavic_ooda_chain_log(QStringLiteral("sensing_conn_publish_suppressed_after_remove"),
                                    QStringLiteral("in_array=%1 obs_sim=%2 remove_obs=%3 event_ts=%4 remove_event_ts=%5 %6")
                                        .arg(bInArraySend ? 1 : 0)
                                        .arg(lavic_sensing_observation_sim_time(_data))
                                        .arg(remove_tombstone.observation_sim_time)
                                        .arg(_data.timestamp_)
                                        .arg(remove_tombstone.event_timestamp)
                                        .arg(describe_sensing_connection(_data)));
        return;
    }
    if(lavic_should_log_sensing_connection(_data))
    {
        append_lavic_ooda_chain_log(QStringLiteral("sensing_conn_publish"),
                                    QStringLiteral("in_array=%1 %2")
                                        .arg(bInArraySend ? 1 : 0)
                                        .arg(describe_sensing_connection(_data)));
    }
    subscribe_updateSensingGraph(&_data);
#ifndef DISABLE_PUBLISH
    bool replaced_pending_event = false;
    INT32 replaced_event_type = 0;
    {
        QWriteLocker _sensingConnections_array_mutex_locker(&m_sensingConnections_array_mutex);
        const auto sensing_connection_key = gaeacomm::make_sensing_connection_key(_data);
        auto pending_itor = m_sensingConnections_array.find(sensing_connection_key);
        if(pending_itor == m_sensingConnections_array.end())
        {
            m_sensingConnections_array.insert(std::make_pair(sensing_connection_key, _data));
        }
        else if(should_replace_sensing_connection(pending_itor->second, _data))
        {
            replaced_pending_event = true;
            replaced_event_type = pending_itor->second.bvalid_;
            pending_itor->second = _data;
        }
    }
    if(replaced_pending_event && lavic_should_log_sensing_connection(_data))
    {
        append_lavic_ooda_chain_log(QStringLiteral("sensing_conn_publish_array_replace"),
                                    QStringLiteral("previous_event_type=%1 in_array=%2 %3")
                                        .arg(static_cast<int>(replaced_event_type))
                                        .arg(bInArraySend ? 1 : 0)
                                        .arg(describe_sensing_connection(_data)));
    }
    if(!bInArraySend)
    {
#ifdef USING_PROTO_ARRAY

        publish_proto_array_channel(E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_PUBLISH);
#else
        ::msg::ProcessTransInfo::msg_SensingConnection msg;
        publish_proto_data(E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_PUBLISH,
                           msg,
                           _data,
                           std::bind(&ConnectionChannels::SensingConnectionSerializeProto, this, std::placeholders::_1,std::placeholders::_2),
                           std::bind(&ConnectionChannels::subscribe_updateSensingGraph, this, std::placeholders::_1));
#endif
    }
#endif
}

void ConnectionChannels::publish_updateTargetInfoList(const QString &target_fusion_id,
                                                      const quint64 &_sensorCoreId,
                                                      const quint64 &target_index,
                                                      const quint64 &sensor_modsig_id,
                                                      const quint64 &sensor_route_id,
                                                      const quint64 &agent_bid,
                                                      const double &rt_target_lon,
                                                      const double &rt_target_lat,
                                                      const double &rt_target_hgt,
                                                      const int &rt_target_ref,
                                                      const double &rt_target_sim_timestamp,
                                                      const double &rt_sense_lon,
                                                      const double &rt_sense_lat,
                                                      const double &rt_sense_hgt,
                                                      const int &rt_sense_ref,
                                                      const double &rt_sense_sim_timestamp,
                                                      const int32_t &lifespan_ms,
                                                      const qint64 &update_timestamp,
                                                      const bool &bsensingvalid, bool bInArraySend)
{    
    EASY_FUNCTION(profiler::colors::BlueGrey)
    QStringList target_fusion_id_parts = target_fusion_id.split("_");
    if (target_fusion_id_parts.size() != 4)
    {
        return;
    }
    auto fusion_id_str= target_fusion_id_parts[3];
    auto handling_agnt_ids_hash_key = fusion_id_str.toULongLong();


    auto iffcode_val = get_fusion_id_iffcode(handling_agnt_ids_hash_key);
    if(iffcode_val.has_value())
    {
        std::string iffcode = iffcode_val.value();
        gaeacomm::TargetInformationBase_ex target_information_base{0,
            target_index,
            sensor_modsig_id,
            sensor_route_id,
            _sensorCoreId,
            agent_bid,
            rt_target_lon,
            rt_target_lat,
            rt_target_hgt,
            rt_target_ref,
            rt_target_sim_timestamp,
            handling_agnt_ids_hash_key,
            lifespan_ms,
            update_timestamp,
            bsensingvalid,
            iffcode
        };

        if(should_trace_gaea841_targetinfo(target_index, agent_bid, bsensingvalid))
        {
            std::cout << "[GAEA-841][targetinfo_flow] publish_updateTargetInfoList"
                      << " target=" << target_index
                      << " agent_bid=" << agent_bid
                      << " modsig=" << sensor_modsig_id
                      << " sensorCoreId=" << _sensorCoreId
                      << " handling=" << handling_agnt_ids_hash_key
                      << " sim=" << rt_target_sim_timestamp
                      << " sense_sim=" << rt_sense_sim_timestamp
                      << " bvalid=" << (bsensingvalid ? 1 : 0)
                      << " in_array_send=" << (bInArraySend ? 1 : 0)
                      << std::endl;
        }


        {
            if(!bsensingvalid)
            {
                append_lavic_ooda_chain_log(QStringLiteral("targetinfo_remove_channel_publish"),
                                            QStringLiteral("target_fusion_id=%1 target=%2 modsig=%3 sensor_core=%4 bid=%5 fusion_hash=%6 iff=%7 update_ts=%8 in_array=%9")
                                                .arg(target_fusion_id)
                                                .arg(target_index)
                                                .arg(sensor_modsig_id)
                                                .arg(_sensorCoreId)
                                                .arg(agent_bid)
                                                .arg(handling_agnt_ids_hash_key)
                                                .arg(QString::fromStdString(iffcode))
                                                .arg(update_timestamp)
                                                .arg(bInArraySend ? 1 : 0));
            }
            subscribe_updateTargetInfoList(&target_information_base);
#ifndef DISABLE_PUBLISH
            {
                QWriteLocker _array_mutex_locker(&m_targetInformationBases_array_mutex);

                TARGET_KEY _TARGET_KEY{target_information_base.target_index_,
                                       target_information_base.sensor_modsig_id_,
                                       target_information_base.sensor_core_id_,
                                       target_information_base.agent_bid,
                                       target_information_base.iffcode};

                m_targetInformationBases_array.insert(std::make_pair(std::move(_TARGET_KEY), std::move(target_information_base)));
            }
            if(!bInArraySend)
            {
#ifdef USING_PROTO_ARRAY

                publish_proto_array_channel(E_TRANS_MSG_TYPE_UPDATETARGETINFO_PUBLISH);
#else
                ::msg::ProcessTransInfo::msg_TargetInformationBase msg;
                publish_proto_data(E_TRANS_MSG_TYPE_UPDATETARGETINFO_PUBLISH,
                                   msg,
                                   target_information_base,
                                   std::bind(&ConnectionChannels::TargetInformationBase_exSerializeProto, this, std::placeholders::_1,std::placeholders::_2),
                                   std::bind(&ConnectionChannels::subscribe_updateTargetInfoList, this, std::placeholders::_1));
#endif
            }
#endif
        }
        /////////////////////////////////////////////////////////////////////////////////////

        if(!bsensingvalid)
        {
            const QString agent_bid_str = QString::number(agent_bid);
            const uint64_t update_timestamp_u = update_timestamp > 0
                                                    ? static_cast<uint64_t>(update_timestamp)
                                                    : 0;
            append_lavic_ooda_chain_log(QStringLiteral("targetinfo_sensing_remove_publish"),
                                        QStringLiteral("target_fusion_id=%1 bid=%2 target=%3 modsig=%4 route=%5 update_ts=%6 in_array=%7")
                                            .arg(target_fusion_id)
                                            .arg(agent_bid)
                                            .arg(target_index)
                                            .arg(sensor_modsig_id)
                                            .arg(sensor_route_id)
                                            .arg(update_timestamp)
                                            .arg(bInArraySend ? 1 : 0));
            publish_updateSensingGraph(E_EVENT_MODE_REMOVE,
                                       target_index,
                                       agent_bid,
                                       sensor_modsig_id,
                                       static_cast<quint16>(sensor_route_id),
                                       0,
                                       0,
                                       0,
                                       0,
                                       static_cast<quint8>(0x01),
                                       0.0,
                                       0,
                                       0.0,
                                       0.0,
                                       0,
                                       0,
                                       0,
                                       0,
                                       rt_target_lon,
                                       rt_target_lat,
                                       rt_target_hgt,
                                       rt_target_ref,
                                       update_timestamp_u,
                                       0.0,
                                       0.0,
                                       0.0,
                                       0.0,
                                       rt_target_sim_timestamp,
                                       rt_sense_lon,
                                       rt_sense_lat,
                                       rt_sense_hgt,
                                       rt_sense_ref,
                                       update_timestamp_u,
                                       0.0,
                                       0.0,
                                       0.0,
                                       0.0,
                                       rt_sense_sim_timestamp,
                                       0.0,
                                       static_cast<quint64>(update_timestamp_u),
                                       bInArraySend);
            append_lavic_ooda_chain_log(QStringLiteral("targetinfo_ooda_remove_publish"),
                                        QStringLiteral("target_fusion_id=%1 bid=%2 target=%3 modsig=%4")
                                            .arg(target_fusion_id)
                                            .arg(agent_bid)
                                            .arg(target_index)
                                            .arg(sensor_modsig_id));

            auto& redis = gaeacomm::ConnectionRedis::getInstance();
            redis.remove_ooda_content(target_fusion_id,
                                      agent_bid_str,
                                      gaeacomm::ConnectionRedis::get_o1_senseby());
            redis.remove_ooda_content(agent_bid_str,
                                      target_fusion_id,
                                      gaeacomm::ConnectionRedis::get_o2_cgntvifftransponder_unkown());
            redis.remove_ooda_content(agent_bid_str,
                                      target_fusion_id,
                                      gaeacomm::ConnectionRedis::get_o2_cgntvifftransponder_threat());
            redis.remove_ooda_content(agent_bid_str,
                                      target_fusion_id,
                                      gaeacomm::ConnectionRedis::get_o2_cgntvifftransponder_nothreat());
        }


        LocationInformationBase _locationinfo = get_locationinfo(agent_bid,
                                                                 iffcode,
                                                                 target_index,
                                                                 handling_agnt_ids_hash_key,
                                                                 rt_sense_lon,
                                                                 rt_sense_lat,
                                                                 rt_sense_hgt,
                                                                 rt_sense_ref,
                                                                 rt_sense_sim_timestamp);

        if(bsensingvalid && _locationinfo.bvalid_)
        {
            gaeacomm::ConnectionRedis::getInstance().update_ooda_content(target_fusion_id,
                                                                         QString::number(agent_bid),
                                                                         gaeacomm::ConnectionRedis::get_o1_senseby(),
                                                                         _locationinfo.rt_target_lon_,
                                                                         _locationinfo.rt_target_lat_,
                                                                         _locationinfo.rt_target_hgt_,
                                                                         _locationinfo.rt_target_ref_,
                                                                         _locationinfo.rt_target_sim_timestamp,
                                                                         rt_sense_lon,
                                                                         rt_sense_lat,
                                                                         rt_sense_hgt,
                                                                         rt_sense_ref,
                                                                         rt_sense_sim_timestamp);
        }
        else if(!bsensingvalid)
        {
            gaeacomm::ConnectionRedis::getInstance().remove_ooda_content(target_fusion_id,
                                                                         QString::number(agent_bid),
                                                                         gaeacomm::ConnectionRedis::get_o1_senseby());
            gaeacomm::ConnectionRedis::getInstance().remove_ooda_content(QString::number(agent_bid),
                                                                         target_fusion_id,
                                                                         gaeacomm::ConnectionRedis::get_o2_cgntvifftransponder_unkown());
            gaeacomm::ConnectionRedis::getInstance().remove_ooda_content(QString::number(agent_bid),
                                                                         target_fusion_id,
                                                                         gaeacomm::ConnectionRedis::get_o2_cgntvifftransponder_threat());
            gaeacomm::ConnectionRedis::getInstance().remove_ooda_content(QString::number(agent_bid),
                                                                         target_fusion_id,
                                                                         gaeacomm::ConnectionRedis::get_o2_cgntvifftransponder_nothreat());
        }

        /////////////////////////////////////////////////////////////////////////////////////
        //建立【handing id】——【agent】 的对应关系， 更新 【handing id】 被agent发现的状态

#if 0
        std::optional<E_THREAT_STATUS>  threatstatus = getTargetHandingThreadStatus(target_index, handling_agnt_ids_hash_key);
        if(!threatstatus.has_value() ||
            (threatstatus.value() != E_THREAT_STATUS_THREAT &&
             threatstatus.value() != E_THREAT_STATUS_NOTHREAT))
#endif


        gaeacomm::E_THREAT_STATUS bThreat = gaeacomm::E_THREAT_STATUS_UNKNOWN;
        bool bUpdate = true;

        {
            TARGETHANDING_KEY _TARGETHANDING_KEY{target_index,  handling_agnt_ids_hash_key};
            {

#ifdef USING_CONCURRENT_HASH_MAP_EX
                tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>*>(m_targethanding_infos_ptr);
                if(pdst)
                {
                    tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>::const_accessor cac;
                    if(pdst->find(cac, _TARGETHANDING_KEY))
                    {
                        const gaeacomm::targethandinghandleinfo& _targethandinghandleinfo = cac->second;
                        auto &threatstatusinfo = _targethandinghandleinfo.threatstatus;

                        if(std::get<0>(threatstatusinfo) == UNKNOWN_STR)
                        {
                            if(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs() - std::get<1>(threatstatusinfo) > SettingsConfig::getInstance().iff_begin_timeinterval())
                            {
                                std::optional<std::string> a_iffcode = get_agent_iffcode(target_index);
                                std::optional<std::string> b_iffcode = get_agent_iffcode(agent_bid);

                                if(a_iffcode.has_value() && b_iffcode.has_value())
                                {
                                    if(b_iffcode.value() == a_iffcode)
                                    {
                                        bThreat = gaeacomm::E_THREAT_STATUS_NOTHREAT;
                                    }
                                    else
                                    {
                                        bThreat = gaeacomm::E_THREAT_STATUS_THREAT;
                                    }
                                }
                            }
                        }
                        else
                        {
                            bUpdate = false;
                        }
                    }
                }
#else
                QReadLocker locker(&m_targethanding_infos_mutex);

                auto _targethanding_infos_itor = m_targethanding_infos.find(_TARGETHANDING_KEY);
                if(_targethanding_infos_itor != m_targethanding_infos.end())
                {
                    gaeacomm::targethandinghandleinfo& _targethandinghandleinfo = _targethanding_infos_itor->second;
                    auto &threatstatusinfo = _targethandinghandleinfo.threatstatus;

                    if(std::get<0>(threatstatusinfo) == UNKNOWN_STR)
                    {
                        if(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs() - std::get<1>(threatstatusinfo) > SettingsConfig::getInstance().iff_begin_timeinterval())
                        {
                            std::optional<std::string> a_iffcode = get_agent_iffcode(target_index);
                            std::optional<std::string> b_iffcode = get_agent_iffcode(agent_bid);

                            if(a_iffcode.has_value() && b_iffcode.has_value())
                            {
                                if(b_iffcode.value() == a_iffcode)
                                {
                                    bThreat = gaeacomm::E_THREAT_STATUS_NOTHREAT;
                                }
                                else
                                {
                                    bThreat = gaeacomm::E_THREAT_STATUS_THREAT;
                                }
                            }
                        }
                    }
                    else
                    {
                        if(std::get<0>(threatstatusinfo) == THREAT_STR)
                        {
                            bThreat = gaeacomm::E_THREAT_STATUS_THREAT;
                        }
                        else if(std::get<0>(threatstatusinfo) == NO_THREAT_STR)
                        {
                            bThreat = gaeacomm::E_THREAT_STATUS_NOTHREAT;
                        }
                        bUpdate = false;
                    }
                }
#endif
            }
        }

        if(bsensingvalid && bUpdate)
        {
            publish_updateTargetHandingThreatStatus(target_index,handling_agnt_ids_hash_key,bThreat,bInArraySend);


            QString ooda_type;
            switch (bThreat) {
            case gaeacomm::E_THREAT_STATUS_UNKNOWN:
            {
                ooda_type = gaeacomm::ConnectionRedis::get_o2_cgntvifftransponder_unkown();
            }break;
            case gaeacomm::E_THREAT_STATUS_THREAT:
            {
                ooda_type = gaeacomm::ConnectionRedis::get_o2_cgntvifftransponder_threat();
            }break;
            case gaeacomm::E_THREAT_STATUS_NOTHREAT:
            {
                ooda_type = gaeacomm::ConnectionRedis::get_o2_cgntvifftransponder_nothreat();
            }break;
            default:
                break;
            }

            gaeacomm::ConnectionRedis::getInstance().update_ooda_content(QString::number(agent_bid),
                                                                         target_fusion_id,
                                                                         ooda_type,
                                                                         rt_sense_lon,
                                                                         rt_sense_lat,
                                                                         rt_sense_hgt,
                                                                         rt_sense_ref,
                                                                         rt_sense_sim_timestamp,
                                                                         _locationinfo.rt_target_lon_,
                                                                         _locationinfo.rt_target_lat_,
                                                                         _locationinfo.rt_target_hgt_,
                                                                         _locationinfo.rt_target_ref_,
                                                                         _locationinfo.rt_target_sim_timestamp);
        }
        /////////////////////////////////////////////////////////////////////////////////////

        gaeacomm::TargetHandingInformationBase_agentdetect target_information_agentdetect{0,
            true,
            handling_agnt_ids_hash_key,
            target_index,
            agent_bid,
            iffcode,
            bsensingvalid
        };
        {
            subscribe_TargetHandingInformation_agentdetect(&target_information_agentdetect);
#ifndef DISABLE_PUBLISH
            {
                QWriteLocker _array_mutex_locker(&m_targetHandingInformation_agentdetcts_array_mutex);
                TARGET_KEY _TARGET_KEY{target_information_agentdetect.targetindex,
                                       target_information_agentdetect.handling_agnt_ids_hash_key,
                                       0,
                                       target_information_agentdetect.agentdetect,
                                       target_information_agentdetect.agentdetectiffcode};
                m_targetHandingInformation_agentdetcts_array.insert(std::make_pair(std::move(_TARGET_KEY), std::move(target_information_agentdetect)));
            }
            if(!bInArraySend)
            {
#ifdef USING_PROTO_ARRAY

                publish_proto_array_channel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_AGENTDECT_PUBLISH);
#else
                ::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct msg;
                publish_proto_data(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_AGENTDECT_PUBLISH,
                                   msg,
                                   target_information_agentdetect,
                                   std::bind(&ConnectionChannels::TargetHandingInformationBase_agentdetect_SerializeProto, this, std::placeholders::_1,std::placeholders::_2),
                                   std::bind(&ConnectionChannels::subscribe_TargetHandingInformation_agentdetect, this, std::placeholders::_1));
#endif
            }
#endif
        }
        /////////////////////////////////////////////////////////////////////////////////////
        TARGETHANDING_KEY _TARGETHANDING_KEY{target_index, handling_agnt_ids_hash_key};
        bool btargethanding_valid = getTargetHandingAgentDetectStatus(_TARGETHANDING_KEY);

        btargethanding_valid |= bsensingvalid;

        gaeacomm::TargetHandingInformationBase_content target_information_content{
            0,
            btargethanding_valid,
            handling_agnt_ids_hash_key,
            target_index,
            _locationinfo.rt_target_lon_,
            _locationinfo.rt_target_lat_,
            _locationinfo.rt_target_hgt_,
            _locationinfo.rt_target_ref_,
            _locationinfo.rt_target_sim_timestamp,

            _locationinfo.speed,
            _locationinfo.roll,
            _locationinfo.pitch,
            _locationinfo.azimuth,
            _locationinfo.bvalid_,
            true
        };
        if(should_trace_gaea841_targetinfo(target_index, agent_bid, btargethanding_valid))
        {
            std::cout << "[GAEA-841][targetinfo_flow] publish_targethanding_content"
                      << " target=" << target_index
                      << " agent_bid=" << agent_bid
                      << " handling=" << handling_agnt_ids_hash_key
                      << " sensing_valid=" << (bsensingvalid ? 1 : 0)
                      << " content_bvalid=" << (btargethanding_valid ? 1 : 0)
                      << " location_valid=" << (_locationinfo.bvalid_ ? 1 : 0)
                      << " sim=" << _locationinfo.rt_target_sim_timestamp
                      << std::endl;
        }

        {
            subscribe_TargetHandingInformation_content(&target_information_content);
#ifndef DISABLE_PUBLISH

            {
                QWriteLocker _array_mutex_locker(&m_targetHandingInformation_contents_array_mutex);

                TARGETHANDING_KEY _TARGETHANDING_KEY{target_index,  handling_agnt_ids_hash_key};
                m_targetHandingInformation_contents_array.insert(std::make_pair(std::move(_TARGETHANDING_KEY),std::move(target_information_content)));
            }
            if(!bInArraySend)
            {
#ifdef USING_PROTO_ARRAY

                publish_proto_array_channel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_PUBLISH);
#else
                ::msg::ProcessTransInfo::msg_TargetHandingInformation_content msg;
                publish_proto_data(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_PUBLISH,
                                   msg,
                                   target_information_content,
                                   std::bind(&ConnectionChannels::TargetHandingInformationBase_content_SerializeProto, this, std::placeholders::_1,std::placeholders::_2),
                                   std::bind(&ConnectionChannels::subscribe_TargetHandingInformation_content, this, std::placeholders::_1));
#endif
            }
#endif
        }
    }
}


void ConnectionChannels::publish_updateEdgeInfoList(const quint64 &n1,
                                                    const quint64 &n2,
                                                    const quint64 &tmplmodsig,
                                                    const quint64 &modsig_id,
                                                    const double &snr,
                                                    const double &sinr,
                                                    const UINT8 &frqusage,
                                                    const std::string &b_iffcode,
                                                    const std::string &a_iffcode,
                                                    const std::string &b_clusterCodes,
                                                    const std::string &a_clusterCodes,
                                                    const double &bandwidth,
                                                    const double &transfreqHzBtmp,
                                                    const std::string &vardefs,
                                                    const std::string &varpools,
                                                    bool bValid, bool bInArraySend)
{

    EASY_FUNCTION(profiler::colors::BlueGrey)
    gaeacomm::EdgeInformation _data{0,
        n1,
        n2,
        true,
        true,
        false,
        tmplmodsig,
        modsig_id,
        snr,
        sinr,
        frqusage,
        b_iffcode,
        a_iffcode,
        b_clusterCodes,
        a_clusterCodes,
        bandwidth,
        transfreqHzBtmp,
        vardefs,
        varpools,
        bValid
    };
    subscribe_updateEdgeInfoList(&_data);
    {
        QWriteLocker _array_mutex_locker(&m_edgeInformations_array_mutex);
        EDGE_KEY positive_key{_data.n1, _data.n2, true, 0};
        m_edgeInformations_array.insert(std::make_pair(std::move(positive_key), std::move(_data)));
    }

    if(!bInArraySend)
    {
#ifdef USING_PROTO_ARRAY
        publish_proto_array_channel(E_TRANS_MSG_TYPE_UPDATEEDGE_PUBLISH);
#else
        ::msg::ProcessTransInfo::msg_EdgeInformation msg;
        publish_proto_data(E_TRANS_MSG_TYPE_UPDATEEDGE_PUBLISH,
                           msg,
                           _data,
                           std::bind(&ConnectionChannels::EdgeInformationSerializeProto, this, std::placeholders::_1,std::placeholders::_2),
                           std::bind(&ConnectionChannels::subscribe_updateEdgeInfoList, this, std::placeholders::_1));
#endif
    }
}


void ConnectionChannels::publish_updateTargetHandingFollowAgentList(const quint64 &target_index,
                                                                    const quint64 &handling_agnt_ids_hash_key,
                                                                    const std::vector<quint64> &handling_agent_ids,
                                                                    const std::vector<LocationInformationBase> &handling_agent_locations,
                                                                    bool bClearOld, bool bInArraySend)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    auto updateFollowAgent=[&](const UINT64 & followagentid,const LocationInformationBase & agentlocation, bool bvalid)
    {
        gaeacomm::TargetHandingInformationBase_followagent _data{
            0,
            true,
            handling_agnt_ids_hash_key,
            target_index,
            followagentid,
            bvalid
        };

        subscribe_TargetHandingInformation_followagent(&_data, agentlocation);
        {
            ::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent msg;
            TargetHandingInformationBase_followagent_SerializeProto(&msg, _data);
            append_array_elements_items(*m_targetHandingInformation_followagents_array, msg, m_targetHandingInformation_followagents_array_mutex);
        }
        if(!bInArraySend)
        {
#ifdef USING_PROTO_ARRAY
            publish_proto_array_channel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_PUBLISH);
#else
            ::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent msg;
            publish_proto_data(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_PUBLISH,
                               msg,
                               _data,
                               std::bind(&ConnectionChannels::TargetHandingInformationBase_followagent_SerializeProto, this, std::placeholders::_1,std::placeholders::_2),
                               std::bind(&ConnectionChannels::subscribe_TargetHandingInformation_followagent, this, std::placeholders::_1));
#endif
        }
    };

    if(bClearOld)
    {
        updateFollowAgent(0,LocationInformationBase(), false);
    }

    EASY_FUNCTION(profiler::colors::BlueGrey)
    for(int i = 0; i < handling_agent_ids.size();i++)
    {
        auto followagentid = handling_agent_ids.at(i);
        const LocationInformationBase& agentlocation = handling_agent_locations.at(i);
        updateFollowAgent(followagentid,agentlocation, true);
    }
}

void ConnectionChannels::publish_updateTargetHandingThreatStatus(const quint64 &target_index, const quint64 &handling_agnt_ids_hash_key, gaeacomm::E_THREAT_STATUS bThreat, bool bInArraySend)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    std::string threat_status = THREAT_STR;
    UINT64 threat_begin_timestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    switch (bThreat) {
    case gaeacomm::E_THREAT_STATUS_UNKNOWN:
    {
        threat_status = UNKNOWN_STR;
    }break;
    case gaeacomm::E_THREAT_STATUS_THREAT:
    {
        threat_status = THREAT_STR;
        threat_begin_timestamp = 0;
    }break;
    case gaeacomm::E_THREAT_STATUS_NOTHREAT:
    {
        threat_status = NO_THREAT_STR;
        threat_begin_timestamp = 0;
    }break;
    default:
        break;
    }

    gaeacomm::TargetHandingInformationBase_threatstatus target_information_threatstatus{
        0,
        true,
        handling_agnt_ids_hash_key,
        target_index,
        threat_status,
        threat_begin_timestamp,
        true,
    };


    subscribe_TargetHandingInformation_threatstatus(&target_information_threatstatus);
#ifndef DISABLE_PUBLISH
    TARGETHANDING_KEY _TARGETHANDING_KEY{target_index,  handling_agnt_ids_hash_key};
    {
#ifdef USING_CONCURRENT_HASH_MAP_EX
        tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>*>(m_targethanding_infos_ptr);
        if(pdst)
        {
            tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>::const_accessor cac;
            if(pdst->find(cac, _TARGETHANDING_KEY))
            {
                const gaeacomm::targethandinghandleinfo& _targethandinghandleinfo = cac->second;
                auto &threatstatusinfo = _targethandinghandleinfo.threatstatus;
                target_information_threatstatus.threatstatus = std::get<0>(threatstatusinfo);
                target_information_threatstatus.threat_begin_timestamp = std::get<1>(threatstatusinfo);
                target_information_threatstatus.threatstatus_type = std::get<2>(threatstatusinfo);
            }
        }
#else
        QReadLocker locker(&m_targethanding_infos_mutex);

        auto _targethanding_infos_itor = m_targethanding_infos.find(_TARGETHANDING_KEY);
        if(_targethanding_infos_itor != m_targethanding_infos.end())
        {
            gaeacomm::targethandinghandleinfo& _targethandinghandleinfo = _targethanding_infos_itor->second;
            auto &threatstatusinfo = _targethandinghandleinfo.threatstatus;
            target_information_threatstatus.threatstatus = std::get<0>(threatstatusinfo);
            target_information_threatstatus.threat_begin_timestamp = std::get<1>(threatstatusinfo);
            target_information_threatstatus.threatstatus_type = std::get<2>(threatstatusinfo);
        }
#endif
    }
    {
        QWriteLocker _array_mutex_locker(&m_targetHandingInformation_threatstatuss_array_mutex);
        if(m_targetHandingInformation_threatstatuss_array.find(_TARGETHANDING_KEY) == m_targetHandingInformation_threatstatuss_array.end())
        {
            m_targetHandingInformation_threatstatuss_array.insert(std::make_pair(std::move(_TARGETHANDING_KEY),std::move(target_information_threatstatus)));
        }
    }

    if(!bInArraySend)
    {
#ifdef USING_PROTO_ARRAY
        publish_proto_array_channel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH);
#else
        ::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus msg;
        publish_proto_data(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH,
                           msg,
                           target_information_threatstatus,
                           std::bind(&ConnectionChannels::TargetHandingInformationBase_threatstatus_SerializeProto, this, std::placeholders::_1,std::placeholders::_2),
                           std::bind(&ConnectionChannels::subscribe_TargetHandingInformation_threatstatus, this, std::placeholders::_1));
#endif
    }
#endif
}

void ConnectionChannels::publish_updateTargetHandingCognitivepluginStatus(const quint64 &target_index,
                                                                          const quint64 &handling_agnt_ids_hash_key,
                                                                          const std::string &cognitivepluginname,
                                                                          const std::string &cognitivepluginreason, bool bInArraySend)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)

    gaeacomm::TargetHandingInformationBase_cognitiveplugin _data{
        0,
        true,
        handling_agnt_ids_hash_key,
        target_index,
        cognitivepluginname,
        cognitivepluginreason,
        true,

    };

    subscribe_TargetHandingInformation_cognitiveplugin(&_data);
#ifndef DISABLE_PUBLISH

    {
        ::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin msg;
        TargetHandingInformationBase_cognitiveplugin_SerializeProto(&msg, _data);
        append_array_elements_items(*m_targetHandingInformation_cognitiveplugins_array, msg, m_targetHandingInformation_cognitiveplugins_array_mutex);
    }

    if(!bInArraySend)
    {
#ifdef USING_PROTO_ARRAY
        publish_proto_array_channel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_PUBLISH);
#else
        ::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin msg;
        publish_proto_data(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_PUBLISH,
                           msg,
                           _data,
                           std::bind(&ConnectionChannels::TargetHandingInformationBase_cognitiveplugin_SerializeProto, this, std::placeholders::_1,std::placeholders::_2),
                           std::bind(&ConnectionChannels::subscribe_TargetHandingInformation_cognitiveplugin, this, std::placeholders::_1));
#endif
    }
#endif
}



void ConnectionChannels::publish_updateAgent_content(const quint64 &agentid,
                                                     const E_AGENT_CONTENT_TYPE &agentdatatype,
                                                     const std::string& datakey,
                                                     const std::string& datacontent,
                                                     bool bInArraySend)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)

    ::msg::ProcessTransInfo::msg_AgentInfo msg;
    msg.set_agntid_(agentid);
    msg.set_datatype((UINT32) agentdatatype);
    msg.set_datakey(datakey);
    msg.set_datacontent(datacontent);

    subscribe_Agent_content_callback(COMM_CHANNEL_INFO(),&msg);


    AgentInfo_item _data{
        agentid,
        (UINT32)agentdatatype,
        datakey,
        ""
    };

    switch(agentdatatype)
    {
    case E_AGENT_CONTENT_TYPE_PATTERNDATA:
    {
        auto patternAgentssrc = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(datacontent));
        QJsonObject patternAgentsdst;
        patternAgentsdst.insert("iffcode", patternAgentssrc.value("iffcode"));
        patternAgentsdst.insert("clusterCodes", patternAgentssrc.value("clusterCodes"));
        patternAgentsdst.insert("agentLabel", patternAgentssrc.value("agentLabel"));
        auto datacontent_dst = aos::AosKernelCommon::json_object_to_string(patternAgentsdst).toStdString();
        _data.datacontent = std::move(datacontent_dst);
    }
    break;
    case E_AGENT_CONTENT_TYPE_AGENTDATA:
    {
        return;
    }
    break;
    default:
    {
        _data.datacontent = datacontent;
    }
    break;
    }

    {
        ::msg::ProcessTransInfo::msg_AgentInfo msg;
        AgentInfo_SerializeProto(&msg, _data);
        append_array_elements_items(*m_agentInfo_array, msg, m_agentInfo_array_mutex);
    }
#ifndef DISABLE_PUBLISH

    if(!bInArraySend)
    {
#ifdef USING_PROTO_ARRAY
        publish_proto_array_channel(E_TRANS_MSG_TYPE_UPDATEAGENTINFO_PUBLISH, false);
#else
        if(m_channelmask & E_TRANS_MSG_TYPE_UPDATEAGENTINFO_PUBLISH)
        {
            if(m_publishes.find(E_TRANS_MSG_TYPE_UPDATEAGENTINFO_PUBLISH) != m_publishes.end())
            {
                CommChannelProtoPublish<::msg::ProcessTransInfo::msg_AgentInfo> *pPublishChannel = dynamic_cast<CommChannelProtoPublish<::msg::ProcessTransInfo::msg_AgentInfo> *>(m_publishes.at(E_TRANS_MSG_TYPE_UPDATEAGENTINFO_PUBLISH));
                if(pPublishChannel)
                {
                    pPublishChannel->sendProtoData(msg);
                }
            }
        }
#endif
    }
#endif
}

void ConnectionChannels::publish_updateAgent_location(const quint64 &agentid,
                                  const LocationInformationBase &_location, bool bInArraySend)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)

    ::msg::ProcessTransInfo::msg_AgentLocation msg;

    msg.set_agntid_(agentid);
    msg.set_rt_target_lon_(_location.rt_target_lon_);
    msg.set_rt_target_lat_(_location.rt_target_lat_);
    msg.set_rt_target_hgt_(_location.rt_target_hgt_);
    msg.set_rt_target_ref_(_location.rt_target_ref_);
    msg.set_rt_target_sim_timestamp(_location.rt_target_sim_timestamp);
    msg.set_speed(_location.speed);
    msg.set_roll(_location.roll);
    msg.set_pitch(_location.pitch);
    msg.set_azimuth(_location.azimuth);
    msg.set_blocationvalid_(_location.bvalid_);



    subscribe_Agent_location_callback(COMM_CHANNEL_INFO(),&msg);
#ifndef DISABLE_PUBLISH

    AgentLocation_item _data{
        agentid,
        _location.rt_target_lon_,
        _location.rt_target_lat_,
        _location.rt_target_hgt_,
        _location.rt_target_ref_,
        _location.rt_target_sim_timestamp,
        _location.speed,
        _location.roll,
        _location.pitch,
        _location.azimuth,
        _location.bvalid_
    };
    {
        QWriteLocker _array_mutex_locker(&m_agentLocations_array_mutex);
        m_agentLocations_array.insert(std::make_pair(std::move(agentid), std::move(_data)));
    }
    if(!bInArraySend)
    {
#ifdef USING_PROTO_ARRAY

        publish_proto_array_channel(E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_PUBLISH);
#else
        if(m_channelmask & E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_PUBLISH)
        {
            if(m_publishes.find(E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_PUBLISH) != m_publishes.end())
            {
                CommChannelProtoPublish<::msg::ProcessTransInfo::msg_AgentLocation> *pPublishChannel = dynamic_cast<CommChannelProtoPublish<::msg::ProcessTransInfo::msg_AgentLocation> *>(m_publishes.at(E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_PUBLISH));
                if(pPublishChannel)
                {
                    pPublishChannel->sendProtoData(msg);
                }
            }
        }
#endif
    }
#endif
}

void ConnectionChannels::publish_update_simparams(const double& step_speed,
                              const double& step_dt,
                              const INT32& step_interval,
                              const double& step_freq,
                              const INT32& one_second_sim_step_second,
                              const UINT64& utc_timestamp_begin,
                              const UINT64& utc_timestamp_cur,
                              const double& physics_timestamp,
                              const double& sim_timestamp)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)

    ::msg::ProcessTransInfo::msg_SimParams msg;

    msg.set_step_speed(step_speed);
    msg.set_step_dt(step_dt);
    msg.set_step_interval(step_interval);
    msg.set_step_freq(step_freq);
    msg.set_one_second_sim_step_second(one_second_sim_step_second);
    msg.set_utc_timestamp_begin(utc_timestamp_begin);
    msg.set_utc_timestamp_cur(utc_timestamp_cur);
    msg.set_physics_timestamp(physics_timestamp);
    msg.set_sim_timestamp(sim_timestamp);
#ifndef DISABLE_PUBLISH
    if(m_channelmask & E_TRANS_MSG_TYPE_SIMPARAMS_PUBLISH)
    {
        if(m_publishes.find(E_TRANS_MSG_TYPE_SIMPARAMS_PUBLISH) != m_publishes.end())
        {
            CommChannelProtoPublish<::msg::ProcessTransInfo::msg_SimParams> *pPublishChannel = dynamic_cast<CommChannelProtoPublish<::msg::ProcessTransInfo::msg_SimParams> *>(m_publishes.at(E_TRANS_MSG_TYPE_SIMPARAMS_PUBLISH));
            if(pPublishChannel)
            {
                pPublishChannel->sendProtoData(msg);
            }
        }
    }
#endif
    subscribe_Simparams_callback(COMM_CHANNEL_INFO(),&msg);
    stdutils::OriDateTime::sleep(1);
}


void ConnectionChannels::publish_update_iffcode(const std::string &iffcode,
                            const E_IFFCODE_CONTENT_TYPE &iffcodedatatype,
                            const UINT64 &ID)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)

    ::msg::ProcessTransInfo::msg_Iffcode msg;

    msg.set_iffcode(iffcode);
    msg.set_datatype((UINT32) iffcodedatatype);
    msg.set_fusionid(ID);
#ifndef DISABLE_PUBLISH

    if(m_channelmask & E_TRANS_MSG_TYPE_IFFCODE_PUBLISH)
    {
        if(m_publishes.find(E_TRANS_MSG_TYPE_IFFCODE_PUBLISH) != m_publishes.end())
        {
            CommChannelProtoPublish<::msg::ProcessTransInfo::msg_Iffcode> *pPublishChannel = dynamic_cast<CommChannelProtoPublish<::msg::ProcessTransInfo::msg_Iffcode> *>(m_publishes.at(E_TRANS_MSG_TYPE_IFFCODE_PUBLISH));
            if(pPublishChannel)
            {
                pPublishChannel->sendProtoData(msg);
            }
        }
    }
#endif
    subscribe_Iffcode_callback(COMM_CHANNEL_INFO(),&msg);
    stdutils::OriDateTime::sleep(1);
}


void ConnectionChannels::subscribe_updateSensingGraph_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_SensingConnection_array *pData)
{
    ::msg::ProcessTransInfo::msg_SensingConnection_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_SensingConnection_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->array_elements_size(); i++)
        {
            this->subscribe_updateSensingGraph_callback(channel_info, pmsg->mutable_array_elements(i));
        }
    }
}

void ConnectionChannels::subscribe_updateTargetInfoList_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetInformationBase_array *pData)
{
    ::msg::ProcessTransInfo::msg_TargetInformationBase_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetInformationBase_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->array_elements_size(); i++)
        {
            this->subscribe_updateTargetInfoList_callback(channel_info, pmsg->mutable_array_elements(i));
        }
    }

}

void ConnectionChannels::subscribe_updateEdgeInfoList_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_EdgeInformation_array *pData)
{
    ::msg::ProcessTransInfo::msg_EdgeInformation_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_EdgeInformation_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->array_elements_size(); i++)
        {
            this->subscribe_updateEdgeInfoList_callback(channel_info, pmsg->mutable_array_elements(i));
        }
    }
}

void ConnectionChannels::subscribe_TargetHandingInformation_content_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_content_array *pData)
{
    ::msg::ProcessTransInfo::msg_TargetHandingInformation_content_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetHandingInformation_content_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->array_elements_size(); i++)
        {
            this->subscribe_TargetHandingInformation_content_callback(channel_info, pmsg->mutable_array_elements(i));
        }
    }
}

void ConnectionChannels::subscribe_TargetHandingInformation_threatstatus_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus_array *pData)
{
    ::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->array_elements_size(); i++)
        {
            this->subscribe_TargetHandingInformation_threatstatus_callback(channel_info, pmsg->mutable_array_elements(i));
        }
    }

}

void ConnectionChannels::subscribe_TargetHandingInformation_agentdetect_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct_array *pData)
{
    ::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->array_elements_size(); i++)
        {
            this->subscribe_TargetHandingInformation_agentdetect_callback(channel_info, pmsg->mutable_array_elements(i));
        }
    }

}

void ConnectionChannels::subscribe_TargetHandingInformation_followagent_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent_array *pData)
{
    ::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent_array *>(pData);
    if(pmsg)
    {
        if(m_targetHandingInformation_cognitiveplugins_array_sync_pack_index != pmsg->publish_info().sync_pack_index())
        {
            update_subscribe_sync_pack_index_to_src(ECAL_CHANNEL_UPDATETARGETHANDING_FOLLOWAGENT_STR, m_targetHandingInformation_followagents_array_sync_pack_index, pmsg->publish_info().sync_pack_index());

            for(int i = 0; i < pmsg->array_elements_size(); i++)
            {
                this->subscribe_TargetHandingInformation_followagent_callback(channel_info, pmsg->mutable_array_elements(i));
            }
        }
    }

}

void ConnectionChannels::subscribe_TargetHandingInformation_cognitiveplugin_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin_array *pData)
{
    ::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin_array *>(pData);
    if(pmsg)
    {
        if(m_targetHandingInformation_cognitiveplugins_array_sync_pack_index != pmsg->publish_info().sync_pack_index())
        {
            update_subscribe_sync_pack_index_to_src(ECAL_CHANNEL_UPDATETARGETHANDING_COGNITIVEPLUGIN_STR, m_targetHandingInformation_cognitiveplugins_array_sync_pack_index, pmsg->publish_info().sync_pack_index());

            for(int i = 0; i < pmsg->array_elements_size(); i++)
            {
                this->subscribe_TargetHandingInformation_cognitiveplugin_callback(channel_info, pmsg->mutable_array_elements(i));
            }
        }
    }

}


void ConnectionChannels::subscribe_Agent_content_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_AgentInfo_array *pData)
{
    ::msg::ProcessTransInfo::msg_AgentInfo_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_AgentInfo_array *>(pData);
    if(pmsg)
    {
        if(m_agentInfo_array_sync_pack_index != pmsg->publish_info().sync_pack_index())
        {
            update_subscribe_sync_pack_index_to_src(ECAL_CHANNEL_UPDATEAGENT_CONTENT_STR, m_agentInfo_array_sync_pack_index, pmsg->publish_info().sync_pack_index());

            for(int i = 0; i < pmsg->array_elements_size(); i++)
            {
                this->subscribe_Agent_content_callback(channel_info, pmsg->mutable_array_elements(i));
            }
        }
    }

}

void ConnectionChannels::subscribe_Agent_location_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_AgentLocation_array *pData)
{
    ::msg::ProcessTransInfo::msg_AgentLocation_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_AgentLocation_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->array_elements_size(); i++)
        {
            this->subscribe_Agent_location_callback(channel_info, pmsg->mutable_array_elements(i));
        }
    }
}


void ConnectionChannels::subscribe_updateSensingGraph_callback(const COMM_CHANNEL_INFO &channel_info, const ::msg::ProcessTransInfo::msg_SensingConnection *pData)
{    
//    static UINT64 II = 0;
//    std::cout<<" recv updateSensingGraph aid "<<pData->agnt_aid_ <<" bid "<<pData->agnt_bid_ <<" COUNT "<<II++<<"\n";
    ::msg::ProcessTransInfo::msg_SensingConnection *pmsg = const_cast<::msg::ProcessTransInfo::msg_SensingConnection *>(pData);

    if(pmsg)
    {
        gaeacomm::SensingConnection edgeInfo;
        SensingConnectionDeSerializeProto(edgeInfo,pmsg);
        subscribe_updateSensingGraph(&edgeInfo);
    }
}

void ConnectionChannels::subscribe_updateSensingGraph(const gaeacomm::SensingConnection *pData)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    if(nullptr == pData)
    {
        return;
    }
    QString cache_action = QStringLiteral("none");
    bool cache_written = false;

    {
        const auto connection_key = gaeacomm::make_sensing_connection_key(*pData);
        QWriteLocker version_locker(&m_sensingconnection_versions_mutex);
        auto version_itor = m_sensingconnection_versions.find(connection_key);
        if(version_itor != m_sensingconnection_versions.end() &&
           !should_replace_sensing_connection(version_itor->second, *pData))
        {
            append_lavic_ooda_chain_log(QStringLiteral("sensing_conn_stale_event_suppressed"),
                                        describe_sensing_connection(*pData));
            return;
        }
        if(version_itor == m_sensingconnection_versions.end())
        {
            m_sensingconnection_versions.insert(std::make_pair(connection_key, *pData));
        }
        else
        {
            version_itor->second = *pData;
        }
    }

    if(pData->bvalid_ == static_cast<INT32>(E_EVENT_MODE_ADD))
    {
        if(lavic_clear_sensing_removed(*pData))
        {
            append_lavic_ooda_chain_log(QStringLiteral("sensing_conn_remove_tombstone_clear"),
                                        describe_sensing_connection(*pData));
        }
        if(lavic_clear_sensing_pending_remove(*pData))
        {
            append_lavic_ooda_chain_log(QStringLiteral("sensing_conn_pending_remove_clear"),
                                        describe_sensing_connection(*pData));
        }
    }
    else if(pData->bvalid_ == static_cast<INT32>(E_EVENT_MODE_REMOVE))
    {
        LavicSensingRemoveTombstone existing_remove_tombstone;
        const bool duplicate_remove = lavic_get_sensing_removed(*pData, &existing_remove_tombstone);
        const bool inserted = lavic_mark_sensing_removed(*pData);
        append_lavic_ooda_chain_log(QStringLiteral("sensing_conn_remove_tombstone_mark"),
                                    QStringLiteral("inserted=%1 %2")
                                        .arg(inserted ? 1 : 0)
                                        .arg(describe_sensing_connection(*pData)));
        if(duplicate_remove)
        {
            append_lavic_ooda_chain_log(QStringLiteral("sensing_conn_pending_remove_skip_duplicate"),
                                        QStringLiteral("existing_obs=%1 existing_event_ts=%2 %3")
                                            .arg(existing_remove_tombstone.observation_sim_time)
                                            .arg(existing_remove_tombstone.event_timestamp)
                                            .arg(describe_sensing_connection(*pData)));
        }
        else
        {
            const bool pending_inserted = lavic_mark_sensing_pending_remove(*pData);
            append_lavic_ooda_chain_log(QStringLiteral("sensing_conn_pending_remove_mark"),
                                        QStringLiteral("inserted=%1 %2")
                                            .arg(pending_inserted ? 1 : 0)
                                            .arg(describe_sensing_connection(*pData)));
        }
    }
    else
    {
        LavicSensingRemoveTombstone remove_tombstone;
        if(lavic_get_sensing_removed(*pData, &remove_tombstone))
        {
            cache_action = QStringLiteral("skip_remove_tombstone");
            if(lavic_should_log_sensing_connection(*pData))
            {
                append_lavic_ooda_chain_log(QStringLiteral("sensing_conn_cache_write"),
                                            QStringLiteral("action=%1 written=0 obs_sim=%2 remove_obs=%3 event_ts=%4 remove_event_ts=%5 %6")
                                                .arg(cache_action)
                                                .arg(lavic_sensing_observation_sim_time(*pData))
                                                .arg(remove_tombstone.observation_sim_time)
                                                .arg(pData->timestamp_)
                                                .arg(remove_tombstone.event_timestamp)
                                                .arg(describe_sensing_connection(*pData)));
            }
            append_lavic_ooda_chain_log(QStringLiteral("sensing_conn_update_suppressed_after_remove"),
                                        QStringLiteral("obs_sim=%1 remove_obs=%2 event_ts=%3 remove_event_ts=%4 %5")
                                            .arg(lavic_sensing_observation_sim_time(*pData))
                                            .arg(remove_tombstone.observation_sim_time)
                                            .arg(pData->timestamp_)
                                            .arg(remove_tombstone.event_timestamp)
                                            .arg(describe_sensing_connection(*pData)));
            return;
        }
    }

    if(pData->bvalid_ == E_EVENT_MODE_REMOVE)
    {
        auto append_cache_action = [&](const QString& action) {
            if(cache_action == QStringLiteral("none"))
            {
                cache_action = action;
            }
            else
            {
                cache_action += QStringLiteral(",") + action;
            }
        };
#ifdef USING_CONCURRENT_HASH_MAP_EX
        tbb::concurrent_hash_map<UINT64, MODSIG_AGENTA_SENSINGCONNCTIONS>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, MODSIG_AGENTA_SENSINGCONNCTIONS>*>(m_sensingconnections_ptr);
        if(pdst)
        {
            auto erase_cache_entry = [&](const quint64 bid, const quint64 aid, const QString& label) {
                tbb::concurrent_hash_map<UINT64, MODSIG_AGENTA_SENSINGCONNCTIONS>::accessor ac;
                if(pdst->find(ac, bid))
                {
                    auto &_MODSIG_AGENTA_SENSINGCONNCTIONS = ac->second;
                    auto _MODSIG_AGENTA_SENSINGCONNCTIONS_itor = _MODSIG_AGENTA_SENSINGCONNCTIONS.find(pData->modsig_);
                    if(_MODSIG_AGENTA_SENSINGCONNCTIONS_itor != _MODSIG_AGENTA_SENSINGCONNCTIONS.end())
                    {
                        auto &_AGENTA_SENSINGCONNCTIONS = _MODSIG_AGENTA_SENSINGCONNCTIONS_itor->second;
                        const auto connection_key = gaeacomm::make_sensing_connection_key(bid,
                                                                                          pData->modsig_,
                                                                                          aid,
                                                                                          pData->frq_usg_);
                        auto _AGENTA_SENSINGCONNCTIONS_itor = _AGENTA_SENSINGCONNCTIONS.find(connection_key);
                        if(_AGENTA_SENSINGCONNCTIONS_itor != _AGENTA_SENSINGCONNCTIONS.end())
                        {
                            _AGENTA_SENSINGCONNCTIONS.erase(_AGENTA_SENSINGCONNCTIONS_itor);
                            cache_written = true;
                            QString action = label + QStringLiteral("_erase_aid");
                            if(_AGENTA_SENSINGCONNCTIONS.empty())
                            {
                                _MODSIG_AGENTA_SENSINGCONNCTIONS.erase(_MODSIG_AGENTA_SENSINGCONNCTIONS_itor);
                                action = label + QStringLiteral("_erase_modsig");
                            }
                            if(_MODSIG_AGENTA_SENSINGCONNCTIONS.empty())
                            {
                                pdst->erase(ac);
                                action = label + QStringLiteral("_erase_bid");
                            }
                            append_cache_action(action);
                        }
                        else
                        {
                            append_cache_action(label + QStringLiteral("_erase_aid_miss"));
                        }
                    }
                    else
                    {
                        append_cache_action(label + QStringLiteral("_erase_modsig_miss"));
                    }
                }
                else
                {
                    append_cache_action(label + QStringLiteral("_erase_bid_miss"));
                }
            };
            erase_cache_entry(pData->agnt_bid_, pData->agnt_aid_, QStringLiteral("direct"));
            erase_cache_entry(pData->agnt_aid_, pData->agnt_bid_, QStringLiteral("reverse"));
        }
        else
        {
            append_cache_action(QStringLiteral("missing_concurrent_cache"));
        }
#else
        QWriteLocker locker(&m_sensingconnections_mutex);
        auto erase_cache_entry = [&](const quint64 bid, const quint64 aid, const QString& label) {
            auto _agentb_modsig_agenta_sensingconnections_itor = m_sensingconnections.find(bid);
            if(_agentb_modsig_agenta_sensingconnections_itor  != m_sensingconnections.end())
            {
                auto &_MODSIG_AGENTA_SENSINGCONNCTIONS = _agentb_modsig_agenta_sensingconnections_itor->second;
                auto _MODSIG_AGENTA_SENSINGCONNCTIONS_itor = _MODSIG_AGENTA_SENSINGCONNCTIONS.find(pData->modsig_);
                if(_MODSIG_AGENTA_SENSINGCONNCTIONS_itor != _MODSIG_AGENTA_SENSINGCONNCTIONS.end())
                {
                    auto &_AGENTA_SENSINGCONNCTIONS = _MODSIG_AGENTA_SENSINGCONNCTIONS_itor->second;
                    const auto connection_key = gaeacomm::make_sensing_connection_key(bid,
                                                                                      pData->modsig_,
                                                                                      aid,
                                                                                      pData->frq_usg_);
                    auto _AGENTA_SENSINGCONNCTIONS_itor = _AGENTA_SENSINGCONNCTIONS.find(connection_key);
                    if(_AGENTA_SENSINGCONNCTIONS_itor != _AGENTA_SENSINGCONNCTIONS.end())
                    {
                        _AGENTA_SENSINGCONNCTIONS.erase(_AGENTA_SENSINGCONNCTIONS_itor);
                        cache_written = true;
                        QString action = label + QStringLiteral("_erase_aid");
                        if(_AGENTA_SENSINGCONNCTIONS.empty())
                        {
                            _MODSIG_AGENTA_SENSINGCONNCTIONS.erase(_MODSIG_AGENTA_SENSINGCONNCTIONS_itor);
                            action = label + QStringLiteral("_erase_modsig");
                        }
                        if(_MODSIG_AGENTA_SENSINGCONNCTIONS.empty())
                        {
                            m_sensingconnections.erase(_agentb_modsig_agenta_sensingconnections_itor);
                            action = label + QStringLiteral("_erase_bid");
                        }
                        append_cache_action(action);
                    }
                    else
                    {
                        append_cache_action(label + QStringLiteral("_erase_aid_miss"));
                    }
                }
                else
                {
                    append_cache_action(label + QStringLiteral("_erase_modsig_miss"));
                }
            }
            else
            {
                append_cache_action(label + QStringLiteral("_erase_bid_miss"));
            }
        };
        erase_cache_entry(pData->agnt_bid_, pData->agnt_aid_, QStringLiteral("direct"));
        erase_cache_entry(pData->agnt_aid_, pData->agnt_bid_, QStringLiteral("reverse"));
#endif
    }
    else
    {

#ifdef USING_CONCURRENT_HASH_MAP_EX
        tbb::concurrent_hash_map<UINT64, MODSIG_AGENTA_SENSINGCONNCTIONS>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, MODSIG_AGENTA_SENSINGCONNCTIONS>*>(m_sensingconnections_ptr);
        if(pdst)
        {
            tbb::concurrent_hash_map<UINT64, MODSIG_AGENTA_SENSINGCONNCTIONS>::accessor ac;
            if(pdst->find(ac, pData->agnt_bid_))
            {
                auto &_MODSIG_AGENTA_SENSINGCONNCTIONS = ac->second;
                auto _MODSIG_AGENTA_SENSINGCONNCTIONS_itor = _MODSIG_AGENTA_SENSINGCONNCTIONS.find(pData->modsig_);
                if(_MODSIG_AGENTA_SENSINGCONNCTIONS_itor == _MODSIG_AGENTA_SENSINGCONNCTIONS.end())
                {
                    AGENTA_SENSINGCONNCTIONS _AGENTA_SENSINGCONNCTIONS;
                    _AGENTA_SENSINGCONNCTIONS.insert(std::make_pair(gaeacomm::make_sensing_connection_key(*pData), *pData));

                    _MODSIG_AGENTA_SENSINGCONNCTIONS.insert(std::make_pair(pData->modsig_, std::move(_AGENTA_SENSINGCONNCTIONS)));
                    cache_written = true;
                    cache_action = QStringLiteral("insert_modsig");
                }
                else
                {
                    auto &_AGENTA_SENSINGCONNCTIONS = _MODSIG_AGENTA_SENSINGCONNCTIONS_itor->second;
                    const auto connection_key = gaeacomm::make_sensing_connection_key(*pData);
                    auto _AGENTA_SENSINGCONNCTIONS_itor = _AGENTA_SENSINGCONNCTIONS.find(connection_key);
                    if(_AGENTA_SENSINGCONNCTIONS_itor == _AGENTA_SENSINGCONNCTIONS.end())
                    {
                        _AGENTA_SENSINGCONNCTIONS.insert(std::make_pair(connection_key, *pData));
                        cache_written = true;
                        cache_action = QStringLiteral("insert_aid");
                    }
                    else
                    {
                        _AGENTA_SENSINGCONNCTIONS_itor->second = *pData;
                        cache_written = true;
                        cache_action = QStringLiteral("update_aid");
                    }
                }
            }
            else
            {
                AGENTA_SENSINGCONNCTIONS _AGENTA_SENSINGCONNCTIONS;
                _AGENTA_SENSINGCONNCTIONS.insert(std::make_pair(gaeacomm::make_sensing_connection_key(*pData), *pData));

                MODSIG_AGENTA_SENSINGCONNCTIONS _MODSIG_AGENTA_SENSINGCONNCTIONS;
                _MODSIG_AGENTA_SENSINGCONNCTIONS.insert(std::make_pair(pData->modsig_, std::move(_AGENTA_SENSINGCONNCTIONS)));

                pdst->insert(ac, pData->agnt_bid_);
                ac->second = std::move(_MODSIG_AGENTA_SENSINGCONNCTIONS);
                cache_written = true;
                cache_action = QStringLiteral("insert_bid");
            }

        }
        else
        {
            cache_action = QStringLiteral("missing_concurrent_cache");
        }
#else
        QWriteLocker locker(&m_sensingconnections_mutex);
        auto _agentb_modsig_agenta_sensingconnections_itor = m_sensingconnections.find(pData->agnt_bid_);
        if(_agentb_modsig_agenta_sensingconnections_itor  == m_sensingconnections.end())
        {
            AGENTA_SENSINGCONNCTIONS _AGENTA_SENSINGCONNCTIONS;
            _AGENTA_SENSINGCONNCTIONS.insert(std::make_pair(gaeacomm::make_sensing_connection_key(*pData), *pData));

            MODSIG_AGENTA_SENSINGCONNCTIONS _MODSIG_AGENTA_SENSINGCONNCTIONS;
            _MODSIG_AGENTA_SENSINGCONNCTIONS.insert(std::make_pair(pData->modsig_, std::move(_AGENTA_SENSINGCONNCTIONS)));

            m_sensingconnections.insert(std::make_pair(pData->agnt_bid_, std::move(_MODSIG_AGENTA_SENSINGCONNCTIONS)));
            cache_written = true;
            cache_action = QStringLiteral("insert_bid");
        }
        else
        {
            auto &_MODSIG_AGENTA_SENSINGCONNCTIONS = _agentb_modsig_agenta_sensingconnections_itor->second;
            auto _MODSIG_AGENTA_SENSINGCONNCTIONS_itor = _MODSIG_AGENTA_SENSINGCONNCTIONS.find(pData->modsig_);
            if(_MODSIG_AGENTA_SENSINGCONNCTIONS_itor == _MODSIG_AGENTA_SENSINGCONNCTIONS.end())
            {
                AGENTA_SENSINGCONNCTIONS _AGENTA_SENSINGCONNCTIONS;
                _AGENTA_SENSINGCONNCTIONS.insert(std::make_pair(gaeacomm::make_sensing_connection_key(*pData), *pData));

                _MODSIG_AGENTA_SENSINGCONNCTIONS.insert(std::make_pair(pData->modsig_, std::move(_AGENTA_SENSINGCONNCTIONS)));
                cache_written = true;
                cache_action = QStringLiteral("insert_modsig");
            }
            else
            {
                auto &_AGENTA_SENSINGCONNCTIONS = _MODSIG_AGENTA_SENSINGCONNCTIONS_itor->second;
                const auto connection_key = gaeacomm::make_sensing_connection_key(*pData);
                auto _AGENTA_SENSINGCONNCTIONS_itor = _AGENTA_SENSINGCONNCTIONS.find(connection_key);
                if(_AGENTA_SENSINGCONNCTIONS_itor == _AGENTA_SENSINGCONNCTIONS.end())
                {
                    _AGENTA_SENSINGCONNCTIONS.insert(std::make_pair(connection_key, *pData));
                    cache_written = true;
                    cache_action = QStringLiteral("insert_aid");
                }
                else
                {
                    _AGENTA_SENSINGCONNCTIONS_itor->second = *pData;
                    cache_written = true;
                    cache_action = QStringLiteral("update_aid");
                }
            }
        }
#endif
    }
    if(lavic_should_log_sensing_connection(*pData))
    {
        append_lavic_ooda_chain_log(QStringLiteral("sensing_conn_cache_write"),
                                    QStringLiteral("action=%1 written=%2 %3")
                                        .arg(cache_action)
                                        .arg(cache_written ? 1 : 0)
                                        .arg(describe_sensing_connection(*pData)));
    }

}

void ConnectionChannels::subscribe_updateTargetInfoList_callback(const COMM_CHANNEL_INFO &channel_info, const::msg::ProcessTransInfo::msg_TargetInformationBase *pData)
{
    ::msg::ProcessTransInfo::msg_TargetInformationBase *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetInformationBase *>(pData);

    if(pmsg)
    {
        gaeacomm::TargetInformationBase_ex edgeInfo;
        TargetInformationBase_exDeSerializeProto(edgeInfo,pmsg);
        if(should_trace_gaea841_targetinfo(edgeInfo.target_index_, edgeInfo.agent_bid, edgeInfo.bvalid_))
        {
            std::cout << "[GAEA-841][targetinfo_flow] subscribe_updateTargetInfoList_callback"
                      << " target=" << edgeInfo.target_index_
                      << " agent_bid=" << edgeInfo.agent_bid
                      << " modsig=" << edgeInfo.sensor_modsig_id_
                      << " sensorCoreId=" << edgeInfo.sensor_core_id_
                      << " handling=" << edgeInfo.handling_agnt_ids_hash_key
                      << " sim=" << edgeInfo.rt_target_sim_timestamp
                      << " bvalid=" << (edgeInfo.bvalid_ ? 1 : 0)
                      << std::endl;
        }
        subscribe_updateTargetInfoList(&edgeInfo);
    }
}




void ConnectionChannels::subscribe_updateTargetInfoList(const TargetInformationBase_ex *pData)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    if(nullptr == pData)
    {
        return;
    }
    if(should_trace_gaea841_targetinfo(pData->target_index_, pData->agent_bid, pData->bvalid_))
    {
#ifdef USING_ERASE_INFO
        constexpr int erase_info_enabled = 1;
#else
        constexpr int erase_info_enabled = 0;
#endif
        std::cout << "[GAEA-841][targetinfo_flow] subscribe_updateTargetInfoList"
                  << " target=" << pData->target_index_
                  << " agent_bid=" << pData->agent_bid
                  << " modsig=" << pData->sensor_modsig_id_
                  << " sensorCoreId=" << pData->sensor_core_id_
                  << " handling=" << pData->handling_agnt_ids_hash_key
                  << " sim=" << pData->rt_target_sim_timestamp
                  << " bvalid=" << (pData->bvalid_ ? 1 : 0)
                  << " erase_info_enabled=" << erase_info_enabled
                  << std::endl;
    }
    {

        TARGET_KEY _TARGET_KEY{pData->target_index_,
                               pData->sensor_modsig_id_,
                               pData->sensor_core_id_,
                               pData->agent_bid,
                               pData->iffcode};

        TARGET_KEY _TARGET_KEY_SEARCH_TARGETINDEX_BID_IFFCODE{pData->target_index_,
                                                              0,
                                                              0,
                                                              pData->agent_bid,
                                                              pData->iffcode};

        TARGET_KEY _TARGET_KEY_SEARCH_BID_IFFCODE{0,
                                                  0,
                                                  0,
                                                  pData->agent_bid,
                                                  pData->iffcode};


        TARGET_KEY _TARGET_KEY_SEARCH_TARGETINDEX_MODSIG{pData->target_index_,
                                                         pData->sensor_modsig_id_,
                                                         0,
                                                         0,
                                                         ""};


        if(!pData->bvalid_)
        {
            //移除
            gaeacomm::TargetInformationBase_ex* ptargetinfo = nullptr;
            bool removed_target_info = false;
#ifdef USING_CONCURRENT_HASH_MAP_EX
            {
                tbb::concurrent_hash_map<TARGET_KEY, gaeacomm::TargetInformationBase_ex>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, gaeacomm::TargetInformationBase_ex>*>(m_target_infos_ptr);
                if(pdst)
                {
                    tbb::concurrent_hash_map<TARGET_KEY, gaeacomm::TargetInformationBase_ex>::accessor ac;
                    if(pdst->find(ac, _TARGET_KEY))
                    {
                        ptargetinfo = &ac->second;
                        {
                            tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>* search_dst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>*>(m_target_infos_targetindex_bid_iffcode_ptr);
                            if(search_dst)
                            {
                                remove_search_map_ex(search_dst, _TARGET_KEY_SEARCH_TARGETINDEX_BID_IFFCODE, ptargetinfo);
                            }
                        }
                        {
                            tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>* search_dst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>*>(m_target_infos_bid_iffcode_ptr);
                            if(search_dst)
                            {
                                remove_search_map_ex(search_dst, _TARGET_KEY_SEARCH_BID_IFFCODE, ptargetinfo);
                            }
                        }
                        {
                            tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>* search_dst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>*>(m_target_infos_targetindex_modsig_ptr);
                            if(search_dst)
                            {
                                remove_search_map_ex(search_dst, _TARGET_KEY_SEARCH_TARGETINDEX_MODSIG, ptargetinfo);
                            }
                        }
                        {
                            tbb::concurrent_hash_map<UINT64, std::set<gaeacomm::TargetInformationBase_ex*>>* search_dst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, std::set<gaeacomm::TargetInformationBase_ex*>>*>(m_target_infos_targetindex_ptr);
                            if(search_dst)
                            {
                                remove_search_map_ex(search_dst, pData->target_index_, ptargetinfo);
                            }
                        }
                        {
                            tbb::concurrent_hash_map<UINT64, std::set<gaeacomm::TargetInformationBase_ex*>>* search_dst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, std::set<gaeacomm::TargetInformationBase_ex*>>*>(m_target_infos_modsig_ptr);
                            if(search_dst)
                            {
                                remove_search_map_ex(search_dst, pData->sensor_modsig_id_, ptargetinfo);
                            }
                        }
                        pdst->erase(ac);
                        removed_target_info = true;
                    }
                }
            }
#else
            {
                QWriteLocker target_infos_locker(&m_target_infos_mutex);
                auto _itor = m_target_infos.find(_TARGET_KEY);
                if( _itor != m_target_infos.end())
                {
                    ptargetinfo = &_itor->second;
                    removed_target_info = true;
                }
                {
                    QWriteLocker locker(&m_target_infos_targetindex_bid_iffcode_mutex);
                    remove_search_map(m_target_infos_targetindex_bid_iffcode, _TARGET_KEY_SEARCH_TARGETINDEX_BID_IFFCODE, ptargetinfo);
                }
                {
                    QWriteLocker locker(&m_target_infos_bid_iffcode_mutex);
                    remove_search_map(m_target_infos_bid_iffcode, _TARGET_KEY_SEARCH_BID_IFFCODE, ptargetinfo);
                }
                {
                    QWriteLocker locker(&m_target_infos_targetindex_modsig_mutex);
                    remove_search_map(m_target_infos_targetindex_modsig, _TARGET_KEY_SEARCH_TARGETINDEX_MODSIG, ptargetinfo);
                }
                {
                    QWriteLocker locker(&m_target_infos_targetindex_mutex);
                    remove_search_map(m_target_infos_targetindex, pData->target_index_, ptargetinfo);
                }
                {
                    QWriteLocker locker(&m_target_infos_modsig_mutex);
                    remove_search_map(m_target_infos_modsig, pData->sensor_modsig_id_, ptargetinfo);
                }
                if( _itor != m_target_infos.end())
                {
                    m_target_infos.erase(_itor);
                }
            }
#endif
            append_lavic_ooda_chain_log(QStringLiteral("targetinfo_remove_consume"),
                                        QStringLiteral("target=%1 modsig=%2 sensor_core=%3 bid=%4 fusion_hash=%5 iff=%6 removed=%7")
                                            .arg(pData->target_index_)
                                            .arg(pData->sensor_modsig_id_)
                                            .arg(pData->sensor_core_id_)
                                            .arg(pData->agent_bid)
                                            .arg(pData->handling_agnt_ids_hash_key)
                                            .arg(QString::fromStdString(pData->iffcode))
                                            .arg(removed_target_info ? 1 : 0));
            targetinfo_remove_callback remove_callback;
            {
                QReadLocker locker(&m_targetinfo_remove_callback_mutex);
                remove_callback = m_targetinfo_remove_callback;
            }
            if(remove_callback)
            {
                remove_callback(*pData);
            }
        }
        else
        {
            gaeacomm::TargetInformationBase_ex* ptargetinfo = nullptr;

#ifdef USING_CONCURRENT_HASH_MAP_EX

            {
                tbb::concurrent_hash_map<TARGET_KEY, gaeacomm::TargetInformationBase_ex>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, gaeacomm::TargetInformationBase_ex>*>(m_target_infos_ptr);
                if(pdst)
                {
                    append_map_key_ex(pdst, _TARGET_KEY, *pData);
                    tbb::concurrent_hash_map<TARGET_KEY, gaeacomm::TargetInformationBase_ex>::accessor ac;
                    if(pdst->find(ac,_TARGET_KEY))
                    {
                        ptargetinfo = &ac->second;
                    }
                }
            }
            {
                tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>*>(m_target_infos_targetindex_bid_iffcode_ptr);
                if(pdst)
                {
                    append_search_map_ex(pdst, _TARGET_KEY_SEARCH_TARGETINDEX_BID_IFFCODE, ptargetinfo);
                }
            }
            {
                tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>*>(m_target_infos_bid_iffcode_ptr);
                if(pdst)
                {
                    append_search_map_ex(pdst, _TARGET_KEY_SEARCH_BID_IFFCODE, ptargetinfo);
                }
            }
            {
                tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>*>(m_target_infos_targetindex_modsig_ptr);
                if(pdst)
                {
                    append_search_map_ex(pdst, _TARGET_KEY_SEARCH_TARGETINDEX_MODSIG, ptargetinfo);
                }
            }
            {
                tbb::concurrent_hash_map<UINT64, std::set<gaeacomm::TargetInformationBase_ex*>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, std::set<gaeacomm::TargetInformationBase_ex*>>*>(m_target_infos_targetindex_ptr);
                if(pdst)
                {
                    append_search_map_ex(pdst, pData->target_index_, ptargetinfo);
                }
            }
            {
                tbb::concurrent_hash_map<UINT64, std::set<gaeacomm::TargetInformationBase_ex*>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, std::set<gaeacomm::TargetInformationBase_ex*>>*>(m_target_infos_modsig_ptr);
                if(pdst)
                {
                    append_search_map_ex(pdst, pData->sensor_modsig_id_, ptargetinfo);
                }
            }
#else
            {
                QWriteLocker locker(&m_target_infos_mutex);
                append_map_key(m_target_infos, _TARGET_KEY, *pData);
                ptargetinfo = &m_target_infos.at(_TARGET_KEY);
            }
            {
                QWriteLocker locker(&m_target_infos_targetindex_bid_iffcode_mutex);
                append_search_map(m_target_infos_targetindex_bid_iffcode, _TARGET_KEY_SEARCH_TARGETINDEX_BID_IFFCODE, ptargetinfo);
            }
            {
                QWriteLocker locker(&m_target_infos_bid_iffcode_mutex);
                append_search_map(m_target_infos_bid_iffcode, _TARGET_KEY_SEARCH_BID_IFFCODE, ptargetinfo);
            }
            {
                QWriteLocker locker(&m_target_infos_targetindex_modsig_mutex);
                append_search_map(m_target_infos_targetindex_modsig, _TARGET_KEY_SEARCH_TARGETINDEX_MODSIG, ptargetinfo);
            }
            {
                QWriteLocker locker(&m_target_infos_targetindex_mutex);
                append_search_map(m_target_infos_targetindex, pData->target_index_, ptargetinfo);
            }
            {
                QWriteLocker locker(&m_target_infos_modsig_mutex);
                append_search_map(m_target_infos_modsig, pData->sensor_modsig_id_, ptargetinfo);
            }
#endif


        }
        }

    if(!(m_channelmask & E_TRANS_MSG_TYPE_UPDATETARGETHANDING_AGENTDECT_PUBLISH))
    {
        gaeacomm::TargetHandingInformationBase_agentdetect target_information_agentdetect{
            0,
            true,
            pData->handling_agnt_ids_hash_key,
            pData->target_index_,
            pData->agent_bid,
            pData->iffcode,
            pData->bvalid_
        };
        if(should_trace_gaea841_targetinfo(pData->target_index_, pData->agent_bid, pData->bvalid_))
        {
            std::cout << "[GAEA-841][targetinfo_flow] subscribe_targethanding_agentdetect"
                      << " target=" << pData->target_index_
                      << " agent_bid=" << pData->agent_bid
                      << " handling=" << pData->handling_agnt_ids_hash_key
                      << " bvalid=" << (pData->bvalid_ ? 1 : 0)
                      << std::endl;
        }
        subscribe_TargetHandingInformation_agentdetect(&target_information_agentdetect);
    }
}

void ConnectionChannels::subscribe_Agent_content_callback(const COMM_CHANNEL_INFO &channel_info, const msg::ProcessTransInfo::msg_AgentInfo *pData)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    ::msg::ProcessTransInfo::msg_AgentInfo *pmsg = const_cast<::msg::ProcessTransInfo::msg_AgentInfo *>(pData);

    if(pmsg)
    {
        UINT64 agentid = pmsg->agntid_();
        UINT32 datatype = pmsg->datatype();
#ifdef USING_ERASE_INFO
        //移除
        if (!pData->bvalid_)
        {
            remove_map_key(m_agent_instance_infos, agentid);
        }
        else
#endif
        {
            auto update_data = [&](gaeacomm::agentinfo& _targethandinghandleinfo)
            {
                switch (datatype) {
                case E_AGENT_CONTENT_TYPE_IFFCODE:
                {
                    _targethandinghandleinfo.iffcode = pmsg->datacontent();
                }break;
                case E_AGENT_CONTENT_TYPE_MODSIGINFO_ADD:
                {
                    //key: [sensingmediaid-tmplmodsigid-modsigid]
                    append_map_key(_targethandinghandleinfo.modsig_infos,pmsg->datakey(), std::make_tuple(pmsg->datacontent(), true));
                }break;
                case E_AGENT_CONTENT_TYPE_MODSIGINFO_REMOVE:
                {
                    //key: [sensingmediaid-tmplmodsigid-modsigid]
                    remove_map_key(_targethandinghandleinfo.modsig_infos,pmsg->datakey());
                }break;
                case E_AGENT_CONTENT_TYPE_MODSIGFIELDINFO_ADD:
                {
                    //key: [sensingmediaid-tmplmodsigid-modsigid]
                    append_map_key(_targethandinghandleinfo.modsig_field_infos, pmsg->datakey(), pmsg->datacontent());
                }break;
                case E_AGENT_CONTENT_TYPE_MODSIGFIELDINFO_REMOVE:
                {
                    //key: [sensingmediaid-tmplmodsigid-modsigid]
                    remove_map_key(_targethandinghandleinfo.modsig_field_infos, pmsg->datakey());
                }break;
                case E_AGENT_CONTENT_TYPE_PATTERNDATA:
                {
                    _targethandinghandleinfo.patterndata = pmsg->datacontent();
                }break;
                case E_AGENT_CONTENT_TYPE_AGENTDATA:
                {
                    _targethandinghandleinfo.agentdata = pmsg->datacontent();
                }break;
                case E_AGENT_CONTENT_TYPE_CHILDDATA:
                {
                    append_map_key(_targethandinghandleinfo.m_childs, QString::fromStdString(pmsg->datakey()).toULongLong(), pmsg->datacontent());
                }break;
                case E_AGENT_CONTENT_TYPE_PARENTDATA:
                {
                    append_map_key(_targethandinghandleinfo.m_parents, QString::fromStdString(pmsg->datakey()).toULongLong(), pmsg->datacontent());
                }break;
                case E_AGENT_CONTENT_TYPE_COMMSTACKCONFIG:
                {
                    _targethandinghandleinfo.commstackconfig  = pmsg->datacontent();
                }break;

                default:
                    break;
                }
            };
            /////////////////////////////////////////////////////////////////////////////////////
            // 根据指定targetid / modsig 生成的 hashkey创建  handling_agent_ids hash 关系

#ifdef USING_CONCURRENT_HASH_MAP_EX
            tbb::concurrent_hash_map<UINT64, agentinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, agentinfo>*>(m_agent_instance_infos_ptr);
            if(pdst)
            {
                tbb::concurrent_hash_map<UINT64, agentinfo>::accessor ac;
                if(!pdst->find(ac, agentid))
                {
                    gaeacomm::agentinfo _targethandinghandleinfo;
                    update_data(_targethandinghandleinfo);
                    pdst->insert(ac, agentid);
                    ac->second = std::move(_targethandinghandleinfo);
                }
                else
                {
                    gaeacomm::agentinfo &_targethandinghandleinfo = ac->second;
                    update_data(_targethandinghandleinfo);
                }
            }
#else
            QWriteLocker _locker(&m_agent_instance_infos_mutex);
            auto _targethanding_infos_itor = m_agent_instance_infos.find(agentid);
            if(_targethanding_infos_itor == m_agent_instance_infos.end())
            {
                gaeacomm::agentinfo _targethandinghandleinfo;
                update_data(_targethandinghandleinfo);
                m_agent_instance_infos.insert(std::make_pair(agentid, std::move(_targethandinghandleinfo)));
            }
            else
            {
                gaeacomm::agentinfo &_targethandinghandleinfo = _targethanding_infos_itor->second;
                update_data(_targethandinghandleinfo);
            }
#endif
        }
    }
}

void ConnectionChannels::subscribe_Agent_location_callback(const COMM_CHANNEL_INFO &channel_info, const msg::ProcessTransInfo::msg_AgentLocation *pData)
{
    if(nullptr == pData)
    {
        return;
    }
    EASY_FUNCTION(profiler::colors::BlueGrey)
    ::msg::ProcessTransInfo::msg_AgentLocation *pmsg = const_cast<::msg::ProcessTransInfo::msg_AgentLocation *>(pData);

    if(pmsg)
    {
        UINT64 agentid = pmsg->agntid_();

#ifdef USING_CONCURRENT_HASH_MAP_EX

        tbb::concurrent_hash_map<UINT64, LocationInformationBase>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, LocationInformationBase>*>(m_agent_instance_locationinfos_ptr);
        if(pdst)
        {
            tbb::concurrent_hash_map<UINT64, LocationInformationBase>::accessor ac;
            if(!pdst->find(ac, agentid))
            {
                LocationInformationBase location =LocationInformationBase{pData->rt_target_lon_(),
                    pData->rt_target_lat_(),
                    pData->rt_target_hgt_(),
                    pData->rt_target_ref_(),
                    pData->rt_target_sim_timestamp(),
                    pData->speed(),
                    pData->roll(),
                    pData->pitch(),
                    pData->azimuth(),
                    pData->blocationvalid_()
                };
                pdst->insert(ac, agentid);
                ac->second = std::move(location);
            }
            else
            {
                gaeacomm::LocationInformationBase &location = ac->second;
                location =LocationInformationBase{pData->rt_target_lon_(),
                    pData->rt_target_lat_(),
                    pData->rt_target_hgt_(),
                    pData->rt_target_ref_(),
                    pData->rt_target_sim_timestamp(),
                    pData->speed(),
                    pData->roll(),
                    pData->pitch(),
                    pData->azimuth(),
                    pData->blocationvalid_()
                };
            }
        }


#else
        QWriteLocker _locker(&m_agent_instance_locationinfos_mutex);
        /////////////////////////////////////////////////////////////////////////////////////
        // 根据指定targetid / modsig 生成的 hashkey创建  handling_agent_ids hash 关系
        auto _targethanding_infos_itor = m_agent_instance_locationinfos.find(agentid);
        if(_targethanding_infos_itor == m_agent_instance_locationinfos.end())
        {
            LocationInformationBase location =LocationInformationBase{pData->rt_target_lon_(),
                pData->rt_target_lat_(),
                pData->rt_target_hgt_(),
                pData->rt_target_ref_(),
                pData->rt_target_sim_timestamp(),
                pData->speed(),
                pData->roll(),
                pData->pitch(),
                pData->azimuth(),
                pData->blocationvalid_()
            };
            m_agent_instance_locationinfos.insert(std::make_pair(agentid, std::move(location)));
        }
        else
        {
            gaeacomm::LocationInformationBase &location = _targethanding_infos_itor->second;
            location =LocationInformationBase{pData->rt_target_lon_(),
                pData->rt_target_lat_(),
                pData->rt_target_hgt_(),
                pData->rt_target_ref_(),
                pData->rt_target_sim_timestamp(),
                pData->speed(),
                pData->roll(),
                pData->pitch(),
                pData->azimuth(),
                pData->blocationvalid_()
            };
        }
#endif

    }
}

void ConnectionChannels::subscribe_Simparams_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_SimParams *pData)
{
    if(nullptr == pData)
    {
        return;
    }
    EASY_FUNCTION(profiler::colors::BlueGrey)
    ::msg::ProcessTransInfo::msg_SimParams *pmsg = const_cast<::msg::ProcessTransInfo::msg_SimParams *>(pData);

    if(pmsg)
    {
        QWriteLocker _locker(&m_simparams_mutex);

        m_simparams = simparam{
            pmsg->step_speed(),
            pmsg->step_dt(),
            pmsg->step_interval(),
            pmsg->step_freq(),
            pmsg->one_second_sim_step_second(),
            pmsg->utc_timestamp_begin(),
            pmsg->utc_timestamp_cur(),
            pmsg->physics_timestamp(),
            pmsg->sim_timestamp()
        };
    }
}

void ConnectionChannels::subscribe_Iffcode_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_Iffcode *pData)
{

    if(nullptr == pData)
    {
        return;
    }
    EASY_FUNCTION(profiler::colors::BlueGrey)
    ::msg::ProcessTransInfo::msg_Iffcode *pmsg = const_cast<::msg::ProcessTransInfo::msg_Iffcode *>(pData);

    if(pmsg)
    {
        std::string iffcode = pmsg->iffcode();
#ifdef USING_ERASE_INFO
        //移除
        if (!pData->bvalid_)
        {
            QWriteLocker _locker(&m_iffcodes_mutex);
            remove_map_key(m_iffcode_fusion_id, iffcode);
        }
        else
#endif
        {
            auto update_data = [&](gaeacomm::iffcodeinfo& _targethandinghandleinfo)
            {
                switch (pmsg->datatype()) {
                case E_IFFCODE_CONTENT_TYPE_FUSION_ID:
                {
                    _targethandinghandleinfo.fusion_id =  pmsg->fusionid();
#ifdef USING_CONCURRENT_HASH_MAP_EX
                    tbb::concurrent_hash_map<UINT64, std::string>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, std::string>*>(m_fusion_id_iffcode_ptr);
                    if(pdst)
                    {
                        append_map_key_ex(pdst, pmsg->fusionid(), iffcode);
                    }
#else
                    append_map_key(m_fusion_id_iffcode, pmsg->fusionid(), iffcode);
#endif
                }break;
                case E_IFFCODE_CONTENT_TYPE_AGENT_ADD:
                {
                    append_map_key(_targethandinghandleinfo.iff_agents, pmsg->fusionid(), true);
                }break;
                case E_IFFCODE_CONTENT_TYPE_AGENT_REMOVE:
                {
                    remove_map_key(_targethandinghandleinfo.iff_agents, pmsg->fusionid());
                }break;

                default:
                    break;
                }
            };
#ifdef USING_CONCURRENT_HASH_MAP_EX
            tbb::concurrent_hash_map<std::string, iffcodeinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<std::string, iffcodeinfo>*>(m_iffcode_fusion_id_ptr);
            if(pdst)
            {
                tbb::concurrent_hash_map<std::string, iffcodeinfo>::accessor accessor;
                if(pdst->find(accessor, iffcode))
                {
                    gaeacomm::iffcodeinfo &_targethandinghandleinfo = accessor->second;
                    update_data(_targethandinghandleinfo);
                }
                else
                {
                    gaeacomm::iffcodeinfo _targethandinghandleinfo;
                    update_data(_targethandinghandleinfo);
                    pdst->insert(accessor, iffcode);
                    accessor->second = std::move(_targethandinghandleinfo);
                }
            }
#else
            QWriteLocker _locker(&m_iffcodes_mutex);
            /////////////////////////////////////////////////////////////////////////////////////
            auto _targethanding_infos_itor = m_iffcode_fusion_id.find(iffcode);
            if(_targethanding_infos_itor == m_iffcode_fusion_id.end())
            {
                gaeacomm::iffcodeinfo _targethandinghandleinfo;
                update_data(_targethandinghandleinfo);
                m_iffcode_fusion_id.insert(std::make_pair(iffcode, std::move(_targethandinghandleinfo)));
            }
            else
            {
                gaeacomm::iffcodeinfo &_targethandinghandleinfo = _targethanding_infos_itor->second;
                update_data(_targethandinghandleinfo);
            }
#endif
        }
    }
}


std::vector<double> ConnectionChannels::target_mean_location(const UINT64 &agentbid, const std::string &agent_iffcode, const UINT64 &targetindex)
{
    //获取targethanding 的位置平均
    std::vector<double> location;
    location.resize(5);


    TARGET_KEY _TARGET_KEY_SEARCH_TARGETINDEX_BID_IFFCODE{targetindex,
                                                          0,
                                                          0,
                                                          agentbid,
                                                          agent_iffcode};
#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>*>(m_target_infos_targetindex_bid_iffcode_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>::const_accessor cac;
        if(pdst->find(cac, _TARGET_KEY_SEARCH_TARGETINDEX_BID_IFFCODE))
        {
            auto targets = cac->second;
            int icount = 0;
            for(auto targets_itor = targets.begin(); targets_itor != targets.end(); targets_itor++)
            {
                gaeacomm::TargetInformationBase_ex * pval = *targets_itor;
                if(pval && pval->bvalid_)
                {
                    location[0] += pval->rt_target_lon_;
                    location[1] += pval->rt_target_lat_;
                    location[2] += pval->rt_target_hgt_;
                    location[3] += pval->rt_target_ref_;
                    location[4] += pval->rt_target_sim_timestamp;
                    icount++;
                }
            }

            location[0] = location[0] / icount;
            location[1] = location[1] / icount;
            location[2] = location[2] / icount;
            location[3] = location[3] / icount;
            location[4] = location[4] / icount;
        }
    }
#else
    QReadLocker locker(&m_target_infos_targetindex_bid_iffcode_mutex);
    auto itor = m_target_infos_targetindex_bid_iffcode.find(_TARGET_KEY_SEARCH_TARGETINDEX_BID_IFFCODE);
    if(itor != m_target_infos_targetindex_bid_iffcode.end())
    {
        auto targets = itor->second;
        int icount = 0;
        for(auto targets_itor = targets.begin(); targets_itor != targets.end(); targets_itor++)
        {
            gaeacomm::TargetInformationBase_ex * pval = *targets_itor;
            if(pval && pval->bvalid_)
            {
                location[0] += pval->rt_target_lon_;
                location[1] += pval->rt_target_lat_;
                location[2] += pval->rt_target_hgt_;
                location[3] += pval->rt_target_ref_;
                location[4] += pval->rt_target_sim_timestamp;
                icount++;
            }
        }

        if (icount > 0)
        {
            location[0] = location[0] / icount;
            location[1] = location[1] / icount;
            location[2] = location[2] / icount;
            location[3] = location[3] / icount;
            location[4] = location[4] / icount;
        }
    }
#endif
    return location;
}

std::unordered_map<TARGETHANDING_KEY, std::tuple<LocationInformationBase, std::unordered_set<UINT64> > > ConnectionChannels::get_all_target_handling_id_location(const UINT64 &agentid, const std::string &agent_iffcode)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)

    std::unordered_map<TARGETHANDING_KEY, std::tuple<LocationInformationBase,std::unordered_set<UINT64>>> ret;
    TARGET_KEY _TARGET_KEY_SEARCH_TARGETINDEX_MODSIG{0,
                                                     0,
                                                     0,
                                                     agentid,
                                                     agent_iffcode};

#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>*>(m_target_infos_bid_iffcode_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>::const_accessor cac;
        if(pdst->find(cac, _TARGET_KEY_SEARCH_TARGETINDEX_MODSIG))
        {
            auto _sets = cac->second;
            for(auto _sets_itor = _sets.begin(); _sets_itor != _sets.cend(); _sets_itor++)
            {
                auto ptarget = (*_sets_itor);
                if(ptarget && ptarget->bvalid_)
                {
                    TARGETHANDING_KEY _TARGETHANDING_KEY{ptarget->target_index_,  ptarget->handling_agnt_ids_hash_key};
                    tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>* pdst_targethanding = reinterpret_cast<tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>*>(m_targethanding_infos_ptr);
                    if(pdst_targethanding)
                    {
                        tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>::const_accessor cac_targethanding;

                        if(pdst_targethanding->find(cac_targethanding, _TARGETHANDING_KEY))
                        {
                            const gaeacomm::targethandinghandleinfo& _targethandinghandleinfo = cac_targethanding->second;
                            if(_targethandinghandleinfo.bvalid &&
                                std::get<0>(_targethandinghandleinfo.location).bvalid_ &&
                                std::get<1>(_targethandinghandleinfo.location))
                            {

                                TARGETHANDING_KEY _hash_handling_agnt_ids_hash_key = TARGETHANDING_KEY{ptarget->target_index_, ptarget->handling_agnt_ids_hash_key};
                                auto itor = ret.find(_hash_handling_agnt_ids_hash_key);
                                if(itor  != ret.end())
                                {
                                    std::tuple<LocationInformationBase,std::unordered_set<UINT64>> &info = itor->second;
                                    std::get<0>(info) = std::get<0>(_targethandinghandleinfo.location);
                                    std::unordered_set<UINT64> &targetindexs = std::get<1>(info);
                                    targetindexs.insert(ptarget->target_index_);
                                }
                                else
                                {
                                    std::unordered_set<UINT64> targetindexs;
                                    targetindexs.insert(ptarget->target_index_);
                                    std::tuple<LocationInformationBase,std::unordered_set<UINT64>> info = std::make_tuple(std::get<0>(_targethandinghandleinfo.location), std::move(targetindexs));
                                    ret.insert(std::make_pair(_hash_handling_agnt_ids_hash_key, std::move(info)));
                                }
                            }
                        }
                    }
                }
            }
        }
    }
#else
    QReadLocker locker(&m_target_infos_bid_iffcode_mutex);
    auto itor = m_target_infos_bid_iffcode.find(_TARGET_KEY_SEARCH_TARGETINDEX_MODSIG);
    if(itor != m_target_infos_bid_iffcode.end())
    {
        auto _sets = itor->second;
        for(auto _sets_itor = _sets.begin(); _sets_itor != _sets.cend(); _sets_itor++)
        {
            auto ptarget = (*_sets_itor);
            if(ptarget && ptarget->bvalid_)
            {
                QReadLocker m_targethanding_infos_locker(&m_targethanding_infos_mutex);

                TARGETHANDING_KEY _TARGETHANDING_KEY{ptarget->target_index_,  ptarget->handling_agnt_ids_hash_key};
                auto _targethanding_infos_itor = m_targethanding_infos.find(_TARGETHANDING_KEY);
                if(_targethanding_infos_itor != m_targethanding_infos.end())
                {
                    const gaeacomm::targethandinghandleinfo& _targethandinghandleinfo = _targethanding_infos_itor->second;
                    if(_targethandinghandleinfo.bvalid &&
                        std::get<0>(_targethandinghandleinfo.location).bvalid_ &&
                        std::get<1>(_targethandinghandleinfo.location))
                    {

                        TARGETHANDING_KEY _hash_handling_agnt_ids_hash_key = TARGETHANDING_KEY{ptarget->target_index_, ptarget->handling_agnt_ids_hash_key};
                        auto itor = ret.find(_hash_handling_agnt_ids_hash_key);
                        if(itor  != ret.end())
                        {
                            std::tuple<LocationInformationBase,std::unordered_set<UINT64>> &info = itor->second;
                            std::get<0>(info) = std::get<0>(_targethandinghandleinfo.location);
                            std::unordered_set<UINT64> &targetindexs = std::get<1>(info);
                            targetindexs.insert(ptarget->target_index_);
                        }
                        else
                        {
                            std::unordered_set<UINT64> targetindexs;
                            targetindexs.insert(ptarget->target_index_);
                            std::tuple<LocationInformationBase,std::unordered_set<UINT64>> info = std::make_tuple(std::get<0>(_targethandinghandleinfo.location), std::move(targetindexs));
                            ret.insert(std::make_pair(_hash_handling_agnt_ids_hash_key, std::move(info)));
                        }
                    }
                }
            }
        }
    }
#endif
    return ret;
}

std::unordered_map<TARGETHANDING_KEY,bool> ConnectionChannels::get_all_target_handling_ids(const UINT64 &agentid, const std::string &agent_iffcode)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)

    std::unordered_map<TARGETHANDING_KEY,bool> ret;


    TARGET_KEY _TARGET_KEY_SEARCH_TARGETINDEX_MODSIG{0,
                                                     0,
                                                     0,
                                                     agentid,
                                                     agent_iffcode};
#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>*>(m_target_infos_bid_iffcode_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>::const_accessor cac;
        if(pdst->find(cac, _TARGET_KEY_SEARCH_TARGETINDEX_MODSIG))
        {
            auto _sets = cac->second;
            for(auto _sets_itor = _sets.begin(); _sets_itor != _sets.cend(); _sets_itor++)
            {
                auto ptarget = (*_sets_itor);
                if(ptarget && ptarget->bvalid_)
                {
                    TARGETHANDING_KEY _hash_handling_agnt_ids_hash_key = TARGETHANDING_KEY{ptarget->target_index_, ptarget->handling_agnt_ids_hash_key};
                    ret.insert(std::make_pair(_hash_handling_agnt_ids_hash_key, ptarget->bvalid_));
                }
            }
        }
    }
#else
    QReadLocker locker(&m_target_infos_bid_iffcode_mutex);
    auto itor = m_target_infos_bid_iffcode.find(_TARGET_KEY_SEARCH_TARGETINDEX_MODSIG);
    if(itor != m_target_infos_bid_iffcode.end())
    {
        auto _sets = itor->second;
        for(auto _sets_itor = _sets.begin(); _sets_itor != _sets.cend(); _sets_itor++)
        {
            auto ptarget = (*_sets_itor);
            if(ptarget && ptarget->bvalid_)
            {
                TARGETHANDING_KEY _hash_handling_agnt_ids_hash_key = TARGETHANDING_KEY{ptarget->target_index_, ptarget->handling_agnt_ids_hash_key};
                ret.insert(std::make_pair(_hash_handling_agnt_ids_hash_key, ptarget->bvalid_));
            }
        }
    }
#endif
    return ret;
}

std::optional<LocationInformationBase> ConnectionChannels::get_target_handling_id_location(const quint64 &target_index, const quint64 &handling_agnt_ids_hash_key)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    TARGETHANDING_KEY _TARGETHANDING_KEY{target_index, handling_agnt_ids_hash_key};
#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>*>(m_targethanding_infos_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>::const_accessor cac;
        if(pdst->find(cac, _TARGETHANDING_KEY))
        {
            const gaeacomm::targethandinghandleinfo& _targethandinghandleinfo = cac->second;
            if(_targethandinghandleinfo.bvalid &&
                std::get<0>(_targethandinghandleinfo.location).bvalid_ &&
                std::get<1>(_targethandinghandleinfo.location))
            {
                return std::get<0>(_targethandinghandleinfo.location);
            }
        }
    }
#else
    QReadLocker m_targethanding_infos_locker(&m_targethanding_infos_mutex);

    auto _targethanding_infos_itor = m_targethanding_infos.find(_TARGETHANDING_KEY);
    if(_targethanding_infos_itor != m_targethanding_infos.end())
    {
        const gaeacomm::targethandinghandleinfo& _targethandinghandleinfo = _targethanding_infos_itor->second;
        if(_targethandinghandleinfo.bvalid &&
            std::get<0>(_targethandinghandleinfo.location).bvalid_ &&
            std::get<1>(_targethandinghandleinfo.location))
        {
            return std::get<0>(_targethandinghandleinfo.location);
        }
    }
#endif
    return std::nullopt;
}

std::unordered_map<TARGETHANDING_KEY, std::list<std::tuple<std::string, std::string> > > ConnectionChannels::get_all_target_handling_cognitiveplugin_by_agentdetect(const UINT64 &agentid, const std::string &agent_iffcode)
{
    std::unordered_map<TARGETHANDING_KEY, std::list<std::tuple<std::string, std::string> > > ret;
    TARGET_KEY _TARGET_KEY{0,
                           0,
                           0,
                           agentid,
                           agent_iffcode};

#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<TARGET_KEY, std::unordered_map<TARGETHANDING_KEY, bool>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, std::unordered_map<TARGETHANDING_KEY, bool>>*>(m_agentdetect_targethandings_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<TARGET_KEY, std::unordered_map<TARGETHANDING_KEY, bool>>::const_accessor ac;
        if(pdst->find(ac, _TARGET_KEY))
        {
            const std::unordered_map<TARGETHANDING_KEY, bool> &_targethandings = ac->second;
            auto _targethandings_itor = _targethandings.begin();
            while(_targethandings_itor != _targethandings.end())
            {
                if(_targethandings_itor->second)
                {
                    TARGETHANDING_KEY _TARGETHANDING_KEY{_targethandings_itor->first.target_index, _targethandings_itor->first.fusion_id};
                    tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>* pdst_targethanding = reinterpret_cast<tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>*>(m_targethanding_infos_ptr);
                    if(pdst_targethanding)
                    {
                        tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>::const_accessor cac;
                        if(pdst_targethanding->find(cac, _TARGETHANDING_KEY))
                        {
                            const gaeacomm::targethandinghandleinfo& _targethandinghandleinfo = cac->second;
                            if(_targethandinghandleinfo.bvalid)
                            {
                                const std::unordered_map<std::string, std::tuple<std::string, bool>> &cognitiveplugins = _targethandinghandleinfo.cognitiveplugins;
                                auto cognitiveplugins_itor = cognitiveplugins.begin();
                                while(cognitiveplugins_itor != cognitiveplugins.end())
                                {
                                    if(std::get<1>(cognitiveplugins_itor->second))
                                    {
                                        auto itor = ret.find(_TARGETHANDING_KEY);
                                        if(itor  != ret.end())
                                        {
                                            std::list<std::tuple<std::string, std::string>> &cognitiveplugininfo = itor->second;
                                            cognitiveplugininfo.push_back(std::make_tuple(cognitiveplugins_itor->first, std::get<0>(cognitiveplugins_itor->second)));
                                        }
                                        else
                                        {
                                            std::list<std::tuple<std::string, std::string>> cognitiveplugininfo;
                                            cognitiveplugininfo.push_back(std::make_tuple(cognitiveplugins_itor->first, std::get<0>(cognitiveplugins_itor->second)));
                                            ret.insert(std::make_pair(_TARGETHANDING_KEY, std::move(cognitiveplugininfo)));
                                        }
                                    }
                                    cognitiveplugins_itor++;
                                }
                            }
                        }
                    }
                }
                _targethandings_itor++;
            }
        }
    }
#else
    QReadLocker locker(&m_agentdetect_targethandings_mutex);

    auto _agentdetect_targethandings_itor = m_agentdetect_targethandings.find(_TARGET_KEY);
    if(_agentdetect_targethandings_itor != m_agentdetect_targethandings.end())
    {
        std::unordered_map<TARGETHANDING_KEY, bool> &_targethandings = _agentdetect_targethandings_itor->second;
        auto _targethandings_itor = _targethandings.begin();
        while(_targethandings_itor != _targethandings.end())
        {
            if(_targethandings_itor->second)
            {
                TARGETHANDING_KEY _TARGETHANDING_KEY{_targethandings_itor->first.target_index, _targethandings_itor->first.fusion_id};

                QReadLocker _targethanding_infos_mutexlocker(&m_targethanding_infos_mutex);

                auto _targethanding_infos_itor = m_targethanding_infos.find(_TARGETHANDING_KEY);
                if(_targethanding_infos_itor != m_targethanding_infos.end())
                {
                    if(_targethanding_infos_itor->second.bvalid)
                    {
                        std::unordered_map<std::string, std::tuple<std::string, bool>> &cognitiveplugins = _targethanding_infos_itor->second.cognitiveplugins;
                        auto cognitiveplugins_itor = cognitiveplugins.begin();
                        while(cognitiveplugins_itor != cognitiveplugins.end())
                        {
                            if(std::get<1>(cognitiveplugins_itor->second))
                            {
                                auto itor = ret.find(_TARGETHANDING_KEY);
                                if(itor  != ret.end())
                                {
                                    std::list<std::tuple<std::string, std::string>> &cognitiveplugininfo = itor->second;
                                    cognitiveplugininfo.push_back(std::make_tuple(cognitiveplugins_itor->first, std::get<0>(cognitiveplugins_itor->second)));
                                }
                                else
                                {
                                    std::list<std::tuple<std::string, std::string>> cognitiveplugininfo;
                                    cognitiveplugininfo.push_back(std::make_tuple(cognitiveplugins_itor->first, std::get<0>(cognitiveplugins_itor->second)));
                                    ret.insert(std::make_pair(_TARGETHANDING_KEY, std::move(cognitiveplugininfo)));
                                }
                            }
                            cognitiveplugins_itor++;
                        }
                    }
                }
            }
            _targethandings_itor++;
        }
    }
#endif
    return ret;
}

std::unordered_map<TARGETHANDING_KEY, LocationInformationBase> ConnectionChannels::get_target_handling_id_location(const UINT64 &agentbid, const std::string &agent_iffcode, const UINT64 &targetindex)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)

    std::unordered_map<TARGETHANDING_KEY, LocationInformationBase> ret;

    TARGET_KEY _TARGET_KEY{0,
                           0,
                           0,
                           agentbid,
                           agent_iffcode};
#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<TARGET_KEY, std::unordered_map<TARGETHANDING_KEY, bool>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, std::unordered_map<TARGETHANDING_KEY, bool>>*>(m_agentdetect_targethandings_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<TARGET_KEY, std::unordered_map<TARGETHANDING_KEY, bool>>::const_accessor ac;
        if(pdst->find(ac, _TARGET_KEY))
        {
            const std::unordered_map<TARGETHANDING_KEY, bool> &_targethandings = ac->second;
            auto _targethandings_itor = _targethandings.begin();
            while(_targethandings_itor != _targethandings.end())
            {
                if(_targethandings_itor->first.target_index == targetindex && _targethandings_itor->second)
                {
                    TARGETHANDING_KEY _TARGETHANDING_KEY{_targethandings_itor->first.target_index, _targethandings_itor->first.fusion_id};
                    tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>* pdst_targethanding = reinterpret_cast<tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>*>(m_targethanding_infos_ptr);
                    if(pdst_targethanding)
                    {
                        tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>::const_accessor cac;
                        if(pdst_targethanding->find(cac, _TARGETHANDING_KEY))
                        {
                            const gaeacomm::targethandinghandleinfo& _targethandinghandleinfo = cac->second;
                            if(_targethandinghandleinfo.bvalid)
                            {
                                LocationInformationBase location = std::get<0>(_targethandinghandleinfo.location);
                                auto itor = ret.find(_TARGETHANDING_KEY);
                                if(itor  != ret.end())
                                {
                                    LocationInformationBase &info = itor->second;
                                    info = std::move(location);
                                }
                                else
                                {
                                    ret.insert(std::make_pair(_TARGETHANDING_KEY, std::move(location)));
                                }
                            }
                        }
                    }
                }
                _targethandings_itor++;
            }
        }
    }
#else
    QReadLocker locker(&m_agentdetect_targethandings_mutex);
    auto _agentdetect_targethandings_itor = m_agentdetect_targethandings.find(_TARGET_KEY);
    if(_agentdetect_targethandings_itor != m_agentdetect_targethandings.end())
    {
        std::unordered_map<TARGETHANDING_KEY, bool> &_targethandings = _agentdetect_targethandings_itor->second;
        auto _targethandings_itor = _targethandings.begin();
        while(_targethandings_itor != _targethandings.end())
        {
            if(_targethandings_itor->first.target_index == targetindex && _targethandings_itor->second)
            {
                TARGETHANDING_KEY _TARGETHANDING_KEY{_targethandings_itor->first.target_index, _targethandings_itor->first.fusion_id};

                QReadLocker _targethanding_infos_mutexlocker(&m_targethanding_infos_mutex);
                auto _targethanding_infos_itor = m_targethanding_infos.find(_TARGETHANDING_KEY);
                if(_targethanding_infos_itor != m_targethanding_infos.end())
                {

                    if(_targethanding_infos_itor->second.bvalid)
                    {
                        LocationInformationBase location = std::get<0>(_targethanding_infos_itor->second.location);
                        auto itor = ret.find(_TARGETHANDING_KEY);
                        if(itor  != ret.end())
                        {
                            LocationInformationBase &info = itor->second;
                            info = std::move(location);
                        }
                        else
                        {
                            ret.insert(std::make_pair(_TARGETHANDING_KEY, std::move(location)));
                        }
                    }
                }
            }
            _targethandings_itor++;
        }
    }
#endif
    return ret;
}

std::unordered_map<UINT64, bool> ConnectionChannels::get_target_handling_followagent(const UINT64 &agentbid, const std::string &agent_iffcode, const UINT64 &targetindex)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)

    std::unordered_map<UINT64, bool> ret;

    TARGET_KEY _TARGET_KEY{0,
                           0,
                           0,
                           agentbid,
                           agent_iffcode};


#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<TARGET_KEY, std::unordered_map<TARGETHANDING_KEY, bool>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, std::unordered_map<TARGETHANDING_KEY, bool>>*>(m_agentdetect_targethandings_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<TARGET_KEY, std::unordered_map<TARGETHANDING_KEY, bool>>::const_accessor ac;
        if(pdst->find(ac, _TARGET_KEY))
        {
            const std::unordered_map<TARGETHANDING_KEY, bool> &_targethandings = ac->second;
            auto _targethandings_itor = _targethandings.begin();
            while(_targethandings_itor != _targethandings.end())
            {
                if(_targethandings_itor->first.target_index == targetindex && _targethandings_itor->second)
                {
                    TARGETHANDING_KEY _TARGETHANDING_KEY{_targethandings_itor->first.target_index, _targethandings_itor->first.fusion_id};
                    tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>* pdst_targethanding = reinterpret_cast<tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>*>(m_targethanding_infos_ptr);
                    if(pdst_targethanding)
                    {
                        tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>::const_accessor cac;
                        if(pdst_targethanding->find(cac, _TARGETHANDING_KEY))
                        {
                            const gaeacomm::targethandinghandleinfo& _targethandinghandleinfo = cac->second;
                            if(_targethandinghandleinfo.bvalid)
                            {
                                const std::unordered_map<UINT64, bool>& followagents = _targethandinghandleinfo.followagents;
                                auto followagents_itor = followagents.begin();
                                while(followagents_itor != followagents.end())
                                {
                                    if(followagents_itor->second)
                                    {
                                        append_map_key(ret,followagents_itor->first, followagents_itor->second);
                                    }
                                    followagents_itor++;
                                }
                            }
                        }
                    }
                }
                _targethandings_itor++;
            }
        }
    }
#else
    QReadLocker locker(&m_agentdetect_targethandings_mutex);
    auto _agentdetect_targethandings_itor = m_agentdetect_targethandings.find(_TARGET_KEY);
    if(_agentdetect_targethandings_itor != m_agentdetect_targethandings.end())
    {
        std::unordered_map<TARGETHANDING_KEY, bool> &_targethandings = _agentdetect_targethandings_itor->second;
        auto _targethandings_itor = _targethandings.begin();
        while(_targethandings_itor != _targethandings.end())
        {
            if(_targethandings_itor->first.target_index == targetindex && _targethandings_itor->second)
            {
                TARGETHANDING_KEY _TARGETHANDING_KEY{_targethandings_itor->first.target_index, _targethandings_itor->first.fusion_id};

                QReadLocker _targethanding_infos_mutexlocker(&m_targethanding_infos_mutex);
                auto _targethanding_infos_itor = m_targethanding_infos.find(_TARGETHANDING_KEY);
                if(_targethanding_infos_itor != m_targethanding_infos.end())
                {
                    if(_targethanding_infos_itor->second.bvalid)
                    {
                        std::unordered_map<UINT64, bool>& followagents = _targethanding_infos_itor->second.followagents;
                        auto followagents_itor = followagents.begin();
                        while(followagents_itor != followagents.end())
                        {
                            if(followagents_itor->second)
                            {
                                append_map_key(ret,followagents_itor->first, followagents_itor->second);
                            }
                            followagents_itor++;
                        }
                    }
                }
            }
            _targethandings_itor++;
        }
    }
#endif
    return ret;
}

std::optional<std::unordered_map<UINT64, bool> > ConnectionChannels::get_target_handling_followagent(const quint64 &target_index, const quint64 &handling_agnt_ids_hash_key)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    TARGETHANDING_KEY _TARGETHANDING_KEY{target_index, handling_agnt_ids_hash_key};
#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>*>(m_targethanding_infos_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>::const_accessor cac;
        if(pdst->find(cac, _TARGETHANDING_KEY))
        {
            const gaeacomm::targethandinghandleinfo& _targethandinghandleinfo = cac->second;
            if(_targethandinghandleinfo.bvalid)
            {
                return _targethandinghandleinfo.followagents;
            }
        }
    }
#else
    QReadLocker m_targethanding_infos_locker(&m_targethanding_infos_mutex);

    auto _targethanding_infos_itor = m_targethanding_infos.find(_TARGETHANDING_KEY);
    if(_targethanding_infos_itor != m_targethanding_infos.end())
    {
        const gaeacomm::targethandinghandleinfo& _targethandinghandleinfo = _targethanding_infos_itor->second;
        if(_targethandinghandleinfo.bvalid)
        {
            return _targethandinghandleinfo.followagents;
        }
    }
#endif
    return std::nullopt;
}

TARGETHANDING_INFOS ConnectionChannels::get_all_target_handling_handleinfos(const std::vector<TARGETHANDING_KEY> &querytargethandingids)
{
    TARGETHANDING_INFOS ret;

    /////////////////////////////////////////////////////////////////////////////////////////////////////
    if(querytargethandingids.empty())
    {
#ifdef USING_CONCURRENT_HASH_MAP_EX
        tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>*>(m_targethanding_infos_ptr);
        if(pdst)
        {
            for (tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>::const_iterator it = pdst->begin(); it != pdst->end(); ++it)
            {
                tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>::const_accessor accessor;
                if(pdst->find(accessor, it->first))
                {
                    ret.insert(std::make_pair(accessor->first, accessor->second));
                }
            }
        }
#else

        QReadLocker m_targethanding_infos_locker(&m_targethanding_infos_mutex);
        return m_targethanding_infos;
#endif
    }
    else
    {
        for(int m = 0; m < querytargethandingids.size(); m++)
        {
            const UINT64 &targetIndex = querytargethandingids.at(m).target_index;
            const UINT64 &handingfusionid = querytargethandingids.at(m).fusion_id;

            TARGETHANDING_KEY _TARGETHANDING_KEY{targetIndex, handingfusionid};

#ifdef USING_CONCURRENT_HASH_MAP_EX
            tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>*>(m_targethanding_infos_ptr);
            if(pdst)
            {
                tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>::const_accessor cac;
                if(pdst->find(cac, _TARGETHANDING_KEY))
                {
                    const gaeacomm::targethandinghandleinfo& _targethandinghandleinfo = cac->second;
                    if(!_targethandinghandleinfo.bvalid &&
                        should_trace_gaea841_targetinfo(_TARGETHANDING_KEY.target_index, 0, _targethandinghandleinfo.bvalid))
                    {
                        std::cout << "[GAEA-841][targetinfo_flow] get_targethanding_info"
                                  << " target=" << _TARGETHANDING_KEY.target_index
                                  << " handling=" << _TARGETHANDING_KEY.fusion_id
                                  << " top_bvalid=" << (_targethandinghandleinfo.bvalid ? 1 : 0)
                                  << " location_valid=" << (std::get<0>(_targethandinghandleinfo.location).bvalid_ ? 1 : 0)
                                  << std::endl;
                    }
                    auto itor = ret.find(_TARGETHANDING_KEY);
                    if(itor  != ret.end())
                    {
                        gaeacomm::targethandinghandleinfo &cognitiveplugininfo = itor->second;
                        cognitiveplugininfo = _targethandinghandleinfo;
                    }
                    else
                    {
                        gaeacomm::targethandinghandleinfo cognitiveplugininfo = _targethandinghandleinfo;
                        ret.insert(std::make_pair(_TARGETHANDING_KEY, std::move(cognitiveplugininfo)));
                    }
                }
            }
#else
            QReadLocker m_targethanding_infos_locker(&m_targethanding_infos_mutex);
            auto _targethanding_infos_itor = m_targethanding_infos.find(_TARGETHANDING_KEY);
            if(_targethanding_infos_itor != m_targethanding_infos.end())
            {
                const gaeacomm::targethandinghandleinfo& _targethandinghandleinfo = _targethanding_infos_itor->second;
                if(!_targethandinghandleinfo.bvalid &&
                    should_trace_gaea841_targetinfo(_TARGETHANDING_KEY.target_index, 0, _targethandinghandleinfo.bvalid))
                {
                    std::cout << "[GAEA-841][targetinfo_flow] get_targethanding_info"
                              << " target=" << _TARGETHANDING_KEY.target_index
                              << " handling=" << _TARGETHANDING_KEY.fusion_id
                              << " top_bvalid=" << (_targethandinghandleinfo.bvalid ? 1 : 0)
                              << " location_valid=" << (std::get<0>(_targethandinghandleinfo.location).bvalid_ ? 1 : 0)
                              << std::endl;
                }
                auto itor = ret.find(_TARGETHANDING_KEY);
                if(itor  != ret.end())
                {
                    gaeacomm::targethandinghandleinfo &cognitiveplugininfo = itor->second;
                    cognitiveplugininfo = _targethandinghandleinfo;
                }
                else
                {
                    gaeacomm::targethandinghandleinfo cognitiveplugininfo = _targethandinghandleinfo;
                    ret.insert(std::make_pair(_TARGETHANDING_KEY, std::move(cognitiveplugininfo)));
                }
            }
#endif
        }
    }

    return ret;
}

std::optional<E_THREAT_STATUS> ConnectionChannels::getTargetHandingThreadStatus(const quint64 &target_index, const quint64 &handling_agnt_ids_hash_key)
{
    TARGETHANDING_KEY _TARGETHANDING_KEY{target_index,  handling_agnt_ids_hash_key};

#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>*>(m_targethanding_infos_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>::const_accessor cac;
        if(pdst->find(cac, _TARGETHANDING_KEY))
        {
            const gaeacomm::targethandinghandleinfo& _targethandinghandleinfo = cac->second;
            if(_targethandinghandleinfo.bvalid &&
                std::get<2>(_targethandinghandleinfo.threatstatus))
            {
                const std::string & threatstatus = std::get<0>(_targethandinghandleinfo.threatstatus);
                if(threatstatus ==  THREAT_STR)
                {
                    return gaeacomm::E_THREAT_STATUS_THREAT;
                }
                else if(threatstatus ==  NO_THREAT_STR)
                {
                    return gaeacomm::E_THREAT_STATUS_NOTHREAT;
                }
                else
                {
                    return gaeacomm::E_THREAT_STATUS_UNKNOWN;
                }
            }
        }
    }
#else

    QReadLocker locker(&m_targethanding_infos_mutex);

    auto _targethanding_infos_itor = m_targethanding_infos.find(_TARGETHANDING_KEY);
    if(_targethanding_infos_itor != m_targethanding_infos.end())
    {
        const gaeacomm::targethandinghandleinfo& _targethandinghandleinfo = _targethanding_infos_itor->second;
        if(_targethandinghandleinfo.bvalid &&
            std::get<2>(_targethandinghandleinfo.threatstatus))
        {
            const std::string & threatstatus = std::get<0>(_targethandinghandleinfo.threatstatus);
            if(threatstatus ==  THREAT_STR)
            {
                return gaeacomm::E_THREAT_STATUS_THREAT;
            }
            else if(threatstatus ==  NO_THREAT_STR)
            {
                return gaeacomm::E_THREAT_STATUS_NOTHREAT;
            }
            else
            {
                return gaeacomm::E_THREAT_STATUS_UNKNOWN;
            }
        }
    }
#endif
    return std::nullopt;
}

std::optional<agentinfo> ConnectionChannels::get_agent_info(const UINT64 &_agentid)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<UINT64, agentinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, agentinfo>*>(m_agent_instance_infos_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<UINT64, agentinfo>::const_accessor accessor;
        if(pdst->find(accessor, _agentid))
        {
            return accessor->second;
        }
    }
#else
    QReadLocker _locker(&m_agent_instance_infos_mutex);
    /////////////////////////////////////////////////////////////////////////////////////
    // 根据指定targetid / modsig 生成的 hashkey创建  handling_agent_ids hash 关系
    auto _targethanding_infos_itor = m_agent_instance_infos.find(_agentid);
    if(_targethanding_infos_itor != m_agent_instance_infos.end())
    {
        return _targethanding_infos_itor->second;
    }
#endif
    return std::nullopt;
}

std::optional<LocationInformationBase> ConnectionChannels::get_agent_location(const UINT64 &_agentid)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)

#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<UINT64, LocationInformationBase>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, LocationInformationBase>*>(m_agent_instance_locationinfos_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<UINT64, LocationInformationBase>::const_accessor ac;
        if(pdst->find(ac, _agentid))
        {
            if(ac->second.bvalid_)
            {
                return ac->second;
            }
        }
    }
#else
    QReadLocker _locker(&m_agent_instance_locationinfos_mutex);
    /////////////////////////////////////////////////////////////////////////////////////
    // 根据指定targetid / modsig 生成的 hashkey创建  handling_agent_ids hash 关系
    auto _targethanding_infos_itor = m_agent_instance_locationinfos.find(_agentid);
    if(_targethanding_infos_itor != m_agent_instance_locationinfos.end())
    {
        if(_targethanding_infos_itor->second.bvalid_)
        {
            return _targethanding_infos_itor->second;
        }
    }
#endif
    return std::nullopt;
}

std::optional<std::string> ConnectionChannels::get_agent_iffcode(const UINT64 &_agentid)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<UINT64, agentinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, agentinfo>*>(m_agent_instance_infos_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<UINT64, agentinfo>::const_accessor accessor;
        if(pdst->find(accessor, _agentid))
        {
            return accessor->second.iffcode;
        }
    }
#else
    QReadLocker _locker(&m_agent_instance_infos_mutex);
    /////////////////////////////////////////////////////////////////////////////////////
    // 根据指定targetid / modsig 生成的 hashkey创建  handling_agent_ids hash 关系
    auto _targethanding_infos_itor = m_agent_instance_infos.find(_agentid);
    if(_targethanding_infos_itor != m_agent_instance_infos.end())
    {
        return _targethanding_infos_itor->second.iffcode;
    }
#endif
    return std::nullopt;
}


std::optional<std::string> ConnectionChannels::get_agent_commstackconfig(const UINT64 &_agentid)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<UINT64, agentinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, agentinfo>*>(m_agent_instance_infos_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<UINT64, agentinfo>::const_accessor accessor;
        if(pdst->find(accessor, _agentid))
        {
            return accessor->second.commstackconfig;
        }
    }
#else
    QReadLocker _locker(&m_agent_instance_infos_mutex);
    /////////////////////////////////////////////////////////////////////////////////////
    auto _targethanding_infos_itor = m_agent_instance_infos.find(_agentid);
    if(_targethanding_infos_itor != m_agent_instance_infos.end())
    {
        return _targethanding_infos_itor->second.commstackconfig;
    }
#endif
    return std::nullopt;
}


std::optional<std::string> ConnectionChannels::get_agent_patterndata(const UINT64 &_agentid)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<UINT64, agentinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, agentinfo>*>(m_agent_instance_infos_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<UINT64, agentinfo>::const_accessor accessor;
        if(pdst->find(accessor, _agentid))
        {
            return accessor->second.patterndata;
        }
    }
#else
    QReadLocker _locker(&m_agent_instance_infos_mutex);
    /////////////////////////////////////////////////////////////////////////////////////
    auto _targethanding_infos_itor = m_agent_instance_infos.find(_agentid);
    if(_targethanding_infos_itor != m_agent_instance_infos.end())
    {
        return _targethanding_infos_itor->second.patterndata;
    }
#endif
    return std::nullopt;
}


std::optional<std::string> ConnectionChannels::get_agent_agentdata(const UINT64 &_agentid)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<UINT64, agentinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, agentinfo>*>(m_agent_instance_infos_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<UINT64, agentinfo>::const_accessor accessor;
        if(pdst->find(accessor, _agentid))
        {
            return accessor->second.agentdata;
        }
    }
#else
    QReadLocker _locker(&m_agent_instance_infos_mutex);
    /////////////////////////////////////////////////////////////////////////////////////
    auto _targethanding_infos_itor = m_agent_instance_infos.find(_agentid);
    if(_targethanding_infos_itor != m_agent_instance_infos.end())
    {
        return _targethanding_infos_itor->second.agentdata;
    }
#endif
    return std::nullopt;
}

std::optional<std::unordered_map<std::string, std::tuple<std::string, bool> > > ConnectionChannels::get_agent_mosigs(const UINT64 &_agentid)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<UINT64, agentinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, agentinfo>*>(m_agent_instance_infos_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<UINT64, agentinfo>::const_accessor accessor;
        if(pdst->find(accessor, _agentid))
        {
            return accessor->second.modsig_infos;
        }
    }
#else
    QReadLocker _locker(&m_agent_instance_infos_mutex);
    /////////////////////////////////////////////////////////////////////////////////////
    auto _targethanding_infos_itor = m_agent_instance_infos.find(_agentid);
    if(_targethanding_infos_itor != m_agent_instance_infos.end())
    {
        return _targethanding_infos_itor->second.modsig_infos;
    }
#endif
    return std::nullopt;
}

std::optional<std::unordered_map<std::string,std::string>> ConnectionChannels::get_agent_modsig_fields(const UINT64 &_agentid)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<UINT64, agentinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, agentinfo>*>(m_agent_instance_infos_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<UINT64, agentinfo>::const_accessor accessor;
        if(pdst->find(accessor, _agentid))
        {
            return accessor->second.modsig_field_infos;
        }
    }
#else
    QReadLocker _locker(&m_agent_instance_infos_mutex);
    /////////////////////////////////////////////////////////////////////////////////////
    auto _targethanding_infos_itor = m_agent_instance_infos.find(_agentid);
    if(_targethanding_infos_itor != m_agent_instance_infos.end())
    {
        return _targethanding_infos_itor->second.modsig_field_infos;
    }
#endif
    return std::nullopt;
}

std::optional<std::unordered_map<UINT64,std::string>> ConnectionChannels::get_agent_childs(const UINT64 &_agentid)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<UINT64, agentinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, agentinfo>*>(m_agent_instance_infos_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<UINT64, agentinfo>::const_accessor accessor;
        if(pdst->find(accessor, _agentid))
        {
            return accessor->second.m_childs;
        }
    }
#else
    QReadLocker _locker(&m_agent_instance_infos_mutex);
    /////////////////////////////////////////////////////////////////////////////////////
    auto _targethanding_infos_itor = m_agent_instance_infos.find(_agentid);
    if(_targethanding_infos_itor != m_agent_instance_infos.end())
    {
        return _targethanding_infos_itor->second.m_childs;
    }
#endif
    return std::nullopt;
}

std::optional<std::unordered_map<UINT64,std::string>> ConnectionChannels::get_agent_parents(const UINT64 &_agentid)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<UINT64, agentinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, agentinfo>*>(m_agent_instance_infos_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<UINT64, agentinfo>::const_accessor accessor;
        if(pdst->find(accessor, _agentid))
        {
            return accessor->second.m_parents;
        }
    }
#else
    QReadLocker _locker(&m_agent_instance_infos_mutex);
    /////////////////////////////////////////////////////////////////////////////////////
    auto _targethanding_infos_itor = m_agent_instance_infos.find(_agentid);
    if(_targethanding_infos_itor != m_agent_instance_infos.end())
    {
        return _targethanding_infos_itor->second.m_parents;
    }
#endif
    return std::nullopt;
}

bool ConnectionChannels::is_agent_attached(const UINT64 &_agentid)
{
    auto parents = get_agent_parents(_agentid);
    if(parents.has_value())
    {

        for(auto attachparentitor = parents.value().begin(); attachparentitor != parents.value().end(); attachparentitor++)
        {
            auto jsonobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(attachparentitor->second));
            bool bAttach = jsonobj.value("attachstatus").toBool();
            if(bAttach)
            {
                return true;
            }
        }
    }
    return false;
}

LocationInformationBase ConnectionChannels::get_locationinfo(const quint64 &agent_bid,
                                                             const std::string &agent_iffcode,
                                                             const quint64 &target_index_,
                                                             const quint64 &handling_agnt_ids_hash_key,
                                                             const double &rt_sense_lon,
                                                             const double &rt_sense_lat,
                                                             const double &rt_sense_hgt,
                                                             const int &rt_sense_ref,
                                                             const double &rt_sense_sim_timestamp)
{
    //获取targethanding 的位置平均
    std::vector<double> location = target_mean_location(agent_bid, agent_iffcode, target_index_);

    LocationInformationBase _locationinfo;
    _locationinfo.rt_target_lon_ = location[0];
    _locationinfo.rt_target_lat_ = location[1];
    _locationinfo.rt_target_hgt_ = location[2];
    _locationinfo.rt_target_ref_ = location[3];
    _locationinfo.rt_target_sim_timestamp = location[4];
    _locationinfo.bvalid_ = false;
    _locationinfo.speed = 0.0;
    _locationinfo.roll = 0.0;
    _locationinfo.pitch = 0.0;
    _locationinfo.azimuth = 0.0;
    {


        /////////////////////////////////////////////////////////////////////////////////////
        //刷新【 handing id 】 的位置关系
        auto calc_dist=[](const double &lat1, const double &lon1, const double &lat2, const double &lon2)->double{
            double radLat1 = (lat1)* M_PI / 180.0;
            double radLat2 = (lat2)* M_PI / 180.0;
            double a = radLat1 - radLat2;
            double b = (lon1)* M_PI / 180.0 - (lon2)* M_PI / 180.0;
            double s = 2 * asin(sqrt(pow(sin(a / 2), 2) + cos(radLat1) * cos(radLat2) * pow(sin(b / 2), 2)));
            s = s * (6371007.180918475L);
            s = round(s * 10000) / 10000;
            return s;
        };

        // 计算方位角函数
        auto calculateBearing=[](double lat1, double lon1, double lat2, double lon2)->double{
            double phi1 = (lat1)* M_PI / 180.0;
            double phi2 = (lat2)* M_PI / 180.0;
            double lambda1 = (lon1)* M_PI / 180.0;
            double lambda2 = (lon2)* M_PI / 180.0;

            double deltaLambda = lambda2 - lambda1;

            // 使用 atan2 计算反正切，并将结果转换为角度
            double y = sin(deltaLambda) * cos(phi2);
            double x = cos(phi1) * sin(phi2) - sin(phi1) * cos(phi2) * cos(deltaLambda);
            double bearing = atan2(y, x);

            // 将弧度转换为角度
            bearing = bearing * 180.0 / M_PI;

            // 将角度转换为0到360度的范围
            if (bearing < 0) {
                bearing += 360.0;
            }

            return bearing;
        };
        /////////////////////////////////////////////////////////////////////////////////////

        if(fabs(location[0] - 0.0) > EPSILON_7 &&
            fabs(location[1] - 0.0) > EPSILON_7 &&
            fabs(location[4] - 0.0) > EPSILON_7)
        {
            _locationinfo.rt_target_lon_ = location[0];
            _locationinfo.rt_target_lat_ = location[1];
            _locationinfo.rt_target_hgt_ = location[2];
            _locationinfo.rt_target_ref_ = location[3];
            _locationinfo.rt_target_sim_timestamp = location[4];
            _locationinfo.bvalid_ = true;
            _locationinfo.speed = 0.0;
            _locationinfo.roll = 0.0;
            _locationinfo.pitch = 0.0;
            _locationinfo.azimuth = 0.0;

            {
                TARGETHANDING_KEY _TARGETHANDING_KEY{target_index_,  handling_agnt_ids_hash_key};
#ifdef USING_CONCURRENT_HASH_MAP_EX
                tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>*>(m_targethanding_infos_ptr);
                if(pdst)
                {
                    tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>::const_accessor cac;
                    if(pdst->find(cac, _TARGETHANDING_KEY))
                    {
                        const gaeacomm::targethandinghandleinfo& _targethandinghandleinfo = cac->second;
                        if(_targethandinghandleinfo.bvalid &&
                            std::get<0>(_targethandinghandleinfo.location).bvalid_ &&
                            std::get<1>(_targethandinghandleinfo.location))
                        {
                            const LocationInformationBase  &locationval = std::get<0>(_targethandinghandleinfo.location);
                            double diff_time = _locationinfo.rt_target_sim_timestamp - locationval.rt_target_sim_timestamp;
                            double _distance = calc_dist(_locationinfo.rt_target_lat_,
                                                         _locationinfo.rt_target_lon_,
                                                         locationval.rt_target_lat_,
                                                         locationval.rt_target_lon_);

                            if(fabs(diff_time - 0.0) > EPSILON_7)
                            {
                                _locationinfo.speed  = _distance / diff_time;
                            }

                            _locationinfo.azimuth = calculateBearing(locationval.rt_target_lat_,
                                                                     locationval.rt_target_lon_,
                                                                     _locationinfo.rt_target_lat_,
                                                                     _locationinfo.rt_target_lon_);
                            //                std::cout.precision(17);
                            //                std::cout<<"***********************\n";
                            //                std::cout<<"_lat "<< rt_target_lat<<" _lon "<< rt_target_lon<<" sim_time "<<rt_target_sim_timestamp<<"\n";
                            //                std::cout<<"_lat "<< _locationinfo.rt_target_lat_<<" _lon "<< _locationinfo.rt_target_lon_<<" sim_time "<<_locationinfo.rt_target_sim_timestamp<<"\n";
                            //                std::cout<<"handing_location_lat "<< locationval.rt_target_lat_<<" handing_location_lon "<< locationval.rt_target_lon_<<" sim_time "<<locationval.rt_target_sim_timestamp<<"\n";
                            //                std::cout<<"_speed "<< _locationinfo.speed<<"\n";
                            //                std::cout<<"_azimuth "<< _locationinfo.azimuth<<"\n";
                            //                std::cout<<"distance "<< _distance<<" diff_time "<<diff_time<<"\n";
                            //                std::cout<<"***********************\n";
                        }
                    }
                }
#else
                QReadLocker locker(&m_targethanding_infos_mutex);

                auto _targethanding_infos_itor = m_targethanding_infos.find(_TARGETHANDING_KEY);
                if(_targethanding_infos_itor != m_targethanding_infos.end())
                {
                    const gaeacomm::targethandinghandleinfo& _targethandinghandleinfo = _targethanding_infos_itor->second;
                    if(_targethandinghandleinfo.bvalid &&
                        std::get<0>(_targethandinghandleinfo.location).bvalid_ &&
                        std::get<1>(_targethandinghandleinfo.location))
                    {
                        const LocationInformationBase  &locationval = std::get<0>(_targethandinghandleinfo.location);
                        double diff_time = _locationinfo.rt_target_sim_timestamp - locationval.rt_target_sim_timestamp;
                        double _distance = calc_dist(_locationinfo.rt_target_lat_,
                                                     _locationinfo.rt_target_lon_,
                                                     locationval.rt_target_lat_,
                                                     locationval.rt_target_lon_);

                        if(fabs(diff_time - 0.0) > EPSILON_7)
                        {
                            _locationinfo.speed  = _distance / diff_time;
                        }

                        _locationinfo.azimuth = calculateBearing(locationval.rt_target_lat_,
                                                                 locationval.rt_target_lon_,
                                                                 _locationinfo.rt_target_lat_,
                                                                 _locationinfo.rt_target_lon_);
                        //                std::cout.precision(17);
                        //                std::cout<<"***********************\n";
                        //                std::cout<<"_lat "<< rt_target_lat<<" _lon "<< rt_target_lon<<" sim_time "<<rt_target_sim_timestamp<<"\n";
                        //                std::cout<<"_lat "<< _locationinfo.rt_target_lat_<<" _lon "<< _locationinfo.rt_target_lon_<<" sim_time "<<_locationinfo.rt_target_sim_timestamp<<"\n";
                        //                std::cout<<"handing_location_lat "<< locationval.rt_target_lat_<<" handing_location_lon "<< locationval.rt_target_lon_<<" sim_time "<<locationval.rt_target_sim_timestamp<<"\n";
                        //                std::cout<<"_speed "<< _locationinfo.speed<<"\n";
                        //                std::cout<<"_azimuth "<< _locationinfo.azimuth<<"\n";
                        //                std::cout<<"distance "<< _distance<<" diff_time "<<diff_time<<"\n";
                        //                std::cout<<"***********************\n";
                    }
                }
#endif
            }

        }
    }

    return _locationinfo;
}
void ConnectionChannels::subscribe_TargetHandingInformation_content_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_content *pData)
{
    if(nullptr == pData)
    {
        return;
    }
    ::msg::ProcessTransInfo::msg_TargetHandingInformation_content *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetHandingInformation_content *>(pData);

    if(pmsg)
    {
        gaeacomm::TargetHandingInformationBase_content _TargetHandingInformationBase;
        TargetHandingInformationBase_content_DeSerializeProto(_TargetHandingInformationBase, pmsg);
        subscribe_TargetHandingInformation_content(&_TargetHandingInformationBase);
    }
}


void ConnectionChannels::subscribe_TargetHandingInformation_threatstatus_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus *pData)
{
    if(nullptr == pData)
    {
        return;
    }
    ::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus *>(pData);

    if(pmsg)
    {
        gaeacomm::TargetHandingInformationBase_threatstatus _TargetHandingInformationBase;
        TargetHandingInformationBase_threatstatus_DeSerializeProto(_TargetHandingInformationBase, pmsg);
        subscribe_TargetHandingInformation_threatstatus(&_TargetHandingInformationBase);
    }
}

void ConnectionChannels::subscribe_TargetHandingInformation_agentdetect_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct *pData)
{
    if(nullptr == pData)
    {
        return;
    }
    ::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct *>(pData);

    if(pmsg)
    {
        gaeacomm::TargetHandingInformationBase_agentdetect _TargetHandingInformationBase;
        TargetHandingInformationBase_agentdetect_DeSerializeProto(_TargetHandingInformationBase, pmsg);
        subscribe_TargetHandingInformation_agentdetect(&_TargetHandingInformationBase);
    }
}

void ConnectionChannels::subscribe_TargetHandingInformation_followagent_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent *pData)
{
    if(nullptr == pData)
    {
        return;
    }
    ::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent *>(pData);

    if(pmsg)
    {
        gaeacomm::TargetHandingInformationBase_followagent _TargetHandingInformationBase;
        TargetHandingInformationBase_followagent_DeSerializeProto(_TargetHandingInformationBase, pmsg);
        subscribe_TargetHandingInformation_followagent(&_TargetHandingInformationBase, LocationInformationBase());
    }
}

void ConnectionChannels::subscribe_TargetHandingInformation_cognitiveplugin_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin *pData)
{
    if(nullptr == pData)
    {
        return;
    }
    ::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin *>(pData);

    if(pmsg)
    {
        gaeacomm::TargetHandingInformationBase_cognitiveplugin _TargetHandingInformationBase;
        TargetHandingInformationBase_cognitiveplugin_DeSerializeProto(_TargetHandingInformationBase, pmsg);
        subscribe_TargetHandingInformation_cognitiveplugin(&_TargetHandingInformationBase);
    }
}


void ConnectionChannels::subscribe_TargetHandingInformation_content(const gaeacomm::TargetHandingInformationBase_content *pData)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    if(nullptr == pData)
    {
        return;
    }
    TARGETHANDING_KEY _TARGETHANDING_KEY{pData->targetindex,  pData->handling_agnt_ids_hash_key};
    if(should_trace_gaea841_targetinfo(pData->targetindex, 0, pData->bvalid_))
    {
        std::cout << "[GAEA-841][targetinfo_flow] subscribe_targethanding_content"
                  << " target=" << pData->targetindex
                  << " handling=" << pData->handling_agnt_ids_hash_key
                  << " content_bvalid=" << (pData->bvalid_ ? 1 : 0)
                  << " location_valid=" << (pData->blocationvalid_ ? 1 : 0)
                  << " sim=" << pData->rt_target_sim_timestamp
                  << std::endl;
    }


#ifdef USING_ERASE_INFO
    //移除
    if (!pData->bvalid_)
    {
        remove_map_key(m_targethanding_infos, _TARGETHANDING_KEY);
    }
    else
#endif
    {
#ifdef USING_CONCURRENT_HASH_MAP_EX
        tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>*>(m_targethanding_infos_ptr);
        if(pdst)
        {
            tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>::accessor cac;
            if(pdst->find(cac, _TARGETHANDING_KEY))
            {
                gaeacomm::targethandinghandleinfo &_targethandinghandleinfo = cac->second;
                if(pData->bvalid_)
                {
                    std::get<1>(_targethandinghandleinfo.location) = pData->location_type;
                    if(std::get<1>(_targethandinghandleinfo.location))
                    {
                        std::get<0>(_targethandinghandleinfo.location) = LocationInformationBase{pData->rt_target_lon_,
                            pData->rt_target_lat_,
                            pData->rt_target_hgt_,
                            pData->rt_target_ref_,
                            pData->rt_target_sim_timestamp,
                            pData->speed,
                            pData->roll,
                            pData->pitch,
                            pData->azimuth,
                            pData->bvalid_
                        };
                    }
                }
                else
                {
                    std::get<1>(_targethandinghandleinfo.location) = pData->location_type;
                    std::get<0>(_targethandinghandleinfo.location).bvalid_ = false;
                }
                _targethandinghandleinfo.bvalid = pData->bvalid_;
            }
            else
            {
                gaeacomm::targethandinghandleinfo _targethandinghandleinfo;
                _targethandinghandleinfo.bvalid = pData->bvalid_;
                LocationInformationBase _LocationInformationBase{pData->rt_target_lon_,
                    pData->rt_target_lat_,
                    pData->rt_target_hgt_,
                    pData->rt_target_ref_,
                    pData->rt_target_sim_timestamp,
                    pData->speed,
                    pData->roll,
                    pData->pitch,
                    pData->azimuth,
                    pData->bvalid_
                };
                _targethandinghandleinfo.location = std::make_tuple(std::move(_LocationInformationBase), pData->location_type);
                pdst->insert(cac, _TARGETHANDING_KEY);
                cac->second = std::move(_targethandinghandleinfo);
            }
        }
#else
        QWriteLocker _targethanding_infos_locker(&m_targethanding_infos_mutex);
        /////////////////////////////////////////////////////////////////////////////////////
        // 根据指定targetid / modsig 生成的 hashkey创建  handling_agent_ids hash 关系
        auto _targethanding_infos_itor = m_targethanding_infos.find(_TARGETHANDING_KEY);
        if(_targethanding_infos_itor == m_targethanding_infos.end())
        {
            gaeacomm::targethandinghandleinfo _targethandinghandleinfo;
            _targethandinghandleinfo.bvalid = pData->bvalid_;
            LocationInformationBase _LocationInformationBase{pData->rt_target_lon_,
                pData->rt_target_lat_,
                pData->rt_target_hgt_,
                pData->rt_target_ref_,
                pData->rt_target_sim_timestamp,
                pData->speed,
                pData->roll,
                pData->pitch,
                pData->azimuth,
                pData->bvalid_
            };
            _targethandinghandleinfo.location = std::make_tuple(std::move(_LocationInformationBase), pData->location_type);
            m_targethanding_infos.insert(std::make_pair(_TARGETHANDING_KEY, std::move(_targethandinghandleinfo)));
        }
        else
        {
            gaeacomm::targethandinghandleinfo &_targethandinghandleinfo = _targethanding_infos_itor->second;
            if(pData->bvalid_)
            {
                std::get<1>(_targethandinghandleinfo.location) = pData->location_type;
                if(std::get<1>(_targethandinghandleinfo.location))
                {
                    std::get<0>(_targethandinghandleinfo.location) = LocationInformationBase{pData->rt_target_lon_,
                        pData->rt_target_lat_,
                        pData->rt_target_hgt_,
                        pData->rt_target_ref_,
                        pData->rt_target_sim_timestamp,
                        pData->speed,
                        pData->roll,
                        pData->pitch,
                        pData->azimuth,
                        pData->bvalid_
                    };
                }
            }
            else
            {
                std::get<1>(_targethandinghandleinfo.location) = pData->location_type;
                std::get<0>(_targethandinghandleinfo.location).bvalid_ = false;
            }
            _targethandinghandleinfo.bvalid = pData->bvalid_;
        }
#endif
    }
}

void ConnectionChannels::subscribe_TargetHandingInformation_threatstatus(const TargetHandingInformationBase_threatstatus *pData)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    if(nullptr == pData)
    {
        return;
    }

    TARGETHANDING_KEY _TARGETHANDING_KEY{pData->targetindex,  pData->handling_agnt_ids_hash_key};
#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>*>(m_targethanding_infos_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>::accessor cac;
        if(pdst->find(cac, _TARGETHANDING_KEY))
        {
            gaeacomm::targethandinghandleinfo& _targethandinghandleinfo = cac->second;
            auto &threatstatusinfo = _targethandinghandleinfo.threatstatus;
            if( pData->threatstatus == UNKNOWN_STR)
            {
                if(std::get<0>(threatstatusinfo) == UNKNOWN_STR)
                {
                    if(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs() - std::get<1>(threatstatusinfo) > SettingsConfig::getInstance().iff_begin_timeinterval())
                    {
                        //                    std::cout<<" parse targethanding threat staus cost **************************************************************************"<<pData->targetindex<<" "<<pData->handling_agnt_ids_hash_key<<" "<<(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs() - std::get<1>(threatstatusinfo) )<<" ms\n";
                        //std::get<0>(threatstatusinfo) = std::string(THREAT_STR);
                    }
                }
            }
            else
            {
                //            if(std::get<0>(threatstatusinfo) == UNKNOWN_STR)
                //            {
                //                std::cout<<" parse targethanding threat staus cost ------------------- "<<pData->threatstatus<<" "<<SettingsConfig::getInstance().iff_begin_timeinterval()<<" -------------------------------------------------"<<pData->targetindex<<" "<<pData->handling_agnt_ids_hash_key<<" "<<(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs() - std::get<1>(threatstatusinfo) )<<" ms\n";
                //            }

                std::get<0>(threatstatusinfo) = pData->threatstatus;
            }
            std::get<2>(threatstatusinfo) = pData->threatstatus_type;
        }
        else
        {
            gaeacomm::targethandinghandleinfo _targethandinghandleinfo;
            auto &threatstatusinfo = _targethandinghandleinfo.threatstatus;
            std::get<0>(threatstatusinfo) = pData->threatstatus;
            std::get<2>(threatstatusinfo) = pData->threat_begin_timestamp;
            std::get<2>(threatstatusinfo) = pData->threatstatus_type;
            pdst->insert(cac, _TARGETHANDING_KEY);
            cac->second = std::move(_targethandinghandleinfo);
        }
    }
#else
    QWriteLocker locker(&m_targethanding_infos_mutex);
    auto _targethanding_infos_itor = m_targethanding_infos.find(_TARGETHANDING_KEY);
    if(_targethanding_infos_itor == m_targethanding_infos.end())
    {
        gaeacomm::targethandinghandleinfo _targethandinghandleinfo;
        auto &threatstatusinfo = _targethandinghandleinfo.threatstatus;
        std::get<0>(threatstatusinfo) = pData->threatstatus;
        std::get<2>(threatstatusinfo) = pData->threat_begin_timestamp;
        std::get<2>(threatstatusinfo) = pData->threatstatus_type;
        m_targethanding_infos.insert(std::make_pair(_TARGETHANDING_KEY, std::move(_targethandinghandleinfo)));
    }
    else
    {
        gaeacomm::targethandinghandleinfo& _targethandinghandleinfo = _targethanding_infos_itor->second;
        auto &threatstatusinfo = _targethandinghandleinfo.threatstatus;
        if( pData->threatstatus == UNKNOWN_STR)
        {
            if(std::get<0>(threatstatusinfo) == UNKNOWN_STR)
            {
                if(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs() - std::get<1>(threatstatusinfo) > SettingsConfig::getInstance().iff_begin_timeinterval())
                {
//                    std::cout<<" parse targethanding threat staus cost **************************************************************************"<<pData->targetindex<<" "<<pData->handling_agnt_ids_hash_key<<" "<<(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs() - std::get<1>(threatstatusinfo) )<<" ms\n";
                    //std::get<0>(threatstatusinfo) = std::string(THREAT_STR);
                }
            }
        }
        else
        {
//            if(std::get<0>(threatstatusinfo) == UNKNOWN_STR)
//            {
//                std::cout<<" parse targethanding threat staus cost ------------------- "<<pData->threatstatus<<" "<<SettingsConfig::getInstance().iff_begin_timeinterval()<<" -------------------------------------------------"<<pData->targetindex<<" "<<pData->handling_agnt_ids_hash_key<<" "<<(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs() - std::get<1>(threatstatusinfo) )<<" ms\n";
//            }

            std::get<0>(threatstatusinfo) = pData->threatstatus;
        }
        std::get<2>(threatstatusinfo) = pData->threatstatus_type;
    }
#endif

}

void ConnectionChannels::subscribe_TargetHandingInformation_agentdetect(const gaeacomm::TargetHandingInformationBase_agentdetect *pData)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    if(nullptr == pData)
    {
        return;
    }
    TARGETHANDING_KEY _TARGETHANDING_KEY{pData->targetindex,  pData->handling_agnt_ids_hash_key};
    TARGET_KEY _TARGET_KEY{0,
                           0,
                           0,
                           pData->agentdetect,
                           pData->agentdetectiffcode};
    auto update_agentdetect_status = [&](gaeacomm::targethandinghandleinfo& targethandinghandleinfo) {
        std::unordered_map<UINT64, std::tuple<std::string, bool>>& agentdetects = targethandinghandleinfo.agentdetects;
        append_map_key(agentdetects, pData->agentdetect, std::make_tuple(pData->agentdetectiffcode, pData->agentdetect_type));

        const int active_count = count_active_agentdetects(targethandinghandleinfo);
        if(active_count == 0)
        {
            targethandinghandleinfo.bvalid = false;
            std::get<0>(targethandinghandleinfo.location).bvalid_ = false;
        }
        if(should_trace_gaea841_targetinfo(pData->targetindex, pData->agentdetect, pData->agentdetect_type))
        {
            std::cout << "[GAEA-841][targetinfo_flow] subscribe_targethanding_agentdetect_applied"
                      << " target=" << pData->targetindex
                      << " agent_bid=" << pData->agentdetect
                      << " handling=" << pData->handling_agnt_ids_hash_key
                      << " agentdetect_valid=" << (pData->agentdetect_type ? 1 : 0)
                      << " active_count=" << active_count
                      << " top_bvalid=" << (targethandinghandleinfo.bvalid ? 1 : 0)
                      << " location_valid=" << (std::get<0>(targethandinghandleinfo.location).bvalid_ ? 1 : 0)
                      << std::endl;
        }
    };
    if(!pData->agentdetect_type)
    {
#ifdef USING_CONCURRENT_HASH_MAP_EX
        {
            tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>*>(m_targethanding_infos_ptr);
            if(pdst)
            {
                tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>::accessor cac;
                if(pdst->find(cac, _TARGETHANDING_KEY))
                {
                    std::unordered_map<UINT64, std::tuple<std::string, bool>>&agentdetects = cac->second.agentdetects;
                    remove_map_key(agentdetects, pData->agentdetect);
                }
            }
        }
        {
            tbb::concurrent_hash_map<TARGET_KEY, std::unordered_map<TARGETHANDING_KEY, bool>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, std::unordered_map<TARGETHANDING_KEY, bool>>*>(m_agentdetect_targethandings_ptr);
            if(pdst)
            {
                tbb::concurrent_hash_map<TARGET_KEY, std::unordered_map<TARGETHANDING_KEY, bool>>::accessor ac;
                if(pdst->find(ac, _TARGET_KEY))
                {
                    std::unordered_map<TARGETHANDING_KEY, bool> &_targethandings = ac->second;
                    remove_map_key(_targethandings, _TARGETHANDING_KEY);
                    if(_targethandings.empty())
                    {
                        pdst->erase(ac);
                    }
                }
            }
        }
#else
        {
            QWriteLocker locker(&m_targethanding_infos_mutex);
            auto _targethanding_infos_itor = m_targethanding_infos.find(_TARGETHANDING_KEY);
            if(_targethanding_infos_itor != m_targethanding_infos.end())
            {
                std::unordered_map<UINT64, std::tuple<std::string, bool>>&agentdetects = _targethanding_infos_itor->second.agentdetects;
                remove_map_key(agentdetects, pData->agentdetect);
            }
        }
        {
            QWriteLocker locker(&m_agentdetect_targethandings_mutex);
            auto _agentdetect_targethandings_itor = m_agentdetect_targethandings.find(_TARGET_KEY);
            if(_agentdetect_targethandings_itor != m_agentdetect_targethandings.end())
            {
                std::unordered_map<TARGETHANDING_KEY, bool> &_targethandings = _agentdetect_targethandings_itor->second;
                remove_map_key(_targethandings, _TARGETHANDING_KEY);
                if(_targethandings.empty())
                {
                    m_agentdetect_targethandings.erase(_agentdetect_targethandings_itor);
                }
            }
        }
#endif
    }
    else
    {
        {
#ifdef USING_CONCURRENT_HASH_MAP_EX
            tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>*>(m_targethanding_infos_ptr);
            if(pdst)
            {
                tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>::accessor cac;
                if(pdst->find(cac, _TARGETHANDING_KEY))
                {
                    update_agentdetect_status(cac->second);
                }
                else
                {
                    gaeacomm::targethandinghandleinfo _targethandinghandleinfo;
                    update_agentdetect_status(_targethandinghandleinfo);
                    pdst->insert(cac, _TARGETHANDING_KEY);
                    cac->second = std::move(_targethandinghandleinfo);
                }
            }
#else
            QWriteLocker locker(&m_targethanding_infos_mutex);
            auto _targethanding_infos_itor = m_targethanding_infos.find(_TARGETHANDING_KEY);
            if(_targethanding_infos_itor == m_targethanding_infos.end())
            {
                gaeacomm::targethandinghandleinfo _targethandinghandleinfo;
                update_agentdetect_status(_targethandinghandleinfo);
                m_targethanding_infos.insert(std::make_pair(_TARGETHANDING_KEY, std::move(_targethandinghandleinfo)));
            }
            else
            {
                update_agentdetect_status(_targethanding_infos_itor->second);
            }
#endif

        }
        {

#ifdef USING_CONCURRENT_HASH_MAP_EX
            tbb::concurrent_hash_map<TARGET_KEY, std::unordered_map<TARGETHANDING_KEY, bool>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, std::unordered_map<TARGETHANDING_KEY, bool>>*>(m_agentdetect_targethandings_ptr);
            if(pdst)
            {
                tbb::concurrent_hash_map<TARGET_KEY, std::unordered_map<TARGETHANDING_KEY, bool>>::accessor ac;
                if(pdst->find(ac, _TARGET_KEY))
                {

                    std::unordered_map<TARGETHANDING_KEY, bool> &_targethandings = ac->second;
                    append_map_key(_targethandings, _TARGETHANDING_KEY, pData->agentdetect_type);
                }
                else
                {

                    std::unordered_map<TARGETHANDING_KEY, bool> _targethandings;
                    append_map_key(_targethandings, _TARGETHANDING_KEY, pData->agentdetect_type);
                    pdst->insert(ac, _TARGET_KEY);
                    ac->second = std::move(_targethandings);
                }
            }
#else
            QWriteLocker locker(&m_agentdetect_targethandings_mutex);
            auto _agentdetect_targethandings_itor = m_agentdetect_targethandings.find(_TARGET_KEY);
            if(_agentdetect_targethandings_itor == m_agentdetect_targethandings.end())
            {
                std::unordered_map<TARGETHANDING_KEY, bool> _targethandings;
                append_map_key(_targethandings, _TARGETHANDING_KEY, pData->agentdetect_type);
                m_agentdetect_targethandings.insert(std::make_pair(_TARGET_KEY, std::move(_targethandings)));
            }
            else
            {
                std::unordered_map<TARGETHANDING_KEY, bool> &_targethandings = _agentdetect_targethandings_itor->second;
                append_map_key(_targethandings, _TARGETHANDING_KEY, pData->agentdetect_type);
            }
#endif
        }

    }
}

void ConnectionChannels::subscribe_TargetHandingInformation_followagent(const gaeacomm::TargetHandingInformationBase_followagent *pData, const LocationInformationBase &agentlocation)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    if(nullptr == pData)
    {
        return;
    }
    if(pData->followagentid == 0 && !pData->followagentid_type)
    {
        clearTargetHandingInformationBase_followagents(pData->targetindex, pData->handling_agnt_ids_hash_key);
    }
    else
    {
        bool bUpdate = false;

        TARGETHANDING_KEY _TARGETHANDING_KEY{pData->targetindex,  pData->handling_agnt_ids_hash_key};

#ifdef USING_ERASE_INFO
        if(!pData->followagentid_type)
        {
            QWriteLocker locker(&m_targethanding_infos_mutex);
            auto _targethanding_infos_itor = m_targethanding_infos.find(_TARGETHANDING_KEY);
            if(_targethanding_infos_itor != m_targethanding_infos.end())
            {
                std::unordered_map<UINT64, bool>&followagents = _targethanding_infos_itor->second.followagents;
                remove_map_key(followagents, pData->followagentid);
            }
        }
        else
#endif
        {
#ifdef USING_CONCURRENT_HASH_MAP_EX
            tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>*>(m_targethanding_infos_ptr);
            if(pdst)
            {
                tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>::accessor cac;
                if(pdst->find(cac, _TARGETHANDING_KEY))
                {
                    std::unordered_map<UINT64, bool>&followagents = cac->second.followagents;
                    append_map_key(followagents, pData->followagentid, pData->followagentid_type);
                }
                else
                {
                    gaeacomm::targethandinghandleinfo _targethandinghandleinfo;
                    std::unordered_map<UINT64, bool> followagents = _targethandinghandleinfo.followagents;
                    append_map_key(followagents, pData->followagentid, pData->followagentid_type);
                    pdst->insert(cac, _TARGETHANDING_KEY);
                    cac->second = std::move(_targethandinghandleinfo);
                }
            }
#else
            QWriteLocker locker(&m_targethanding_infos_mutex);
            auto _targethanding_infos_itor = m_targethanding_infos.find(_TARGETHANDING_KEY);
            if(_targethanding_infos_itor == m_targethanding_infos.end())
            {
                gaeacomm::targethandinghandleinfo _targethandinghandleinfo;
                std::unordered_map<UINT64, bool> followagents = _targethandinghandleinfo.followagents;
                append_map_key(followagents, pData->followagentid, pData->followagentid_type);
                m_targethanding_infos.insert(std::make_pair(_TARGETHANDING_KEY, std::move(_targethandinghandleinfo)));
            }
            else
            {

                std::unordered_map<UINT64, bool>&followagents = _targethanding_infos_itor->second.followagents;
                append_map_key(followagents, pData->followagentid, pData->followagentid_type);
            }
#endif
            bUpdate = true;
        }
        if(bUpdate && pData->followagentid_type)
        {
//            std::optional<LocationInformationBase> agentlocation = get_agent_location(pData->followagentid);
            auto targethandinglocation = get_target_handling_id_location(pData->targetindex, pData->handling_agnt_ids_hash_key);
            if(targethandinglocation.has_value())
            {

                QString _hash_handling_agnt_ids_hash_key = gaeacomm::ConnectionRedis::get_tgtfsn_id_key(pData->targetindex, pData->handling_agnt_ids_hash_key);

                gaeacomm::ConnectionRedis::getInstance().update_ooda_content(QString::number((pData->followagentid)),
                                                                             _hash_handling_agnt_ids_hash_key,
                                                                             gaeacomm::ConnectionRedis::get_d_handletarget(),
                                                                             agentlocation.rt_target_lon_,
                                                                             agentlocation.rt_target_lat_,
                                                                             agentlocation.rt_target_hgt_,
                                                                             agentlocation.rt_target_ref_,
                                                                             agentlocation.rt_target_sim_timestamp,
                                                                             targethandinglocation.value().rt_target_lon_,
                                                                             targethandinglocation.value().rt_target_lat_,
                                                                             targethandinglocation.value().rt_target_hgt_,
                                                                             targethandinglocation.value().rt_target_ref_,
                                                                             targethandinglocation.value().rt_target_sim_timestamp,
                                                                             false);

            }
        }
    }
}

void ConnectionChannels::subscribe_TargetHandingInformation_cognitiveplugin(const gaeacomm::TargetHandingInformationBase_cognitiveplugin *pData)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    if(nullptr == pData)
    {
        return;
    }

    TARGETHANDING_KEY _TARGETHANDING_KEY{pData->targetindex,  pData->handling_agnt_ids_hash_key};

#ifdef USING_ERASE_INFO
    if(!pData->cognitiveplugin_type)
    {
            QWriteLocker locker(&m_targethanding_infos_mutex);
        auto _targethanding_infos_itor = m_targethanding_infos.find(_TARGETHANDING_KEY);
        if(_targethanding_infos_itor != m_targethanding_infos.end())
        {
             std::unordered_map<std::string, std::tuple<std::string, bool>>&cognitiveplugins = _targethanding_infos_itor->second.cognitiveplugins;
            remove_map(cognitiveplugins, pData->cognitivepluginname);
        }
    }
    else
#endif
    {
#ifdef USING_CONCURRENT_HASH_MAP_EX
        tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>*>(m_targethanding_infos_ptr);
        if(pdst)
        {
            tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>::accessor cac;
            if(pdst->find(cac, _TARGETHANDING_KEY))
            {

                std::unordered_map<std::string, std::tuple<std::string, bool>>&cognitiveplugins = cac->second.cognitiveplugins;
                append_map_key(cognitiveplugins, pData->cognitivepluginname, std::make_tuple(pData->cognitivepluginreason, pData->cognitiveplugin_type));
            }
            else
            {
                gaeacomm::targethandinghandleinfo _targethandinghandleinfo;
                std::unordered_map<std::string, std::tuple<std::string, bool>>&cognitiveplugins = _targethandinghandleinfo.cognitiveplugins;
                append_map_key(cognitiveplugins, pData->cognitivepluginname, std::make_tuple(pData->cognitivepluginreason, pData->cognitiveplugin_type));
                pdst->insert(cac, _TARGETHANDING_KEY);
                cac->second = std::move(_targethandinghandleinfo);
            }
        }
#else
            QWriteLocker locker(&m_targethanding_infos_mutex);
            auto _targethanding_infos_itor = m_targethanding_infos.find(_TARGETHANDING_KEY);
            if(_targethanding_infos_itor == m_targethanding_infos.end())
            {
                gaeacomm::targethandinghandleinfo _targethandinghandleinfo;
                std::unordered_map<std::string, std::tuple<std::string, bool>>&cognitiveplugins = _targethandinghandleinfo.cognitiveplugins;
                append_map_key(cognitiveplugins, pData->cognitivepluginname, std::make_tuple(pData->cognitivepluginreason, pData->cognitiveplugin_type));
                m_targethanding_infos.insert(std::make_pair(_TARGETHANDING_KEY, std::move(_targethandinghandleinfo)));
            }
            else
            {

                std::unordered_map<std::string, std::tuple<std::string, bool>>&cognitiveplugins = _targethanding_infos_itor->second.cognitiveplugins;
                append_map_key(cognitiveplugins, pData->cognitivepluginname, std::make_tuple(pData->cognitivepluginreason, pData->cognitiveplugin_type));
            }
#endif
    }

}

void ConnectionChannels::clearTargetHandingInformationBase_followagents(const quint64 &target_index, const quint64 &handling_agnt_ids_hash_key)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    std::vector<gaeacomm::TargetHandingInformationBase_followagent> rets;
    TARGETHANDING_KEY _TARGETHANDING_KEY{target_index,  handling_agnt_ids_hash_key};
#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>*>(m_targethanding_infos_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>::accessor cac;
        if(pdst->find(cac, _TARGETHANDING_KEY))
        {
            std::unordered_map<UINT64, bool>&followagents = cac->second.followagents;

#ifdef USING_ERASE_INFO
            followagents.clear();
#else
            auto _followagents_itor = followagents.begin();
            while(_followagents_itor != followagents.end())
            {
                _followagents_itor->second = false;
                _followagents_itor++;
            }
#endif
        }
    }
#else
    QWriteLocker locker(&m_targethanding_infos_mutex);
    auto _targethanding_infos_itor = m_targethanding_infos.find(_TARGETHANDING_KEY);
    if(_targethanding_infos_itor != m_targethanding_infos.end())
    {
        std::unordered_map<UINT64, bool>&followagents = _targethanding_infos_itor->second.followagents;

#ifdef USING_ERASE_INFO
        followagents.clear();
#else
        auto _followagents_itor = followagents.begin();
        while(_followagents_itor != followagents.end())
        {
            _followagents_itor->second = false;
            _followagents_itor++;
        }
#endif
    }
#endif
};


std::vector<gaeacomm::TargetHandingInformationBase_followagent> ConnectionChannels::getTargetHandingInformationBase_followagents(const quint64 &target_index, const quint64 &handling_agnt_ids_hash_key)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    std::vector<gaeacomm::TargetHandingInformationBase_followagent> rets;
    TARGETHANDING_KEY _TARGETHANDING_KEY{target_index,  handling_agnt_ids_hash_key};
#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>*>(m_targethanding_infos_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>::const_accessor cac;
        if(pdst->find(cac, _TARGETHANDING_KEY))
        {
            const gaeacomm::targethandinghandleinfo& _targethandinghandleinfo = cac->second;
            const std::unordered_map<UINT64, bool>&followagents = _targethandinghandleinfo.followagents;
            auto followagents_itor = followagents.begin();
            while(followagents_itor != followagents.end())
            {
                if(followagents_itor->second)
                {
                    gaeacomm::TargetHandingInformationBase_followagent sc{0,
                        _targethandinghandleinfo.bvalid,
                        cac->first.fusion_id,
                        cac->first.target_index,
                        followagents_itor->first,
                        followagents_itor->second
                    };
                    rets.push_back(std::move(sc));
                }
                followagents_itor++;
            }
        }
    }
#else
    QReadLocker locker(&m_targethanding_infos_mutex);

    auto _targethanding_infos_itor = m_targethanding_infos.find(_TARGETHANDING_KEY);
    if(_targethanding_infos_itor != m_targethanding_infos.end())
    {
        std::unordered_map<UINT64, bool>&followagents = _targethanding_infos_itor->second.followagents;
        auto followagents_itor = followagents.begin();
        while(followagents_itor != followagents.end())
        {
            if(followagents_itor->second)
            {
                gaeacomm::TargetHandingInformationBase_followagent sc{0,
                    _targethanding_infos_itor->second.bvalid,
                    _targethanding_infos_itor->first.fusion_id,
                    _targethanding_infos_itor->first.target_index,
                    followagents_itor->first,
                    followagents_itor->second
                };
                rets.push_back(std::move(sc));
            }
            followagents_itor++;
        }
    }
#endif
    return rets;
}

bool ConnectionChannels::getTargetHandingAgentDetectStatus(const TARGETHANDING_KEY& _TARGETHANDING_KEY)
{
    bool btargethanding_valid =  false;
#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>*>(m_targethanding_infos_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo>::const_accessor cac;
        if(pdst->find(cac, _TARGETHANDING_KEY))
        {
            const gaeacomm::targethandinghandleinfo& _targethandinghandleinfo = cac->second;
            const std::unordered_map<UINT64, std::tuple<std::string, bool>>& agentdetects = _targethandinghandleinfo.agentdetects;
            auto agentdetects_itor = std::find_if(agentdetects.begin(),
                                                  agentdetects.end(),[](const std::unordered_map<UINT64, std::tuple<std::string, bool>>::value_type &vt){
                                                      return std::get<1>(vt.second);
                                                  });

            btargethanding_valid = (agentdetects_itor == agentdetects.end()) ? false : true;
        }
    }
#else

    QReadLocker locker(&m_targethanding_infos_mutex);
    auto _targethanding_infos_itor = m_targethanding_infos.find(_TARGETHANDING_KEY);
    if(_targethanding_infos_itor != m_targethanding_infos.end())
    {
        std::unordered_map<UINT64, std::tuple<std::string, bool>>& agentdetects = _targethanding_infos_itor->second.agentdetects;
        auto agentdetects_itor = std::find_if(agentdetects.begin(),
                                              agentdetects.end(),[](const std::unordered_map<UINT64, std::tuple<std::string, bool>>::value_type &vt){
                                                  return std::get<1>(vt.second);
                                              });

        btargethanding_valid = (agentdetects_itor == agentdetects.end()) ? false : true;
    }
#endif
    return btargethanding_valid;
}

void ConnectionChannels::subscribe_updateEdgeInfoList_callback(const COMM_CHANNEL_INFO &channel_info, const ::msg::ProcessTransInfo::msg_EdgeInformation *pData)
{    
    ::msg::ProcessTransInfo::msg_EdgeInformation *pmsg = const_cast<::msg::ProcessTransInfo::msg_EdgeInformation *>(pData);

    if(pmsg)
    {
        gaeacomm::EdgeInformation edgeInfo;
        EdgeInformationDeSerializeProto(edgeInfo,pmsg);
        subscribe_updateEdgeInfoList(&edgeInfo);
    }
}

void ConnectionChannels::subscribe_updateEdgeInfoList(const EdgeInformation *pData)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    if(nullptr == pData)
    {
        return;
    }


    EDGE_KEY positive_key{pData->n1, pData->n2, pData->modsig_id, true, 0};
    EDGE_KEY negative_key{pData->n2, pData->n1, pData->modsig_id, false, 0};
#ifdef USING_ERASE_INFO
    if(!pData->bvalid)
    {
        QWriteLocker locker(&m_edge_infos_mutex);
        remove_map_key(m_edge_infos, positive_key);
        remove_map_key(m_edge_infos, negative_key);
    }
    else
#endif
    {

        EdgeInformation _EdgeInformation_positive{
            0,
            pData->n1,
            pData->n2,
            true,
            true,
            false,
            pData->tmplmodsig,
            pData->modsig_id,
            pData->snr,
            pData->sinr,
            pData->frqusage,
            pData->b_iffcode,
            pData->a_iffcode,
            pData->b_clustercodes,
            pData->a_clustercodes,
            pData->bandwidth,
            pData->transfreqhzbtmp,
            pData->vardefs,
            pData->varpools,
            pData->bvalid
        };
#ifdef USING_CONCURRENT_HASH_MAP_EX
        {
            tbb::concurrent_hash_map<EDGE_KEY, gaeacomm::EdgeInformation>* pdst = reinterpret_cast<tbb::concurrent_hash_map<EDGE_KEY, gaeacomm::EdgeInformation>*>(m_edge_infos_ptr);
            if(pdst)
            {
                append_map_key_ex(pdst, positive_key, _EdgeInformation_positive);
            }
        }
#else
        {
            QWriteLocker locker(&m_edge_infos_mutex);
            append_map_key(m_edge_infos, positive_key, _EdgeInformation_positive);
        }
#endif

//        EdgeInformation _EdgeInformation_negative{
//            0,
//            pData->n2,
//            pData->n1,
//            false,
//            false,
//            true,
//            pData->tmplmodsig,
//            pData->modsig_id,
//            pData->snr,
//            pData->sinr,
//            pData->frqusage,
//            pData->b_iffcode,
//            pData->a_iffcode,
//            pData->b_clustercodes,
//            pData->a_clustercodes,
//            pData->bandwidth,
//            pData->transfreqhzbtmp,
//            pData->vardefs,
//            pData->varpools,
//            pData->bvalid
//        };
//#ifdef USING_CONCURRENT_HASH_MAP_EX
//        {
//            tbb::concurrent_hash_map<EDGE_KEY, gaeacomm::EdgeInformation>* pdst = reinterpret_cast<tbb::concurrent_hash_map<EDGE_KEY, gaeacomm::EdgeInformation>*>(m_edge_infos_ptr);
//            if(pdst)
//            {
//                append_map_key_ex(pdst, negative_key, _EdgeInformation_negative);
//            }
//        }
//#else
//        {
//            QWriteLocker locker(&m_edge_infos_mutex);
//            append_map_key(m_edge_infos, negative_key, _EdgeInformation_negative);
//        }
//#endif
    }
}

bool ConnectionChannels::getSensingConnectionHash(const quint64 &agntbid,
                                                  const quint64 &modsig,
                                                  const std::list<quint8> &usages,
                                                  SensingConnectionHash &scs,
                                                  SensingConnectionHash &scs_invalid)

{
    scs.reset_sensing_connection_status();
    scs_invalid.clear();
    bool bret = false;
    const bool should_log_lookup = std::find(usages.begin(), usages.end(), static_cast<quint8>(0x01)) != usages.end()
        || std::find(usages.begin(), usages.end(), static_cast<quint8>(0x08)) != usages.end();
#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<UINT64, MODSIG_AGENTA_SENSINGCONNCTIONS>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, MODSIG_AGENTA_SENSINGCONNCTIONS>*>(m_sensingconnections_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<UINT64, MODSIG_AGENTA_SENSINGCONNCTIONS>::const_accessor ac;
        if(pdst->find(ac, agntbid))
        {
            auto &_MODSIG_AGENTA_SENSINGCONNCTIONS = ac->second;
            auto _MODSIG_AGENTA_SENSINGCONNCTIONS_itor = _MODSIG_AGENTA_SENSINGCONNCTIONS.find(modsig);
            if(_MODSIG_AGENTA_SENSINGCONNCTIONS_itor != _MODSIG_AGENTA_SENSINGCONNCTIONS.end())
            {
                auto &_AGENTA_SENSINGCONNCTIONS = _MODSIG_AGENTA_SENSINGCONNCTIONS_itor->second;
                if(!_AGENTA_SENSINGCONNCTIONS.empty())
                {
                    bret = true;
                    auto _AGENTA_SENSINGCONNCTIONS_itor = _AGENTA_SENSINGCONNCTIONS.begin();
                    while(_AGENTA_SENSINGCONNCTIONS_itor != _AGENTA_SENSINGCONNCTIONS.end())
                    {
                        auto usages_itor = std::find(usages.begin(),usages.end(),_AGENTA_SENSINGCONNCTIONS_itor->second.frq_usg_);
                        if(usages_itor != usages.end())
                        {
                            gaeacomm::SensingConnection sc = _AGENTA_SENSINGCONNCTIONS_itor->second;
                            scs.update_sensing_connection(std::move(sc));
                        }
                        _AGENTA_SENSINGCONNCTIONS_itor++;
                    }
                }
            }
        }
    }
#else
    {
        QReadLocker locker(&m_sensingconnections_mutex);
        auto _agentb_modsig_agenta_sensingconnections_itor = m_sensingconnections.find(agntbid);
        if(_agentb_modsig_agenta_sensingconnections_itor  != m_sensingconnections.end())
        {
            auto &_MODSIG_AGENTA_SENSINGCONNCTIONS = _agentb_modsig_agenta_sensingconnections_itor->second;
            auto _MODSIG_AGENTA_SENSINGCONNCTIONS_itor = _MODSIG_AGENTA_SENSINGCONNCTIONS.find(modsig);
            if(_MODSIG_AGENTA_SENSINGCONNCTIONS_itor != _MODSIG_AGENTA_SENSINGCONNCTIONS.end())
            {
                auto &_AGENTA_SENSINGCONNCTIONS = _MODSIG_AGENTA_SENSINGCONNCTIONS_itor->second;
                if(!_AGENTA_SENSINGCONNCTIONS.empty())
                {
                    bret = true;
                    auto _AGENTA_SENSINGCONNCTIONS_itor = _AGENTA_SENSINGCONNCTIONS.begin();
                    while(_AGENTA_SENSINGCONNCTIONS_itor != _AGENTA_SENSINGCONNCTIONS.end())
                    {
                        auto usages_itor = std::find(usages.begin(),usages.end(),_AGENTA_SENSINGCONNCTIONS_itor->second.frq_usg_);
                        if(usages_itor != usages.end())
                        {
                            gaeacomm::SensingConnection sc = _AGENTA_SENSINGCONNCTIONS_itor->second;
                            scs.update_sensing_connection(std::move(sc));
                        }
                        _AGENTA_SENSINGCONNCTIONS_itor++;
                    }
                }
            }
        }
    }
#endif

    auto invalids = scs.get_invalid_sensing_connections();
    auto pending_removes = lavic_take_sensing_pending_removes(agntbid, modsig, usages);
    for(auto& pending_remove : pending_removes)
    {
        if(scs.has_index(pending_remove.agnt_aid_))
        {
            scs.clear_sensing_connection(pending_remove.agnt_aid_);
        }
        invalids[pending_remove.agnt_aid_] = std::make_tuple(std::move(pending_remove), false);
        bret = true;
    }
    if(!pending_removes.empty())
    {
        for(const auto& invalid_item : invalids)
        {
            const auto& sc = std::get<0>(invalid_item.second);
            if(sc.bvalid_ == static_cast<INT32>(E_EVENT_MODE_REMOVE))
            {
                append_lavic_ooda_chain_log(QStringLiteral("sensing_conn_pending_remove_deliver"),
                                            QStringLiteral("bid=%1 modsig=%2 usage=%3 aid=%4 event_ts=%5 asim=%6 bsim=%7 invalid_total=%8")
                                                .arg(agntbid)
                                                .arg(modsig)
                                                .arg(static_cast<int>(sc.frq_usg_))
                                                .arg(sc.agnt_aid_)
                                                .arg(sc.timestamp_)
                                                .arg(sc.asim_timestamp_)
                                                .arg(sc.bsim_timestamp_)
                                                .arg(static_cast<qulonglong>(invalids.size())));
            }
        }
    }
    if(should_log_lookup || !invalids.empty())
    {
        QString usage_detail;
        QTextStream usage_stream(&usage_detail);
        bool first = true;
        for(const auto usage : usages)
        {
            if(!first)
            {
                usage_stream << ",";
            }
            usage_stream << static_cast<int>(usage);
            first = false;
        }
        append_lavic_ooda_chain_log(QStringLiteral("sensing_conn_lookup"),
                                    QStringLiteral("bid=%1 modsig=%2 usages=%3 found=%4 valid=%5 invalid=%6")
                                        .arg(agntbid)
                                        .arg(modsig)
                                        .arg(usage_detail)
                                        .arg(bret ? 1 : 0)
                                        .arg(scs.indices().size())
                                        .arg(static_cast<qulonglong>(invalids.size())));
    }
    scs_invalid.set_sensing_connections(std::move(invalids));
    return bret;
}

AGENTB_MODSIG_AGENTA_SENSINGCONNCTIONS ConnectionChannels::getSensingConnectiones(const std::vector<UINT64> &queryagentids)
{

    EASY_FUNCTION(profiler::colors::DeepOrange)
    AGENTB_MODSIG_AGENTA_SENSINGCONNCTIONS  _agentb_modsig_agenta_sensingconnections;

    if(queryagentids.empty())
    {
#ifdef USING_CONCURRENT_HASH_MAP_EX
        tbb::concurrent_hash_map<UINT64, MODSIG_AGENTA_SENSINGCONNCTIONS>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, MODSIG_AGENTA_SENSINGCONNCTIONS>*>(m_sensingconnections_ptr);
        if(pdst)
        {
            for (tbb::concurrent_hash_map<UINT64, MODSIG_AGENTA_SENSINGCONNCTIONS>::const_iterator it = pdst->begin(); it != pdst->end(); ++it)
            {
                tbb::concurrent_hash_map<UINT64, MODSIG_AGENTA_SENSINGCONNCTIONS>::const_accessor accessor;
                if(pdst->find(accessor, it->first))
                {
                    _agentb_modsig_agenta_sensingconnections.insert(std::make_pair(accessor->first, accessor->second));
                }
            }
        }
#else
        _agentb_modsig_agenta_sensingconnections = m_sensingconnections;
#endif
    }
    else
    {
        for(int i = 0 ; i < queryagentids.size(); i++)
        {

#ifdef USING_CONCURRENT_HASH_MAP_EX
            tbb::concurrent_hash_map<UINT64, MODSIG_AGENTA_SENSINGCONNCTIONS>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, MODSIG_AGENTA_SENSINGCONNCTIONS>*>(m_sensingconnections_ptr);
            if(pdst)
            {
                tbb::concurrent_hash_map<UINT64, MODSIG_AGENTA_SENSINGCONNCTIONS>::const_accessor ac;
                if(pdst->find(ac, queryagentids.at(i)))
                {
                    _agentb_modsig_agenta_sensingconnections.insert(std::make_pair(ac->first, ac->second));
                }
            }
#else
            auto itor = m_sensingconnections.find(queryagentids.at(i));
            if(itor != m_sensingconnections.end())
            {
                _agentb_modsig_agenta_sensingconnections.insert(std::make_pair(itor->first, itor->second));
            }
#endif
        }
    }

    return _agentb_modsig_agenta_sensingconnections;
}

TARGETHANDING_INFOOMATION ConnectionChannels::getTargetInformations(bool bSortByTagetIndex, const std::vector<UINT64> &querytargetindx, const std::vector<UINT64> &querymodsig)
{
    TARGETHANDING_INFOOMATION  _targetinfomations;

    auto appenditem = [&_targetinfomations, &bSortByTagetIndex](const gaeacomm::TargetInformationBase_ex& sensingscsitem)
    {
        TargetInformationBase _TargetInformationBase{sensingscsitem.target_index_,
                                                     sensingscsitem.sensor_modsig_id_,
                                                     sensingscsitem.sensor_route_id_,
                                                     sensingscsitem.agent_bid,
                                                     sensingscsitem.rt_target_lon_,
                                                     sensingscsitem.rt_target_lat_,
                                                     sensingscsitem.rt_target_hgt_,
                                                     sensingscsitem.rt_target_ref_,
                                                     sensingscsitem.rt_target_sim_timestamp,
                                                     sensingscsitem.handling_agnt_ids_hash_key,
                                                     sensingscsitem.lifespan_ms_,
                                                     sensingscsitem.update_timestamp_,
                                                     sensingscsitem.bvalid_};

        if(bSortByTagetIndex)
        {
            auto _targetinfomations_itor = _targetinfomations.find(sensingscsitem.target_index_);
            if(_targetinfomations_itor  == _targetinfomations.end())
            {
                std::unordered_map<UINT64,TargetInformationBase> _modsig_targetinfos;
                _modsig_targetinfos.insert(std::make_pair(sensingscsitem.sensor_modsig_id_, std::move(_TargetInformationBase)));

                _targetinfomations.insert(std::make_pair(sensingscsitem.target_index_, std::move(_modsig_targetinfos)));
            }
            else
            {
                auto &_modsig_targetinfos = _targetinfomations_itor->second;
                auto _modsig_targetinfos_itor = _modsig_targetinfos.find(sensingscsitem.sensor_modsig_id_);
                if(_modsig_targetinfos_itor == _modsig_targetinfos.end())
                {
                    _modsig_targetinfos.insert(std::make_pair(sensingscsitem.sensor_modsig_id_, std::move(_TargetInformationBase)));
                }
                else
                {
                    _modsig_targetinfos_itor->second = std::move(_TargetInformationBase);
                }
            }
        }
        else
        {

            auto _targetinfomations_itor = _targetinfomations.find(sensingscsitem.sensor_modsig_id_);
            if(_targetinfomations_itor  == _targetinfomations.end())
            {
                std::unordered_map<UINT64,TargetInformationBase> _modsig_targetinfos;
                _modsig_targetinfos.insert(std::make_pair(sensingscsitem.target_index_, std::move(_TargetInformationBase)));

                _targetinfomations.insert(std::make_pair(sensingscsitem.sensor_modsig_id_, std::move(_modsig_targetinfos)));
            }
            else
            {
                auto &_modsig_targetinfos = _targetinfomations_itor->second;
                auto _modsig_targetinfos_itor = _modsig_targetinfos.find(sensingscsitem.target_index_);
                if(_modsig_targetinfos_itor == _modsig_targetinfos.end())
                {
                    _modsig_targetinfos.insert(std::make_pair(sensingscsitem.target_index_, std::move(_TargetInformationBase)));
                }
                else
                {
                    _modsig_targetinfos_itor->second = std::move(_TargetInformationBase);
                }
            }
        }
    };


    if(querytargetindx.empty())
    {
        if(querymodsig.empty())
        {

#ifdef USING_CONCURRENT_HASH_MAP_EX
            tbb::concurrent_hash_map<TARGET_KEY, gaeacomm::TargetInformationBase_ex>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, gaeacomm::TargetInformationBase_ex>*>(m_target_infos_ptr);
            if(pdst)
            {
                for (tbb::concurrent_hash_map<TARGET_KEY, gaeacomm::TargetInformationBase_ex>::const_iterator it = pdst->begin(); it != pdst->end(); ++it)
                {
                    tbb::concurrent_hash_map<TARGET_KEY, gaeacomm::TargetInformationBase_ex>::const_accessor accessor;
                    if(pdst->find(accessor, it->first))
                    {
                        if(accessor->second.bvalid_)
                        {
                            appenditem(accessor->second);
                        }
                    }
                }
            }
#else
            QReadLocker locker(&m_target_infos_mutex);
            auto itor = m_target_infos.cbegin();
            while(itor != m_target_infos.cend())
            {
                if(itor->second.bvalid_)
                {
                    appenditem(itor->second);
                }
                itor++;
            }
#endif
        }
        else
        {
            for(int i = 0; i < querymodsig.size(); i++)
            {
#ifdef USING_CONCURRENT_HASH_MAP_EX
                tbb::concurrent_hash_map<UINT64, std::set<gaeacomm::TargetInformationBase_ex*>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, std::set<gaeacomm::TargetInformationBase_ex*>>*>(m_target_infos_modsig_ptr);
                if(pdst)
                {
                    tbb::concurrent_hash_map<UINT64, std::set<gaeacomm::TargetInformationBase_ex*>>::const_accessor cac;
                    if(pdst->find(cac, querymodsig.at(i)))
                    {
                        auto _sets = cac->second;
                        for(auto _sets_itor = _sets.begin(); _sets_itor != _sets.cend(); _sets_itor++)
                        {
                            auto ptarget = (*_sets_itor);
                            if(ptarget && ptarget->bvalid_)
                            {
                                appenditem(*ptarget);
                            }
                        }
                    }
                }
#else
                QReadLocker locker(&m_target_infos_modsig_mutex);
                auto itor = m_target_infos_modsig.find(querymodsig.at(i));
                if(itor != m_target_infos_modsig.end())
                {
                    auto _sets = itor->second;
                    for(auto _sets_itor = _sets.begin(); _sets_itor != _sets.cend(); _sets_itor++)
                    {
                        auto ptarget = (*_sets_itor);
                        if(ptarget && ptarget->bvalid_)
                        {
                            appenditem(*ptarget);
                        }
                    }
                }
#endif
            }
        }
    }
    else
    {
        if(querymodsig.empty())
        {
            for(int i = 0; i < querytargetindx.size(); i++)
            {
#ifdef USING_CONCURRENT_HASH_MAP_EX
                tbb::concurrent_hash_map<UINT64, std::set<gaeacomm::TargetInformationBase_ex*>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, std::set<gaeacomm::TargetInformationBase_ex*>>*>(m_target_infos_targetindex_ptr);
                if(pdst)
                {
                    tbb::concurrent_hash_map<UINT64, std::set<gaeacomm::TargetInformationBase_ex*>>::const_accessor cac;
                    if(pdst->find(cac, querymodsig.at(i)))
                    {
                        auto _sets = cac->second;
                        for(auto _sets_itor = _sets.begin(); _sets_itor != _sets.cend(); _sets_itor++)
                        {
                            auto ptarget = (*_sets_itor);
                            if(ptarget && ptarget->bvalid_)
                            {
                                appenditem(*ptarget);
                            }
                        }
                    }
                }
#else
                QReadLocker locker(&m_target_infos_targetindex_mutex);
                auto itor = m_target_infos_targetindex.find(querytargetindx.at(i));
                if(itor != m_target_infos_targetindex.end())
                {
                    auto _sets = itor->second;
                    for(auto _sets_itor = _sets.begin(); _sets_itor != _sets.cend(); _sets_itor++)
                    {
                        auto ptarget = (*_sets_itor);
                        if(ptarget && ptarget->bvalid_)
                        {
                            appenditem(*ptarget);
                        }
                    }
                }
#endif
            }
        }
        else
        {
            if(querytargetindx.size() == querymodsig.size())
            {
                for(int k = 0; k < querytargetindx.size(); k++)
                {
                    auto &targetindex = querytargetindx.at(k);
                    auto &modsig = querymodsig.at(k);

                    TARGET_KEY _TARGET_KEY_SEARCH_TARGETINDEX_MODSIG{targetindex,
                                                                     modsig,
                                                                     0,
                                                                     0,
                                                                     ""};
#ifdef USING_CONCURRENT_HASH_MAP_EX
                    tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>* pdst = reinterpret_cast<tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>*>(m_target_infos_targetindex_modsig_ptr);
                    if(pdst)
                    {
                        tbb::concurrent_hash_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>>::const_accessor cac;
                        if(pdst->find(cac, _TARGET_KEY_SEARCH_TARGETINDEX_MODSIG))
                        {
                            auto _sets = cac->second;
                            for(auto _sets_itor = _sets.begin(); _sets_itor != _sets.cend(); _sets_itor++)
                            {
                                auto ptarget = (*_sets_itor);
                                if(ptarget && ptarget->bvalid_)
                                {
                                    appenditem(*ptarget);
                                }
                            }
                        }
                    }
#else
                    QReadLocker locker(&m_target_infos_targetindex_modsig_mutex);

                    auto itor = m_target_infos_targetindex_modsig.find(_TARGET_KEY_SEARCH_TARGETINDEX_MODSIG);
                    if(itor != m_target_infos_targetindex_modsig.end())
                    {
                        auto _sets = itor->second;
                        for(auto _sets_itor = _sets.begin(); _sets_itor != _sets.cend(); _sets_itor++)
                        {
                            auto ptarget = (*_sets_itor);
                            if(ptarget && ptarget->bvalid_)
                            {
                                appenditem(*ptarget);
                            }
                        }
                    }
#endif
                }
            }
        }
    }

    return _targetinfomations;
}

std::vector<EdgeInformation> ConnectionChannels::getEdgeInfoList()
{
    std::vector<EdgeInformation> edges_ret;

#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<EDGE_KEY,  gaeacomm::EdgeInformation>* pdst = reinterpret_cast<tbb::concurrent_hash_map<EDGE_KEY,  gaeacomm::EdgeInformation>*>(m_edge_infos_ptr);
    if(pdst)
    {
        for (tbb::concurrent_hash_map<EDGE_KEY,  gaeacomm::EdgeInformation>::const_iterator it = pdst->begin(); it != pdst->end(); ++it)
        {
            tbb::concurrent_hash_map<EDGE_KEY,  gaeacomm::EdgeInformation>::const_accessor accessor;
            if(pdst->find(accessor, it->first))
            {
                //        if(accessor->second.bvalid)
                {
                    edges_ret.push_back(accessor->second);
                }
            }
        }
    }
#else
    QReadLocker locker(&m_edge_infos_mutex);

    edges_ret.reserve(m_edge_infos.size());

    auto itor = m_edge_infos.begin();
    while(itor != m_edge_infos.end())
    {
//        if(itor->second.bvalid)
        {
            edges_ret.push_back(itor->second);
        }
        itor++;
    }
#endif
    return edges_ret;
}

void ConnectionChannels::getEdgeInfoList_move(EDGE_INFOS &_edges)
{
#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<EDGE_KEY,  gaeacomm::EdgeInformation>* pdst = reinterpret_cast<tbb::concurrent_hash_map<EDGE_KEY,  gaeacomm::EdgeInformation>*>(m_edge_infos_ptr);
    if(pdst)
    {
        for (tbb::concurrent_hash_map<EDGE_KEY,  gaeacomm::EdgeInformation>::const_iterator it = pdst->begin(); it != pdst->end(); ++it)
        {
            tbb::concurrent_hash_map<EDGE_KEY,  gaeacomm::EdgeInformation>::const_accessor accessor;
            if(pdst->find(accessor, it->first))
            {
                _edges.insert(std::make_pair(accessor->first, accessor->second));
            }
        }
        pdst->clear();
    }
#else
    QWriteLocker locker(&m_edge_infos_mutex);
    _edges = std::move(m_edge_infos);
#endif
}



simparam ConnectionChannels::get_simparams()
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    QReadLocker locker(&m_simparams_mutex);
    return m_simparams;
}

std::optional<UINT64> ConnectionChannels::get_iffcode_fusion_id(const std::string& iffcode)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<std::string, iffcodeinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<std::string, iffcodeinfo>*>(m_iffcode_fusion_id_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<std::string, iffcodeinfo>::const_accessor accessor;
        if(pdst->find(accessor, iffcode))
        {
            return accessor->second.fusion_id;
        }
    }
#else
    QReadLocker locker(&m_iffcodes_mutex);
    /////////////////////////////////////////////////////////////////////////////////////
    auto _targethanding_infos_itor = m_iffcode_fusion_id.find(iffcode);
    if(_targethanding_infos_itor != m_iffcode_fusion_id.end())
    {
        return _targethanding_infos_itor->second.fusion_id;
    }
#endif
    return std::nullopt;
}

std::optional<std::string> ConnectionChannels::get_fusion_id_iffcode(const UINT64& fusiong_id)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)

#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<UINT64, std::string>* pdst = reinterpret_cast<tbb::concurrent_hash_map<UINT64, std::string>*>(m_fusion_id_iffcode_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<UINT64, std::string>::const_accessor accessor;
        if(pdst->find(accessor, fusiong_id))
        {
            return accessor->second;
        }
    }
#else
    QReadLocker locker(&m_iffcodes_mutex);
    /////////////////////////////////////////////////////////////////////////////////////
    auto _targethanding_infos_itor = m_fusion_id_iffcode.find(fusiong_id);
    if(_targethanding_infos_itor != m_fusion_id_iffcode.end())
    {
        return _targethanding_infos_itor->second;
    }
#endif
    return std::nullopt;

}

std::optional<iffcodeinfo> ConnectionChannels::get_iffcodeinfo(const std::string &iffcode)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
#ifdef USING_CONCURRENT_HASH_MAP_EX
    tbb::concurrent_hash_map<std::string, iffcodeinfo>* pdst = reinterpret_cast<tbb::concurrent_hash_map<std::string, iffcodeinfo>*>(m_iffcode_fusion_id_ptr);
    if(pdst)
    {
        tbb::concurrent_hash_map<std::string, iffcodeinfo>::const_accessor accessor;
        if(pdst->find(accessor, iffcode))
        {
            return accessor->second;
        }
    }
#else
    QReadLocker locker(&m_iffcodes_mutex);
    /////////////////////////////////////////////////////////////////////////////////////
    auto _targethanding_infos_itor = m_iffcode_fusion_id.find(iffcode);
    if(_targethanding_infos_itor != m_iffcode_fusion_id.end())
    {
        return _targethanding_infos_itor->second;
    }
#endif
    return std::nullopt;
}

std::list<std::tuple<UINT64,E_AGENT_RELATIONSHIP>> ConnectionChannels::getCollaborateAgentids(const UINT64 &agentid)
{
    std::list<std::tuple<UINT64,E_AGENT_RELATIONSHIP>> ret;
    std::list<std::tuple<UINT64,E_AGENT_RELATIONSHIP>> childagents = getAttachChildAgentids(agentid);

    auto agent_bid_iffcode_val = get_agent_iffcode(agentid);
    if(agent_bid_iffcode_val.has_value())
    {
        auto iffcode = agent_bid_iffcode_val.value();

        auto iffcodeinfo = get_iffcodeinfo(iffcode);
        if(iffcodeinfo.has_value())
        {
            for(auto collborate_itor = iffcodeinfo.value().iff_agents.begin(); collborate_itor != iffcodeinfo.value().iff_agents.end(); collborate_itor++)
            {
                UINT64 collborate_agentid = collborate_itor->first;
                auto chidagents_itor = std::find_if(childagents.begin(),
                                                    childagents.end(),[&collborate_agentid](const std::list<std::tuple<UINT64,E_AGENT_RELATIONSHIP>>::value_type &vt){
                                                        return std::get<0>(vt) == collborate_agentid;
                                                    });
                if(chidagents_itor != childagents.end())
                {
                    ret.push_back(std::make_tuple(collborate_agentid, std::get<1>(*chidagents_itor) ));
                }
                else
                {
                    ret.push_back(std::make_tuple(collborate_agentid, E_AGENT_RELATIONSHIP_CHILD_COLLABORATE));
                }
            }
        }


    }
    return ret;
}

bool ConnectionChannels::is_attach_relationship(const UINT64 & parentid, const UINT64 & childid)
{
    auto childs = get_agent_childs(parentid);
    if(childs.has_value())
    {
        if(childs.value().find(parentid) != childs.value().end())
        {
            auto parents = get_agent_parents(childid);
            if(parents.has_value())
            {
                if(parents.value().find(childid) != parents.value().end())
                {
                    return true;
                }
            }
        }
    }
    return false;
}

std::optional<std::pair<UINT64, UINT64>> ConnectionChannels::get_attach_relationship(const UINT64 &agentaid, const UINT64 &agentbid)
{
    //是否是 a-b 挂载在关系
    if(is_attach_relationship(agentaid, agentbid))
    {
        return std::make_pair(agentaid, agentbid);
    }
    //是否是 b-a 挂载在关系
    else if(is_attach_relationship(agentbid, agentaid))
    {
        return std::make_pair(agentbid, agentaid);
    }

    return std::nullopt;
}
std::list<std::tuple<UINT64,E_AGENT_RELATIONSHIP>> ConnectionChannels::getAttachChildAgentids(const UINT64 &agentid, bool isAttached, bool bContainsParent)
{
    std::list<std::tuple<UINT64,E_AGENT_RELATIONSHIP>> ret;

    auto childs = get_agent_childs(agentid);
    if(childs.has_value())
    {

        for(auto attachchilditor = childs.value().begin(); attachchilditor != childs.value().end(); attachchilditor++)
        {
            auto jsonobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(attachchilditor->second));
            bool bAttach = jsonobj.value("attachstatus").toBool();
            if(bAttach)
            {
                ret.push_back(std::make_tuple(attachchilditor->first, E_AGENT_RELATIONSHIP_CHILD_ATTACH ));
            }
            else
            {
                if(!isAttached)
                {
                    ret.push_back(std::make_tuple(attachchilditor->first, E_AGENT_RELATIONSHIP_CHILD_DETACH ));
                }
            }
        }
    }


    if(bContainsParent)
    {
        auto parents = get_agent_parents(agentid);
        if(parents.has_value())
        {

            for(auto attachparentitor = parents.value().begin(); attachparentitor != parents.value().end(); attachparentitor++)
            {
                auto jsonobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(attachparentitor->second));
                bool bAttach = jsonobj.value("attachstatus").toBool();
                if(bAttach)
                {
                    ret.push_back(std::make_tuple(attachparentitor->first, E_AGENT_RELATIONSHIP_PARENT_ATTACH ));
                }
                else
                {
                    if(!isAttached)
                    {
                        ret.push_back(std::make_tuple(attachparentitor->first, E_AGENT_RELATIONSHIP_PARENT_DETACH ));
                    }
                }
            }
        }
    }
    return ret;
}

targethandinghandleinfo::targethandinghandleinfo()
    : bvalid(false)
{
    std::get<0>(threatstatus) = UNKNOWN_STR;
    std::get<1>(threatstatus) = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    std::get<2>(threatstatus) = true;

    std::get<0>(location).rt_target_lon_ = 0.0;
    std::get<0>(location).rt_target_lat_ = 0.0;
    std::get<0>(location).rt_target_hgt_ = 0.0;
    std::get<0>(location).rt_target_ref_ = 0;
    std::get<0>(location).rt_target_sim_timestamp = 0.0;
    std::get<0>(location).speed = 0.0;
    std::get<0>(location).roll = 0.0;
    std::get<0>(location).pitch = 0.0;
    std::get<0>(location).azimuth = 0.0;
    std::get<0>(location).bvalid_ = false;
    std::get<1>(location) = false;
}



}
