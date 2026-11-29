#include "propagator_fsppgtl_p2area.h"

propagator_fsppgtl_p2area::propagator_fsppgtl_p2area(QObject *parent)
    : ppgt::PropagatorBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

propagator_fsppgtl_p2area::~propagator_fsppgtl_p2area()
{
}

ppgt::PropagatorBase *propagator_fsppgtl_p2area::create_plugin(QObject *parent)
{
    propagator_fsppgtl_p2area* t(new propagator_fsppgtl_p2area(parent));
    return t;
}

double propagator_fsppgtl_p2area::get_loss_in_dB(double distkm0)
{
    // get frequency
    auto freq = this->freq_in_Hz;
    auto f = freq / 1E9; // in GHz
    auto distkm = distkm0 > 0.0 ? distkm0 : this->compute_bigcircle_distance();
    distkm = this->compute_env_scaled_distance(distkm);
    distkm = distkm <= 1E-5 ? 1.0 : distkm;
    auto pwrkw = 0.0;
    this->get("Pt", pwrkw, 1.0);
    auto emvm = 173.0 * std::sqrt(pwrkw) / distkm;
    // V/M to uV/m
    auto E = emvm * 1E6;
    // uV/m to dBuV/m
    E = 20 * std::log10(E);
    // Power kW to W
    auto Pt = pwrkw * 1E3;
    // W to dBW
    Pt = 10 * std::log10(Pt);
    // Lbf = Pt - E + 20 * log(f) + 167.2; in dB
    auto Lbf = Pt - E + 20 * std::log10(f) + 167.2;
    return Lbf;
}

