#ifndef GAEACOMM_SIMPARAM_EVENT_DRIVER_H
#define GAEACOMM_SIMPARAM_EVENT_DRIVER_H

#include <cmath>
#include <cstdint>
#include <string>

#include <QJsonObject>
#include <QString>

#include "AosKernelCommon.h"
#include "ConnectionRedis.h"
#include "GaeaComm.h"
#include "eventdriver.h"
#include "redismanager.h"
#include "settingsconfig.h"
#include "src/OriginalDateTime.h"

namespace eventutils {

class SimParamUVEventDriver : public UVEventDriver
{
public:
    explicit SimParamUVEventDriver(QObject *pParent = nullptr)
        : UVEventDriver(pParent)
    {
    }

    void sync_speed_from_simparams()
    {
        double newSpeed = m_running_speed;
        uint64_t newHeartbeat = m_heartbeat_one_second_sim_step_second;
        read_current_speed(newSpeed, newHeartbeat);

        if (newSpeed <= 0.0)
        {
            newSpeed = 1.0;
        }
        if (newHeartbeat == 0)
        {
            newHeartbeat = 1;
        }

        if (std::fabs(newSpeed - m_running_speed) < 0.000001 &&
            newHeartbeat == m_heartbeat_one_second_sim_step_second)
        {
            return;
        }

        m_old_heartbeat_one_second_sim_step_second = m_heartbeat_one_second_sim_step_second;
        m_running_speed = newSpeed;
        m_heartbeat_one_second_sim_step_second = newHeartbeat;
        set_speed_coeff(m_running_speed);
    }

    double get_running_speed() override
    {
        return m_running_speed;
    }

    uint64_t get_heartbeat_one_second_sim_step_second() override
    {
        return m_heartbeat_one_second_sim_step_second;
    }

    uint64_t get_old_heartbeat_one_second_sim_step_second() override
    {
        return m_old_heartbeat_one_second_sim_step_second;
    }

private:
    void read_current_speed(double &speed, uint64_t &heartbeat)
    {
        const uint64_t now = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
        if (m_last_redis_poll_timestamp == 0 ||
            now - m_last_redis_poll_timestamp >= kRedisPollIntervalMs)
        {
            m_last_redis_poll_timestamp = now;
            if (read_current_speed_from_redis(speed, heartbeat))
            {
                return;
            }
        }

        const auto simparams = gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams();
        if (simparams.step_speed > 0.0 && simparams.one_second_sim_step_second > 0)
        {
            speed = simparams.step_speed;
            heartbeat = static_cast<uint64_t>(simparams.one_second_sim_step_second);
            return;
        }
    }

    bool read_current_speed_from_redis(double &speed, uint64_t &heartbeat)
    {
        std::string simparams;
        if (!RedisManager::getInstance().get_hash(
                gaeacomm::ConnectionRedis::get_gaeactorhub_sets(),
                gaeacomm::ConnectionRedis::get_gaeactorhub_simparams_() +
                    SettingsConfig::getInstance().gaeactor_hub_http_url().toStdString(),
                simparams))
        {
            return false;
        }

        const QJsonObject jsonobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(simparams));
        const double redisSpeed = jsonobj.value("step_speed").toDouble();
        const double redisStepDt = jsonobj.value("step_dt").toDouble();
        const int redisStepInterval = jsonobj.value("step_interval").toInt();
        const double redisStepFreq = jsonobj.value("step_freq").toDouble();
        const int redisHeartbeat = jsonobj.value("one_second_sim_step_second").toInt();
        const uint64_t redisUtcTimestampBegin = json_uint64_value(jsonobj, "utc_timestamp_begin");
        const uint64_t redisUtcTimestampCur = json_uint64_value(jsonobj, "utc_timestamp_cur");
        const double redisPhysicsTimestamp = jsonobj.value("physics_timestamp").toDouble();
        const double redisSimTimestamp = jsonobj.value("sim_timestamp").toDouble();
        if (redisSpeed <= 0.0 || redisStepDt <= 0.0 || redisStepInterval <= 0 ||
            redisStepFreq <= 0.0 || redisHeartbeat <= 0)
        {
            return false;
        }

        gaeacomm::GaeaComm::getInstance().conn_channel().publish_update_simparams(
            redisSpeed,
            redisStepDt,
            redisStepInterval,
            redisStepFreq,
            redisHeartbeat,
            redisUtcTimestampBegin,
            redisUtcTimestampCur,
            redisPhysicsTimestamp,
            redisSimTimestamp);

        speed = redisSpeed;
        heartbeat = static_cast<uint64_t>(redisHeartbeat);
        return true;
    }

    static uint64_t json_uint64_value(const QJsonObject &jsonobj, const char *key)
    {
        const auto value = jsonobj.value(key);
        if (value.isString())
        {
            return value.toString().toULongLong();
        }
        return static_cast<uint64_t>(value.toDouble());
    }

private:
    static constexpr uint64_t kRedisPollIntervalMs = 500;

    double m_running_speed = 1.0;
    uint64_t m_heartbeat_one_second_sim_step_second = 1;
    uint64_t m_old_heartbeat_one_second_sim_step_second = 1;
    uint64_t m_last_redis_poll_timestamp = 0;
};

inline void sync_simparam_event_driver_speed(UVEventDriver *driver)
{
    auto *simParamDriver = dynamic_cast<SimParamUVEventDriver *>(driver);
    if (simParamDriver)
    {
        simParamDriver->sync_speed_from_simparams();
    }
}

} // namespace eventutils

#endif // GAEACOMM_SIMPARAM_EVENT_DRIVER_H
