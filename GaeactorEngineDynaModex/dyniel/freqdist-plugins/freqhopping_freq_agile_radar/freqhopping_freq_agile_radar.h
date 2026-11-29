#ifndef freqhopping_freq_agile_radar_H
#define freqhopping_freq_agile_radar_H

#include "FreqDistPlugins.h"

class freqhopping_freq_agile_radar
    : public frqdst::FreqHoppingBase
    , public frqdst::FreqHoppingInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "freqhopping_freq_agile_radar.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(frqdst::FreqHoppingInterface)

public:
    freqhopping_freq_agile_radar(QObject* parent = nullptr);
    virtual ~freqhopping_freq_agile_radar();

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

    const QString native_plugin_name_ = "freqhopping_freq_agile_radar";

private:

    arma::ivec freqpnts_;

};

#endif // freqhopping_freq_agile_radar_H
