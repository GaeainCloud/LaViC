#ifndef SETTINGSCONFIG_H
#define SETTINGSCONFIG_H
#include <QObject>
#include <QIODevice>
#include <QJsonObject>

#include "gaeactor_utils_global.h"
#include "head_define.h"


class GAEACTOR_UTILS_EXPORT SettingsConfig:public QObject
{
    Q_OBJECT
public:
    typedef struct tagLavicDesktopCfg
    {
        QString m_tokenstr;
        QString m_getagentdataurlstr;
        QString m_getagentpatternurlstr;
        QString m_addagentpatternurlstr;
        QString m_updateagentpatternurlstr;
        QString m_deleteagentpatternurlstr;
        QString m_executeagentpatternurlstr;
        QString m_executeagentdataurlstr;
        QString m_executerunningspeedurlstr;
        QString m_executepoicmdurlstr;
        QString m_runningspeedurlstr;


        QString m_delete_action_urlstr;
        QString m_delete_agentdata_urlstr;
        QString m_delete_FldmdforAgent_urlstr;
        QString m_delete_OODAData_urlstr;
        QString m_delete_Variable_urlstr;
        QString m_get_AgentByIdurlstr;
        QString m_get_AgentByAgentIdurlstr;
        QString m_save_Action_urlstr;
        QString m_save_agentdata_urlstr;
        QString m_save_FldmdForAgent_urlstr;
        QString m_save_OODAData_urlstr;
        QString m_save_SmdforFldmd_urlstr;
        QString m_save_Variable_urlstr;
        QString m_select_FldmdForAgent_urlstr;
        QString m_update_Action_urlstr;
        QString m_update_Agent_urlstr;
        QString m_update_FldmdforAgent_urlstr;
        QString m_update_OODAData_urlstr;
        QString m_update_Smd_urlstr;
        QString m_update_Variable_urlstr;

        bool display_remote;
        QString display_remote_url;
        bool m_recording;


        bool m_map_using_local;
        bool m_showmap;
        QString m_map_web_url;
        QString m_map_elevation_dir;
        QString m_map_local_url;

        QString m_map_elevation_cache_dir;
        QString m_map_image_cache_dir;

        QString m_localip;

        int m_http_port;
        int m_websocket_log_port;
        int m_websocket_review_port;

        int m_deconflictor_http_port;
        int m_deconflictor_gui_http_port;

        QJsonObject jsonobj;
    }LAVICDESKTOP_CFG;


    typedef struct tagRedisCfg
    {
        QString redis_ip_str;
        int redis_port;
        QString m_user_str;
        QString m_psswd_str;
    }REDIS_CFG;

    typedef struct tagGaeactorCfg
    {
        QString m_executeagentpatternurlstr;
        QString m_executeagentdataurlstr;
        QString m_executerunningspeedurlstr;
        QString m_executepoicmdurlstr;
        QString m_runningspeedurlstr;

        QString m_ip;
        QString m_localip;

        quint16 m_hub_http_port;
        quint16 m_hub_websocketport;

        quint16 m_process_monitor_http_port;

        quint16 m_hub_manager_http_port;
        quint16 m_hub_manager_websocketport;

        quint16 m_heartbeatwebsocketport;
        quint32 m_heartbeatwebInterval;
        qint32 m_commsnrInterval;
        quint32 m_simparamsInterval;
        quint32 m_refreshedgeInterval;
        quint32 m_sensorclusterdealInterval;
        quint32 m_commphylardealInterval;

        quint16 m_LavicDesktop_log_port;

        bool m_enable_gaector_hub_return;

        uint64_t base_step_timeinterval;
        uint64_t iff_begin_timeinterval;
        uint64_t ooda_update_times;
        uint64_t ooda_invalid_timeout;
        uint64_t ooda_update_period;

        uint32_t agent_ncycles_min;
        uint32_t agent_ncycles_max;
        double agent_dt_min;
        double agent_dt_max;

        uint32_t max_cells;
        bool using_assign_res;
        uint32_t using_res;
        bool record_local_memory;

        uint64_t evaluate_process_timeinterval;
    }GAEACTOR_CFG;


