#include "CognitiveClusterFactory.h"

cgntv::CognitiveClusterFactory::CognitiveClusterFactory(QObject *parent)
    : QObject{parent}
{

}

cgntv::CognitiveIFFBase *cgntv::CognitiveClusterFactory::build_cognitive_iff_or_null(const QString &plugin_full_name)
{
    auto cgntviff = cgntv::CognitiveIFF::get(plugin_full_name, nullptr);
    if (!cgntviff) {
        // throw exception
        throw std::runtime_error("Failed Instantiate CognitiveIFF plugin: " + plugin_full_name.toStdString());
    }
    return cgntviff;
}

cgntv::CognitiveEMSigFeatureBase *cgntv::CognitiveClusterFactory::build_cognitive_emsigf_or_null(const QString &plugin_full_name)
{
    auto cgntvemsigf = cgntv::CognitiveEMSigFeature::get(plugin_full_name, nullptr);
    if (!cgntvemsigf) {
        // throw exception
        throw std::runtime_error("Failed Instantiate CognitiveEMSigFeature plugin: " + plugin_full_name.toStdString());
    }
    return cgntvemsigf;
}
