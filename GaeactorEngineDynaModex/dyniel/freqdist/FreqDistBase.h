#ifndef FreqDistBase_H
#define FreqDistBase_H

#include <QObject>
#include <armadillo>
#include <QMutex>
#include "freqdist_export_globals.h"
#include <QHash>
#include <QJsonObject>
#include <QJsonArray>

namespace frqdst {


class FREQDIST_EXPORT FreqDistBase : public QObject
{
    Q_OBJECT
public:
    explicit FreqDistBase(QObject *parent = nullptr);

    virtual void initialize();

    /**
     * @brief get_freqdist_index
     * @param seedcode
     * @param timecode
     * @return
     */
    virtual int get_freqdist_index(const QString& seedcode, const qint64& timecode) = 0;

public:

    void load_config_from_json(const QString& plugin_name);


    // freqdist model parameter updates
    FreqDistBase& update(const QString& varname, const QString& value);
    FreqDistBase& update(const QString& varname, int value);
    FreqDistBase& update(const QString& varname, double value);
    FreqDistBase& update(const QString& varname, const arma::ivec& ivalues);
    FreqDistBase& update(const QString& varname, const arma::vec& values);

    // freqdist model parameter updates
    FreqDistBase& get(const QString& varname, QString& value, const QString& defaultValue = "");
    FreqDistBase& get(const QString& varname, int& value, const int defaultValue = 0);
    FreqDistBase& get(const QString& varname, double& value, const double defaultValue = 0.0);
    FreqDistBase& get(const QString& varname, arma::ivec& ivalues, const arma::ivec& defaultValue = {});
    FreqDistBase& get(const QString& varname, arma::vec& values, const arma::vec& defaultValue = {});

private:

    // freqdist model parameters
    QHash<QString, QString> string_map_;
    QHash<QString, int> int_map_;
    QHash<QString, double> double_map_;
    QHash<QString, arma::ivec> ivec_map_;
    QHash<QString, arma::vec> vec_map_;


};




}



#endif // FreqDistBase_H
