#include "InstSensingMediaPhysics.h"
#include <math.h>

ifldmd::InstSensingMediaPhysics::InstSensingMediaPhysics(QObject *parent)
    : QObject(nullptr)
{

}

ifldmd::InstSensingMediaPhysics::InstSensingMediaPhysics(const InstSensingMediaPhysics &other)
{
    if(this == &other)
        return;

    PARAM_wave_freq_mean_sgnfcnt = other.PARAM_wave_freq_mean_sgnfcnt;
    PARAM_wave_freq_std_dvtn_sgnfcnt = other.PARAM_wave_freq_std_dvtn_sgnfcnt;
    PARAM_wave_freq_distbtn = other.PARAM_wave_freq_distbtn;
    PARAM_wave_frequency_scale = other.PARAM_wave_frequency_scale;
    PARAM_wave_gaingraph = other.PARAM_wave_gaingraph;
    PARAM_pwr_watts = other.PARAM_pwr_watts;
    PARAM_ppgt_mdl = other.PARAM_ppgt_mdl;

    emw_type_  = other.emw_type_;
    mchw_type_ = other.mchw_type_;
    freq_dist_type_ = other.freq_dist_type_;
    freq_order_type_ = other.freq_order_type_;
    usage_type_ = other.usage_type_;
    snd_rcv_type_ = other.snd_rcv_type_;
}

ifldmd::InstSensingMediaPhysics &ifldmd::InstSensingMediaPhysics::operator =(const InstSensingMediaPhysics &other)
{
    if(this == &other)
        return *this;

    PARAM_wave_freq_mean_sgnfcnt = other.PARAM_wave_freq_mean_sgnfcnt;
    PARAM_wave_freq_std_dvtn_sgnfcnt = other.PARAM_wave_freq_std_dvtn_sgnfcnt;
    PARAM_wave_freq_distbtn = other.PARAM_wave_freq_distbtn;
    PARAM_wave_frequency_scale = other.PARAM_wave_frequency_scale;
    PARAM_wave_gaingraph = other.PARAM_wave_gaingraph;
    PARAM_pwr_watts = other.PARAM_pwr_watts;
    PARAM_ppgt_mdl = other.PARAM_ppgt_mdl;

    emw_type_  = other.emw_type_;
    mchw_type_ = other.mchw_type_;
    freq_dist_type_ = other.freq_dist_type_;
    freq_order_type_ = other.freq_order_type_;
    usage_type_ = other.usage_type_;
    snd_rcv_type_ = other.snd_rcv_type_;
    return *this;
}

bool ifldmd::InstSensingMediaPhysics::operator == (const InstSensingMediaPhysics &other)
{
    if(this == &other)
        return true;

    return (fabs(PARAM_wave_freq_mean_sgnfcnt - other.PARAM_wave_freq_mean_sgnfcnt) < (1E-7) &&
            fabs(PARAM_wave_freq_std_dvtn_sgnfcnt - other.PARAM_wave_freq_std_dvtn_sgnfcnt) < (1E-7) &&
            (PARAM_wave_freq_distbtn == other.PARAM_wave_freq_distbtn) &&
            (PARAM_wave_frequency_scale == other.PARAM_wave_frequency_scale) &&
            (PARAM_wave_gaingraph == other.PARAM_wave_gaingraph) &&
            fabs(PARAM_pwr_watts - other.PARAM_pwr_watts) < (1E-7) &&
            (PARAM_ppgt_mdl == other.PARAM_ppgt_mdl) &&
            (emw_type_  == other.emw_type_) &&
            (mchw_type_ == other.mchw_type_) &&
            (freq_dist_type_ == other.freq_dist_type_) &&
            (freq_order_type_ == other.freq_order_type_) &&
            (usage_type_ == other.usage_type_) &&
            (snd_rcv_type_ == other.snd_rcv_type_));
}

