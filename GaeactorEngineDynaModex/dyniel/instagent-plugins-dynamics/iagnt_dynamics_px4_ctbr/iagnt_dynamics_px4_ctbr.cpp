#include "iagnt_dynamics_px4_ctbr.h"

#include "env/EnvServiceClient.h"
#include "Instagent.h"
#include "InstagentUtilities.h"
#include "InstagentWaypointPack.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonValue>
#include <QMutex>
#include <QTextStream>
#include <QThread>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <utility>

namespace {
constexpr double kDefaultPredictionSpeedMps = 10.0;
constexpr double kMaxZeroThrustGlideThreshold = 0.1;
constexpr double kGuidanceRollDecayDistanceM = 20.0;
constexpr int kDefaultElevationBatchResolution = 10;
constexpr int kMinElevationBatchResolution = 0;
constexpr int kMaxElevationBatchResolution = 15;
constexpr qint64 kElevationBatchFlushDelayMs = 2;
constexpr qint64 kElevationReconnectIntervalMs = 1000;
constexpr qint64 kElevationBatchTimeoutMs = 1000;
constexpr double kDefaultElevationPreloadMarginDeg = 0.01;

bool px4CtbrEnvEnabled(const char* name)
{
    const char* value = std::getenv(name);
    return value && value[0] != '\0' && QString::fromLocal8Bit(value).trimmed() != QStringLiteral("0");
}

bool px4CtbrDiagLogEnabled()
{
    const char* value = std::getenv("LAVIC_DEBUG_PX4CTBR_DIAG");
    if (!value || value[0] == '\0') {
        return false;
    }
    return px4CtbrEnvEnabled("LAVIC_DEBUG_PX4CTBR_DIAG");
}

bool px4CtbrStepTraceEnabled()
{
    return px4CtbrEnvEnabled("LAVIC_DEBUG_PX4CTBR_STEP");
}

QString px4CtbrDiagLogPath()
{
    const char* configured = std::getenv("LAVIC_PX4CTBR_DIAG_FILE");
    if (configured && configured[0] != '\0') {
        return QString::fromLocal8Bit(configured);
    }

    const char* log_dir = std::getenv("GAEACTOR_LOG_DIR");
    if (log_dir && log_dir[0] != '\0') {
        return QDir(QString::fromLocal8Bit(log_dir)).filePath(QStringLiteral("lavic_px4ctbr_diag.log"));
    }

    return QStringLiteral("lavic_px4ctbr_diag.log");
}

double shortestAngleDiffDeg(double target_deg, double current_deg)
{
    double diff = px4_ctbr::normalize360(target_deg) - px4_ctbr::normalize360(current_deg);
    if (diff > 180.0) {
        diff -= 360.0;
    } else if (diff < -180.0) {
        diff += 360.0;
    }
    return diff;
}

void appendPx4CtbrDiagLog(const QString& line, bool config_enabled = false)
{
    if (!config_enabled && !px4CtbrDiagLogEnabled()) {
        return;
    }

    static QMutex log_mutex;
    QMutexLocker locker(&log_mutex);

    const QString path = px4CtbrDiagLogPath();
    const QFileInfo file_info(path);
    if (!file_info.absolutePath().isEmpty()) {
        QDir().mkpath(file_info.absolutePath());
    }

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        return;
    }

    QTextStream stream(&file);
    stream << QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)
           << " " << line << "\n";
    stream.flush();
    file.flush();
}

bool isValidElevationLatLon(double lat, double lon)
{
    return std::isfinite(lat) && std::isfinite(lon)
        && lat >= -90.0 && lat <= 90.0
        && lon >= -180.0 && lon <= 180.0;
}

struct Px4CtbrGroundElevationSample
{
    bool seen = false;
    bool valid = false;
    double elevation_m = 0.0;
    QString source;
    QString error;
    qint64 updated_ms = 0;
    quint64 tick = 0;
};

class Px4CtbrElevationCoordinator
{
public:
    bool sampleFor(const QString& id, Px4CtbrGroundElevationSample& sample) const
    {
        const auto it = samples_.constFind(id);
        if (it == samples_.constEnd()) {
            return false;
        }
        sample = it.value();
        return true;
    }

    QString lastError() const
    {
        return last_error_;
    }

    void remove(const QString& id)
    {
        pending_points_.remove(id);
        samples_.remove(id);
    }

    void poll(int max_wait_ms)
    {
        const int bounded_wait_ms = std::max(0, max_wait_ms);
        const qint64 now_ms = QDateTime::currentMSecsSinceEpoch();
        if (client_ && client_->isConnected()) {
            client_->poll(bounded_wait_ms);
        }
        if (batch_in_flight_ && (now_ms - batch_request_ms_) > kElevationBatchTimeoutMs) {
            batch_in_flight_ = false;
            last_error_ = QStringLiteral("elevation_batch_timeout");
        }
        flushPendingIfReady(false);
    }

    bool enqueue(const QString& id,
                 double lon,
                 double lat,
                 int resolution,
                 int timeout_ms)
    {
        if (id.trimmed().isEmpty() || !isValidElevationLatLon(lat, lon)) {
            last_error_ = QStringLiteral("invalid_latitude_or_longitude");
            return false;
        }

        if (!ensureConnected(timeout_ms)) {
            return false;
        }

        const qint64 now_ms = QDateTime::currentMSecsSinceEpoch();
        PendingPoint point;
        point.id = id;
        point.lon = lon;
        point.lat = lat;
        pending_points_.insert(id, point);
        if (pending_created_ms_ <= 0) {
            pending_created_ms_ = now_ms;
        }
        pending_resolution_ = std::max(
            pending_resolution_,
            std::clamp(resolution,
                       kMinElevationBatchResolution,
                       kMaxElevationBatchResolution));

        flushPendingIfReady(false);
        return true;
    }

    bool prepareArea(const QJsonObject& params, int timeout_ms)
    {
        if (!ensureConnected(timeout_ms)) {
            return false;
        }

        client_->prepareElevationArea(params, [this](const QJsonObject& result) {
            if (!result.value(QStringLiteral("ok")).toBool(false)) {
                last_error_ = result.value(QStringLiteral("error"))
                                  .toString(QStringLiteral("elevation_prepare_area_failed"));
                return;
            }
            last_error_.clear();
        });
        return true;
    }

private:
    struct PendingPoint
    {
        QString id;
        double lon = 0.0;
        double lat = 0.0;
    };

    bool ensureConnected(int timeout_ms)
    {
        if (!client_) {
            client_.reset(new EnvServiceClient());
        }
        if (client_->isConnected()) {
            last_error_.clear();
            return true;
        }

        const qint64 now_ms = QDateTime::currentMSecsSinceEpoch();
        if ((now_ms - last_connect_attempt_ms_) < kElevationReconnectIntervalMs) {
            if (last_error_.isEmpty()) {
                last_error_ = QStringLiteral("environment_service_unavailable");
            }
            return false;
        }

        last_connect_attempt_ms_ = now_ms;
        const int connect_timeout_ms = std::min(2, std::max(0, timeout_ms));
        if (!client_->connectToService(QString(), connect_timeout_ms)) {
            last_error_ = QStringLiteral("environment_service_unavailable");
            return false;
        }

        last_error_.clear();
        return true;
    }

    void flushPendingIfReady(bool force)
    {
        if (!client_ || !client_->isConnected() || batch_in_flight_ || pending_points_.isEmpty()) {
            return;
        }

        const qint64 now_ms = QDateTime::currentMSecsSinceEpoch();
        if (!force && (now_ms - pending_created_ms_) < kElevationBatchFlushDelayMs) {
            return;
        }

        QJsonArray points;
        for (auto it = pending_points_.constBegin(); it != pending_points_.constEnd(); ++it) {
            const PendingPoint& point = it.value();
            points.append(QJsonObject{
                { QStringLiteral("id"), point.id },
                { QStringLiteral("lat"), point.lat },
                { QStringLiteral("lon"), point.lon }
            });
        }

        const int resolution = std::clamp(pending_resolution_,
                                          kMinElevationBatchResolution,
                                          kMaxElevationBatchResolution);
        pending_points_.clear();
        pending_created_ms_ = 0;
        pending_resolution_ = kDefaultElevationBatchResolution;
        batch_in_flight_ = true;
        batch_request_ms_ = now_ms;
        const quint64 tick = ++tick_;

        client_->getElevationBatch(points, resolution, tick, [this](const QJsonObject& result) {
            handleBatchResult(result);
        });
    }

    void handleBatchResult(const QJsonObject& result)
    {
        batch_in_flight_ = false;
        last_error_.clear();

        quint64 tick = tick_;
        const QJsonObject snapshot = result.value(QStringLiteral("snapshot")).toObject();
        const QString tick_text = snapshot.value(QStringLiteral("tick")).toString();
        if (!tick_text.isEmpty()) {
            bool ok = false;
            const quint64 parsed_tick = tick_text.toULongLong(&ok);
            if (ok) {
                tick = parsed_tick;
            }
        }

        const QJsonArray results = result.value(QStringLiteral("results")).toArray();
        if (results.isEmpty() && !result.value(QStringLiteral("ok")).toBool(false)) {
            last_error_ = result.value(QStringLiteral("error")).toString(QStringLiteral("elevation_batch_failed"));
            return;
        }

        const qint64 now_ms = QDateTime::currentMSecsSinceEpoch();
        for (const QJsonValue& value : results) {
            const QJsonObject object = value.toObject();
            const QString id = object.value(QStringLiteral("id")).toString();
            if (id.isEmpty()) {
                continue;
            }

            Px4CtbrGroundElevationSample sample;
            sample.seen = true;
            sample.updated_ms = now_ms;
            sample.tick = tick;
            sample.source = object.value(QStringLiteral("source")).toString(
                object.value(QStringLiteral("source_tile")).toString(QStringLiteral("batch")));

            QJsonValue elev_value = object.value(QStringLiteral("elev"));
            if (!elev_value.isDouble()) {
                elev_value = object.value(QStringLiteral("elev_m"));
            }

            const bool ok = object.value(QStringLiteral("ok")).toBool(false);
            if (ok && elev_value.isDouble()) {
                const double elevation_m = elev_value.toDouble(std::numeric_limits<double>::quiet_NaN());
                if (std::isfinite(elevation_m)) {
                    sample.valid = true;
                    sample.elevation_m = elevation_m;
                    sample.error.clear();
                } else {
                    sample.error = QStringLiteral("invalid_elevation");
                }
            } else {
                sample.error = object.value(QStringLiteral("error")).toString(QStringLiteral("invalid_elevation"));
            }

            samples_.insert(id, sample);
        }
    }

    std::unique_ptr<EnvServiceClient> client_;
    QHash<QString, PendingPoint> pending_points_;
    QHash<QString, Px4CtbrGroundElevationSample> samples_;
    QString last_error_;
    bool batch_in_flight_ = false;
    qint64 pending_created_ms_ = 0;
    qint64 batch_request_ms_ = 0;
    qint64 last_connect_attempt_ms_ = -kElevationReconnectIntervalMs;
    int pending_resolution_ = kDefaultElevationBatchResolution;
    quint64 tick_ = 0;
};

Px4CtbrElevationCoordinator& px4CtbrElevationCoordinator()
{
    thread_local Px4CtbrElevationCoordinator coordinator;
    return coordinator;
}
}

iagnt_dynamics_px4_ctbr::iagnt_dynamics_px4_ctbr(QObject* parent)
    : iagnt::DynamicsBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

iagnt_dynamics_px4_ctbr::~iagnt_dynamics_px4_ctbr() = default;

iagnt::DynamicsBase* iagnt_dynamics_px4_ctbr::create_plugin(QObject* parent)
{
    return new iagnt_dynamics_px4_ctbr(parent);
}

void iagnt_dynamics_px4_ctbr::bind_agent(iagnt::Instagent* agent)
{
    iagnt::DynamicsBase::bind_agent(agent);
}

void iagnt_dynamics_px4_ctbr::initialize(const QJsonObject& initjo)
{
    iagnt::DynamicsBase::initialize(initjo);

    const QJsonObject dyn_settings = this->plugin_default_settings().value("dynSettings").toObject();
    mode_settings_ja_ = dyn_settings.value("modeSettings").toArray();
    cfg_ = configFromJson(dyn_settings);
    ctl_ = controlSettingsFromJson(dyn_settings, cfg_);
    waypoint_guidance_ = waypointGuidanceSettingsFromJson(dyn_settings);
    resetWaypointGuidanceRuntime();
    waypoint_guidance_waypoints_.clear();
    waypoint_guidance_suppressed_ = false;
    ground_ = groundContactSettingsFromJson(dyn_settings);
    wind_ = windSettingsFromJson(dyn_settings);
    current_wind_ = defaultWindSample();
    ground_elevation_m_ = ground_.ground_contact_default_elevation_m;
    ground_elevation_valid_ = false;
    ground_elevation_source_.clear();
    ground_elevation_error_.clear();
    ground_elevation_query_elapsed_s_ = ground_.ground_contact_elevation_query_interval_s;
    wind_query_elapsed_s_ = wind_.wind_query_interval_s;
    diagnostic_log_elapsed_s_ = 0.0;
    const QJsonObject diagnostics = dyn_settings.value("diagnostics").toObject();
    diagnostic_log_enabled_ = dyn_settings.value("px4ctbr_diagnostic_log_enabled")
                                  .toBool(dyn_settings.value("diagnostic_log_enabled")
                                              .toBool(diagnostics.value("px4ctbr_enabled")
                                                          .toBool(diagnostics.value("enabled")
                                                                      .toBool(false))));
    diagnostic_log_interval_s_ = dyn_settings.value("px4ctbr_diagnostic_log_interval_s")
                                     .toDouble(dyn_settings.value("diagnostic_log_interval_s")
                                                   .toDouble(diagnostics.value("px4ctbr_interval_s")
                                                                 .toDouble(diagnostics.value("interval_s")
                                                                               .toDouble(1.0))));
    diagnostic_log_interval_s_ = std::max(0.1, finiteOr(diagnostic_log_interval_s_, 1.0));
    weather_query_in_flight_ = false;
    weather_client_owner_thread_ = nullptr;
    wind_query_position_valid_ = false;
    manual_wind_override_active_ = false;
    manual_wind_override_ = {};
    active_test_label_.clear();
    control_command_ = {};
    current_input_ = {};
    model_.configure(cfg_);
    model_.setInput(current_input_);
    model_.setWindNedMps(wind_.wind_enabled ? current_wind_.ned_mps : px4_ctbr::Vec3{});
    model_.setWindDriftNedMps(windDriftNedForSample(current_wind_));
    model_initialized_ = false;
    crashed_ = false;
    wind_lost_control_ = false;
    zero_thrust_stall_active_ = false;
    wind_stall_active_ = false;
    elevation_connect_failed_ = false;
    weather_connect_failed_ = false;
    current_mode_ = Idle;
    last_logged_envelope_state_ = FlightEnvelopeState::Normal;
    last_logged_crash_severity_ = CrashSeverity::None;
}

void iagnt_dynamics_px4_ctbr::finalize()
{
    model_initialized_ = false;
    crashed_ = false;
    wind_lost_control_ = false;
    zero_thrust_stall_active_ = false;
    wind_stall_active_ = false;
    elevation_connect_failed_ = false;
    weather_connect_failed_ = false;
    current_wind_ = {};
    resetWaypointGuidanceRuntime();
    waypoint_guidance_waypoints_.clear();
    waypoint_guidance_suppressed_ = false;
    ground_elevation_m_ = ground_.ground_contact_default_elevation_m;
    ground_elevation_valid_ = false;
    ground_elevation_source_.clear();
    ground_elevation_error_.clear();
    ground_elevation_query_elapsed_s_ = ground_.ground_contact_elevation_query_interval_s;
    wind_query_elapsed_s_ = wind_.wind_query_interval_s;
    diagnostic_log_elapsed_s_ = 0.0;
    diagnostic_log_enabled_ = false;
    diagnostic_log_interval_s_ = 1.0;
    weather_query_in_flight_ = false;
    wind_query_position_valid_ = false;
    manual_wind_override_active_ = false;
    manual_wind_override_ = {};
    active_test_label_.clear();
    current_mode_ = Idle;
    last_logged_envelope_state_ = FlightEnvelopeState::Normal;
    last_logged_crash_severity_ = CrashSeverity::None;
    px4CtbrElevationCoordinator().remove(groundElevationSampleId());
    weather_client_.reset();
    weather_client_owner_thread_ = nullptr;
    iagnt::DynamicsBase::finalize();
}

QJsonObject iagnt_dynamics_px4_ctbr::build_runtime_last_tangent_waypoints()
{
    return QJsonObject();
}

void iagnt_dynamics_px4_ctbr::update_runtime_major_waypoints(const QJsonObject& wpkjo)
{
    const auto wpja = flattenWaypointArray(
        iagnt::InstagentWaypointPack::extract_waypoint_array(wpkjo));
    if (wpja.isEmpty()) {
        return;
    }

    double lon_corr = 0.0;
    double lat_corr = 0.0;
    double hgt_corr = 0.0;
    const bool use_correction = extract_position_correction(wpja, lon_corr, lat_corr, hgt_corr);

    waypoint_guidance_waypoints_.clear();
    waypoint_guidance_waypoints_.reserve(static_cast<size_t>(wpja.size()));
    for (const QJsonValue& wpv : wpja) {
        const QJsonObject wp_object = wpv.toObject();
        iagnt::InstagentWaypointEx wp;
        wp.from_json_object(wp_object);
        if (use_correction) {
            iagnt::DynamicsBase::apply_position_correction(wp, lon_corr, lat_corr, hgt_corr);
        }
        waypoint_guidance_waypoints_.push_back({
            wp.lon_,
            wp.lat_,
            wp.hgt_,
            wp.ref_,
            readWaypointHoldSeconds(wp_object)
        });
    }
    filterWaypointGuidanceWaypointsForVehicle();
    resetWaypointGuidanceRuntime();
    if (waypoint_guidance_waypoints_.size() > 1U) {
        waypoint_guidance_runtime_.waypoint_index = 1;
    }
    waypoint_guidance_suppressed_ = false;

    iagnt::InstagentWaypointEx first_wp;
    first_wp.from_json_object(wpja.at(0).toObject());
    if (use_correction) {
        iagnt::DynamicsBase::apply_position_correction(first_wp, lon_corr, lat_corr, hgt_corr);
    }

    const double fallback_azimuth = this->agent() ? this->agent()->azimuth0() : current_azimuth_;
    const double azimuth = initialWaypointGuidanceAzimuth(fallback_azimuth);
    model_.resetFromLla(first_wp.lon_,
                        first_wp.lat_,
                        first_wp.hgt_,
                        first_wp.ref_,
                        0.0,
                        0.0,
                        azimuth);
    double initial_speed_mps = std::max(0.0, finiteOr(first_wp.speed_, 0.0));
    if (this->agent() && initial_speed_mps <= 0.0) {
        initial_speed_mps = std::max(0.0, finiteOr(this->agent()->speed(), 0.0));
    }
    if (this->agent() && initial_speed_mps <= 0.0) {
        initial_speed_mps = std::max(0.0, finiteOr(this->agent()->speed_last_nonzero(), 0.0));
    }
    if (cfg_.vehicle_type == VehicleType::FixedWing && initial_speed_mps <= 0.0) {
        initial_speed_mps = cfg_.fixed_wing_default_initial_speed_mps;
    }
    if (initial_speed_mps > 0.0) {
        const double yaw_rad = azimuth * px4_ctbr::kDegToRad;
        model_.setVelocityNedMps({
            initial_speed_mps * std::cos(yaw_rad),
            initial_speed_mps * std::sin(yaw_rad),
            0.0
        });
        if (this->agent()) {
            this->agent()->set_speed(initial_speed_mps);
        }
    }
    model_initialized_ = true;
    crashed_ = false;
    wind_lost_control_ = false;
    zero_thrust_stall_active_ = false;
    wind_stall_active_ = false;
    elevation_connect_failed_ = false;
    weather_connect_failed_ = false;
    current_wind_ = defaultWindSample();
    ground_elevation_m_ = ground_.ground_contact_default_elevation_m;
    ground_elevation_valid_ = false;
    ground_elevation_source_.clear();
    ground_elevation_error_.clear();
    ground_elevation_query_elapsed_s_ = ground_.ground_contact_elevation_query_interval_s;
    wind_query_elapsed_s_ = wind_.wind_query_interval_s;
    diagnostic_log_elapsed_s_ = 0.0;
    weather_query_in_flight_ = false;
    weather_client_owner_thread_ = nullptr;
    wind_query_position_valid_ = false;
    manual_wind_override_active_ = false;
    manual_wind_override_ = {};
    active_test_label_.clear();
    model_.setWindNedMps(wind_.wind_enabled ? current_wind_.ned_mps : px4_ctbr::Vec3{});
    model_.setWindDriftNedMps(windDriftNedForSample(current_wind_));
    last_logged_envelope_state_ = FlightEnvelopeState::Normal;
    last_logged_crash_severity_ = CrashSeverity::None;
    writeCurrentFromModel();
    capturePrevFromCurrent();
    prepareGroundElevationForMotionRange();
}

void iagnt_dynamics_px4_ctbr::prepare(QStringList& errors)
{
    Q_UNUSED(errors);
    iagnt::DynamicsBase::prepare(errors);
}

void iagnt_dynamics_px4_ctbr::prestep(const double predicted_dist, quint32 nstp)
{
    if (!this->agent() || !model_initialized_) {
        return;
    }
    if (isTerminated()) {
        return;
    }

    if (nstp < 3) {
        nstp = 3;
    }

    const double speed = std::max(model_.speedMps(), kDefaultPredictionSpeedMps);
    double horizon_s = predicted_dist > 0.0
        ? predicted_dist / speed
        : this->agent()->runtime_delta_t() * static_cast<double>(nstp);
    horizon_s = px4_ctbr::clamp(horizon_s, cfg_.physics_substep_dt_max, cfg_.max_runtime_dt);
    const double step_s = horizon_s / static_cast<double>(nstp);

    Px4CtbrSixDofModel predicted = model_;
    const Px4CtbrInput saved_input = current_input_;
    updateInputForCurrentMode();
    const Px4CtbrInput predicted_input = current_input_;
    current_input_ = saved_input;
    predicted.setInput(predicted_input);

    this->agent()->update_prestep_waypoint_size(static_cast<int>(nstp));
    for (quint32 i = 0; i < nstp; ++i) {
        if (current_mode_ != Idle || waypointGuidanceAvailable()) {
            predicted.integrate(step_s);
        }
        double lon = 0.0;
        double lat = 0.0;
        double hgt = 0.0;
        int ref = 0;
        double roll = 0.0;
        double pitch = 0.0;
        double azimuth = 0.0;
        predicted.toOutput(lon, lat, hgt, ref, roll, pitch, azimuth);
        this->agent()->update_prestep_waypoint(static_cast<int>(i), lon, lat, hgt, ref);
    }
}

void iagnt_dynamics_px4_ctbr::step(double& lon,
                                   double& lat,
                                   double& hgt,
                                   int& ref,
                                   double& roll,
                                   double& pitch,
                                   double& azimuth)
{
    ensureModelInitialized(lon, lat, hgt, ref, roll, pitch, azimuth);
    capturePrevFromCurrent();
    const double runtime_dt_s = this->agent() ? this->agent()->runtime_delta_t() : 0.0;
    auto trace_stage = [&](const char* stage) {
        if (!px4CtbrStepTraceEnabled()) {
            return;
        }

        const QString agent_id = this->agent()
            ? QString::number(this->agent()->agentId())
            : QStringLiteral("none");
        appendPx4CtbrDiagLog(
            QString("[PX4CTBR_STAGE] stage=%1 agent_id=%2 sim_time=%3 mode=%4 runtime_dt=%5 lon=%6 lat=%7 hgt=%8 ref=%9 current_lon=%10 current_lat=%11 current_hgt=%12 crashed=%13 terminated=%14")
                .arg(QString::fromLatin1(stage))
                .arg(agent_id)
                .arg(this->agent() ? this->agent()->runtime_t() : 0.0, 0, 'f', 3)
                .arg(current_mode_)
                .arg(runtime_dt_s, 0, 'f', 6)
                .arg(lon, 0, 'f', 8)
                .arg(lat, 0, 'f', 8)
                .arg(hgt, 0, 'f', 3)
                .arg(ref)
                .arg(current_lon_, 0, 'f', 8)
                .arg(current_lat_, 0, 'f', 8)
                .arg(current_hgt_, 0, 'f', 3)
                .arg(crashed_ ? QStringLiteral("true") : QStringLiteral("false"))
                .arg(isTerminated() ? QStringLiteral("true") : QStringLiteral("false")),
            true);
    };
    trace_stage("step_enter");

    if (isTerminated()) {
        lon = current_lon_;
        lat = current_lat_;
        hgt = current_hgt_;
        ref = current_ref_;
        roll = current_roll_;
        pitch = current_pitch_;
        azimuth = current_azimuth_;
        if (this->agent()) {
            this->agent()->set_speed(0.0);
        }
        trace_stage("terminated_return");
        return;
    }

    if (current_mode_ == Idle && !waypointGuidanceAvailable()) {
        zero_thrust_stall_active_ = false;
        wind_stall_active_ = false;
        current_input_ = {};
        model_.setInput(current_input_);
        model_.setWindNedMps({});
        model_.setWindDriftNedMps({});
        if (cfg_.vehicle_type != VehicleType::FixedWing) {
            model_.stopMotion();
        }
        model_.toOutput(lon, lat, hgt, ref, roll, pitch, azimuth);
        trace_stage("idle_before_ground_contact");
        applyGroundContact(lon, lat, hgt, ref, roll, pitch, azimuth, runtime_dt_s);
        trace_stage("idle_after_ground_contact");
        writeCurrent(lon, lat, hgt, ref, roll, pitch, azimuth);
        logDiagnostics(QStringLiteral("idle"), runtime_dt_s, false);
        if (this->agent()) {
            this->agent()->set_speed(cfg_.vehicle_type == VehicleType::FixedWing
                                         ? model_.speedMps()
                                         : 0.0);
        }
        trace_stage("idle_return");
        return;
    }

    double advanced_dt_s = std::max(0.0, finiteOr(runtime_dt_s, 0.0));
    double integrated_dt_s = 0.0;
    bool ground_contact_checked_during_integration = false;

    if (this->agent()) {
        const double max_runtime_dt_s = std::max(0.0, finiteOr(cfg_.max_runtime_dt, advanced_dt_s));
        advanced_dt_s = std::min(advanced_dt_s, max_runtime_dt_s);

        const bool high_speed_runtime_step = advanced_dt_s > 1.0;
        const bool check_ground_each_control_substep = !high_speed_runtime_step;
        const int physics_substep_count_max_override = high_speed_runtime_step
            ? cfg_.high_speed_physics_substep_count_max
            : -1;
        const double dynamics_slice_dt_max_s =
            high_speed_runtime_step && cfg_.high_speed_dynamics_dt_max_s > 0.0
                ? std::min(advanced_dt_s, cfg_.high_speed_dynamics_dt_max_s)
                : advanced_dt_s;

        trace_stage("before_update_wind");
        updateWindForCurrentPosition(advanced_dt_s);
        trace_stage("after_update_wind");

        double remaining_dt_s = advanced_dt_s;
        while (remaining_dt_s > 1e-9 && !isTerminated()) {
            const double dynamics_dt_s = std::min(remaining_dt_s, dynamics_slice_dt_max_s);
            if (dynamics_dt_s <= 0.0) {
                break;
            }

            const double control_substep_dt_max_s = waypoint_guidance_.control_substep_dt_max_s;
            const bool use_guidance_control_substeps = waypointGuidanceAvailable()
                && control_substep_dt_max_s > 0.0
                && dynamics_dt_s > control_substep_dt_max_s;
            const int control_substeps = use_guidance_control_substeps
                ? std::max(1,
                           static_cast<int>(std::ceil(dynamics_dt_s
                                                       / control_substep_dt_max_s)))
                : 1;
            int bounded_control_substeps = control_substeps;
            if (waypoint_guidance_.control_substep_count_max > 0) {
                bounded_control_substeps = std::min(control_substeps,
                                                    waypoint_guidance_.control_substep_count_max);
            }
            if (high_speed_runtime_step
                && waypoint_guidance_.high_speed_control_substep_count_max > 0) {
                bounded_control_substeps = std::min(
                    bounded_control_substeps,
                    waypoint_guidance_.high_speed_control_substep_count_max);
            }
            const double control_dt_s = bounded_control_substeps > 0
                ? dynamics_dt_s / static_cast<double>(bounded_control_substeps)
                : dynamics_dt_s;

            for (int i = 0; i < bounded_control_substeps; ++i) {
                model_.toOutput(lon, lat, hgt, ref, roll, pitch, azimuth);
                if (cfg_.vehicle_type != VehicleType::FixedWing
                    && shouldLoseControlFromWind(current_wind_)) {
                    markWindLossOfControl(lon, lat, hgt, ref, roll, pitch, azimuth, current_wind_);
                    writeCurrent(lon, lat, hgt, ref, roll, pitch, azimuth);
                    logDiagnostics(QStringLiteral("wind_loss_of_control"), control_dt_s, true);
                    return;
                }
                wind_stall_active_ = false;
                zero_thrust_stall_active_ = false;
                trace_stage("before_update_input");
                updateInputForCurrentMode(control_dt_s, true);
                trace_stage("after_update_input");
                if (cfg_.vehicle_type == VehicleType::FixedWing) {
                    if (shouldEnterFixedWingWindStall(current_wind_)) {
                        wind_stall_active_ = true;
                        current_input_ = fixedWingWindStallInput(current_wind_);
                    }
                    if (!wind_stall_active_) {
                        applyFixedWingZeroThrustStallControl();
                    }
                }
                model_.setInput(current_input_);
                trace_stage("before_integrate");
                model_.integrate(control_dt_s, physics_substep_count_max_override);
                trace_stage("after_integrate");
                integrated_dt_s += control_dt_s;
                model_.toOutput(lon, lat, hgt, ref, roll, pitch, azimuth);
                if (check_ground_each_control_substep) {
                    trace_stage("before_substep_ground_contact");
                    applyGroundContact(lon, lat, hgt, ref, roll, pitch, azimuth, control_dt_s);
                    trace_stage("after_substep_ground_contact");
                    ground_contact_checked_during_integration = true;
                    if (isTerminated()) {
                        break;
                    }
                }
            }

            remaining_dt_s -= dynamics_dt_s;
            if (isTerminated()) {
                break;
            }
        }

        this->agent()->set_speed(model_.speedMps());
    }

    if (!crashed_) {
        model_.advanceOutputAttitudeJitter(integrated_dt_s);
        model_.toOutput(lon, lat, hgt, ref, roll, pitch, azimuth);
    }
    if (!ground_contact_checked_during_integration) {
        trace_stage("before_final_ground_contact");
        applyGroundContact(lon, lat, hgt, ref, roll, pitch, azimuth, integrated_dt_s);
        trace_stage("after_final_ground_contact");
    }
    if (!crashed_) {
        model_.applyOutputAttitudeJitter(roll, pitch, azimuth);
    }
    trace_stage("before_write_current");
    writeCurrent(lon, lat, hgt, ref, roll, pitch, azimuth);
    trace_stage("after_write_current");
    logDiagnostics(QStringLiteral("step"), runtime_dt_s, false);
    trace_stage("step_leave");
}

