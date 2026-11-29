#include "FreqDistFactory.h"

frqdst::FreqDistFactory::FreqDistFactory(QObject *parent)
    : QObject{parent}
{

}

frqdst::FreqDistBase *frqdst::FreqDistFactory::build_freqdist_or_null(const QString &plugin_full_name, QObject* parent)
{
    auto frqdst = frqdst::FreqDist::get(plugin_full_name, parent);
    if (!frqdst) {
        // throw exception
        throw std::runtime_error("Failed Instantiate Frequency Distribution plugin: " + plugin_full_name.toStdString());
    }
    return frqdst;
}
