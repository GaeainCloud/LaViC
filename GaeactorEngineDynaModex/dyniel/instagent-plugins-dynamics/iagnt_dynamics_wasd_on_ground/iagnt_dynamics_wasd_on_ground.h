#ifndef iagnt_dynamics_wasd_on_ground_H
#define iagnt_dynamics_wasd_on_ground_H


#include "DynamicsPlugins.h"

namespace iagnt {
class Instagent;
}

class iagnt_dynamics_wasd_on_ground
    : public iagnt::DynamicsBase
    , public iagnt::DynamicsInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "iagnt_dynamics_wasd_on_ground.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(iagnt::DynamicsInterface)

public:
    iagnt_dynamics_wasd_on_ground(QObject* parent = nullptr);
    virtual ~iagnt_dynamics_wasd_on_ground();

    iagnt::DynamicsBase* create_plugin(QObject* parent = nullptr) override;

    /**
     * @brief bind_agent
     * use virtual function to override parent class bind_agent interface
     * @param agent
     */
    virtual void bind_agent(iagnt::Instagent *agent) override;

    void initialize(const QJsonObject& initjo) override;
    void finalize() override;

    QJsonObject build_runtime_last_tangent_waypoints() override;
    void update_runtime_major_waypoints(const QJsonObject &wpkjo) override;
    virtual QJsonObject build_runtime_last_targeting_waypoints(const double tgtlon,
                                                               const double tgtlat,
                                                               const double tgthgt,
                                                               const int tgtref) override;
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

    const QString native_plugin_name_ = "iagnt_dynamics_wasd_on_ground";

    // current location
    double longitude_nxt_ = 0.0;
    double latitude_nxt_ = 0.0;

    // previous location
    double longitude_cur_ = 0.0;
    double latitude_cur_ = 0.0;


    double lon_prev_ = 0.0;
    double lat_prev_ = 0.0;

    double azimuth_expected_ = 0.0;
    const int ref_constant_ = 1;   // on ground dynamics

    QJsonObject wpkjo_;


};





#endif // iagnt_dynamics_wasd_on_ground_H