void iagnt_dynamics_px4_ctbr::position(double& lon, double& lat, double& hgt, int& ref)
{
    lon = current_lon_;
    lat = current_lat_;
    hgt = current_hgt_;
    ref = current_ref_;
}

void iagnt_dynamics_px4_ctbr::attitude(double& roll, double& pitch, double& azimuth)
{
    roll = current_roll_;
    pitch = current_pitch_;
    azimuth = current_azimuth_;
}

void iagnt_dynamics_px4_ctbr::prev_position(double& lon, double& lat, double& hgt, int& ref)
{
    lon = prev_lon_;
    lat = prev_lat_;
    hgt = prev_hgt_;
    ref = prev_ref_;
}

void iagnt_dynamics_px4_ctbr::prev_attitude(double& roll, double& pitch, double& azimuth)
{
    roll = prev_roll_;
    pitch = prev_pitch_;
    azimuth = prev_azimuth_;
}

void iagnt_dynamics_px4_ctbr::quit()
{
}

iagnt::AgentDynamicsWorkingStatus iagnt_dynamics_px4_ctbr::working_status()
{
    return isTerminated()
        ? iagnt::AgentDynamicsWorkingExited
        : iagnt::AgentDynamicsWorkingRunning;
}

QList<int> iagnt_dynamics_px4_ctbr::get_modes() const
{
    QList<int> modes;
    modes << Takeoff << Land << HoverHold << LevelFlight << AttitudeHold << ManualPx4Ctbr << Idle;
    return modes;
}

bool iagnt_dynamics_px4_ctbr::prepare_mode(int mode, QJsonObject pjo)
{
    if (!check_mode(mode, pjo)) {
        return false;
    }
    if (isTerminated()) {
        return mode == Idle;
    }

    if (mode == Idle) {
        waypoint_guidance_suppressed_ = true;
        zero_thrust_stall_active_ = false;
        wind_stall_active_ = false;
        current_input_ = {};
        model_.setInput(current_input_);
        model_.stopMotion();
        current_mode_ = Idle;
        return true;
    }

    if (mode == ManualPx4Ctbr) {
        Px4CtbrInput next_input = current_input_;
        if (!parseInput(pjo, current_input_, next_input)) {
            return false;
        }
        ManualTestOverrides overrides;
        if (!parseManualTestOverrides(pjo, overrides)) {
            return false;
        }

        current_input_ = next_input;
        current_mode_ = ManualPx4Ctbr;
        waypoint_guidance_suppressed_ = true;
        applyManualTestOverrides(overrides);
        model_.setInput(current_input_);
        return true;
    }

    waypoint_guidance_suppressed_ = false;
    applyControlDefaultsForMode(mode, pjo);
    current_mode_ = mode;
    updateInputForCurrentMode();
    model_.setInput(current_input_);
    return true;
}

bool iagnt_dynamics_px4_ctbr::shift_mode(int mode)
{
    return get_modes().contains(mode);
}

bool iagnt_dynamics_px4_ctbr::check_mode(int mode, QJsonObject pjo)
{
    if (!get_modes().contains(mode)) {
        return false;
    }

    if (mode == Idle) {
        return true;
    }

    if (mode == ManualPx4Ctbr) {
        Px4CtbrInput ignored;
        ManualTestOverrides overrides;
        return parseInput(pjo, current_input_, ignored)
            && parseManualTestOverrides(pjo, overrides);
    }

    ControlCommand ignored;
    return parseControlCommand(pjo, control_command_, ignored);
}

QList<int> iagnt_dynamics_px4_ctbr::get_mode_details(QJsonArray& mode_details) const
{
    mode_details = mode_settings_ja_;
    return get_modes();
}

int iagnt_dynamics_px4_ctbr::get_current_mode()
{
    return current_mode_;
}

Px4CtbrConfig iagnt_dynamics_px4_ctbr::configFromJson(const QJsonObject& dyn_settings)
{
    Px4CtbrConfig cfg;

    const QString vehicle_type = dyn_settings.value("vehicle_type")
                                     .toString(dyn_settings.value("type").toString("multicopter"))
                                     .toLower();
    if (vehicle_type == "fixed_wing" || vehicle_type == "fixedwing" || vehicle_type == "fw") {
        cfg.vehicle_type = VehicleType::FixedWing;
    } else {
        cfg.vehicle_type = VehicleType::Multicopter;
    }

    cfg.mass_kg = dyn_settings.value("mass_kg").toDouble(cfg.mass_kg);
    cfg.gravity_mps2 = dyn_settings.value("gravity_mps2").toDouble(cfg.gravity_mps2);
    cfg.max_thrust_n = dyn_settings.value("max_thrust_n").toDouble(cfg.max_thrust_n);
    cfg.hover_thrust_norm = dyn_settings.value("hover_thrust_norm").toDouble(cfg.hover_thrust_norm);
    cfg.max_roll_rate_radps = dyn_settings.value("max_roll_rate_radps").toDouble(cfg.max_roll_rate_radps);
    cfg.max_pitch_rate_radps = dyn_settings.value("max_pitch_rate_radps").toDouble(cfg.max_pitch_rate_radps);
    cfg.max_yaw_rate_radps = dyn_settings.value("max_yaw_rate_radps").toDouble(cfg.max_yaw_rate_radps);
    cfg.linear_drag_n_per_mps = dyn_settings.value("linear_drag_n_per_mps").toDouble(cfg.linear_drag_n_per_mps);
    cfg.quadratic_drag_n_per_mps2 = dyn_settings.value("quadratic_drag_n_per_mps2").toDouble(cfg.quadratic_drag_n_per_mps2);
    cfg.fixed_wing_lift_enabled = dyn_settings.value("fixed_wing_lift_enabled").toBool(cfg.fixed_wing_lift_enabled);
    cfg.lift_coefficient = dyn_settings.value("lift_coefficient").toDouble(cfg.lift_coefficient);
    cfg.fixed_wing_lift_slope_per_rad = dyn_settings.value("fixed_wing_lift_slope_per_rad")
                                             .toDouble(cfg.fixed_wing_lift_slope_per_rad);
    cfg.fixed_wing_zero_lift_aoa_deg = dyn_settings.value("fixed_wing_zero_lift_aoa_deg")
                                           .toDouble(cfg.fixed_wing_zero_lift_aoa_deg);
    cfg.fixed_wing_stall_aoa_deg = dyn_settings.value("fixed_wing_stall_aoa_deg")
                                       .toDouble(cfg.fixed_wing_stall_aoa_deg);
    cfg.fixed_wing_min_lift_coefficient = dyn_settings.value("fixed_wing_min_lift_coefficient")
                                              .toDouble(cfg.fixed_wing_min_lift_coefficient);
    cfg.fixed_wing_post_stall_cl_drop_rate = dyn_settings.value("fixed_wing_post_stall_cl_drop_rate")
                                                    .toDouble(cfg.fixed_wing_post_stall_cl_drop_rate);
    cfg.fixed_wing_deep_stall_min_cl = dyn_settings.value("fixed_wing_deep_stall_min_cl")
                                                .toDouble(cfg.fixed_wing_deep_stall_min_cl);
    cfg.fixed_wing_min_lift_speed_mps = dyn_settings.value("fixed_wing_min_lift_speed_mps")
                                            .toDouble(cfg.fixed_wing_min_lift_speed_mps);
    cfg.fixed_wing_default_initial_speed_mps = dyn_settings.value("fixed_wing_default_initial_speed_mps")
                                                   .toDouble(cfg.fixed_wing_default_initial_speed_mps);
    cfg.fixed_wing_display_azimuth_offset_deg = dyn_settings.value("fixed_wing_display_azimuth_offset_deg")
                                                    .toDouble(cfg.fixed_wing_display_azimuth_offset_deg);
    cfg.wing_area_m2 = dyn_settings.value("wing_area_m2").toDouble(cfg.wing_area_m2);
    cfg.air_density_kgpm3 = dyn_settings.value("air_density_kgpm3").toDouble(cfg.air_density_kgpm3);
    cfg.fixed_wing_induced_drag_factor = dyn_settings.value("fixed_wing_induced_drag_factor")
                                                .toDouble(cfg.fixed_wing_induced_drag_factor);
    cfg.fixed_wing_body_drag_coefficient = dyn_settings.value("fixed_wing_body_drag_coefficient")
                                                       .toDouble(cfg.fixed_wing_body_drag_coefficient);
    cfg.fixed_wing_stall_drag_linear_n_per_mps = dyn_settings.value("fixed_wing_stall_drag_linear_n_per_mps")
                                                             .toDouble(cfg.fixed_wing_stall_drag_linear_n_per_mps);
    cfg.fixed_wing_stall_drag_quadratic_n_per_mps2 = dyn_settings.value("fixed_wing_stall_drag_quadratic_n_per_mps2")
                                                                 .toDouble(cfg.fixed_wing_stall_drag_quadratic_n_per_mps2);
    cfg.loss_control_dynamic_speed_enabled = dyn_settings.value("loss_control_dynamic_speed_enabled")
                                                 .toBool(cfg.loss_control_dynamic_speed_enabled);
    cfg.loss_control_min_drag_factor = dyn_settings.value("loss_control_min_drag_factor")
                                           .toDouble(cfg.loss_control_min_drag_factor);
    cfg.loss_control_stall_drag_factor = dyn_settings.value("loss_control_stall_drag_factor")
                                             .toDouble(cfg.loss_control_stall_drag_factor);
    cfg.loss_control_spin_drag_factor = dyn_settings.value("loss_control_spin_drag_factor")
                                            .toDouble(cfg.loss_control_spin_drag_factor);
    cfg.loss_control_deep_stall_drag_factor = dyn_settings.value("loss_control_deep_stall_drag_factor")
                                                  .toDouble(cfg.loss_control_deep_stall_drag_factor);
    cfg.loss_control_gravity_factor = dyn_settings.value("loss_control_gravity_factor")
                                          .toDouble(cfg.loss_control_gravity_factor);
    cfg.loss_control_stall_descent_speed_min_mps =
        dyn_settings.value("loss_control_stall_descent_speed_min_mps")
            .toDouble(cfg.loss_control_stall_descent_speed_min_mps);
    cfg.loss_control_stall_descent_speed_max_mps =
        dyn_settings.value("loss_control_stall_descent_speed_max_mps")
            .toDouble(cfg.loss_control_stall_descent_speed_max_mps);
    cfg.loss_control_deep_stall_descent_speed_min_mps =
        dyn_settings.value("loss_control_deep_stall_descent_speed_min_mps")
            .toDouble(cfg.loss_control_deep_stall_descent_speed_min_mps);
    cfg.loss_control_deep_stall_descent_speed_max_mps =
        dyn_settings.value("loss_control_deep_stall_descent_speed_max_mps")
            .toDouble(cfg.loss_control_deep_stall_descent_speed_max_mps);
    cfg.loss_control_spin_descent_speed_min_mps =
        dyn_settings.value("loss_control_spin_descent_speed_min_mps")
            .toDouble(cfg.loss_control_spin_descent_speed_min_mps);
    cfg.loss_control_spin_descent_speed_max_mps =
        dyn_settings.value("loss_control_spin_descent_speed_max_mps")
            .toDouble(cfg.loss_control_spin_descent_speed_max_mps);
    cfg.loss_control_severe_dive_descent_speed_min_mps =
        dyn_settings.value("loss_control_severe_dive_descent_speed_min_mps")
            .toDouble(cfg.loss_control_severe_dive_descent_speed_min_mps);
    cfg.loss_control_descent_response = dyn_settings.value("loss_control_descent_response")
                                            .toDouble(cfg.loss_control_descent_response);
    cfg.loss_control_descent_overspeed_damping =
        dyn_settings.value("loss_control_descent_overspeed_damping")
            .toDouble(cfg.loss_control_descent_overspeed_damping);
    cfg.fixed_wing_aero_enabled = dyn_settings.value("fixed_wing_aero_enabled")
                                      .toBool(cfg.fixed_wing_lift_enabled);
    cfg.alpha_pre_stall_deg = dyn_settings.value("alpha_pre_stall_deg")
                                  .toDouble(cfg.alpha_pre_stall_deg);
    cfg.alpha_crit_deg = dyn_settings.value("alpha_crit_deg")
                             .toDouble(cfg.fixed_wing_stall_aoa_deg);
    cfg.alpha_recover_deg = dyn_settings.value("alpha_recover_deg")
                                .toDouble(cfg.alpha_recover_deg);
    cfg.beta_spin_deg = dyn_settings.value("beta_spin_deg").toDouble(cfg.beta_spin_deg);
    cfg.cl_alpha = dyn_settings.value("cl_alpha").toDouble(cfg.fixed_wing_lift_slope_per_rad);
    cfg.cl_max = dyn_settings.value("cl_max").toDouble(cfg.lift_coefficient);
    cfg.cl_deep_stall = dyn_settings.value("cl_deep_stall").toDouble(cfg.fixed_wing_deep_stall_min_cl);
    cfg.cd0 = dyn_settings.value("cd0").toDouble(cfg.cd0);
    cfg.cd_alpha2 = dyn_settings.value("cd_alpha2").toDouble(cfg.cd_alpha2);
    cfg.cd_stall = dyn_settings.value("cd_stall").toDouble(cfg.cd_stall);
    cfg.cm_stall_nose_down = dyn_settings.value("cm_stall_nose_down").toDouble(cfg.cm_stall_nose_down);
    cfg.control_authority_min = dyn_settings.value("control_authority_min").toDouble(cfg.control_authority_min);
    cfg.pitch_pre_stall_deg = dyn_settings.value("pitch_pre_stall_deg").toDouble(cfg.pitch_pre_stall_deg);
    cfg.pitch_stall_deg = dyn_settings.value("pitch_stall_deg").toDouble(cfg.pitch_stall_deg);
    cfg.bank_pre_stall_deg = dyn_settings.value("bank_pre_stall_deg").toDouble(cfg.bank_pre_stall_deg);
    cfg.bank_stall_deg = dyn_settings.value("bank_stall_deg").toDouble(cfg.bank_stall_deg);
    cfg.envelope_risk_pre_stall = dyn_settings.value("envelope_risk_pre_stall")
                                       .toDouble(cfg.envelope_risk_pre_stall);
    cfg.envelope_risk_stall = dyn_settings.value("envelope_risk_stall").toDouble(cfg.envelope_risk_stall);
    cfg.load_pre_stall_g = dyn_settings.value("load_pre_stall_g").toDouble(cfg.load_pre_stall_g);
    cfg.load_stall_g = dyn_settings.value("load_stall_g").toDouble(cfg.load_stall_g);
    cfg.load_recover_g = dyn_settings.value("load_recover_g").toDouble(cfg.load_recover_g);
    cfg.load_stall_margin_g = dyn_settings.value("load_stall_margin_g").toDouble(cfg.load_stall_margin_g);
    cfg.pre_stall_dwell_s = dyn_settings.value("pre_stall_dwell_s").toDouble(cfg.pre_stall_dwell_s);
    cfg.stall_dwell_s = dyn_settings.value("stall_dwell_s").toDouble(cfg.stall_dwell_s);
    cfg.deep_stall_dwell_s = dyn_settings.value("deep_stall_dwell_s").toDouble(cfg.deep_stall_dwell_s);
    cfg.spin_dwell_s = dyn_settings.value("spin_dwell_s").toDouble(cfg.spin_dwell_s);
    cfg.recovery_dwell_s = dyn_settings.value("recovery_dwell_s").toDouble(cfg.recovery_dwell_s);
    cfg.deterministic_disturbance_seed = dyn_settings.value("deterministic_disturbance_seed")
                                             .toInt(cfg.deterministic_disturbance_seed);
    cfg.safe_landing_down_speed_mps = dyn_settings.value("safe_landing_down_speed_mps")
                                          .toDouble(cfg.safe_landing_down_speed_mps);
    cfg.hard_landing_down_speed_mps = dyn_settings.value("hard_landing_down_speed_mps")
                                          .toDouble(cfg.hard_landing_down_speed_mps);
    cfg.destroyed_down_speed_mps = dyn_settings.value("destroyed_down_speed_mps")
                                       .toDouble(cfg.destroyed_down_speed_mps);
    cfg.destroyed_horizontal_speed_mps = dyn_settings.value("destroyed_horizontal_speed_mps")
                                             .toDouble(cfg.destroyed_horizontal_speed_mps);
    cfg.crash_safe_tilt_deg = dyn_settings.value("safe_tilt_deg").toDouble(cfg.crash_safe_tilt_deg);
    cfg.rollover_tilt_deg = dyn_settings.value("rollover_tilt_deg").toDouble(cfg.rollover_tilt_deg);
    cfg.impact_horizontal_speed_weight = dyn_settings.value("impact_horizontal_speed_weight")
                                             .toDouble(cfg.impact_horizontal_speed_weight);
    cfg.impact_hard_landing_speed_mps = dyn_settings.value("impact_hard_landing_speed_mps")
                                            .toDouble(cfg.impact_hard_landing_speed_mps);
    cfg.impact_damage_speed_mps = dyn_settings.value("impact_damage_speed_mps")
                                      .toDouble(cfg.impact_damage_speed_mps);
    cfg.impact_destroyed_speed_mps = dyn_settings.value("impact_destroyed_speed_mps")
                                         .toDouble(cfg.impact_destroyed_speed_mps);
    cfg.impact_vertical_destroyed_speed_mps = dyn_settings.value("impact_vertical_destroyed_speed_mps")
                                                  .toDouble(cfg.impact_vertical_destroyed_speed_mps);
    cfg.impact_attitude_destroyed_tilt_deg = dyn_settings.value("impact_attitude_destroyed_tilt_deg")
                                                 .toDouble(cfg.impact_attitude_destroyed_tilt_deg);

    const QJsonObject aero_settings = dyn_settings.value("fixed_wing_aero").toObject();
    if (!aero_settings.isEmpty()) {
        cfg.fixed_wing_aero_enabled = aero_settings.value("enabled").toBool(cfg.fixed_wing_aero_enabled);
        cfg.fixed_wing_lift_enabled = cfg.fixed_wing_aero_enabled;
        cfg.wing_area_m2 = aero_settings.value("wing_area_m2").toDouble(cfg.wing_area_m2);
        cfg.air_density_kgpm3 = aero_settings.value("air_density_kgpm3").toDouble(cfg.air_density_kgpm3);
        cfg.alpha_pre_stall_deg = aero_settings.value("alpha_pre_stall_deg").toDouble(cfg.alpha_pre_stall_deg);
        cfg.alpha_crit_deg = aero_settings.value("alpha_crit_deg").toDouble(cfg.alpha_crit_deg);
        cfg.alpha_recover_deg = aero_settings.value("alpha_recover_deg").toDouble(cfg.alpha_recover_deg);
        cfg.fixed_wing_default_initial_speed_mps = aero_settings.value("default_initial_speed_mps")
                                                       .toDouble(cfg.fixed_wing_default_initial_speed_mps);
        cfg.fixed_wing_default_initial_speed_mps = aero_settings.value("fixed_wing_default_initial_speed_mps")
                                                       .toDouble(cfg.fixed_wing_default_initial_speed_mps);
        cfg.beta_spin_deg = aero_settings.value("beta_spin_deg").toDouble(cfg.beta_spin_deg);
        cfg.cl_alpha = aero_settings.value("cl_alpha").toDouble(cfg.cl_alpha);
        cfg.cl_max = aero_settings.value("cl_max").toDouble(cfg.cl_max);
        cfg.cl_deep_stall = aero_settings.value("cl_deep_stall").toDouble(cfg.cl_deep_stall);
        cfg.cd0 = aero_settings.value("cd0").toDouble(cfg.cd0);
        cfg.cd_alpha2 = aero_settings.value("cd_alpha2").toDouble(cfg.cd_alpha2);
        cfg.cd_stall = aero_settings.value("cd_stall").toDouble(cfg.cd_stall);
        cfg.cm_stall_nose_down = aero_settings.value("cm_stall_nose_down").toDouble(cfg.cm_stall_nose_down);
        cfg.control_authority_min = aero_settings.value("control_authority_min").toDouble(cfg.control_authority_min);
        cfg.pitch_pre_stall_deg = aero_settings.value("pitch_pre_stall_deg").toDouble(cfg.pitch_pre_stall_deg);
        cfg.pitch_stall_deg = aero_settings.value("pitch_stall_deg").toDouble(cfg.pitch_stall_deg);
        cfg.bank_pre_stall_deg = aero_settings.value("bank_pre_stall_deg").toDouble(cfg.bank_pre_stall_deg);
        cfg.bank_stall_deg = aero_settings.value("bank_stall_deg").toDouble(cfg.bank_stall_deg);
    }

    const QJsonObject envelope_settings = dyn_settings.value("fixed_wing_envelope").toObject();
    if (!envelope_settings.isEmpty()) {
        cfg.pitch_pre_stall_deg = envelope_settings.value("pitch_pre_stall_deg").toDouble(cfg.pitch_pre_stall_deg);
        cfg.pitch_stall_deg = envelope_settings.value("pitch_stall_deg").toDouble(cfg.pitch_stall_deg);
        cfg.bank_pre_stall_deg = envelope_settings.value("bank_pre_stall_deg").toDouble(cfg.bank_pre_stall_deg);
        cfg.bank_stall_deg = envelope_settings.value("bank_stall_deg").toDouble(cfg.bank_stall_deg);
        cfg.envelope_risk_pre_stall = envelope_settings.value("envelope_risk_pre_stall")
                                           .toDouble(cfg.envelope_risk_pre_stall);
        cfg.envelope_risk_stall = envelope_settings.value("envelope_risk_stall")
                                      .toDouble(cfg.envelope_risk_stall);
        cfg.load_pre_stall_g = envelope_settings.value("load_pre_stall_g").toDouble(cfg.load_pre_stall_g);
        cfg.load_stall_g = envelope_settings.value("load_stall_g").toDouble(cfg.load_stall_g);
        cfg.load_recover_g = envelope_settings.value("load_recover_g").toDouble(cfg.load_recover_g);
        cfg.load_stall_margin_g = envelope_settings.value("load_stall_margin_g")
                                      .toDouble(cfg.load_stall_margin_g);
        cfg.pre_stall_dwell_s = envelope_settings.value("pre_stall_dwell_s").toDouble(cfg.pre_stall_dwell_s);
        cfg.stall_dwell_s = envelope_settings.value("stall_dwell_s").toDouble(cfg.stall_dwell_s);
        cfg.deep_stall_dwell_s = envelope_settings.value("deep_stall_dwell_s").toDouble(cfg.deep_stall_dwell_s);
        cfg.spin_dwell_s = envelope_settings.value("spin_dwell_s").toDouble(cfg.spin_dwell_s);
        cfg.recovery_dwell_s = envelope_settings.value("recovery_dwell_s").toDouble(cfg.recovery_dwell_s);
        cfg.deterministic_disturbance_seed = envelope_settings.value("deterministic_disturbance_seed")
                                                 .toInt(cfg.deterministic_disturbance_seed);
    }

    const QJsonObject loss_control_settings = dyn_settings.value("loss_control_model").toObject();
    if (!loss_control_settings.isEmpty()) {
        cfg.loss_control_dynamic_speed_enabled = loss_control_settings.value("dynamic_speed_enabled")
                                                     .toBool(cfg.loss_control_dynamic_speed_enabled);
        cfg.loss_control_dynamic_speed_enabled = loss_control_settings.value("loss_control_dynamic_speed_enabled")
                                                     .toBool(cfg.loss_control_dynamic_speed_enabled);
        cfg.loss_control_min_drag_factor = loss_control_settings.value("min_drag_factor")
                                               .toDouble(cfg.loss_control_min_drag_factor);
        cfg.loss_control_min_drag_factor = loss_control_settings.value("loss_control_min_drag_factor")
                                               .toDouble(cfg.loss_control_min_drag_factor);
        cfg.loss_control_stall_drag_factor = loss_control_settings.value("stall_drag_factor")
                                                 .toDouble(cfg.loss_control_stall_drag_factor);
        cfg.loss_control_stall_drag_factor = loss_control_settings.value("loss_control_stall_drag_factor")
                                                 .toDouble(cfg.loss_control_stall_drag_factor);
        cfg.loss_control_spin_drag_factor = loss_control_settings.value("spin_drag_factor")
                                                .toDouble(cfg.loss_control_spin_drag_factor);
        cfg.loss_control_spin_drag_factor = loss_control_settings.value("loss_control_spin_drag_factor")
                                                .toDouble(cfg.loss_control_spin_drag_factor);
        cfg.loss_control_deep_stall_drag_factor = loss_control_settings.value("deep_stall_drag_factor")
                                                      .toDouble(cfg.loss_control_deep_stall_drag_factor);
        cfg.loss_control_deep_stall_drag_factor = loss_control_settings.value("loss_control_deep_stall_drag_factor")
                                                      .toDouble(cfg.loss_control_deep_stall_drag_factor);
        cfg.loss_control_gravity_factor = loss_control_settings.value("gravity_factor")
                                              .toDouble(cfg.loss_control_gravity_factor);
        cfg.loss_control_gravity_factor = loss_control_settings.value("loss_control_gravity_factor")
                                              .toDouble(cfg.loss_control_gravity_factor);
        cfg.loss_control_stall_descent_speed_min_mps =
            loss_control_settings.value("stall_descent_speed_min_mps")
                .toDouble(cfg.loss_control_stall_descent_speed_min_mps);
        cfg.loss_control_stall_descent_speed_min_mps =
            loss_control_settings.value("loss_control_stall_descent_speed_min_mps")
                .toDouble(cfg.loss_control_stall_descent_speed_min_mps);
        cfg.loss_control_stall_descent_speed_max_mps =
            loss_control_settings.value("stall_descent_speed_max_mps")
                .toDouble(cfg.loss_control_stall_descent_speed_max_mps);
        cfg.loss_control_stall_descent_speed_max_mps =
            loss_control_settings.value("loss_control_stall_descent_speed_max_mps")
                .toDouble(cfg.loss_control_stall_descent_speed_max_mps);
        cfg.loss_control_deep_stall_descent_speed_min_mps =
            loss_control_settings.value("deep_stall_descent_speed_min_mps")
                .toDouble(cfg.loss_control_deep_stall_descent_speed_min_mps);
        cfg.loss_control_deep_stall_descent_speed_min_mps =
            loss_control_settings.value("loss_control_deep_stall_descent_speed_min_mps")
                .toDouble(cfg.loss_control_deep_stall_descent_speed_min_mps);
        cfg.loss_control_deep_stall_descent_speed_max_mps =
            loss_control_settings.value("deep_stall_descent_speed_max_mps")
                .toDouble(cfg.loss_control_deep_stall_descent_speed_max_mps);
        cfg.loss_control_deep_stall_descent_speed_max_mps =
            loss_control_settings.value("loss_control_deep_stall_descent_speed_max_mps")
                .toDouble(cfg.loss_control_deep_stall_descent_speed_max_mps);
        cfg.loss_control_spin_descent_speed_min_mps =
            loss_control_settings.value("spin_descent_speed_min_mps")
                .toDouble(cfg.loss_control_spin_descent_speed_min_mps);
        cfg.loss_control_spin_descent_speed_min_mps =
            loss_control_settings.value("loss_control_spin_descent_speed_min_mps")
                .toDouble(cfg.loss_control_spin_descent_speed_min_mps);
        cfg.loss_control_spin_descent_speed_max_mps =
            loss_control_settings.value("spin_descent_speed_max_mps")
                .toDouble(cfg.loss_control_spin_descent_speed_max_mps);
        cfg.loss_control_spin_descent_speed_max_mps =
            loss_control_settings.value("loss_control_spin_descent_speed_max_mps")
                .toDouble(cfg.loss_control_spin_descent_speed_max_mps);
        cfg.loss_control_severe_dive_descent_speed_min_mps =
            loss_control_settings.value("severe_dive_descent_speed_min_mps")
                .toDouble(cfg.loss_control_severe_dive_descent_speed_min_mps);
        cfg.loss_control_severe_dive_descent_speed_min_mps =
            loss_control_settings.value("loss_control_severe_dive_descent_speed_min_mps")
                .toDouble(cfg.loss_control_severe_dive_descent_speed_min_mps);
        cfg.loss_control_descent_response = loss_control_settings.value("descent_response")
                                                .toDouble(cfg.loss_control_descent_response);
        cfg.loss_control_descent_response = loss_control_settings.value("loss_control_descent_response")
                                                .toDouble(cfg.loss_control_descent_response);
        cfg.loss_control_descent_overspeed_damping =
            loss_control_settings.value("descent_overspeed_damping")
                .toDouble(cfg.loss_control_descent_overspeed_damping);
        cfg.loss_control_descent_overspeed_damping =
            loss_control_settings.value("loss_control_descent_overspeed_damping")
                .toDouble(cfg.loss_control_descent_overspeed_damping);
    }

    const QJsonObject impact_settings = dyn_settings.value("impact_model").toObject();
    if (!impact_settings.isEmpty()) {
        cfg.impact_hard_landing_speed_mps = impact_settings.value("hard_landing_speed_mps")
                                                .toDouble(cfg.impact_hard_landing_speed_mps);
        cfg.impact_hard_landing_speed_mps = impact_settings.value("impact_hard_landing_speed_mps")
                                                .toDouble(cfg.impact_hard_landing_speed_mps);
        cfg.impact_damage_speed_mps = impact_settings.value("damage_speed_mps")
                                          .toDouble(cfg.impact_damage_speed_mps);
        cfg.impact_damage_speed_mps = impact_settings.value("impact_damage_speed_mps")
                                          .toDouble(cfg.impact_damage_speed_mps);
        cfg.impact_destroyed_speed_mps = impact_settings.value("destroyed_speed_mps")
                                             .toDouble(cfg.impact_destroyed_speed_mps);
        cfg.impact_destroyed_speed_mps = impact_settings.value("impact_destroyed_speed_mps")
                                             .toDouble(cfg.impact_destroyed_speed_mps);
        cfg.impact_vertical_destroyed_speed_mps = impact_settings.value("vertical_destroyed_speed_mps")
                                                      .toDouble(cfg.impact_vertical_destroyed_speed_mps);
        cfg.impact_vertical_destroyed_speed_mps = impact_settings.value("impact_vertical_destroyed_speed_mps")
                                                      .toDouble(cfg.impact_vertical_destroyed_speed_mps);
        cfg.impact_attitude_destroyed_tilt_deg = impact_settings.value("attitude_destroyed_tilt_deg")
                                                     .toDouble(cfg.impact_attitude_destroyed_tilt_deg);
        cfg.impact_attitude_destroyed_tilt_deg = impact_settings.value("impact_attitude_destroyed_tilt_deg")
                                                     .toDouble(cfg.impact_attitude_destroyed_tilt_deg);
    }

    const QJsonObject crash_settings = dyn_settings.value("crash_model").toObject();
    if (!crash_settings.isEmpty()) {
        cfg.safe_landing_down_speed_mps = crash_settings.value("safe_landing_down_speed_mps")
                                              .toDouble(cfg.safe_landing_down_speed_mps);
        cfg.hard_landing_down_speed_mps = crash_settings.value("hard_landing_down_speed_mps")
                                              .toDouble(cfg.hard_landing_down_speed_mps);
        cfg.destroyed_down_speed_mps = crash_settings.value("destroyed_down_speed_mps")
                                           .toDouble(cfg.destroyed_down_speed_mps);
        cfg.destroyed_horizontal_speed_mps = crash_settings.value("destroyed_horizontal_speed_mps")
                                                 .toDouble(cfg.destroyed_horizontal_speed_mps);
        cfg.crash_safe_tilt_deg = crash_settings.value("safe_tilt_deg").toDouble(cfg.crash_safe_tilt_deg);
        cfg.rollover_tilt_deg = crash_settings.value("rollover_tilt_deg").toDouble(cfg.rollover_tilt_deg);
        cfg.impact_horizontal_speed_weight = crash_settings.value("horizontal_speed_weight")
                                                 .toDouble(cfg.impact_horizontal_speed_weight);
        cfg.impact_hard_landing_speed_mps = crash_settings.value("impact_hard_landing_speed_mps")
                                                .toDouble(cfg.impact_hard_landing_speed_mps);
        cfg.impact_damage_speed_mps = crash_settings.value("impact_damage_speed_mps")
                                          .toDouble(cfg.impact_damage_speed_mps);
        cfg.impact_destroyed_speed_mps = crash_settings.value("impact_destroyed_speed_mps")
                                             .toDouble(cfg.impact_destroyed_speed_mps);
        cfg.impact_vertical_destroyed_speed_mps = crash_settings.value("impact_vertical_destroyed_speed_mps")
                                                      .toDouble(cfg.impact_vertical_destroyed_speed_mps);
        cfg.impact_attitude_destroyed_tilt_deg = crash_settings.value("impact_attitude_destroyed_tilt_deg")
                                                     .toDouble(cfg.impact_attitude_destroyed_tilt_deg);
    }

    cfg.lift_coefficient = cfg.cl_max;
    cfg.fixed_wing_lift_slope_per_rad = cfg.cl_alpha;
    cfg.fixed_wing_stall_aoa_deg = cfg.alpha_crit_deg;
    cfg.fixed_wing_deep_stall_min_cl = cfg.cl_deep_stall;
    cfg.load_pre_stall_g = std::max(1.0, finiteOr(cfg.load_pre_stall_g, 1.8));
    cfg.load_stall_g = std::max(cfg.load_pre_stall_g, finiteOr(cfg.load_stall_g, 2.7));
    cfg.load_recover_g = px4_ctbr::clamp(finiteOr(cfg.load_recover_g, 1.55),
                                         1.0,
                                         cfg.load_stall_g);
    cfg.load_stall_margin_g = std::max(1.1, finiteOr(cfg.load_stall_margin_g, 3.0));
    cfg.physics_substep_dt_max = dyn_settings.value("physics_substep_dt_max").toDouble(cfg.physics_substep_dt_max);
    cfg.physics_substep_count_max = dyn_settings.value("physics_substep_count_max")
                                        .toInt(cfg.physics_substep_count_max);
    cfg.high_speed_physics_substep_count_max = dyn_settings.value("high_speed_physics_substep_count_max")
                                                   .toInt(cfg.high_speed_physics_substep_count_max);
    cfg.high_speed_dynamics_dt_max_s = dyn_settings.value("high_speed_dynamics_dt_max_s")
                                           .toDouble(cfg.high_speed_dynamics_dt_max_s);
    cfg.max_runtime_dt = dyn_settings.value("max_runtime_dt").toDouble(cfg.max_runtime_dt);
    cfg.output_attitude_jitter_enabled = dyn_settings.value("output_attitude_jitter_enabled")
                                             .toBool(cfg.output_attitude_jitter_enabled);
    cfg.output_attitude_jitter_roll_deg = dyn_settings.value("output_attitude_jitter_roll_deg")
                                              .toDouble(cfg.output_attitude_jitter_roll_deg);
    cfg.output_attitude_jitter_pitch_deg = dyn_settings.value("output_attitude_jitter_pitch_deg")
                                               .toDouble(cfg.output_attitude_jitter_pitch_deg);
    cfg.output_attitude_jitter_yaw_deg = dyn_settings.value("output_attitude_jitter_yaw_deg")
                                             .toDouble(cfg.output_attitude_jitter_yaw_deg);
    cfg.output_attitude_jitter_frequency_hz = dyn_settings.value("output_attitude_jitter_frequency_hz")
                                                  .toDouble(cfg.output_attitude_jitter_frequency_hz);
    cfg.clamp_input = dyn_settings.value("clamp_input").toBool(cfg.clamp_input);

    return cfg;
}

