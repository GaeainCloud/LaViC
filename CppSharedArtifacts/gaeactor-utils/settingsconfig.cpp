#pragma execution_character_set("utf-8")
#include "settingsconfig.h"
#include <QCoreApplication>
#include <QtGlobal>
#include <sstream>
#include <QJsonObject>
#include <QJsonDocument>
#include <QFile>
#include <QFileInfo>
#include <QHostInfo>
#include <QDir>
#include "head_define.h"
#include "loghelper.h"


#define HTTP_PORT (18087)
#define WEBSOCKET_PORT (31769)

#define HUBMANAGER_HTTP_PORT (18088)
#define HUBMANAGER_LOG_WEBSOCKET_PORT (18092)

#define PROCESS_MONOTOR_HTTP_PORT (18093)

#define HEARTBEATWEBSOCKET_PORT (31770)
#define HEARTBEAT_INTERVAL (1000)
#define COMMSNR_UPDATE_INTERVAL (3000)
#define SIMPARAMS_UPDATE_INTERVAL (100)

#define REFRESH_EDGE_INTERVAL (100)

#define LAVICDESKTOP_HTTP_PORT (18089)
#define LAVICDESKTOP_LOG_PORT (18090)
#define LAVICDESKTOP_REVIEW_PORT (18091)
#define DECONFLICTOR_HTTP_PORT (19091)
#define DECONFLICTOR_GUI_HTTP_PORT (19092)


#define DEFAULT_BASE_STEP_TIMEINTERVAL (100)

#define DEFAULT_IFF_BEGIN_TIMEINTERVAL (1000)
#define DEFAULT_OODA_UPDATE_TIMES (100)

#define DEFAULT_OODA_INVALID_TIMEOUT (5000)
#define DEFAULT_OODA_UPDATE_PERIOD (2000)


#define DEFAULT_AGENT_DT_MIN (0.0001)
#define DEFAULT_AGENT_DT_MAX (1000)


#define DEFAULT_AGENT_NCYCLES_MIN (1)
#define DEFAULT_AGENT_NCYCLES_MAX (1000)

static const char* default_redis_ip = "127.0.0.1";
static const int default_redis_port = 6379;

#define GAEACTOR_WEBSOCKET_PORT (31769)

SettingsConfig &SettingsConfig::getInstance()
{
    static SettingsConfig configmanager;
    return configmanager;
}

SettingsConfig::~SettingsConfig()
{

}


