#ifndef MAINWINDOWTESTVEHICLEPURSUIT_H
#define MAINWINDOWTESTVEHICLEPURSUIT_H

#include <QMainWindow>
#include <QJsonArray>
#include <atomic>
#include <qcustomplot.h>

#include "Instagent.h"
#include "redirector.h"

#include "DialogTimeIntervalInput.h"
#include "DialogPrepareAndShiftMode.h"

#include <QWebSocket>
#include <QWebSocketServer>

QT_BEGIN_NAMESPACE
namespace Ui
{
    class MainWindowTestVehiclePursuit;
}
QT_END_NAMESPACE

class InstagentController;
class MainWindowTestVehiclePursuit : public QMainWindow
{
    Q_OBJECT

public:
    MainWindowTestVehiclePursuit(QWidget *parent = nullptr);
    ~MainWindowTestVehiclePursuit();

public:

    void load_waypoint_pack(QJsonArray wpkja);

private:
    QString build_window_title(const QString &filename);

private slots:

    void slot_agent_step_lon_lat(double lon, double lat);
    void slot_agent_step_lon_lat_yaw(double lon, double lat, double yaw);
    void slot_server_send_agent_step_info_elaborated(QString id,
                                                     double t,
                                                     double dt,
                                                     double lon,
                                                     double lat,
                                                     double hgt,
                                                     double roll,
                                                     double pitch,
                                                     double azimuth,
                                                     double speed);
    void slot_agent_update_time_interval(int dt_ms);
    void slot_agent_current_dynamics_mode_shift(int mode, QJsonObject paramsjo);

    void on_actionLoad_Vehicle_Dynamics_triggered();

    void on_actionUnload_Vehicle_Dynamics_triggered();

    void on_actionLoad_Waypoint_Pack_triggered();

    void on_actionInput_Waypoint_Pack_triggered();

    void on_actionRun_One_triggered();

    void on_actionRun_All_triggered();

    void on_actionStop_One_triggered();

    void on_actionStop_All_triggered();

    void on_actionSet_Time_Interval_triggered();

    void on_actionPrepare_And_Shift_Mode_triggered();

    void on_actionClearPrevious_triggered();

    void on_pushButtonClearLogs_clicked();

    void on_actionRecord_Waypoints_to_File_triggered();

private:
    Ui::MainWindowTestVehiclePursuit *ui;

    // waypoint package graph
    QCPGraph *graph_wppk_ = nullptr;

    // vehicle running trajectory
    QCPGraph *graph_traj_ = nullptr;

    // std::cout redirector
    QSharedPointer<QRedirectStream> qredirection;

    InstagentController *iagnt_ctrl_ = nullptr;

    DialogTimeIntervalInput *DialogTimeIntervalInput_ = nullptr;

    DialogPrepareAndShiftMode *DialogPrepareAndShiftMode_ = nullptr;

private:

    class Utils {
    public:
        static QString pointer2string(void *ptr)
        {
            std::stringstream ss;
            ss << ptr;
            return QString::fromStdString(ss.str());
        }

        static void elaborateInfo(double lon,
                                  double lat,
                                  double azimuth,
                                  double speed,
                                  double dt);
    };

    class PackUp {
        public:

        void from_json(QJsonObject jo) {
            pack_id = jo["id"].toString();
            pack_string = jo["pack"].toString();
        }

        QJsonObject to_json() {
            QJsonObject jo;
            jo["id"] = pack_id;
            jo["pack"] = pack_string;
            return jo;
        }

        QString pack_id;
        QString pack_string;
    };


    /**
     *
     * @brief The LeaderDataBlock class
     * 专门用于演示编队领队向队员发送位置信息的数据包
     *
     */
    class LeaderDataBlock {
    public:

