#ifndef cgntviff_transponder_H
#define cgntviff_transponder_H

#include "CognitiveClusterPlugins.h"

class cgntviff_transponder
    : public cgntv::CognitiveIFFBase
    , public cgntv::CognitiveIFFInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "cgntviff_transponder.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(cgntv::CognitiveIFFInterface)

public:
    cgntviff_transponder(QObject* parent = nullptr);
    virtual ~cgntviff_transponder();
    
    cgntv::CognitiveIFFBase* create_plugin(QObject* parent = nullptr) override;

    virtual cgntv::CognitiveIFFResultType assess_iff_result(const quint64& agent_a_id,
                                                            const QString& target_fusion_id,
                                                            QStringList& evidences_in_support,
                                                            QStringList& evidences_against,
                                                            QStringList& assumptions) override;

    QString plugin_name();

private:

    const QString native_plugin_name_ = "cgntviff_transponder";


};





#endif // cgntviff_transponder_H
