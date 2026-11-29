#include "iagnt_dynamics_simulink_type_i.h"
#include "DynamicsSettings.h"

iagnt_dynamics_simulink_type_i::iagnt_dynamics_simulink_type_i(QObject *parent)
    : iagnt::DynamicsBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

iagnt_dynamics_simulink_type_i::~iagnt_dynamics_simulink_type_i()
{
}

iagnt::DynamicsBase *iagnt_dynamics_simulink_type_i::create_plugin(QObject *parent)
{
    iagnt_dynamics_simulink_type_i* t(new iagnt_dynamics_simulink_type_i(parent));
    return t;
}

void iagnt_dynamics_simulink_type_i::initialize(const QJsonObject &initjo)
{
    iagnt::DynamicsBase::initialize(initjo);

}

void iagnt_dynamics_simulink_type_i::finalize()
{
    iagnt::DynamicsBase::finalize();
}

QJsonObject iagnt_dynamics_simulink_type_i::build_runtime_last_tangent_waypoints()
{
    return QJsonObject();
}

void iagnt_dynamics_simulink_type_i::update_runtime_major_waypoints(const QJsonObject &wpkjo)
{
    Q_UNUSED(wpkjo);
}

void iagnt_dynamics_simulink_type_i::prepare(QStringList &errors)
{
    Q_UNUSED(errors);
    auto settingsjo = this->settings()->dynSettings;
    // use settings to initialize the dynamics parameter mappings

    // call base prepare function
    iagnt::DynamicsBase::prepare(errors);
}

void iagnt_dynamics_simulink_type_i::step(double &lon, double &lat, double &hgt, int &ref, double &roll, double &pitch, double &azimuth)
{
//    const auto dt = this->agent()->runtime_delta_t();

    Q_UNUSED(lon);
    Q_UNUSED(lat);
    Q_UNUSED(hgt);
    Q_UNUSED(ref);

    Q_UNUSED(roll);
    Q_UNUSED(pitch);
    Q_UNUSED(azimuth);
}

void iagnt_dynamics_simulink_type_i::position(double &lon, double &lat, double &hgt, int &ref)
{
    Q_UNUSED(lon);
    Q_UNUSED(lat);
    Q_UNUSED(hgt);
    Q_UNUSED(ref);
}

void iagnt_dynamics_simulink_type_i::attitude(double &roll, double &pitch, double &azimuth)
{
    Q_UNUSED(roll);
    Q_UNUSED(pitch);
    Q_UNUSED(azimuth);
}


void iagnt_dynamics_simulink_type_i::prev_position(double &lon, double &lat, double &hgt, int &ref)
{
    Q_UNUSED(lon);
    Q_UNUSED(lat);
    Q_UNUSED(hgt);
    Q_UNUSED(ref);
}

void iagnt_dynamics_simulink_type_i::prev_attitude(double &roll, double &pitch, double &azimuth)
{
    Q_UNUSED(roll);
    Q_UNUSED(pitch);
    Q_UNUSED(azimuth);
}

void iagnt_dynamics_simulink_type_i::quit()
{
}
