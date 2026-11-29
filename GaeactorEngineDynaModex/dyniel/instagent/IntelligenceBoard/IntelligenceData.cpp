#include "IntelligenceData.h"
#include "InstagentCommon.h"
#include "InstagentGlobals.h"

namespace iagnt {

IntelligenceData::IntelligenceData(QObject *parent)
    : QObject(nullptr)
    , iSig_(QString("i_%1").arg(iagnt::InstagentCommon::generate_random_string()))
    , iPackage_(new iagnt::IntelligenceDataPackage(nullptr))
{

}

IntelligenceData::~IntelligenceData()
{
    if(iPackage_)
    {
        iPackage_->deleteLater();
    }
}

void IntelligenceData::from_json(const QJsonObject &jo)
{
    ifldmd::IntelligenceDataKeys c;

    this->iSig_ = jo[c.key_iSig].toString();

    this->iBriefLon_ = jo[c.key_iBriefLon].toDouble();
    this->iBriefLat_ = jo[c.key_iBriefLat].toDouble();
    this->iBriefHgt_ = jo[c.key_iBriefHgt].toDouble();
    this->iBriefRef_ = jo[c.key_iBriefRef].toInt();

    this->iGeoJSON_ = jo[c.key_iGeoJSON].toObject();

    this->iDirHeading_ = jo[c.key_iDirHeading].toDouble();
    this->iDirEgress_ = jo[c.key_iDirEgress].toDouble();

    this->iDirHeadingNote_ = jo[c.key_iDirHeadingNote].toString();
    this->iDirEgressNote_ = jo[c.key_iDirEgressNote].toString();

    this->iPubTimeEpoch_ = jo[c.key_iPubTimeEpoch].toDouble();

    this->iPubSource_ = jo[c.key_iPubSource].toDouble();
    this->iPubMarker_ = jo[c.key_iPubMarker].toDouble();

    this->iPackage_->from_json(jo[c.key_iPackage].toObject());

}

void IntelligenceData::to_json(QJsonObject &tjo)
{
    QJsonObject jo;
    ifldmd::IntelligenceDataKeys c;

    jo[c.key_iSig] = this->iSig_;
    jo[c.key_iBriefLon] = this->iBriefLon_;
    jo[c.key_iBriefLat] = this->iBriefLat_;
    jo[c.key_iBriefHgt] = this->iBriefHgt_;
    jo[c.key_iBriefRef] = this->iBriefRef_;

    jo[c.key_iGeoJSON] = this->iGeoJSON_;

    jo[c.key_iDirHeading] = this->iDirHeading_;
    jo[c.key_iDirEgress] = this->iDirEgress_;

    jo[c.key_iDirHeadingNote] = this->iDirHeadingNote_;
    jo[c.key_iDirEgressNote] = this->iDirEgressNote_;

    jo[c.key_iPubTimeEpoch] = this->iPubTimeEpoch_;

    jo[c.key_iPubSource] = this->iPubSource_;
    jo[c.key_iPubMarker] = this->iPubMarker_;

    QJsonObject packagejo;
    this->iPackage_->to_json(packagejo);
    jo[c.key_iPackage] = packagejo;

    tjo = jo;

}

QString IntelligenceData::iSig() const
{
    return iSig_;
}

void IntelligenceData::iBriefLocation(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->iBriefLon_;
    lat = this->iBriefLat_;
    hgt = this->iBriefHgt_;
    ref = this->iBriefRef_;
}

void IntelligenceData::setIBriefLocation(const double &lon, const double &lat, const double &hgt, const int &ref)
{
    this->iBriefLon_ = lon;
    this->iBriefLat_ = lat;
    this->iBriefHgt_ = hgt;
    this->iBriefRef_ = ref;
}

QJsonObject IntelligenceData::iGeoJSON() const
{
    return iGeoJSON_;
}

void IntelligenceData::setIGeoJSON(const QJsonObject &newIGeoJSON)
{
    iGeoJSON_ = newIGeoJSON;
}

double IntelligenceData::iDirHeading() const
{
    return iDirHeading_;
}

void IntelligenceData::setIDirHeading(double newIDirHeading)
{
    iDirHeading_ = newIDirHeading;
}

double IntelligenceData::iDirEgress() const
{
    return iDirEgress_;
}

void IntelligenceData::setIDirEgress(double newIDirEgress)
{
    iDirEgress_ = newIDirEgress;
}

QString IntelligenceData::iDirHeadingNote() const
{
    return iDirHeadingNote_;
}

void IntelligenceData::setIDirHeadingNote(const QString &newIDirHeadingNote)
{
    iDirHeadingNote_ = newIDirHeadingNote;
}

QString IntelligenceData::iDirEgressNote() const
{
    return iDirEgressNote_;
}

void IntelligenceData::setIDirEgressNote(const QString &newIDirEgressNote)
{
    iDirEgressNote_ = newIDirEgressNote;
}

qint64 IntelligenceData::iPubTimeEpoch() const
{
    return iPubTimeEpoch_;
}

void IntelligenceData::setIPubTimeEpoch(qint64 newIPubTimeEpoch)
{
    iPubTimeEpoch_ = newIPubTimeEpoch;
}

QString IntelligenceData::iPubSource() const
{
    return iPubSource_;
}

void IntelligenceData::setIPubSource(const QString &newIPubSource)
{
    iPubSource_ = newIPubSource;
}

QString IntelligenceData::iPubMarker() const
{
    return iPubMarker_;
}

void IntelligenceData::setIPubMarker(const QString &newIPubMarker)
{
    iPubMarker_ = newIPubMarker;
}

IntelligenceItem *IntelligenceData::binding_iitem() const
{
    return binding_iitem_;
}

void IntelligenceData::set_binding_iitem(IntelligenceItem *newBinding_iitem)
{
    binding_iitem_ = newBinding_iitem;
}

void IntelligenceData::reset_binding()
{
    this->binding_iitem_ = nullptr;
}

IntelligenceDataPackage::IntelligenceDataPackage(QObject *parent)
    : QObject(nullptr)
{

}

IntelligenceDataPackage::~IntelligenceDataPackage()
{

}

void IntelligenceDataPackage::from_json(const QJsonObject &jo)
{
    ifldmd::IntelligenceDataPackageKeys c;

    this->iUsageVerb_ = jo[c.key_iUsage].toString();
    this->iPatchObjects_ = jo[c.key_iPatchObjects].toArray();
    this->iMultimediaObjects_ = jo[c.key_iMultimediaObjects].toArray();
}

void IntelligenceDataPackage::to_json(QJsonObject &jo)
{
    ifldmd::IntelligenceDataPackageKeys c;
    jo[c.key_iUsage] = this->iUsageVerb_;
    jo[c.key_iPatchObjects] = this->iPatchObjects_;
    jo[c.key_iMultimediaObjects] = this->iMultimediaObjects_;
}

QString IntelligenceDataPackage::iUsageVerb() const
{
    return iUsageVerb_;
}

void IntelligenceDataPackage::setIUsageVerb(const QString &newIUsageVerb)
{
    iUsageVerb_ = newIUsageVerb;
}

QJsonArray IntelligenceDataPackage::iPatchObjects() const
{
    return iPatchObjects_;
}

void IntelligenceDataPackage::setIPatchObjects(const QJsonArray &newIPatchObjects)
{
    iPatchObjects_ = newIPatchObjects;
}

QJsonArray IntelligenceDataPackage::getIMultimediaObjects() const
{
    return iMultimediaObjects_;
}

void IntelligenceDataPackage::setIMultimediaObjects(const QJsonArray &newIMultimediaObjects)
{
    iMultimediaObjects_ = newIMultimediaObjects;
}

}
