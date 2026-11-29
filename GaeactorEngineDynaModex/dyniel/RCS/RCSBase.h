#ifndef RCSBASE_H
#define RCSBASE_H

#include <QObject>
#include <armadillo>
#include <QMutex>
#include "RCS_export_globals.h"
#include <QHash>
#include <QJsonObject>
#include <QJsonArray>

namespace rcsmdl {


class RCS_EXPORT RCSBase : public QObject
{
    Q_OBJECT
public:
    explicit RCSBase(QObject *parent = nullptr);

    virtual void initialize();

    RCSBase& update(const QString& varname, const QString& value);
    RCSBase& update(const QString& varname, int value);
    RCSBase& update(const QString& varname, double value);
    RCSBase& update(const QString& varname, const arma::ivec& ivalues);
    RCSBase& update(const QString& varname, const arma::vec& values);

    void load_runtime_config(const QString& cfgjsonobjectstr);

    virtual quint8 plugin_index();

    /**
     * @brief get_rcs_simple
     * 计算简化的RCS值
     * @return 计算简化的RCS值
     */
    virtual double get_rcs_simple() = 0;

 public:

    void load_config_from_json(const QString& plugin_name);

    RCSBase& get(const QString& varname, QString& value, const QString& defaultValue = "");
    RCSBase& get(const QString& varname, int& value, const int defaultValue = 0);
    RCSBase& get(const QString& varname, double& value, const double defaultValue = 0.0);
    RCSBase& get(const QString& varname, arma::ivec& ivalues, const arma::ivec& defaultValue = {});
    RCSBase& get(const QString& varname, arma::vec& values, const arma::vec& defaultValue = {});

private:

    void load_config_from_json_core(QJsonObject jo);

protected:

    quint8 plugin_index_core();

private:

    quint8 plugin_index_ = 255;

private:

    // RCS model parameters
    QHash<QString, QString> string_map_;
    QHash<QString, int> int_map_;
    QHash<QString, double> double_map_;
    QHash<QString, arma::ivec> ivec_map_;
    QHash<QString, arma::vec> vec_map_;

};




}



#endif // RCSBASE_H