void SettingsConfig::load_lavicdesktop_cfg()
{
    QString path = QCoreApplication::applicationDirPath();
    m_lavic_desktop_cfg.jsonobj = read_json_file_object(path + "/cfg/lavic_desktopcfg.json");

    m_lavic_desktop_cfg.display_remote = m_lavic_desktop_cfg.jsonobj.value("display_remote").toBool(false);
    m_lavic_desktop_cfg.display_remote_url = m_lavic_desktop_cfg.jsonobj.value("display_remote_url").toString("ws://127.0.0.1:31769");

    m_lavic_desktop_cfg.m_recording = m_lavic_desktop_cfg.jsonobj.value("recording").toBool(false);


    m_lavic_desktop_cfg.m_tokenstr = m_lavic_desktop_cfg.jsonobj.value("tokenstr").toString();
    m_lavic_desktop_cfg.m_getagentdataurlstr = m_lavic_desktop_cfg.jsonobj.value("get_agentdata_url").toString("http://121.37.93.124:7980/api/v1/lavic_agent/getAllAgent");
    m_lavic_desktop_cfg.m_getagentpatternurlstr = m_lavic_desktop_cfg.jsonobj.value("get_agentpattern_url").toString("http://121.37.93.124:7980/api/v1/lavic_agent/getAllAgentPattern");
    m_lavic_desktop_cfg.m_addagentpatternurlstr = m_lavic_desktop_cfg.jsonobj.value("add_agentpattern_url").toString("http://121.37.93.124:7980/api/v1/lavic_agent/saveAgentPattern");
    m_lavic_desktop_cfg.m_updateagentpatternurlstr = m_lavic_desktop_cfg.jsonobj.value("update_agentpattern_url").toString("http://121.37.93.124:7980/api/v1/lavic_agent/updateAgentPattern");
    m_lavic_desktop_cfg.m_deleteagentpatternurlstr = m_lavic_desktop_cfg.jsonobj.value("delete_agentpattern_url").toString("http://121.37.93.124:7980/api/v1/lavic_agent/deleteAgentPatternById");
    m_lavic_desktop_cfg.m_executeagentpatternurlstr = m_lavic_desktop_cfg.jsonobj.value("execute_agentpattern_url").toString("http://127.0.0.1:18087/RuntimeData");
    m_lavic_desktop_cfg.m_executeagentdataurlstr = m_lavic_desktop_cfg.jsonobj.value("execute_agentdata_url").toString("http://127.0.0.1:18087/AgentData");
    m_lavic_desktop_cfg.m_executerunningspeedurlstr = m_lavic_desktop_cfg.jsonobj.value("execute_runningspeed_url").toString("http://127.0.0.1:18087/RunningSpeed");
    m_lavic_desktop_cfg.m_executepoicmdurlstr = m_lavic_desktop_cfg.jsonobj.value("execute_poicmd_url").toString("http://127.0.0.1:18087/PoiCmd");

    m_lavic_desktop_cfg.m_runningspeedurlstr = m_lavic_desktop_cfg.jsonobj.value("get_runningspeed_url").toString("http://127.0.0.1:18087/getRunningSpeed");

    m_lavic_desktop_cfg.m_delete_action_urlstr = m_lavic_desktop_cfg.jsonobj.value("delete_action_url").toString("http://121.37.93.124:7980/api/v1/lavic_agent/deleteAction?agentKey=%1&scriptId=%2");
    m_lavic_desktop_cfg.m_delete_agentdata_urlstr = m_lavic_desktop_cfg.jsonobj.value("delete_agentdata_url").toString("http://121.37.93.124:7980/api/v1/lavic_agent/deleteAgent?id=%1");
    m_lavic_desktop_cfg.m_delete_FldmdforAgent_urlstr = m_lavic_desktop_cfg.jsonobj.value("delete_FldmdforAgent_url").toString("http://121.37.93.124:7980/api/v1/lavic_agent/deleteFldmdforAgent?agentKey=%1&fldmdKey=%2");
    m_lavic_desktop_cfg.m_delete_OODAData_urlstr = m_lavic_desktop_cfg.jsonobj.value("delete_OODAData_url").toString("http://121.37.93.124:7980/api/v1/lavic_agent/deleteOODAData?agentKey=%1&scriptId=%2");
    m_lavic_desktop_cfg.m_delete_Variable_urlstr = m_lavic_desktop_cfg.jsonobj.value("delete_Variable_url").toString("http://121.37.93.124:7980/api/v1/lavic_agent/deleteVariable?agentKey=%1&varKeyword=%2&varSig=%3");
    m_lavic_desktop_cfg.m_get_AgentByIdurlstr = m_lavic_desktop_cfg.jsonobj.value("get_AgentByIdurl").toString("http://121.37.93.124:7980/api/v1/lavic_agent/getAgentById?id=%1");
    m_lavic_desktop_cfg.m_get_AgentByAgentIdurlstr = m_lavic_desktop_cfg.jsonobj.value("get_AgentByAgentIdurl").toString("http://121.37.93.124:7980/api/v1/lavic_agent/getInstanceByAgentId?agentId=%1");
    m_lavic_desktop_cfg.m_save_Action_urlstr = m_lavic_desktop_cfg.jsonobj.value("save_Action_url").toString("http://121.37.93.124:7980/api/v1/lavic_agent/saveAction");
    m_lavic_desktop_cfg.m_save_agentdata_urlstr = m_lavic_desktop_cfg.jsonobj.value("save_agentdata_url").toString("http://121.37.93.124:7980/api/v1/lavic_agent/saveAgent");
    m_lavic_desktop_cfg.m_save_FldmdForAgent_urlstr = m_lavic_desktop_cfg.jsonobj.value("save_FldmdForAgent_url").toString("http://121.37.93.124:7980/api/v1/lavic_agent/saveFldmdForAgent");
    m_lavic_desktop_cfg.m_save_OODAData_urlstr = m_lavic_desktop_cfg.jsonobj.value("save_OODAData_url").toString("http://121.37.93.124:7980/api/v1/lavic_agent/saveOODAData");
    m_lavic_desktop_cfg.m_save_SmdforFldmd_urlstr = m_lavic_desktop_cfg.jsonobj.value("save_SmdforFldmd_url").toString("http://121.37.93.124:7980/api/v1/lavic_agent/saveSmdforFldmd");
    m_lavic_desktop_cfg.m_save_Variable_urlstr = m_lavic_desktop_cfg.jsonobj.value("save_Variable_url").toString("http://121.37.93.124:7980/api/v1/lavic_agent/saveVariable");
    m_lavic_desktop_cfg.m_select_FldmdForAgent_urlstr = m_lavic_desktop_cfg.jsonobj.value("select_FldmdForAgent_url").toString("http://121.37.93.124:7980/api/v1/lavic_agent/selectFldmdForAgent?agentKey=%1");
    m_lavic_desktop_cfg.m_update_Action_urlstr = m_lavic_desktop_cfg.jsonobj.value("update_Action_url").toString("http://121.37.93.124:7980/api/v1/lavic_agent/updateAction");
    m_lavic_desktop_cfg.m_update_Agent_urlstr = m_lavic_desktop_cfg.jsonobj.value("update_Agent_url").toString("http://121.37.93.124:7980/api/v1/lavic_agent/updateAgent");
    m_lavic_desktop_cfg.m_update_FldmdforAgent_urlstr = m_lavic_desktop_cfg.jsonobj.value("update_FldmdforAgent_url").toString("http://121.37.93.124:7980/api/v1/lavic_agent/updateFldmdforAgent");
    m_lavic_desktop_cfg.m_update_OODAData_urlstr = m_lavic_desktop_cfg.jsonobj.value("update_OODAData_url").toString("http://121.37.93.124:7980/api/v1/lavic_agent/updateOODAData");
    m_lavic_desktop_cfg.m_update_Smd_urlstr = m_lavic_desktop_cfg.jsonobj.value("update_Smd_url").toString("http://121.37.93.124:7980/api/v1/lavic_agent/updateSmd");
    m_lavic_desktop_cfg.m_update_Variable_urlstr = m_lavic_desktop_cfg.jsonobj.value("update_Variable_url").toString("http://121.37.93.124:7980/api/v1/lavic_agent/updateVariable");


    QString cache_dir = QCoreApplication::applicationDirPath() + QString::fromStdString("/cache");

    m_lavic_desktop_cfg.m_map_using_local = m_lavic_desktop_cfg.jsonobj.value("map_using_local").toBool(false);
    m_lavic_desktop_cfg.m_showmap = m_lavic_desktop_cfg.jsonobj.value("showmap").toBool(false);
    m_lavic_desktop_cfg.m_map_web_url = m_lavic_desktop_cfg.jsonobj.value("map_web_url").toString("https://tile.openstreetmap.org/{z}/{x}/{y}.png");
    m_lavic_desktop_cfg.m_map_elevation_dir = m_lavic_desktop_cfg.jsonobj.value("map_elevation_dir").toString(cache_dir+"/SaveMapTiles/Elevation");
    m_lavic_desktop_cfg.m_map_local_url = m_lavic_desktop_cfg.jsonobj.value("map_local_dir").toString("E:/SaveMapTiles/Google/Satellite/{z}/{x}-{y}.png");

    m_lavic_desktop_cfg.m_map_elevation_cache_dir = m_lavic_desktop_cfg.jsonobj.value("map_elevation_cache_dir").toString(cache_dir+"/SaveMapTiles/LocalElevation");
    m_lavic_desktop_cfg.m_map_image_cache_dir = m_lavic_desktop_cfg.jsonobj.value("map_image_cache_dir").toString(cache_dir+"/SaveMapTiles/LocalImage");

    m_lavic_desktop_cfg.m_localip = m_lavic_desktop_cfg.jsonobj.value("localip").toString("127.0.0.1");

    m_lavic_desktop_cfg.m_http_port = m_lavic_desktop_cfg.jsonobj.value("LavicDesktop_http_port").toInt(LAVICDESKTOP_HTTP_PORT);
    m_lavic_desktop_cfg.m_websocket_log_port = m_lavic_desktop_cfg.jsonobj.value("LavicDesktop_log_port").toInt(LAVICDESKTOP_LOG_PORT);
    m_lavic_desktop_cfg.m_websocket_review_port = m_lavic_desktop_cfg.jsonobj.value("LavicDesktop_review_port").toInt(LAVICDESKTOP_REVIEW_PORT);
    m_lavic_desktop_cfg.m_deconflictor_http_port = m_lavic_desktop_cfg.jsonobj.value("Deconflictor_http_port").toInt(DECONFLICTOR_HTTP_PORT);
    m_lavic_desktop_cfg.m_deconflictor_gui_http_port = m_lavic_desktop_cfg.jsonobj.value("Deconflictor_gui_http_port").toInt(DECONFLICTOR_GUI_HTTP_PORT);

}

