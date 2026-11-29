#ifndef cgntviff_rcrt_H
#define cgntviff_rcrt_H

#include "CognitiveClusterPlugins.h"
#include "CognitiveClusterGlobals.h"

class cgntviff_rcrt
    : public cgntv::CognitiveIFFBase
    , public cgntv::CognitiveIFFInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "cgntviff_rcrt.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(cgntv::CognitiveIFFInterface)

public:
    cgntviff_rcrt(QObject* parent = nullptr);
    virtual ~cgntviff_rcrt();
    
    cgntv::CognitiveIFFBase* create_plugin(QObject* parent = nullptr) override;

    virtual cgntv::CognitiveIFFResultType assess_iff_result(const quint64& agent_a_id,
                                                            const QString& target_fusion_id,
                                                            QStringList& evidences_in_support,
                                                            QStringList& evidences_against,
                                                            QStringList& assumptions) override;


    QString plugin_name();

private:

    const QString native_plugin_name_ = "cgntviff_rcrt";


};





#endif // cgntviff_rcrt_H
