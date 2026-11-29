#include "ControlFence.h"
#include <QJsonObject>
#include <QJsonArray>
#include "InstagentCommon.h"

namespace iagnt {

ControlFence::ControlFence(Instagent* agent, QObject *parent)
    : QObject{nullptr}
    , agent_(agent)
    , fenceKey_(QString("fence_%1").arg(iagnt::InstagentCommon::generate_random_string()))
{

}

ControlFence::~ControlFence()
{

}


void ControlFence::from_json(const QJsonObject &json)
{
    InstagentControlFenceKeys k;
    this->fenceKey_ = json[k.key_fenceKey].toString();
    this->fenceKeyword_ = json[k.key_fenceKeyword].toString();
    this->fenceFrame_ = static_cast<POSITION_FRAME>(json[k.key_fenceFrame].toInt());
    auto alabels = json[k.key_fenceLabels].toArray();
    for (auto i = 0; i < alabels.size(); ++i) {
        this->fenceLabels_.append(alabels.at(i).toString());
    }
    this->fenceGeojson_ = json[k.key_fenceGeoJson].toString();
    this->fenceName_ = json[k.key_fenceName].toString();
    this->fenceNameI18n_ = json[k.key_fenceNameI18n].toString();

    auto poiTkja = json[k.key_fenceTalk].toArray();
    this->fenceTalk_ = iagnt::InstagentCommon::json_array_to_stringlist(poiTkja);

}

void ControlFence::to_json(QJsonObject &tjson) const
{
    QJsonObject json;
    InstagentControlFenceKeys k;
    json[k.key_fenceKey] = this->fenceKey_;
    json[k.key_fenceKeyword] = this->fenceKeyword_;
    json[k.key_fenceFrame] = static_cast<int>(this->fenceFrame_);
    QJsonArray alabels;
    for (auto i = 0; i < this->fenceLabels_.size(); ++i) {
        alabels.append(this->fenceLabels_.at(i));
    }
    json[k.key_fenceLabels] = alabels;

    json[k.key_fenceGeoJson] = this->fenceGeojson_;
    json[k.key_fenceName] = this->fenceName_;
    json[k.key_fenceNameI18n] = this->fenceNameI18n_;

    json[k.key_fenceTalk] = iagnt::InstagentCommon::stringlist_to_json_array(this->fenceTalk_);

    tjson = json;
}

Instagent *ControlFence::agent() const
{
    return agent_;
}

QString ControlFence::fenceKey() const
{
    return fenceKey_;
}

void ControlFence::setFenceKey(const QString &newFenceKey)
{
    fenceKey_ = newFenceKey;
}

QString ControlFence::fenceKeyword() const
{
    return fenceKeyword_;
}

void ControlFence::setFenceKeyword(const QString &newFenceKeyword)
{
    fenceKeyword_ = newFenceKeyword;
}

POSITION_FRAME ControlFence::fenceFrame() const
{
    return fenceFrame_;
}

void ControlFence::setFenceFrame(POSITION_FRAME newFenceFrame)
{
    fenceFrame_ = newFenceFrame;
}

QStringList ControlFence::fenceLabels() const
{
    return fenceLabels_;
}

void ControlFence::setFenceLabels(const QStringList &newFenceLabels)
{
    fenceLabels_ = newFenceLabels;
}

QString ControlFence::fenceName() const
{
    return fenceName_;
}

void ControlFence::setFenceName(const QString &newFenceName)
{
    fenceName_ = newFenceName;
}

QString ControlFence::fenceNameI18n() const
{
    return fenceNameI18n_;
}

void ControlFence::setFenceNameI18n(const QString &newFenceNameI18n)
{
    fenceNameI18n_ = newFenceNameI18n;
}

QString ControlFence::fenceGeojson() const
{
    return fenceGeojson_;
}

void ControlFence::setFenceGeojson(const QString &newFenceGeojson)
{
    fenceGeojson_ = newFenceGeojson;
}

QStringList ControlFence::fenceTalk() const
{
    return fenceTalk_;
}

void ControlFence::setFenceTalk(const QStringList &newFenceTalk)
{
    fenceTalk_ = newFenceTalk;
}


}


