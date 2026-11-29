#include "propagator_fsppgtl_p2p.h"

propagator_fsppgtl_p2p::propagator_fsppgtl_p2p(QObject *parent)
    : ppgt::PropagatorBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

propagator_fsppgtl_p2p::~propagator_fsppgtl_p2p()
{
}

ppgt::PropagatorBase *propagator_fsppgtl_p2p::create_plugin(QObject *parent)
{
    propagator_fsppgtl_p2p* t(new propagator_fsppgtl_p2p(parent));
    return t;
}

double propagator_fsppgtl_p2p::get_loss_in_dB(double distkm0)
{
    auto freq = this->freq_in_Hz;
    // freq Hz to MHz
    auto f = freq / 1E6;
    // distance natually in km
    auto distkm = distkm0 > 0.0 ? distkm0 : this->compute_bigcircle_distance();
    distkm = this->compute_env_scaled_distance(distkm);
    // Lbf = 32.45 + 20 * log10(f) + 20 * log10(distkm); in dB
    auto Lbf = 32.45 + 20 * std::log10(f) + 20 * std::log10(distkm);
    return Lbf;
}

