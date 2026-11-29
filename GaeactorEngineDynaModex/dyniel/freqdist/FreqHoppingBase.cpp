#include "FreqHoppingBase.h"
#include "FreqDistCommon.h"
#include "GaeaVariable.h"
#include "head_define.h"
#include "FreqDistFactory.h"
#include <QMutexLocker>


namespace frqdst {

FreqHoppingBase::FreqHoppingBase(QObject *parent)
    : QObject{parent}
{
}

FreqHoppingBase::~FreqHoppingBase()
{

}

void FreqHoppingBase::initialize()
{

}

quint8 FreqHoppingBase::plugin_index()
{
    return this->plugin_index_core();
}

void FreqHoppingBase::reseed_prng_seedcode(const QString &seedcode)
{
    QMutexLocker lk(&prng_seedcode_mtx_);
    this->prng_seedcode_ = seedcode;
}

bool FreqHoppingBase::check_freqA_in_freqB(const FreqSpectrum &frqA, const FreqSpectrum &frqB)
{
    auto freqAcenter = std::get<FSI_FREQUENCY>(frqA);
    auto freqALowBnd = std::get<FSI_BANDWDLOW>(frqA);
    auto freqAHghBnd = std::get<FSI_BANDWDHGH>(frqA);

    auto freqBcenter = std::get<FSI_FREQUENCY>(frqB);
    auto freqBLowBnd = std::get<FSI_BANDWDLOW>(frqB);
    auto freqBHghBnd = std::get<FSI_BANDWDHGH>(frqB);

    // A centered in B
    auto a_centered =  freqAcenter >= (freqBcenter - fabs(freqBLowBnd)) && freqAcenter <= (freqBcenter + fabs(freqBHghBnd));

    // short cut return
    if (a_centered) {
        return true;
    }

    // A and B have intersection
    // A ranges from freqAcenter - fabs(freqALowBnd) to freqAcenter + fabs(freqAHghBnd)
    // B ranges from freqBcenter - fabs(freqBLowBnd) to freqBcenter + fabs(freqBHghBnd)
    // A and B have intersection if the following condition is true
    auto a_low_limit = freqAcenter - fabs(freqALowBnd);
    auto a_hgh_limit = freqAcenter + fabs(freqAHghBnd);
    auto b_low_limit = freqBcenter - fabs(freqBLowBnd);
    auto b_hgh_limit = freqBcenter + fabs(freqBHghBnd);
    auto a_b_intersection = (a_low_limit <= b_hgh_limit && a_hgh_limit >= b_low_limit);

    return a_b_intersection;
}


void FreqHoppingBase::probe_pulse_description_word(double alon, double alat,
                                                   double blon, double blat,
                                                   double pulse_ampl,
                                                   double doa,
                                                   const qint64 &timecode,
                                                   PulseDescriptionWord &PDW)
{
    PDW.bLon = blon;
    PDW.bLat = blat;
    PDW.PA = pulse_ampl;
    PDW.TOA = timecode;
    PDW.DOA = doa;
}

FreqHoppingBase &FreqHoppingBase::update(const QString &varname, const QString &value)
{
    this->string_map_[varname] = value;
    return *this;
}

FreqHoppingBase &FreqHoppingBase::update(const QString &varname, int value)
{
    this->int_map_[varname] = value;
    return *this;
}

FreqHoppingBase &FreqHoppingBase::update(const QString &varname, double value)
{
    this->double_map_[varname] = value;
    return *this;
}

FreqHoppingBase &FreqHoppingBase::update(const QString &varname, const arma::ivec &ivalues)
{
    this->ivec_map_[varname] = ivalues;
    return *this;
}

FreqHoppingBase &FreqHoppingBase::update(const QString &varname, const arma::vec &values)
{
    this->vec_map_[varname] = values;
    return *this;
}

void FreqHoppingBase::load_config_from_json(const QString &plugin_name)
{
    auto plugin_json_file_path = frqdst::FreqDistCommon::get_freqhopping_json_path(plugin_name);
    auto json = frqdst::FreqDistCommon::read_json_file_object(plugin_json_file_path);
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

    auto pluginDefaultSettingsJo = json["pluginDefaultSettings"].toObject();
    auto freqdistPluginName = pluginDefaultSettingsJo["freqdistPlugin"].toString();
    auto freqdistPluginsSettingsjo = pluginDefaultSettingsJo["freqdistPluginSettings"].toObject();
    this->freqdist_ = frqdst::FreqDistFactory::build_freqdist_or_null(freqdistPluginName, this);

    if (this->freqdist_) {
        this->freqdist_->initialize();
    }
}


FreqHoppingBase & FreqHoppingBase::get(const QString &varname, QString &value, const QString &defaultValue)
{
    if (this->string_map_.contains(varname)) {
        value = this->string_map_[varname];
    } else {
        value = defaultValue;
    }
    return *this;
}

FreqHoppingBase & FreqHoppingBase::get(const QString &varname, int &value, const int defaultValue)
{
    if (this->int_map_.contains(varname)) {
        value = this->int_map_[varname];
    } else {
        value = defaultValue;
    }
    return *this;
}

FreqHoppingBase & FreqHoppingBase::get(const QString &varname, double &value, const double defaultValue)
{
    if (this->double_map_.contains(varname)) {
        value = this->double_map_[varname];
    } else {
        value = defaultValue;
    }
    return *this;
}

FreqHoppingBase & FreqHoppingBase::get(const QString &varname, arma::ivec &ivalues, const arma::ivec &defaultValue)
{
    if (this->ivec_map_.contains(varname)) {
        ivalues = this->ivec_map_[varname];
    } else {
        ivalues = defaultValue;
    }
    return *this;
}

FreqHoppingBase & FreqHoppingBase::get(const QString &varname, arma::vec &values, const arma::vec &defaultValue)
{
    if (this->vec_map_.contains(varname)) {
        values = this->vec_map_[varname];
    } else {
        values = defaultValue;
    }
    return *this;
}

quint8 FreqHoppingBase::plugin_index_core()
{
    return this->plugin_index_;
}

QString FreqHoppingBase::prng_seedcode()
{
    QMutexLocker lk(&prng_seedcode_mtx_);
    return prng_seedcode_;
}

FreqDistBase *FreqHoppingBase::freqdist_or_null() const
{
    return freqdist_;
}




}


