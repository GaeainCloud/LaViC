#include "DynielOneVarMapping.h"
#include "DynielConfigsGlobals.h"
#include "DynielCommon.h"

dyn::DynielOneVarMapping::DynielOneVarMapping(QObject *parent)
    : QObject(parent)
    , mapSig_(dyn::DynielCommon::generateSignatureSize7())
{
}

void dyn::DynielOneVarMapping::from(const QJsonObject &jo)
{
    const dyn::DynielConfigsGlobals g;
    const dyn::IndexTypeHelper h;
    this->mapTyp_ = h.name2Enum.value(jo.value(g.k_mapTyp).toString());
    this->mapIdx_ = jo.value(g.k_mapIdx).toInt(dyn::varIndexDefault);
    this->mapSig_ = jo.value(g.k_mapSig).toString(dyn::DynielCommon::generateSignatureSize7());
}

void dyn::DynielOneVarMapping::to(QJsonObject &jo)
{
    const dyn::DynielConfigsGlobals g;
    const dyn::IndexTypeHelper h;
    QJsonObject tjo;
    tjo[g.k_mapTyp] = h.enum2Name.value(this->mapTyp_);
    tjo[g.k_mapIdx] = this->mapIdx_;
    if (this->mapSig_.trimmed().isEmpty()) {
        tjo[g.k_mapSig] = dyn::DynielCommon::generateSignatureSize7();
    } else {
        tjo[g.k_mapSig] = this->mapSig_;
    }
    jo = tjo;
}


namespace dyn {
QString DynielOneVarMapping::mapSig() const
{
    return mapSig_;
}

IndexType DynielOneVarMapping::mapTyp() const
{
    return mapTyp_;
}

void DynielOneVarMapping::setMapTyp(IndexType newMapTyp)
{
    mapTyp_ = newMapTyp;
}

qint32 DynielOneVarMapping::mapIdx() const
{
    return mapIdx_;
}

void DynielOneVarMapping::setMapIdx(qint32 newMapIdx)
{
    mapIdx_ = newMapIdx;
}

}
