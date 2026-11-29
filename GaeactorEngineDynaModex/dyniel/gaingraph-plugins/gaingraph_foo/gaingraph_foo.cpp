#include "gaingraph_foo.h"

gaingraph_foo::gaingraph_foo(QObject *parent)
    : ggph::GainGraphBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

gaingraph_foo::~gaingraph_foo()
{
}

ggph::GainGraphBase *gaingraph_foo::create_plugin(QObject *parent)
{
    gaingraph_foo* t(new gaingraph_foo(parent));
    return t;
}

double gaingraph_foo::get_gain_in_db_by_pitch_and_azimuth_in_degrees(double freqHz,
                                                                     double pitch0, double azimuth0,
                                                                     double pitchx, double azimuthx) {

    auto dpitch = fabs(pitchx - pitch0);
    auto dazimuth = azimuthx - azimuth0;
    if (dazimuth < 0) {
        dazimuth = 360.0 + dazimuth;
    }

//    // 峰值增益
//    auto peak_gain   = compute_subgain(0, 0);
//    // 采样增益
//    auto sample_gain = compute_subgain(dpitch, dazimuth);

    return 1.0;
}

double gaingraph_foo::get_signal_border_range(double freqHz, double Pt, double SNRmin, double PnRef, int ippgt)
{
    return 1000.0;
}

