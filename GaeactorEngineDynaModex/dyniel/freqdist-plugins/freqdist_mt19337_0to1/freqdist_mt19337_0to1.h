#ifndef freqdist_mt19337_0to1_H
#define freqdist_mt19337_0to1_H

#include "FreqDistPlugins.h"
#include <random>

class freqdist_mt19337_0to1
    : public frqdst::FreqDistBase
    , public frqdst::FreqDistInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "freqdist_mt19337_0to1.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(frqdst::FreqDistInterface)

public:
    freqdist_mt19337_0to1(QObject* parent = nullptr);
    virtual ~freqdist_mt19337_0to1();

    frqdst::FreqDistBase* create_plugin(QObject* parent = nullptr) override;
    
    /**
     * 
     * 生成1~1M之间的随机整数
     * 整数的分布是均匀的
     * 
    */
    virtual int get_freqdist_index(const QString& seedcode, const qint64& timecode) override;


private:

    const QString native_plugin_name_ = "freqdist_mt19337_0to1";
    std::mt19937 mt;
    std::hash<std::string> hasher;
};





#endif // freqdist_mt19337_0to1_H
