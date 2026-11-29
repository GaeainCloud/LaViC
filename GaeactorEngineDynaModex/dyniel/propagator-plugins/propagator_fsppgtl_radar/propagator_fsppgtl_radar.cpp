#include "propagator_fsppgtl_radar.h"

propagator_fsppgtl_radar::propagator_fsppgtl_radar(QObject *parent)
    : ppgt::PropagatorBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

propagator_fsppgtl_radar::~propagator_fsppgtl_radar()
{
}

ppgt::PropagatorBase *propagator_fsppgtl_radar::create_plugin(QObject *parent)
{
    propagator_fsppgtl_radar* t(new propagator_fsppgtl_radar(parent));
    return t;
}

double propagator_fsppgtl_radar::get_loss_in_dB(double distkm0)
{
    auto freq = this->freq_in_Hz;
    // freq Hz to MHz
    auto f = freq / 1E6;
    // distance natually in km
    auto distkm = distkm0 > 0.0 ? distkm0 : this->compute_bigcircle_distance();
    distkm = this->compute_env_scaled_distance(distkm);
    // get RCS from settings
    // Lbf = 103.4 + 20 * log10(f) + 40 * log10(distkm) - 10 * log10(rcs); in dB
    auto Lbf = 103.4 + 20 * std::log10(f) + 40 * std::log10(distkm) - 10 * std::log10(rcs);
    return Lbf;
}