iagnt_dynamics_px4_ctbr::ControlSettings
iagnt_dynamics_px4_ctbr::controlSettingsFromJson(const QJsonObject& dyn_settings,
                                                 const Px4CtbrConfig& cfg)
{
    ControlSettings settings;
    settings.attitude_hold_thrust_norm = cfg.hover_thrust_norm;

    settings.takeoff_target_alt_m = dyn_settings.value("takeoff_target_alt_m").toDouble(settings.takeoff_target_alt_m);
    settings.takeoff_thrust_norm = dyn_settings.value("takeoff_thrust_norm").toDouble(settings.takeoff_thrust_norm);
    settings.takeoff_min_thrust_norm = dyn_settings.value("takeoff_min_thrust_norm").toDouble(settings.takeoff_min_thrust_norm);
    settings.landing_target_alt_m = dyn_settings.value("landing_target_alt_m").toDouble(settings.landing_target_alt_m);
    settings.landing_thrust_norm = dyn_settings.value("landing_thrust_norm").toDouble(settings.landing_thrust_norm);
    settings.hover_target_alt_m = dyn_settings.value("hover_target_alt_m").toDouble(settings.hover_target_alt_m);
    settings.level_flight_target_alt_m = dyn_settings.value("level_flight_target_alt_m").toDouble(settings.level_flight_target_alt_m);
    settings.level_flight_roll_deg = dyn_settings.value("level_flight_roll_deg").toDouble(settings.level_flight_roll_deg);
    settings.level_flight_pitch_deg = dyn_settings.value("level_flight_pitch_deg").toDouble(settings.level_flight_pitch_deg);
    settings.level_flight_yaw_rate_radps = dyn_settings.value("level_flight_yaw_rate_radps").toDouble(settings.level_flight_yaw_rate_radps);
    settings.level_flight_thrust_norm = dyn_settings.value("level_flight_thrust_norm").toDouble(settings.level_flight_thrust_norm);
    settings.attitude_hold_roll_deg = dyn_settings.value("attitude_hold_roll_deg").toDouble(settings.attitude_hold_roll_deg);
    settings.attitude_hold_pitch_deg = dyn_settings.value("attitude_hold_pitch_deg").toDouble(settings.attitude_hold_pitch_deg);
    settings.attitude_hold_yaw_rate_radps = dyn_settings.value("attitude_hold_yaw_rate_radps").toDouble(settings.attitude_hold_yaw_rate_radps);
    settings.attitude_hold_thrust_norm = dyn_settings.value("attitude_hold_thrust_norm").toDouble(settings.attitude_hold_thrust_norm);
    settings.zero_thrust_glide_disabled = dyn_settings.value("zero_thrust_glide_disabled")
                                              .toBool(settings.zero_thrust_glide_disabled);
    settings.zero_thrust_glide_enabled = dyn_settings.value("zero_thrust_glide_enabled")
                                             .toBool(settings.zero_thrust_glide_enabled);
    settings.zero_thrust_glide_thrust_norm_threshold = dyn_settings.value("zero_thrust_glide_thrust_norm_threshold")
                                                          .toDouble(settings.zero_thrust_glide_thrust_norm_threshold);
    settings.zero_thrust_glide_roll_deg = dyn_settings.value("zero_thrust_glide_roll_deg")
                                              .toDouble(settings.zero_thrust_glide_roll_deg);
    settings.zero_thrust_glide_pitch_deg = dyn_settings.value("zero_thrust_glide_pitch_deg")
                                               .toDouble(settings.zero_thrust_glide_pitch_deg);
    const double legacy_zero_thrust_glide_speed_mps = dyn_settings.value("zero_thrust_stall_glide_speed_mps")
                                                         .toDouble(settings.zero_thrust_recovery_glide_speed_mps);
    const double legacy_zero_thrust_sink_rate_mps = dyn_settings.value("zero_thrust_stall_sink_rate_mps")
                                                     .toDouble(settings.zero_thrust_recovery_glide_sink_rate_mps);
    settings.zero_thrust_recovery_glide_speed_mps = dyn_settings.value("zero_thrust_recovery_glide_speed_mps")
                                                        .toDouble(legacy_zero_thrust_glide_speed_mps);
    settings.zero_thrust_recovery_glide_sink_rate_mps = dyn_settings.value("zero_thrust_recovery_glide_sink_rate_mps")
                                                            .toDouble(legacy_zero_thrust_sink_rate_mps);
    settings.altitude_hold_gain = dyn_settings.value("altitude_hold_gain").toDouble(settings.altitude_hold_gain);
    settings.vertical_speed_damping = dyn_settings.value("vertical_speed_damping").toDouble(settings.vertical_speed_damping);
    settings.attitude_hold_rate_gain = dyn_settings.value("attitude_hold_rate_gain").toDouble(settings.attitude_hold_rate_gain);
    settings.min_control_thrust_norm = dyn_settings.value("min_control_thrust_norm").toDouble(settings.min_control_thrust_norm);
    settings.max_control_thrust_norm = dyn_settings.value("max_control_thrust_norm").toDouble(settings.max_control_thrust_norm);

    settings.min_control_thrust_norm = px4_ctbr::clamp(finiteOr(settings.min_control_thrust_norm, 0.0), 0.0, 1.0);
    settings.max_control_thrust_norm = px4_ctbr::clamp(finiteOr(settings.max_control_thrust_norm, 0.8),
                                                       settings.min_control_thrust_norm,
                                                       1.0);
    settings.takeoff_thrust_norm = px4_ctbr::clamp(finiteOr(settings.takeoff_thrust_norm, 0.58), 0.0, 1.0);
    settings.takeoff_min_thrust_norm = px4_ctbr::clamp(finiteOr(settings.takeoff_min_thrust_norm, 0.52), 0.0, 1.0);
    settings.landing_thrust_norm = px4_ctbr::clamp(finiteOr(settings.landing_thrust_norm, 0.42), 0.0, 1.0);
    settings.level_flight_thrust_norm = px4_ctbr::clamp(finiteOr(settings.level_flight_thrust_norm, 0.52), 0.0, 1.0);
    settings.attitude_hold_thrust_norm = px4_ctbr::clamp(finiteOr(settings.attitude_hold_thrust_norm,
                                                                  cfg.hover_thrust_norm),
                                                         0.0,
                                                         1.0);
    settings.zero_thrust_glide_thrust_norm_threshold = px4_ctbr::clamp(finiteOr(settings.zero_thrust_glide_thrust_norm_threshold,
                                                                                0.001),
                                                                       0.0,
                                                                       kMaxZeroThrustGlideThreshold);
    settings.zero_thrust_glide_roll_deg = px4_ctbr::clamp(finiteOr(settings.zero_thrust_glide_roll_deg, 0.0),
                                                          -45.0,
                                                          45.0);
    settings.zero_thrust_glide_pitch_deg = px4_ctbr::clamp(finiteOr(settings.zero_thrust_glide_pitch_deg, -3.0),
                                                           -45.0,
                                                           45.0);
    settings.zero_thrust_recovery_glide_speed_mps = std::max(0.0,
                                                             finiteOr(settings.zero_thrust_recovery_glide_speed_mps,
                                                                      10.0));
    settings.zero_thrust_recovery_glide_sink_rate_mps = px4_ctbr::clamp(
        finiteOr(settings.zero_thrust_recovery_glide_sink_rate_mps, 1.0),
        0.0,
        5.0);
    settings.altitude_hold_gain = std::max(0.0, finiteOr(settings.altitude_hold_gain, 0.018));
    settings.vertical_speed_damping = std::max(0.0, finiteOr(settings.vertical_speed_damping, 0.035));
    settings.attitude_hold_rate_gain = std::max(0.0, finiteOr(settings.attitude_hold_rate_gain, 1.8));

    return settings;
}

