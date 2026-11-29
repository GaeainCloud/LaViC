#ifndef sensorcluster_direct_H
#define sensorcluster_direct_H

#include "SensorClusterPlugins.h"

class sensorcluster_direct
    : public snscr::SensorClusterBase
    , public snscr::SensorClusterInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "sensorcluster_direct.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(snscr::SensorClusterInterface)

public:
    sensorcluster_direct(QObject* parent = nullptr);
    virtual ~sensorcluster_direct();
    
    snscr::SensorClusterBase* create_plugin(QObject* parent = nullptr) override;

    virtual void initialize(const quint64& agnt_bid,
                            const quint64& sensor_modsig_id,
                            const quint64& _sensorClusterId,
                            snscr::SensorFusionUnitBase * _pSensorFusionUnitBase,
                            const QJsonObject &sensorCorePluginSettings) override;

    virtual void sense_target_route() override;

    virtual QList<quint64> route_ids_ordered() override;

    virtual const QList<arma::vec4>& get_route(quint64 route_id) override;

private:


private:

    const QString native_plugin_name_ = "sensorcluster_direct";

    /**
     * @brief routes_
     * agent id -> route
     */
    QHash<quint64, QList<arma::vec4>> routes_;

    /**
     * @brief rt_route_
     */
    QList<arma::vec4> rt_route_;

    struct tagExtra
    {
        bool prev_initialized = false;
        double prev_lon = 0.0;
        double prev_lat = 0.0;
        double prev_hgt = 0.0;
        double prev_tim = 0.0;
        double prev_publish_tim = 0.0;
        quint64 prev_event_timestamp = 0;
        quint64 prev_publish_wall_ms = 0;
        bool remove_tombstone = false;
        double remove_observation_sim_time = 0.0;
        quint64 remove_event_timestamp = 0;
        quint64 remove_reassert_count = 0;

        arma::vec history_lon_;
        arma::vec history_lat_;
        arma::vec history_hgt_;
        arma::vec history_tim_;


        ///////////////////////////////

        double prev_alon_;
        double prev_alat_;
        double prev_ahgt_;
        int    prev_aref_;
        quint64 prev_aphysical_timestamp;
        double prev_asim_timestamp_;
        double prev_published_sim_timestamp_ = 0.0;
        double speed;

    };
    std::unordered_map<QPair<uint64_t,uint64_t>, tagExtra> m_extras;
    std::unordered_map<QPair<uint64_t,uint64_t>, double> m_invalid_echo_input_sim_timestamps;

private:



};





#endif // sensorcluster_direct_H
