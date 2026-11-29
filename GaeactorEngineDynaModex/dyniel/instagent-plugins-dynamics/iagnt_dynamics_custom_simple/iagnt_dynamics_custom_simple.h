#ifndef iagnt_dynamics_custom_simple_H
#define iagnt_dynamics_custom_simple_H

#include "DynamicsPlugins.h"
#include <QWebSocket>
#include <QTimer>

namespace iagnt {
class Instagent;
}

class iagnt_dynamics_custom_simple
    : public iagnt::DynamicsBase
    , public iagnt::DynamicsInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "iagnt_dynamics_custom_simple.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(iagnt::DynamicsInterface)

public:
    iagnt_dynamics_custom_simple(QObject* parent = nullptr);
    virtual ~iagnt_dynamics_custom_simple();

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

private slots:

    void onConnected();
    void onDisconnected();
    void onTextMessageReceived(QString message);
    void onBinaryMessageReceived(QByteArray message);

    void reconnect();
    void trigger_send_spee_changed_slot();

signals:
    void trigger_send_spee_changed_sig();

private:

    const QString native_plugin_name_ = "iagnt_dynamics_custom_simple";

private:

    QString ws_url_;

    std::atomic<double> cur_lon_;
    std::atomic<double> cur_lat_;
    std::atomic<double> cur_alt_;

    std::atomic<double> cur_roll_;
    std::atomic<double> cur_pitch_;
    std::atomic<double> cur_azimuth_;


    std::atomic<double>  lon_prev_ = 0.0;
    std::atomic<double>  lat_prev_ = 0.0;
    std::atomic<double>  hgt_prev_ = 0.0;
    std::atomic<int>     ref_prev_ = 0;

    std::atomic<double>  roll_prev_ = 0.0;
    std::atomic<double>  pitch_prev_ = 0.0;
    std::atomic<double>  azimuth_prev_ = 0.0;


    // websocket client object
    QWebSocket *m_webSocket = nullptr;

    // reconnection timer object
    QTimer *m_reconnectTimer = nullptr;

    QThread* m_reconnectThread = nullptr;

};





#endif // iagnt_dynamics_custom_simple_H
