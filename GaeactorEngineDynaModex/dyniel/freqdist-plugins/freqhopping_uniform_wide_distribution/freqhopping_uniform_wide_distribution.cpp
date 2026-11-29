#include "freqhopping_uniform_wide_distribution.h"
#include "InstagentUtilities.h"

freqhopping_uniform_wide_distribution::freqhopping_uniform_wide_distribution(QObject *parent)
    : frqdst::FreqHoppingBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

freqhopping_uniform_wide_distribution::~freqhopping_uniform_wide_distribution()
{
}

frqdst::FreqHoppingBase *freqhopping_uniform_wide_distribution::create_plugin(QObject *parent)
{
    freqhopping_uniform_wide_distribution* t(new freqhopping_uniform_wide_distribution(parent));
    return t;
}

frqdst::FreqSpectrum freqhopping_uniform_wide_distribution::probe_frequency(const qint64 &timecode)
{
    // get the frequency point list
    auto freqcenter = 0;
    this->get("FreqCenter", freqcenter);
    auto freqcentervar = 0;
    this->get("FreqCenterVar", freqcentervar);
    auto freqsemibw = 0;
    this->get("FreqSemiBandwidth", freqsemibw);

    // all converted to Hz
    freqcenter *= 1e6;
    freqcentervar *= 1e6;
    freqsemibw *= 1e6;

    auto freqdist = this->freqdist_or_null();
    if (!freqdist) {
        // no freqdist plugin, use the default frequency distribution
        // map the index to the frequency center `freqcenter` with variance `freqcentervar`
        return std::make_tuple(static_cast<double>(freqcenter), -fabs(freqsemibw), fabs(freqsemibw));
    } else {
        auto seedcode = this->prng_seedcode();
        auto index = freqdist->get_freqdist_index(seedcode, timecode);
        // random index ~ [0, 1000000]
        // map the index to the frequency center `freqcenter` with variance `freqcentervar`
        auto which_freq = freqcenter + (index - 500000.0) * freqcentervar / 500000.0;
        return std::make_tuple(static_cast<double>(which_freq), -fabs(freqsemibw), fabs(freqsemibw));
    }
}

void freqhopping_uniform_wide_distribution::probe_pulse_description_word(double alon,
                                                                         double alat,
                                                                         double blon,
                                                                         double blat,
                                                                         double pulse_ampl,
                                                                         double doa,
                                                                         const qint64 &timecode,
                                                                         frqdst::PulseDescriptionWord &PDW)
{
    frqdst::FreqHoppingBase::probe_pulse_description_word(alon, alat, blon, blat, pulse_ampl, doa, timecode, PDW);
//    update_pdw_data;
}


