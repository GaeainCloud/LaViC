#ifndef INSTAGENTCONTROLLER_H
#define INSTAGENTCONTROLLER_H

#include <QObject>
#include <QThread>
#include "Instagent.h"
#include <atomic>
#include <QTimer>

class InstagentController : public QObject
{
    Q_OBJECT
public:
    explicit InstagentController(QObject *parent = nullptr);

    ~InstagentController();

    void init(const QJsonObject& jo);

    void shift_mode(int mode, QJsonObject pjo);

    void get_agent_lon_lat_list(std::vector<std::pair<double, double>>& lon_lat_list);

    void run();

    void stop();

    double time_interval();

    // the time interval, in second
    void set_time_interval(double dt_sec);

    QList<int> get_modes();

    int get_current_mode();

    void update_leader(double dt,
                       double ldr_lon,
                       double ldr_lat,
                       double ldr_hgt,
                       int ldr_ref,
                       double ldr_roll,
                       double ldr_pitch,
                       double ldr_azimuth,
                       double ldr_speed,
                       double ldr_acceleration,
                       double ldr_azimuth_speed,
                       double formOffsetX,
                       double formOffsetY,
                       double formOffsetZ);

signals:

    void sig_agent_step_lon_lat(double lon, double lat);
    void sig_agent_step_lon_lat_yaw(double lon, double lat, double yaw);
    void sig_agent_step_data_elaborated(QString id,
                                        double t,
                                        double dt,
                                        double lon,
                                        double lat,
                                        double hgt,
                                        double roll,
                                        double pitch,
                                        double azimuth,
                                        double speed);

public slots:
    void slot_agent_step();

private:

    QThread working_thread_;

    iagnt::Instagent *instagent = nullptr;

    std::atomic_bool initialized_ = false;

    QTimer timer_;

};

#endif // INSTAGENTCONTROLLER_H