iagnt_dynamics_px4_ctbr::WaypointGuidanceSettings
iagnt_dynamics_px4_ctbr::waypointGuidanceSettingsFromJson(const QJsonObject& dyn_settings)
{
    WaypointGuidanceSettings settings;
    const QJsonObject nested = dyn_settings.value("waypoint_guidance").toObject();

    const auto readBool = [&dyn_settings, &nested](const char* flat_key,
                                                   const char* nested_key,
                                                   bool fallback) {
        return dyn_settings.value(flat_key).toBool(nested.value(nested_key).toBool(fallback));
    };
    const auto readDouble = [&dyn_settings, &nested](const char* flat_key,
                                                     const char* nested_key,
                                                     double fallback) {
        return dyn_settings.value(flat_key).toDouble(nested.value(nested_key).toDouble(fallback));
    };

    settings.enabled = readBool("waypoint_guidance_enabled", "enabled", settings.enabled);
    settings.loop_waypoints = readBool("waypoint_guidance_loop_waypoints",
                                       "loop_waypoints",
                                       settings.loop_waypoints);
    settings.land_at_end = readBool("waypoint_guidance_land_at_end",
                                    "land_at_end",
                                    settings.land_at_end);
    settings.takeoff_alt_m = readDouble("waypoint_guidance_takeoff_alt_m",
                                        "takeoff_alt_m",
                                        settings.takeoff_alt_m);
    settings.acceptance_radius_m = readDouble("waypoint_guidance_acceptance_radius_m",
                                              "acceptance_radius_m",
                                              settings.acceptance_radius_m);
    settings.acceptance_altitude_m = readDouble("waypoint_guidance_acceptance_altitude_m",
                                                "acceptance_altitude_m",
                                                settings.acceptance_altitude_m);
    settings.flythrough_radius_scale = readDouble("waypoint_guidance_flythrough_radius_scale",
                                                  "flythrough_radius_scale",
                                                  settings.flythrough_radius_scale);
    settings.flythrough_away_scale = readDouble("waypoint_guidance_flythrough_away_scale",
                                                "flythrough_away_scale",
                                                settings.flythrough_away_scale);
    settings.flythrough_away_bias_m = readDouble("waypoint_guidance_flythrough_away_bias_m",
                                                 "flythrough_away_bias_m",
                                                 settings.flythrough_away_bias_m);
    settings.landing_approach_dist_m = readDouble("waypoint_guidance_landing_approach_dist_m",
                                                  "landing_approach_dist_m",
                                                  settings.landing_approach_dist_m);
    settings.landing_target_alt_m = readDouble("waypoint_guidance_landing_target_alt_m",
                                               "landing_target_alt_m",
                                               settings.landing_target_alt_m);
    settings.landing_complete_alt_m = readDouble("waypoint_guidance_landing_complete_alt_m",
                                                 "landing_complete_alt_m",
                                                 settings.landing_complete_alt_m);
    settings.orbit_altitude_floor_m = readDouble("waypoint_guidance_orbit_altitude_floor_m",
                                                 "orbit_altitude_floor_m",
                                                 settings.orbit_altitude_floor_m);
    settings.orbit_radius_m = readDouble("waypoint_guidance_orbit_radius_m",
                                         "orbit_radius_m",
                                         settings.orbit_radius_m);
    settings.orbit_min_radius_m = readDouble("waypoint_guidance_orbit_min_radius_m",
                                             "orbit_min_radius_m",
                                             settings.orbit_min_radius_m);
    settings.orbit_max_radius_m = readDouble("waypoint_guidance_orbit_max_radius_m",
                                             "orbit_max_radius_m",
                                             settings.orbit_max_radius_m);
    settings.orbit_capture_enabled = readBool("waypoint_guidance_orbit_capture_enabled",
                                              "orbit_capture_enabled",
                                              settings.orbit_capture_enabled);
    settings.orbit_capture_entry_waypoint_enabled = readBool(
        "waypoint_guidance_orbit_capture_entry_waypoint_enabled",
        "orbit_capture_entry_waypoint_enabled",
        settings.orbit_capture_entry_waypoint_enabled);
    settings.orbit_capture_radius_ratio = readDouble("waypoint_guidance_orbit_capture_radius_ratio",
                                                     "orbit_capture_radius_ratio",
                                                     settings.orbit_capture_radius_ratio);
    settings.orbit_capture_entry_radius_scale = readDouble(
        "waypoint_guidance_orbit_capture_entry_radius_scale",
        "orbit_capture_entry_radius_scale",
        settings.orbit_capture_entry_radius_scale);
    settings.orbit_capture_trigger_radius_scale = readDouble(
        "waypoint_guidance_orbit_capture_trigger_radius_scale",
        "orbit_capture_trigger_radius_scale",
        settings.orbit_capture_trigger_radius_scale);
    settings.orbit_capture_acceptance_m = readDouble(
        "waypoint_guidance_orbit_capture_acceptance_m",
        "orbit_capture_acceptance_m",
        settings.orbit_capture_acceptance_m);
    settings.orbit_capture_radius_tolerance_scale = readDouble(
        "waypoint_guidance_orbit_capture_radius_tolerance_scale",
        "orbit_capture_radius_tolerance_scale",
        settings.orbit_capture_radius_tolerance_scale);
    settings.orbit_capture_heading_acceptance_deg = readDouble(
        "waypoint_guidance_orbit_capture_heading_acceptance_deg",
        "orbit_capture_heading_acceptance_deg",
        settings.orbit_capture_heading_acceptance_deg);
    settings.orbit_entry_ramp_time_s = readDouble("waypoint_guidance_orbit_entry_ramp_time_s",
                                                  "orbit_entry_ramp_time_s",
                                                  settings.orbit_entry_ramp_time_s);
    settings.orbit_tangent_offset_deg = readDouble("waypoint_guidance_orbit_tangent_offset_deg",
                                                   "orbit_tangent_offset_deg",
                                                   settings.orbit_tangent_offset_deg);
    settings.orbit_heading_gain_scale = readDouble("waypoint_guidance_orbit_heading_gain_scale",
                                                   "orbit_heading_gain_scale",
                                                   settings.orbit_heading_gain_scale);
    settings.orbit_radius_bank_deg = readDouble("waypoint_guidance_orbit_radius_bank_deg",
                                                "orbit_radius_bank_deg",
                                                settings.orbit_radius_bank_deg);
    settings.orbit_radius_heading_gain_deg_per_m = readDouble(
        "waypoint_guidance_orbit_radius_heading_gain_deg_per_m",
        "orbit_radius_heading_gain_deg_per_m",
        settings.orbit_radius_heading_gain_deg_per_m);
    settings.orbit_radius_heading_limit_deg = readDouble(
        "waypoint_guidance_orbit_radius_heading_limit_deg",
        "orbit_radius_heading_limit_deg",
        settings.orbit_radius_heading_limit_deg);
    settings.orbit_radial_velocity_lookahead_s = readDouble(
        "waypoint_guidance_orbit_radial_velocity_lookahead_s",
        "orbit_radial_velocity_lookahead_s",
        settings.orbit_radial_velocity_lookahead_s);
    settings.orbit_radius_bank_gain_deg_per_m = readDouble(
        "waypoint_guidance_orbit_radius_bank_gain_deg_per_m",
        "orbit_radius_bank_gain_deg_per_m",
        settings.orbit_radius_bank_gain_deg_per_m);
    settings.orbit_radius_bank_limit_deg = readDouble(
        "waypoint_guidance_orbit_radius_bank_limit_deg",
        "orbit_radius_bank_limit_deg",
        settings.orbit_radius_bank_limit_deg);
    settings.orbit_max_bank_deg = readDouble("waypoint_guidance_orbit_max_bank_deg",
                                             "orbit_max_bank_deg",
                                             settings.orbit_max_bank_deg);
    settings.orbit_pitch_limit_deg = readDouble("waypoint_guidance_orbit_pitch_limit_deg",
                                                "orbit_pitch_limit_deg",
                                                settings.orbit_pitch_limit_deg);
    settings.orbit_yaw_rate_limit_scale = readDouble(
        "waypoint_guidance_orbit_yaw_rate_limit_scale",
        "orbit_yaw_rate_limit_scale",
        settings.orbit_yaw_rate_limit_scale);
    settings.orbit_acquisition_yaw_rate_limit_scale = readDouble(
        "waypoint_guidance_orbit_acquisition_yaw_rate_limit_scale",
        "orbit_acquisition_yaw_rate_limit_scale",
        settings.orbit_acquisition_yaw_rate_limit_scale);
    settings.orbit_yaw_rate_command_scale = readDouble(
        "waypoint_guidance_orbit_yaw_rate_command_scale",
        "orbit_yaw_rate_command_scale",
        settings.orbit_yaw_rate_command_scale);
    settings.orbit_capture_yaw_rate_command_scale = readDouble(
        "waypoint_guidance_orbit_capture_yaw_rate_command_scale",
        "orbit_capture_yaw_rate_command_scale",
        settings.orbit_capture_yaw_rate_command_scale);
    settings.orbit_beta_damping_gain = readDouble(
        "waypoint_guidance_orbit_beta_damping_gain",
        "orbit_beta_damping_gain",
        settings.orbit_beta_damping_gain);
    settings.roll_heading_gain = readDouble("waypoint_guidance_roll_heading_gain",
                                            "roll_heading_gain",
                                            settings.roll_heading_gain);
    settings.max_bank_deg = readDouble("waypoint_guidance_max_bank_deg",
                                       "max_bank_deg",
                                       settings.max_bank_deg);
    settings.pitch_altitude_gain = readDouble("waypoint_guidance_pitch_altitude_gain",
                                              "pitch_altitude_gain",
                                              settings.pitch_altitude_gain);
    settings.max_pitch_deg = readDouble("waypoint_guidance_max_pitch_deg",
                                        "max_pitch_deg",
                                        settings.max_pitch_deg);
    settings.attitude_gain = readDouble("waypoint_guidance_attitude_gain",
                                        "attitude_gain",
                                        settings.attitude_gain);
    settings.yaw_gain = readDouble("waypoint_guidance_yaw_gain",
                                   "yaw_gain",
                                   settings.yaw_gain);
    settings.fixed_wing_coordinated_turn_enabled = readBool(
        "waypoint_guidance_fixed_wing_coordinated_turn_enabled",
        "fixed_wing_coordinated_turn_enabled",
        settings.fixed_wing_coordinated_turn_enabled);
    settings.fixed_wing_coordinated_turn_gain = readDouble(
        "waypoint_guidance_fixed_wing_coordinated_turn_gain",
        "fixed_wing_coordinated_turn_gain",
        settings.fixed_wing_coordinated_turn_gain);
    settings.fixed_wing_coordinated_turn_min_speed_mps = readDouble(
        "waypoint_guidance_fixed_wing_coordinated_turn_min_speed_mps",
        "fixed_wing_coordinated_turn_min_speed_mps",
        settings.fixed_wing_coordinated_turn_min_speed_mps);
    settings.fixed_wing_direct_yaw_rate_enabled = readBool(
        "waypoint_guidance_fixed_wing_direct_yaw_rate_enabled",
        "fixed_wing_direct_yaw_rate_enabled",
        settings.fixed_wing_direct_yaw_rate_enabled);
    settings.fixed_wing_yaw_rate_scale = readDouble("waypoint_guidance_fixed_wing_yaw_rate_scale",
                                                    "fixed_wing_yaw_rate_scale",
                                                    settings.fixed_wing_yaw_rate_scale);
    settings.fixed_wing_min_waypoint_spacing_m = readDouble(
        "waypoint_guidance_fixed_wing_min_waypoint_spacing_m",
        "fixed_wing_min_waypoint_spacing_m",
        settings.fixed_wing_min_waypoint_spacing_m);
    settings.fixed_wing_start_from_first_waypoint = readBool(
        "waypoint_guidance_fixed_wing_start_from_first_waypoint",
        "fixed_wing_start_from_first_waypoint",
        settings.fixed_wing_start_from_first_waypoint);
    settings.fixed_wing_wait_for_waypoints_before_default_speed = readBool(
        "waypoint_guidance_fixed_wing_wait_for_waypoints_before_default_speed",
        "fixed_wing_wait_for_waypoints_before_default_speed",
        settings.fixed_wing_wait_for_waypoints_before_default_speed);
    settings.cruise_airspeed_mps = readDouble("waypoint_guidance_cruise_airspeed_mps",
                                              "cruise_airspeed_mps",
                                              settings.cruise_airspeed_mps);
    settings.cruise_thrust_norm = readDouble("waypoint_guidance_cruise_thrust_norm",
                                             "cruise_thrust_norm",
                                             settings.cruise_thrust_norm);
    settings.speed_thrust_gain = readDouble("waypoint_guidance_speed_thrust_gain",
                                            "speed_thrust_gain",
                                            settings.speed_thrust_gain);
    settings.min_fixed_wing_thrust_norm = readDouble("waypoint_guidance_min_fixed_wing_thrust_norm",
                                                     "min_fixed_wing_thrust_norm",
                                                     settings.min_fixed_wing_thrust_norm);
    settings.min_thrust_norm = readDouble("waypoint_guidance_min_thrust_norm",
                                          "min_thrust_norm",
                                          settings.min_thrust_norm);
    settings.max_thrust_norm = readDouble("waypoint_guidance_max_thrust_norm",
                                          "max_thrust_norm",
                                          settings.max_thrust_norm);
    settings.multicopter_max_speed_mps = readDouble("waypoint_guidance_multicopter_max_speed_mps",
                                                    "multicopter_max_speed_mps",
                                                    settings.multicopter_max_speed_mps);
    settings.multicopter_position_gain = readDouble("waypoint_guidance_multicopter_position_gain",
                                                    "multicopter_position_gain",
                                                    settings.multicopter_position_gain);
    settings.multicopter_velocity_gain = readDouble("waypoint_guidance_multicopter_velocity_gain",
                                                    "multicopter_velocity_gain",
                                                    settings.multicopter_velocity_gain);
    settings.max_roll_rate_radps = readDouble("waypoint_guidance_max_roll_rate_radps",
                                              "max_roll_rate_radps",
                                              settings.max_roll_rate_radps);
    settings.max_pitch_rate_radps = readDouble("waypoint_guidance_max_pitch_rate_radps",
                                               "max_pitch_rate_radps",
                                               settings.max_pitch_rate_radps);
    settings.max_yaw_rate_radps = readDouble("waypoint_guidance_max_yaw_rate_radps",
                                             "max_yaw_rate_radps",
                                             settings.max_yaw_rate_radps);
    settings.rate_limiter_enabled = readBool("waypoint_guidance_rate_limiter_enabled",
                                             "rate_limiter_enabled",
                                             settings.rate_limiter_enabled);
    settings.rate_limiter_thrust_per_s = readDouble("waypoint_guidance_rate_limiter_thrust_per_s",
                                                    "rate_limiter_thrust_per_s",
                                                    settings.rate_limiter_thrust_per_s);
    settings.rate_limiter_rate_radps2 = readDouble("waypoint_guidance_rate_limiter_rate_radps2",
                                                   "rate_limiter_rate_radps2",
                                                   settings.rate_limiter_rate_radps2);
    settings.rate_limiter_dt_max_s = readDouble("waypoint_guidance_rate_limiter_dt_max_s",
                                                "rate_limiter_dt_max_s",
                                                settings.rate_limiter_dt_max_s);
    settings.control_substep_dt_max_s = readDouble("waypoint_guidance_control_substep_dt_max_s",
                                                   "control_substep_dt_max_s",
                                                   settings.control_substep_dt_max_s);
    settings.control_substep_count_max = dyn_settings.value("waypoint_guidance_control_substep_count_max")
                                             .toInt(nested.value("control_substep_count_max")
                                                        .toInt(dyn_settings.value("control_substep_count_max")
                                                                   .toInt(settings.control_substep_count_max)));
    settings.high_speed_control_substep_count_max =
        dyn_settings.value("waypoint_guidance_high_speed_control_substep_count_max")
            .toInt(nested.value("high_speed_control_substep_count_max")
                       .toInt(dyn_settings.value("high_speed_control_substep_count_max")
                                  .toInt(settings.high_speed_control_substep_count_max)));
    settings.sim_speed_multiplier = readDouble("waypoint_guidance_sim_speed_multiplier",
                                               "sim_speed_multiplier",
                                               settings.sim_speed_multiplier);

    settings.takeoff_alt_m = finiteOr(settings.takeoff_alt_m, 80.0);
    settings.acceptance_radius_m = std::max(0.1, finiteOr(settings.acceptance_radius_m, 60.0));
    settings.acceptance_altitude_m = std::max(0.1, finiteOr(settings.acceptance_altitude_m, 15.0));
    settings.flythrough_radius_scale = std::max(1.0, finiteOr(settings.flythrough_radius_scale, 3.0));
    settings.flythrough_away_scale = std::max(1.0, finiteOr(settings.flythrough_away_scale, 1.1));
    settings.flythrough_away_bias_m = std::max(0.0, finiteOr(settings.flythrough_away_bias_m, 5.0));
    settings.landing_approach_dist_m = std::max(1.0, finiteOr(settings.landing_approach_dist_m, 500.0));
    settings.landing_target_alt_m = finiteOr(settings.landing_target_alt_m, 0.5);
    settings.landing_complete_alt_m = std::max(0.0, finiteOr(settings.landing_complete_alt_m, 2.0));
    settings.orbit_altitude_floor_m = finiteOr(settings.orbit_altitude_floor_m, -1.0);
    if (settings.orbit_altitude_floor_m < 0.0) {
        settings.orbit_altitude_floor_m = std::max(0.0, settings.takeoff_alt_m);
    }
    settings.orbit_min_radius_m = std::max(1.0, finiteOr(settings.orbit_min_radius_m, 200.0));
    settings.orbit_max_radius_m = std::max(settings.orbit_min_radius_m,
                                           finiteOr(settings.orbit_max_radius_m, 500.0));
    settings.orbit_radius_m = finiteOr(settings.orbit_radius_m, 0.0);
    if (settings.orbit_radius_m <= 0.0) {
        settings.orbit_radius_m = 0.5 * (settings.orbit_min_radius_m + settings.orbit_max_radius_m);
    }
    settings.orbit_radius_m = px4_ctbr::clamp(settings.orbit_radius_m,
                                              settings.orbit_min_radius_m,
                                              settings.orbit_max_radius_m);
    settings.orbit_capture_radius_ratio = px4_ctbr::clamp(
        finiteOr(settings.orbit_capture_radius_ratio, 1.0),
        0.1,
        1.5);
    settings.orbit_capture_entry_radius_scale = px4_ctbr::clamp(
        finiteOr(settings.orbit_capture_entry_radius_scale, 1.0),
        0.5,
        2.0);
    settings.orbit_capture_trigger_radius_scale = px4_ctbr::clamp(
        finiteOr(settings.orbit_capture_trigger_radius_scale, 1.6),
        1.05,
        5.0);
    settings.orbit_capture_acceptance_m = px4_ctbr::clamp(
        finiteOr(settings.orbit_capture_acceptance_m, 60.0),
        5.0,
        500.0);
    settings.orbit_capture_radius_tolerance_scale = px4_ctbr::clamp(
        finiteOr(settings.orbit_capture_radius_tolerance_scale, 0.25),
        0.0,
        2.0);
    settings.orbit_capture_heading_acceptance_deg = px4_ctbr::clamp(
        finiteOr(settings.orbit_capture_heading_acceptance_deg, 60.0),
        0.0,
        180.0);
    settings.orbit_entry_ramp_time_s = std::max(
        0.0,
        finiteOr(settings.orbit_entry_ramp_time_s, 10.0));
    settings.orbit_tangent_offset_deg = finiteOr(settings.orbit_tangent_offset_deg, 90.0);
    settings.orbit_heading_gain_scale = std::max(0.0, finiteOr(settings.orbit_heading_gain_scale, 0.5));
    settings.orbit_radius_bank_deg = std::max(0.0, finiteOr(settings.orbit_radius_bank_deg, 3.0));
    settings.orbit_radius_heading_gain_deg_per_m = std::max(
        0.0,
        finiteOr(settings.orbit_radius_heading_gain_deg_per_m, 0.08));
    settings.orbit_radius_heading_limit_deg = px4_ctbr::clamp(
        finiteOr(settings.orbit_radius_heading_limit_deg, 45.0),
        0.0,
        89.0);
    settings.orbit_radial_velocity_lookahead_s = px4_ctbr::clamp(
        finiteOr(settings.orbit_radial_velocity_lookahead_s, 6.0),
        0.0,
        20.0);
    settings.orbit_radius_bank_gain_deg_per_m = std::max(
        0.0,
        finiteOr(settings.orbit_radius_bank_gain_deg_per_m, 0.02));
    settings.orbit_radius_bank_limit_deg = std::max(
        0.0,
        finiteOr(settings.orbit_radius_bank_limit_deg, 12.0));
    settings.orbit_max_bank_deg = px4_ctbr::clamp(
        finiteOr(settings.orbit_max_bank_deg, 12.0),
        0.0,
        89.0);
    settings.orbit_pitch_limit_deg = px4_ctbr::clamp(
        finiteOr(settings.orbit_pitch_limit_deg, 6.0),
        0.0,
        89.0);
    settings.orbit_yaw_rate_limit_scale = std::max(
        0.0,
        finiteOr(settings.orbit_yaw_rate_limit_scale, 1.25));
    settings.orbit_acquisition_yaw_rate_limit_scale = std::max(
        settings.orbit_yaw_rate_limit_scale,
        finiteOr(settings.orbit_acquisition_yaw_rate_limit_scale, 3.0));
    settings.orbit_yaw_rate_command_scale = px4_ctbr::clamp(
        finiteOr(settings.orbit_yaw_rate_command_scale, 1.0),
        0.0,
        1.0);
    settings.orbit_capture_yaw_rate_command_scale = px4_ctbr::clamp(
        finiteOr(settings.orbit_capture_yaw_rate_command_scale, 0.25),
        0.0,
        1.0);
    settings.orbit_beta_damping_gain = px4_ctbr::clamp(
        finiteOr(settings.orbit_beta_damping_gain, 0.45),
        0.0,
        4.0);
    settings.roll_heading_gain = std::max(0.0, finiteOr(settings.roll_heading_gain, 0.8));
    settings.max_bank_deg = px4_ctbr::clamp(finiteOr(settings.max_bank_deg, 35.0), 0.0, 89.0);
    settings.pitch_altitude_gain = std::max(0.0, finiteOr(settings.pitch_altitude_gain, 0.3));
    settings.max_pitch_deg = px4_ctbr::clamp(finiteOr(settings.max_pitch_deg, 15.0), 0.0, 89.0);
    settings.attitude_gain = std::max(0.0, finiteOr(settings.attitude_gain, 3.0));
    settings.yaw_gain = std::max(0.0, finiteOr(settings.yaw_gain, 1.5));
    settings.fixed_wing_coordinated_turn_gain = std::max(
        0.0,
        finiteOr(settings.fixed_wing_coordinated_turn_gain, 1.0));
    settings.fixed_wing_coordinated_turn_min_speed_mps = std::max(
        1.0,
        finiteOr(settings.fixed_wing_coordinated_turn_min_speed_mps, 12.0));
    settings.fixed_wing_yaw_rate_scale = std::max(0.0, finiteOr(settings.fixed_wing_yaw_rate_scale, 0.4));
    settings.fixed_wing_min_waypoint_spacing_m = std::max(
        0.0,
        finiteOr(settings.fixed_wing_min_waypoint_spacing_m, 600.0));
    settings.cruise_airspeed_mps = std::max(0.0, finiteOr(settings.cruise_airspeed_mps, 25.0));
    settings.cruise_thrust_norm = px4_ctbr::clamp(finiteOr(settings.cruise_thrust_norm, 0.55), 0.0, 1.0);
    settings.speed_thrust_gain = std::max(0.0, finiteOr(settings.speed_thrust_gain, 0.02));
    settings.min_fixed_wing_thrust_norm = px4_ctbr::clamp(finiteOr(settings.min_fixed_wing_thrust_norm, 0.30),
                                                          0.0,
                                                          1.0);
    settings.min_thrust_norm = px4_ctbr::clamp(finiteOr(settings.min_thrust_norm, 0.15), 0.0, 1.0);
    settings.max_thrust_norm = px4_ctbr::clamp(finiteOr(settings.max_thrust_norm, 0.80),
                                               settings.min_thrust_norm,
                                               1.0);
    settings.multicopter_max_speed_mps = std::max(0.0, finiteOr(settings.multicopter_max_speed_mps, 15.0));
    settings.multicopter_position_gain = std::max(0.0, finiteOr(settings.multicopter_position_gain, 0.45));
    settings.multicopter_velocity_gain = std::max(0.0, finiteOr(settings.multicopter_velocity_gain, 0.35));
    settings.max_roll_rate_radps = std::max(0.0, finiteOr(settings.max_roll_rate_radps, 2.0));
    settings.max_pitch_rate_radps = std::max(0.0, finiteOr(settings.max_pitch_rate_radps, 1.5));
    settings.max_yaw_rate_radps = std::max(0.0, finiteOr(settings.max_yaw_rate_radps, 1.5));
    settings.rate_limiter_thrust_per_s = std::max(0.0, finiteOr(settings.rate_limiter_thrust_per_s, 0.5));
    settings.rate_limiter_rate_radps2 = std::max(0.0, finiteOr(settings.rate_limiter_rate_radps2, 4.0));
    settings.rate_limiter_dt_max_s = std::max(0.001, finiteOr(settings.rate_limiter_dt_max_s, 0.5));
    settings.control_substep_dt_max_s = std::max(0.01,
                                                 finiteOr(settings.control_substep_dt_max_s, 0.2));
    settings.control_substep_count_max = std::max(0, settings.control_substep_count_max);
    settings.high_speed_control_substep_count_max = std::max(0, settings.high_speed_control_substep_count_max);
    settings.sim_speed_multiplier = std::max(0.001, finiteOr(settings.sim_speed_multiplier, 1.0));

    return settings;
}

iagnt_dynamics_px4_ctbr::GroundContactSettings
iagnt_dynamics_px4_ctbr::groundContactSettingsFromJson(const QJsonObject& dyn_settings)
{
    GroundContactSettings settings;
    settings.crash_on_ground_contact = dyn_settings.value("crash_on_ground_contact")
                                           .toBool(settings.crash_on_ground_contact);
    settings.ground_contact_use_elevation_service = dyn_settings.value("ground_contact_use_elevation_service")
                                                        .toBool(settings.ground_contact_use_elevation_service);
    settings.ground_contact_default_elevation_m = finiteOr(dyn_settings.value("ground_contact_default_elevation_m")
                                                               .toDouble(settings.ground_contact_default_elevation_m),
                                                           0.0);
    settings.ground_contact_margin_m = std::max(0.0,
                                                finiteOr(dyn_settings.value("ground_contact_margin_m")
                                                             .toDouble(settings.ground_contact_margin_m),
                                                         0.0));
    settings.ground_contact_elevation_timeout_ms = std::max(0,
                                                            dyn_settings.value("ground_contact_elevation_timeout_ms")
                                                                .toInt(settings.ground_contact_elevation_timeout_ms));
    settings.ground_contact_elevation_query_interval_s = std::max(0.1,
                                                                  finiteOr(dyn_settings.value("ground_contact_elevation_query_interval_s")
                                                                               .toDouble(settings.ground_contact_elevation_query_interval_s),
                                                                           settings.ground_contact_elevation_query_interval_s));
    settings.ground_contact_elevation_batch_resolution = std::clamp(
        dyn_settings.value("ground_contact_elevation_batch_resolution")
            .toInt(settings.ground_contact_elevation_batch_resolution),
        kMinElevationBatchResolution,
        kMaxElevationBatchResolution);
    settings.ground_contact_elevation_preload_margin_deg = kDefaultElevationPreloadMarginDeg;
    settings.ground_contact_elevation_preload_margin_deg = std::max(
        0.0,
        finiteOr(dyn_settings.value("ground_contact_elevation_preload_margin_deg")
                     .toDouble(settings.ground_contact_elevation_preload_margin_deg),
                 settings.ground_contact_elevation_preload_margin_deg));
    settings.ground_contact_crash_down_speed_mps = std::max(0.0,
                                                            finiteOr(dyn_settings.value("ground_contact_crash_down_speed_mps")
                                                                         .toDouble(settings.ground_contact_crash_down_speed_mps),
                                                                     settings.ground_contact_crash_down_speed_mps));
    settings.ground_contact_crash_horizontal_speed_mps = std::max(0.0,
                                                                  finiteOr(dyn_settings.value("ground_contact_crash_horizontal_speed_mps")
                                                                               .toDouble(settings.ground_contact_crash_horizontal_speed_mps),
                                                                           settings.ground_contact_crash_horizontal_speed_mps));
    settings.ground_contact_safe_tilt_deg = px4_ctbr::clamp(finiteOr(dyn_settings.value("ground_contact_safe_tilt_deg")
                                                                         .toDouble(settings.ground_contact_safe_tilt_deg),
                                                                     settings.ground_contact_safe_tilt_deg),
                                                           0.0,
                                                           180.0);
    return settings;
}

iagnt_dynamics_px4_ctbr::WindSettings
iagnt_dynamics_px4_ctbr::windSettingsFromJson(const QJsonObject& dyn_settings)
{
    WindSettings settings;
    settings.wind_enabled = dyn_settings.value("wind_enabled").toBool(settings.wind_enabled);
    settings.wind_use_weather_service = dyn_settings.value("wind_use_weather_service")
                                            .toBool(settings.wind_use_weather_service);
    settings.wind_default_speed_mps = std::max(0.0,
                                               finiteOr(dyn_settings.value("wind_default_speed_mps")
                                                            .toDouble(settings.wind_default_speed_mps),
                                                        settings.wind_default_speed_mps));
    settings.wind_default_direction_deg = px4_ctbr::normalize360(
        finiteOr(dyn_settings.value("wind_default_direction_deg")
                     .toDouble(settings.wind_default_direction_deg),
                 settings.wind_default_direction_deg));
    settings.wind_query_timeout_ms = std::max(0,
                                              dyn_settings.value("wind_query_timeout_ms")
                                                  .toInt(settings.wind_query_timeout_ms));
    settings.wind_query_interval_s = std::max(0.1,
                                              finiteOr(dyn_settings.value("wind_query_interval_s")
                                                           .toDouble(settings.wind_query_interval_s),
                                                       settings.wind_query_interval_s));
    settings.wind_drift_gain = std::max(0.0,
                                        finiteOr(dyn_settings.value("wind_drift_gain")
                                                     .toDouble(settings.wind_drift_gain),
                                                 settings.wind_drift_gain));
    settings.wind_drift_resistance_scale = dyn_settings.value("wind_drift_resistance_scale")
                                               .toBool(settings.wind_drift_resistance_scale);
    settings.wind_loss_of_control_enabled = dyn_settings.value("wind_loss_of_control_enabled")
                                                .toBool(settings.wind_loss_of_control_enabled);
    settings.wind_resistance_mps = std::max(0.0,
                                            finiteOr(dyn_settings.value("wind_resistance_mps")
                                                         .toDouble(settings.wind_resistance_mps),
                                                     settings.wind_resistance_mps));
    settings.fixed_wing_wind_stall_enabled = dyn_settings.value("fixed_wing_wind_stall_enabled")
                                                 .toBool(settings.fixed_wing_wind_stall_enabled);
    settings.fixed_wing_wind_stall_roll_deg = px4_ctbr::clamp(
        finiteOr(dyn_settings.value("fixed_wing_wind_stall_roll_deg")
                     .toDouble(settings.fixed_wing_wind_stall_roll_deg),
                 settings.fixed_wing_wind_stall_roll_deg),
        0.0,
        60.0);
    settings.fixed_wing_wind_stall_pitch_deg = px4_ctbr::clamp(
        finiteOr(dyn_settings.value("fixed_wing_wind_stall_pitch_deg")
                     .toDouble(settings.fixed_wing_wind_stall_pitch_deg),
                 settings.fixed_wing_wind_stall_pitch_deg),
        -45.0,
        15.0);
    settings.fixed_wing_wind_stall_glide_speed_mps = std::max(
        0.0,
        finiteOr(dyn_settings.value("fixed_wing_wind_stall_glide_speed_mps")
                     .toDouble(settings.fixed_wing_wind_stall_glide_speed_mps),
                 settings.fixed_wing_wind_stall_glide_speed_mps));
    settings.fixed_wing_wind_stall_sink_rate_mps = px4_ctbr::clamp(
        finiteOr(dyn_settings.value("fixed_wing_wind_stall_sink_rate_mps")
                     .toDouble(settings.fixed_wing_wind_stall_sink_rate_mps),
                 settings.fixed_wing_wind_stall_sink_rate_mps),
        0.0,
        10.0);
    return settings;
}

bool iagnt_dynamics_px4_ctbr::parseInput(const QJsonObject& pjo,
                                         const Px4CtbrInput& base_input,
                                         Px4CtbrInput& parsed_input)
{
    parsed_input = base_input;
    bool found = false;

    const QJsonArray params = pjo.value("params").toArray();
    if (!params.isEmpty()) {
        if (params.size() > 4) {
            return false;
        }
        Px4CtbrInput vector_input;
        if (params.size() > 0) {
            vector_input.thrust_norm = finiteOr(params.at(0).toDouble(vector_input.thrust_norm),
                                                vector_input.thrust_norm);
        }
        if (params.size() > 1) {
            vector_input.roll_rate_radps = finiteOr(params.at(1).toDouble(vector_input.roll_rate_radps),
                                                    vector_input.roll_rate_radps);
        }
        if (params.size() > 2) {
            vector_input.pitch_rate_radps = finiteOr(params.at(2).toDouble(vector_input.pitch_rate_radps),
                                                     vector_input.pitch_rate_radps);
        }
        if (params.size() > 3) {
            vector_input.yaw_rate_radps = finiteOr(params.at(3).toDouble(vector_input.yaw_rate_radps),
                                                   vector_input.yaw_rate_radps);
        }
        parsed_input = vector_input;
        found = true;
    }

    const QJsonObject object = commandObjectFromParams(pjo);

    double value = 0.0;
    if (readObjectNumber(object, {"thrust", "thrustNorm", "thrust_norm"}, value)) {
        parsed_input.thrust_norm = value;
        found = true;
    }
    if (readObjectNumber(object, {"rollRate", "roll_rate", "requested_roll_rate", "roll"}, value)) {
        parsed_input.roll_rate_radps = value;
        found = true;
    }
    if (readObjectNumber(object, {"pitchRate", "pitch_rate", "requested_pitch_rate", "pitch"}, value)) {
        parsed_input.pitch_rate_radps = value;
        found = true;
    }
    if (readObjectNumber(object, {"yawRate", "yaw_rate", "requested_yaw_rate", "yaw"}, value)) {
        parsed_input.yaw_rate_radps = value;
        found = true;
    }

    return found;
}

bool iagnt_dynamics_px4_ctbr::parseControlCommand(const QJsonObject& pjo,
                                                  const ControlCommand& base_command,
                                                  ControlCommand& parsed_command)
{
    parsed_command = base_command;

    const QJsonArray params = pjo.value("params").toArray();
    if (!params.isEmpty()) {
        if (params.size() > 5) {
            return false;
        }
        if (params.size() > 0) {
            parsed_command.target_alt_m = finiteOr(params.at(0).toDouble(parsed_command.target_alt_m),
                                                   parsed_command.target_alt_m);
        }
        if (params.size() > 1) {
            parsed_command.roll_deg = finiteOr(params.at(1).toDouble(parsed_command.roll_deg),
                                               parsed_command.roll_deg);
        }
        if (params.size() > 2) {
            parsed_command.pitch_deg = finiteOr(params.at(2).toDouble(parsed_command.pitch_deg),
                                                parsed_command.pitch_deg);
        }
        if (params.size() > 3) {
            parsed_command.yaw_rate_radps = finiteOr(params.at(3).toDouble(parsed_command.yaw_rate_radps),
                                                     parsed_command.yaw_rate_radps);
        }
        if (params.size() > 4) {
            parsed_command.thrust_norm = finiteOr(params.at(4).toDouble(parsed_command.thrust_norm),
                                                  parsed_command.thrust_norm);
        }
    }

    const QJsonObject object = commandObjectFromParams(pjo);

    double value = 0.0;
    if (readObjectNumber(object, {"targetAltM", "target_alt_m", "altitude_m", "alt"}, value)) {
        parsed_command.target_alt_m = value;
    }
    if (readObjectNumber(object, {"rollDeg", "roll_deg", "roll"}, value)) {
        parsed_command.roll_deg = value;
    }
    if (readObjectNumber(object, {"pitchDeg", "pitch_deg", "pitch"}, value)) {
        parsed_command.pitch_deg = value;
    }
    if (readObjectNumber(object, {"yawRate", "yaw_rate", "yaw_rate_radps", "yaw"}, value)) {
        parsed_command.yaw_rate_radps = value;
    }
    if (readObjectNumber(object, {"thrust", "thrustNorm", "thrust_norm"}, value)) {
        parsed_command.thrust_norm = value;
    }

    return std::isfinite(parsed_command.target_alt_m)
        && std::isfinite(parsed_command.roll_deg)
        && std::isfinite(parsed_command.pitch_deg)
        && std::isfinite(parsed_command.yaw_rate_radps)
        && std::isfinite(parsed_command.thrust_norm);
}

bool iagnt_dynamics_px4_ctbr::readObjectNumber(const QJsonObject& object,
                                               std::initializer_list<const char*> keys,
                                               double& value)
{
    for (const char* key : keys) {
        if (!object.contains(key)) {
            continue;
        }

        const QJsonValue json_value = object.value(key);
        if (json_value.isDouble()) {
            value = json_value.toDouble();
            return std::isfinite(value);
        }

        if (json_value.isString()) {
            bool ok = false;
            const double parsed = json_value.toString().trimmed().toDouble(&ok);
            if (!ok) {
                return false;
            }
            value = parsed;
            return std::isfinite(value);
        }

        return false;
    }

    return false;
}

