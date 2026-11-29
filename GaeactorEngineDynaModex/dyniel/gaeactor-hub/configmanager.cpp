#pragma execution_character_set("utf-8")
#include "configmanager.h"
#include <algorithm>
#include <QCoreApplication>
#include "AosKernelCommon.h"
#include "settingsconfig.h"
#include "src/OriginalDateTime.h"
#include "runningmodeconfig.h"
#include "redismanager.h"
#include "datadriver/driverpool.h"
#include "GaeaComm.h"
#include <cstdlib>
#include <cmath>
#define HEARTBEAT_INTERVAL (1000)

namespace {
constexpr double kDefaultHighSpeedOuterStepHz = 45.0;
constexpr double kMinOuterStepHz = 1.0;

double lavic_env_double(const char* name, double fallback, double min_value)
{
    const char* value = std::getenv(name);
    if(value == nullptr || value[0] == '\0')
    {
        return fallback;
    }

    char* end = nullptr;
    const double parsed = std::strtod(value, &end);
    if(end == value || !std::isfinite(parsed) || parsed < min_value)
    {
        return fallback;
    }

    return parsed;
}

double lavic_high_speed_outer_step_hz()
{
    static const double hz = lavic_env_double("LAVIC_MAX_OUTER_STEP_HZ",
                                             kDefaultHighSpeedOuterStepHz,
                                             kMinOuterStepHz);
    return hz;
}
}

