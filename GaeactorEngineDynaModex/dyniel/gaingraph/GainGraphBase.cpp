#include "GainGraphBase.h"
#include "GainGraphCommon.h"
#include "GaeaVariable.h"
#include "head_define.h"
namespace ggph {

GainGraphBase::GainGraphBase(QObject *parent)
    : QObject{parent}
{
}

ggph::GainGraphBase::~GainGraphBase()
{

}

void GainGraphBase::initialize()
{

}

GainGraphBase &GainGraphBase::update(const QString &varname, const QString &value)
{
    this->string_map_[varname] = value;
    return *this;
}

GainGraphBase &GainGraphBase::update(const QString &varname, int value)
{
    this->int_map_[varname] = value;
    return *this;
}

GainGraphBase &GainGraphBase::update(const QString &varname, double value)
{
    this->double_map_[varname] = value;
    return *this;
}

GainGraphBase &GainGraphBase::update(const QString &varname, const arma::ivec &ivalues)
{
    this->ivec_map_[varname] = ivalues;
    return *this;
}

GainGraphBase &GainGraphBase::update(const QString &varname, const arma::vec &values)
{
    this->vec_map_[varname] = values;
    return *this;
}

void GainGraphBase::load_runtime_config(const QString &cfgjsonobjectstr)
{
    auto json = GainGraphCommon::string_to_json_object(cfgjsonobjectstr);
    load_config_from_json_core(json);
}

quint8 GainGraphBase::plugin_index()
{
    return plugin_index_core();
}

void GainGraphBase::load_config_from_json(const QString &plugin_name)
{
    auto plugin_json_file_path = ggph::GainGraphCommon::get_GainGraph_json_path(plugin_name);
    auto json = ggph::GainGraphCommon::read_json_file_object(plugin_json_file_path);
    load_config_from_json_core(json);
}

void GainGraphBase::load_config_from_json_core(QJsonObject json)
{
    auto pluginSettingsJo = json["pluginDefaultSettings"].toObject();
    this->plugin_index_ = static_cast<quint8>(json["pluginIndex"].toInt(255));

    auto pluginVariablesJa = json["pluginVariables"].toArray();
    GaeaVariableDef tempggphVar(this);
    for (auto ipp = 0, npp = pluginVariablesJa.size(); ipp < npp; ++ipp) {
        auto pvarjo = pluginVariablesJa[ipp].toObject();
        tempggphVar.from_json(pvarjo);
        switch(tempggphVar.varType) {
        case GaeaVarTypeDouble: {
            // check type
            if (!tempggphVar.varDefault.isEmpty()) {
                this->update(tempggphVar.varKeyword, tempggphVar.varDefault[0].toDouble());
            } else {
                this->update(tempggphVar.varKeyword, 0.0);
            }
            break;
        }
        case GaeaVarTypeIntger: {
            // check type
            if (!tempggphVar.varDefault.isEmpty()) {
                this->update(tempggphVar.varKeyword, tempggphVar.varDefault[0].toInt());
            } else {
                this->update(tempggphVar.varKeyword, 0);
            }
            break;
        }
        case GaeaVarTypeString: {
            // check type
            if (!tempggphVar.varDefault.isEmpty()) {
                this->update(tempggphVar.varKeyword, tempggphVar.varDefault[0].toString());
            } else {
                this->update(tempggphVar.varKeyword, QString());
            }
            break;
        }
        case GaeaVarTypeIntVec: {
            // check type
            if (!tempggphVar.varDefault.isEmpty()) {
                auto ivalues = tempggphVar.varDefault;
                arma::ivec ivec(ivalues.size());
                for (auto i = 0, n = ivalues.size(); i < n; ++i) {
                    ivec(i) = ivalues[i].toInt();
                }
                this->update(tempggphVar.varKeyword, ivec);
            } else {
                arma::ivec iv;
                this->update(tempggphVar.varKeyword, iv);
            }
            break;
        }
        case GaeaVarTypeDblVec: {
            // check type
            if (!tempggphVar.varDefault.isEmpty()) {
                auto values = tempggphVar.varDefault;
                arma::vec vec(values.size());
                for (auto i = 0, n = values.size(); i < n; ++i) {
                    vec(i) = values[i].toDouble();
                }
                this->update(tempggphVar.varKeyword, vec);
            } else {
                arma::vec v;
                this->update(tempggphVar.varKeyword, v);
            }
            break;
        }
        default:
            break;
        }
    }
}

quint8 GainGraphBase::plugin_index_core()
{
    return this->plugin_index_;
}

GainGraphBase& GainGraphBase::get(const QString &varname, QString &value, const QString &defaultValue)
{
    if (this->string_map_.contains(varname)) {
        value = this->string_map_[varname];
    } else {
        value = defaultValue;
    }
    return *this;
}

GainGraphBase& GainGraphBase::get(const QString &varname, int &value, const int defaultValue)
{
    if (this->int_map_.contains(varname)) {
        value = this->int_map_[varname];
    } else {
        value = defaultValue;
    }
    return *this;
}

GainGraphBase& GainGraphBase::get(const QString &varname, double &value, const double defaultValue)
{
    if (this->double_map_.contains(varname)) {
        value = this->double_map_[varname];
    } else {
        value = defaultValue;
    }
    return *this;
}

GainGraphBase& GainGraphBase::get(const QString &varname, arma::ivec &ivalues, const arma::ivec &defaultValue)
{
    if (this->ivec_map_.contains(varname)) {
        ivalues = this->ivec_map_[varname];
    } else {
        ivalues = defaultValue;
    }
    return *this;
}

GainGraphBase& GainGraphBase::get(const QString &varname, arma::vec &values, const arma::vec &defaultValue)
{
    if (this->vec_map_.contains(varname)) {
        values = this->vec_map_[varname];
    } else {
        values = defaultValue;
    }
    return *this;
}








}


