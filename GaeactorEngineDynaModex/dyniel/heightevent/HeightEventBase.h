#ifndef HeightEventBASE_H
#define HeightEventBASE_H

#include <QObject>
#include <armadillo>
#include <QMutex>
#include "HeightEvent_export_globals.h"
#include <QHash>
#include <QJsonObject>
#include <QJsonArray>

namespace hgtevt {


class HeightEvent_EXPORT HeightEventBase : public QObject
{
    Q_OBJECT
public:
    explicit HeightEventBase(QObject *parent = nullptr);

    virtual void initialize();

    HeightEventBase& update(const QString& varname, const QString& value);
    HeightEventBase& update(const QString& varname, int value);
    HeightEventBase& update(const QString& varname, double value);
    HeightEventBase& update(const QString& varname, const arma::ivec& ivalues);
    HeightEventBase& update(const QString& varname, const arma::vec& values);

    void load_runtime_config(const QString& cfgjsonobjectstr);

    virtual quint8 plugin_index();

    /**
     * @brief is_agent_B_in_agent_A_alpha_height_scope
     * 返回当前被感知域干涉对象是否在A的场域alpha的高度干涉范畴内
     * @param alon
     * @param alat
     * @param ahgt
     * @param aref
     * @param a_scope_radius_limit
     * @param blon
     * @param blat
     * @param bhgt
     * @param bref
     * @return
     */
    virtual bool is_agent_B_in_agent_A_alpha_height_scope(double alon,
                                                          double alat,
                                                          double ahgt,
                                                          int aref,
                                                          double a_scope_radius_limit,
                                                          double blon,
                                                          double blat,
                                                          double bhgt,
                                                          int bref,
                                                          double& lower_height_limit
                                                          ) = 0;

 public:

    void load_config_from_json(const QString& plugin_name);

    HeightEventBase& get(const QString& varname, QString& value, const QString& defaultValue = "");
    HeightEventBase& get(const QString& varname, int& value, const int defaultValue = 0);
    HeightEventBase& get(const QString& varname, double& value, const double defaultValue = 0.0);
    HeightEventBase& get(const QString& varname, arma::ivec& ivalues, const arma::ivec& defaultValue = {});
    HeightEventBase& get(const QString& varname, arma::vec& values, const arma::vec& defaultValue = {});

private:

    void load_config_from_json_core(QJsonObject jo);

protected:

    quint8 plugin_index_core();

private:

    quint8 plugin_index_ = 255;

private:

    // HeightEvent model parameters
    QHash<QString, QString> string_map_;
    QHash<QString, int> int_map_;
    QHash<QString, double> double_map_;
    QHash<QString, arma::ivec> ivec_map_;
    QHash<QString, arma::vec> vec_map_;

};




}



#endif // HeightEventBASE_H
