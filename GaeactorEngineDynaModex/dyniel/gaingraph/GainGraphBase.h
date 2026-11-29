#ifndef GainGraphBASE_H
#define GainGraphBASE_H

#include <QObject>
#include <armadillo>
#include <QMutex>
#include "GainGraph_export_globals.h"
#include <QHash>
#include <QJsonObject>
#include <QJsonArray>

namespace ggph {


class GainGraph_EXPORT GainGraphBase : public QObject
{
    Q_OBJECT
public:
    explicit GainGraphBase(QObject *parent = nullptr);
    virtual ~GainGraphBase();
    virtual void initialize();

    GainGraphBase& update(const QString& varname, const QString& value);
    GainGraphBase& update(const QString& varname, int value);
    GainGraphBase& update(const QString& varname, double value);
    GainGraphBase& update(const QString& varname, const arma::ivec& ivalues);
    GainGraphBase& update(const QString& varname, const arma::vec& values);

    void load_runtime_config(const QString& cfgjsonobjectstr);

    virtual quint8 plugin_index();

    /**
     * @brief get_gain_by_pitch_and_azimuth_in_degrees
     * 给定俯仰角和方位角，计算增益
     * @param freq，工作频率，Hz
     * @param pitch0，俯仰角，°
     * @param azimuth0，方位角，°
     * @param dpitch，相对中心俯仰角偏移的俯仰角差，°
     * @param dazimuth，相对中心俯仰角偏移的方位角差，°
     * @return 增益值
     */
    virtual double get_gain_in_db_by_pitch_and_azimuth_in_degrees(double freqHz,
                                                                  double pitch0,
                                                                  double azimuth0,
                                                                  double dpitch,
                                                                  double dazimuth) = 0;

    /**
     * @brief get_signal_border_range
     * @param freqHz
     * @param ippgt, propagator plugin index
     * @param Pt
     * @param SNRmin, minimum detection SNR, e.g. SNRmin = 10dB
     * @param PnRef, reference noise power, e.g. 5E-15W
     */
    virtual double get_signal_border_range(double freqHz,
                                           double Pt,
                                           double SNRmin,
                                           double PnRef,
                                           int ippgt) = 0;

 public:

    void load_config_from_json(const QString& plugin_name);

    GainGraphBase& get(const QString& varname, QString& value, const QString& defaultValue = "");
    GainGraphBase& get(const QString& varname, int& value, const int defaultValue = 0);
    GainGraphBase& get(const QString& varname, double& value, const double defaultValue = 0.0);
    GainGraphBase& get(const QString& varname, arma::ivec& ivalues, const arma::ivec& defaultValue = {});
    GainGraphBase& get(const QString& varname, arma::vec& values, const arma::vec& defaultValue = {});

private:

    void load_config_from_json_core(QJsonObject jo);

protected:

    quint8 plugin_index_core();

private:

    quint8 plugin_index_ = 255;

private:

    // GainGraph model parameters
    QHash<QString, QString> string_map_;
    QHash<QString, int> int_map_;
    QHash<QString, double> double_map_;
    QHash<QString, arma::ivec> ivec_map_;
    QHash<QString, arma::vec> vec_map_;

};




}



#endif // GainGraphBASE_H