QJsonObject iagnt_dynamics_px4_ctbr::commandObjectFromParams(const QJsonObject& pjo)
{
    QJsonObject object = pjo.value("paramsObject").toObject();
    if (object.isEmpty()) {
        object = pjo;
    }

    QJsonValue command_value = object.value("command_json");
    if (command_value.isUndefined()) {
        command_value = object.value("commandJson");
    }
    if (command_value.isObject()) {
        return command_value.toObject();
    }
    if (command_value.isString()) {
        QJsonParseError parse_error {};
        const QJsonDocument doc = QJsonDocument::fromJson(command_value.toString().toUtf8(),
                                                         &parse_error);
        if (parse_error.error == QJsonParseError::NoError && doc.isObject()) {
            return doc.object();
        }
    }

    return object;
}

bool iagnt_dynamics_px4_ctbr::readObjectBool(const QJsonObject& object,
                                             std::initializer_list<const char*> keys,
                                             bool& value)
{
    for (const char* key : keys) {
        if (!object.contains(key)) {
            continue;
        }

        const QJsonValue json_value = object.value(key);
        if (json_value.isBool()) {
            value = json_value.toBool();
            return true;
        }

        if (json_value.isDouble()) {
            value = json_value.toDouble() != 0.0;
            return true;
        }

        if (json_value.isString()) {
            const QString parsed = json_value.toString().trimmed().toLower();
            if (parsed == QStringLiteral("true") || parsed == QStringLiteral("1")) {
                value = true;
                return true;
            }
            if (parsed == QStringLiteral("false") || parsed == QStringLiteral("0")) {
                value = false;
                return true;
            }
        }

        return false;
    }

    return false;
}

QJsonArray iagnt_dynamics_px4_ctbr::flattenWaypointArray(const QJsonArray& waypoint_array)
{
    QJsonArray flattened;
    for (const QJsonValue& value : waypoint_array) {
        const QJsonObject object = value.toObject();
        if (object.isEmpty()) {
            continue;
        }

        const QJsonValue nested_wps = object.value(QStringLiteral("wps"));
        if (nested_wps.isArray()) {
            const QJsonArray nested_array = nested_wps.toArray();
            for (const QJsonValue& nested_value : nested_array) {
                if (nested_value.isObject()) {
                    flattened.append(nested_value);
                }
            }
            continue;
        }

        if (object.contains(QStringLiteral("wpsCore"))) {
            flattened.append(value);
        }
    }

    return flattened;
}

double iagnt_dynamics_px4_ctbr::readWaypointHoldSeconds(const QJsonObject& object)
{
    double hold_s = 0.0;
    if (readObjectNumber(object, {"hold_s", "holdSec", "hold_seconds", "holdSeconds", "hold"}, hold_s)) {
        return std::max(0.0, finiteOr(hold_s, 0.0));
    }

    const QJsonObject extension = object.value("extension").toObject();
    if (!extension.isEmpty()
        && readObjectNumber(extension, {"hold_s", "holdSec", "hold_seconds", "holdSeconds", "hold"}, hold_s)) {
        return std::max(0.0, finiteOr(hold_s, 0.0));
    }

    const QJsonObject params = object.value("params").toObject();
    if (!params.isEmpty()
        && readObjectNumber(params, {"hold_s", "holdSec", "hold_seconds", "holdSeconds", "hold"}, hold_s)) {
        return std::max(0.0, finiteOr(hold_s, 0.0));
    }

    return 0.0;
}

double iagnt_dynamics_px4_ctbr::guidanceWaypointDistanceMeters(
    const WaypointGuidanceWaypoint& from,
    const WaypointGuidanceWaypoint& to)
{
    double north_m = 0.0;
    double east_m = 0.0;
    iagnt::InstagentUtilities::lonlat2xy(to.lon_deg,
                                         to.lat_deg,
                                         from.lon_deg,
                                         from.lat_deg,
                                         north_m,
                                         east_m);
    return std::hypot(north_m, east_m);
}

double iagnt_dynamics_px4_ctbr::finiteOr(double value, double fallback)
{
    return std::isfinite(value) ? value : fallback;
}

px4_ctbr::Vec3 iagnt_dynamics_px4_ctbr::windNedFromSpeedDirection(double speed_mps,
                                                                  double direction_deg)
{
    const double speed = std::max(0.0, finiteOr(speed_mps, 0.0));
    const double direction_rad = px4_ctbr::normalize360(finiteOr(direction_deg, 0.0))
        * px4_ctbr::kDegToRad;
    return {speed * std::cos(direction_rad),
            speed * std::sin(direction_rad),
            0.0};
}

bool iagnt_dynamics_px4_ctbr::readWeatherWind(const QJsonObject& weather, WindSample& sample)
{
    sample = {};
    if (weather.isEmpty()) {
        return false;
    }

    QJsonObject properties = weather.value("properties").toObject();
    if (properties.isEmpty()) {
        properties = weather;
    }

    QJsonObject wind_object = properties.value("wind").toObject();
    if (wind_object.isEmpty()) {
        wind_object = properties.value("windModel").toObject();
    }

    double speed_mps = 0.0;
    double direction_deg = 0.0;
    bool has_speed = readObjectNumber(properties,
                                      {"windSpeed",
                                       "wind_speed",
                                       "wind_speed_mps",
                                       "speed_mps",
                                       "speed"},
                                      speed_mps)
        || (!wind_object.isEmpty()
            && readObjectNumber(wind_object,
                                {"speed_mps", "speed", "windSpeed", "wind_speed"},
                                speed_mps));
    bool has_direction = readObjectNumber(properties,
                                          {"windDirection",
                                           "wind_dir",
                                           "wind_direction_deg",
                                           "direction_deg",
                                           "direction",
                                           "dir"},
                                          direction_deg)
        || (!wind_object.isEmpty()
            && readObjectNumber(wind_object,
                                {"direction_deg",
                                 "direction",
                                 "dir",
                                 "windDirection",
                                 "wind_dir"},
                                direction_deg));

    const QJsonArray weather_model_vars = properties.value("weatherModelVars").toArray();
    for (const QJsonValue& item_value : weather_model_vars) {
        if (!item_value.isObject()) {
            continue;
        }

        const QJsonObject item = item_value.toObject();
        const QString name = item.value("name").toString().trimmed().toLower();
        const bool looks_like_wind_speed = name.isEmpty()
            || name.contains(QStringLiteral("风速"))
            || name.contains(QStringLiteral("wind"))
            || name.contains(QStringLiteral("speed"));
        const bool looks_like_wind_direction = name.contains(QStringLiteral("风向"))
            || name.contains(QStringLiteral("direction"))
            || name.contains(QStringLiteral("dir"));

        double value = 0.0;
        double range = 0.0;
        const bool has_value = readObjectNumber(item, {"value"}, value);
        const bool has_range = readObjectNumber(item, {"range"}, range);

        if (!has_speed && has_value && looks_like_wind_speed) {
            speed_mps = value;
            has_speed = true;
        }
        if (!has_direction && has_range && looks_like_wind_speed) {
            direction_deg = range;
            has_direction = true;
        }
        if (!has_direction && has_value && looks_like_wind_direction) {
            direction_deg = value;
            has_direction = true;
        }
    }

    if (!has_speed) {
        return false;
    }

    sample.valid = true;
    sample.speed_mps = std::max(0.0, finiteOr(speed_mps, 0.0));
    sample.direction_deg = has_direction
        ? px4_ctbr::normalize360(finiteOr(direction_deg, 0.0))
        : 0.0;
    sample.ned_mps = windNedFromSpeedDirection(sample.speed_mps, sample.direction_deg);
    return true;
}

bool iagnt_dynamics_px4_ctbr::readElevation(const QJsonObject& elevation,
                                            double fallback,
                                            double& ground_elevation_m)
{
    const QJsonValue ok_value = elevation.value("ok");
    if (ok_value.isBool() && !ok_value.toBool()) {
        ground_elevation_m = fallback;
        return false;
    }

    QJsonValue elev_value = elevation.value("elev");
    if (!elev_value.isDouble()) {
        elev_value = elevation.value("elev_m");
    }
    if (!elev_value.isDouble()) {
        ground_elevation_m = fallback;
        return false;
    }

    const double parsed_elevation_m = elev_value.toDouble(fallback);
    if (!std::isfinite(parsed_elevation_m)) {
        ground_elevation_m = fallback;
        return false;
    }

    ground_elevation_m = parsed_elevation_m;
    return true;
}

bool iagnt_dynamics_px4_ctbr::parseManualTestOverrides(const QJsonObject& pjo,
                                                       ManualTestOverrides& overrides)
{
    overrides = {};

    const QJsonObject object = commandObjectFromParams(pjo);
    if (object.isEmpty()) {
        return true;
    }

    overrides.label = object.value("test_label").toString(
        object.value("label").toString()).trimmed();

    double value = 0.0;
    if (readObjectNumber(object, {"reset_hgt_m", "resetHgtM", "reset_alt_m", "resetAltM"}, value)) {
        overrides.reset_state = true;
        overrides.has_reset_hgt_m = true;
        overrides.reset_hgt_m = value;
    }
    if (readObjectNumber(object, {"reset_roll_deg", "resetRollDeg"}, value)) {
        overrides.reset_state = true;
        overrides.has_reset_roll_deg = true;
        overrides.reset_roll_deg = value;
    }
    if (readObjectNumber(object, {"reset_pitch_deg", "resetPitchDeg"}, value)) {
        overrides.reset_state = true;
        overrides.has_reset_pitch_deg = true;
        overrides.reset_pitch_deg = value;
    }
    if (readObjectNumber(object, {"reset_yaw_deg", "resetYawDeg", "reset_azimuth_deg", "resetAzimuthDeg"}, value)) {
        overrides.reset_state = true;
        overrides.has_reset_yaw_deg = true;
        overrides.reset_yaw_deg = value;
    }
    if (readObjectNumber(object, {"reset_airspeed_mps", "resetAirspeedMps", "airspeed_mps", "airspeed"}, value)) {
        overrides.reset_velocity = true;
        overrides.reset_airspeed_mps = std::max(0.0, finiteOr(value, 0.0));
    }
    if (readObjectNumber(object,
                         {"reset_vertical_speed_down_mps",
                          "resetVerticalSpeedDownMps",
                          "vertical_speed_down_mps",
                          "verticalSpeedDownMps"},
                         value)) {
        overrides.reset_velocity = true;
        overrides.reset_vertical_speed_down_mps = finiteOr(value, 0.0);
    }

    bool bool_value = false;
    if (readObjectBool(object, {"clear_wind_override", "clearWindOverride"}, bool_value)) {
        overrides.clear_wind_override = bool_value;
    }

    QJsonObject wind_object = object.value("wind").toObject();
    double wind_speed_mps = 0.0;
    double wind_direction_deg = 0.0;
    const bool has_wind_speed = readObjectNumber(object,
                                                 {"wind_speed_mps", "windSpeedMps", "wind_speed", "windSpeed"},
                                                 wind_speed_mps)
        || (!wind_object.isEmpty()
            && readObjectNumber(wind_object,
                                {"speed_mps", "speedMps", "speed", "wind_speed_mps", "windSpeedMps"},
                                wind_speed_mps));
    const bool has_wind_direction = readObjectNumber(object,
                                                     {"wind_direction_deg",
                                                      "windDirectionDeg",
                                                      "wind_dir_deg",
                                                      "windDirDeg"},
                                                     wind_direction_deg)
        || (!wind_object.isEmpty()
            && readObjectNumber(wind_object,
                                {"direction_deg", "directionDeg", "direction", "dir"},
                                wind_direction_deg));
    if (has_wind_speed) {
        overrides.set_wind_override = true;
        overrides.wind_override.valid = true;
        overrides.wind_override.speed_mps = std::max(0.0, finiteOr(wind_speed_mps, 0.0));
        overrides.wind_override.direction_deg = has_wind_direction
            ? px4_ctbr::normalize360(finiteOr(wind_direction_deg, 0.0))
            : 0.0;
        overrides.wind_override.ned_mps = windNedFromSpeedDirection(overrides.wind_override.speed_mps,
                                                                    overrides.wind_override.direction_deg);
    }

    return true;
}

void iagnt_dynamics_px4_ctbr::ensureModelInitialized(double lon,
                                                     double lat,
                                                     double hgt,
                                                     int ref,
                                                     double roll,
                                                     double pitch,
                                                     double azimuth)
{
    if (model_initialized_) {
        return;
    }

    const bool guided_fixed_wing = cfg_.vehicle_type == VehicleType::FixedWing
        && waypoint_guidance_.enabled;
    if (guided_fixed_wing
        && waypoint_guidance_.fixed_wing_start_from_first_waypoint
        && !waypoint_guidance_waypoints_.empty()) {
        const WaypointGuidanceWaypoint& start = waypoint_guidance_waypoints_.front();
        const double current_ground_m = ref == 1
            ? 0.0
            : ground_.ground_contact_default_elevation_m;
        const double start_ground_m = start.ref == 1
            ? 0.0
            : ground_.ground_contact_default_elevation_m;
        const double ground_band_m = std::max(2.0, ground_.ground_contact_margin_m);
        const bool current_is_ground_start = hgt <= current_ground_m + ground_band_m;
        const bool route_starts_airborne = start.alt_m > start_ground_m + ground_band_m;
        if (current_is_ground_start && route_starts_airborne) {
            lon = start.lon_deg;
            lat = start.lat_deg;
            hgt = start.alt_m;
            ref = start.ref;
            roll = 0.0;
            pitch = 0.0;
            azimuth = initialWaypointGuidanceAzimuth(azimuth);
        }
    }

    model_.resetFromLla(lon, lat, hgt, ref, roll, pitch, azimuth);
    double initial_speed_mps = 0.0;
    if (this->agent()) {
        initial_speed_mps = std::max(0.0, finiteOr(this->agent()->speed(), 0.0));
        if (initial_speed_mps <= 0.0) {
            initial_speed_mps = std::max(0.0, finiteOr(this->agent()->speed_last_nonzero(), 0.0));
        }
    }
    const bool wait_for_guidance_waypoints = guided_fixed_wing
        && waypoint_guidance_.fixed_wing_wait_for_waypoints_before_default_speed
        && waypoint_guidance_waypoints_.empty();
    if (cfg_.vehicle_type == VehicleType::FixedWing
        && initial_speed_mps <= 0.0
        && !wait_for_guidance_waypoints) {
        initial_speed_mps = cfg_.fixed_wing_default_initial_speed_mps;
    }
    if (initial_speed_mps > 0.0) {
        const double yaw_rad = azimuth * px4_ctbr::kDegToRad;
        model_.setVelocityNedMps({
            initial_speed_mps * std::cos(yaw_rad),
            initial_speed_mps * std::sin(yaw_rad),
            0.0
        });
    }
    model_initialized_ = true;
    writeCurrentFromModel();
    capturePrevFromCurrent();
}

void iagnt_dynamics_px4_ctbr::resetWaypointGuidanceRuntime()
{
    waypoint_guidance_runtime_ = {};
    waypoint_guidance_runtime_.closest_wp_dist_m = std::numeric_limits<double>::infinity();
}

void iagnt_dynamics_px4_ctbr::setWaypointGuidancePhase(WaypointGuidancePhase phase)
{
    if (waypoint_guidance_runtime_.phase == phase) {
        return;
    }

    waypoint_guidance_runtime_.phase = phase;
    waypoint_guidance_runtime_.phase_elapsed_s = 0.0;
}

void iagnt_dynamics_px4_ctbr::filterWaypointGuidanceWaypointsForVehicle()
{
    if (cfg_.vehicle_type != VehicleType::FixedWing
        || waypoint_guidance_.fixed_wing_min_waypoint_spacing_m <= 0.0
        || waypoint_guidance_waypoints_.size() <= 2U) {
        return;
    }

    const double min_spacing_m = waypoint_guidance_.fixed_wing_min_waypoint_spacing_m;
    std::vector<WaypointGuidanceWaypoint> filtered;
    filtered.reserve(waypoint_guidance_waypoints_.size());
    filtered.push_back(waypoint_guidance_waypoints_.front());

    for (size_t i = 1; i + 1 < waypoint_guidance_waypoints_.size(); ++i) {
        const WaypointGuidanceWaypoint& candidate = waypoint_guidance_waypoints_[i];
        if (guidanceWaypointDistanceMeters(filtered.back(), candidate) >= min_spacing_m) {
            filtered.push_back(candidate);
        }
    }

    const WaypointGuidanceWaypoint& last = waypoint_guidance_waypoints_.back();
    if (guidanceWaypointDistanceMeters(filtered.back(), last) >= min_spacing_m * 0.5
        || filtered.size() == 1U) {
        filtered.push_back(last);
    } else {
        filtered.back() = last;
    }

    waypoint_guidance_waypoints_ = std::move(filtered);
}

bool iagnt_dynamics_px4_ctbr::waypointGuidanceAvailable() const
{
    return waypoint_guidance_.enabled
        && !waypoint_guidance_suppressed_
        && !waypoint_guidance_waypoints_.empty()
        && current_mode_ != ManualPx4Ctbr
        && current_mode_ != WindLossOfControl
        && !crashed_
        && !wind_lost_control_;
}

double iagnt_dynamics_px4_ctbr::initialWaypointGuidanceAzimuth(double fallback_deg) const
{
    if (cfg_.vehicle_type != VehicleType::FixedWing
        || waypoint_guidance_waypoints_.size() < 2U) {
        return px4_ctbr::normalize360(fallback_deg);
    }

    const WaypointGuidanceWaypoint& first = waypoint_guidance_waypoints_[0];
    const WaypointGuidanceWaypoint& second = waypoint_guidance_waypoints_[1];
    double north_m = 0.0;
    double east_m = 0.0;
    iagnt::InstagentUtilities::lonlat2xy(second.lon_deg,
                                         second.lat_deg,
                                         first.lon_deg,
                                         first.lat_deg,
                                         north_m,
                                         east_m);
    if (std::hypot(north_m, east_m) <= 1.0) {
        return px4_ctbr::normalize360(fallback_deg);
    }

    return px4_ctbr::normalize360(std::atan2(east_m, north_m) * px4_ctbr::kRadToDeg);
}

bool iagnt_dynamics_px4_ctbr::updateWaypointGuidanceInput(double dt_s, bool advance_state)
{
    if (!waypointGuidanceAvailable()) {
        return false;
    }

    const double dt = std::max(0.0, finiteOr(dt_s, 0.0));
    if (advance_state) {
        advanceWaypointGuidancePhase(dt);
    }

    if (waypoint_guidance_runtime_.phase == WaypointGuidancePhase::Complete) {
        current_input_ = {};
        if (advance_state) {
            waypoint_guidance_runtime_.previous_input = current_input_;
            waypoint_guidance_runtime_.has_previous_input = true;
        }
        return true;
    }

    const WaypointGuidanceWaypoint target = activeGuidanceTarget();
    const bool orbit = waypoint_guidance_runtime_.phase == WaypointGuidancePhase::Orbiting;
    const Px4CtbrInput requested_input = guidanceInputForTarget(target, orbit);
    current_input_ = rateLimitedGuidanceInput(requested_input, dt, advance_state);
    return true;
}

void iagnt_dynamics_px4_ctbr::advanceWaypointGuidancePhase(double dt_s)
{
    if (waypoint_guidance_waypoints_.empty()) {
        setWaypointGuidancePhase(WaypointGuidancePhase::Complete);
        return;
    }

    waypoint_guidance_runtime_.phase_elapsed_s += std::max(0.0, finiteOr(dt_s, 0.0));

    double lon = 0.0;
    double lat = 0.0;
    double hgt = 0.0;
    int ref = 0;
    double roll = 0.0;
    double pitch = 0.0;
    double azimuth = 0.0;
    model_.toOutput(lon, lat, hgt, ref, roll, pitch, azimuth);
    Q_UNUSED(ref);
    Q_UNUSED(roll);
    Q_UNUSED(pitch);
    Q_UNUSED(azimuth);

    if (waypoint_guidance_runtime_.phase == WaypointGuidancePhase::Idle) {
        setWaypointGuidancePhase(WaypointGuidancePhase::TakingOff);
        waypoint_guidance_runtime_.closest_wp_dist_m = std::numeric_limits<double>::infinity();
    }

    if (waypoint_guidance_runtime_.phase == WaypointGuidancePhase::TakingOff) {
        if (hgt >= waypoint_guidance_.takeoff_alt_m - waypoint_guidance_.acceptance_altitude_m) {
            setWaypointGuidancePhase(WaypointGuidancePhase::EnRoute);
            waypoint_guidance_runtime_.closest_wp_dist_m = std::numeric_limits<double>::infinity();
        }
        return;
    }

    if (waypoint_guidance_runtime_.phase == WaypointGuidancePhase::Holding) {
        waypoint_guidance_runtime_.hold_elapsed_s += std::max(0.0, dt_s);
        const int index = waypoint_guidance_runtime_.waypoint_index;
        const double hold_s = index >= 0
            && index < static_cast<int>(waypoint_guidance_waypoints_.size())
            ? waypoint_guidance_waypoints_[static_cast<size_t>(index)].hold_s
            : 0.0;
        if (waypoint_guidance_runtime_.hold_elapsed_s >= hold_s) {
            advanceWaypointGuidanceRoute();
        }
        return;
    }

    if (waypoint_guidance_runtime_.phase == WaypointGuidancePhase::EnRoute) {
        const int index = waypoint_guidance_runtime_.waypoint_index;
        if (index < 0 || index >= static_cast<int>(waypoint_guidance_waypoints_.size())) {
            setWaypointGuidancePhase(WaypointGuidancePhase::Complete);
            return;
        }

        const WaypointGuidanceWaypoint& target = waypoint_guidance_waypoints_[static_cast<size_t>(index)];
        const double distance_m = iagnt::InstagentUtilities::lonlat_distance(lon,
                                                                            lat,
                                                                            target.lon_deg,
                                                                            target.lat_deg);
        const bool terminal_orbit_target = cfg_.vehicle_type == VehicleType::FixedWing
            && waypoint_guidance_.orbit_capture_enabled
            && !waypoint_guidance_.loop_waypoints
            && !waypoint_guidance_.land_at_end
            && target.hold_s <= 0.0
            && waypoint_guidance_.orbit_radius_m > 0.0
            && index == static_cast<int>(waypoint_guidance_waypoints_.size()) - 1;
        if (terminal_orbit_target) {
            const double trigger_radius_m = waypoint_guidance_.orbit_capture_entry_waypoint_enabled
                ? std::max(waypoint_guidance_.acceptance_radius_m,
                           waypoint_guidance_.orbit_radius_m
                               * waypoint_guidance_.orbit_capture_trigger_radius_scale)
                : std::max(waypoint_guidance_.acceptance_radius_m,
                           waypoint_guidance_.orbit_capture_acceptance_m);
            if (distance_m <= trigger_radius_m) {
                advanceWaypointGuidanceRoute();
                return;
            }
        }

        const bool reached = currentGuidanceWaypointReached(distance_m, target)
            || currentGuidanceWaypointFlyThroughReached(distance_m);
        if (!reached) {
            return;
        }

        if (target.hold_s > 0.0) {
            setWaypointGuidancePhase(WaypointGuidancePhase::Holding);
            waypoint_guidance_runtime_.hold_elapsed_s = 0.0;
            return;
        }

        advanceWaypointGuidanceRoute();
        return;
    }

    if (waypoint_guidance_runtime_.phase == WaypointGuidancePhase::OrbitCapture) {
        if (!waypoint_guidance_runtime_.terminal_orbit_entry_valid
            || waypoint_guidance_waypoints_.empty()) {
            setWaypointGuidancePhase(WaypointGuidancePhase::Orbiting);
            return;
        }

        const WaypointGuidanceWaypoint& center = waypoint_guidance_waypoints_.back();
        const double center_distance_m = iagnt::InstagentUtilities::lonlat_distance(lon,
                                                                                   lat,
                                                                                   center.lon_deg,
                                                                                   center.lat_deg);
        const double entry_distance_m = iagnt::InstagentUtilities::lonlat_distance(
            lon,
            lat,
            waypoint_guidance_runtime_.terminal_orbit_entry_lon_deg,
            waypoint_guidance_runtime_.terminal_orbit_entry_lat_deg);
        waypoint_guidance_runtime_.closest_wp_dist_m = std::min(
            waypoint_guidance_runtime_.closest_wp_dist_m,
            entry_distance_m);
        const double capture_acceptance_m = std::max(
            waypoint_guidance_.orbit_capture_acceptance_m,
            waypoint_guidance_.orbit_radius_m * 0.05);
        const double capture_radius_m = waypoint_guidance_.orbit_radius_m
            * waypoint_guidance_.orbit_capture_radius_ratio;
        const double capture_radius_tolerance_m = std::max(
            capture_acceptance_m,
            waypoint_guidance_.orbit_radius_m
                * waypoint_guidance_.orbit_capture_radius_tolerance_scale);
        const double direct_entry_radius_tolerance_m =
            waypoint_guidance_.orbit_capture_entry_waypoint_enabled
            ? capture_radius_tolerance_m
            : std::min(capture_radius_tolerance_m,
                       std::max(capture_acceptance_m,
                                waypoint_guidance_.orbit_radius_m * 0.10));
        const bool near_capture_radius =
            center_distance_m >= capture_radius_m - direct_entry_radius_tolerance_m
            && center_distance_m <= capture_radius_m + direct_entry_radius_tolerance_m;

        double center_north_m = 0.0;
        double center_east_m = 0.0;
        iagnt::InstagentUtilities::lonlat2xy(center.lon_deg,
                                             center.lat_deg,
                                             lon,
                                             lat,
                                             center_north_m,
                                             center_east_m);
        const double bearing_to_center_deg = center_distance_m > 1e-6
            ? px4_ctbr::normalize360(std::atan2(center_east_m, center_north_m)
                                     * px4_ctbr::kRadToDeg)
            : azimuth;
        const double orbit_direction = waypoint_guidance_.orbit_tangent_offset_deg < 0.0
            ? -1.0
            : 1.0;
        const double tangent_offset_deg = px4_ctbr::clamp(
            std::fabs(waypoint_guidance_.orbit_tangent_offset_deg),
            1.0,
            179.0);
        const double orbit_tangent_heading_deg = px4_ctbr::normalize360(
            bearing_to_center_deg + orbit_direction * tangent_offset_deg);
        const bool heading_ready =
            std::fabs(shortestAngleDiffDeg(orbit_tangent_heading_deg, azimuth))
            <= waypoint_guidance_.orbit_capture_heading_acceptance_deg;
        const bool reached_entry = entry_distance_m <= capture_acceptance_m;
        const bool passed_entry = currentGuidanceWaypointFlyThroughReached(entry_distance_m);
        if ((reached_entry || passed_entry)
            && near_capture_radius
            && (heading_ready || passed_entry)) {
            setWaypointGuidancePhase(WaypointGuidancePhase::Orbiting);
            waypoint_guidance_runtime_.closest_wp_dist_m = std::numeric_limits<double>::infinity();
        }
        return;
    }

    if (waypoint_guidance_runtime_.phase == WaypointGuidancePhase::Landing) {
        if (hgt <= waypoint_guidance_.landing_complete_alt_m) {
            setWaypointGuidancePhase(WaypointGuidancePhase::Complete);
            waypoint_guidance_suppressed_ = true;
            current_mode_ = Idle;
        }
    }
}

