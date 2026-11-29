#ifndef freqdist_foo_H
#define freqdist_foo_H

#include "FreqDistPlugins.h"

class freqdist_foo
    : public frqdst::FreqDistBase
    , public frqdst::FreqDistInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "freqdist_foo.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(frqdst::FreqDistInterface)

public:
    freqdist_foo(QObject* parent = nullptr);
    virtual ~freqdist_foo();

    frqdst::FreqDistBase* create_plugin(QObject* parent = nullptr) override;
    
    virtual int get_freqdist_index(const QString& seedcode, const qint64& timecode) override;


private:

    const QString native_plugin_name_ = "freqdist_foo";

};





#endif // freqdist_foo_H
