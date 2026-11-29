#include "freqhopping_link16.h"
#include "InstagentUtilities.h"

freqhopping_link16::freqhopping_link16(QObject *parent)
    : frqdst::FreqHoppingBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

freqhopping_link16::~freqhopping_link16()
{
}

void freqhopping_link16::initialize()
{

}

frqdst::FreqHoppingBase *freqhopping_link16::create_plugin(QObject *parent)
{
    freqhopping_link16* t(new freqhopping_link16(parent));
    return t;
}

frqdst::FreqSpectrum freqhopping_link16::probe_frequency(const qint64 &timecode)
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
            nfqs = 51;
        }
        auto which_freq_seg = index % nfqs;
        auto which_freq_center = this->freqpnts_(which_freq_seg);

        // take random from the 3MB bandwidth
        // get the modulus from 3MB
        int range = 1000000 * 3;
        auto which_freq_offset = index % range;

        auto which_freq = which_freq_center * 1000000 - range / 2 + which_freq_offset;
        return std::make_tuple(static_cast<double>(which_freq), -100, 100);
    }
}

void freqhopping_link16::probe_pulse_description_word(double alon,
                                                      double alat,
                                                      double blon,
                                                      double blat,
                                                      double pulse_ampl,
                                                      double doa,
                                                      const qint64 &timecode,
                                                      frqdst::PulseDescriptionWord &PDW)
{

    frqdst::FreqHoppingBase::probe_pulse_description_word(alon, alat, blon, blat, pulse_ampl, doa, timecode, PDW);

    auto f = freqhopping_link16::probe_frequency(timecode);
    PDW.RF = std::get<frqdst::FSI_FREQUENCY>(f);
    PDW.PW = fabs(fabs(std::get<frqdst::FSI_BANDWDHGH>(f) - std::get<frqdst::FSI_BANDWDLOW>(f)));


}