void iagnt_dynamics_px4_ctbr::advanceWaypointGuidanceRoute()
{
    waypoint_guidance_runtime_.hold_elapsed_s = 0.0;
    waypoint_guidance_runtime_.closest_wp_dist_m = std::numeric_limits<double>::infinity();

    const int next_index = waypoint_guidance_runtime_.waypoint_index + 1;
    if (next_index < static_cast<int>(waypoint_guidance_waypoints_.size())) {
        waypoint_guidance_runtime_.waypoint_index = next_index;
        setWaypointGuidancePhase(WaypointGuidancePhase::EnRoute);
        waypoint_guidance_runtime_.terminal_orbit_alt_m = -1.0;
        waypoint_guidance_runtime_.terminal_orbit_entry_valid = false;
        return;
    }

    if (waypoint_guidance_.loop_waypoints) {
        waypoint_guidance_runtime_.waypoint_index = 0;
        setWaypointGuidancePhase(WaypointGuidancePhase::EnRoute);
        waypoint_guidance_runtime_.terminal_orbit_alt_m = -1.0;
        waypoint_guidance_runtime_.terminal_orbit_entry_valid = false;
        return;
    }

    if (waypoint_guidance_.land_at_end) {
        setWaypointGuidancePhase(WaypointGuidancePhase::Landing);
        waypoint_guidance_runtime_.terminal_orbit_alt_m = -1.0;
        waypoint_guidance_runtime_.terminal_orbit_entry_valid = false;
        return;
    }

    double lon = current_lon_;
    double lat = current_lat_;
    double hgt = current_hgt_;
    int ref = current_ref_;
    double roll = current_roll_;
    double pitch = current_pitch_;
    double azimuth = current_azimuth_;
    if (model_initialized_) {
        model_.toOutput(lon, lat, hgt, ref, roll, pitch, azimuth);
    }
    Q_UNUSED(lon);
    Q_UNUSED(lat);
    Q_UNUSED(ref);
    Q_UNUSED(roll);
    Q_UNUSED(pitch);
    Q_UNUSED(azimuth);

    const WaypointGuidanceWaypoint& terminal = waypoint_guidance_waypoints_.back();
    waypoint_guidance_runtime_.terminal_orbit_alt_m = safeTerminalOrbitAltitude(terminal.alt_m, hgt);
    waypoint_guidance_runtime_.terminal_orbit_entry_valid = false;
    if (waypoint_guidance_.orbit_capture_enabled
        && cfg_.vehicle_type == VehicleType::FixedWing) {
        double north_m = 0.0;
        double east_m = 0.0;
        iagnt::InstagentUtilities::lonlat2xy(lon,
                                             lat,
                                             terminal.lon_deg,
                                             terminal.lat_deg,
                                             north_m,
                                             east_m);
        const double center_distance_m = std::hypot(north_m, east_m);
        const double orbit_direction = waypoint_guidance_.orbit_tangent_offset_deg < 0.0
            ? -1.0
            : 1.0;
        const double entry_radius_m = waypoint_guidance_.orbit_radius_m
            * waypoint_guidance_.orbit_capture_entry_radius_scale;
        double entry_north_m = 0.0;
        double entry_east_m = 0.0;
        if (center_distance_m > entry_radius_m + 1.0) {
            const double inv_distance = 1.0 / center_distance_m;
            const double unit_north = north_m * inv_distance;
            const double unit_east = east_m * inv_distance;
            const double base = entry_radius_m * entry_radius_m * inv_distance;
            const double side = entry_radius_m
                * std::sqrt(std::max(0.0,
                                     center_distance_m * center_distance_m
                                         - entry_radius_m * entry_radius_m))
                * inv_distance;
            const double perp_north = -unit_east;
            const double perp_east = unit_north;
            const double tangent_offset_deg = px4_ctbr::clamp(
                std::fabs(waypoint_guidance_.orbit_tangent_offset_deg),
                1.0,
                179.0);

            auto candidate_error = [&](double candidate_north, double candidate_east) {
                const double path_bearing_deg = px4_ctbr::normalize360(
                    std::atan2(candidate_east - east_m, candidate_north - north_m)
                    * px4_ctbr::kRadToDeg);
                const double bearing_to_center_deg = px4_ctbr::normalize360(
                    std::atan2(-candidate_east, -candidate_north) * px4_ctbr::kRadToDeg);
                const double orbit_heading_deg = px4_ctbr::normalize360(
                    bearing_to_center_deg + orbit_direction * tangent_offset_deg);
                return std::fabs(shortestAngleDiffDeg(path_bearing_deg, orbit_heading_deg));
            };

            const double candidate_a_north = base * unit_north + side * perp_north;
            const double candidate_a_east = base * unit_east + side * perp_east;
            const double candidate_b_north = base * unit_north - side * perp_north;
            const double candidate_b_east = base * unit_east - side * perp_east;
            if (candidate_error(candidate_a_north, candidate_a_east)
                <= candidate_error(candidate_b_north, candidate_b_east)) {
                entry_north_m = candidate_a_north;
                entry_east_m = candidate_a_east;
            } else {
                entry_north_m = candidate_b_north;
                entry_east_m = candidate_b_east;
            }
        } else {
            const double heading_rad = px4_ctbr::normalize360(azimuth) * px4_ctbr::kDegToRad;
            const double heading_north = std::cos(heading_rad);
            const double heading_east = std::sin(heading_rad);
            const double along = north_m * heading_north + east_m * heading_east;
            const double inside_term = along * along
                - (north_m * north_m + east_m * east_m - entry_radius_m * entry_radius_m);
            const double distance_ahead_m = std::max(
                0.0,
                -along + std::sqrt(std::max(0.0, inside_term)));
            entry_north_m = north_m + distance_ahead_m * heading_north;
            entry_east_m = east_m + distance_ahead_m * heading_east;
        }

        iagnt::InstagentUtilities::xy2lonlat(
            entry_north_m,
            entry_east_m,
            terminal.lon_deg,
            terminal.lat_deg,
            waypoint_guidance_runtime_.terminal_orbit_entry_lon_deg,
            waypoint_guidance_runtime_.terminal_orbit_entry_lat_deg);
        waypoint_guidance_runtime_.terminal_orbit_entry_valid = true;
        setWaypointGuidancePhase(WaypointGuidancePhase::OrbitCapture);
        return;
    }

    setWaypointGuidancePhase(WaypointGuidancePhase::Orbiting);
}

iagnt_dynamics_px4_ctbr::WaypointGuidanceWaypoint
iagnt_dynamics_px4_ctbr::activeGuidanceTarget() const
{
    double lon = current_lon_;
    double lat = current_lat_;
    double hgt = current_hgt_;
    int ref = current_ref_;
    double roll = current_roll_;
    double pitch = current_pitch_;
    double azimuth = current_azimuth_;
    if (model_initialized_) {
        model_.toOutput(lon, lat, hgt, ref, roll, pitch, azimuth);
    }
    Q_UNUSED(roll);
    Q_UNUSED(pitch);
    Q_UNUSED(azimuth);

    if (waypoint_guidance_runtime_.phase == WaypointGuidancePhase::Idle
        || waypoint_guidance_runtime_.phase == WaypointGuidancePhase::TakingOff) {
        return {lon, lat, waypoint_guidance_.takeoff_alt_m, ref, 0.0};
    }

    if (waypoint_guidance_runtime_.phase == WaypointGuidancePhase::Landing) {
        return landingGuidanceTarget();
    }

    if (waypoint_guidance_runtime_.phase == WaypointGuidancePhase::OrbitCapture
        && waypoint_guidance_runtime_.terminal_orbit_entry_valid
        && !waypoint_guidance_waypoints_.empty()) {
        const WaypointGuidanceWaypoint& terminal = waypoint_guidance_waypoints_.back();
        return {waypoint_guidance_runtime_.terminal_orbit_entry_lon_deg,
                waypoint_guidance_runtime_.terminal_orbit_entry_lat_deg,
                waypoint_guidance_runtime_.terminal_orbit_alt_m >= 0.0
                    ? waypoint_guidance_runtime_.terminal_orbit_alt_m
                    : safeTerminalOrbitAltitude(terminal.alt_m, hgt),
                terminal.ref,
                0.0};
    }

    const int index = waypoint_guidance_runtime_.phase == WaypointGuidancePhase::Orbiting
        ? static_cast<int>(waypoint_guidance_waypoints_.size()) - 1
        : waypoint_guidance_runtime_.waypoint_index;
    if (index >= 0 && index < static_cast<int>(waypoint_guidance_waypoints_.size())) {
        WaypointGuidanceWaypoint target = waypoint_guidance_waypoints_[static_cast<size_t>(index)];
        if (waypoint_guidance_runtime_.phase == WaypointGuidancePhase::Orbiting) {
            target.alt_m = waypoint_guidance_runtime_.terminal_orbit_alt_m >= 0.0
                ? waypoint_guidance_runtime_.terminal_orbit_alt_m
                : safeTerminalOrbitAltitude(target.alt_m, hgt);
        }
        return target;
    }

    return {lon, lat, current_hgt_, ref, 0.0};
}

double iagnt_dynamics_px4_ctbr::safeTerminalOrbitAltitude(double waypoint_alt_m,
                                                          double current_alt_m) const
{
    const double floor_alt_m = std::max(
        0.0,
        finiteOr(waypoint_guidance_.orbit_altitude_floor_m,
                 waypoint_guidance_.takeoff_alt_m));
    const double waypoint_alt = finiteOr(waypoint_alt_m, current_alt_m);
    const double current_alt = finiteOr(current_alt_m, waypoint_alt);
    if (waypoint_alt < floor_alt_m) {
        return std::max(current_alt, floor_alt_m);
    }

    return waypoint_alt;
}

iagnt_dynamics_px4_ctbr::WaypointGuidanceWaypoint
iagnt_dynamics_px4_ctbr::landingGuidanceTarget() const
{
    double lon = current_lon_;
    double lat = current_lat_;
    double hgt = current_hgt_;
    int ref = current_ref_;
    double roll = current_roll_;
    double pitch = current_pitch_;
    double azimuth = current_azimuth_;
    if (model_initialized_) {
        model_.toOutput(lon, lat, hgt, ref, roll, pitch, azimuth);
    }
    Q_UNUSED(hgt);
    Q_UNUSED(roll);
    Q_UNUSED(pitch);

    WaypointGuidanceWaypoint target;
    target.ref = ref;
    target.alt_m = waypoint_guidance_.landing_target_alt_m;
    iagnt::InstagentUtilities::translate_lon_lat(lon,
                                                 lat,
                                                 waypoint_guidance_.landing_approach_dist_m,
                                                 azimuth,
                                                 target.lon_deg,
                                                 target.lat_deg);
    return target;
}

bool iagnt_dynamics_px4_ctbr::currentGuidanceWaypointReached(
    double distance_m,
    const WaypointGuidanceWaypoint& target) const
{
    double lon = 0.0;
    double lat = 0.0;
    double hgt = 0.0;
    int ref = 0;
    double roll = 0.0;
    double pitch = 0.0;
    double azimuth = 0.0;
    model_.toOutput(lon, lat, hgt, ref, roll, pitch, azimuth);
    Q_UNUSED(lon);
    Q_UNUSED(lat);
    Q_UNUSED(ref);
    Q_UNUSED(roll);
    Q_UNUSED(pitch);
    Q_UNUSED(azimuth);

    return distance_m < waypoint_guidance_.acceptance_radius_m
        && std::fabs(target.alt_m - hgt) < waypoint_guidance_.acceptance_altitude_m;
}

bool iagnt_dynamics_px4_ctbr::currentGuidanceWaypointFlyThroughReached(double distance_m)
{
    if (cfg_.vehicle_type != VehicleType::FixedWing) {
        return false;
    }

    if (distance_m < waypoint_guidance_runtime_.closest_wp_dist_m) {
        waypoint_guidance_runtime_.closest_wp_dist_m = distance_m;
        return false;
    }

    const double closest = waypoint_guidance_runtime_.closest_wp_dist_m;
    if (!std::isfinite(closest)) {
        return false;
    }

    return closest < waypoint_guidance_.acceptance_radius_m * waypoint_guidance_.flythrough_radius_scale
        && distance_m > closest * waypoint_guidance_.flythrough_away_scale
            + waypoint_guidance_.flythrough_away_bias_m;
}

Px4CtbrInput iagnt_dynamics_px4_ctbr::guidanceInputForTarget(
    const WaypointGuidanceWaypoint& target,
    bool orbit) const
{
    return cfg_.vehicle_type == VehicleType::FixedWing
        ? fixedWingGuidanceInput(target, orbit)
        : multicopterGuidanceInput(target);
}

Px4CtbrInput iagnt_dynamics_px4_ctbr::fixedWingGuidanceInput(
    const WaypointGuidanceWaypoint& target,
    bool orbit) const
{
    double lon = 0.0;
    double lat = 0.0;
    double hgt = 0.0;
    int ref = 0;
    double roll = 0.0;
    double pitch = 0.0;
    double azimuth = 0.0;
    model_.toOutput(lon, lat, hgt, ref, roll, pitch, azimuth);
    Q_UNUSED(ref);
    const bool orbit_capture = waypoint_guidance_runtime_.phase == WaypointGuidancePhase::OrbitCapture;
    const bool orbit_limited_phase = orbit || orbit_capture;

    double north_m = 0.0;
    double east_m = 0.0;
    iagnt::InstagentUtilities::lonlat2xy(target.lon_deg,
                                         target.lat_deg,
                                         lon,
                                         lat,
                                         north_m,
                                         east_m);
    const double distance_m = std::hypot(north_m, east_m);
    const double bearing_deg = distance_m > 1e-6
        ? px4_ctbr::normalize360(std::atan2(east_m, north_m) * px4_ctbr::kRadToDeg)
        : azimuth;
    double radius_error_m = 0.0;
    double radius_control_error_m = 0.0;
    double orbit_direction = 1.0;
    double orbit_ramp = 1.0;
    double orbit_feedforward_bank_deg = 0.0;
    double orbit_radius_bank_correction_deg = 0.0;
    double orbit_inward_bank_sign = 0.0;
    double orbit_yaw_sign = 0.0;
    double orbit_nominal_yaw_rate_radps = 0.0;
    double orbit_heading_yaw_correction_radps = 0.0;
    double orbit_yaw_rate_limit_radps = std::numeric_limits<double>::infinity();
    double orbit_active_yaw_rate_limit_scale = waypoint_guidance_.orbit_yaw_rate_limit_scale;
    const double turn_speed_mps = std::max(waypoint_guidance_.fixed_wing_coordinated_turn_min_speed_mps,
                                          model_.speedMps());
    const double target_radius_m = std::max(1.0, waypoint_guidance_.orbit_radius_m);
    if (orbit_limited_phase) {
        orbit_yaw_rate_limit_radps = turn_speed_mps
            / target_radius_m
            * orbit_active_yaw_rate_limit_scale;
    }
    double target_heading_deg = bearing_deg;
    if (orbit) {
        orbit_direction = waypoint_guidance_.orbit_tangent_offset_deg < 0.0 ? -1.0 : 1.0;
        if (waypoint_guidance_.orbit_capture_entry_waypoint_enabled
            && waypoint_guidance_.orbit_entry_ramp_time_s > 0.0) {
            orbit_ramp = px4_ctbr::clamp(waypoint_guidance_runtime_.phase_elapsed_s
                                             / waypoint_guidance_.orbit_entry_ramp_time_s,
                                         0.0,
                                         1.0);
            orbit_ramp = orbit_ramp * orbit_ramp * (3.0 - 2.0 * orbit_ramp);
        }
        const double tangent_offset_deg = px4_ctbr::clamp(
            std::fabs(waypoint_guidance_.orbit_tangent_offset_deg),
            1.0,
            179.0);
        radius_error_m = distance_m - waypoint_guidance_.orbit_radius_m;
        const double heading_rad = px4_ctbr::normalize360(azimuth) * px4_ctbr::kDegToRad;
        const double heading_north = std::cos(heading_rad);
        const double heading_east = std::sin(heading_rad);
        const double outward_north = distance_m > 1e-6 ? -north_m / distance_m : 0.0;
        const double outward_east = distance_m > 1e-6 ? -east_m / distance_m : 0.0;
        const double radial_velocity_mps = model_.speedMps()
            * (heading_north * outward_north + heading_east * outward_east);
        radius_control_error_m = radius_error_m
            + radial_velocity_mps * waypoint_guidance_.orbit_radial_velocity_lookahead_s;
        const double orbit_acquisition_ratio = px4_ctbr::clamp(
            std::fabs(radius_control_error_m) / std::max(1.0, target_radius_m * 0.35),
            0.0,
            1.0);
        orbit_active_yaw_rate_limit_scale =
            waypoint_guidance_.orbit_yaw_rate_limit_scale
            + (waypoint_guidance_.orbit_acquisition_yaw_rate_limit_scale
               - waypoint_guidance_.orbit_yaw_rate_limit_scale)
                * orbit_acquisition_ratio;
        orbit_yaw_rate_limit_radps = turn_speed_mps
            / target_radius_m
            * orbit_active_yaw_rate_limit_scale;
        const double radius_heading_limit_deg =
            waypoint_guidance_.orbit_radius_heading_limit_deg;
        const double radius_heading_correction_deg = px4_ctbr::clamp(
            radius_control_error_m * waypoint_guidance_.orbit_radius_heading_gain_deg_per_m,
            -radius_heading_limit_deg,
            radius_heading_limit_deg)
            * orbit_ramp;
        target_heading_deg = px4_ctbr::normalize360(
            bearing_deg + orbit_direction * (tangent_offset_deg - radius_heading_correction_deg));
    }
    const double heading_error_deg = shortestAngleDiffDeg(target_heading_deg, azimuth);

    double heading_gain = waypoint_guidance_.roll_heading_gain;
    if (orbit_limited_phase) {
        heading_gain *= waypoint_guidance_.orbit_heading_gain_scale
            * (0.25 + 0.75 * orbit_ramp);
    }
    const double max_bank_deg = orbit_limited_phase && waypoint_guidance_.orbit_max_bank_deg > 0.0
        ? std::min(waypoint_guidance_.max_bank_deg, waypoint_guidance_.orbit_max_bank_deg)
        : waypoint_guidance_.max_bank_deg;
    double roll_cmd_deg = px4_ctbr::clamp(heading_error_deg * heading_gain,
                                          -max_bank_deg,
                                          max_bank_deg);
    if (!orbit && distance_m < kGuidanceRollDecayDistanceM) {
        roll_cmd_deg *= distance_m / kGuidanceRollDecayDistanceM;
    }
    if (orbit) {
        const double turn_speed_mps = std::max(waypoint_guidance_.fixed_wing_coordinated_turn_min_speed_mps,
                                              model_.speedMps());
        const double target_radius_m = std::max(1.0, waypoint_guidance_.orbit_radius_m);
        orbit_feedforward_bank_deg = std::max(
            waypoint_guidance_.orbit_radius_bank_deg,
            std::atan2(turn_speed_mps * turn_speed_mps,
                       std::max(0.1, cfg_.gravity_mps2) * target_radius_m)
                * px4_ctbr::kRadToDeg);
        orbit_radius_bank_correction_deg = px4_ctbr::clamp(
            radius_control_error_m * waypoint_guidance_.orbit_radius_bank_gain_deg_per_m,
            -waypoint_guidance_.orbit_radius_bank_limit_deg,
            waypoint_guidance_.orbit_radius_bank_limit_deg);
        orbit_inward_bank_sign = orbit_direction;
        orbit_yaw_sign = -orbit_direction;
        const double inside_orbit_recovery_ratio =
            radius_control_error_m < -target_radius_m * 0.10
            ? px4_ctbr::clamp((-radius_control_error_m / target_radius_m - 0.10) / 0.35,
                              0.0,
                              1.0)
            : 0.0;
        roll_cmd_deg += orbit_ramp
            * orbit_inward_bank_sign
            * (orbit_feedforward_bank_deg + orbit_radius_bank_correction_deg);
        if (orbit_inward_bank_sign != 0.0) {
            const double radius_tolerance_m = std::max(5.0, target_radius_m * 0.05);
            const double steady_min_inward_bank_deg =
                std::min(std::fabs(orbit_feedforward_bank_deg), max_bank_deg) * 0.20;
            double min_inward_bank_deg = radius_control_error_m >= -target_radius_m * 0.20
                ? steady_min_inward_bank_deg
                : 0.0;
            if (radius_control_error_m > radius_tolerance_m) {
                const double outside_orbit_ratio = px4_ctbr::clamp(
                    (radius_control_error_m - radius_tolerance_m)
                        / std::max(1.0, target_radius_m * 0.25),
                    0.0,
                    1.0);
                const double acquisition_bank_deg = std::min(
                    max_bank_deg,
                    std::fabs(orbit_feedforward_bank_deg + orbit_radius_bank_correction_deg));
                min_inward_bank_deg = std::max(
                    min_inward_bank_deg,
                    acquisition_bank_deg * (0.55 + 0.45 * outside_orbit_ratio));
            }
            min_inward_bank_deg *= orbit_ramp;
            if (orbit_inward_bank_sign * roll_cmd_deg < min_inward_bank_deg) {
                roll_cmd_deg = orbit_inward_bank_sign * min_inward_bank_deg;
            }
            if (radius_control_error_m < -target_radius_m * 0.10) {
                const double radius_ratio = px4_ctbr::clamp(distance_m / target_radius_m,
                                                            0.0,
                                                            1.0);
                const double inward_bank_ratio = radius_ratio <= 0.75
                    ? 0.0
                    : px4_ctbr::clamp((radius_ratio - 0.75) / 0.15,
                                      0.0,
                                      1.0);
                const double max_inward_bank_deg = max_bank_deg * inward_bank_ratio;
                if (orbit_inward_bank_sign * roll_cmd_deg > max_inward_bank_deg) {
                    roll_cmd_deg = orbit_inward_bank_sign * max_inward_bank_deg;
                }
            }
            if (!waypoint_guidance_.orbit_capture_entry_waypoint_enabled
                && inside_orbit_recovery_ratio > 0.0) {
                const double min_outward_bank_deg = max_bank_deg
                    * (0.25 + 0.55 * inside_orbit_recovery_ratio)
                    * orbit_ramp;
                if (orbit_inward_bank_sign * roll_cmd_deg > -min_outward_bank_deg) {
                    roll_cmd_deg = -orbit_inward_bank_sign * min_outward_bank_deg;
                }
            }
        }
        roll_cmd_deg = px4_ctbr::clamp(roll_cmd_deg,
                                       -max_bank_deg,
                                       max_bank_deg);
        const double nominal_orbit_rate_radps = turn_speed_mps / target_radius_m;
        const double radius_ratio = px4_ctbr::clamp(distance_m / target_radius_m,
                                                    0.0,
                                                    orbit_active_yaw_rate_limit_scale);
        const double radius_yaw_scale = radius_error_m < 0.0
            ? px4_ctbr::clamp(radius_ratio * radius_ratio,
                              0.08,
                              1.0)
            : px4_ctbr::clamp(1.0 + (radius_error_m / target_radius_m) * 0.35,
                              1.0,
                              orbit_active_yaw_rate_limit_scale);
        orbit_nominal_yaw_rate_radps = orbit_yaw_sign
            * nominal_orbit_rate_radps
            * radius_yaw_scale
            * waypoint_guidance_.fixed_wing_coordinated_turn_gain
            * (0.25 + 0.75 * orbit_ramp);
        const double max_heading_yaw_correction_radps = std::fabs(nominal_orbit_rate_radps) * 0.45;
        orbit_heading_yaw_correction_radps = px4_ctbr::clamp(
            heading_error_deg
                * px4_ctbr::kDegToRad
                * waypoint_guidance_.yaw_gain
                * waypoint_guidance_.fixed_wing_yaw_rate_scale
                * waypoint_guidance_.orbit_heading_gain_scale,
            -max_heading_yaw_correction_radps,
            max_heading_yaw_correction_radps);
        if (radius_control_error_m < -target_radius_m * 0.10
            && orbit_yaw_sign * orbit_heading_yaw_correction_radps > 0.0) {
            orbit_heading_yaw_correction_radps = 0.0;
        }
        orbit_yaw_rate_limit_radps = nominal_orbit_rate_radps
            * orbit_active_yaw_rate_limit_scale;
    }

    const double alt_error_m = target.alt_m - hgt;
    const double cos_roll = std::max(0.2, std::cos(roll * px4_ctbr::kDegToRad));
    const double lift_comp_deg = cfg_.vehicle_type == VehicleType::FixedWing
        ? (1.0 / cos_roll - 1.0) * 5.0
        : 0.0;
    double pitch_cmd_deg = alt_error_m * waypoint_guidance_.pitch_altitude_gain + lift_comp_deg;
    const double max_pitch_deg = orbit_limited_phase && waypoint_guidance_.orbit_pitch_limit_deg > 0.0
        ? std::min(waypoint_guidance_.max_pitch_deg, waypoint_guidance_.orbit_pitch_limit_deg)
        : waypoint_guidance_.max_pitch_deg;
    pitch_cmd_deg = px4_ctbr::clamp(pitch_cmd_deg,
                                    -max_pitch_deg,
                                    max_pitch_deg);

    Px4CtbrInput input;
    const double roll_rate_max = std::min(cfg_.max_roll_rate_radps,
                                          waypoint_guidance_.max_roll_rate_radps);
    const double pitch_rate_max = std::min(cfg_.max_pitch_rate_radps,
                                           waypoint_guidance_.max_pitch_rate_radps);
    const double yaw_rate_max = std::min(cfg_.max_yaw_rate_radps,
                                         waypoint_guidance_.max_yaw_rate_radps);
    input.roll_rate_radps = px4_ctbr::clamp((roll_cmd_deg - roll)
                                                * px4_ctbr::kDegToRad
                                                * waypoint_guidance_.attitude_gain,
                                            -roll_rate_max,
                                            roll_rate_max);
    input.pitch_rate_radps = px4_ctbr::clamp((pitch_cmd_deg - pitch)
                                                 * px4_ctbr::kDegToRad
                                                 * waypoint_guidance_.attitude_gain,
                                             -pitch_rate_max,
                                             pitch_rate_max);
    double yaw_rate_cmd_radps = 0.0;
    if (waypoint_guidance_.fixed_wing_coordinated_turn_enabled
        && waypoint_guidance_.fixed_wing_coordinated_turn_gain > 0.0) {
        if (orbit) {
            yaw_rate_cmd_radps += orbit_nominal_yaw_rate_radps;
        } else {
            const double turn_speed_mps = std::max(waypoint_guidance_.fixed_wing_coordinated_turn_min_speed_mps,
                                                  model_.speedMps());
            const double roll_cmd_rad = roll_cmd_deg * px4_ctbr::kDegToRad;
            yaw_rate_cmd_radps += std::max(0.1, cfg_.gravity_mps2)
                * std::tan(roll_cmd_rad)
                / turn_speed_mps
                * waypoint_guidance_.fixed_wing_coordinated_turn_gain;
        }
    }
    if (waypoint_guidance_.fixed_wing_direct_yaw_rate_enabled
        && waypoint_guidance_.fixed_wing_yaw_rate_scale > 0.0) {
        yaw_rate_cmd_radps += heading_error_deg
            * px4_ctbr::kDegToRad
            * waypoint_guidance_.yaw_gain
            * waypoint_guidance_.fixed_wing_yaw_rate_scale;
    }
    if (orbit && waypoint_guidance_.fixed_wing_yaw_rate_scale > 0.0) {
        yaw_rate_cmd_radps += orbit_heading_yaw_correction_radps;
    }
    if (orbit_limited_phase) {
        const double orbit_yaw_rate_scale = orbit_capture
            ? waypoint_guidance_.orbit_capture_yaw_rate_command_scale
            : waypoint_guidance_.orbit_yaw_rate_command_scale;
        yaw_rate_cmd_radps *= orbit_yaw_rate_scale;
        if (waypoint_guidance_.orbit_beta_damping_gain > 0.0
            && std::isfinite(orbit_yaw_rate_limit_radps)) {
            const Px4CtbrAeroState aero = model_.aeroState();
            const double beta_damping_limit_radps = orbit
                ? std::max(0.0, std::fabs(orbit_nominal_yaw_rate_radps) * 0.30)
                : orbit_yaw_rate_limit_radps;
            const double beta_damping_radps = px4_ctbr::clamp(
                finiteOr(aero.beta_rad, 0.0) * waypoint_guidance_.orbit_beta_damping_gain,
                -beta_damping_limit_radps,
                beta_damping_limit_radps);
            yaw_rate_cmd_radps += beta_damping_radps;
        }
        if (orbit
            && orbit_yaw_sign != 0.0
            && radius_control_error_m >= -waypoint_guidance_.orbit_radius_m * 0.10) {
            const double min_orbit_yaw_rate_radps = std::fabs(orbit_nominal_yaw_rate_radps)
                * orbit_yaw_rate_scale
                * 0.45;
            if (orbit_yaw_sign * yaw_rate_cmd_radps < min_orbit_yaw_rate_radps) {
                yaw_rate_cmd_radps = orbit_yaw_sign * min_orbit_yaw_rate_radps;
            }
        }
        if (orbit
            && orbit_yaw_sign != 0.0
            && radius_control_error_m < -waypoint_guidance_.orbit_radius_m * 0.10) {
            const double radius_ratio = px4_ctbr::clamp(
                (waypoint_guidance_.orbit_radius_m + radius_control_error_m)
                    / std::max(1.0, waypoint_guidance_.orbit_radius_m),
                0.0,
                1.0);
            const double max_inward_yaw_rate_radps = radius_ratio < 0.75
                ? 0.0
                : std::fabs(orbit_nominal_yaw_rate_radps) * orbit_yaw_rate_scale;
            if (orbit_yaw_sign * yaw_rate_cmd_radps > max_inward_yaw_rate_radps) {
                yaw_rate_cmd_radps = orbit_yaw_sign * max_inward_yaw_rate_radps;
            }
            if (!waypoint_guidance_.orbit_capture_entry_waypoint_enabled) {
                const double inside_orbit_recovery_ratio = px4_ctbr::clamp(
                    (-radius_control_error_m / waypoint_guidance_.orbit_radius_m - 0.10) / 0.35,
                    0.0,
                    1.0);
                const double min_outward_yaw_rate_radps = std::fabs(orbit_nominal_yaw_rate_radps)
                    * orbit_yaw_rate_scale
                    * (0.25 + 0.55 * inside_orbit_recovery_ratio);
                if (orbit_yaw_sign * yaw_rate_cmd_radps > -min_outward_yaw_rate_radps) {
                    yaw_rate_cmd_radps = -orbit_yaw_sign * min_outward_yaw_rate_radps;
                }
            }
        }
    }
    if (orbit_limited_phase && std::isfinite(orbit_yaw_rate_limit_radps)) {
        yaw_rate_cmd_radps = px4_ctbr::clamp(yaw_rate_cmd_radps,
                                             -orbit_yaw_rate_limit_radps,
                                             orbit_yaw_rate_limit_radps);
    }
    input.yaw_rate_radps = px4_ctbr::clamp(yaw_rate_cmd_radps, -yaw_rate_max, yaw_rate_max);

    const double speed_error_mps = waypoint_guidance_.cruise_airspeed_mps - model_.speedMps();
    double thrust = waypoint_guidance_.cruise_thrust_norm
        + speed_error_mps * waypoint_guidance_.speed_thrust_gain;
    thrust = std::max(thrust, waypoint_guidance_.min_fixed_wing_thrust_norm);
    if (alt_error_m < -10.0) {
        thrust -= 0.05;
    }
    input.thrust_norm = px4_ctbr::clamp(thrust,
                                        waypoint_guidance_.min_thrust_norm,
                                        waypoint_guidance_.max_thrust_norm);
    return input;
}

