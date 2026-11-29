#include "HeightEventBase.h"
#include "HeightEventCommon.h"
#include "GaeaVariable.h"
#include "head_define.h"
namespace hgtevt {

HeightEventBase::HeightEventBase(QObject *parent)
    : QObject{parent}
{
}

void HeightEventBase::initialize()
{

}

HeightEventBase &HeightEventBase::update(const QString &varname, const QString &value)
{
    this->string_map_[varname] = value;
    return *this;
}

HeightEventBase &HeightEventBase::update(const QString &varname, int value)
{
    this->int_map_[varname] = value;
    return *this;
}

HeightEventBase &HeightEventBase::update(const QString &varname, double value)
{
    this->double_map_[varname] = value;
    return *this;
}

HeightEventBase &HeightEventBase::update(const QString &varname, const arma::ivec &ivalues)
{
    this->ivec_map_[varname] = ivalues;
    return *this;
}

HeightEventBase &HeightEventBase::update(const QString &varname, const arma::vec &values)
{
    this->vec_map_[varname] = values;
    return *this;
}

void HeightEventBase::load_runtime_config(const QString &cfgjsonobjectstr)
{
    auto json = HeightEventCommon::string_to_json_object(cfgjsonobjectstr);
    load_config_from_json_core(json);
}

quint8 HeightEventBase::plugin_index()
{
    return plugin_index_core();
}

void HeightEventBase::load_config_from_json(const QString &plugin_name)
{
    auto plugin_json_file_path = hgtevt::HeightEventCommon::get_HeightEvent_json_path(plugin_name);
    auto json = hgtevt::HeightEventCommon::read_json_file_object(plugin_json_file_path);
    load_config_from_json_core(json);
}

void HeightEventBase::load_config_from_json_core(QJsonObject json)
{
    auto pluginSettingsJo = json["pluginDefaultSettings"].toObject();
    this->plugin_index_ = static_cast<quint8>(json["pluginIndex"].toInt(255));

    auto pluginVariablesJa = json["pluginVariables"].toArray();
    GaeaVariableDef temphgtevtVar(this);
    for (auto ipp = 0, npp = pluginVariablesJa.size(); ipp < npp; ++ipp) {
        auto pvarjo = pluginVariablesJa[ipp].toObject();
        temphgtevtVar.from_json(pvarjo);
        switch(temphgtevtVar.varType) {
        case GaeaVarTypeDouble: {
            // check type
            if (!temphgtevtVar.varDefault.isEmpty()) {
                this->update(temphgtevtVar.varKeyword, temphgtevtVar.varDefault[0].toDouble());
            } else {
                this->update(temphgtevtVar.varKeyword, 0.0);
            }
            break;
        }
        case GaeaVarTypeIntger: {
            // check type
            if (!temphgtevtVar.varDefault.isEmpty()) {
                this->update(temphgtevtVar.varKeyword, temphgtevtVar.varDefault[0].toInt());
            } else {
                this->update(temphgtevtVar.varKeyword, 0);
            }
            break;
        }
        case GaeaVarTypeString: {
            // check type
            if (!temphgtevtVar.varDefault.isEmpty()) {
                this->update(temphgtevtVar.varKeyword, temphgtevtVar.varDefault[0].toString());
            } else {
                this->update(temphgtevtVar.varKeyword, QString());
            }
            break;
        }
        case GaeaVarTypeIntVec: {
            // check type
            if (!temphgtevtVar.varDefault.isEmpty()) {
                auto ivalues = temphgtevtVar.varDefault;
                arma::ivec ivec(ivalues.size());
                for (auto i = 0, n = ivalues.size(); i < n; ++i) {
                    ivec(i) = ivalues[i].toInt();
                }
                this->update(temphgtevtVar.varKeyword, ivec);
            } else {
                arma::ivec iv;
                this->update(temphgtevtVar.varKeyword, iv);
            }
            break;
        }
        case GaeaVarTypeDblVec: {
            // check type
            if (!temphgtevtVar.varDefault.isEmpty()) {
                auto values = temphgtevtVar.varDefault;
                arma::vec vec(values.size());
                for (auto i = 0, n = values.size(); i < n; ++i) {
                    vec(i) = values[i].toDouble();
                }
                this->update(temphgtevtVar.varKeyword, vec);
            } else {
                arma::vec v;
                this->update(temphgtevtVar.varKeyword, v);
            }
            break;
        }
        default:
            break;
        }
    }
}

quint8 HeightEventBase::plugin_index_core()
{
    return this->plugin_index_;
}

HeightEventBase& HeightEventBase::get(const QString &varname, QString &value, const QString &defaultValue)
{
    if (this->string_map_.contains(varname)) {
        value = this->string_map_[varname];
    } else {
        value = defaultValue;
    }
    return *this;
}

HeightEventBase& HeightEventBase::get(const QString &varname, int &value, const int defaultValue)
{
    if (this->int_map_.contains(varname)) {
        value = this->int_map_[varname];
    } else {
        value = defaultValue;
    }
    return *this;
}

HeightEventBase& HeightEventBase::get(const QString &varname, double &value, const double defaultValue)
{
    if (this->double_map_.contains(varname)) {
        value = this->double_map_[varname];
    } else {
        value = defaultValue;
    }
    return *this;
}

HeightEventBase& HeightEventBase::get(const QString &varname, arma::ivec &ivalues, const arma::ivec &defaultValue)
{
    if (this->ivec_map_.contains(varname)) {
        ivalues = this->ivec_map_[varname];
    } else {
        ivalues = defaultValue;
    }
    return *this;
}

HeightEventBase& HeightEventBase::get(const QString &varname, arma::vec &values, const arma::vec &defaultValue)
{
    if (this->vec_map_.contains(varname)) {
        values = this->vec_map_[varname];
    } else {
        values = defaultValue;
    }
    return *this;
}








}


