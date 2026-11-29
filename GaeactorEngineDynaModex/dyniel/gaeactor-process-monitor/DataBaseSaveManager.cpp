#include "DataBaseSaveManager.h"
#include <sqlite_orm/sqlite_orm.h>
#include "settingsconfig.h"
#include "script/DataBaseEvaluateManager.h"

#include <QDir>
#include <QFileInfo>
#include <cerrno>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>

#include <sqlite3.h>
using namespace sqlite_orm;
namespace geactorprocessmonitor {

namespace {
const std::size_t DEFAULT_MAX_PENDING_ITEMS = 20000;
const std::size_t DEFAULT_MAX_PENDING_AGENT_ITEMS = 1024;
const std::size_t DEFAULT_MAX_BATCH_ITEMS = 256;
const unsigned long long DEFAULT_MAX_DATABASE_BYTES = 4ULL * 1024ULL * 1024ULL * 1024ULL;

unsigned long long read_positive_environment_limit(const char* name, unsigned long long fallback)
{
    const char* raw_value = std::getenv(name);
    if(raw_value == nullptr || *raw_value == '\0')
    {
        return fallback;
    }

    errno = 0;
    char* end = nullptr;
    const unsigned long long parsed_value = std::strtoull(raw_value, &end, 10);
    if(errno != 0 || end == raw_value || *end != '\0' || parsed_value == 0)
    {
        std::cerr << "[DataBaseSaveManager] invalid positive limit, using default"
                  << " name=" << name
                  << " value=" << raw_value
                  << " default=" << fallback
                  << std::endl;
        return fallback;
    }
    return parsed_value;
}

std::size_t read_pending_item_limit(const char* name, std::size_t fallback)
{
    const unsigned long long parsed_value = read_positive_environment_limit(name, fallback);
    const unsigned long long size_max = static_cast<unsigned long long>(std::numeric_limits<std::size_t>::max());
    return static_cast<std::size_t>(parsed_value > size_max ? fallback : parsed_value);
}

std::string build_debug_database_path()
{
    const QString debug_dir = SettingsConfig::getInstance().get_log_dir(SettingsConfig::E_LOG_DIR_TYPE_DEBUGINFO_CFG);
    if(debug_dir.isEmpty())
    {
        throw std::runtime_error("debug database directory is empty");
    }

    QDir dir(debug_dir);
    if(!dir.exists() && !dir.mkpath("."))
    {
        throw std::runtime_error(std::string("failed to create debug database directory: ") + debug_dir.toStdString());
    }

    return dir.filePath("gaeactor_data.db").toStdString();
}

void log_debug_database_save_failure(const std::string& database_path, const char* reason, unsigned long long failure_count)
{
    if(failure_count <= 5 || failure_count % 100 == 0)
    {
        std::cerr << "[DataBaseSaveManager] skip debug database batch after save failure"
                  << " count=" << failure_count
                  << " path=" << database_path
                  << " reason=" << reason
                  << std::endl;
    }
}

void log_debug_database_queue_drop(unsigned long long batch_drop_count, unsigned long long total_drop_count)
{
    if(total_drop_count == batch_drop_count || total_drop_count / 10000 != (total_drop_count - batch_drop_count) / 10000)
    {
        std::cerr << "[DataBaseSaveManager] debug database queue reached its memory bound; oldest records dropped"
                  << " batch_dropped=" << batch_drop_count
                  << " total_dropped=" << total_drop_count
                  << std::endl;
    }
}

void log_debug_database_quota_drop(const std::string& database_path,
                                   unsigned long long database_size,
                                   unsigned long long database_limit,
                                   unsigned long long batch_drop_count,
                                   unsigned long long total_drop_count)
{
    if(total_drop_count == batch_drop_count || total_drop_count / 10000 != (total_drop_count - batch_drop_count) / 10000)
    {
        std::cerr << "[DataBaseSaveManager] debug database quota reached; simulation continues without this debug batch"
                  << " path=" << database_path
                  << " size_bytes=" << database_size
                  << " limit_bytes=" << database_limit
                  << " batch_dropped=" << batch_drop_count
                  << " total_dropped=" << total_drop_count
                  << std::endl;
    }
}
}

inline auto init_Storage(const std::string& path) {
    using namespace sqlite_orm;
    auto storage_agentpos_instance = make_storage(
        path,
        make_table("agentpos",
                   make_column("id", &tagAgentPos_ex::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("infoindex", &tagAgentPos_ex::infoindex),
                   make_column("agentid", &tagAgentPos_ex::agentid),
                   make_column("timestamp", &tagAgentPos_ex::timestamp),
                   make_column("agentkeyword", &tagAgentPos_ex::agentkeyword),
                   make_column("sim_time", &tagAgentPos_ex::sim_time),
                   make_column("time_step", &tagAgentPos_ex::time_step),
                   make_column("path_length", &tagAgentPos_ex::path_length),
                   make_column("longitude", &tagAgentPos_ex::longitude),
                   make_column("latitude", &tagAgentPos_ex::latitude),
                   make_column("amsl", &tagAgentPos_ex::amsl),
                   make_column("ref", &tagAgentPos_ex::ref),
                   make_column("roll", &tagAgentPos_ex::roll),
                   make_column("pitch", &tagAgentPos_ex::pitch),
                   make_column("yaw", &tagAgentPos_ex::yaw),
                   make_column("speed", &tagAgentPos_ex::speed),
                   make_column("missionable", &tagAgentPos_ex::missionable),
                   make_column("isnavigating", &tagAgentPos_ex::isnavigating),
                   make_column("working_AgentLifeSpanstatus", &tagAgentPos_ex::working_AgentLifeSpanstatus),
                   make_column("clear_AgentLifeSpanstatus", &tagAgentPos_ex::clear_AgentLifeSpanstatus),
                   make_column("parentagentid", &tagAgentPos_ex::parentagentid)),
        make_table("intervalvar",
                   make_column("id", &tagIntervalVar_ex::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("infoindex", &tagIntervalVar_ex::infoindex),
                   make_column("agentid", &tagIntervalVar_ex::agentid),
                   make_column("timestamp", &tagIntervalVar_ex::timestamp),
                   make_column("sim_time", &tagIntervalVar_ex::sim_time),
                   make_column("fbb_alon", &tagIntervalVar_ex::fbb_alon),
                   make_column("fbb_alat", &tagIntervalVar_ex::fbb_alat),
                   make_column("fbb_ahgt", &tagIntervalVar_ex::fbb_ahgt),
                   make_column("fbb_abdist", &tagIntervalVar_ex::fbb_abdist),
                   make_column("fbb_aref", &tagIntervalVar_ex::fbb_aref),
                   make_column("fbb_asimtime", &tagIntervalVar_ex::fbb_asimtime),
                   make_column("fbb_aid", &tagIntervalVar_ex::fbb_aid),
                   make_column("fbb_usage", &tagIntervalVar_ex::fbb_usage),
                   make_column("fbb_modsig", &tagIntervalVar_ex::fbb_modsig),
                   make_column("fbb_field", &tagIntervalVar_ex::fbb_field),
                   make_column("fbb_poi_key", &tagIntervalVar_ex::fbb_poi_key),
                   make_column("fbb_bid", &tagIntervalVar_ex::fbb_bid),
                   make_column("fbb_blon", &tagIntervalVar_ex::fbb_blon),
                   make_column("fbb_blat", &tagIntervalVar_ex::fbb_blat),
                   make_column("fbb_bhgt", &tagIntervalVar_ex::fbb_bhgt),
                   make_column("fbb_bref", &tagIntervalVar_ex::fbb_bref),
                   make_column("fbb_bsimtime", &tagIntervalVar_ex::fbb_bsimtime),
                   make_column("fbb_event_type", &tagIntervalVar_ex::fbb_event_type),
                   make_column("fbb_event_timestamp", &tagIntervalVar_ex::fbb_event_timestamp),
                   make_column("fbb_a_sensingid", &tagIntervalVar_ex::fbb_a_sensingid),
                   make_column("fbb_self_id", &tagIntervalVar_ex::fbb_self_id),
                   make_column("fbb_self_iffcode", &tagIntervalVar_ex::fbb_self_iffcode),
                   make_column("fbb_a_iffcode", &tagIntervalVar_ex::fbb_a_iffcode),
                   make_column("fbb_b_iffcode", &tagIntervalVar_ex::fbb_b_iffcode),
                   make_column("fbb_sensorulidType", &tagIntervalVar_ex::fbb_sensorulidType),
                   make_column("fbb_entityulidType", &tagIntervalVar_ex::fbb_entityulidType)),
        make_table("ooda",
                   make_column("id", &tagOODAItem::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("infoindex", &tagOODAItem::infoindex),
                   make_column("src", &tagOODAItem::src),
                   make_column("dst", &tagOODAItem::dst),
                   make_column("src_agentid", &tagOODAItem::src_agentid),
                   make_column("dst_agentid", &tagOODAItem::dst_agentid),
                   make_column("ooda_type", &tagOODAItem::ooda_type),
                   make_column("ooda_sim_timestamp", &tagOODAItem::ooda_sim_timestamp),
                   make_column("src_lon", &tagOODAItem::src_lon),
                   make_column("src_lat", &tagOODAItem::src_lat),
                   make_column("src_hgt", &tagOODAItem::src_hgt),
                   make_column("src_ref", &tagOODAItem::src_ref),
                   make_column("src_sim_timestamp", &tagOODAItem::src_sim_timestamp),
                   make_column("dst_lon", &tagOODAItem::dst_lon),
                   make_column("dst_lat", &tagOODAItem::dst_lat),
                   make_column("dst_hgt", &tagOODAItem::dst_hgt),
                   make_column("dst_ref", &tagOODAItem::dst_ref),
                   make_column("dst_sim_timestamp", &tagOODAItem::dst_sim_timestamp)),
        make_table("userdef",
                   make_column("id", &tagUserdefItem::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("infoindex", &tagUserdefItem::infoindex),
                   make_column("agentid", &tagUserdefItem::agentid),
                   make_column("timestamp", &tagUserdefItem::timestamp),
                   make_column("sim_time", &tagUserdefItem::sim_time),
                   make_column("varname", &tagUserdefItem::varname),
                   make_column("content_integer", &tagUserdefItem::content_integer),
                   make_column("content_number", &tagUserdefItem::content_number),
                   make_column("content_string", &tagUserdefItem::content_string),
                   make_column("content_position_x", &tagUserdefItem::content_position_x),
                   make_column("content_position_y", &tagUserdefItem::content_position_y),
                   make_column("content_position_z", &tagUserdefItem::content_position_z),
                   make_column("content_location_lon", &tagUserdefItem::content_location_lon),
                   make_column("content_location_lat", &tagUserdefItem::content_location_lat),
                   make_column("content_location_hgt", &tagUserdefItem::content_location_hgt),
                   make_column("content_location_ref", &tagUserdefItem::content_location_ref),
                   make_column("content_sim_timestamp", &tagUserdefItem::content_sim_timestamp),
                   make_column("data_type", &tagUserdefItem::data_type)),
        make_table("actionexec",
                   make_column("id", &tagActionItem::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("infoindex", &tagActionItem::infoindex),
                   make_column("agentid", &tagActionItem::agentid),
                   make_column("timestamp", &tagActionItem::timestamp),
                   make_column("sim_time", &tagActionItem::sim_time),
                   make_column("actionkeyword", &tagActionItem::actionkeyword),
                   make_column("actioncalltype", &tagActionItem::actioncalltype),
                   make_column("actioncontent", &tagActionItem::actioncontent),
                   make_column("actived", &tagActionItem::actived),
                   make_column("axnRunningPlan", &tagActionItem::axnRunningPlan),
                   make_column("childagentid", &tagActionItem::childagentid),
                   make_column("parentagentid", &tagActionItem::parentagentid),
                   make_column("attachstatus", &tagActionItem::attachstatus)),
        make_table("agentinfo",
                   make_column("id", &tagAgentInfoItem::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("infoindex", &tagAgentInfoItem::infoindex),
                   make_column("agentid", &tagAgentInfoItem::agentid),
                   make_column("timestamp", &tagAgentInfoItem::timestamp),
                   make_column("sim_time", &tagAgentInfoItem::sim_time),
                   make_column("agentkey", &tagAgentInfoItem::agentkey),
                   make_column("agentname", &tagAgentInfoItem::agentname),
                   make_column("agentiffcode", &tagAgentInfoItem::agentiffcode),
                   make_column("agentlabel", &tagAgentInfoItem::agentlabel),
                   make_column("agentclusterCodes", &tagAgentInfoItem::agentclusterCodes),
                   make_column("agentasmParentPath", &tagAgentInfoItem::agentasmParentPath)),
        make_table("keysinfo",
                   make_column("id", &tagRader_key_ParamsItem::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("packindex", &tagRader_key_ParamsItem::packindex),
                   make_column("agentid", &tagRader_key_ParamsItem::agentid),
                   make_column("sensingmod_sig", &tagRader_key_ParamsItem::sensingmod_sig),
                   make_column("transtargetid", &tagRader_key_ParamsItem::transtargetid),
                   make_column("sigture", &tagRader_key_ParamsItem::sigture),
                   make_column("key_array_json", &tagRader_key_ParamsItem::key_array_json)),
        make_table("contentsinfo",
                   make_column("id", &tagRader_content_Item::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("sigture", &tagRader_content_Item::sigture),
                   make_column("contentname_array_json", &tagRader_content_Item::contentname),
                   make_column("contents_array_json", &tagRader_content_Item::contents_array_json)),
        make_table("sensingconnection",
                   make_column("id", &gaeacomm::SensingConnection::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("agnt_aid_", &gaeacomm::SensingConnection::agnt_aid_),
                   make_column("agnt_bid_", &gaeacomm::SensingConnection::agnt_bid_),
                   make_column("modsig_", &gaeacomm::SensingConnection::modsig_),
                   make_column("fldmd_id_", &gaeacomm::SensingConnection::fldmd_id_),
                   make_column("frq_mnv_", &gaeacomm::SensingConnection::frq_mnv_),
                   make_column("frq_sdv_", &gaeacomm::SensingConnection::frq_sdv_),
                   make_column("frq_dst_", &gaeacomm::SensingConnection::frq_dst_),
                   make_column("frq_scl_", &gaeacomm::SensingConnection::frq_scl_),
                   make_column("frq_usg_", &gaeacomm::SensingConnection::frq_usg_),
                   make_column("pwr0_watts_", &gaeacomm::SensingConnection::pwr0_watts_),
                   make_column("ppgt_mdl_", &gaeacomm::SensingConnection::ppgt_mdl_),
                   make_column("direction_pitch_", &gaeacomm::SensingConnection::direction_pitch_),
                   make_column("direction_azimuth_", &gaeacomm::SensingConnection::direction_azimuth_),
                   make_column("emgwpty_", &gaeacomm::SensingConnection::emgwpty_),
                   make_column("sndwpty_", &gaeacomm::SensingConnection::sndwpty_),
                   make_column("gaingraph_", &gaeacomm::SensingConnection::gaingraph_),
                   make_column("sndrcv_", &gaeacomm::SensingConnection::sndrcv_),
                   make_column("alon_", &gaeacomm::SensingConnection::alon_),
                   make_column("alat_", &gaeacomm::SensingConnection::alat_),
                   make_column("ahgt_", &gaeacomm::SensingConnection::ahgt_),
                   make_column("aref_", &gaeacomm::SensingConnection::aref_),
                   make_column("aphysical_timestamp", &gaeacomm::SensingConnection::aphysical_timestamp),
                   make_column("a_roll", &gaeacomm::SensingConnection::a_roll),
                   make_column("a_pitch", &gaeacomm::SensingConnection::a_pitch),
                   make_column("a_yaw", &gaeacomm::SensingConnection::a_yaw),
                   make_column("a_speed", &gaeacomm::SensingConnection::a_speed),
                   make_column("asim_timestamp_", &gaeacomm::SensingConnection::asim_timestamp_),
                   make_column("blon_", &gaeacomm::SensingConnection::blon_),
                   make_column("blat_", &gaeacomm::SensingConnection::blat_),
                   make_column("bhgt_", &gaeacomm::SensingConnection::bhgt_),
                   make_column("bref_", &gaeacomm::SensingConnection::bref_),
                   make_column("bphysical_timestamp", &gaeacomm::SensingConnection::bphysical_timestamp),
                   make_column("b_roll", &gaeacomm::SensingConnection::b_roll),
                   make_column("b_pitch", &gaeacomm::SensingConnection::b_pitch),
                   make_column("b_yaw", &gaeacomm::SensingConnection::b_yaw),
                   make_column("b_speed", &gaeacomm::SensingConnection::b_speed),
                   make_column("bsim_timestamp_", &gaeacomm::SensingConnection::bsim_timestamp_),
                   make_column("distab_", &gaeacomm::SensingConnection::distab_),
                   make_column("timestamp_", &gaeacomm::SensingConnection::timestamp_),
                   make_column("bvalid_", &gaeacomm::SensingConnection::bvalid_)),

        make_table("targetinfomation",
                   make_column("id", &gaeacomm::TargetInformationBase_ex::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("target_index_", &gaeacomm::TargetInformationBase_ex::target_index_),
                   make_column("sensor_modsig_id_", &gaeacomm::TargetInformationBase_ex::sensor_modsig_id_),
                   make_column("sensor_route_id_", &gaeacomm::TargetInformationBase_ex::sensor_route_id_),
                   make_column("sensor_core_id_", &gaeacomm::TargetInformationBase_ex::sensor_core_id_),
                   make_column("agent_bid", &gaeacomm::TargetInformationBase_ex::agent_bid),
                   make_column("rt_target_lon_", &gaeacomm::TargetInformationBase_ex::rt_target_lon_),
                   make_column("rt_target_lat_", &gaeacomm::TargetInformationBase_ex::rt_target_lat_),
                   make_column("rt_target_hgt_", &gaeacomm::TargetInformationBase_ex::rt_target_hgt_),
                   make_column("rt_target_ref_", &gaeacomm::TargetInformationBase_ex::rt_target_ref_),
                   make_column("rt_target_sim_timestamp", &gaeacomm::TargetInformationBase_ex::rt_target_sim_timestamp),
                   make_column("handling_agnt_ids_hash_key", &gaeacomm::TargetInformationBase_ex::handling_agnt_ids_hash_key),
                   make_column("lifespan_ms_", &gaeacomm::TargetInformationBase_ex::lifespan_ms_),
                   make_column("update_timestamp_", &gaeacomm::TargetInformationBase_ex::update_timestamp_),
                   make_column("bvalid_", &gaeacomm::TargetInformationBase_ex::bvalid_),
                   make_column("iffcode", &gaeacomm::TargetInformationBase_ex::iffcode)),
        make_table("edgeinfomation",
                   make_column("id", &gaeacomm::EdgeInformation::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("n1",&gaeacomm::EdgeInformation::n1),
                   make_column("n2",&gaeacomm::EdgeInformation::n2),
                   make_column("bpositive",&gaeacomm::EdgeInformation::bpositive),
                   make_column("n1status",&gaeacomm::EdgeInformation::n1status),
                   make_column("n2status",&gaeacomm::EdgeInformation::n2status),
                   make_column("tmplmodsig",&gaeacomm::EdgeInformation::tmplmodsig),
                   make_column("modsig_id",&gaeacomm::EdgeInformation::modsig_id),
                   make_column("snr",&gaeacomm::EdgeInformation::snr),
                   make_column("sinr",&gaeacomm::EdgeInformation::sinr),
                   make_column("frqusage",&gaeacomm::EdgeInformation::frqusage),
                   make_column("b_iffcode",&gaeacomm::EdgeInformation::b_iffcode),
                   make_column("a_iffcode",&gaeacomm::EdgeInformation::a_iffcode),
                   make_column("b_clustercodes",&gaeacomm::EdgeInformation::b_clustercodes),
                   make_column("a_clustercodes",&gaeacomm::EdgeInformation::a_clustercodes),
                   make_column("bandwidth",&gaeacomm::EdgeInformation::bandwidth),
                   make_column("transfreqhzbtmp",&gaeacomm::EdgeInformation::transfreqhzbtmp),
                   make_column("vardefs",&gaeacomm::EdgeInformation::vardefs),
                   make_column("varpools",&gaeacomm::EdgeInformation::varpools),
                   make_column("bvalid",&gaeacomm::EdgeInformation::bvalid)),

        make_table("targethanding",
                   make_column("id", &tag_db_targethandinghandleinfo::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("target_index", &tag_db_targethandinghandleinfo::target_index),
                   make_column("fusion_id", &tag_db_targethandinghandleinfo::fusion_id),
                   make_column("bvalid", &tag_db_targethandinghandleinfo::bvalid),
                   make_column("rt_target_lon_", &tag_db_targethandinghandleinfo::rt_target_lon_),
                   make_column("rt_target_lat_", &tag_db_targethandinghandleinfo::rt_target_lat_),
                   make_column("rt_target_hgt_", &tag_db_targethandinghandleinfo::rt_target_hgt_),
                   make_column("rt_target_ref_", &tag_db_targethandinghandleinfo::rt_target_ref_),
                   make_column("rt_target_sim_timestamp", &tag_db_targethandinghandleinfo::rt_target_sim_timestamp),
                   make_column("speed", &tag_db_targethandinghandleinfo::speed),
                   make_column("roll", &tag_db_targethandinghandleinfo::roll),
                   make_column("pitch", &tag_db_targethandinghandleinfo::pitch),
                   make_column("azimuth", &tag_db_targethandinghandleinfo::azimuth),
                   make_column("locationbvalid_", &tag_db_targethandinghandleinfo::locationbvalid_),
                   make_column("locationbvalid_ex", &tag_db_targethandinghandleinfo::locationbvalid_ex),
                   make_column("threatstatus_str", &tag_db_targethandinghandleinfo::threatstatus_str),
                   make_column("threatstatus_code", &tag_db_targethandinghandleinfo::threatstatus_code),
                   make_column("threatstatus_valid", &tag_db_targethandinghandleinfo::threatstatus_valid),
                   make_column("followagentsstr", &tag_db_targethandinghandleinfo::followagentsstr),
                   make_column("agentdetectstr", &tag_db_targethandinghandleinfo::agentdetectstr),
                   make_column("cognitivepluginsstr", &tag_db_targethandinghandleinfo::cognitivepluginsstr)),
        make_table("agentrunningdata",
                   make_column("id", &tag_db_agentinfo::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("agentid", &tag_db_agentinfo::agentid),
                   make_column("iffcode", &tag_db_agentinfo::iffcode),
                   make_column("modsig_infos", &tag_db_agentinfo::modsig_infos),
                   make_column("modsig_field_infos", &tag_db_agentinfo::modsig_field_infos),
                   make_column("patterndata", &tag_db_agentinfo::patterndata),
                   make_column("agentdata", &tag_db_agentinfo::agentdata),
                   make_column("commstackconfig", &tag_db_agentinfo::commstackconfig),
                   make_column("_childs", &tag_db_agentinfo::_childs),
                   make_column("_parents", &tag_db_agentinfo::_parents)),
        make_table("simparam",
                   make_column("id", &tag_db_simparam::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("step_speed", &tag_db_simparam::step_speed),
                   make_column("step_dt", &tag_db_simparam::step_dt),
                   make_column("step_interval", &tag_db_simparam::step_interval),
                   make_column("step_freq", &tag_db_simparam::step_freq),
                   make_column("one_second_sim_step_second", &tag_db_simparam::one_second_sim_step_second),
                   make_column("utc_timestamp_begin", &tag_db_simparam::utc_timestamp_begin),
                   make_column("utc_timestamp_cur", &tag_db_simparam::utc_timestamp_cur),
                   make_column("physics_timestamp", &tag_db_simparam::physics_timestamp),
                   make_column("sim_timestamp", &tag_db_simparam::sim_timestamp)),
        make_table("iffcodeinfo",
                   make_column("id", &tag_db_iffcodeinfo::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("iffcode", &tag_db_iffcodeinfo::iffcode),
                   make_column("fusion_id", &tag_db_iffcodeinfo::fusion_id),
                   make_column("iff_agentss", &tag_db_iffcodeinfo::iff_agentss)),
        make_table("frametext",
                   make_column("id", &tag_db_frametext::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("agentIdSnd", &tag_db_frametext::agentIdSnd),
                   make_column("agentIdRcv", &tag_db_frametext::agentIdRcv),
                   make_column("cmmstkUsage", &tag_db_frametext::cmmstkUsage),
                   make_column("engineKeyedName", &tag_db_frametext::engineKeyedName),
                   make_column("frameHexTxt", &tag_db_frametext::frameHexTxt),
                   make_column("frameHexTxtori", &tag_db_frametext::frameHexTxtori))
        );

    storage_agentpos_instance.sync_schema();
    return storage_agentpos_instance;
}


DataBaseSaveManager &DataBaseSaveManager::getInstance()
{
    static DataBaseSaveManager configmanager;
    return configmanager;
}

DataBaseSaveManager::DataBaseSaveManager()
    :m_hSqlite_data_DealThread(nullptr),
    m_agentpos_sql(nullptr),
    m_intervalvar_sql(nullptr),
    m_ooda_sql(nullptr),
    m_userdef_sql(nullptr),
    m_action_exec_sql(nullptr),
    m_sensorparams_sql(nullptr),
    m_agentinfo_sql(nullptr),
    m_raderparams_sql(nullptr),
    m_updateSensingGraph_sql(nullptr),
    m_targetinfomation_sql(nullptr),
    m_edgeinfomation_sql(nullptr),
    m_targethanding_sql(nullptr),
    m_agent_sql(nullptr),
    m_simparam_sql(nullptr),
    m_iffcodeinfo_sql(nullptr),
    m_frametext_sql(nullptr),
    m_sqlite_mutex(new QMutex(QMutex::Recursive)),
    m_sqlite_save_failure_count(0),
    m_queue_drop_count(0),
    m_quota_drop_count(0),
    m_debug_database_max_bytes(read_positive_environment_limit(
        "GAEACTOR_DEBUG_DB_MAX_BYTES", DEFAULT_MAX_DATABASE_BYTES)),
    m_max_batch_items(read_pending_item_limit(
        "GAEACTOR_DEBUG_DB_MAX_BATCH_ITEMS", DEFAULT_MAX_BATCH_ITEMS))
{
    VariablesSpace::DataBaseEvaluateManager::getInstance().m_sqlite_mutex = m_sqlite_mutex;
    const std::size_t max_pending_items = read_pending_item_limit(
        "GAEACTOR_DEBUG_DB_MAX_PENDING_ITEMS", DEFAULT_MAX_PENDING_ITEMS);
    const std::size_t max_pending_agent_items = read_pending_item_limit(
        "GAEACTOR_DEBUG_DB_MAX_PENDING_AGENT_ITEMS", DEFAULT_MAX_PENDING_AGENT_ITEMS);

    m_agentpos_sql = new SqlSaveInstance<tagAgentPos_ex>(max_pending_items);
    m_intervalvar_sql  = new SqlSaveInstance<tagIntervalVar_ex>(max_pending_items);
    m_ooda_sql  = new SqlSaveInstance<tagOODAItem>(max_pending_items);
    m_userdef_sql  = new SqlSaveInstance<tagUserdefItem>(max_pending_items);
    m_action_exec_sql  = new SqlSaveInstance<tagActionItem>(max_pending_items);
    m_sensorparams_sql = new SqlSaveInstance<tagUserdefItem>(max_pending_items);
    m_agentinfo_sql = new SqlSaveInstance<tagAgentInfoItem>(max_pending_items);
    m_raderparams_sql = new SqlSaveInstance<tagRaderParamsItem>(max_pending_items);

    m_updateSensingGraph_sql = new SqlSaveInstance<gaeacomm::SensingConnection>(max_pending_items);
    m_targetinfomation_sql = new SqlSaveInstance<gaeacomm::TargetInformationBase_ex>(max_pending_items);
    m_edgeinfomation_sql = new SqlSaveInstance<gaeacomm::EdgeInformation>(max_pending_items);
    m_targethanding_sql = new SqlSaveInstance<tag_db_targethandinghandleinfo>(max_pending_items);
    m_agent_sql = new SqlSaveInstance<tag_db_agentinfo>(max_pending_agent_items);
    m_simparam_sql = new SqlSaveInstance<tag_db_simparam>(max_pending_items);
    m_iffcodeinfo_sql = new SqlSaveInstance<tag_db_iffcodeinfo>(max_pending_items);
    m_frametext_sql = new SqlSaveInstance<tag_db_frametext>(max_pending_items);

    int nPriority = 0;
#ifdef _MSC_VER
    nPriority = THREAD_PRIORITY_NORMAL;
#else
    nPriority = 2;
#endif

    m_hSqlite_data_DealThread = new stdutils::OriThread(std::bind(&DataBaseSaveManager::data_deal_savedb_thread_func,this,std::placeholders::_1),\
                                                        nullptr,\
                                                        nPriority);
    m_hSqlite_data_DealThread->start();

}

#define DELETEPTR(PTR) \
    if(PTR) \
    {\
        delete PTR;\
        PTR = nullptr;\
    }

DataBaseSaveManager::~DataBaseSaveManager()
{
    if(m_hSqlite_data_DealThread)
    {
        m_hSqlite_data_DealThread->quit();
        m_deal_data_fullCond.wakeAll();
        m_hSqlite_data_DealThread->join();
        delete m_hSqlite_data_DealThread;
        m_hSqlite_data_DealThread = nullptr;
    }

    DELETEPTR(m_agentpos_sql)
    DELETEPTR(m_intervalvar_sql)
    DELETEPTR(m_ooda_sql)
    DELETEPTR(m_userdef_sql)
    DELETEPTR(m_action_exec_sql)
    DELETEPTR(m_sensorparams_sql)
    DELETEPTR(m_agentinfo_sql)
    DELETEPTR(m_raderparams_sql)
    DELETEPTR(m_raderparams_sql)

    DELETEPTR(m_updateSensingGraph_sql);
    DELETEPTR(m_targetinfomation_sql);
    DELETEPTR(m_edgeinfomation_sql);
    DELETEPTR(m_targethanding_sql);
    DELETEPTR(m_agent_sql);
    DELETEPTR(m_simparam_sql);
    DELETEPTR(m_iffcodeinfo_sql);
    DELETEPTR(m_frametext_sql);

    if(m_sqlite_mutex)
    {
        delete m_sqlite_mutex;
    }
}

void DataBaseSaveManager::save_agentpos_to_db(const tagAgentPos &_tagAgentPos)
{
    tagAgentPos_ex _tagAgentPos_ex{
        0,
        _tagAgentPos.infoindex,
        _tagAgentPos.agentid,
        _tagAgentPos.timestamp,
        _tagAgentPos.agentkeyword,
        _tagAgentPos.sim_time,
        _tagAgentPos.time_step,
        _tagAgentPos.path_length,
        _tagAgentPos.longitude,
        _tagAgentPos.latitude,
        _tagAgentPos.amsl,
        _tagAgentPos.ref,
        _tagAgentPos.roll,
        _tagAgentPos.pitch,
        _tagAgentPos.yaw,
        _tagAgentPos.speed,
        _tagAgentPos.missionable,
        _tagAgentPos.isnavigating,
        _tagAgentPos.working_AgentLifeSpanstatus,
        _tagAgentPos.clear_AgentLifeSpanstatus,
        _tagAgentPos.parentagentid
    };
    if(m_agentpos_sql)
    {
        m_agentpos_sql->append_data(std::move(_tagAgentPos_ex));
    }
    m_deal_data_fullCond.wakeAll();
}

void DataBaseSaveManager::save_intervalvar_to_db(const tagIntervalVar &_tagIntervalVar)
{
    tagIntervalVar_ex _tagIntervalVar_ex{
        0,
        _tagIntervalVar.infoindex,
        _tagIntervalVar. agentid,
        _tagIntervalVar. timestamp,
        _tagIntervalVar.sim_time,
        _tagIntervalVar.fbb_alon,
        _tagIntervalVar.fbb_alat,
        _tagIntervalVar.fbb_ahgt,
        _tagIntervalVar.fbb_abdist,
        _tagIntervalVar.fbb_aref,
        _tagIntervalVar.fbb_asimtime,
        _tagIntervalVar. fbb_aid,
        _tagIntervalVar.fbb_usage,
        _tagIntervalVar. fbb_modsig,
        _tagIntervalVar.fbb_field,

        _tagIntervalVar.fbb_poi_key,
        _tagIntervalVar.fbb_bid,
        _tagIntervalVar.fbb_blon,
        _tagIntervalVar.fbb_blat,
        _tagIntervalVar.fbb_bhgt,
        _tagIntervalVar.fbb_bref,
        _tagIntervalVar.fbb_bsimtime,
        _tagIntervalVar.fbb_event_type,
        _tagIntervalVar.fbb_event_timestamp,
        _tagIntervalVar.fbb_a_sensingid,
        _tagIntervalVar.fbb_self_id,
        _tagIntervalVar.fbb_self_iffcode,
        _tagIntervalVar.fbb_a_iffcode,
        _tagIntervalVar.fbb_b_iffcode,

        _tagIntervalVar.fbb_sensorulidType,
        _tagIntervalVar.fbb_entityulidType
    };

    if(m_intervalvar_sql)
    {
        m_intervalvar_sql->append_data(std::move(_tagIntervalVar_ex));
    }
    m_deal_data_fullCond.wakeAll();
}

void DataBaseSaveManager::save_ooda_to_db(tagOODAItem &&_tagOODAItem)
{
    if(m_ooda_sql)
    {
        m_ooda_sql->append_data(std::move(_tagOODAItem));
    }
    m_deal_data_fullCond.wakeAll();
}

void DataBaseSaveManager::save_userdef_to_db(tagUserdefItem &&_tagUsderdefItem)
{
    if(m_userdef_sql)
    {
        m_userdef_sql->append_data(std::move(_tagUsderdefItem));
    }
    m_deal_data_fullCond.wakeAll();
}

void DataBaseSaveManager::save_sensorparams_to_db(tagUserdefItem &&_tagUsderdefItem)
{
    if(m_sensorparams_sql)
    {
        m_sensorparams_sql->append_data(std::move(_tagUsderdefItem));
    }
    m_deal_data_fullCond.wakeAll();
}

void DataBaseSaveManager::save_action_exec_to_db(tagActionItem &&_tagActionItem)
{
    if(m_action_exec_sql)
    {
        m_action_exec_sql->append_data(std::move(_tagActionItem));
    }
    m_deal_data_fullCond.wakeAll();
}

void DataBaseSaveManager::save_agent_info_to_db(tagAgentInfoItem &&_tagAgentInfoItem)
{
    if(m_agentinfo_sql)
    {
        m_agentinfo_sql->append_data(std::move(_tagAgentInfoItem));
    }
    m_deal_data_fullCond.wakeAll();
}

void DataBaseSaveManager::save_rader_params_to_db(tagRaderParamsItem &&_tagRaderParamsItem)
{
    if(m_raderparams_sql)
    {
        m_raderparams_sql->append_data(std::move(_tagRaderParamsItem));
    }
    m_deal_data_fullCond.wakeAll();
}

void DataBaseSaveManager::save_updateSensingGraph_to_db(gaeacomm::SensingConnection &&_tagRaderParamsItem)
{
    if(m_updateSensingGraph_sql)
    {
        m_updateSensingGraph_sql->append_data(std::move(_tagRaderParamsItem));
    }
    m_deal_data_fullCond.wakeAll();
}

void DataBaseSaveManager::save_targetinfomation_to_db(gaeacomm::TargetInformationBase_ex &&_tagRaderParamsItem)
{
    if(m_targetinfomation_sql)
    {
        m_targetinfomation_sql->append_data(std::move(_tagRaderParamsItem));
    }
    m_deal_data_fullCond.wakeAll();
}

void DataBaseSaveManager::save_edgeinfomation_to_db(gaeacomm::EdgeInformation &&_tagRaderParamsItem)
{
    if(m_edgeinfomation_sql)
    {
        m_edgeinfomation_sql->append_data(std::move(_tagRaderParamsItem));
    }
    m_deal_data_fullCond.wakeAll();
}

void DataBaseSaveManager::save_targethanding_to_db(tag_db_targethandinghandleinfo && _tagRaderParamsItem)
{
    if(m_targethanding_sql)
    {
        m_targethanding_sql->append_data(std::move(_tagRaderParamsItem));
    }
    m_deal_data_fullCond.wakeAll();
}

void DataBaseSaveManager::save_agent_to_db(tag_db_agentinfo && _tagRaderParamsItem)
{
    if(m_agent_sql)
    {
        m_agent_sql->append_data(std::move(_tagRaderParamsItem));
    }
    m_deal_data_fullCond.wakeAll();
}

void DataBaseSaveManager::save_simparam_to_db(tag_db_simparam && _tagRaderParamsItem)
{
    if(m_simparam_sql)
    {
        m_simparam_sql->append_data(std::move(_tagRaderParamsItem));
    }
    m_deal_data_fullCond.wakeAll();
}

void DataBaseSaveManager::save_iffcodeinfo_to_db(tag_db_iffcodeinfo && _tagRaderParamsItem)
{
    if(m_iffcodeinfo_sql)
    {
        m_iffcodeinfo_sql->append_data(std::move(_tagRaderParamsItem));
    }
    m_deal_data_fullCond.wakeAll();
}

void DataBaseSaveManager::save_frametext_to_db(tag_db_frametext && _tagRaderParamsItem)
{
    if(m_frametext_sql)
    {
        m_frametext_sql->append_data(std::move(_tagRaderParamsItem));
    }
    m_deal_data_fullCond.wakeAll();
}


void DataBaseSaveManager::sqlite_mutex_lock()
{
    m_sqlite_mutex->lock();
}

void DataBaseSaveManager::sqlite_mutex_unlock()
{
    m_sqlite_mutex->unlock();
}


#define CHECK_IS_EMPTY(DBINSTANCE) \
    bEmpty &= DBINSTANCE->empty();

#define SAVE_DBDATA(DBINSTANCE) \
    { \
        auto pending_data = DBINSTANCE->drain(std::min(remaining_batch_items, per_queue_batch_items)); \
        remaining_batch_items -= pending_data.size(); \
        for(auto &val : pending_data) \
        { \
            storage_instance.insert(std::move(val)); \
        } \
    }

#define CLEAR_DBDATA(DBINSTANCE) \
    if(DBINSTANCE) \
    { \
        cleared_count += DBINSTANCE->clear(); \
    }

#define COLLECT_DROPPED_DBDATA(DBINSTANCE) \
    queue_drop_count += DBINSTANCE->take_dropped_count();

unsigned long long DataBaseSaveManager::clear_pending_db_data()
{
    unsigned long long cleared_count = 0;
    CLEAR_DBDATA(m_agentpos_sql)
    CLEAR_DBDATA(m_intervalvar_sql)
    CLEAR_DBDATA(m_ooda_sql)
    CLEAR_DBDATA(m_userdef_sql)
    CLEAR_DBDATA(m_action_exec_sql)
    CLEAR_DBDATA(m_sensorparams_sql)
    CLEAR_DBDATA(m_agentinfo_sql)
    CLEAR_DBDATA(m_raderparams_sql)
    CLEAR_DBDATA(m_updateSensingGraph_sql)
    CLEAR_DBDATA(m_targetinfomation_sql)
    CLEAR_DBDATA(m_edgeinfomation_sql)
    CLEAR_DBDATA(m_targethanding_sql)
    CLEAR_DBDATA(m_agent_sql)
    CLEAR_DBDATA(m_simparam_sql)
    CLEAR_DBDATA(m_iffcodeinfo_sql)
    CLEAR_DBDATA(m_frametext_sql)
    return cleared_count;
}


void DataBaseSaveManager::data_deal_savedb_thread_func(void *pParam)
{
    bool bEmpty = true;
    CHECK_IS_EMPTY(m_agentpos_sql)
    CHECK_IS_EMPTY(m_intervalvar_sql)
    CHECK_IS_EMPTY(m_ooda_sql)
    CHECK_IS_EMPTY(m_userdef_sql)
    CHECK_IS_EMPTY(m_action_exec_sql)
    CHECK_IS_EMPTY(m_sensorparams_sql)
    CHECK_IS_EMPTY(m_agentinfo_sql)
    CHECK_IS_EMPTY(m_raderparams_sql)
    CHECK_IS_EMPTY(m_updateSensingGraph_sql)
    CHECK_IS_EMPTY(m_targetinfomation_sql)
    CHECK_IS_EMPTY(m_edgeinfomation_sql)
    CHECK_IS_EMPTY(m_targethanding_sql)
    CHECK_IS_EMPTY(m_agent_sql)
    CHECK_IS_EMPTY(m_simparam_sql)
    CHECK_IS_EMPTY(m_iffcodeinfo_sql)
    CHECK_IS_EMPTY(m_frametext_sql)

    if(bEmpty)
    {
        m_deal_data_fullCond.wait(&m_deal_data_mutex);
    }

    unsigned long long queue_drop_count = 0;
    COLLECT_DROPPED_DBDATA(m_agentpos_sql)
    COLLECT_DROPPED_DBDATA(m_intervalvar_sql)
    COLLECT_DROPPED_DBDATA(m_ooda_sql)
    COLLECT_DROPPED_DBDATA(m_userdef_sql)
    COLLECT_DROPPED_DBDATA(m_action_exec_sql)
    COLLECT_DROPPED_DBDATA(m_sensorparams_sql)
    COLLECT_DROPPED_DBDATA(m_agentinfo_sql)
    COLLECT_DROPPED_DBDATA(m_raderparams_sql)
    COLLECT_DROPPED_DBDATA(m_updateSensingGraph_sql)
    COLLECT_DROPPED_DBDATA(m_targetinfomation_sql)
    COLLECT_DROPPED_DBDATA(m_edgeinfomation_sql)
    COLLECT_DROPPED_DBDATA(m_targethanding_sql)
    COLLECT_DROPPED_DBDATA(m_agent_sql)
    COLLECT_DROPPED_DBDATA(m_simparam_sql)
    COLLECT_DROPPED_DBDATA(m_iffcodeinfo_sql)
    COLLECT_DROPPED_DBDATA(m_frametext_sql)
    if(queue_drop_count > 0)
    {
        const unsigned long long total_drop_count = m_queue_drop_count.fetch_add(queue_drop_count) + queue_drop_count;
        log_debug_database_queue_drop(queue_drop_count, total_drop_count);
    }

    using namespace sqlite_orm;

    std::string database_path;
    try
    {
        database_path = build_debug_database_path();
        QMutexLocker locker(m_sqlite_mutex);

        const QFileInfo database_file(QString::fromStdString(database_path));
        const unsigned long long database_size = database_file.exists() && database_file.size() > 0
            ? static_cast<unsigned long long>(database_file.size())
            : 0;
        if(database_size >= m_debug_database_max_bytes)
        {
            const unsigned long long quota_drop_count = clear_pending_db_data();
            if(quota_drop_count > 0)
            {
                const unsigned long long total_drop_count = m_quota_drop_count.fetch_add(quota_drop_count) + quota_drop_count;
                log_debug_database_quota_drop(database_path,
                                              database_size,
                                              m_debug_database_max_bytes,
                                              quota_drop_count,
                                              total_drop_count);
            }
            return;
        }

        auto storage_instance = init_Storage(database_path);

        storage_instance.begin_transaction();
        std::size_t remaining_batch_items = m_max_batch_items;
        const std::size_t per_queue_batch_items = std::max<std::size_t>(1, m_max_batch_items / 17);
        SAVE_DBDATA(m_agentpos_sql)
        SAVE_DBDATA(m_intervalvar_sql)
        SAVE_DBDATA(m_ooda_sql)
        SAVE_DBDATA(m_userdef_sql)
        SAVE_DBDATA(m_action_exec_sql)
        SAVE_DBDATA(m_sensorparams_sql)
        SAVE_DBDATA(m_agentinfo_sql)

        SAVE_DBDATA(m_updateSensingGraph_sql);
        SAVE_DBDATA(m_targetinfomation_sql);
        SAVE_DBDATA(m_edgeinfomation_sql);
        SAVE_DBDATA(m_targethanding_sql);
        SAVE_DBDATA(m_agent_sql);
        SAVE_DBDATA(m_simparam_sql);
        SAVE_DBDATA(m_iffcodeinfo_sql);
        SAVE_DBDATA(m_frametext_sql);


        {
            auto pending_raderparams = m_raderparams_sql->drain(
                std::min(remaining_batch_items, per_queue_batch_items));
            remaining_batch_items -= pending_raderparams.size();
            for(auto &SiminfoLog : pending_raderparams)
            {
                if(SiminfoLog.key_array_json.empty() && (!SiminfoLog.contentname.empty() &&!SiminfoLog.contents_array_json.empty()))
                {
                    tagRader_content_Item val{std::move(SiminfoLog.id),
                        std::move(SiminfoLog.sigture),
                        std::move(SiminfoLog.contentname),
                        std::move(SiminfoLog.contents_array_json)
                    };
                    storage_instance.insert(val);
                }
                else
                {
                    tagRader_key_ParamsItem val{std::move(SiminfoLog.id),
                        std::move(SiminfoLog.packindex),
                        std::move(SiminfoLog.agentid),
                        std::move(SiminfoLog.sensingmod_sig),
                        std::move(SiminfoLog.transtargetid),
                        std::move(SiminfoLog.sigture)
                    };
                    storage_instance.insert(val);
                }
            }
        }
        storage_instance.commit();
    }
    catch(const std::exception& ex)
    {
        const auto failure_count = ++m_sqlite_save_failure_count;
        log_debug_database_save_failure(database_path, ex.what(), failure_count);
        clear_pending_db_data();
    }
    catch(...)
    {
        const auto failure_count = ++m_sqlite_save_failure_count;
        log_debug_database_save_failure(database_path, "unknown exception", failure_count);
        clear_pending_db_data();
    }
}
}
