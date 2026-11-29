#ifndef cgntvswsigf_foo_H
#define cgntvswsigf_foo_H

#include "CognitiveClusterPlugins.h"

class cgntvswsigf_foo
    : public cgntv::CognitiveEMSigFeatureBase
    , public cgntv::CognitiveEMSigFeatureInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "cgntvswsigf_foo.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(cgntv::CognitiveEMSigFeatureInterface)

public:
    cgntvswsigf_foo(QObject* parent = nullptr);
    virtual ~cgntvswsigf_foo();
    
    cgntv::CognitiveEMSigFeatureBase* create_plugin(QObject* parent = nullptr) override;


    QString plugin_name();

private:

    const QString native_plugin_name_ = "cgntvswsigf_foo";


};





#endif // cgntvswsigf_foo_H
