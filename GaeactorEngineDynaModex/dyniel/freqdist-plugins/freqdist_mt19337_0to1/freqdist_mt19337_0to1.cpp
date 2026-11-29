#include "freqdist_mt19337_0to1.h"

freqdist_mt19337_0to1::freqdist_mt19337_0to1(QObject *parent)
    : frqdst::FreqDistBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

freqdist_mt19337_0to1::~freqdist_mt19337_0to1()
{
}

frqdst::FreqDistBase *freqdist_mt19337_0to1::create_plugin(QObject *parent)
{
    freqdist_mt19337_0to1* t(new freqdist_mt19337_0to1(parent));
    return t;
}

int freqdist_mt19337_0to1::get_freqdist_index(const QString &seedcode, const qint64 &timecode)
{
    // generate a random number 0 to 1 use mt19337
    std::uniform_real_distribution<double> dist(0.0, 1e6);
    // convert the seedcode to int
    std::size_t hash_value = static_cast<int>(hasher(seedcode.toStdString()));
    // reseed with current time
    mt.seed(timecode + hash_value);
    auto rn = dist(mt);

    // mapping double to int with resolution 1e6
    return static_cast<int>(rn);
}


