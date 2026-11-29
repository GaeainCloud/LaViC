#include "freqdist_foo.h"

freqdist_foo::freqdist_foo(QObject *parent)
    : frqdst::FreqDistBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

freqdist_foo::~freqdist_foo()
{
}

frqdst::FreqDistBase *freqdist_foo::create_plugin(QObject *parent)
{
    freqdist_foo* t(new freqdist_foo(parent));
    return t;
}

int freqdist_foo::get_freqdist_index(const QString &seedcode, const qint64 &timecode)
{
    return 0;
}


