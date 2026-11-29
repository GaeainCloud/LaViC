#include "InstagentsRelation.h"
#include <QJsonArray>

iagnt::InstagentsRelation::InstagentsRelation(QObject *parent)
    : QObject(nullptr)
{

}

iagnt::InstagentsRelation::~InstagentsRelation()
{
    DELETELATER_CONTAINER_MAP(childVolumeOffsets_);
}

void iagnt::InstagentsRelation::from_json(const QJsonObject &jo)
{
    AgentsRelationKeys c;
    this->parentAgentKey_   = jo[c.key_agentParent]    .toString();
    this->childAgentKey_    = jo[c.key_agentChild]     .toString();
    this->asmKey_      = jo[c.key_asmKey]          .toString();
    this->asmName_     = jo[c.key_asmName]         .toString();
    this->asmNameI18n_     = jo[c.key_asmNameI18n]         .toString();

    this->detachable_        = jo[c.key_detachable]      .toBool(false);
    this->attachable_        = jo[c.key_attachable]      .toBool(false);
    this->byAssembled_       = jo[c.key_byAssembled]     .toBool(false);

    this->childVolume_       = jo[c.key_childVolume]     .toInt(-1);

    auto cvja = jo[c.key_childVolumeOffsets].toArray();
    for (auto i = 0, n = cvja.size(); i < n; ++i) {
        auto cvjo = cvja.at(i).toObject();
        auto offset = new iagnt::InstagentsRelationOffset(this, nullptr);
        offset->from_json(cvjo);
        auto goodadd = addChildVolumeOffset(offset);
        if (!goodadd && offset) {
            offset->deleteLater();
        }
    }

}

void iagnt::InstagentsRelation::to_json(QJsonObject &jo)
{
     AgentsRelationKeys c;
    jo[c.key_agentParent]    = this->parentAgentKey_;
    jo[c.key_agentChild]     = this->childAgentKey_;
    jo[c.key_asmKey]          = this->asmKey_;
    jo[c.key_asmName]         = this->asmName_;
    jo[c.key_asmNameI18n]         = this->asmNameI18n_;

    jo[c.key_detachable]      = this->detachable_;
    jo[c.key_attachable]      = this->attachable_;
    jo[c.key_byAssembled]     = this->byAssembled_;
    jo[c.key_childVolume]     = this->childVolume_;

    QJsonArray cvja;
    for (auto offsetkey : this->childAgentOffsetKeysOrdered_) {
        auto offset = this->childVolumeOffsetOrNull(offsetkey);
        if (offset) {
            QJsonObject cvjo;
            offset->to_json(cvjo);
            cvja.append(cvjo);
        }
    }
    jo[c.key_childVolumeOffsets] = cvja;

}


