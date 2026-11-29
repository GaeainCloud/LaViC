#ifndef COMMSTACKPLUGINBASE_H
#define COMMSTACKPLUGINBASE_H

#include <QObject>
#include "commcluster_export_globals.h"
#include "CommStackGlobals.h"
#include <QJsonObject>
#include <armadillo>

namespace cmmstk {

class CommStack;
class COMMCLUSTER_EXPORT CommStackPluginBase : public QObject
{
    Q_OBJECT
public:
    explicit CommStackPluginBase(QObject *parent = nullptr);

    virtual QString plugin_name() = 0;

    virtual void initialize() = 0;

    void bind_comm_stack(CommStack* comm_stack);

    CommStack *comm_stack() const;

    QJsonObject settings() const;
    void setSettings(const QJsonObject &newSettings);

    void update(const QString& varname, const QString& value);
    void update(const QString& varname, int value);
    void update(const QString& varname, double value);
    void update(const QString& varname, const arma::ivec& ivalues);
    void update(const QString& varname, const arma::vec& values);

    void get(const QString& varname, QString& value, const QString& defaultValue = "");
    void get(const QString& varname, int& value, const int defaultValue = 0);
    void get(const QString& varname, double& value, const double defaultValue = 0.0);
    void get(const QString& varname, arma::ivec& ivalues, const arma::ivec& defaultValue = {});
    void get(const QString& varname, arma::vec& values, const arma::vec& defaultValue = {});

protected:

    void load_config_from_json(const QString& plugin_name);

private:

    CommStack* comm_stack_ = nullptr;
    QJsonObject settings_;

private:

    // propagator model parameters
    QHash<QString, QString> string_map_;
    QHash<QString, int> int_map_;
    QHash<QString, double> double_map_;
    QHash<QString, arma::ivec> ivec_map_;
    QHash<QString, arma::vec> vec_map_;

};


}



#endif // COMMSTACKPLUGINBASE_H
