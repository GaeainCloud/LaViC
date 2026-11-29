#ifndef PROPAGATORBASE_H
#define PROPAGATORBASE_H

#include <QObject>
#include <armadillo>
#include <QMutex>
#include "propagator_export_globals.h"
#include <QHash>
#include <QJsonObject>
#include <QJsonArray>

namespace ppgt {


class PROPAGATOR_EXPORT PropagatorBase : public QObject
{
    Q_OBJECT
public:
    explicit PropagatorBase(QObject *parent = nullptr);

    virtual void initialize();

    virtual quint8 plugin_index();

    void setTransmitterLocation(double lon, double lat, double amsl);
    void setReceiverLocation(double lon, double lat, double amsl);
    void setFrequency(double freq_in_Hz);
    void setRCS(double rcs_in_sqrm);

    PropagatorBase& update(const QString& varname, const QString& value);
    PropagatorBase& update(const QString& varname, int value);
    PropagatorBase& update(const QString& varname, double value);
    PropagatorBase& update(const QString& varname, const arma::ivec& ivalues);
    PropagatorBase& update(const QString& varname, const arma::vec& values);

    /**
     * @brief get_loss_in_dB
     * @return the Lbf of power loss in dB
     * use P_res = P_0 * 10^(Lbf / -10) to compute the power resident against the original power0
     * @param distkm0, 取值-1.0，如果取值大于0，此时直接使用distkm作为计算损失的影响值
     * @return 计算损失分贝
     */
    virtual double get_loss_in_dB(double distkm0 = -1.0) = 0;

protected:

    void load_config_from_json(const QString& plugin_name);

    PropagatorBase& get(const QString& varname, QString& value, const QString& defaultValue = "");
    PropagatorBase& get(const QString& varname, int& value, const int defaultValue = 0);
    PropagatorBase& get(const QString& varname, double& value, const double defaultValue = 0.0);
    PropagatorBase& get(const QString& varname, arma::ivec& ivalues, const arma::ivec& defaultValue = {});
    PropagatorBase& get(const QString& varname, arma::vec& values, const arma::vec& defaultValue = {});

    double compute_bigcircle_distance();
    double compute_env_scaled_distance(double distkm);

    /**
     * @brief compute_power_resident
     * given Lbf in dB, and power0 in W, compute the power resident in W
     * @param Lbf_in_dB, the free space path loss in dB
     * @param power0, the original Power in W
     * @return P_res = P0 * 10^(Lbf_in_dB / -10) in W
     */
    static double compute_power_resident(double Lbf_in_dB, double power0);

    double tLon = 0.0;
    double tLat = 0.0;
    double tAmsl = 0.0;
    bool hasTransmitterLocation_ = false;

    double rLon = 0.0;
    double rLat = 0.0;
    double rAmsl = 0.0;
    bool hasReceiverLocation_ = false;

    double freq_in_Hz = 0.0;

    /**
     * @brief rcs
     * 雷达反射截面，单位㎡
     */
    double rcs = 1.0;

protected:

    quint8 plugin_index_core();

private:

    quint8 plugin_index_ = 255;

private:

    // propagator model parameters
    QHash<QString, QString> string_map_;
    QHash<QString, int> int_map_;
    QHash<QString, double> double_map_;
    QHash<QString, arma::ivec> ivec_map_;
    QHash<QString, arma::vec> vec_map_;

};




}



#endif // PROPAGATORBASE_H