    typedef struct tagAdvancedCfg
    {
        uint32_t cognitivecluster_threads;
        uint32_t commcluster_frame_threads;
        uint32_t commcluster_ecal_sync_frame_threads;
        uint32_t commphysicallayer_threads;
        uint32_t doctrinecluster_threads;
        uint32_t sensorcluster_route_theads;
        uint32_t gaeactor_hub_data_frame_threads;
        uint32_t gaeactor_hub_event_frame_threads;
        uint32_t gaeactor_hub_action_event_threads;
        uint32_t gaeactor_hub_http_event_threads;
        uint32_t gaeactor_hub_heartbeat_event_threads;
        uint32_t gaeactor_hub_data_commstacksendframe_threads;
        uint32_t gaeactor_hub_data_ecal_sync_frame_threads;
        uint32_t gaeactor_hub_data_custom_msg_frame_threads;
        uint32_t gaeactor_hub_patterncreateinstance_threads;
        uint32_t gaeactor_hub_detect_event_threads;
        uint32_t gaeactor_hub_agent_step_threads;

    }ADVANCED_CFG;

    typedef struct tagSimParams
    {
        double m_runningspeed;

        //物理1s  推进仿真的秒数
        UINT64 m_old_heartbeat_one_second_sim_step_second;
        UINT64 m_heartbeat_one_second_sim_step_second;
        double m_sim_timestamp;
        double m_physics_timestamp;
        UINT64 m_utc_timestamp_begin;
        double m_dt;
        UINT32 m_step_interval;
        UINT32 m_slient_time_gap;
        double m_outputFreq;
    }SIMPARAMS;

    static SettingsConfig & getInstance();
    virtual ~SettingsConfig();


    void load_lavicdesktop_cfg();
    void load_redis_cfg();
    void load_gaeactor_cfg();
    void load_advanced_cfg();
    /////////////////////////////////////////////////////////////

    void update_redis_cfg(const REDIS_CFG& _redis_cfg);
    /////////////////////////////////////////////////////////////

    void update_lavicdesktop_cfg();
    inline QString lavicdesktop_http_url() const
    {
        QString str = QString("http://%1:%2").arg(lavicdesktop_localip()).arg(QString::number(lavicdesktop_http_port()));
        return str;
    }

    inline QString deconflictor_http_url() const
    {
        QString str = QString("http://%1:%2").arg(lavicdesktop_localip()).arg(QString::number(deconflictor_http_port()));
        return str;
    }

    inline QString deconflictor_gui_http_url() const
    {
        QString str = QString("http://%1:%2").arg(lavicdesktop_localip()).arg(QString::number(deconflictor_gui_http_port()));
        return str;
    }

    inline quint16 deconflictor_http_port() const
    {
        return m_lavic_desktop_cfg.m_deconflictor_http_port;
    }
    inline quint16 deconflictor_gui_http_port() const
    {
        return m_lavic_desktop_cfg.m_deconflictor_gui_http_port;
    }

    inline quint16 lavicdesktop_http_port() const
    {
        return m_lavic_desktop_cfg.m_http_port;
    }

    inline quint16 lavicdesktop_websocket_log_port_port() const
    {
        return m_lavic_desktop_cfg.m_websocket_log_port;
    }

    inline quint16 lavicdesktop_websocket_review_port_port() const
    {
        return m_lavic_desktop_cfg.m_websocket_review_port;
    }

    void set_lavicdesktop_http_port(quint16 newHttp_port);
    inline std::string deconflictor_connect_url() const
    {
        return "http://" + m_lavic_desktop_cfg.m_localip.toStdString() + ":" + std::to_string(m_lavic_desktop_cfg.m_deconflictor_http_port);
    }


    inline std::string deconflictor_gui_connect_url() const
    {
        return "http://" + m_lavic_desktop_cfg.m_localip.toStdString() + ":" + std::to_string(m_lavic_desktop_cfg.m_deconflictor_gui_http_port);
    }


    inline std::string lavicdesktop_connect_url() const
    {
        return "http://" + m_lavic_desktop_cfg.m_localip.toStdString() + ":" + std::to_string(m_lavic_desktop_cfg.m_http_port);
    }

