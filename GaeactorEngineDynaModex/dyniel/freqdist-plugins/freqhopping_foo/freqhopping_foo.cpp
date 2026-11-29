#include "freqhopping_foo.h"
#include "InstagentUtilities.h"

freqhopping_foo::freqhopping_foo(QObject *parent)
    : frqdst::FreqHoppingBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

freqhopping_foo::~freqhopping_foo()
{
}

frqdst::FreqHoppingBase *freqhopping_foo::create_plugin(QObject *parent)
{
    freqhopping_foo* t(new freqhopping_foo(parent));
    return t;
}

frqdst::FreqSpectrum freqhopping_foo::probe_frequency(const qint64 &timecode)
{
    return std::make_tuple(1.0, 0.0, 1.0);
}

void freqhopping_foo::probe_pulse_description_word(double alon,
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