namespace geactorhub {
ConfigManager &ConfigManager::getInstance()
{
    static ConfigManager configmanager;
    return configmanager;
}

ConfigManager::~ConfigManager()
{

}

ConfigManager::ConfigManager(QObject *parent)
{
    SettingsConfig::getInstance().m_simparams.m_runningspeed = 1.0;
    SettingsConfig::getInstance().m_simparams.m_sim_timestamp = 0.0;
    SettingsConfig::getInstance().m_simparams.m_old_heartbeat_one_second_sim_step_second = 1.0;
    SettingsConfig::getInstance().m_simparams.m_heartbeat_one_second_sim_step_second = 1.0;
    SettingsConfig::getInstance().m_simparams.m_dt = 100;
    init();
}

void ConfigManager::init()
{
    m_phosurl = QString("ws://"+SettingsConfig::getInstance().gaeactor_cfg().m_ip+":1572");
}

void ConfigManager::set_step_call_freq_dt(const double &newStep_freq_dt)
{
    m_step_call_freq_dt = newStep_freq_dt;

    if(m_step_call_freq_dt_avg_init)
    {
        m_step_call_freq_dt_avg_init = false;
        m_step_call_freq_dt_avg = newStep_freq_dt;
    }
    else
    {
        m_step_call_freq_dt_avg = (m_step_call_freq_dt_avg + newStep_freq_dt)/2;
    }
}

void ConfigManager::set_step_complete_update_cost(const double & newStep_complete_update_cost)
{
    m_step_complete_update_cost = newStep_complete_update_cost;
    if(m_step_complete_update_cost_avg_init)
    {
        m_step_complete_update_cost_avg_init = false;
        m_step_complete_update_cost_avg = newStep_complete_update_cost;
    }
    else
    {
        m_step_complete_update_cost_avg = (m_step_complete_update_cost_avg + newStep_complete_update_cost)/2;
    }
}

void ConfigManager::set_step_pos_update_cost(const double & newStep_pos_update_cost)
{
    m_step_pos_update_cost = newStep_pos_update_cost;
    if(m_step_pos_update_cost_avg_init)
    {
        m_step_pos_update_cost_avg_init = false;
        m_step_pos_update_cost_avg = newStep_pos_update_cost;
    }
    else
    {
        m_step_pos_update_cost_avg = (m_step_pos_update_cost_avg + newStep_pos_update_cost)/2;
    }
}


UINT64 ConfigManager::get_timer_freq_interval(UINT64 xtime,const double& speed)
{
    if(xtime == 0)
    {
        xtime = 100;
    }

    const double safe_speed = std::max(0.0, speed);
    const double base_output_freq = std::max(kMinOuterStepHz, 1000.0 / static_cast<double>(xtime));
    double outputFreq = base_output_freq; // 输出频率
    if (safe_speed <= 1.0)
    {
        outputFreq = std::max(kMinOuterStepHz, base_output_freq * safe_speed);
    }
    else
    {
        // 高倍速限制外层 tick 频率，避免未完成 step 堆积压满 hub。
        outputFreq = std::min(base_output_freq * safe_speed,
                              lavic_high_speed_outer_step_hz());
    }
    outputFreq = std::max(kMinOuterStepHz, outputFreq);
    const UINT32 step_interval = static_cast<UINT32>(std::max(1.0, (1000.0 / outputFreq) + 0.5));
    const double actual_output_freq = 1000.0 / static_cast<double>(step_interval);
    SettingsConfig::getInstance().m_simparams.m_step_interval = step_interval;
    SettingsConfig::getInstance().m_simparams.m_slient_time_gap = SettingsConfig::getInstance().m_simparams.m_step_interval + 5;
    SettingsConfig::getInstance().m_simparams.m_dt = safe_speed / actual_output_freq;
    SettingsConfig::getInstance().m_simparams.m_old_heartbeat_one_second_sim_step_second = SettingsConfig::getInstance().m_simparams.m_heartbeat_one_second_sim_step_second;
    SettingsConfig::getInstance().m_simparams.m_heartbeat_one_second_sim_step_second = SettingsConfig::getInstance().m_simparams.m_dt * actual_output_freq;
    SettingsConfig::getInstance().m_simparams.m_outputFreq = actual_output_freq;
    std::cout<<"update_timer_freq *** "
              <<" input speed: "<<safe_speed
              <<" high speed outer step cap: "<<lavic_high_speed_outer_step_hz()<<" Hz "
              <<" output frequency: " << SettingsConfig::getInstance().m_simparams.m_outputFreq << " Hz "
              <<" timer interval: "<<SettingsConfig::getInstance().m_simparams.m_step_interval<<" ms "
              <<" dt: "<<SettingsConfig::getInstance().m_simparams.m_dt<<" s "
              <<" 1s / step s:"<<SettingsConfig::getInstance().m_simparams.m_heartbeat_one_second_sim_step_second<<" s "
              <<" silent_time: "<<SettingsConfig::getInstance().m_simparams.m_slient_time_gap<<" ms "
              <<"\n";

    update_simparams_to_redis();
    return SettingsConfig::getInstance().m_simparams.m_step_interval;
}

void ConfigManager::reset_sim_timesttamp()
{
    SettingsConfig::getInstance().m_simparams.m_sim_timestamp = 0.0;
}

void ConfigManager::update_sim_timesttamp()
{
    SettingsConfig::getInstance().m_simparams.m_sim_timestamp += SettingsConfig::getInstance().m_simparams.m_dt;
}


void ConfigManager::reset_physics_timestamp()
{
    SettingsConfig::getInstance().m_simparams.m_physics_timestamp = 0.0;
}

void ConfigManager::update_physics_timestamp()
{
    SettingsConfig::getInstance().m_simparams.m_physics_timestamp += SettingsConfig::getInstance().m_simparams.m_step_interval;
}

void ConfigManager::reset_utc_timestamp_begin()
{
    SettingsConfig::getInstance().m_simparams.m_utc_timestamp_begin = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
}



double ConfigManager::toRadians(double degree)
{
    return degree * M_PI / 180.0;
}

double ConfigManager::calc_dist(const double &lat1, const double &lon1, const double &lat2, const double &lon2)
{
    double radLat1 = toRadians(lat1);
    double radLat2 = toRadians(lat2);
    double a = radLat1 - radLat2;
    double b = toRadians(lon1) - toRadians(lon2);
    double s = 2 * asin(sqrt(pow(sin(a / 2), 2) + cos(radLat1) * cos(radLat2) * pow(sin(b / 2), 2)));
    s = s * (6371007.180918475L);
    s = round(s * 10000) / 10000;
    return s;
}

void ConfigManager::update_simparams_to_redis()
{
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
    {
#ifdef USING_TRANS_BY_ECAL
        gaeacomm::GaeaComm::getInstance().conn_channel().publish_update_simparams(SettingsConfig::getInstance().m_simparams.m_runningspeed,
                                                                                  SettingsConfig::getInstance().m_simparams.m_dt,
                                                                                  (INT32)SettingsConfig::getInstance().m_simparams.m_step_interval,
                                                                                  SettingsConfig::getInstance().m_simparams.m_outputFreq,
                                                                                  (INT32)SettingsConfig::getInstance().m_simparams.m_heartbeat_one_second_sim_step_second,
                                                                                  SettingsConfig::getInstance().m_simparams.m_utc_timestamp_begin,
                                                                                  stdutils::OriDateTime::getCurrentUTCTimeStampMSecs(),
                                                                                  SettingsConfig::getInstance().m_simparams.m_physics_timestamp,
                                                                                  SettingsConfig::getInstance().m_simparams.m_sim_timestamp);
#endif
        QJsonObject jsonobj;
        jsonobj.insert("step_speed",SettingsConfig::getInstance().m_simparams.m_runningspeed);
        jsonobj.insert("step_dt",SettingsConfig::getInstance().m_simparams.m_dt);
        jsonobj.insert("step_interval",(INT32)SettingsConfig::getInstance().m_simparams.m_step_interval);
        jsonobj.insert("step_freq",SettingsConfig::getInstance().m_simparams.m_outputFreq);
        jsonobj.insert("one_second_sim_step_second",(INT32)SettingsConfig::getInstance().m_simparams.m_heartbeat_one_second_sim_step_second);
        jsonobj.insert("utc_timestamp_begin",QString::number(SettingsConfig::getInstance().m_simparams.m_utc_timestamp_begin));
        jsonobj.insert("utc_timestamp_cur",QString::number(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs()));
        jsonobj.insert("physics_timestamp",SettingsConfig::getInstance().m_simparams.m_physics_timestamp);
        jsonobj.insert("sim_timestamp",SettingsConfig::getInstance().m_simparams.m_sim_timestamp);
        QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);
        RedisManager::getInstance().set_hash(gaeacomm::ConnectionRedis::get_gaeactorhub_sets(),
                                             gaeacomm::ConnectionRedis::get_gaeactorhub_simparams_()+SettingsConfig::getInstance().gaeactor_hub_http_url().toStdString(),
                                             val.toStdString());
    }
}

double ConfigManager::runningspeed() const
{
    return SettingsConfig::getInstance().m_simparams.m_runningspeed;
}

void ConfigManager::setRunningspeed(double newRunningspeed)
{
    SettingsConfig::getInstance().m_simparams.m_runningspeed = newRunningspeed;


    m_step_call_freq_dt_avg_init = true;
    m_step_pos_update_cost_avg_init = true;
    m_step_complete_update_cost_avg_init = true;

    m_step_call_freq_dt_avg = 0;
    m_step_pos_update_cost_avg = 0;
    m_step_complete_update_cost_avg = 0;
}

QString ConfigManager::phosurl() const
{
    return m_phosurl;
}


}