Px4CtbrInput iagnt_dynamics_px4_ctbr::multicopterGuidanceInput(
    const WaypointGuidanceWaypoint& target) const
{
    double lon = 0.0;
    double lat = 0.0;
    double hgt = 0.0;
    int ref = 0;
    double roll = 0.0;
    double pitch = 0.0;
    double azimuth = 0.0;
    model_.toOutput(lon, lat, hgt, ref, roll, pitch, azimuth);
    Q_UNUSED(ref);

    double north_m = 0.0;
    double east_m = 0.0;
    iagnt::InstagentUtilities::lonlat2xy(target.lon_deg,
                                         target.lat_deg,
                                         lon,
                                         lat,
                                         north_m,
                                         east_m);
    const double distance_m = std::hypot(north_m, east_m);
    const double bearing_deg = distance_m > 1e-6
        ? px4_ctbr::normalize360(std::atan2(east_m, north_m) * px4_ctbr::kRadToDeg)
        : azimuth;
    const double heading_error_deg = shortestAngleDiffDeg(bearing_deg, azimuth);
    const double desired_speed_mps = std::min(waypoint_guidance_.multicopter_max_speed_mps,
                                              distance_m * waypoint_guidance_.multicopter_position_gain);
    const double dir_n = distance_m > 1e-6 ? north_m / distance_m : 0.0;
    const double dir_e = distance_m > 1e-6 ? east_m / distance_m : 0.0;
    const Px4CtbrState state = model_.state();
    const double vel_err_n = dir_n * desired_speed_mps - state.v_ned_mps.x;
    const double vel_err_e = dir_e * desired_speed_mps - state.v_ned_mps.y;
    const double yaw_rad = azimuth * px4_ctbr::kDegToRad;
    const double forward_err = vel_err_n * std::cos(yaw_rad) + vel_err_e * std::sin(yaw_rad);
    const double right_err = -vel_err_n * std::sin(yaw_rad) + vel_err_e * std::cos(yaw_rad);
    const double forward_acc = forward_err * waypoint_guidance_.multicopter_velocity_gain;
    const double right_acc = right_err * waypoint_guidance_.multicopter_velocity_gain;
    const double pitch_cmd_deg = px4_ctbr::clamp(std::atan2(forward_acc, cfg_.gravity_mps2)
                                                     * px4_ctbr::kRadToDeg,
                                                 -waypoint_guidance_.max_pitch_deg,
                                                 waypoint_guidance_.max_pitch_deg);
    const double roll_cmd_deg = px4_ctbr::clamp(-std::atan2(right_acc, cfg_.gravity_mps2)
                                                    * px4_ctbr::kRadToDeg,
                                                -waypoint_guidance_.max_bank_deg,
                                                waypoint_guidance_.max_bank_deg);
    const double vertical_speed_up_mps = -state.v_ned_mps.z;
    const double alt_error_m = target.alt_m - hgt;
    double thrust = cfg_.hover_thrust_norm
        + ctl_.altitude_hold_gain * alt_error_m
        - ctl_.vertical_speed_damping * vertical_speed_up_mps;
    const double tilt_comp = std::max(0.2,
                                      std::cos(roll * px4_ctbr::kDegToRad)
                                          * std::cos(pitch * px4_ctbr::kDegToRad));
    thrust /= tilt_comp;

    const double roll_rate_max = std::min(cfg_.max_roll_rate_radps,
                                          waypoint_guidance_.max_roll_rate_radps);
    const double pitch_rate_max = std::min(cfg_.max_pitch_rate_radps,
                                           waypoint_guidance_.max_pitch_rate_radps);
    const double yaw_rate_max = std::min(cfg_.max_yaw_rate_radps,
                                         waypoint_guidance_.max_yaw_rate_radps);
    Px4CtbrInput input;
    input.thrust_norm = px4_ctbr::clamp(thrust,
                                        waypoint_guidance_.min_thrust_norm,
                                        waypoint_guidance_.max_thrust_norm);
    input.roll_rate_radps = px4_ctbr::clamp((roll_cmd_deg - roll)
                                                * px4_ctbr::kDegToRad
                                                * waypoint_guidance_.attitude_gain,
                                            -roll_rate_max,
                                            roll_rate_max);
    input.pitch_rate_radps = px4_ctbr::clamp((pitch_cmd_deg - pitch)
                                                 * px4_ctbr::kDegToRad
                                                 * waypoint_guidance_.attitude_gain,
                                             -pitch_rate_max,
                                             pitch_rate_max);
    input.yaw_rate_radps = px4_ctbr::clamp(heading_error_deg
                                               * px4_ctbr::kDegToRad
                                               * waypoint_guidance_.yaw_gain,
                                           -yaw_rate_max,
                                           yaw_rate_max);
    return input;
}

Px4CtbrInput iagnt_dynamics_px4_ctbr::rateLimitedGuidanceInput(
    const Px4CtbrInput& target_input,
    double dt_s,
    bool advance_state)
{
    if (!waypoint_guidance_.rate_limiter_enabled) {
        if (advance_state) {
            waypoint_guidance_runtime_.previous_input = target_input;
            waypoint_guidance_runtime_.has_previous_input = true;
        }
        return target_input;
    }

    if (!waypoint_guidance_runtime_.has_previous_input) {
        if (advance_state) {
            waypoint_guidance_runtime_.previous_input = target_input;
            waypoint_guidance_runtime_.has_previous_input = true;
        }
        return target_input;
    }

    const double effective_dt = px4_ctbr::clamp(
        std::max(0.0, finiteOr(dt_s, 0.0)) * waypoint_guidance_.sim_speed_multiplier,
        0.0,
        waypoint_guidance_.rate_limiter_dt_max_s);
    const Px4CtbrInput& prev = waypoint_guidance_runtime_.previous_input;
    Px4CtbrInput limited;
    const double thrust_step = waypoint_guidance_.rate_limiter_thrust_per_s * effective_dt;
    const double rate_step = waypoint_guidance_.rate_limiter_rate_radps2 * effective_dt;
    limited.thrust_norm = px4_ctbr::clamp(target_input.thrust_norm,
                                          prev.thrust_norm - thrust_step,
                                          prev.thrust_norm + thrust_step);
    limited.roll_rate_radps = px4_ctbr::clamp(target_input.roll_rate_radps,
                                              prev.roll_rate_radps - rate_step,
                                              prev.roll_rate_radps + rate_step);
    limited.pitch_rate_radps = px4_ctbr::clamp(target_input.pitch_rate_radps,
                                               prev.pitch_rate_radps - rate_step,
                                               prev.pitch_rate_radps + rate_step);
    limited.yaw_rate_radps = px4_ctbr::clamp(target_input.yaw_rate_radps,
                                             prev.yaw_rate_radps - rate_step,
                                             prev.yaw_rate_radps + rate_step);
    if (advance_state) {
        waypoint_guidance_runtime_.previous_input = limited;
        waypoint_guidance_runtime_.has_previous_input = true;
    }
    return limited;
}

void iagnt_dynamics_px4_ctbr::applyControlDefaultsForMode(int mode, const QJsonObject& pjo)
{
    ControlCommand next_command;
    switch (mode) {
    case Takeoff:
        next_command.target_alt_m = ctl_.takeoff_target_alt_m;
        next_command.roll_deg = 0.0;
        next_command.pitch_deg = 0.0;
        next_command.yaw_rate_radps = 0.0;
        next_command.thrust_norm = ctl_.takeoff_thrust_norm;
        break;
    case Land:
        next_command.target_alt_m = ctl_.landing_target_alt_m;
        next_command.roll_deg = 0.0;
        next_command.pitch_deg = 0.0;
        next_command.yaw_rate_radps = 0.0;
        next_command.thrust_norm = ctl_.landing_thrust_norm;
        break;
    case HoverHold:
        next_command.target_alt_m = ctl_.hover_target_alt_m;
        next_command.roll_deg = 0.0;
        next_command.pitch_deg = 0.0;
        next_command.yaw_rate_radps = 0.0;
        next_command.thrust_norm = cfg_.hover_thrust_norm;
        break;
    case LevelFlight:
        next_command.target_alt_m = ctl_.level_flight_target_alt_m;
        next_command.roll_deg = ctl_.level_flight_roll_deg;
        next_command.pitch_deg = ctl_.level_flight_pitch_deg;
        next_command.yaw_rate_radps = ctl_.level_flight_yaw_rate_radps;
        next_command.thrust_norm = ctl_.level_flight_thrust_norm;
        break;
    case AttitudeHold:
        next_command.target_alt_m = ctl_.hover_target_alt_m;
        next_command.roll_deg = ctl_.attitude_hold_roll_deg;
        next_command.pitch_deg = ctl_.attitude_hold_pitch_deg;
        next_command.yaw_rate_radps = ctl_.attitude_hold_yaw_rate_radps;
        next_command.thrust_norm = ctl_.attitude_hold_thrust_norm;
        break;
    default:
        next_command = control_command_;
        break;
    }

    parseControlCommand(pjo, next_command, control_command_);
}

void iagnt_dynamics_px4_ctbr::applyManualTestOverrides(const ManualTestOverrides& overrides)
{
    if (!overrides.label.isEmpty()) {
        active_test_label_ = overrides.label;
    }

    if (overrides.clear_wind_override) {
        manual_wind_override_active_ = false;
        manual_wind_override_ = {};
        current_wind_ = defaultWindSample();
        model_.setWindNedMps(wind_.wind_enabled ? current_wind_.ned_mps : px4_ctbr::Vec3{});
        model_.setWindDriftNedMps(windDriftNedForSample(current_wind_));
    }

    if (overrides.set_wind_override) {
        manual_wind_override_active_ = true;
        manual_wind_override_ = overrides.wind_override;
        current_wind_ = manual_wind_override_;
        weather_query_in_flight_ = false;
        wind_query_elapsed_s_ = 0.0;
        model_.setWindNedMps(wind_.wind_enabled ? current_wind_.ned_mps : px4_ctbr::Vec3{});
        model_.setWindDriftNedMps(windDriftNedForSample(current_wind_));
    }

    if (!overrides.reset_state && !overrides.reset_velocity) {
        return;
    }

    double lon = current_lon_;
    double lat = current_lat_;
    double hgt = current_hgt_;
    int ref = current_ref_;
    double roll = current_roll_;
    double pitch = current_pitch_;
    double azimuth = current_azimuth_;
    model_.toOutput(lon, lat, hgt, ref, roll, pitch, azimuth);
    const double previous_horizontal_speed_mps = model_.horizontalSpeedMps();

    if (overrides.reset_state) {
        if (overrides.has_reset_hgt_m) {
            hgt = finiteOr(overrides.reset_hgt_m, hgt);
        }
        if (overrides.has_reset_roll_deg) {
            roll = finiteOr(overrides.reset_roll_deg, roll);
        }
        if (overrides.has_reset_pitch_deg) {
            pitch = finiteOr(overrides.reset_pitch_deg, pitch);
        }
        if (overrides.has_reset_yaw_deg) {
            azimuth = px4_ctbr::normalize360(finiteOr(overrides.reset_yaw_deg, azimuth));
        }
        model_.resetFromLla(lon, lat, hgt, ref, roll, pitch, azimuth);
    }

    if (overrides.reset_velocity) {
        model_.toOutput(lon, lat, hgt, ref, roll, pitch, azimuth);
        const double yaw_rad = azimuth * px4_ctbr::kDegToRad;
        model_.setVelocityNedMps({
            overrides.reset_airspeed_mps * std::cos(yaw_rad),
            overrides.reset_airspeed_mps * std::sin(yaw_rad),
            overrides.reset_vertical_speed_down_mps
        });
    } else if (overrides.reset_state && cfg_.vehicle_type == VehicleType::FixedWing) {
        model_.toOutput(lon, lat, hgt, ref, roll, pitch, azimuth);
        const double yaw_rad = azimuth * px4_ctbr::kDegToRad;
        const double reset_speed_mps = std::max(previous_horizontal_speed_mps,
                                               cfg_.fixed_wing_default_initial_speed_mps);
        if (reset_speed_mps > 0.0) {
            model_.setVelocityNedMps({
                reset_speed_mps * std::cos(yaw_rad),
                reset_speed_mps * std::sin(yaw_rad),
                0.0
            });
        }
    }

    model_.clearCrashOutcome();
    crashed_ = false;
    wind_lost_control_ = false;
    zero_thrust_stall_active_ = false;
    wind_stall_active_ = false;
    writeCurrentFromModel();
    capturePrevFromCurrent();
}

void iagnt_dynamics_px4_ctbr::updateInputForCurrentMode(double dt_s, bool advance_guidance_state)
{
    if (updateWaypointGuidanceInput(dt_s, advance_guidance_state)) {
        return;
    }

    switch (current_mode_) {
    case Takeoff:
        current_input_ = inputFromControlCommand(true, true, false);
        break;
    case Land:
        current_input_ = inputFromControlCommand(true, false, true);
        break;
    case HoverHold:
    case LevelFlight:
        current_input_ = inputFromControlCommand(true, false, false);
        break;
    case AttitudeHold:
        current_input_ = inputFromControlCommand(false, false, false);
        break;
    case ManualPx4Ctbr:
    case Idle:
    default:
        break;
    }
}

void iagnt_dynamics_px4_ctbr::applyFixedWingZeroThrustStallControl()
{
    updateFixedWingZeroThrustStallState(requestedThrustNormForCurrentMode());
    if (zero_thrust_stall_active_) {
        current_input_ = fixedWingZeroThrustStallInput();
    }
}

double iagnt_dynamics_px4_ctbr::requestedThrustNormForCurrentMode() const
{
    switch (current_mode_) {
    case Takeoff:
    case Land:
    case HoverHold:
    case LevelFlight:
    case AttitudeHold:
        return control_command_.thrust_norm;
    case ManualPx4Ctbr:
    case Idle:
    default:
        return current_input_.thrust_norm;
    }
}

bool iagnt_dynamics_px4_ctbr::zeroThrustGlideAllowed() const
{
    return cfg_.vehicle_type == VehicleType::FixedWing
        && ctl_.zero_thrust_glide_enabled
        && !ctl_.zero_thrust_glide_disabled;
}

void iagnt_dynamics_px4_ctbr::updateFixedWingZeroThrustStallState(double requested_thrust_norm)
{
    if (cfg_.vehicle_type != VehicleType::FixedWing) {
        zero_thrust_stall_active_ = false;
        wind_stall_active_ = false;
        return;
    }

    if (!zeroThrustGlideAllowed()) {
        zero_thrust_stall_active_ = false;
        return;
    }

    const double thrust_norm = finiteOr(requested_thrust_norm, 0.0);
    if (zero_thrust_stall_active_) {
        if (thrust_norm > ctl_.zero_thrust_glide_thrust_norm_threshold) {
            zero_thrust_stall_active_ = false;
        }
        return;
    }

    if (thrust_norm <= ctl_.zero_thrust_glide_thrust_norm_threshold) {
        zero_thrust_stall_active_ = true;
    }
}

Px4CtbrInput iagnt_dynamics_px4_ctbr::fixedWingZeroThrustStallInput() const
{
    double lon = 0.0;
    double lat = 0.0;
    double hgt = 0.0;
    int ref = 0;
    double roll = 0.0;
    double pitch = 0.0;
    double azimuth = 0.0;
    model_.toOutput(lon, lat, hgt, ref, roll, pitch, azimuth);
    Q_UNUSED(lon);
    Q_UNUSED(lat);
    Q_UNUSED(hgt);
    Q_UNUSED(ref);
    Q_UNUSED(azimuth);

    Px4CtbrInput input;
    input.thrust_norm = 0.0;
    input.roll_rate_radps = attitudeRateCommand(ctl_.zero_thrust_glide_roll_deg,
                                                roll,
                                                cfg_.max_roll_rate_radps);
    input.pitch_rate_radps = attitudeRateCommand(ctl_.zero_thrust_glide_pitch_deg,
                                                 pitch,
                                                 cfg_.max_pitch_rate_radps);
    input.yaw_rate_radps = 0.0;
    return input;
}

Px4CtbrInput iagnt_dynamics_px4_ctbr::fixedWingWindStallInput(const WindSample& wind) const
{
    double lon = 0.0;
    double lat = 0.0;
    double hgt = 0.0;
    int ref = 0;
    double roll = 0.0;
    double pitch = 0.0;
    double azimuth = 0.0;
    model_.toOutput(lon, lat, hgt, ref, roll, pitch, azimuth);
    Q_UNUSED(lon);
    Q_UNUSED(lat);
    Q_UNUSED(hgt);
    Q_UNUSED(ref);
    Q_UNUSED(pitch);

    const double yaw_rad = azimuth * px4_ctbr::kDegToRad;
    const double crosswind_right_mps = -wind.ned_mps.x * std::sin(yaw_rad)
        + wind.ned_mps.y * std::cos(yaw_rad);
    const double resistance_mps = std::max(1.0, wind_.wind_resistance_mps);
    const double target_roll_deg = px4_ctbr::clamp(crosswind_right_mps / resistance_mps,
                                                   -1.0,
                                                   1.0)
        * wind_.fixed_wing_wind_stall_roll_deg;

    Px4CtbrInput input = current_input_;
    input.roll_rate_radps = attitudeRateCommand(target_roll_deg,
                                                roll,
                                                cfg_.max_roll_rate_radps);
    input.pitch_rate_radps = attitudeRateCommand(wind_.fixed_wing_wind_stall_pitch_deg,
                                                 pitch,
                                                 cfg_.max_pitch_rate_radps);
    input.yaw_rate_radps = 0.0;
    return input;
}

Px4CtbrInput iagnt_dynamics_px4_ctbr::inputFromControlCommand(bool use_altitude_hold,
                                                              bool bound_for_takeoff,
                                                              bool bound_for_landing) const
{
    double lon = 0.0;
    double lat = 0.0;
    double hgt = 0.0;
    int ref = 0;
    double roll = 0.0;
    double pitch = 0.0;
    double azimuth = 0.0;
    model_.toOutput(lon, lat, hgt, ref, roll, pitch, azimuth);
    Q_UNUSED(lon);
    Q_UNUSED(lat);
    Q_UNUSED(ref);
    Q_UNUSED(azimuth);

    Px4CtbrInput input;
    input.thrust_norm = use_altitude_hold
        ? altitudeHoldThrust(control_command_.target_alt_m,
                             control_command_.thrust_norm,
                             bound_for_takeoff,
                             bound_for_landing)
        : control_command_.thrust_norm;
    const bool use_zero_thrust_glide = zeroThrustGlideAllowed()
        && input.thrust_norm <= ctl_.zero_thrust_glide_thrust_norm_threshold;
    const double target_roll_deg = use_zero_thrust_glide
        ? ctl_.zero_thrust_glide_roll_deg
        : control_command_.roll_deg;
    const double target_pitch_deg = use_zero_thrust_glide
        ? ctl_.zero_thrust_glide_pitch_deg
        : control_command_.pitch_deg;
    input.roll_rate_radps = attitudeRateCommand(target_roll_deg,
                                                roll,
                                                cfg_.max_roll_rate_radps);
    input.pitch_rate_radps = attitudeRateCommand(target_pitch_deg,
                                                 pitch,
                                                 cfg_.max_pitch_rate_radps);
    input.yaw_rate_radps = px4_ctbr::clamp(control_command_.yaw_rate_radps,
                                           -cfg_.max_yaw_rate_radps,
                                           cfg_.max_yaw_rate_radps);
    return input;
}

double iagnt_dynamics_px4_ctbr::altitudeHoldThrust(double target_alt_m,
                                                   double base_thrust_norm,
                                                   bool bound_for_takeoff,
                                                   bool bound_for_landing) const
{
    double lon = 0.0;
    double lat = 0.0;
    double hgt = 0.0;
    int ref = 0;
    double roll = 0.0;
    double pitch = 0.0;
    double azimuth = 0.0;
    model_.toOutput(lon, lat, hgt, ref, roll, pitch, azimuth);
    Q_UNUSED(lon);
    Q_UNUSED(lat);
    Q_UNUSED(ref);
    Q_UNUSED(roll);
    Q_UNUSED(pitch);
    Q_UNUSED(azimuth);

    const Px4CtbrState state = model_.state();
    const double vertical_speed_up_mps = -state.v_ned_mps.z;
    const double altitude_error_m = target_alt_m - hgt;
    double thrust = base_thrust_norm
        + ctl_.altitude_hold_gain * altitude_error_m
        - ctl_.vertical_speed_damping * vertical_speed_up_mps;

    double min_thrust = ctl_.min_control_thrust_norm;
    double max_thrust = ctl_.max_control_thrust_norm;
    if (bound_for_takeoff && altitude_error_m > 0.5) {
        min_thrust = std::max(min_thrust, ctl_.takeoff_min_thrust_norm);
        max_thrust = std::max(max_thrust, ctl_.takeoff_thrust_norm);
    }
    if (bound_for_landing && altitude_error_m < -0.5) {
        max_thrust = std::min(max_thrust, cfg_.hover_thrust_norm);
    }

    return px4_ctbr::clamp(thrust, min_thrust, max_thrust);
}

double iagnt_dynamics_px4_ctbr::attitudeRateCommand(double target_deg,
                                                    double current_deg,
                                                    double max_rate_radps) const
{
    const double error_deg = target_deg - current_deg;
    const double rate_radps = error_deg * ctl_.attitude_hold_rate_gain * px4_ctbr::kDegToRad;
    return px4_ctbr::clamp(rate_radps, -max_rate_radps, max_rate_radps);
}

iagnt_dynamics_px4_ctbr::WindSample iagnt_dynamics_px4_ctbr::defaultWindSample() const
{
    WindSample sample;
    sample.valid = wind_.wind_default_speed_mps > 0.0;
    sample.speed_mps = wind_.wind_default_speed_mps;
    sample.direction_deg = wind_.wind_default_direction_deg;
    sample.ned_mps = windNedFromSpeedDirection(sample.speed_mps, sample.direction_deg);
    return sample;
}

px4_ctbr::Vec3 iagnt_dynamics_px4_ctbr::windDriftNedForSample(const WindSample& wind) const
{
    if (!wind_.wind_enabled || !wind.valid || wind.speed_mps <= 0.0) {
        return {};
    }

    const double drift_scale = std::max(0.0, finiteOr(wind_.wind_drift_gain, 1.0));
    return wind.ned_mps * drift_scale;
}

void iagnt_dynamics_px4_ctbr::updateWindForCurrentPosition(double dt_s)
{
    double lon = 0.0;
    double lat = 0.0;
    double hgt = 0.0;
    int ref = 0;
    double roll = 0.0;
    double pitch = 0.0;
    double azimuth = 0.0;
    model_.toOutput(lon, lat, hgt, ref, roll, pitch, azimuth);
    Q_UNUSED(ref);
    Q_UNUSED(roll);
    Q_UNUSED(pitch);
    Q_UNUSED(azimuth);

    const double elapsed_dt_s = std::max(0.0, finiteOr(dt_s, 0.0));
    wind_query_elapsed_s_ += elapsed_dt_s;

    if (!wind_.wind_enabled) {
        current_wind_ = {};
        weather_query_in_flight_ = false;
        wind_query_position_valid_ = false;
        model_.setWindNedMps({});
        model_.setWindDriftNedMps({});
        return;
    }

    if (manual_wind_override_active_) {
        current_wind_ = manual_wind_override_;
        weather_query_in_flight_ = false;
        model_.setWindNedMps(current_wind_.ned_mps);
        model_.setWindDriftNedMps(windDriftNedForSample(current_wind_));
        return;
    }

    if (!wind_.wind_use_weather_service) {
        current_wind_ = defaultWindSample();
        wind_query_position_valid_ = false;
        model_.setWindNedMps(current_wind_.ned_mps);
        model_.setWindDriftNedMps(windDriftNedForSample(current_wind_));
        return;
    }

    if (!weather_client_) {
        weather_client_.reset(new EnvServiceClient());
        weather_client_owner_thread_ = QThread::currentThread();
    }

    if (weather_client_owner_thread_ != QThread::currentThread()) {
        weather_query_in_flight_ = false;
        weather_connect_failed_ = true;
        model_.setWindNedMps(wind_.wind_enabled ? current_wind_.ned_mps : px4_ctbr::Vec3{});
        model_.setWindDriftNedMps(windDriftNedForSample(current_wind_));
        return;
    }

    weather_client_->poll(0);

    const double stale_request_s = std::max(wind_.wind_query_interval_s,
                                            static_cast<double>(wind_.wind_query_timeout_ms) / 1000.0);

    if (!weather_client_->isConnected()) {
        weather_query_in_flight_ = false;
        if (wind_query_elapsed_s_ >= wind_.wind_query_interval_s) {
            weather_client_->ensureConnected();
            weather_client_->poll(0);
            weather_connect_failed_ = false;
            if (!weather_client_->isConnected()) {
                wind_query_elapsed_s_ = 0.0;
            }
        }
    }

    if (weather_client_->isConnected()) {
        if (weather_query_in_flight_ && wind_query_elapsed_s_ >= stale_request_s) {
            weather_query_in_flight_ = false;
        }
        if (!weather_query_in_flight_
            && wind_query_elapsed_s_ >= wind_.wind_query_interval_s) {
            requestWindForPositionAsync(lon, lat, hgt);
        }
    }

    model_.setWindNedMps(wind_.wind_enabled ? current_wind_.ned_mps : px4_ctbr::Vec3{});
    model_.setWindDriftNedMps(windDriftNedForSample(current_wind_));
}

