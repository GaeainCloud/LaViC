#include "iagnt_dynamics_sgp4.h"
#include "InstagentWaypointPack.h"
#include "InstagentCommon.h"
#include <QFile>
#include <QTextStream>
#include <QVector>
#include <cerrno>

iagnt_dynamics_sgp4::iagnt_dynamics_sgp4(QObject *parent)
    : iagnt::DynamicsBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

iagnt_dynamics_sgp4::~iagnt_dynamics_sgp4()
{
}

iagnt::DynamicsBase *iagnt_dynamics_sgp4::create_plugin(QObject *parent)
{
    iagnt_dynamics_sgp4* t(new iagnt_dynamics_sgp4(parent));
    return t;
}

void iagnt_dynamics_sgp4::bind_agent(iagnt::Instagent *agent)
{
    // call the parent interface
    iagnt::DynamicsBase::bind_agent(agent);

    // your bind agent code goes here, OPTIONALLY
}

void iagnt_dynamics_sgp4::initialize(const QJsonObject &initjo)
{
    iagnt::DynamicsBase::initialize(initjo);

    // 读取轨道数据文件
    auto dynSettings = this->plugin_default_settings();
    // QJsonObject settings = initjo["dynSettings"].toObject();
    QString orbitFilePath = dynSettings["orbitAbsPath"].toString();
    // QString orbitFilePath = "delfi_c3_orbit_data.txt";//initjo.value("orbit_file").toString("delfi_c3_orbit_data.txt");
    QFile file(orbitFilePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Failed to open orbit data file:" << orbitFilePath;
        return;
    }

    QTextStream in(&file);
    while (!in.atEnd()) {
        QString line = in.readLine();
        QStringList parts = line.split(',');
        if (parts.size() == 4) {
            bool ok;
            double time = parts[0].trimmed().toDouble(&ok);
            if (!ok) continue;
            double lat = parts[1].trimmed().toDouble(&ok);
            if (!ok) continue;
            double lon = parts[2].trimmed().toDouble(&ok);
            if (!ok) continue;
            double alt = parts[3].trimmed().toDouble(&ok);
            if (!ok) continue;
            
            // 存储轨道数据点
            orbitData.append({time, lat, lon, alt});
        }
    }
    file.close();
}

void iagnt_dynamics_sgp4::finalize()
{
    iagnt::DynamicsBase::finalize();
}

QJsonObject iagnt_dynamics_sgp4::build_runtime_last_tangent_waypoints()
{
    return QJsonObject();
}

void iagnt_dynamics_sgp4::update_runtime_major_waypoints(const QJsonObject &wpkjo)
{
    auto wpja = iagnt::InstagentWaypointPack::extract_waypoint_array(wpkjo);

    Q_UNUSED(wpkjo);
    auto lon_corr = 0.0;
    auto lat_corr = 0.0;
    auto hgt_corr = 0.0;

    auto use_correction = extract_position_correction(wpja, lon_corr, lat_corr, hgt_corr);

    // auto dynSettings = this->plugin_default_settings();
    // QString orbitFilePath = dynSettings["orbitAbsPath"].toString();
    // QFile file(orbitFilePath);
    // if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
    //     qWarning() << "Failed to open orbit data file:" << orbitFilePath << ". error: " << file.error();
    //     qWarning() << "err description: " << file.errorString();
    //     return;
    // }

    // qDebug() << "success load orbit: " << orbitFilePath;
    // orbitData.clear();
    // QTextStream in(&file);
    // while (!in.atEnd()) {
    //     QString line = in.readLine();
    //     QStringList parts = line.split(',');
    //     if (parts.size() == 4) {
    //         bool ok;
    //         double time = parts[0].trimmed().toDouble(&ok);
    //         if (!ok) continue;
    //         double lat = parts[1].trimmed().toDouble(&ok);
    //         if (!ok) continue;
    //         double lon = parts[2].trimmed().toDouble(&ok);
    //         if (!ok) continue;
    //         double alt = parts[3].trimmed().toDouble(&ok);
    //         if (!ok) continue;

    //         // 存储轨道数据点
    //         orbitData.append({time, lat, lon, alt});
    //     }
    // }
    // file.close();

    for (auto j = 0, nj = wpja.size(); j < nj; ++j) {
        auto wpjo0 = wpja.at(j).toObject();
        iagnt::InstagentWaypointEx wp;
        wp.from_json_object(wpjo0);

        if (use_correction) {
            // 使用修正量
            iagnt::DynamicsBase::apply_position_correction(wp, lon_corr, lat_corr, hgt_corr);
        }

    }
}