void SettingsConfig::load_redis_cfg()
{
    QString path = QCoreApplication::applicationDirPath();
    QJsonObject jsonobj = read_json_file_object(path + "/cfg/rediscfg.json");

    m_redis_cfg.redis_ip_str = jsonobj.value("redis_ip").toString(default_redis_ip);
    m_redis_cfg.redis_port = jsonobj.value("redis_port").toInt(default_redis_port);

    m_redis_cfg.m_user_str = jsonobj.value("redis_user").toString("gaeactor");
    const QString redis_password = qEnvironmentVariable("REDIS_PASSWORD");
    m_redis_cfg.m_psswd_str = redis_password.isEmpty()
        ? jsonobj.value("redis_pwd").toString()
        : redis_password;
}

void SettingsConfig::load_gaeactor_cfg()
{
    QString path = QCoreApplication::applicationDirPath();
    QJsonObject jsonobj = read_json_file_object(path + "/cfg/settingsconfig.json");

    m_gaeactor_cfg.m_executeagentpatternurlstr = jsonobj.value("execute_agentpattern_url").toString("RuntimeData");
    m_gaeactor_cfg.m_executeagentdataurlstr = jsonobj.value("execute_agentdata_url").toString("AgentData");
    m_gaeactor_cfg.m_executerunningspeedurlstr = jsonobj.value("execute_runningspeed_url").toString("RunningSpeed");
    m_gaeactor_cfg.m_executepoicmdurlstr = jsonobj.value("execute_poicmd_url").toString("PoiCmd");
    m_gaeactor_cfg.m_runningspeedurlstr = jsonobj.value("get_runningspeed_url").toString("getRunningSpeed");


    m_gaeactor_cfg.m_localip = jsonobj.value("localip").toString("127.0.0.1");
    m_gaeactor_cfg.m_ip = m_gaeactor_cfg.m_localip;

    m_gaeactor_cfg.m_hub_http_port = jsonobj.value("gaeactor_hub_http_port").toInt(HTTP_PORT);
    m_gaeactor_cfg.m_hub_websocketport = jsonobj.value("gaeactor_hub_websocket_port").toInt(WEBSOCKET_PORT);

    m_gaeactor_cfg.m_hub_manager_http_port = jsonobj.value("gaeactor_hub_manager_http_port").toInt(HUBMANAGER_HTTP_PORT);
    m_gaeactor_cfg.m_hub_manager_websocketport = jsonobj.value("gaeactor_hub_manager_websocket_port").toInt(HUBMANAGER_LOG_WEBSOCKET_PORT);
    m_gaeactor_cfg.m_process_monitor_http_port = jsonobj.value("gaeactor_process_monitor_http_port").toInt(PROCESS_MONOTOR_HTTP_PORT);

    m_gaeactor_cfg.m_heartbeatwebsocketport = jsonobj.value("heartbeatwebsocketport").toInt(HEARTBEATWEBSOCKET_PORT);
    m_gaeactor_cfg.m_heartbeatwebInterval = jsonobj.value("heartbeatwebinterval").toInt(HEARTBEAT_INTERVAL);
    m_gaeactor_cfg.m_commsnrInterval = jsonobj.value("commsnr_update_interval").toInt(COMMSNR_UPDATE_INTERVAL);
    m_gaeactor_cfg.m_simparamsInterval = jsonobj.value("simparams_update_interval").toInt(SIMPARAMS_UPDATE_INTERVAL);
    m_gaeactor_cfg.m_refreshedgeInterval = jsonobj.value("refresh_edge_interval").toInt(REFRESH_EDGE_INTERVAL);

    m_gaeactor_cfg.m_sensorclusterdealInterval = jsonobj.value("sensorcluster_deal_interval").toInt(50);
    m_gaeactor_cfg.m_commphylardealInterval = jsonobj.value("commphylar_deal_interval").toInt(250);

    m_gaeactor_cfg.base_step_timeinterval = jsonobj.value("base_step_timeinterval").toInt(DEFAULT_BASE_STEP_TIMEINTERVAL);

    m_gaeactor_cfg.iff_begin_timeinterval = jsonobj.value("iff_begin_timeinterval").toInt(DEFAULT_BASE_STEP_TIMEINTERVAL);
    m_gaeactor_cfg.ooda_update_times = jsonobj.value("ooda_update_times").toInt(DEFAULT_OODA_UPDATE_TIMES);

    m_gaeactor_cfg.ooda_invalid_timeout = jsonobj.value("ooda_invalid_timeout").toInt(DEFAULT_OODA_INVALID_TIMEOUT);
    m_gaeactor_cfg.ooda_update_period = jsonobj.value("ooda_update_period").toInt(DEFAULT_OODA_UPDATE_PERIOD);
    m_gaeactor_cfg.agent_dt_min = jsonobj.value("agent_dt_min").toDouble(DEFAULT_AGENT_DT_MIN);
    m_gaeactor_cfg.agent_dt_max = jsonobj.value("agent_dt_max").toDouble(DEFAULT_AGENT_DT_MAX);
    m_gaeactor_cfg.agent_ncycles_min = jsonobj.value("agent_ncycles_min").toInt(DEFAULT_AGENT_NCYCLES_MIN);
    m_gaeactor_cfg.agent_ncycles_max = jsonobj.value("agent_ncycles_max").toInt(DEFAULT_AGENT_NCYCLES_MAX);
    m_gaeactor_cfg.record_local_memory = jsonobj.value("record_local_memory").toBool(false);
    m_gaeactor_cfg.evaluate_process_timeinterval = jsonobj.value("evaluate_process_timeinterval").toInt(1000);

    m_gaeactor_cfg.max_cells = jsonobj.value("max_cells").toInt(70);
    m_gaeactor_cfg.using_assign_res = jsonobj.value("using_assign_res").toBool(false);
    m_gaeactor_cfg.using_res = jsonobj.value("using_res").toInt(INDEX_MAPPING_RESOLUTION_15);

    m_gaeactor_cfg.using_res = m_gaeactor_cfg.using_res > 15 ? 15 : m_gaeactor_cfg.using_res;
    m_gaeactor_cfg.using_res = m_gaeactor_cfg.using_res < 1 ? 1 : m_gaeactor_cfg.using_res;

    m_gaeactor_cfg.m_LavicDesktop_log_port = jsonobj.value("LavicDesktop_log_port").toInt(LAVICDESKTOP_LOG_PORT);
    m_gaeactor_cfg.m_enable_gaector_hub_return = jsonobj.value("enable_gaector_hub_return").toBool(false);

    std::stringstream ss;
    ss<<" loading setting params :"<<path.toStdString()<<"/cfg/settingsconfig.json\n"
       <<" executeagentpatternurlstr "<<m_gaeactor_cfg.m_executeagentpatternurlstr.toStdString()<<" \n"
       <<" executeagentdataurlstr "<<m_gaeactor_cfg.m_executeagentdataurlstr.toStdString()<<" \n"
       <<" executerunningspeedurlstr "<<m_gaeactor_cfg.m_executerunningspeedurlstr.toStdString()<<" \n"
       <<" executepoicmdurlstr "<<m_gaeactor_cfg.m_executepoicmdurlstr.toStdString()<<" \n"
       <<" runningspeedurlstr "<<m_gaeactor_cfg.m_runningspeedurlstr.toStdString()<<" \n"
       <<" localip "<<m_gaeactor_cfg.m_localip.toStdString()<<" \n"
       <<" hub_http_port "<<m_gaeactor_cfg.m_hub_http_port<<" \n"
       <<" hub_websocketport "<<m_gaeactor_cfg.m_hub_websocketport<<" \n"
       <<" hub_manager_http_port "<<m_gaeactor_cfg.m_hub_manager_http_port<<" \n"
       <<" process_monitor_http_port "<<m_gaeactor_cfg.m_process_monitor_http_port<<" \n"
       <<" hub_manager_websocketport "<<m_gaeactor_cfg.m_hub_manager_websocketport<<" \n"
       <<" heartbeatwebsocketport "<<m_gaeactor_cfg.m_heartbeatwebsocketport<<" \n"
       <<" heartbeatwebInterval "<<m_gaeactor_cfg.m_heartbeatwebInterval<<" ms\n"
       <<" commsnrInterval "<<m_gaeactor_cfg.m_commsnrInterval<<" ms\n"
       <<" simparamsInterval "<<m_gaeactor_cfg.m_simparamsInterval<<" ms\n"
       <<" refreshedgeInterval "<<m_gaeactor_cfg.m_refreshedgeInterval<<" ms\n"
       <<" base_step_timeinterval "<<m_gaeactor_cfg.base_step_timeinterval<<" ms\n"
       <<" iff_begin_timeinterval "<<m_gaeactor_cfg.iff_begin_timeinterval<<" ms\n"
       <<" evaluate_process_timeinterval "<<m_gaeactor_cfg.evaluate_process_timeinterval<<" ms\n"
       <<" ooda_update_times "<<m_gaeactor_cfg.ooda_update_times<<" ms\n"
       <<" ooda_invalid_timeout "<<m_gaeactor_cfg.ooda_invalid_timeout<<" ms\n"
       <<" ooda_update_period "<<m_gaeactor_cfg.ooda_update_period<<" \n"
       <<" agent_dt_min "<<m_gaeactor_cfg.agent_dt_min<<" \n"
       <<" agent_dt_max "<<m_gaeactor_cfg.agent_dt_max<<" \n"
       <<" agent_ncycles_min "<<m_gaeactor_cfg.agent_ncycles_min<<" \n"
       <<" agent_ncycles_max "<<m_gaeactor_cfg.agent_ncycles_max<<" \n"
       <<" record_local_memory "<<m_gaeactor_cfg.record_local_memory<<" \n"
       <<" max_cells "<<m_gaeactor_cfg.max_cells<<" \n"
       <<" using_assign_res "<<m_gaeactor_cfg.using_assign_res<<" \n"
       <<" using_res "<<m_gaeactor_cfg.using_res<<" \n"
       <<" m_LavicDesktop_log_port "<<m_gaeactor_cfg.m_LavicDesktop_log_port<<" \n"
       <<" m_enable_gaector_hub_return "<<m_gaeactor_cfg.m_enable_gaector_hub_return<<" \n";

    TRACE_LOG_PRINT_EX2(ss);

}

