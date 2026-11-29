#ifndef freqdist_prng_lcg_H
#define freqdist_prng_lcg_H

#include "FreqDistPlugins.h"

class freqdist_prng_lcg
    : public frqdst::FreqDistBase
    , public frqdst::FreqDistInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "freqdist_prng_lcg.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(frqdst::FreqDistInterface)

public:
    freqdist_prng_lcg(QObject* parent = nullptr);
    virtual ~freqdist_prng_lcg();

    frqdst::FreqDistBase* create_plugin(QObject* parent = nullptr) override;
    
    /**
     * @brief get_freqdist_index
     * 使用种子码和时间编码
     * @param seedcode
     * @param timecode
     * @return
     */
    virtual int get_freqdist_index(const QString& seedcode, const qint64& timecode) override;

private:

    const QString native_plugin_name_ = "freqdist_prng_lcg";

};





#endif // freqdist_prng_lcg_H
