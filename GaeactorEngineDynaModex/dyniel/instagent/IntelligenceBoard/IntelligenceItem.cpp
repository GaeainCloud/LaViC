#include "IntelligenceItem.h"

namespace iagnt {
IntelligenceItem::IntelligenceItem(QObject *parent)
    : QObject(nullptr)
{

}

DataFusionedAgentIdType &IntelligenceItem::tgt_agent_id_ref()
{
    return this->tgt_agent_id_;
}

QList<ifldmd::SensingMediaIdType>& IntelligenceItem::modsigs_ref()
{
    return modsigs_;
}

void IntelligenceItem::update_timestamp()
{
    this->timestamp_ = QDateTime::currentMSecsSinceEpoch();
}

quint64 IntelligenceItem::timestamp() const
{
    return timestamp_;
}

IntelligenceData *IntelligenceItem::bind_idata() const
{
    return binding_idata_;
}

void IntelligenceItem::set_binding_idata(IntelligenceData *new_binding_idata)
{
    binding_idata_ = new_binding_idata;
}

void IntelligenceItem::reset_binding()
{
    binding_idata_ = nullptr;
}

}
