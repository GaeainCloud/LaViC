#include "IntelligenceBoard.h"
#include "IntelligenceItem.h"
#include "IntelligenceData.h"

namespace iagnt {

IntelligenceBoard::IntelligenceBoard(Instagent* instagent, QObject *parent)
    : QObject(nullptr)
    , instagent_(instagent)
{

}

IntelligenceBoard::~IntelligenceBoard()
{
    clear_resource();
}

void IntelligenceBoard::clear_resource()
{
    DELETELATER_CONTAINER_MAP(this->datafusionedagent_modsigs_mappings_);
    DELETELATER_CONTAINER_MAP(this->intelligence_data_);
}

Instagent *IntelligenceBoard::instagent() const
{
    return instagent_;
}

bool IntelligenceBoard::is_target_known_by_dfagntid(const DataFusionedAgentIdType &df_agnt_id)
{
    return this->datafusionedagent_modsigs_mappings_.contains(df_agnt_id);
}

void IntelligenceBoard::set_target_dfagntid_and_modsig(const DataFusionedAgentIdType &df_agnt_id, const ifldmd::SensingMediaIdType &modsig)
{
    if (!this->datafusionedagent_modsigs_mappings_.contains(df_agnt_id)) {
        auto item = new IntelligenceItem(nullptr);
        this->datafusionedagent_modsigs_mappings_[df_agnt_id] = item;
    }
    if (!this->datafusionedagent_modsigs_mappings_[df_agnt_id]->modsigs_ref().contains(modsig)) {
        this->datafusionedagent_modsigs_mappings_[df_agnt_id]->modsigs_ref().append(modsig);
        this->datafusionedagent_modsigs_mappings_[df_agnt_id]->tgt_agent_id_ref() = df_agnt_id;
    } else {
        // 感知域的指纹在情报板中，并与某个空间索引一致，此时只需要更新时间戳
        this->datafusionedagent_modsigs_mappings_[df_agnt_id]->update_timestamp();
    }
}

IntelligenceItem* IntelligenceBoard::get_iitem_by_dfagntid_or_nullptr(const DataFusionedAgentIdType &df_agnt_id)
{
    if (this->datafusionedagent_modsigs_mappings_.contains(df_agnt_id)) {
        return this->datafusionedagent_modsigs_mappings_.value(df_agnt_id);
    } else {
        return nullptr;
    }
}

ifldmd::SensingMediaIdTypes IntelligenceBoard::get_modsigs_by_dfagntid(const DataFusionedAgentIdType &df_agnt_id)
{
    auto iitem = this->get_iitem_by_dfagntid_or_nullptr(df_agnt_id);
    if (iitem) {
        return iitem->modsigs_ref();
    } else {
        return ifldmd::SensingMediaIdTypes();
    }
}

void IntelligenceBoard::recycle_smd_modsig(const ifldmd::SensingMediaIdType &modsig)
{
    for (auto iter = this->datafusionedagent_modsigs_mappings_.begin();
         iter != this->datafusionedagent_modsigs_mappings_.end();
         iter++) {
        if (iter.value()->modsigs_ref().contains(modsig)) {
            iter.value()->modsigs_ref().removeAll(modsig);
        }
    }
}

void IntelligenceBoard::recycle_iitems_if_outdated(qint64 outdate_interval_ms)
{
    for (auto iter = this->datafusionedagent_modsigs_mappings_.begin();
         iter != this->datafusionedagent_modsigs_mappings_.end();) {
        auto current = QDateTime::currentMSecsSinceEpoch();

        // ???
        // TODO:
        // ???
        // CONCURRENT???
        // ???
        auto iitem = iter.value();
        if (current - iitem->timestamp() > outdate_interval_ms) {
            iter = this->datafusionedagent_modsigs_mappings_.erase(iter);
        } else {
            iter++;
        }

    }
}

DataFusionedAgentIdTypes IntelligenceBoard::iitems()
{
    return this->datafusionedagent_modsigs_mappings_.keys();
}

InstagentIntelligentBoardTypes IntelligenceBoard::ibtype() const
{
    return ibtype_;
}

void IntelligenceBoard::set_ibtype(InstagentIntelligentBoardTypes newIbtype)
{
    ibtype_ = newIbtype;
}

void IntelligenceBoard::bind_intelligence_item_and_data(IntelligenceItem *iitem, IntelligenceData *idata)
{
    iitem->set_binding_idata(idata);
    idata->set_binding_iitem(iitem);
}

void IntelligenceBoard::unbind_intelligence_item_and_data(IntelligenceItem *iitem, IntelligenceData *idata)
{
    if(iitem->bind_idata() == idata && idata->binding_iitem() == iitem) {
        iitem->reset_binding();
        idata->reset_binding();
    }
}

void IntelligenceBoard::add_intelligence_data(IntelligenceData *idata)
{
    if (!idata) {
        return;
    }
    auto isig = idata->iSig();
    if (isig.trimmed().isEmpty()) {
        return;
    }
    if (!this->intelligence_data_.contains(isig)) {
        this->intelligence_data_.insert(isig, idata);
    }
}

void IntelligenceBoard::remove_intelligence_data(const QString &iSig)
{
    if (this->intelligence_data_.contains(iSig)) {
        auto idata = this->intelligence_data_.value(iSig);
        idata->deleteLater();
        this->intelligence_data_.remove(iSig);
    }
}

}