void SettingsConfig::load_advanced_cfg()
{

    QString path = QCoreApplication::applicationDirPath();
    QJsonObject jsonobj = read_json_file_object(path + "/cfg/advancedsettings.json");


    m_advanced_cfg.cognitivecluster_threads = jsonobj.value("cognitivecluster_threads").toInt(5);
    m_advanced_cfg.commcluster_frame_threads = jsonobj.value("commcluster_frame_threads").toInt(5);
    m_advanced_cfg.commcluster_ecal_sync_frame_threads = jsonobj.value("commcluster_ecal_sync_frame_threads").toInt(5);
    m_advanced_cfg.commphysicallayer_threads = jsonobj.value("commphysicallayer_threads").toInt(5);
    m_advanced_cfg.doctrinecluster_threads = jsonobj.value("doctrinecluster_threads").toInt(5);
    m_advanced_cfg.sensorcluster_route_theads = jsonobj.value("sensorcluster_route_theads").toInt(5);

    m_advanced_cfg.gaeactor_hub_data_frame_threads = jsonobj.value("gaeactor_hub_data_frame_threads").toInt(5);
    m_advanced_cfg.gaeactor_hub_event_frame_threads = jsonobj.value("gaeactor_hub_event_frame_threads").toInt(5);
    m_advanced_cfg.gaeactor_hub_action_event_threads = jsonobj.value("gaeactor_hub_action_event_threads").toInt(4);
    m_advanced_cfg.gaeactor_hub_http_event_threads = jsonobj.value("gaeactor_hub_http_event_threads").toInt(5);
    m_advanced_cfg.gaeactor_hub_heartbeat_event_threads = jsonobj.value("gaeactor_hub_heartbeat_event_threads").toInt(5);
    m_advanced_cfg.gaeactor_hub_data_commstacksendframe_threads = jsonobj.value("gaeactor_hub_data_commstacksendframe_threads").toInt(5);
    m_advanced_cfg.gaeactor_hub_data_ecal_sync_frame_threads = jsonobj.value("gaeactor_hub_data_ecal_sync_frame_threads").toInt(5);
    m_advanced_cfg.gaeactor_hub_data_custom_msg_frame_threads = jsonobj.value("gaeactor_hub_data_custom_msg_frame_threads").toInt(5);
    m_advanced_cfg.gaeactor_hub_patterncreateinstance_threads = jsonobj.value("gaeactor_hub_patterncreateinstance_threads").toInt(5);
    m_advanced_cfg.gaeactor_hub_detect_event_threads = jsonobj.value("gaeactor_hub_detect_event_threads").toInt(4);
    m_advanced_cfg.gaeactor_hub_agent_step_threads = jsonobj.value("gaeactor_hub_agent_step_threads").toInt(4);


}

