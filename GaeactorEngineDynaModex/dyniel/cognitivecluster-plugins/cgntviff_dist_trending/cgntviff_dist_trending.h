#ifndef cgntviff_dist_trending_H
#define cgntviff_dist_trending_H

#include "CognitiveClusterPlugins.h"

class cgntviff_dist_trending
    : public cgntv::CognitiveIFFBase
    , public cgntv::CognitiveIFFInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "cgntviff_dist_trending.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(cgntv::CognitiveIFFInterface)

public:
    cgntviff_dist_trending(QObject* parent = nullptr);
    virtual ~cgntviff_dist_trending();
    
    cgntv::CognitiveIFFBase* create_plugin(QObject* parent = nullptr) override;

    virtual cgntv::CognitiveIFFResultType assess_iff_result(const quint64& agent_a_id,
                                                            const QString& target_fusion_id,
                                                            QStringList& evidences_in_support,
                                                            QStringList& evidences_against,
                                                            QStringList& assumptions) override;

    QString plugin_name();

private:

    const QString evdsig_dist_approaching   = "evdsig_VGzSQiNTO88Xg6yemh01";
    const QString evdsig_mistargeting       = "evdsig_1yaxy7WDffHCOMsXQSVB";
    const QString evdsig_dist_leaving_away  = "evdsig_wx7dUCqmvRftE4XskkPB";

    const QString native_plugin_name_ = "cgntviff_dist_trending";


};





#endif // cgntviff_dist_trending_H
