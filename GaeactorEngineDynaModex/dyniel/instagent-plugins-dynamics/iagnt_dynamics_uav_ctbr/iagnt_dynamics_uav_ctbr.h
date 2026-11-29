#ifndef IAGNT_DYNAMICS_UAV_CTBR_H
#define IAGNT_DYNAMICS_UAV_CTBR_H

#include "DynamicsInterface.h"
#include "DynamicsPlugins.h"
#include "UavCtbrDynamics.h"
#include "env/EnvServiceClient.h"

namespace iagnt {
class Instagent;
}

class iagnt_dynamics_uav_ctbr
    : public iagnt::DynamicsBase
    , public iagnt::DynamicsInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "iagnt_dynamics_uav_ctbr.json")
#endif
    Q_INTERFACES(iagnt::DynamicsInterface)

public:
    explicit iagnt_dynamics_uav_ctbr(QObject* parent = nullptr);
    ~iagnt_dynamics_uav_ctbr() override;

    iagnt::DynamicsBase* create_plugin(QObject* parent = nullptr) override;
    void bind_agent(iagnt::Instagent* agent) override;
    void initialize(const QJsonObject& initjo) override;
    void finalize() override;

    QJsonObject build_runtime_last_tangent_waypoints() override;
    void update_runtime_major_waypoints(const QJsonObject& wpkjo) override;
    void prepare(QStringList& errors) override;

    void step(double& lon,
              double& lat,
              double& hgt,
              int& ref,
              double& roll,
              double& pitch,
              double& azimuth) override;

    void position(double& lon,
                  double& lat,
                  double& hgt,
                  int& ref) override;

    void attitude(double& roll,
                  double& pitch,
                  double& azimuth) override;

    void prev_position(double& lon,
                       double& lat,
                       double& hgt,
                       int& ref) override;

    void prev_attitude(double& roll,
                       double& pitch,
                       double& azimuth) override;

    void quit() override;

    QList<int> get_modes() const override;
    bool prepare_mode(int mode, QJsonObject pjo) override;
    bool shift_mode(int mode) override;
    bool check_mode(int mode, QJsonObject pjo) override;
    QList<int> get_mode_details(QJsonArray& mode_details) const override;
    int get_current_mode() override;

private:
    static std::vector<double> extract_params(const QJsonObject& pjo);
    void update_environment_cache();

private:
    const QString native_plugin_name_ = "iagnt_dynamics_uav_ctbr";

    UavCtbrDynamics uav_;
    QJsonArray mode_settings_ja_;

    double current_lon_ = 0.0;
    double current_lat_ = 0.0;
    double current_hgt_ = 0.0;
    int current_ref_ = 0;
    double current_roll_ = 0.0;
    double current_pitch_ = 0.0;
    double current_azimuth_ = 0.0;

    double prev_lon_ = 0.0;
    double prev_lat_ = 0.0;
    double prev_hgt_ = 0.0;
    int prev_ref_ = 0;
    double prev_roll_ = 0.0;
    double prev_pitch_ = 0.0;
    double prev_azimuth_ = 0.0;

    QScopedPointer<EnvServiceClient> env_client_;
    bool env_connected_ = false;
    bool env_request_pending_ = false;
    int env_query_counter_ = 0;
    int env_query_interval_steps_ = 10;
    int env_reconnect_interval_steps_ = 50;
    double last_wind_speed_ = 0.0;
    double last_wind_direction_ = 0.0;
    double last_precipitation_rate_ = 0.0;
    double last_visibility_ = 10000.0;
};

#endif // IAGNT_DYNAMICS_UAV_CTBR_H
