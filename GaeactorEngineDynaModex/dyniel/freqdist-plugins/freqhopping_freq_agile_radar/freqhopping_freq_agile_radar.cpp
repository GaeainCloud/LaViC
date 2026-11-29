#include "freqhopping_freq_agile_radar.h"
#include "InstagentUtilities.h"

freqhopping_freq_agile_radar::freqhopping_freq_agile_radar(QObject *parent)
    : frqdst::FreqHoppingBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

freqhopping_freq_agile_radar::~freqhopping_freq_agile_radar()
{
}

frqdst::FreqHoppingBase *freqhopping_freq_agile_radar::create_plugin(QObject *parent)
{
    freqhopping_freq_agile_radar* t(new freqhopping_freq_agile_radar(parent));
    return t;
}

frqdst::FreqSpectrum freqhopping_freq_agile_radar::probe_frequency(const qint64 &timecode)
{
    auto freqdist = this->freqdist_or_null();
    if (!freqdist) {
        return std::make_tuple(1.0, 0.0, 0.0);
    } else {
        auto seedcode = this->prng_seedcode();
        auto index = freqdist->get_freqdist_index(seedcode, timecode);

        // get the frequency point list
        this->get("FrqPnts", this->freqpnts_);
        auto nfqs = this->freqpnts_.n_elem;
        if (nfqs <= 0) {
            nfqs = 37;
        }
        auto which_freq_seg = index % nfqs;
        auto which_freq_center = this->freqpnts_(which_freq_seg);
        auto which_freq = which_freq_center * 1000000;
        return std::make_tuple(static_cast<double>(which_freq), -100, 100);
    }
}

void freqhopping_freq_agile_radar::probe_pulse_description_word(double alon,
                                                                double alat,
                                                                double blon,
                                                                double blat,
                                                                double pulse_ampl,
                                                                double doa,
                                                                const qint64 &timecode,
                                                                frqdst::PulseDescriptionWord &PDW)
{
    frqdst::FreqHoppingBase::probe_pulse_description_word(alon,
                                                          alat,
                                                          blon,
                                                          blat,
                                                          pulse_ampl,
                                                          doa,
                                                          timecode,
                                                          PDW);

//    update_pdw_data;


}


