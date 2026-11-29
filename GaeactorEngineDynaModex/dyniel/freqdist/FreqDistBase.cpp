#include "FreqDistBase.h"
#include "FreqDistCommon.h"
#include "GaeaVariable.h"
#include "head_define.h"
namespace frqdst {

FreqDistBase::FreqDistBase(QObject *parent)
    : QObject{parent}
{
}

void FreqDistBase::initialize()
{

}

FreqDistBase &FreqDistBase::update(const QString &varname, const QString &value)
{
    this->string_map_[varname] = value;
    return *this;
}

FreqDistBase &FreqDistBase::update(const QString &varname, int value)
{
    this->int_map_[varname] = value;
    return *this;
}

FreqDistBase &FreqDistBase::update(const QString &varname, double value)
{
    this->double_map_[varname] = value;
    return *this;
}

FreqDistBase &FreqDistBase::update(const QString &varname, const arma::ivec &ivalues)
{
    this->ivec_map_[varname] = ivalues;
    return *this;
}

FreqDistBase &FreqDistBase::update(const QString &varname, const arma::vec &values)
{
    this->vec_map_[varname] = values;
    return *this;
}

void FreqDistBase::load_config_from_json(const QString &plugin_name)
{
    auto plugin_json_file_path = frqdst::FreqDistCommon::get_freqdist_json_path(plugin_name);
    auto json = frqdst::FreqDistCommon::read_json_file_object(plugin_json_file_path);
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


FreqDistBase & FreqDistBase::get(const QString &varname, QString &value, const QString &defaultValue)
{
    if (this->string_map_.contains(varname)) {
        value = this->string_map_[varname];
    } else {
        value = defaultValue;
    }
    return *this;
}

FreqDistBase & FreqDistBase::get(const QString &varname, int &value, const int defaultValue)
{
    if (this->int_map_.contains(varname)) {
        value = this->int_map_[varname];
    } else {
        value = defaultValue;
    }
    return *this;
}

FreqDistBase & FreqDistBase::get(const QString &varname, double &value, const double defaultValue)
{
    if (this->double_map_.contains(varname)) {
        value = this->double_map_[varname];
    } else {
        value = defaultValue;
    }
    return *this;
}

FreqDistBase & FreqDistBase::get(const QString &varname, arma::ivec &ivalues, const arma::ivec &defaultValue)
{
    if (this->ivec_map_.contains(varname)) {
        ivalues = this->ivec_map_[varname];
    } else {
        ivalues = defaultValue;
    }
    return *this;
}

FreqDistBase & FreqDistBase::get(const QString &varname, arma::vec &values, const arma::vec &defaultValue)
{
    if (this->vec_map_.contains(varname)) {
        values = this->vec_map_[varname];
    } else {
        values = defaultValue;
    }
    return *this;
}




}


