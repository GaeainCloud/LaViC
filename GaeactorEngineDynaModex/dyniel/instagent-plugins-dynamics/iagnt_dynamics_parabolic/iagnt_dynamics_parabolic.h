#ifndef iagnt_dynamics_parabolic_H
#define iagnt_dynamics_parabolic_H

#include "DynamicsPlugins.h"

class iagnt_dynamics_parabolic
    : public iagnt::DynamicsBase
    , public iagnt::DynamicsInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "iagnt_dynamics_parabolic.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(iagnt::DynamicsInterface)

public:
    iagnt_dynamics_parabolic(QObject* parent = nullptr);
    virtual ~iagnt_dynamics_parabolic();

    iagnt::DynamicsBase* create_plugin(QObject* parent = nullptr) override;

    void initialize(const QJsonObject& initjo) override;
    void finalize() override;

    QJsonObject build_runtime_last_tangent_waypoints() override;
    void update_runtime_major_waypoints(const QJsonObject &jo) override;
    void prepare(QStringList &errors) override;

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

private:

    const QString native_plugin_name_ = "iagnt_dynamics_parabolic";

private:

    double lon_prev_ = 0.0;
    double lat_prev_ = 0.0;
    double hgt_prev_ = 0.0;
    int    ref_prev_ = 0;

    double lon_ = 0.0;
    double lat_ = 0.0;
    double hgt_ = 0.0;
    int    ref_ = 0;

    double speedrt_ = 0.0;

    const double g_ = ifldmd::PhysicsConstants().general_g0;

};





#endif // iagnt_dynamics_parabolic_H
