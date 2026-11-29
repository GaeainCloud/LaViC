#include "PluginConfigCore.h"
#include "AosKernelCommon.h"
#include "aos_kernel_global.h"

aos::PluginConfigCore::PluginConfigCore(QJsonObject json, QObject *parent)
    : QObject(parent)
{
//    QJsonArray basedons = json[aos::PLUGIN_JSON_CONFIGS_CORE_BASEDONS].toArray();
//    int nb = basedons.size();
//    for (int ib = 0; ib < nb; ++ib) {
//        aos::Selector* s = new aos::Selector(basedons[ib].toString(), this);
//        this->based_ons_.append(s);
//    }
//    QJsonArray observedbys = json[aos::PLUGIN_JSON_CONFIGS_CORE_OBSERVEDBYS].toArray();
//    int no = observedbys.size();
//    for (int io = 0; io < no; ++io) {
//        aos::Selector* s = new aos::Selector(observedbys[io].toString(), this);
//        this->observed_bys_.append(s);
//    }
    QJsonArray parameters0 = json[aos::PLUGIN_JSON_CONFIGS_CORE_PARAMETERS].toArray();
    int np = parameters0.size();
    for (int ip = 0; ip < np; ++ip) {
        this->parameters_.append(parameters0[ip].toObject());
    }
    this->settings_ = json[aos::PLUGIN_JSON_CONFIGS_CORE_SETTINGS].toObject();
}

//QList<aos::Selector *> aos::PluginConfigCore::based_ons() const
//{
//    return based_ons_;
//}

//QList<aos::Selector *> aos::PluginConfigCore::observed_bys() const
//{
//    return observed_bys_;
//}

QList<QJsonObject> aos::PluginConfigCore::parameters() const
{
    return parameters_;
}

QJsonObject aos::PluginConfigCore::settings() const
{
    return settings_;
}

aos::FrameDef *aos::PluginConfigCore::frame2d() const
{
    return frame2d_;
}

aos::FrameDef *aos::PluginConfigCore::frame2c() const
{
    return frame2c_;
}
