#include "PropagatorBase.h"
#include "PropagatorCommon.h"
#include "GaeaVariable.h"
#include "head_define.h"
#include <QDateTime>
#include <QElapsedTimer>
#include <QJsonDocument>
#include <QLocalSocket>
#include <QMutexLocker>
#include <QUuid>
#include <cmath>

namespace {

constexpr int kEnvConnectTimeoutMs = 20;
constexpr int kEnvRequestTimeoutMs = 20;
constexpr int kEnvOverviewTimeoutMs = 20;
constexpr qint64 kEnvRetryBackoffMs = 1000;
constexpr qint64 kEnvOverviewRefreshMs = 1000;
constexpr double kMinDistanceKm = 1e-9;

QMutex& envRequestMutex()
{
    static QMutex mutex;
    return mutex;
}

QString envServiceName()
{
    const QString configured = QString::fromUtf8(qgetenv("GAEACTOR_ENV_SERVICE_NAME")).trimmed();
    return configured.isEmpty()
        ? QStringLiteral("gaeactor-env-svc")
        : configured;
}

qint64& envRetryAfterMs()
{
    static qint64 retryAfterMs = 0;
    return retryAfterMs;
}

qint64& envOverviewCheckedAtMs()
{
    static qint64 checkedAtMs = 0;
    return checkedAtMs;
}

bool& envOverviewHasDistanceEffects()
{
    static bool hasDistanceEffects = false;
    return hasDistanceEffects;
}

void markEnvRequestFailed()
{
    envRetryAfterMs() = QDateTime::currentMSecsSinceEpoch() + kEnvRetryBackoffMs;
    envOverviewCheckedAtMs() = 0;
    envOverviewHasDistanceEffects() = false;
}

QJsonObject requestEnvService(const QString& method, const QJsonObject& params, int timeoutMs)
{
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    if (nowMs < envRetryAfterMs()) {
        return QJsonObject{};
    }

    QLocalSocket socket;
    socket.connectToServer(envServiceName());
    if (!socket.waitForConnected(kEnvConnectTimeoutMs)) {
        markEnvRequestFailed();
        return QJsonObject{};
    }

    const QUuid id = QUuid::createUuid();
    QJsonObject req;
    req.insert(QStringLiteral("id"), id.toString(QUuid::WithoutBraces));
    req.insert(QStringLiteral("method"), method);
    req.insert(QStringLiteral("params"), params);
    QByteArray data = QJsonDocument(req).toJson(QJsonDocument::Compact);
    data.append('\n');
    socket.write(data);
    socket.flush();

    QByteArray responseBuffer;
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < timeoutMs) {
        responseBuffer += socket.readAll();
        const int newlineIndex = responseBuffer.indexOf('\n');
        if (newlineIndex >= 0) {
            responseBuffer = responseBuffer.left(newlineIndex).trimmed();
            break;
        }

        const int remainingMs = timeoutMs - static_cast<int>(timer.elapsed());
        if (remainingMs <= 0 || !socket.waitForReadyRead(remainingMs)) {
            markEnvRequestFailed();
            return QJsonObject{};
        }
    }

    if (responseBuffer.isEmpty()) {
        markEnvRequestFailed();
        return QJsonObject{};
    }

    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(responseBuffer, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        markEnvRequestFailed();
        return QJsonObject{};
    }

    envRetryAfterMs() = 0;
    return doc.object().value("result").toObject();
}

bool hasEnvDistanceEffectsLocked()
{
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    if (nowMs < envRetryAfterMs()) {
        return false;
    }

    const qint64 checkedAtMs = envOverviewCheckedAtMs();
    if (checkedAtMs > 0 && nowMs - checkedAtMs < kEnvOverviewRefreshMs) {
        return envOverviewHasDistanceEffects();
    }

    const QJsonObject result = requestEnvService(QStringLiteral("getOverview"), QJsonObject{}, kEnvOverviewTimeoutMs);
    envOverviewCheckedAtMs() = nowMs;
    const bool ok = result.value(QStringLiteral("ok")).toBool(false);
    const int weatherCustomAreaCount = result.value(QStringLiteral("weatherCustomAreaCount")).toInt(0);
    const int buildingFeatureCount = result.value(QStringLiteral("buildingFeatureCount")).toInt(0);
    const int buildingAreaCount = result.value(QStringLiteral("buildingAreaCount")).toInt(0);
    envOverviewHasDistanceEffects() = ok &&
                                      (weatherCustomAreaCount > 0 ||
                                       buildingFeatureCount > 0 ||
                                       buildingAreaCount > 0);
    return envOverviewHasDistanceEffects();
}