void SettingsConfig::update_redis_cfg(const REDIS_CFG &_redis_cfg)
{
    m_redis_cfg = _redis_cfg;
}

void SettingsConfig::update_lavicdesktop_cfg()
{
    m_lavic_desktop_cfg.jsonobj.insert("recording", m_lavic_desktop_cfg.m_recording);
	QString path = QCoreApplication::applicationDirPath();
    write_json_file_object(path + "/cfg/lavic_desktopcfg.json", m_lavic_desktop_cfg.jsonobj);


}

SettingsConfig::SettingsConfig(QObject *parent)
{
    init();
}

void SettingsConfig::init()
{
    load_advanced_cfg();
    load_gaeactor_cfg();
    load_lavicdesktop_cfg();
    load_redis_cfg();
}

SettingsConfig::GAEACTOR_CFG &SettingsConfig::gaeactor_cfg()
{
    return m_gaeactor_cfg;
}

SettingsConfig::ADVANCED_CFG &SettingsConfig::advanced_cfg()
{
    return m_advanced_cfg;
}

SettingsConfig::REDIS_CFG &SettingsConfig::redis_cfg()
{
    return m_redis_cfg;
}

void SettingsConfig::updateRecordstatus(bool bRedord)
{
    m_lavic_desktop_cfg.m_recording = bRedord;
    update_lavicdesktop_cfg();
}