    inline QString lavicdesktop_localip() const
    {
        return m_lavic_desktop_cfg.m_localip;
    }

    void updateRecordstatus(bool bRedord);

    /////////////////////////////////////////////////////////////
    inline quint16 gaeactor_hub_manager_http_port() const
    {
        return m_gaeactor_cfg.m_hub_manager_http_port;
    }
    inline quint16 process_monitor_http_port() const
    {
        return m_gaeactor_cfg.m_process_monitor_http_port;
    }


    void set_gaeactorprocess_monitor_http_port(quint16 newHttp_port);


    void set_gaeactor_hub_manager_http_port(quint16 newHttp_port);
    inline quint16 gaeactor_hub_manager_websocketport() const
    {
        return m_gaeactor_cfg.m_hub_manager_websocketport;
    }

    void set_gaeactor_hub_manager_websocketport(quint16 newWebsocketport);

    inline QString gaeactor_hub_manager_localip() const
    {
        return m_gaeactor_cfg.m_localip;
    }

    inline std::string gaeactor_hub_manager_connect_url() const
    {
        return "http://"+m_gaeactor_cfg.m_localip.toStdString()+":"+std::to_string(m_gaeactor_cfg.m_hub_manager_http_port);
    }

    inline std::string gaeactor_process_monitor_connect_url() const
    {
        return "http://"+m_gaeactor_cfg.m_localip.toStdString()+":"+std::to_string(m_gaeactor_cfg.m_process_monitor_http_port);
    }

    inline QString gaeactor_process_monitor_http_url() const
    {
        QString str = QString("http://%1:%2").arg(gaeactor_hub_manager_localip()).arg(QString::number(process_monitor_http_port()));
        return str;
    }

    inline QString gaeactor_hub_manager_http_url() const
    {
        QString str = QString("http://%1:%2").arg(gaeactor_hub_manager_localip()).arg(QString::number(gaeactor_hub_manager_http_port()));
        return str;
    }

    /////////////////////////////////////////////////////////////
    inline QString gaeactor_ip() const
    {
        return m_gaeactor_cfg.m_ip;
    }

    inline quint16 gaeactor_hub_http_port() const
    {
        return m_gaeactor_cfg.m_hub_http_port;
    }

    void set_gaeactor_hub_http_port(quint16 newHttp_port);

    inline quint16 gaeactor_hub_websocketport() const
    {
        return m_gaeactor_cfg.m_hub_websocketport;
    }


    void set_gaeactor_hub_websocketport(quint32 newWebsocketport);

    inline quint16 heartbeat_websocketport() const
    {
        return m_gaeactor_cfg.m_heartbeatwebsocketport;
    }

    void set_heartbeat_websocketport(quint32 newHeartbeatwebsocketport);

    void set_localip(const QString& _localip);

    inline QString gaeactor_hub_localip() const
    {
        return m_gaeactor_cfg.m_localip;
    }

    inline quint32 heartbeatwebInterval() const
    {
        return m_gaeactor_cfg.m_heartbeatwebInterval;
    }

    inline qint32 commsnrInterval() const
    {
        return m_gaeactor_cfg.m_commsnrInterval;
    }
    inline quint32 simparamsInterval() const
    {
        return m_gaeactor_cfg.m_simparamsInterval;
    }
    inline quint32 refreshedgeInterval() const
    {
        return m_gaeactor_cfg.m_refreshedgeInterval;
    }

    inline quint32 sensorclusterdealInterval() const
    {
        return m_gaeactor_cfg.m_sensorclusterdealInterval;
    }

    inline quint32 commphylardealInterval() const
    {
        return m_gaeactor_cfg.m_commphylardealInterval;
    }

    void set_base_step_timeinterval(uint64_t _base_step_timeinterval);
    inline uint64_t base_step_timeinterval() const
    {
        return m_gaeactor_cfg.base_step_timeinterval;
    }


    inline uint64_t iff_begin_timeinterval() const
    {
        return m_gaeactor_cfg.iff_begin_timeinterval;
    }

