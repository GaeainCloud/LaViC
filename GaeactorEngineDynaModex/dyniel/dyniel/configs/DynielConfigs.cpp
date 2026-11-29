#include "DynielConfigs.h"
#include "DynielConfigsGlobals.h"
#include "DynielGlobals.h"
#include "DynielOneVarMapping.h"
#include "DynielCommon.h"

dyn::DynielConfigs::DynielConfigs(QObject *parent)
    : QObject(nullptr)
    , fingerprint_(dyn::DynielCommon::generateSignatureSize12())
    , transientWellConfigured_(false)
    , transientDirectMode(false)
{

}

dyn::DynielConfigs::~DynielConfigs()
{

    {
            auto itor = this->fromModelMaps_.begin();
            while(itor != this->fromModelMaps_.end())
        {
                if(itor.value())
            {
                    itor.value()->deleteLater();
            }
                itor++;
        }
    }

    {
        auto itor = this->toModelMaps_.begin();
        while(itor != this->toModelMaps_.end())
        {
                if(itor.value())
                {
                    itor.value()->deleteLater();
                }
                itor++;
        }
    }
}

void dyn::DynielConfigs::decorateFingerprint(const QString &alias)
{
    if (fingerprint_.size() == dyn::longSignatureSize) {
        auto t = QString("%1%2").arg(alias).arg(this->fingerprint_);
        this->fingerprint_ = t;
    }
}

void dyn::DynielConfigs::from(const QJsonObject &jo)
{
    const dyn::DynielConfigsGlobals g;
    this->modelName_ = jo.value(g.k_modelName).toString(dyn::EmptyStr);
    this->fingerprint_ = jo.value(g.k_fingerprint).toString(dyn::DynielCommon::generateSignatureSize12());
    {
        auto fmapja = jo.value(g.k_fromModelMappings).toArray();
        for (auto ifm = 0, nfm = fmapja.size(); ifm < nfm; ++ifm) {
            auto fmapjo = fmapja.at(ifm).toObject();
            auto fmap = new dyn::DynielOneVarMapping(nullptr);
            insertOneFromMapping(fmap);
        }
    }
    {
        auto tmapja = jo.value(g.k_toModelMappings).toArray();
        for (auto itm = 0, ntm = tmapja.size(); itm < ntm; ++itm) {
            auto tmapjo = tmapja.at(itm).toObject();
            auto tmap = new dyn::DynielOneVarMapping(nullptr);
            insertOneToMapping(tmap);
        }
    }
}

void dyn::DynielConfigs::to(QJsonObject &jo)
{
    const dyn::DynielConfigsGlobals g;
    QJsonObject tjo;
    tjo[g.k_modelName] = this->modelName_;
    tjo[g.k_fingerprint] = this->fingerprint_;
    jo = tjo;
}

void dyn::DynielConfigs::insertOneFromMapping(DynielOneVarMapping *mapping)
{
    if (!mapping) {
        return;
    }
    auto mapsig = mapping->mapSig();
    if (this->fromModelMapSigs_.contains(mapsig)) {
        return;
    } else {
        this->fromModelMapSigs_.append(mapsig);
        this->fromModelMaps_.insert(mapsig, mapping);
    }
}

void dyn::DynielConfigs::insertOneToMapping(DynielOneVarMapping *mapping)
{
    if (!mapping) {
        return;
    }
    auto mapsig = mapping->mapSig();
    if (this->toModelMapSigs_.contains(mapsig)) {
        return;
    } else {
        this->toModelMapSigs_.append(mapsig);
        this->toModelMaps_.insert(mapsig, mapping);
    }
}

void dyn::DynielConfigs::removeOneFromMapping(const QString &mapSig)
{
    if (this->fromModelMapSigs_.contains(mapSig)) {
        this->fromModelMapSigs_.removeAll(mapSig);
        if (this->fromModelMaps_.contains(mapSig)) {
            auto mapping = this->fromModelMaps_[mapSig];
            mapping->deleteLater();
            this->fromModelMaps_.remove(mapSig);
        }
    }
}

void dyn::DynielConfigs::removeOneToMapping(const QString &mapSig)
{
    if (this->toModelMapSigs_.contains(mapSig)) {
        this->toModelMapSigs_.removeAll(mapSig);
        if (this->toModelMaps_.contains(mapSig)) {
            auto mapping = this->toModelMaps_[mapSig];
            mapping->deleteLater();
            this->toModelMaps_.remove(mapSig);
        }
    }
}

dyn::DynielOneVarMapping *dyn::DynielConfigs::getOneFromMapping(const QString &mapSig)
{
    if (this->fromModelMaps_.contains(mapSig)) {
        return this->fromModelMaps_[mapSig];
    } else {
        return nullptr;
    }
}

dyn::DynielOneVarMapping *dyn::DynielConfigs::getOneToMapping(const QString &mapSig)
{
    if (this->toModelMaps_.contains(mapSig)) {
        return this->toModelMaps_[mapSig];
    } else {
        return nullptr;
    }
}


namespace dyn {
QStringList DynielConfigs::fromModelMapSigs() const
{
    return fromModelMapSigs_;
}

QStringList DynielConfigs::toModelMapSigs() const
{
    return toModelMapSigs_;
}

QString DynielConfigs::modelName() const
{
    return modelName_;
}

void DynielConfigs::setModelName(const QString &newModelName)
{
    modelName_ = newModelName;
}

QString DynielConfigs::fingerprint() const
{
    return fingerprint_;
}

bool DynielConfigs::wellConfigured() const
{
    return transientWellConfigured_;
}

void DynielConfigs::setWellConfigured(bool wellConfigured)
{
    transientWellConfigured_ = wellConfigured;
}

QString DynielConfigs::voucher() const
{
    return voucher_;
}

void DynielConfigs::setVoucher(const QString &newVoucher)
{
    voucher_ = newVoucher;
}

bool DynielConfigs::getDirectMode() const
{
    return transientDirectMode;
}

void DynielConfigs::setDirectMode(bool newDirectMode)
{
    transientDirectMode = newDirectMode;
}

}
