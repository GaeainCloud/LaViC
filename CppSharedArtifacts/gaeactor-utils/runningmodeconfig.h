#ifndef RUNNINGMODECONFIG_H
#define RUNNINGMODECONFIG_H
#include <QObject>
#include "gaeactor_utils_global.h"

#include <QIODevice>

#define DECLARE_SETTING_VARIABLE(VARNAME)\
    private:\
    std::atomic_bool VARNAME;\
    public:\
    inline bool get_##VARNAME() const {\
        return VARNAME;\
    };\
    inline void set_##VARNAME(bool bset){\
        VARNAME = bset;\
    };\

namespace runningmode {
struct tagRunningModeParam
{
    bool _USING_TRANS_MODE_POSDATA;
    bool _USING_TRANS_MODE_POSDATA_POI;
    bool _USING_TRANS_MODE_SENSORDATA;
    bool _USING_TRANS_MODE_EVENTDATA;
    bool _USING_TRANS_MODE_SMDINFODATA;
    bool _USING_DEAL_UPDATE_EVENT;
    bool _USING_DEAL_SENSINGMEDIA_FILTER;
    bool _USING_DEAL_ATTACHED_FILTER;
    bool _USING_DEAL_ATTACHED_GENERATE;
    bool _USING_DEAL_EVENT_BY_TIMESTAMP_ORDER;
    bool _USING_DEAL_GENERATE_SENSE_BY_SWEEP;
    bool _USING_DEAL_HIGH_TRIPLE_SPEED;
    bool _USING_RECORD_RECEIVE_DATA;
    bool _USING_RECORD_REVIEW_DATA;
    bool _USING_RECORD_HDF5_DATA;
    bool _USING_RECORD_HDF5_DATA_USERDEF;
    bool _USING_RECORD_HDF5_DATA_INERVALVAR;
    bool _USING_RECORD_HDF5_DATA_AGENTPOS;
    bool _USING_RECORD_SQLITE_DATA;
    bool _USING_CREATE_BY_RUNTIMEDATA;
    bool _USING_EXPERIMENT_AUTO_START;
    bool _MODE_USING_FILTER_TARGET;
    bool _MODE_USING_ECHO_GENERATE_DIRECT;
    bool _MODE_USING_DEBUG_INFO;
    bool _MODE_USING_CLEAR_OLD_SENSOR_SENSINGMEDIA_FORCE_COVER_MODE;
    bool _MODE_USING_RUNNING_PARALLEL_MODE;
    bool _MODE_USING_939_MODE;
};
class GAEACTOR_UTILS_EXPORT RunningModeConfig:public QObject
{
    Q_OBJECT
public:
    static RunningModeConfig & getInstance();
    virtual ~RunningModeConfig();
    void load();

    // Entity snapshots are recording data, not full runtime diagnostics.  Keep
    // them available when an output backend requests them even if the global
    // debug switch is intentionally disabled in production.
    inline bool should_collect_agent_position_record() const
    {
        return get_MODE_USING_DEBUG_INFO()
            || get_USING_RECORD_SQLITE_DATA()
            || get_USING_RECORD_HDF5_DATA_AGENTPOS();
    }

    inline bool should_collect_agent_info_record() const
    {
        return get_MODE_USING_DEBUG_INFO()
            || get_USING_RECORD_SQLITE_DATA();
    }

    inline bool should_publish_record_stream() const
    {
        return should_collect_agent_position_record()
            || should_collect_agent_info_record();
    }

    void update(const tagRunningModeParam &_tagRunningModeParam);

    void set_refresh_event_by_thread(bool bRefresh);
    void set_refresh_event_by_driver(bool bRefresh);

    qint64 restart_process(const QString& exename, const QStringList &arguments = QStringList());

    qint64 start_process_detached(const QString& exename, const QStringList &arguments = QStringList());

    qint64 start_process(const QString& exename,const QStringList & arguments = QStringList());

    bool is_process_running(const QString& exename) const;

    void kill_process(const QString& exename);

private:
    RunningModeConfig(QObject *parent = nullptr);

    QJsonDocument read_json_file(QIODevice *file);
    QJsonDocument read_json_file(const QString &path);
    QJsonObject read_json_file_object(const QString &path);
    void write_json_file_object(const QString& path, const QJsonObject& obj);
    QString json_object_to_string(QJsonObject qjo, bool compact = true);
    QJsonObject string_to_json_object(QString in);
private:
    ///////////////////////////////////////////////////////////////
    //STEP_RUNNING_MODE
    DECLARE_SETTING_VARIABLE(START_RUN_STEP)
    ///////////////////////////////////////////////////////////////
    //TRANS_POSDATA
    DECLARE_SETTING_VARIABLE(USING_TRANS_MODE_POSDATA);
    //TRANS_POSDATA
    DECLARE_SETTING_VARIABLE(USING_TRANS_MODE_POSDATA_POI);
    DECLARE_SETTING_VARIABLE(USING_TRANS_MODE_SENSORDATA);
    DECLARE_SETTING_VARIABLE(USING_TRANS_MODE_EVENTDATA);
    DECLARE_SETTING_VARIABLE(USING_TRANS_MODE_SMDINFODATA);
    DECLARE_SETTING_VARIABLE(USING_RECORD_RECEIVE_DATA);

