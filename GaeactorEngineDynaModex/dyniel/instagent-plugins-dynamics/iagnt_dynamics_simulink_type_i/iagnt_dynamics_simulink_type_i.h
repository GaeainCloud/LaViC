#ifndef iagnt_dynamics_simulink_type_i_H
#define iagnt_dynamics_simulink_type_i_H


#include "DynamicsPlugins.h"


class iagnt_dynamics_simulink_type_i
    : public iagnt::DynamicsBase
    , public iagnt::DynamicsInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "iagnt_dynamics_simulink_type_i.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(iagnt::DynamicsInterface)

public:
    iagnt_dynamics_simulink_type_i(QObject* parent = nullptr);
    virtual ~iagnt_dynamics_simulink_type_i();

    iagnt::DynamicsBase* create_plugin(QObject* parent = nullptr) override;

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

    const QString native_plugin_name_ = "iagnt_dynamics_simulink_type_i";




};





#endif // iagnt_dynamics_simulink_type_i_H
