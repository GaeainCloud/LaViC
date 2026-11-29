#ifndef freqdist_mt19337_standard_normal_H
#define freqdist_mt19337_standard_normal_H

#include "FreqDistPlugins.h"
#include <random>

class freqdist_mt19337_standard_normal
    : public frqdst::FreqDistBase
    , public frqdst::FreqDistInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "freqdist_mt19337_standard_normal.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(frqdst::FreqDistInterface)

public:
    freqdist_mt19337_standard_normal(QObject* parent = nullptr);
    virtual ~freqdist_mt19337_standard_normal();

    frqdst::FreqDistBase* create_plugin(QObject* parent = nullptr) override;
    
    virtual int get_freqdist_index(const QString& seedcode, const qint64& timecode) override;


private:

    const QString native_plugin_name_ = "freqdist_mt19337_standard_normal";
    std::mt19937 mt;
    std::hash<std::string> hasher;
};





#endif // freqdist_mt19337_standard_normal_H
