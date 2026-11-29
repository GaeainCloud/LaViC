#include "InstagentController.h"
#include <iomanip>
#include <InstagentWaypointPack.h>
#include "DynamicsBase.h"
#include "InstagentVariablePool.h"

InstagentController::InstagentController(QObject *parent)
    : QObject{parent}
{
    instagent = new iagnt::Instagent();
    instagent->moveToThread(&this->working_thread_);

    connect(&working_thread_,
            &QThread::started,
            [this]()
            {
                initialized_ = true;
                std::cout << "Thread Started." << std::endl;
            });
    connect(&working_thread_,
            &QThread::finished,
            instagent,
            &QObject::deleteLater);
    connect(&working_thread_,
            &QThread::finished,
            [this]()
            {
                initialized_ = false;
                std::cout << "Thread Finished." << std::endl;
            });

    //    // drive to step mpar
    //    connect(this,
    //            &MotionDataDriver::sig_step_mpar,
    //            instagent,
    //            &MPARRuntime::slot_step_mpar);
    //    connect(this->mparrt_,
    //            &MPARRuntime::sig_mpar_return,
    //            this,
    //            &MotionDataDriver::slot_mpar_returned);

    this->working_thread_.start();
}

InstagentController::~InstagentController()
{
    this->working_thread_.quit();
    this->working_thread_.wait();
    //    delete instagent;
    //    instagent->deleteLater();
}

void InstagentController::init(const QJsonObject &jo)
{
    if (!this->initialized_)
    {
        instagent = new iagnt::Instagent();
        instagent->moveToThread(&this->working_thread_);
    }
    this->instagent->from_json(jo);

    this->instagent->set_speed(2.0);
    auto dt = 0.1;
    this->instagent->set_runtime_delta_t(dt);
    this->timer_.setInterval(dt * 1000);

    connect(&timer_,
            &QTimer::timeout,
            this,
            &InstagentController::slot_agent_step);

    QStringList errors;
    this->instagent->prepare(errors);
}

void InstagentController::shift_mode(int mode, QJsonObject pjo)
{
    auto dyn = this->instagent->current_dynamics_or_null();
    if (dyn)
    {
        dyn->prepare_and_shift_mode(mode, pjo);
    }
}

void InstagentController::get_agent_lon_lat_list(std::vector<std::pair<double, double>> &lon_lat_list)
{
    lon_lat_list.clear();
    // get 1st wppk
    auto wppkkeys = this->instagent->wpkkeys_ordered();
    if (wppkkeys.isEmpty())
    {
        return;
    }
    else
    {
        auto wppkkey1st = wppkkeys.first();
        auto wppk = this->instagent->wpk_or_null(wppkkey1st);
        if (wppk)
        {
            // get lon/lat
            auto wps0 = wppk->wps();
            for (auto w : wps0)
            {
                lon_lat_list.push_back(std::make_pair(w->lon_, w->lat_));
            }
        }
    }
}

void InstagentController::run()
{
    timer_.start();
}

void InstagentController::stop()
{
    timer_.stop();
}

double InstagentController::time_interval()
{
    return this->instagent->runtime_delta_t();
}

void InstagentController::set_time_interval(double dt_sec)
{
    std::cout << "Setting Time Interval: " << dt_sec << std::endl;
    this->instagent->set_runtime_delta_t(dt_sec);
}

QList<int> InstagentController::get_modes()
{
    auto dyn = this->instagent->current_dynamics_or_null();
    QList<int> list;
    if (!dyn)
    {
        return list;
    }
    else
    {
        return dyn->get_modes();
    }
}

int InstagentController::get_current_mode()
{
    auto dyn = this->instagent->current_dynamics_or_null();
    if (!dyn)
    {
        return -1;
    }
    else
    {
        return dyn->get_current_mode();
    }
}

void InstagentController::update_leader(double dt, double ldr_lon, double ldr_lat, double ldr_hgt, int ldr_ref,
                                        double ldr_roll, double ldr_pitch, double ldr_azimuth,
                                        double ldr_speed, double ldr_acceleration, double ldr_azimuth_speed,
                                        double formOffsetX, double formOffsetY, double formOffsetZ)
{
    if (!this) {
        return;
    }
    this->instagent->varpool()->set_var_data<double>("ldrAcceleration", ldr_acceleration);
    this->instagent->varpool()->set_var_data<double>("ldrSpeed", ldr_speed);
    this->instagent->varpool()->set_var_data_location("ldrLocation", ldr_lon, ldr_lat, ldr_hgt, ldr_ref, QDateTime::currentMSecsSinceEpoch());
    this->instagent->varpool()->set_var_data<double>("ldrAzimuth", ldr_azimuth);
    this->instagent->varpool()->set_var_data<double>("ldrAzimuthSpeed", ldr_azimuth_speed);
    this->instagent->varpool()->set_var_data<double>("formOffsetX", formOffsetX);
    this->instagent->varpool()->set_var_data<double>("formOffsetY", formOffsetY);
    this->instagent->varpool()->set_var_data<double>("formOffsetZ", formOffsetZ);
    
}

void InstagentController::slot_agent_step()
{
    double lon = 0.0;
    double lat = 0.0;
    double hgt = 0.0;
    int ref = 0;
    double roll = 0.0;
    double pitch = 0.0;
    double azimuth = 0.0;
    this->instagent->step(lon, lat, hgt, ref, roll, pitch, azimuth);

    // temp print out with precision 10 after decimal point
    std::cout << std::setprecision(15)
              << "[lon, lat, hgt, ref, roll, pitch, azimuth] = ["
              << lon << ", "
              << lat << ", "
              << hgt << ", "
              << ref << ", "
              << roll << ", "
              << pitch << ", "
              << azimuth
              << "]Dt:"
              << this->instagent->runtime_delta_t()
              << "@t"
              << this->instagent->runtime_t()
              << " in mode: "
              << this->get_current_mode()
              << std::endl;


    emit sig_agent_step_lon_lat_yaw(lon, lat, azimuth);
    emit sig_agent_step_data_elaborated("",
                                        this->instagent->runtime_t(),
                                        this->instagent->runtime_delta_t(),
                                        lon,
                                        lat,
                                        hgt,
                                        roll,
                                        pitch,
                                        azimuth,
                                        this->instagent->speed());
}
