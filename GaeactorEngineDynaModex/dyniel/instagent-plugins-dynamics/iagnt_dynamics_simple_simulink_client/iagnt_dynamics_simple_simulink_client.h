#ifndef iagnt_dynamics_simple_simulink_client_H
#define iagnt_dynamics_simple_simulink_client_H


#include "DynamicsPlugins.h"
#include <QTcpSocket>

namespace iagnt {
class Instagent;
}

class iagnt_dynamics_simple_simulink_client
    : public iagnt::DynamicsBase
    , public iagnt::DynamicsInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "iagnt_dynamics_simple_simulink_client.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(iagnt::DynamicsInterface)

public:
    iagnt_dynamics_simple_simulink_client(QObject* parent = nullptr);
    virtual ~iagnt_dynamics_simple_simulink_client();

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

    QList<int> get_modes() const override;
    bool prepare_mode(int mode, QJsonObject pjo) override;
    bool shift_mode(int mode) override;
    bool check_mode(int mode, QJsonObject pjo) override;
    QList<int> get_mode_details(QJsonArray& mode_details) const override;
    int get_current_mode() override;


private:
    QTcpSocket* tcpSocket_;
    QString serverAddress_;
    quint16 serverPort_;

    void connectToServer();
    void disconnectFromServer();
    void sendCommand(const QByteArray& command);
    void processReceivedData(const QByteArray& data);
    void sendDoubleArray(const QVector<double>& data);
    void testDoubleArrayCommunication();

    const QString native_plugin_name_ = "iagnt_dynamics_simple_simulink_client";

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

    QJsonArray mode_settings_ja_;
};





#endif // iagnt_dynamics_simple_simulink_client_H
