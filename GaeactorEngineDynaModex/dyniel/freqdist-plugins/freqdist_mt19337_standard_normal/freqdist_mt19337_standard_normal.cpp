#include "freqdist_mt19337_standard_normal.h"

freqdist_mt19337_standard_normal::freqdist_mt19337_standard_normal(QObject *parent)
    : frqdst::FreqDistBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

freqdist_mt19337_standard_normal::~freqdist_mt19337_standard_normal()
{
}

frqdst::FreqDistBase *freqdist_mt19337_standard_normal::create_plugin(QObject *parent)
{
    freqdist_mt19337_standard_normal* t(new freqdist_mt19337_standard_normal(parent));
    return t;
}

int freqdist_mt19337_standard_normal::get_freqdist_index(const QString &seedcode, const qint64 &timecode)
{
    // generate a random number 0 to 1 use mt19337 against normal distribution
    std::normal_distribution<double> dist(0.5, 0.28867513459481287);
    // convert the seedcode to int
    std::size_t hash_value = static_cast<int>(hasher(seedcode.toStdString()));
    // reseed with current time
    mt.seed(timecode + hash_value);
    auto rn = dist(mt);

    // mapping double to int with resolution 1e6
    return static_cast<int>(rn * 1e6);
}


