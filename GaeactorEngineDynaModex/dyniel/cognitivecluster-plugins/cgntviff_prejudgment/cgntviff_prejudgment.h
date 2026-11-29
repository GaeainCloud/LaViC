#ifndef cgntviff_prejudgment_H
#define cgntviff_prejudgment_H

#include "CognitiveClusterPlugins.h"
class HttpClient;
class cgntviff_prejudgment
    : public cgntv::CognitiveIFFBase
    , public cgntv::CognitiveIFFInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "cgntviff_prejudgment.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(cgntv::CognitiveIFFInterface)

public:
    cgntviff_prejudgment(QObject* parent = nullptr);
    virtual ~cgntviff_prejudgment();
    
    cgntv::CognitiveIFFBase* create_plugin(QObject* parent = nullptr) override;

    virtual cgntv::CognitiveIFFResultType assess_iff_result(const quint64& agent_a_id,
                                                            const QString& target_fusion_id,
                                                            QStringList& evidences_in_support,
                                                            QStringList& evidences_against,
                                                            QStringList& assumptions) override;


    virtual void initialize() override;
    virtual void finalize() override;

    QString plugin_name();

private:

    const QString native_plugin_name_ = "cgntviff_prejudgment";


    HttpClient* m_pHttpClient;

    std::unordered_map<QString, std::tuple<QString, int,QString,QString>> m_prejudgment_model_url;

    std::unordered_map<uint64_t, QString> m_followagentinfo;
};





#endif // cgntviff_prejudgment_H