namespace iagnt {


bool InstagentsRelation::getDetachable() const
{
    return detachable_;
}

void InstagentsRelation::setDetachable(bool newDetachable)
{
    detachable_ = newDetachable;
}

bool InstagentsRelation::getAttachable() const
{
    return attachable_;
}

void InstagentsRelation::setAttachable(bool newAttachable)
{
    attachable_ = newAttachable;
}

bool InstagentsRelation::getByAssembled() const
{
    return byAssembled_;
}

void InstagentsRelation::setByAssembled(bool newByAssembled)
{
    byAssembled_ = newByAssembled;
}

int InstagentsRelation::getChildVolume() const
{
    return childVolume_;
}

void InstagentsRelation::setChildVolume(int newChildVolume)
{
    childVolume_ = newChildVolume;
}

QString InstagentsRelation::parentAgentKey() const
{
    return parentAgentKey_;
}

void InstagentsRelation::setParentAgentKey(const QString &newParentAgentKey)
{
    parentAgentKey_ = newParentAgentKey;
}

QString InstagentsRelation::childAgentKey() const
{
    return childAgentKey_;
}

void InstagentsRelation::setChildAgentKey(const QString &newChildAgentKey)
{
    childAgentKey_ = newChildAgentKey;
}

QString InstagentsRelation::asmKey() const
{
    return asmKey_;
}

void InstagentsRelation::setAsmKey(const QString &newAsmKey)
{
    asmKey_ = newAsmKey;
}

QString InstagentsRelation::asmName() const
{
    return asmName_;
}

void InstagentsRelation::setAsmName(const QString &newAsmName)
{
    asmName_ = newAsmName;
}

QString InstagentsRelation::asmNameI18n() const
{
    return asmNameI18n_;
}

void InstagentsRelation::setAsmNameI18n(const QString &newAsmNameI18n)
{
    asmNameI18n_ = newAsmNameI18n;
}

QStringList InstagentsRelation::childAgentOffsetKeysOrdered() const
{
    return childAgentOffsetKeysOrdered_;
}

InstagentsRelationOffset *InstagentsRelation::childVolumeOffsetOrNull(const QString &childAgentOffsetKey) const
{
    if (!this->childVolumeOffsets_.contains(childAgentOffsetKey)) {
        return nullptr;
    } else {
        return this->childVolumeOffsets_.value(childAgentOffsetKey);
    }
}

bool InstagentsRelation::addChildVolumeOffset(InstagentsRelationOffset *offset)
{
    if (!offset) {
        return false;
    }
    auto offsetkey = offset->offsetKey();
    if (offsetkey.trimmed().isEmpty()) {
        return false;
    }
    if (!this->childVolumeOffsets_.contains(offsetkey)) {
        this->childVolumeOffsets_.insert(offsetkey, offset);
        this->childAgentOffsetKeysOrdered_.append(offsetkey);
        return true;
    } else {
        return false;
    }
}

bool InstagentsRelation::removeChildVolumeOffset(const QString &offsetkey)
{
    if (this->childVolumeOffsets_.contains(offsetkey)) {
        auto offset = this->childVolumeOffsets_.value(offsetkey);
        if (offset) {
            offset->deleteLater();
            this->childVolumeOffsets_.remove(offsetkey);
            this->childAgentOffsetKeysOrdered_.removeAll(offsetkey);
            return true;
        } else {
            return false;
        }
    } else {
        return false;
    }
}

InstagentsRelationOffset::InstagentsRelationOffset(InstagentsRelation* parentAsmRelation,
                                                   QObject *parent)
    : QObject(nullptr)
    , parent_asm_relation_(parentAsmRelation)
{

}

void InstagentsRelationOffset::from_json(const QJsonObject &jo)
{
    AgentsRelationKeys c;

    this->subagentKeyword_  = jo[c.key_subagentKeyword].toString();
    this->offsetName_       = jo[c.key_offsetName].toString();
    this->offsetNameI18n_   = jo[c.key_offsetNameI18n].toString();
    this->offsetKey_        = jo[c.key_offsetKey].toString();

    this->offsetx0_         = jo[c.key_offsetx0]        .toDouble();
    this->offsety0_         = jo[c.key_offsety0]        .toDouble();
    this->offsetz0_         = jo[c.key_offsetz0]        .toDouble();

    this->offsetroll0_      = jo[c.key_offsetroll0]     .toDouble();
    this->offsetpitch0_     = jo[c.key_offsetpitch0]     .toDouble();
    this->offsetyaw0_       = jo[c.key_offsetyaw0]      .toDouble();
}

void InstagentsRelationOffset::to_json(QJsonObject &jo)
{
    AgentsRelationKeys c;
    jo[c.key_subagentKeyword] = this->subagentKeyword_;
    jo[c.key_offsetName]      = this->offsetName_;
    jo[c.key_offsetNameI18n]  = this->offsetNameI18n_;
    jo[c.key_offsetKey]       = this->offsetKey_;

    jo[c.key_offsetx0]        = this->offsetx0_;
    jo[c.key_offsety0]        = this->offsety0_;
    jo[c.key_offsetz0]        = this->offsetz0_;
    jo[c.key_offsetroll0]     = this->offsetroll0_;
    jo[c.key_offsetpitch0]    = this->offsetpitch0_;
    jo[c.key_offsetyaw0]      = this->offsetyaw0_;
}

QString InstagentsRelationOffset::subagentKeyword() const
{
    return subagentKeyword_;
}

void InstagentsRelationOffset::setSubagentKeyword(const QString &newAgentOffsetKeyword)
{
    subagentKeyword_ = newAgentOffsetKeyword;
}


void InstagentsRelationOffset::offset(double &ox0, double &oy0, double &oz0, double &oroll0, double &opitch0, double &oyaw0)
{
    ox0 = this->offsetx0_;
    oy0 = this->offsety0_;
    oz0 = this->offsetz0_;

    oroll0 = this->offsetroll0_;
    opitch0 = this->offsetpitch0_;
    oyaw0 = this->offsetyaw0_;
}

void InstagentsRelationOffset::set_offset(const double ox0, const double oy0, const double oz0, const double oroll0, const double opitch0, const double oyaw0)
{
    this->offsetx0_ = ox0;
    this->offsety0_ = oy0;
    this->offsetz0_ = oz0;

    this->offsetroll0_ = oroll0;
    this->offsetpitch0_ = opitch0;
    this->offsetyaw0_ = oyaw0;
}

QString InstagentsRelationOffset::offsetKey() const
{
    return offsetKey_;
}

QString InstagentsRelationOffset::offsetName() const
{
    return offsetName_;
}

void InstagentsRelationOffset::setOffsetName(const QString &newOffsetName)
{
    offsetName_ = newOffsetName;
}

QString InstagentsRelationOffset::offsetNameI18n() const
{
    return offsetNameI18n_;
}

void InstagentsRelationOffset::setOffsetNameI18n(const QString &newOffsetNameI18n)
{
    offsetNameI18n_ = newOffsetNameI18n;
}

InstagentsRelation *InstagentsRelationOffset::parentAsmRelation() const
{
    return parent_asm_relation_;
}


}
