#ifndef iagnt_dynamics_sgp4_H
#define iagnt_dynamics_sgp4_H


#include "DynamicsPlugins.h"
#include <QVector>

namespace iagnt {
class Instagent;
}

class iagnt_dynamics_sgp4
    : public iagnt::DynamicsBase
    , public iagnt::DynamicsInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "iagnt_dynamics_sgp4.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(iagnt::DynamicsInterface)

public:
    iagnt_dynamics_sgp4(QObject* parent = nullptr);
    virtual ~iagnt_dynamics_sgp4();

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
    struct OrbitPoint {
        double time;
        double lat; 
        double lon;
        double alt;
    };
    
    QVector<OrbitPoint> orbitData;
    double currentTime = 0.0;
    int currentOrbitIndex = 0;

    const QString native_plugin_name_ = "iagnt_dynamics_sgp4";

    void interpolateOrbit(double time, double& lon, double& lat, double& hgt);

    void lonlat2xy(double loni, double lati,
                   double origin_loni,
                   double origin_lati,
                   double &x,
                   double &y);

    double current_lon_;
    double current_lat_;
    double current_hgt_;
    int current_ref_;

    double current_roll_;
    double current_pitch_;
    double current_azimuth_;

    double prev_lon_;
    double prev_lat_;
    double prev_hgt_;
    int prev_ref_;

    double prev_roll_;
    double prev_pitch_;
    double prev_azimuth_;


};





#endif // iagnt_dynamics_sgp4_H