void SettingsConfig::setGroupname(const QString &newGroupname)
{
    m_groupname = newGroupname;
}

void SettingsConfig::updateLogDir(const QString &simid)
{
    m_log_dir = QString("%1/OriginalData/%2-%3/%4").arg(QDir::currentPath()).arg(QDateTime::currentDateTime().toUTC().toString("yyyyMMddhhmm")).arg(simid).arg(m_groupname);

    std::stringstream ss;
    ss<<" log_root_dir "<<get_log_dir(E_LOG_DIR_TYPE_ROOT).toStdString();
    ss<<" log_agentdata_dir "<<get_log_dir(E_LOG_DIR_TYPE_AGENT_DATA).toStdString();
    ss<<" log_partterndata_dir "<<get_log_dir(E_LOG_DIR_TYPE_PARTTERN_DATA).toStdString();
    ss<<" log_formationsdata_dir "<<get_log_dir(E_LOG_DIR_TYPE_FORMATIONS_DATA).toStdString();
    ss<<" log_doctrinesconfig_dir "<<get_log_dir(E_LOG_DIR_TYPE_DOCTRINES_CFG).toStdString();
    ss<<" log_expermentconfig_dir "<<get_log_dir(E_LOG_DIR_TYPE_EXPERMENT_CFG).toStdString();
    ss<<" log_debuginfo_dir "<<get_log_dir(E_LOG_DIR_TYPE_DEBUGINFO_CFG).toStdString();
    ss<<" log_reviewdata_dir "<<get_log_dir(E_LOG_DIR_TYPE_RECORD_REVIEW_DATA).toStdString();
    TRACE_LOG_PRINT_EX2(ss);
}