        void update(QString id,
                    double dt,
                    double lon,
                    double lat,
                    double hgt,
                    double roll,
                    double pitch,
                    double azimuth,
                    double speed) {
            
            ldr_dt = dt;

            ldr_lon = lon;
            ldr_lat = lat;
            ldr_hgt = hgt;

            ldr_roll = roll;
            ldr_pitch = pitch;
            ldr_azimuth = azimuth;
            ldr_speed = speed;

            if (dt > 0) {
                ldr_acceleration = (ldr_speed - ldr_speed_prev) / dt;
                ldr_azimuth_speed = (ldr_azimuth - ldr_azimuth_prev) / dt;

                ldr_azimuth_prev = ldr_azimuth;
                ldr_speed_prev = ldr_speed;
            } else {
                ldr_acceleration = 0;
                ldr_azimuth_speed = 0;
            }
        }

        void from_json(QJsonObject jo) {

            ldr_dt = jo["dt"].toDouble();
            ldr_lon = jo["lon"].toDouble();
            ldr_lat = jo["lat"].toDouble();
            ldr_hgt = jo["hgt"].toDouble();

            ldr_roll = jo["roll"].toDouble();
            ldr_pitch = jo["pitch"].toDouble();
            ldr_azimuth = jo["azimuth"].toDouble();
            ldr_speed = jo["speed"].toDouble();

            ldr_acceleration = jo["acceleration"].toDouble();
            ldr_azimuth_speed = jo["azimuth_speed"].toDouble();

            ldr_azimuth_prev = jo["azimuth_prev"].toDouble();
            ldr_speed_prev = jo["speed_prev"].toDouble();
        }

        QJsonObject to_json() {
            QJsonObject jo;

            jo["dt"] = ldr_dt;
            jo["lon"] = ldr_lon;
            jo["lat"] = ldr_lat;
            jo["hgt"] = ldr_hgt;

            jo["roll"] = ldr_roll;
            jo["pitch"] = ldr_pitch;
            jo["azimuth"] = ldr_azimuth;
            jo["speed"] = ldr_speed;

            jo["acceleration"] = ldr_acceleration;
            jo["azimuth_speed"] = ldr_azimuth_speed;

            jo["azimuth_prev"] = ldr_azimuth_prev;
            jo["speed_prev"] = ldr_speed_prev;

            return jo;
        }

        double ldr_dt;
        double ldr_lon;
        double ldr_lat;
        double ldr_hgt;

        double ldr_roll;
        double ldr_pitch;
        double ldr_azimuth;
        double ldr_azimuth_speed;
        double ldr_speed;
        double ldr_acceleration;

        double ldr_azimuth_prev;
        double ldr_speed_prev;

    };

    LeaderDataBlock leader_data_block;
    
private:
    // current app could be a websocket server or a websocket client
    // depends on the the initial start configuration
    // as a websocket server, it will send the vehicle dynamics and waypoint pack to the client
    // as a websocket client, it will receive the vehicle dynamics and waypoint pack from the server

    // as a websocket server
    QWebSocketServer *m_pWebSocketServer;
    QMap<QString, QWebSocket *> m_clients;

    // as a websocket client
    QWebSocket *m_pWebSocketClient;

    QString m_strServerIP = "localhost";
    quint16 m_nServerPort = 8077;

    bool asServer_ = false;

    // Client Reconnect Timer
    QTimer clientRconnectTimer;

    // Heartbeat Timer
    QTimer serverHeartbeatTimer;
    QTimer clientHeartbeatTimer;

    QString dynamics_file_directory_;

    std::atomic_bool is_recording_waypoints_ = false;

private:

    std::atomic_bool file_opened_ = false;
    // file handle for recording waypoints
    QFile file_waypoints_;

    void start_record_waypoints(bool overwrite);
    void stop_record_waypoints();
    void write_waypoint_to_file(QString wpstr, QString posstr);

public:

    void init(bool asServer);

public slots:

    // server slots
    void onServerNewConnection();
    void onServerProcessTextMessage(QString message);
    void onServerSocketDisconnected();
    void onServerClosed();
    void onServerHeartbeating();

public slots:

    // client slots
    void onClientConnected();
    void onClientTextMessageReceived(QString message);
    void onClientClosed();
    void onClientReconnect();
    void onClientHeartbeating();
};
#endif // MAINWINDOWTESTVEHICLEPURSUIT_H
