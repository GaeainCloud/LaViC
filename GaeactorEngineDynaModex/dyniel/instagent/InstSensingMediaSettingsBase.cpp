#include "InstSensingMediaSettingsBase.h"
#include "InstSensingMediaTmpl.h"
#include "InstagentCommon.h"
#include "SphericalAngle.h"
#include "InstFieldMedia.h"
#include "InstSensingMediaPhysics.h"

namespace ifldmd {


InstSensingMediaSettingsBase::InstSensingMediaSettingsBase(InstSensingMediaTmpl *smdtmpl, QObject* parent)
    : QObject(nullptr)
    , sensing_mdeia_tmpl_(smdtmpl)
    , sensorCorePlugin("")
    , sensorCorePluginSettings("")
    , wave_hgtdiff_model(0)
    , wave_hgtdiff_param1(0)
    , wave_hgtdiff_param2(0)
    , physics_(new InstSensingMediaPhysics(nullptr))
{

}

InstSensingMediaSettingsBase::~InstSensingMediaSettingsBase()
{
    if(physics_)
    {
        physics_->deleteLater();
    }
}

void InstSensingMediaSettingsBase::from_json(const QJsonObject &jo)
{
    InstFieldMediaKeys c;

    this->pch_ = jo[c.key_smd_pitch].toDouble();
    this->azm_ = jo[c.key_smd_azmth].toDouble();
    this->dpch_ = jo[c.key_smd_dpitch].toDouble();
    this->dazm_ = jo[c.key_smd_dazmth].toDouble();
    this->epls_ = jo[c.key_smd_epslon].toInt();
    this->radius_ = jo[c.key_smd_radius].toDouble();

    this->sensorCorePlugin  = jo[c.key_smd_sensorCorePlugin].toString("");
    this->sensorCorePluginSettings  = jo[c.key_smd_sensorCorePluginSettings].toString("").remove(QRegExp("\\s+"));
    this->wave_hgtdiff_model  = jo[c.key_smd_wave_hgtdiff_model].toInt(0);
    this->wave_hgtdiff_param1  = jo[c.key_smd_wave_hgtdiff_param1].toInt(0);
    this->wave_hgtdiff_param2  = jo[c.key_smd_wave_hgtdiff_param2].toInt(0);

    this->physics()->from_json(jo);
}

void InstSensingMediaSettingsBase::to_json(QJsonObject &jo)
{
    InstFieldMediaKeys c;    
    jo[c.key_smd_pitch] = this->pch_;
    jo[c.key_smd_azmth] = this->azm_;
    jo[c.key_smd_dpitch] = this->dpch_;
    jo[c.key_smd_dazmth] = this->dazm_;
    jo[c.key_smd_epslon] = this->epls_;
    jo[c.key_smd_radius] = this->radius_;

    jo[c.key_smd_sensorCorePlugin] = this->sensorCorePlugin;
    jo[c.key_smd_sensorCorePluginSettings] = this->sensorCorePluginSettings;
    jo[c.key_smd_wave_hgtdiff_model] = this->wave_hgtdiff_model;
    jo[c.key_smd_wave_hgtdiff_param1] = this->wave_hgtdiff_param1;
    jo[c.key_smd_wave_hgtdiff_param2] = this->wave_hgtdiff_param2;

    this->physics()->to_json(jo);
}



InstSensingMediaTmpl *InstSensingMediaSettingsBase::sensing_media_tmpl() const
{
    return sensing_mdeia_tmpl_;
}

InstSensingMediaPhysics *InstSensingMediaSettingsBase::physics() const
{
    return physics_;
}

double InstSensingMediaSettingsBase::pch() const
{
    return pch_;
}

void InstSensingMediaSettingsBase::set_pch(const double &_pch)
{
    pch_ = _pch;
}

double InstSensingMediaSettingsBase::azm() const
{
    return azm_;
}

void InstSensingMediaSettingsBase::set_azm(const double &_azm)
{
    azm_ = _azm;
}

double InstSensingMediaSettingsBase::dpch() const
{
    return dpch_;
}

void InstSensingMediaSettingsBase::set_dpch(const double &_dpch)
{
    dpch_ = _dpch;
}

double InstSensingMediaSettingsBase::dazm() const
{
    return dazm_;
}

void InstSensingMediaSettingsBase::set_dazm(const double &_dazm)
{
    dazm_ = _dazm;
}

double InstSensingMediaSettingsBase::radius() const
{
    return radius_;
}

void InstSensingMediaSettingsBase::set_radius(const double &_radius)
{
    radius_ = _radius;
}

int InstSensingMediaSettingsBase::epls() const
{
    return epls_;
}

QString InstSensingMediaSettingsBase::getSensorCorePlugin() const
{
    return sensorCorePlugin;
}

QString InstSensingMediaSettingsBase::getSensorCorePluginSettings() const
{
    return sensorCorePluginSettings;
}

INT32 InstSensingMediaSettingsBase::getWave_hgtdiff_model() const
{
    return wave_hgtdiff_model;
}

INT32 InstSensingMediaSettingsBase::getWave_hgtdiff_param1() const
{
    return wave_hgtdiff_param1;
}

INT32 InstSensingMediaSettingsBase::getWave_hgtdiff_param2() const
{
    return wave_hgtdiff_param2;
}


double InstSensingMediaSettingsBase::get_wave_freq_mean_sgnfcnt() const
{
    return this->physics()->PARAM_wave_freq_mean_sgnfcnt;
}

double InstSensingMediaSettingsBase::get_wave_freq_std_dvtn_sgnfcnt() const
{
    return this->physics()->PARAM_wave_freq_std_dvtn_sgnfcnt;
}

INT32 InstSensingMediaSettingsBase::get_wave_freq_distbtn() const
{
    return this->physics()->PARAM_wave_freq_distbtn;
}

INT32 InstSensingMediaSettingsBase::get_wave_frequency_scale() const
{
    return this->physics()->PARAM_wave_frequency_scale;
}

UINT8 InstSensingMediaSettingsBase::get_wave_gaingraph() const
{
    return this->physics()->PARAM_wave_gaingraph;
}


double InstSensingMediaSettingsBase::get_pwr_watts() const
{
    return this->physics()->PARAM_pwr_watts;
}

double InstSensingMediaSettingsBase::get_ppgt_mdl() const
{
    return this->physics()->PARAM_ppgt_mdl;
}

WAVE_PTY_EMW_TYPE InstSensingMediaSettingsBase::get_emgwpty() const
{
    return this->physics()->emw_type_;
}

WAVE_PTY_MCHW_TYPE InstSensingMediaSettingsBase::get_sndwpty() const
{
    return this->physics()->mchw_type_;
}

WAVE_PTY_SEND_RECV_TYPE InstSensingMediaSettingsBase::get_sndrcv() const
{
    return this->physics()->snd_rcv_type_;
}

}