bool  ifldmd::InstSensingMediaPhysics::operator != (const InstSensingMediaPhysics &other)
{
    if(this == &other)
        return false;
    return !(fabs(PARAM_wave_freq_mean_sgnfcnt - other.PARAM_wave_freq_mean_sgnfcnt) < (1E-7) &&
            fabs(PARAM_wave_freq_std_dvtn_sgnfcnt - other.PARAM_wave_freq_std_dvtn_sgnfcnt) < (1E-7) &&
            (PARAM_wave_freq_distbtn == other.PARAM_wave_freq_distbtn) &&
            (PARAM_wave_frequency_scale == other.PARAM_wave_frequency_scale) &&
            (PARAM_wave_gaingraph == other.PARAM_wave_gaingraph) &&
            fabs(PARAM_pwr_watts - other.PARAM_pwr_watts) < (1E-7) &&
            (PARAM_ppgt_mdl == other.PARAM_ppgt_mdl) &&
            (emw_type_  == other.emw_type_) &&
            (mchw_type_ == other.mchw_type_) &&
            (freq_dist_type_ == other.freq_dist_type_) &&
            (freq_order_type_ == other.freq_order_type_) &&
            (usage_type_ == other.usage_type_) &&
            (snd_rcv_type_ == other.snd_rcv_type_));
}

void ifldmd::InstSensingMediaPhysics::from_json(const QJsonObject &jo)
{
    InstFieldMediaKeys c;
    this->usage_type_ = (WAVE_PTY_USAGE_TYPE)jo[c.key_smd_frqusage].toInt(WAVE_PTY_USAGE_UNDEFINED);
    this->emw_type_ = (WAVE_PTY_EMW_TYPE)jo[c.key_smd_emgwpty].toInt(WAVE_PTY_EMW______NOT_EMW);
    this->mchw_type_ = (WAVE_PTY_MCHW_TYPE)jo[c.key_smd_sndwpty].toInt(WAVE_PTY_MCHW_________NOT_MCHW);
    this->snd_rcv_type_ = (WAVE_PTY_SEND_RECV_TYPE)jo[c.key_smd_wavesndrcv].toInt(WAVE_PTY_SND_RCV_UNDEFINED);

    this->PARAM_wave_freq_mean_sgnfcnt = jo[c.key_smd_frqmean].toDouble(0);
    this->PARAM_wave_freq_std_dvtn_sgnfcnt = jo[c.key_smd_frqvarn].toDouble(0);
    this->PARAM_wave_freq_distbtn = jo[c.key_smd_frqdist].toInt(0);
    this->PARAM_wave_frequency_scale = jo[c.key_smd_wavescale].toInt(0);
    this->PARAM_pwr_watts = jo[c.key_smd_pwr_watts].toDouble(0);
    this->PARAM_ppgt_mdl = jo[c.key_smd_ppgt_mdl].toDouble(0);
    this->PARAM_wave_gaingraph = jo[c.key_smd_gaingraph].toInt(0);
}


void ifldmd::InstSensingMediaPhysics::to_json(QJsonObject &jo)
{
    InstFieldMediaKeys c;
    jo[c.key_smd_frqusage] = this->usage_type_;
    jo[c.key_smd_emgwpty] = this->emw_type_;
    jo[c.key_smd_sndwpty] = this->mchw_type_;
    jo[c.key_smd_wavesndrcv] = this->snd_rcv_type_;
    jo[c.key_smd_frqmean] = this->PARAM_wave_freq_mean_sgnfcnt;
    jo[c.key_smd_frqvarn] = this->PARAM_wave_freq_std_dvtn_sgnfcnt;
    jo[c.key_smd_frqdist] = this->PARAM_wave_freq_distbtn;
    jo[c.key_smd_wavescale] = this->PARAM_wave_frequency_scale;
    jo[c.key_smd_gaingraph] = this->PARAM_wave_gaingraph;
    jo[c.key_smd_pwr_watts] = this->PARAM_pwr_watts;
    jo[c.key_smd_ppgt_mdl] = this->PARAM_ppgt_mdl;
}


namespace ifldmd {
WAVE_PTY_USAGE_TYPE InstSensingMediaPhysics::usage_type() const
{
    return usage_type_;
}

void InstSensingMediaPhysics::set_usage_type(WAVE_PTY_USAGE_TYPE newUsage_type)
{
    usage_type_ = newUsage_type;
}

}
