#ifndef CONFIGMANAGER_H
#define CONFIGMANAGER_H
#include <QObject>
#include "base_define.h"
#include "settingsconfig.h"

#define HTTP_PORT (18087)
#define WEBSOCKET_PORT (31769)
#define HEARTBEATWEBSOCKET_PORT (31770)

namespace geactorhub {
class ConfigManager:public QObject
{
    Q_OBJECT
public:
    static ConfigManager & getInstance();
    virtual ~ConfigManager();
    QString phosurl() const;

    double runningspeed() const;
    void setRunningspeed(double newRunningspeed);


    UINT64 get_timer_freq_interval(UINT64 xtime , const double &speed);

    inline double dt() const {
        return SettingsConfig::getInstance().m_simparams.m_dt;
    };

    inline uint64_t old_heartbeat_one_second_sim_step_second() const
    {
        return SettingsConfig::getInstance().m_simparams.m_old_heartbeat_one_second_sim_step_second;
    }

    inline uint64_t heartbeat_one_second_sim_step_second() const
    {
        return SettingsConfig::getInstance().m_simparams.m_heartbeat_one_second_sim_step_second;
    }

    inline UINT32 slient_time_gap() const
    {
        return SettingsConfig::getInstance().m_simparams.m_slient_time_gap;
    }

    inline UINT32 step_interval() const
    {
        return SettingsConfig::getInstance().m_simparams.m_step_interval;
    }

    inline double step_freq() const
    {
        return SettingsConfig::getInstance().m_simparams.m_outputFreq;
    }

    inline double sim_timestamp() const {
        return SettingsConfig::getInstance().m_simparams.m_sim_timestamp;
    };

    inline double physics_timestamp() const {
        return SettingsConfig::getInstance().m_simparams.m_physics_timestamp;
    };


    inline UINT64 utc_timestamp_begin() const {
        return SettingsConfig::getInstance().m_simparams.m_utc_timestamp_begin;
    };

    void reset_sim_timesttamp();
    void update_sim_timesttamp();

    void reset_physics_timestamp();
    void update_physics_timestamp();

    void reset_utc_timestamp_begin();

    double toRadians(double degree);

    double calc_dist(const double &lat1, const double &lon1, const double &lat2, const double &lon2);    

    void update_simparams_to_redis();

    inline double step_pos_update_cost() const
    {
        return m_step_pos_update_cost;
    }

    void set_step_pos_update_cost(const double & newStep_pos_update_cost);

    inline double step_complete_update_cost() const
    {
        return m_step_complete_update_cost;
    }

    void set_step_complete_update_cost(const double & newStep_complete_update_cost);

    inline double step_call_freq_dt() const
    {
        return m_step_call_freq_dt;
    }
    void set_step_call_freq_dt(const double &newStep_freq_dt);

    inline double step_call_freq_dt_avg() const
    {
        return m_step_call_freq_dt_avg;
    }

    inline double step_pos_update_cost_avg() const
    {
        return m_step_pos_update_cost_avg;
    }

    inline double step_complete_update_cost_avg() const
    {
        return m_step_complete_update_cost_avg;
    }

private:
    ConfigManager(QObject *parent = nullptr);
    void init();
private:
    QString m_phosurl;

    std::atomic<double> m_step_call_freq_dt;
    std::atomic<double> m_step_pos_update_cost;
    std::atomic<double> m_step_complete_update_cost;

    std::atomic<double> m_step_call_freq_dt_avg;
    std::atomic<double> m_step_pos_update_cost_avg;
    std::atomic<double> m_step_complete_update_cost_avg;


    std::atomic_bool m_step_call_freq_dt_avg_init;
    std::atomic_bool m_step_pos_update_cost_avg_init;
    std::atomic_bool m_step_complete_update_cost_avg_init;


};
}

#endif // CONFIGMANAGER_H