void iagnt_dynamics_px4_ctbr::requestWindForPositionAsync(double lon, double lat, double hgt)
{
    if (!weather_client_ || !weather_client_->isConnected() || weather_query_in_flight_) {
        return;
    }

    weather_query_in_flight_ = true;
    wind_query_elapsed_s_ = 0.0;
    const bool has_previous_query_position = wind_query_position_valid_;
    const double prev_lon = last_wind_query_lon_;
    const double prev_lat = last_wind_query_lat_;
    last_wind_query_lon_ = lon;
    last_wind_query_lat_ = lat;
    wind_query_position_valid_ = true;

    const auto callback = [this](const QJsonObject& weather) {
        weather_query_in_flight_ = false;
        weather_connect_failed_ = false;

        WindSample weather_sample;
        if (readWeatherWind(weather, weather_sample)) {
            current_wind_ = weather_sample;
            return;
        }

        current_wind_ = defaultWindSample();
    };

    if (has_previous_query_position) {
        weather_client_->getWeather(lat, lon, hgt, prev_lat, prev_lon, callback);
    } else {
        weather_client_->getWeather(lat, lon, hgt, callback);
    }
}

bool iagnt_dynamics_px4_ctbr::shouldLoseControlFromWind(const WindSample& wind) const
{
    return wind_.wind_enabled
        && wind_.wind_loss_of_control_enabled
        && wind.valid
        && wind.speed_mps > wind_.wind_resistance_mps;
}

bool iagnt_dynamics_px4_ctbr::shouldEnterFixedWingWindStall(const WindSample& wind) const
{
    return cfg_.vehicle_type == VehicleType::FixedWing
        && wind_.fixed_wing_wind_stall_enabled
        && shouldLoseControlFromWind(wind);
}

void iagnt_dynamics_px4_ctbr::markWindLossOfControl(double lon,
                                                    double lat,
                                                    double hgt,
                                                    int ref,
                                                    double roll,
                                                    double pitch,
                                                    double azimuth,
                                                    const WindSample& wind)
{
    wind_lost_control_ = true;
    zero_thrust_stall_active_ = false;
    wind_stall_active_ = false;
    current_input_ = {};
    model_.setInput(current_input_);
    model_.stopMotion();
    current_mode_ = WindLossOfControl;
    if (this->agent()) {
        this->agent()->set_speed(0.0);
        this->agent()->set_lifespan_status(iagnt::Instagent::E_LIFESPAN_STATUS_INVALID_STOP_STEP);
    }

    QJsonObject wind_info;
    wind_info.insert("speedMps", wind.speed_mps);
    wind_info.insert("directionDeg", wind.direction_deg);
    wind_info.insert("northMps", wind.ned_mps.x);
    wind_info.insert("eastMps", wind.ned_mps.y);
    wind_info.insert("resistanceMps", wind_.wind_resistance_mps);

    QJsonObject quit_info;
    quit_info.insert("event", "wind_loss_of_control");
    quit_info.insert("source", native_plugin_name_);
    quit_info.insert("wind", wind_info);
    quit_info.insert("position", QJsonObject{
                                      {"lon", lon},
                                      {"lat", lat},
                                      {"hgt", hgt},
                                      {"ref", ref}
                                  });
    quit_info.insert("attitude", QJsonObject{
                                      {"roll", roll},
                                      {"pitch", pitch},
                                      {"azimuth", azimuth}
                                  });
    emit sig_dynamics_quit(quit_info);
}

QString iagnt_dynamics_px4_ctbr::groundElevationSampleId() const
{
    if (this->agent()) {
        return QStringLiteral("px4ctbr:%1").arg(this->agent()->agentId());
    }
    return QStringLiteral("px4ctbr:this:%1")
        .arg(reinterpret_cast<quintptr>(this), 0, 16);
}

void iagnt_dynamics_px4_ctbr::prepareGroundElevationForMotionRange()
{
    if (!ground_.ground_contact_use_elevation_service || waypoint_guidance_waypoints_.empty()) {
        return;
    }

    double south = std::numeric_limits<double>::quiet_NaN();
    double west = std::numeric_limits<double>::quiet_NaN();
    double north = std::numeric_limits<double>::quiet_NaN();
    double east = std::numeric_limits<double>::quiet_NaN();

    auto extend_bbox = [&](double lon, double lat) {
        if (!isValidElevationLatLon(lat, lon)) {
            return;
        }
        if (!std::isfinite(south) || lat < south) {
            south = lat;
        }
        if (!std::isfinite(north) || lat > north) {
            north = lat;
        }
        if (!std::isfinite(west) || lon < west) {
            west = lon;
        }
        if (!std::isfinite(east) || lon > east) {
            east = lon;
        }
    };

    for (const WaypointGuidanceWaypoint& waypoint : waypoint_guidance_waypoints_) {
        extend_bbox(waypoint.lon_deg, waypoint.lat_deg);
    }
    extend_bbox(current_lon_, current_lat_);

    if (!std::isfinite(south) || !std::isfinite(west)
        || !std::isfinite(north) || !std::isfinite(east)) {
        return;
    }

    const QJsonObject params{
        { QStringLiteral("bbox"), QJsonObject{
              { QStringLiteral("south"), south },
              { QStringLiteral("west"), west },
              { QStringLiteral("north"), north },
              { QStringLiteral("east"), east }
          } },
        { QStringLiteral("margin_deg"), ground_.ground_contact_elevation_preload_margin_deg },
        { QStringLiteral("retain_only"), true },
        { QStringLiteral("agent_id"), groundElevationSampleId() }
    };

    Px4CtbrElevationCoordinator& coordinator = px4CtbrElevationCoordinator();
    coordinator.poll(0);
    if (!coordinator.prepareArea(params, ground_.ground_contact_elevation_timeout_ms)) {
        elevation_connect_failed_ = true;
        if (ground_elevation_error_.isEmpty()) {
            ground_elevation_error_ = coordinator.lastError().isEmpty()
                ? QStringLiteral("environment_service_unavailable")
                : coordinator.lastError();
        }
    }
}

double iagnt_dynamics_px4_ctbr::groundElevationM(double lon, double lat, int ref, double dt_s)
{
    if (!ground_.ground_contact_use_elevation_service) {
        ground_elevation_m_ = ref == 1 ? 0.0 : ground_.ground_contact_default_elevation_m;
        ground_elevation_valid_ = true;
        ground_elevation_source_ = ref == 1
            ? QStringLiteral("relative_ref")
            : QStringLiteral("configured_default");
        ground_elevation_error_.clear();
        return ground_elevation_m_;
    }

    const double elapsed_dt_s = std::max(0.0, finiteOr(dt_s, 0.0));
    ground_elevation_query_elapsed_s_ += elapsed_dt_s;

    Px4CtbrElevationCoordinator& coordinator = px4CtbrElevationCoordinator();
    coordinator.poll(0);

    const QString sample_id = groundElevationSampleId();
    Px4CtbrGroundElevationSample sample;
    if (coordinator.sampleFor(sample_id, sample) && sample.seen) {
        if (sample.valid) {
            ground_elevation_m_ = sample.elevation_m;
            ground_elevation_valid_ = true;
            ground_elevation_source_ = sample.source.isEmpty()
                ? QStringLiteral("elevation_batch")
                : sample.source;
            ground_elevation_error_.clear();
            elevation_connect_failed_ = false;
        } else {
            ground_elevation_valid_ = false;
            ground_elevation_error_ = sample.error.isEmpty()
                ? QStringLiteral("invalid_elevation")
                : sample.error;
        }
    }

    if (ground_elevation_query_elapsed_s_ >= ground_.ground_contact_elevation_query_interval_s) {
        ground_elevation_query_elapsed_s_ = 0.0;
        if (!coordinator.enqueue(sample_id,
                                 lon,
                                 lat,
                                 ground_.ground_contact_elevation_batch_resolution,
                                 ground_.ground_contact_elevation_timeout_ms)) {
            ground_elevation_valid_ = false;
            ground_elevation_error_ = coordinator.lastError().isEmpty()
                ? QStringLiteral("environment_service_unavailable")
                : coordinator.lastError();
            elevation_connect_failed_ = true;
        }
    }

    return ground_elevation_m_;
}

void iagnt_dynamics_px4_ctbr::applyGroundContact(double& lon,
                                                 double& lat,
                                                 double& hgt,
                                                 int& ref,
                                                 double& roll,
                                                 double& pitch,
                                                 double& azimuth,
                                                 double dt_s)
{
    if (isTerminated() || !ground_.crash_on_ground_contact) {
        return;
    }

    const double ground_elevation_m = groundElevationM(lon, lat, ref, dt_s);
    const double fallback_ground_elevation_m = ref == 1
        ? 0.0
        : ground_.ground_contact_default_elevation_m;
    const Px4CtbrAeroState aero = model_.aeroState();
    const bool descending = model_.verticalSpeedDownMps() > 0.5;
    const bool loss_control_contact = descending
        && (aero.envelope_state == FlightEnvelopeState::Stall
            || aero.envelope_state == FlightEnvelopeState::DeepStall
            || aero.envelope_state == FlightEnvelopeState::Spin
            || aero.envelope_state == FlightEnvelopeState::Impact);
    const bool hard_descent_contact = model_.verticalSpeedDownMps()
        > ground_.ground_contact_crash_down_speed_mps;
    const bool use_sampled_ground_for_contact = ground_elevation_valid_
        && (ref != 1 || loss_control_contact || hard_descent_contact);
    const double contact_ground_elevation_m = use_sampled_ground_for_contact
        ? ground_elevation_m
        : fallback_ground_elevation_m;

    if (hgt > contact_ground_elevation_m + ground_.ground_contact_margin_m) {
        model_.clearCrashOutcome();
        return;
    }

    CrashOutcome outcome = model_.evaluateCrashContact(contact_ground_elevation_m, roll, pitch);
    if (outcome.severity != CrashSeverity::SafeLanding) {
        outcome.ground_elevation_m = contact_ground_elevation_m;
        markCrashed(lon, lat, hgt, ref, contact_ground_elevation_m, roll, pitch, azimuth, outcome);
        hgt = contact_ground_elevation_m;
        return;
    }

    applySafeGroundContact(lon, lat, hgt, ref, roll, pitch, azimuth, contact_ground_elevation_m);
}

bool iagnt_dynamics_px4_ctbr::shouldCrashOnGroundContact(double roll, double pitch) const
{
    const bool hard_vertical_contact = model_.verticalSpeedDownMps()
        > ground_.ground_contact_crash_down_speed_mps;
    const bool hard_horizontal_contact = model_.horizontalSpeedMps()
        > ground_.ground_contact_crash_horizontal_speed_mps;
    const bool unstable_attitude = std::fabs(roll) > ground_.ground_contact_safe_tilt_deg
        || std::fabs(pitch) > ground_.ground_contact_safe_tilt_deg;

    return hard_vertical_contact || hard_horizontal_contact || unstable_attitude;
}

void iagnt_dynamics_px4_ctbr::applySafeGroundContact(double& lon,
                                                     double& lat,
                                                     double& hgt,
                                                     int& ref,
                                                     double& roll,
                                                     double& pitch,
                                                     double& azimuth,
                                                     double ground_elevation_m)
{
    model_.constrainToAltitudeFloor(ground_elevation_m);
    if (zero_thrust_stall_active_) {
        zero_thrust_stall_active_ = false;
        wind_stall_active_ = false;
        current_input_ = {};
        model_.setInput(current_input_);
        model_.stopMotion();
        current_mode_ = Idle;
    }
    model_.toOutput(lon, lat, hgt, ref, roll, pitch, azimuth);

    if (this->agent()) {
        this->agent()->set_speed(model_.speedMps());
    }
}

void iagnt_dynamics_px4_ctbr::markCrashed(double lon,
                                          double lat,
                                          double& hgt,
                                          int ref,
                                          double ground_elevation_m,
                                          double roll,
                                          double pitch,
                                          double azimuth,
                                          const CrashOutcome& outcome)
{
    CrashOutcome crash = outcome;
    const Px4CtbrAeroState aero = model_.aeroState();
    const QString contextual_loss_control_mode = lossControlModeName(aero);
    if (crash.loss_control_mode.isEmpty()
        || (crash.loss_control_mode == QStringLiteral("none")
            && contextual_loss_control_mode != QStringLiteral("none"))) {
        crash.loss_control_mode = contextual_loss_control_mode;
    }
    crash.configured_glide_speed_mps = configuredGlideSpeedMps(crash.loss_control_mode);
    if (crash.ground_speed_mps <= 0.0) {
        crash.ground_speed_mps = model_.speedMps();
    }
    if (crash.vertical_speed_mps <= 0.0) {
        crash.vertical_speed_mps = model_.verticalSpeedDownMps();
    }
    if (crash.horizontal_speed_mps <= 0.0) {
        crash.horizontal_speed_mps = model_.horizontalSpeedMps();
    }
    if (crash.impact_speed_mps <= 0.0) {
        crash.impact_speed_mps = std::sqrt(
            crash.horizontal_speed_mps * crash.horizontal_speed_mps
            + crash.vertical_speed_mps * crash.vertical_speed_mps);
    }
    if (crash.impact_energy_j <= 0.0 && crash.impact_speed_mps > 0.0) {
        crash.impact_energy_j = 0.5 * cfg_.mass_kg
            * crash.impact_speed_mps * crash.impact_speed_mps;
    }
    if (crash.angular_rate_norm_radps <= 0.0) {
        crash.angular_rate_norm_radps = model_.angularRateNormRadps();
    }

    crashed_ = true;
    zero_thrust_stall_active_ = false;
    wind_stall_active_ = false;
    hgt = ground_elevation_m;
    writeCurrent(lon, lat, hgt, ref, roll, pitch, azimuth);
    current_input_ = {};
    model_.setInput(current_input_);
    model_.stopMotion();
    current_mode_ = Idle;
    if (this->agent()) {
        this->agent()->set_speed(0.0);
        this->agent()->set_lifespan_status(iagnt::Instagent::E_LIFESPAN_STATUS_INVALID_STOP_STEP);
    }

    QJsonObject crash_info;
    crash_info.insert("event", "ground_contact_crash");
    crash_info.insert("source", native_plugin_name_);
    crash_info.insert("cause", crash.cause);
    crash_info.insert("severity", crashSeverityName(crash.severity));
    crash_info.insert("lossControlMode", crash.loss_control_mode);
    crash_info.insert("configuredGlideSpeedMps", crash.configured_glide_speed_mps);
    crash_info.insert("groundSpeedMps", crash.ground_speed_mps);
    crash_info.insert("impactSpeedMps", crash.impact_speed_mps);
    crash_info.insert("impactEnergyJ", crash.impact_energy_j);
    crash_info.insert("verticalSpeedMps", crash.vertical_speed_mps);
    crash_info.insert("horizontalSpeedMps", crash.horizontal_speed_mps);
    crash_info.insert("angularRateNormRadps", crash.angular_rate_norm_radps);
    crash_info.insert("groundElevationM", ground_elevation_m);
    crash_info.insert("position", QJsonObject{
                                      {"lon", lon},
                                      {"lat", lat},
                                      {"hgt", hgt},
                                      {"ref", ref}
                                  });
    crash_info.insert("attitude", QJsonObject{
                                      {"roll", roll},
                                      {"pitch", pitch},
                                      {"azimuth", azimuth}
                                  });
    logDiagnostics(QStringLiteral("ground_contact_crash"), 0.0, true, &crash);
    emit sig_dynamics_quit(crash_info);
}

QString iagnt_dynamics_px4_ctbr::lossControlModeName(const Px4CtbrAeroState& aero) const
{
    switch (aero.envelope_state) {
    case FlightEnvelopeState::Stall:
        return QStringLiteral("dynamic_stall");
    case FlightEnvelopeState::DeepStall:
        return QStringLiteral("dynamic_deep_stall");
    case FlightEnvelopeState::Spin:
        return QStringLiteral("dynamic_spin");
    default:
        break;
    }

    if (zero_thrust_stall_active_ || wind_stall_active_) {
        return QStringLiteral("recovery_glide");
    }

    switch (aero.envelope_state) {
    case FlightEnvelopeState::Impact:
        return QStringLiteral("impact");
    case FlightEnvelopeState::Recovery:
        return QStringLiteral("recovery_glide");
    case FlightEnvelopeState::Normal:
    case FlightEnvelopeState::PreStall:
    default:
        break;
    }
    return QStringLiteral("none");
}

QString iagnt_dynamics_px4_ctbr::waypointGuidancePhaseName(WaypointGuidancePhase phase) const
{
    switch (phase) {
    case WaypointGuidancePhase::Idle:
        return QStringLiteral("idle");
    case WaypointGuidancePhase::TakingOff:
        return QStringLiteral("taking_off");
    case WaypointGuidancePhase::EnRoute:
        return QStringLiteral("en_route");
    case WaypointGuidancePhase::Holding:
        return QStringLiteral("holding");
    case WaypointGuidancePhase::Landing:
        return QStringLiteral("landing");
    case WaypointGuidancePhase::OrbitCapture:
        return QStringLiteral("orbit_capture");
    case WaypointGuidancePhase::Orbiting:
        return QStringLiteral("orbiting");
    case WaypointGuidancePhase::Complete:
        return QStringLiteral("complete");
    }

    return QStringLiteral("unknown");
}

double iagnt_dynamics_px4_ctbr::configuredGlideSpeedMps(const QString& loss_control_mode) const
{
    if (loss_control_mode != QStringLiteral("recovery_glide")
        && loss_control_mode != QStringLiteral("recoverable_glide")) {
        return 0.0;
    }
    if (wind_stall_active_) {
        return wind_.fixed_wing_wind_stall_glide_speed_mps;
    }
    if (zero_thrust_stall_active_) {
        return ctl_.zero_thrust_recovery_glide_speed_mps;
    }
    return 0.0;
}

void iagnt_dynamics_px4_ctbr::logDiagnostics(const QString& event,
                                             double dt_s,
                                             bool force,
                                             const CrashOutcome* crash_override)
{
    const bool log_enabled = diagnostic_log_enabled_ || px4CtbrDiagLogEnabled();
    if (!log_enabled) {
        return;
    }

    const double elapsed_dt_s = std::max(0.0, finiteOr(dt_s, 0.0));
    diagnostic_log_elapsed_s_ += elapsed_dt_s;
    const Px4CtbrAeroState aero = model_.aeroState();
    const CrashOutcome crash = crash_override ? *crash_override : model_.crashOutcome();
    const bool envelope_changed = aero.envelope_state != last_logged_envelope_state_;
    const bool crash_changed = crash.severity != last_logged_crash_severity_;
    if (!force
        && !envelope_changed
        && !crash_changed
        && diagnostic_log_elapsed_s_ < diagnostic_log_interval_s_) {
        return;
    }

    diagnostic_log_elapsed_s_ = 0.0;
    last_logged_envelope_state_ = aero.envelope_state;
    last_logged_crash_severity_ = crash.severity;

    const Px4CtbrInput requested = model_.lastRequestedInput();
    const Px4CtbrInput effective = model_.lastEffectiveInput();
    const double vertical_speed_mps = crash_override
        ? crash.vertical_speed_mps
        : std::max(0.0, finiteOr(model_.verticalSpeedDownMps(), 0.0));
    const QString loss_control_mode = crash_override && !crash.loss_control_mode.isEmpty()
        ? crash.loss_control_mode
        : lossControlModeName(aero);
    const double configured_glide_speed_mps = crash_override
        ? crash.configured_glide_speed_mps
        : configuredGlideSpeedMps(loss_control_mode);
    const double ground_speed_mps = crash_override
        ? crash.ground_speed_mps
        : model_.speedMps();
    const double horizontal_speed_mps = crash_override
        ? crash.horizontal_speed_mps
        : model_.horizontalSpeedMps();
    const double impact_speed_mps = (crash_override || crash.severity != CrashSeverity::None)
        ? crash.impact_speed_mps
        : 0.0;
    const double impact_energy_j = (crash_override || crash.severity != CrashSeverity::None)
        ? crash.impact_energy_j
        : 0.0;
    const double angular_rate_norm_radps = crash_override
        ? crash.angular_rate_norm_radps
        : model_.angularRateNormRadps();
    const double sim_time_s = this->agent() ? this->agent()->runtime_t() : 0.0;
    const double agl_m = current_hgt_ - ground_elevation_m_;
    const QString agent_id = this->agent()
        ? QString::number(this->agent()->agentId())
        : QStringLiteral("none");
    const QString agent_name = this->agent()
        ? this->agent()->agentName()
        : QStringLiteral("none");
    double guidance_target_lon = std::numeric_limits<double>::quiet_NaN();
    double guidance_target_lat = std::numeric_limits<double>::quiet_NaN();
    double guidance_target_alt = std::numeric_limits<double>::quiet_NaN();
    double guidance_target_distance_m = std::numeric_limits<double>::quiet_NaN();
    if (waypoint_guidance_.enabled
        && !waypoint_guidance_waypoints_.empty()
        && waypoint_guidance_runtime_.phase != WaypointGuidancePhase::Complete) {
        const WaypointGuidanceWaypoint target = activeGuidanceTarget();
        guidance_target_lon = target.lon_deg;
        guidance_target_lat = target.lat_deg;
        guidance_target_alt = target.alt_m;
        guidance_target_distance_m = iagnt::InstagentUtilities::lonlat_distance(current_lon_,
                                                                                current_lat_,
                                                                                target.lon_deg,
                                                                                target.lat_deg);
    }

    QString line =
        QString("[PX4CTBR_DIAG] sim_time=%1 event=%2 agent_id=%3 agent_name=%4 test_label=%5 mode=%6 requested_thrust=%7 requested_roll_rate=%8 requested_pitch_rate=%9 requested_yaw_rate=%10 effective_thrust=%11 effective_roll_rate=%12 effective_pitch_rate=%13 effective_yaw_rate=%14 roll_deg=%15 pitch_deg=%16 yaw_deg=%17 airspeed=%18 alpha=%19 beta=%20 qbar=%21 load_factor=%22 stall_margin=%23 envelope_risk=%24 envelope_state=%25 control_authority=%26 loss_control_mode=%27 configured_glide_speed_mps=%28 ground_speed_mps=%29 horizontal_speed_mps=%30 vertical_speed_down_mps=%31 impact_speed_mps=%32 impact_energy_j=%33 angular_rate_norm=%34 agl=%35 wind_speed=%36 wind_direction=%37 zero_thrust_glide_active=%38 wind_stall_active=%39 crash_cause=%40 crash_severity=%41 airspeed_mps=%42 alpha_deg=%43 beta_deg=%44 guidance_enabled=%45 guidance_suppressed=%46 guidance_phase=%47 guidance_wp_index=%48 guidance_wp_count=%49")
            .arg(sim_time_s, 0, 'f', 3)
            .arg(event)
            .arg(agent_id)
            .arg(agent_name)
            .arg(active_test_label_.isEmpty() ? QStringLiteral("none") : active_test_label_)
            .arg(current_mode_)
            .arg(requested.thrust_norm, 0, 'f', 4)
            .arg(requested.roll_rate_radps, 0, 'f', 4)
            .arg(requested.pitch_rate_radps, 0, 'f', 4)
            .arg(requested.yaw_rate_radps, 0, 'f', 4)
            .arg(effective.thrust_norm, 0, 'f', 4)
            .arg(effective.roll_rate_radps, 0, 'f', 4)
            .arg(effective.pitch_rate_radps, 0, 'f', 4)
            .arg(effective.yaw_rate_radps, 0, 'f', 4)
            .arg(current_roll_, 0, 'f', 3)
            .arg(current_pitch_, 0, 'f', 3)
            .arg(current_azimuth_, 0, 'f', 3)
            .arg(aero.airspeed_mps, 0, 'f', 3)
            .arg(aero.alpha_rad * px4_ctbr::kRadToDeg, 0, 'f', 3)
            .arg(aero.beta_rad * px4_ctbr::kRadToDeg, 0, 'f', 3)
            .arg(aero.qbar, 0, 'f', 3)
            .arg(aero.load_factor, 0, 'f', 3)
            .arg(aero.stall_margin, 0, 'f', 3)
            .arg(aero.envelope_risk, 0, 'f', 3)
            .arg(flightEnvelopeStateName(aero.envelope_state))
            .arg(aero.control_authority, 0, 'f', 3)
            .arg(loss_control_mode)
            .arg(configured_glide_speed_mps, 0, 'f', 3)
            .arg(ground_speed_mps, 0, 'f', 3)
            .arg(horizontal_speed_mps, 0, 'f', 3)
            .arg(vertical_speed_mps, 0, 'f', 3)
            .arg(impact_speed_mps, 0, 'f', 3)
            .arg(impact_energy_j, 0, 'f', 3)
            .arg(angular_rate_norm_radps, 0, 'f', 4)
            .arg(agl_m, 0, 'f', 3)
            .arg(current_wind_.speed_mps, 0, 'f', 3)
            .arg(current_wind_.direction_deg, 0, 'f', 3)
            .arg(zero_thrust_stall_active_ ? QStringLiteral("true") : QStringLiteral("false"))
            .arg(wind_stall_active_ ? QStringLiteral("true") : QStringLiteral("false"))
            .arg(crash.cause.isEmpty() ? QStringLiteral("none") : crash.cause)
            .arg(crashSeverityName(crash.severity))
            .arg(aero.airspeed_mps, 0, 'f', 3)
            .arg(aero.alpha_rad * px4_ctbr::kRadToDeg, 0, 'f', 3)
            .arg(aero.beta_rad * px4_ctbr::kRadToDeg, 0, 'f', 3)
            .arg(waypoint_guidance_.enabled ? QStringLiteral("true") : QStringLiteral("false"))
            .arg(waypoint_guidance_suppressed_ ? QStringLiteral("true") : QStringLiteral("false"))
            .arg(waypointGuidancePhaseName(waypoint_guidance_runtime_.phase))
            .arg(waypoint_guidance_runtime_.waypoint_index)
            .arg(static_cast<int>(waypoint_guidance_waypoints_.size()));
    line += QString(" lon=%1 lat=%2 hgt=%3 ref=%4 target_lon=%5 target_lat=%6 target_alt=%7 target_distance_m=%8 orbit_radius_m=%9 terminal_orbit_alt_m=%10 diag_interval_s=%11 ground_elevation_m=%12 ground_elevation_valid=%13 ground_elevation_source=%14 ground_elevation_error=%15 ground_elevation_batch_res=%16")
                .arg(current_lon_, 0, 'f', 8)
                .arg(current_lat_, 0, 'f', 8)
                .arg(current_hgt_, 0, 'f', 3)
                .arg(current_ref_)
                .arg(guidance_target_lon, 0, 'f', 8)
                .arg(guidance_target_lat, 0, 'f', 8)
                .arg(guidance_target_alt, 0, 'f', 3)
                .arg(guidance_target_distance_m, 0, 'f', 3)
                .arg(waypoint_guidance_.orbit_radius_m, 0, 'f', 3)
                .arg(waypoint_guidance_runtime_.terminal_orbit_alt_m, 0, 'f', 3)
                .arg(diagnostic_log_interval_s_, 0, 'f', 3)
                .arg(ground_elevation_m_, 0, 'f', 3)
                .arg(ground_elevation_valid_ ? QStringLiteral("true") : QStringLiteral("false"))
                .arg(ground_elevation_source_.isEmpty() ? QStringLiteral("none") : ground_elevation_source_)
                .arg(ground_elevation_error_.isEmpty() ? QStringLiteral("none") : ground_elevation_error_)
                .arg(ground_.ground_contact_elevation_batch_resolution);
    appendPx4CtbrDiagLog(line, diagnostic_log_enabled_);
}

void iagnt_dynamics_px4_ctbr::capturePrevFromCurrent()
{
    prev_lon_ = current_lon_;
    prev_lat_ = current_lat_;
    prev_hgt_ = current_hgt_;
    prev_ref_ = current_ref_;
    prev_roll_ = current_roll_;
    prev_pitch_ = current_pitch_;
    prev_azimuth_ = current_azimuth_;
}

void iagnt_dynamics_px4_ctbr::writeCurrentFromModel()
{
    model_.toOutput(current_lon_,
                    current_lat_,
                    current_hgt_,
                    current_ref_,
                    current_roll_,
                    current_pitch_,
                    current_azimuth_);
}

void iagnt_dynamics_px4_ctbr::writeCurrent(double lon,
                                           double lat,
                                           double hgt,
                                           int ref,
                                           double roll,
                                           double pitch,
                                           double azimuth)
{
    current_lon_ = lon;
    current_lat_ = lat;
    current_hgt_ = hgt;
    current_ref_ = ref;
    current_roll_ = roll;
    current_pitch_ = pitch;
    current_azimuth_ = azimuth;
}

bool iagnt_dynamics_px4_ctbr::isTerminated() const
{
    return crashed_ || wind_lost_control_;
}