QJsonObject requestPathAttenuation(const QJsonObject& params)
{
    return requestEnvService(QStringLiteral("getPathAttenuation"), params, kEnvRequestTimeoutMs);
}

}

namespace ppgt {

PropagatorBase::PropagatorBase(QObject *parent)
    : QObject{parent}
{
}

void PropagatorBase::initialize()
{

}

quint8 PropagatorBase::plugin_index()
{
    return this->plugin_index_core();
}

void PropagatorBase::setTransmitterLocation(double lon, double lat, double amsl)
{
    this->tLon = lon;
    this->tLat = lat;
    this->tAmsl = amsl;
    this->hasTransmitterLocation_ = true;
}

void PropagatorBase::setReceiverLocation(double lon, double lat, double amsl)
{
    this->rLon = lon;
    this->rLat = lat;
    this->rAmsl = amsl;
    this->hasReceiverLocation_ = true;
}

void PropagatorBase::setFrequency(double freq_in_Hz)
{
    if (freq_in_Hz < 1E-20) {
        freq_in_Hz = 1E-10;
    }
    this->freq_in_Hz = freq_in_Hz;
}

void PropagatorBase::setRCS(double rcs_in_sqrm)
{
    if (rcs_in_sqrm < EPSILON_12) {
        rcs_in_sqrm = EPSILON_12;
    }
    this->rcs = rcs_in_sqrm;
}

PropagatorBase &PropagatorBase::update(const QString &varname, const QString &value)
{
    this->string_map_[varname] = value;
    return *this;
}

PropagatorBase &PropagatorBase::update(const QString &varname, int value)
{
    this->int_map_[varname] = value;
    return *this;
}

PropagatorBase &PropagatorBase::update(const QString &varname, double value)
{
    this->double_map_[varname] = value;
    return *this;
}

PropagatorBase &PropagatorBase::update(const QString &varname, const arma::ivec &ivalues)
{
    this->ivec_map_[varname] = ivalues;
    return *this;
}

PropagatorBase &PropagatorBase::update(const QString &varname, const arma::vec &values)
{
    this->vec_map_[varname] = values;
    return *this;
}

void PropagatorBase::load_config_from_json(const QString &plugin_name)
{
    auto plugin_json_file_path = ppgt::PropagatorCommon::get_propagator_json_path(plugin_name);
    auto json = ppgt::PropagatorCommon::read_json_file_object(plugin_json_file_path);
    this->plugin_index_ = static_cast<quint8>(json["pluginIndex"].toInt(255));
    auto pluginVariablesJa = json["pluginVariables"].toArray();
    GaeaVariableDef tempPpgtVar(this);
    for (auto ipp = 0, npp = pluginVariablesJa.size(); ipp < npp; ++ipp) {
        auto pvarjo = pluginVariablesJa[ipp].toObject();
        tempPpgtVar.from_json(pvarjo);
        switch(tempPpgtVar.varType) {
        case GaeaVarTypeDouble: {
            // check type
            if (!tempPpgtVar.varDefault.isEmpty()) {
                this->update(tempPpgtVar.varKeyword, tempPpgtVar.varDefault[0].toDouble());
            } else {
                this->update(tempPpgtVar.varKeyword, 0.0);
            }
            break;
        }
        case GaeaVarTypeIntger: {
            // check type
            if (!tempPpgtVar.varDefault.isEmpty()) {
                this->update(tempPpgtVar.varKeyword, tempPpgtVar.varDefault[0].toInt());
            } else {
                this->update(tempPpgtVar.varKeyword, 0);
            }
            break;
        }
        case GaeaVarTypeString: {
            // check type
            if (!tempPpgtVar.varDefault.isEmpty()) {
                this->update(tempPpgtVar.varKeyword, tempPpgtVar.varDefault[0].toString());
            } else {
                this->update(tempPpgtVar.varKeyword, QString());
            }
            break;
        }
        case GaeaVarTypeIntVec: {
            // check type
            if (!tempPpgtVar.varDefault.isEmpty()) {
                auto ivalues = tempPpgtVar.varDefault;
                arma::ivec ivec(ivalues.size());
                for (auto i = 0, n = ivalues.size(); i < n; ++i) {
                    ivec(i) = ivalues[i].toInt();
                }
                this->update(tempPpgtVar.varKeyword, ivec);
            } else {
                arma::ivec iv;
                this->update(tempPpgtVar.varKeyword, iv);
            }
            break;
        }
        case GaeaVarTypeDblVec: {
            // check type
            if (!tempPpgtVar.varDefault.isEmpty()) {
                auto values = tempPpgtVar.varDefault;
                arma::vec vec(values.size());
                for (auto i = 0, n = values.size(); i < n; ++i) {
                    vec(i) = values[i].toDouble();
                }
                this->update(tempPpgtVar.varKeyword, vec);
            } else {
                arma::vec v;
                this->update(tempPpgtVar.varKeyword, v);
            }
            break;
        }
        default:
            break;
        }
    }
}

PropagatorBase& PropagatorBase::get(const QString &varname, QString &value, const QString &defaultValue)
{
    if (this->string_map_.contains(varname)) {
        value = this->string_map_[varname];
    } else {
        value = defaultValue;
    }
    return *this;
}

PropagatorBase& PropagatorBase::get(const QString &varname, int &value, const int defaultValue)
{
    if (this->int_map_.contains(varname)) {
        value = this->int_map_[varname];
    } else {
        value = defaultValue;
    }
    return *this;
}

PropagatorBase& PropagatorBase::get(const QString &varname, double &value, const double defaultValue)
{
    if (this->double_map_.contains(varname)) {
        value = this->double_map_[varname];
    } else {
        value = defaultValue;
    }
    return *this;
}

PropagatorBase& PropagatorBase::get(const QString &varname, arma::ivec &ivalues, const arma::ivec &defaultValue)
{
    if (this->ivec_map_.contains(varname)) {
        ivalues = this->ivec_map_[varname];
    } else {
        ivalues = defaultValue;
    }
    return *this;
}

PropagatorBase& PropagatorBase::get(const QString &varname, arma::vec &values, const arma::vec &defaultValue)
{
    if (this->vec_map_.contains(varname)) {
        values = this->vec_map_[varname];
    } else {
        values = defaultValue;
    }
    return *this;
}

double PropagatorBase::compute_bigcircle_distance()
{
    return ppgt::PropagatorCommon::compute_bigcircle_distance(this->tLon, this->tLat, this->rLon, this->rLat);
}

double PropagatorBase::compute_env_scaled_distance(double distkm)
{
    if (!(distkm > 0.0) || !std::isfinite(distkm)) {
        return distkm;
    }
    if (!this->hasTransmitterLocation_ || !this->hasReceiverLocation_) {
        return distkm;
    }
    if (!std::isfinite(this->tLon) || !std::isfinite(this->tLat) ||
        !std::isfinite(this->rLon) || !std::isfinite(this->rLat)) {
        return distkm;
    }

    const QJsonObject params{
        { "startLon", this->tLon },
        { "startLat", this->tLat },
        { "startAlt", this->tAmsl },
        { "endLon", this->rLon },
        { "endLat", this->rLat },
        { "endAlt", this->rAmsl }
    };

    QMutexLocker locker(&envRequestMutex());
    if (!hasEnvDistanceEffectsLocked()) {
        return distkm;
    }

    const QJsonObject result = requestPathAttenuation(params);
    const double distanceScale = result.value("distanceScale").toDouble(1.0);
    if (!(distanceScale > 0.0) || !std::isfinite(distanceScale)) {
        return distkm;
    }
    return std::max(distkm * distanceScale, kMinDistanceKm);
}

double PropagatorBase::compute_power_resident(double Lbf_in_dB, double power0)
{
    return power0 * std::pow(10, Lbf_in_dB / -10.0);
}

quint8 PropagatorBase::plugin_index_core()
{
    return this->plugin_index_;
}





}