void iagnt_dynamics_sgp4::prepare(QStringList &errors)
{
    Q_UNUSED(errors);

    // call base prepare function
    iagnt::DynamicsBase::prepare(errors);
}

void iagnt_dynamics_sgp4::interpolateOrbit(double time, double& lon, double& lat, double& hgt) {
    if (orbitData.isEmpty()) {
        lon = lat = hgt = 0.0;
        return;
    }

    // Find the segment containing the current time
    while (currentOrbitIndex < orbitData.size() - 1 && 
           time > orbitData[currentOrbitIndex + 1].time) {
        currentOrbitIndex++;
    }

    if (currentOrbitIndex >= orbitData.size() - 1) {
        // Reset time and index when beyond data range
        currentTime = 0.0;
        currentOrbitIndex = 0;
        const auto& first = orbitData.first();
        lon = first.lon;
        lat = first.lat;
        hgt = first.alt;
        return;
    }

    // Linear interpolation
    const auto& p1 = orbitData[currentOrbitIndex];
    const auto& p2 = orbitData[currentOrbitIndex + 1];
    double t = (time - p1.time) / (p2.time - p1.time);

    lon = p1.lon + t * (p2.lon - p1.lon);
    lat = p1.lat + t * (p2.lat - p1.lat);
    hgt = p1.alt + t * (p2.alt - p1.alt);
}

void iagnt_dynamics_sgp4::lonlat2xy(double loni, double lati, double origin_loni, double origin_lati, double &x, double &y)
{
    auto d2r = [](double dgr)
    {
        const auto pi = arma::datum::pi;
        return dgr * pi / 180.0;
    };

    /**
        function [x, y] = latlon_to_xy(delta_lat, delta_lon, R)
            x = deg2rad(delta_lon) * R * cos(deg2rad(delta_lat));
            y = deg2rad(delta_lat) * R;
        end
     */
    auto R = 6371000.0;
    auto delta_lat = lati - origin_lati;
    auto delta_lon = loni - origin_loni;
    x = d2r(delta_lon) * R * cos(d2r(delta_lat));
    y = d2r(delta_lat) * R;
}

void iagnt_dynamics_sgp4::step(double &lon,
                              double &lat,
                              double &hgt,
                              int &ref,
                              double &roll,
                              double &pitch,
                              double &azimuth)
{
    const auto dt = this->agent()->runtime_delta_t();
    currentTime += dt;

    this->prev_lon_ = this->current_lon_;
    this->prev_lat_ = this->current_lat_;
    this->prev_hgt_ = this->current_hgt_;
    // this->prev_ref_ = this->current_ref_;

    this->prev_roll_ = this->current_roll_;
    this->prev_pitch_ = this->current_pitch_;
    this->prev_azimuth_ = this->current_azimuth_;

    interpolateOrbit(currentTime, lon, lat, hgt);

    double x,y;
    lonlat2xy(lon, lat, this->prev_lon_, this->prev_lat_, x, y);
    double distance = std::sqrt(x*x+y*y);
    this->agent()->set_speed(distance/dt);
    std::cout << "position: " << lon << ", " << lat << ", " << hgt << " speed: " << this->agent()->speed() << std::endl;

    this->current_lon_ = lon;
    this->current_lat_ = lat;
    this->current_hgt_ = hgt;
    this->current_ref_ = ref;

    this->current_roll_ = roll;
    this->current_pitch_ = pitch;
    this->current_azimuth_ = azimuth;
    // this->prev_position()
    // hgt = 0;
    ref = 0; // WGS84
    // qDebug() << "satellite pos: " << lon << "," << lat << "," << hgt;

    // Default attitude values
    roll = pitch = azimuth = 0.0;
}

void iagnt_dynamics_sgp4::position(double &lon, double &lat, double &hgt, int &ref)
{
    Q_UNUSED(lon);
    Q_UNUSED(lat);
    Q_UNUSED(hgt);
    Q_UNUSED(ref);
}

void iagnt_dynamics_sgp4::attitude(double &roll, double &pitch, double &azimuth)
{
    Q_UNUSED(roll);
    Q_UNUSED(pitch);
    Q_UNUSED(azimuth);
}

void iagnt_dynamics_sgp4::prev_position(double &lon, double &lat, double &hgt, int &ref)
{
    Q_UNUSED(lon);
    Q_UNUSED(lat);
    Q_UNUSED(hgt);
    Q_UNUSED(ref);
}

void iagnt_dynamics_sgp4::prev_attitude(double &roll, double &pitch, double &azimuth)
{
    Q_UNUSED(roll);
    Q_UNUSED(pitch);
    Q_UNUSED(azimuth);
}

void iagnt_dynamics_sgp4::quit()
{
}
