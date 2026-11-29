#ifndef cgntvemsigf_foo_H
#define cgntvemsigf_foo_H

#include "CognitiveClusterPlugins.h"

class cgntvemsigf_foo
    : public cgntv::CognitiveEMSigFeatureBase
    , public cgntv::CognitiveEMSigFeatureInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "cgntvemsigf_foo.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(cgntv::CognitiveEMSigFeatureInterface)

public:
    cgntvemsigf_foo(QObject* parent = nullptr);
    virtual ~cgntvemsigf_foo();
    
    cgntv::CognitiveEMSigFeatureBase* create_plugin(QObject* parent = nullptr) override;


    QString plugin_name();

private:

    const QString native_plugin_name_ = "cgntvemsigf_foo";


};





#endif // cgntvemsigf_foo_H
