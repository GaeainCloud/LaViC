#include "cgntviff_dist_trending.h"

cgntviff_dist_trending::cgntviff_dist_trending(QObject *parent)
    : cgntv::CognitiveIFFBase(parent)
{
    load_config_from_json(this->plugin_name());
    load_evidences();
}

cgntviff_dist_trending::~cgntviff_dist_trending()
{
}

cgntv::CognitiveIFFBase *cgntviff_dist_trending::create_plugin(QObject *parent)
{
    cgntviff_dist_trending* t(new cgntviff_dist_trending(parent));
    return t;
}

cgntv::CognitiveIFFResultType cgntviff_dist_trending::assess_iff_result(const quint64 &agent_a_id,
                                                                        const QString& target_fusion_id,
                                                                        QStringList &evidences_in_support,
                                                                        QStringList &evidences_against,
                                                                        QStringList &assumptions)
{
    // get agent A position

    // get target fusion id

    return cgntv::CognitiveIFF_UNKNOWN;
}

QString cgntviff_dist_trending::plugin_name()
{
    return native_plugin_name_;
}
