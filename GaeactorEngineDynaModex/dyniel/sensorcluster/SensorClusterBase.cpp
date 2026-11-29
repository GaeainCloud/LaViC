#include "SensorClusterBase.h"
#include "ConnectionGraph.h"
#include "InstFieldMediaGlobals.h"
#include "PropagatorFactory.h"
#include "FreqHoppingFactory.h"
#include "SensorClusterCommon.h"
#include "GainGraphFactory.h"
#include "InstagentUtilities.h"

namespace snscr {

SensorClusterBase::SensorClusterBase(QObject *parent)
    : QObject{parent},
    m_pSensorFusionUnitBase(nullptr)
{

}

void SensorClusterBase::initialize(const quint64& agnt_bid,
                                const quint64& sensor_modsig_id,
                                const quint64& _sensorClusterId,
                                SensorFusionUnitBase *_pSensorFusionUnitBase,
                                const QJsonObject& sensorCorePluginSettings)
{
    this->agnt_bid_ = agnt_bid;
    this->sensor_modsig_id_ = sensor_modsig_id;
    this->m_sensorClusterId = _sensorClusterId;
    this->m_pSensorFusionUnitBase = _pSensorFusionUnitBase;
    this->echosense_conn_list_valid.clear();
    this->interference_conn_list_valid.clear();
    this->suppression_conn_list_valid.clear();

    this->echosense_conn_list_invalid.clear();
    this->interference_conn_list_invalid.clear();
    this->suppression_conn_list_invalid.clear();
    this->m_sensorCorePluginSettings = sensorCorePluginSettings;
}

void SensorClusterBase::inputCmd(const QString &cmdinfotype, const QJsonObject &cmdPluginSettings)
{

}

const quint64& SensorClusterBase::agnt_bid() const
{
    return agnt_bid_;
}

const quint64& SensorClusterBase::sensor_modsig_id() const
{
    return sensor_modsig_id_;
}

const quint64 &SensorClusterBase::sensorCoreId() const
{
    return m_sensorClusterId;
}

const QJsonObject &SensorClusterBase::sensorCorePluginSettings() const
{
    return m_sensorCorePluginSettings;
}

const double SensorClusterBase::jsr(gaeacomm::SensingConnection *jsc,
                                    gaeacomm::SensingConnection *ssc)
{
    auto pwr_sig = 1.0;
    auto pwr_jam = 0.0;
    // 统一的时间信号
    auto timecode = QDateTime::currentMSecsSinceEpoch();
    // 提取信号场的跳频信息
    auto frqhp_ssc = get_freqhopping_or_create(ssc->modsig_, ssc->frq_dst_);
    auto frqspc_ssc = frqhp_ssc->probe_frequency(timecode);
    // 提取干扰场的跳频信息
    auto frqhp_jsc = get_freqhopping_or_create(jsc->modsig_, jsc->frq_dst_);
    auto frqspc_jsc = frqhp_jsc->probe_frequency(timecode);
    // 更新频率重叠状态，检查信号是否可以被干扰信号覆盖
    auto isFreqSiginFreqJam = frqdst::FreqHoppingBase::check_freqA_in_freqB(frqspc_ssc, frqspc_jsc);

    if (!isFreqSiginFreqJam) {
        return 0.0;
    }

    if (ssc->frq_usg_ == ifldmd::WAVE_PTY_USAGE_ECHOSENSE) {

        auto propagator = get_propagator_or_create(ssc->modsig_, ssc->ppgt_mdl_);

        auto frq = std::get<frqdst::FSI_FREQUENCY>(frqspc_ssc);
        propagator->setFrequency(frq);
        propagator->setTransmitterLocation(ssc->alon_,
                                           ssc->alat_,
                                           ssc->ahgt_);
        propagator->setReceiverLocation(ssc->blon_,
                                        ssc->blat_,
                                        ssc->ahgt_);
        propagator->setRCS(snscr::SensorClusterCommon::get_swelling_iii_rcs(1.0));
        auto loss = -fabs(propagator->get_loss_in_dB());

        auto power_after_loss = ssc->pwr0_watts_ * std::pow(10.0, loss / 10.0);
        pwr_sig = std::move(power_after_loss);

        if (pwr_sig < 1E-30) {
            // 信号功率太小了，以至于干信比可能会无意义
            return 0.0;
        }
    }

    if (jsc->frq_usg_ == ifldmd::WAVE_PTY_USAGE_INTFERNCE
        ||
        jsc->frq_usg_ == ifldmd::WAVE_PTY_USAGE_SUPRESSOR) {

        auto propagator = get_propagator_or_create(jsc->modsig_, jsc->ppgt_mdl_);

        auto gaingraph = get_gaingraph_or_create(jsc->modsig_, jsc->gaingraph_);


        auto frq_jam = std::get<frqdst::FSI_FREQUENCY>(frqspc_jsc);
        propagator->setFrequency(frq_jam);
        propagator->setTransmitterLocation(jsc->alon_,
                                           jsc->alat_,
                                           jsc->ahgt_);
        propagator->setReceiverLocation(jsc->blon_,
                                        jsc->blat_,
                                        jsc->ahgt_);
        auto loss = -fabs(propagator->get_loss_in_dB());

        // 计算A和B相对位置，亦即计算被干扰目标当前是B，相对于A的位置，从而可以计算得到B对A点的增益
        auto azimuth = iagnt::InstagentUtilities::lonlat_azimuth(jsc->alon_,
                                                                 jsc->alat_,
                                                                 jsc->blon_,
                                                                 jsc->blat_);
        auto pitch = iagnt::InstagentUtilities::lonlat_pitch(jsc->alon_,
                                                             jsc->alat_,
                                                             jsc->ahgt_,
                                                             jsc->blon_,
                                                             jsc->blat_,
                                                             jsc->bhgt_);

        // 计算增益
        auto gain = gaingraph->get_gain_in_db_by_pitch_and_azimuth_in_degrees(frq_jam,
                                                                              jsc->direction_azimuth_,
                                                                              jsc->direction_pitch_,
                                                                              azimuth,
                                                                              pitch);

        // 计算增益后功率
        auto power_gained = jsc->pwr0_watts_ * std::pow(10.0, -fabs(gain) / 10.0);
        // 计算损失后功率
        auto power_after_loss = power_gained * std::pow(10.0, loss / 10.0);

        // 更新干扰功率数据
        pwr_jam = std::move(power_after_loss);
    }

    // 计算干信比数据
    return 10.0 * std::log10(pwr_jam / pwr_sig);
}

ppgt::PropagatorBase *SensorClusterBase::get_propagator_or_create(quint64 modsig, int plugin_index)
{
    if (this->propagators.contains(modsig)) {
        return this->propagators.value(modsig);
    } else {
        auto propagator = ppgt::PropagatorFactory::build_propagator_by_plugin_index(plugin_index);
        this->propagators[modsig] = propagator;
        return propagator;
    }
}

frqdst::FreqHoppingBase *SensorClusterBase::get_freqhopping_or_create(quint64 modsig, int plugin_index)
{
    if (this->freqhoppings.contains(modsig)) {
        return this->freqhoppings.value(modsig);
    } else {
        auto freqhopping = frqdst::FreqHoppingFactory::build_freqhopping_by_pluginindex_or_null(plugin_index);
        this->freqhoppings[modsig] = freqhopping;
        return freqhopping;
    }
}

ggph::GainGraphBase *SensorClusterBase::get_gaingraph_or_create(quint64 modsig, int plugin_index)
{
    if (this->gaingraphs.contains(modsig)) {
        return this->gaingraphs.value(modsig);
    } else {
        auto gaingraph = ggph::GainGraphFactory::build_gaingraph_by_index(plugin_index);
        this->gaingraphs[modsig] = gaingraph;
        return gaingraph;
    }
}



}