std::string SettingsConfig::getTopicChannelFormat(const std::string &topic)
{
    auto toppicname = QString("[%1]-[%2]-[%3]").arg(QString::fromStdString(getHostName()))
                          .arg(m_groupname)
                          .arg(QString::fromStdString(topic));
    std::string topicformat = toppicname.toStdString();
    return topicformat;
}

std::string SettingsConfig::getHostName()
{
    auto localhostname = QHostInfo::localHostName();
    QHostInfo hostInfo = QHostInfo::fromName(QHostInfo::localHostName());
    if (hostInfo.error() == QHostInfo::NoError) {
        return localhostname.toStdString();
    } else {
        return "";
    }
}

std::string SettingsConfig::getHostGroupName()
{
    QString commservicename = QString("[%1]-[%2]").arg(QString::fromStdString(getHostName())).arg(groupname());
    return commservicename.toStdString();
}

std::string SettingsConfig::getCommserviceName()
{
    QString commservicename = QString("[%1]-[%2]-[%3]").arg(QString::fromStdString(getHostName())).arg(groupname()).arg(QCoreApplication::applicationName());
    return commservicename.toStdString();
}


SettingsConfig::LAVICDESKTOP_CFG &SettingsConfig::lavic_desktop_cfg()
{
    return m_lavic_desktop_cfg;
}


void SettingsConfig::set_lavicdesktop_http_port(quint16 newHttp_port)
{
    m_lavic_desktop_cfg.m_http_port = newHttp_port;
}

void SettingsConfig::set_gaeactor_hub_manager_websocketport(quint16 newWebsocketport)
{
    m_gaeactor_cfg.m_hub_manager_websocketport = newWebsocketport;
}


void SettingsConfig::set_gaeactor_hub_http_port(quint16 newHttp_port)
{
    m_gaeactor_cfg.m_hub_http_port = newHttp_port;
}

void SettingsConfig::set_gaeactor_hub_websocketport(quint32 newWebsocketport)
{
    m_gaeactor_cfg.m_hub_websocketport = newWebsocketport;
}

void SettingsConfig::set_heartbeat_websocketport(quint32 newHeartbeatwebsocketport)
{
    m_gaeactor_cfg.m_heartbeatwebsocketport = newHeartbeatwebsocketport;
}

void SettingsConfig::set_localip(const QString &_localip)
{
    m_gaeactor_cfg.m_localip = _localip;
}

void SettingsConfig::set_base_step_timeinterval(uint64_t _base_step_timeinterval)
{
    m_gaeactor_cfg.base_step_timeinterval = _base_step_timeinterval;
}

void SettingsConfig::set_gaeactor_hub_manager_http_port(quint16 newHttp_port)
{
    m_gaeactor_cfg.m_hub_manager_http_port = newHttp_port;
}

void SettingsConfig::set_gaeactorprocess_monitor_http_port(quint16 newHttp_port)
{
    m_gaeactor_cfg.m_process_monitor_http_port = newHttp_port;
}