    DECLARE_SETTING_VARIABLE(USING_RECORD_REVIEW_DATA);
    DECLARE_SETTING_VARIABLE(USING_RECORD_HDF5_DATA);
    DECLARE_SETTING_VARIABLE(USING_RECORD_HDF5_DATA_USERDEF);
    DECLARE_SETTING_VARIABLE(USING_RECORD_HDF5_DATA_INERVALVAR);
    DECLARE_SETTING_VARIABLE(USING_RECORD_HDF5_DATA_AGENTPOS);
    DECLARE_SETTING_VARIABLE(USING_RECORD_SQLITE_DATA);
    //处理检测更新事件
    DECLARE_SETTING_VARIABLE(USING_DEAL_UPDATE_EVENT);
    //感知域条件过滤
    DECLARE_SETTING_VARIABLE(USING_DEAL_SENSINGMEDIA_FILTER);
    DECLARE_SETTING_VARIABLE(USING_DEAL_ATTACHED_FILTER);
    DECLARE_SETTING_VARIABLE(USING_DEAL_ATTACHED_GENERATE);
    //按时间戳处理事件
    DECLARE_SETTING_VARIABLE(USING_DEAL_EVENT_BY_TIMESTAMP_ORDER);
    DECLARE_SETTING_VARIABLE(USING_DEAL_GENERATE_SENSE_BY_SWEEP);
    DECLARE_SETTING_VARIABLE(USING_DEAL_HIGH_TRIPLE_SPEED);    
    DECLARE_SETTING_VARIABLE(USING_CREATE_BY_RUNTIMEDATA);
    DECLARE_SETTING_VARIABLE(USING_EXPERIMENT_AUTO_START);
    ///////////////////////////////////////////////////////////////
    //MODE_OPTION
    //感知域刷新时，强制清理感知域旧的信息
    DECLARE_SETTING_VARIABLE(MODE_USING_CLEAR_OLD_SENSOR_SENSINGMEDIA_FORCE_COVER_MODE);
    DECLARE_SETTING_VARIABLE(MODE_USING_FILTER_TARGET);
    DECLARE_SETTING_VARIABLE(MODE_USING_ECHO_GENERATE_DIRECT);
    //生成调试信息
    DECLARE_SETTING_VARIABLE(MODE_USING_DEBUG_INFO);
    //更新数据到redis
    DECLARE_SETTING_VARIABLE(MODE_USING_ENABLE_UPDATE_REDIS);
    ///////////////////////////////////////////////////////////////
    //在agent位置更新之后就去检索生成感知事件
    DECLARE_SETTING_VARIABLE(MODE_USING_GENERATE_DETECT_EVENT_AFTER_AGENT_STEP_UPDATE_POS);
    //在agent感知域更新之后就去检索生成感知事件
    DECLARE_SETTING_VARIABLE(MODE_USING_GENERATE_DETECT_EVENT_AFTER_AGENT_STEP_UPDATE_SENSOR);
    //使用独立线程生成检测感知事件
    DECLARE_SETTING_VARIABLE(MODE_USING_GENERATE_DETECT_EVENT_INDEPENDENT_THREAD);
    //事件处理 由生成线程 处理
    DECLARE_SETTING_VARIABLE(MODE_USING_DEAL_DETECT_EVENT_BY_GENERATE_THREAD);
    //将事件处理与action 队列操作
    DECLARE_SETTING_VARIABLE(MODE_USING_DEAL_DETECT_EVENT_QUEUE_TO_AGENT_ACTION_THREAD);

    //在多线程中并行处理所有的agent 的 step操作
    DECLARE_SETTING_VARIABLE(MODE_USING_AGENT_STEP_UPDATE_PARALLEL);
    //在多线程中并行处理所有的agent 的 周期 action操作
    DECLARE_SETTING_VARIABLE(MODE_USING_AGENT_ACTION_UPDATE_PARALLEL);
    //在多线程中并行处理所有的感知检测事件
    DECLARE_SETTING_VARIABLE(MODE_USING_DEAL_DETECT_EVENT_PARALLEL);
    ///////////////////////////////////////////////////////////////
    //DEAL_MODE
    ///////////////////////////////////////////////////////////////
    //RUNNING_MODE
    DECLARE_SETTING_VARIABLE(MODE_USING_939_MODE);
    DECLARE_SETTING_VARIABLE(MODE_USING_RUNNING_PARALLEL_MODE);


};
}

#endif // RUNNINGMODECONFIG_H
