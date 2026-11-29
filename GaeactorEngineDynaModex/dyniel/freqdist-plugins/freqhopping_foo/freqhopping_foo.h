#ifndef freqhopping_foo_H
#define freqhopping_foo_H

#include "FreqDistPlugins.h"

class freqhopping_foo
    : public frqdst::FreqHoppingBase
    , public frqdst::FreqHoppingInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "freqhopping_foo.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(frqdst::FreqHoppingInterface)

public:
    freqhopping_foo(QObject* parent = nullptr);
    virtual ~freqhopping_foo();

    frqdst::FreqHoppingBase* create_plugin(QObject* parent = nullptr) override;

    virtual frqdst::FreqSpectrum probe_frequency(const qint64& timecode) override;

    virtual void probe_pulse_description_word(double alon,
                                              double alat,
                                              double blon,
                                              double blat,
                                              double pulse_ampl,
                                              double doa,
                                              const qint64& timecode,
                                              frqdst::PulseDescriptionWord& PDW
                                              ) override;

private:

    const QString native_plugin_name_ = "freqhopping_foo";

};

#endif // freqhopping_foo_H