    inline uint64_t ooda_update_times() const
    {
        return m_gaeactor_cfg.ooda_update_times;
    }

    inline uint64_t ooda_invalid_timeout() const
    {
        return m_gaeactor_cfg.ooda_invalid_timeout;
    }

    inline uint64_t ooda_update_period() const
    {
        return m_gaeactor_cfg.ooda_update_period;
    }

    inline uint64_t agent_dt_min() const
    {
        return m_gaeactor_cfg.agent_dt_min;
    }
    inline uint64_t agent_dt_max() const
    {
        return m_gaeactor_cfg.agent_dt_max;
    }
    inline uint64_t agent_ncycles_min() const
    {
        return m_gaeactor_cfg.agent_ncycles_min;
    }
    inline uint64_t agent_ncycles_max() const
    {
        return m_gaeactor_cfg.agent_ncycles_max;
    }

    inline bool record_local_memory() const
    {
        return m_gaeactor_cfg.record_local_memory;
    }
    inline uint64_t evaluate_process_timeinterval() const
    {
        return m_gaeactor_cfg.evaluate_process_timeinterval;
    }



    inline std::string gaeactor_hub_connect_url() const
    {
        return "http://"+m_gaeactor_cfg.m_localip.toStdString()+":"+std::to_string(m_gaeactor_cfg.m_hub_http_port);
    }

    inline QString gaeactor_hub_http_url() const
    {
        QString str = QString("http://%1:%2").arg(m_gaeactor_cfg.m_localip).arg(QString::number(m_gaeactor_cfg.m_hub_http_port));
        return str;
    }
    inline QString gaeactor_hub_websocket_url()
    {
        QString str = QString("ws://%1:%2").arg(m_gaeactor_cfg.m_localip).arg(QString::number(m_gaeactor_cfg.m_hub_websocketport));
        return str;
    }
    /////////////////////////////////////////////////////////////
    LAVICDESKTOP_CFG &lavic_desktop_cfg();
    REDIS_CFG  &redis_cfg();
    GAEACTOR_CFG  &gaeactor_cfg();
    ADVANCED_CFG  &advanced_cfg();
    /////////////////////////////////////////////////////////////
    static QJsonDocument read_json_file(QIODevice *file);
    static QJsonDocument read_json_file(const QString &path);
    static QJsonObject read_json_file_object(const QString &path);
    static void write_json_file_object(const QString& path, const QJsonObject& obj);
    static QString json_object_to_string(QJsonObject qjo, bool compact = true);
    static QJsonObject string_to_json_object(QString in);
    /////////////////////////////////////////////////////////////
    inline QString groupname() const
    {
        return m_groupname;
    }
    enum E_LOG_DIR_TYPE
    {
        E_LOG_DIR_TYPE_ROOT,
        E_LOG_DIR_TYPE_RECORD_REVIEW_DATA,
        E_LOG_DIR_TYPE_AGENT_DATA,
        E_LOG_DIR_TYPE_PARTTERN_DATA,
        E_LOG_DIR_TYPE_FORMATIONS_DATA,
        E_LOG_DIR_TYPE_DOCTRINES_CFG,
        E_LOG_DIR_TYPE_EXPERMENT_CFG,
        E_LOG_DIR_TYPE_DEBUGINFO_CFG,
    };
    QString get_log_dir(E_LOG_DIR_TYPE dir_type);
    QString get_base_log_dir();
    void set_base_log_dir(const QString& dir);
    void setGroupname(const QString &newGroupname);
    void updateLogDir(const QString &simid);

    std::string getTopicChannelFormat(const std::string& topic);

    std::string getHostName();
    std::string getHostGroupName();

    std::string getCommserviceName();

private:
    SettingsConfig(QObject *parent = nullptr);
    void init();

private:
    LAVICDESKTOP_CFG m_lavic_desktop_cfg;

    REDIS_CFG m_redis_cfg;

    GAEACTOR_CFG m_gaeactor_cfg;

    ADVANCED_CFG m_advanced_cfg;
    QString m_groupname;
    QString m_log_dir;
public:
    SIMPARAMS m_simparams;
};

#endif // CONFIGMANAGER_H