QJsonDocument SettingsConfig::read_json_file(QIODevice *file)
{
    QByteArray qba = file->readAll();
    QJsonParseError error;
    QJsonDocument document = QJsonDocument::fromJson(qba, &error);
    if (error.error != QJsonParseError::NoError)
    {
        int char_offset = error.offset;
        QByteArray qba_left = qba.left(char_offset);
    }
    return document;
}

QJsonDocument SettingsConfig::read_json_file(const QString &path)
{
    QFile file(path);
    if (!QFileInfo(path).exists()) {
    }
    if (!file.open(QIODevice::ReadOnly))
    {
    }
    QJsonDocument doc = read_json_file(&file);
    file.close();
    return doc;
}

QJsonObject SettingsConfig::read_json_file_object(const QString &path)
{
    QJsonDocument doc = read_json_file(path);
    if (!doc.isObject())
    {
    }
    return doc.object();
}

void SettingsConfig::write_json_file_object(const QString& path, const QJsonObject& obj)
{
    QJsonDocument doc;
    doc.setObject(obj);
    QFile file(path);
    if (file.open(QFile::WriteOnly))
    {
        file.write(doc.toJson());
        file.flush();
    }
}

QString SettingsConfig::json_object_to_string(QJsonObject qjo, bool compact)
{
    QJsonDocument doc(qjo);
    if (compact) {
        return QString(doc.toJson(QJsonDocument::Compact));
    }
    else {
        return QString(doc.toJson(QJsonDocument::Indented));
    }
}

QJsonObject SettingsConfig::string_to_json_object(QString in)
{
    QJsonObject obj;
    QJsonDocument doc = QJsonDocument::fromJson(in.toUtf8());

    // check validity of the document
    if (!doc.isNull())
    {
        if (doc.isObject())
        {
            obj = doc.object();
        }
        else
        {
            return obj;
        }
    }
    else
    {
        return obj;
    }
    return obj;
}

QString SettingsConfig::get_log_dir(E_LOG_DIR_TYPE dir_type)
{
    QString dir_path = m_log_dir;
    switch (dir_type)
    {
    case E_LOG_DIR_TYPE_ROOT:break;
    case E_LOG_DIR_TYPE_RECORD_REVIEW_DATA:dir_path = QString("%1/reviewdata").arg(m_log_dir);break;
    case E_LOG_DIR_TYPE_AGENT_DATA:dir_path = QString("%1/agentdata").arg(m_log_dir);break;
    case E_LOG_DIR_TYPE_PARTTERN_DATA:dir_path = QString("%1/partterndata").arg(m_log_dir);break;
    case E_LOG_DIR_TYPE_FORMATIONS_DATA:dir_path = QString("%1/formationsdata").arg(m_log_dir);break;
    case E_LOG_DIR_TYPE_DOCTRINES_CFG:dir_path = QString("%1/doctrinesconfig").arg(m_log_dir);break;
    case E_LOG_DIR_TYPE_EXPERMENT_CFG:dir_path = QString("%1/experimentconfig").arg(m_log_dir);break;
    case E_LOG_DIR_TYPE_DEBUGINFO_CFG:dir_path = QString("%1/debugdata").arg(m_log_dir);break;
    default:
        break;
    }
    QDir dir(dir_path);
    if(!dir.exists())
    {
        if(!dir.mkpath(dir_path))
        {
        }
    }
    return dir_path;
}

QString SettingsConfig::get_base_log_dir()
{
    return m_log_dir;
}

void SettingsConfig::set_base_log_dir(const QString &dir)
{
    m_log_dir = dir;
    std::stringstream ss;
    ss<<" log_root_dir "<<get_log_dir(E_LOG_DIR_TYPE_ROOT).toStdString();
    ss<<" log_agentdata_dir "<<get_log_dir(E_LOG_DIR_TYPE_AGENT_DATA).toStdString();
    ss<<" log_partterndata_dir "<<get_log_dir(E_LOG_DIR_TYPE_PARTTERN_DATA).toStdString();
    ss<<" log_formationsdata_dir "<<get_log_dir(E_LOG_DIR_TYPE_FORMATIONS_DATA).toStdString();
    ss<<" log_doctrinesconfig_dir "<<get_log_dir(E_LOG_DIR_TYPE_DOCTRINES_CFG).toStdString();
    ss<<" log_expermentconfig_dir "<<get_log_dir(E_LOG_DIR_TYPE_EXPERMENT_CFG).toStdString();
    ss<<" log_debuginfo_dir "<<get_log_dir(E_LOG_DIR_TYPE_DEBUGINFO_CFG).toStdString();
    ss<<" log_reviewdata_dir "<<get_log_dir(E_LOG_DIR_TYPE_RECORD_REVIEW_DATA).toStdString();
    TRACE_LOG_PRINT_EX2(ss);
}
