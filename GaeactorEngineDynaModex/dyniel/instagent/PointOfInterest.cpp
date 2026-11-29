#include "PointOfInterest.h"
#include <QJsonObject>
#include <QJsonArray>
#include "InstagentCommon.h"
#include "InstagentVariable.h"
#include "InstagentVariablePoolwrtPOI.h"
#include "InstagentVariables.h"

namespace iagnt {

PointOfInterest::PointOfInterest(Instagent* agent, QObject *parent)
    : QObject(nullptr)
    , agent_{agent}
    , poiKey_(QString("poi_%1").arg(iagnt::InstagentCommon::generate_random_string()))
    , vardefs_(new InstagentVariableDefs(nullptr))
    , varpool_(new InstagentVariablePoolwrtPOI(agent, this, vardefs_, nullptr))
{

}

PointOfInterest::~PointOfInterest()
{
    if(vardefs_)
    {
        vardefs_->deleteLater();
    }

    if(varpool_)
    {
        varpool_->deleteLater();
    }

}

void PointOfInterest::from_json(const QJsonObject &json)
{
    InstagentPOIKeys k;
    this->poiKey_ = json[k.key_poiKey].toString();
    this->poiKeyword_ = json[k.key_poiKeyword].toString();
    this->poiFrame_ = static_cast<POSITION_FRAME>(json[k.key_poiFrame].toInt());
    auto alabels = json[k.key_poiLabels].toArray();
    for (auto i = 0; i < alabels.size(); ++i) {
        this->poiLabels_.append(alabels.at(i).toString());
    }
    this->poiDirection_ = json[k.key_poiDirection].toDouble();
    auto apos = json[k.key_poiPoint].toArray();
    this->poiPosition_ = arma::vec3{apos.at(0).toDouble(), apos.at(1).toDouble(), apos.at(2).toDouble()};

    this->poiGeojson_ = json[k.key_poiGeoJson].toString();
    this->poiName_ = json[k.key_poiName].toString();
    this->poiNameI18n_ = json[k.key_poiNameI18n].toString();

    auto poiTkja = json[k.key_poiTalk].toArray();
    this->poiTalk_ = iagnt::InstagentCommon::json_array_to_stringlist(poiTkja);

    __load_vardefs__(json);
    __load_varpool__(json);

}

void PointOfInterest::to_json(QJsonObject &tjson) const
{
    QJsonObject json;
    InstagentPOIKeys k;
    json[k.key_poiKey] = this->poiKey_;
    json[k.key_poiKeyword] = this->poiKeyword_;
    json[k.key_poiFrame] = static_cast<int>(this->poiFrame_);
    QJsonArray alabels;
    for (auto i = 0; i < this->poiLabels_.size(); ++i) {
        alabels.append(this->poiLabels_.at(i));
    }
    json[k.key_poiLabels] = alabels;
    json[k.key_poiDirection] = this->poiDirection_;
    QJsonArray apos;
    apos.append(this->poiPosition_(0));
    apos.append(this->poiPosition_(1));
    apos.append(this->poiPosition_(2));
    json[k.key_poiPoint] = apos;

    json[k.key_poiGeoJson] = this->poiGeojson_;
    json[k.key_poiName] = this->poiName_;
    json[k.key_poiNameI18n] = this->poiNameI18n_;

    json[k.key_poiTalk] = iagnt::InstagentCommon::stringlist_to_json_array(this->poiTalk_);

    __save_varpool__(json);
    __save_vardefs__(json);
    tjson = json;
}


QString PointOfInterest::poiKey() const
{
    return poiKey_;
}

QString PointOfInterest::poiKeyword() const
{
    return poiKeyword_;
}

void PointOfInterest::setPoiKeyword(const QString &newPoiKeyword)
{
    poiKeyword_ = newPoiKeyword;
}

POSITION_FRAME PointOfInterest::poiFrame() const
{
    return poiFrame_;
}

void PointOfInterest::setPoiFrame(POSITION_FRAME newPoiFrame)
{
    poiFrame_ = newPoiFrame;
}

QStringList PointOfInterest::poiLabels() const
{
    return poiLabels_;
}

void PointOfInterest::setPoiLabels(const QStringList &newPoiLabels)
{
    poiLabels_ = newPoiLabels;
}

double PointOfInterest::poiDirection() const
{
    return poiDirection_;
}

void PointOfInterest::setPoiDirection(double newPoiDirection)
{
    poiDirection_ = newPoiDirection;
}

arma::vec3 PointOfInterest::poiPosition() const
{
    return poiPosition_;
}

void PointOfInterest::setPoiPosition(const arma::vec3 &newPoiPosition)
{
    poiPosition_ = newPoiPosition;
}

QString PointOfInterest::poiGeojson() const
{
    return poiGeojson_;
}

void PointOfInterest::setPoiGeojson(const QString &newPoiGeojson)
{
    poiGeojson_ = newPoiGeojson;
}

QString PointOfInterest::poiName() const
{
    return poiName_;
}

void PointOfInterest::setPoiName(const QString &newPoiName)
{
    poiName_ = newPoiName;
}

QString PointOfInterest::poiNameI18n() const
{
    return poiNameI18n_;
}

void PointOfInterest::setPoiNameI18n(const QString &newPoiNameI18n)
{
    poiNameI18n_ = newPoiNameI18n;
}

InstagentVariableDefs *PointOfInterest::vardefs() const
{
    return vardefs_;
}

InstagentVariablePoolwrtPOI *PointOfInterest::varpool() const
{
    return varpool_;
}

void PointOfInterest::__load_vardefs__(const QJsonObject &jo)
{
    QJsonObject jotmp = jo;
    if(jo.contains("poiVarDefs"))
    {
        iagnt::InstagentKeys c;
        jotmp.insert(c.key_vardefs, jo.value("poiVarDefs"));
        jotmp.remove("poiVarDefs");
    }
    this->vardefs()->from_json(jotmp);
}

void PointOfInterest::__save_vardefs__(QJsonObject &jo) const
{
    this->vardefs()->to_json(jo);
    iagnt::InstagentKeys c;
    QJsonObject jotmp = jo;
    if(jotmp.contains(c.key_vardefs))
    {
        jo.insert("poiVarDefs", jotmp.value(c.key_vardefs));
        jo.remove(c.key_vardefs);
    }
}

void PointOfInterest::__load_varpool__(const QJsonObject &jo)
{
    this->varpool()->from_json(jo);
    auto varnames = this->vardefs()->varkeywords();
    for (auto varname : varnames) {
        if (!this->varpool()->has_var(varname)) {
            auto vardef = this->vardefs()->vardef_or_null(varname);
            if (vardef) {
                this->varpool()->reset_var(vardef);
            }
        }
    }
}

void PointOfInterest::__save_varpool__(QJsonObject &jo) const
{
    this->varpool()->to_json(jo);
}



}


