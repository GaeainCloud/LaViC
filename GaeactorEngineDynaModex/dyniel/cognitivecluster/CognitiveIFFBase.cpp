#include "CognitiveIFFBase.h"

namespace cgntv {

CognitiveIFFBase::CognitiveIFFBase(QObject *parent)
    : CognitiveBase{parent}
{

}

CognitiveIFFEvidence *CognitiveIFFBase::get_evidence_or_null(const QString &evdsig)
{
    if (this->evidences_.contains(evdsig)) {
        return this->evidences_.value(evdsig);
    } else {
        return nullptr;
    }
}

CognitiveIFFEvidence::CognitiveIFFEvidence(QObject *parent)
    : QObject{parent}
{
}

void CognitiveIFFEvidence::from_json(const QJsonObject &json_obj)
{
    evd_sig_ = json_obj["evdsig"].toString();
    evidence_description_ = json_obj["evddesc"].toString();
    evidence_description_i18n_ = json_obj["evddescI18n"].toString();
}

void CognitiveIFFEvidence::to_json(QJsonObject &json_obj) const
{
    json_obj["evdsig"] = evd_sig_;
    json_obj["evddesc"] = evidence_description_;
    json_obj["evddescI18n"] = evidence_description_i18n_;
}

QString CognitiveIFFEvidence::evidence_signature() const
{
    return this->evd_sig_;
}

QString CognitiveIFFEvidence::evidence_description() const
{
    return evidence_description_;
}

void CognitiveIFFEvidence::setEvidence_description(const QString &newEvidence_description)
{
    evidence_description_ = newEvidence_description;
}

QString CognitiveIFFEvidence::evidence_description_i18n() const
{
    return evidence_description_i18n_;
}

void CognitiveIFFEvidence::setEvidence_description_i18n(const QString &newEvidence_description_i18n)
{
    evidence_description_i18n_ = newEvidence_description_i18n;
}

void CognitiveIFFBase::load_evidences()
{
    auto djo = getDefaultSettingsJo();
    auto evdja = djo["evidences"].toArray();
    qDeleteAll(this->evidences_);
    this->evidences_.clear();

    for (auto iev = 0, nev = evdja.size(); iev < nev; ++iev) {
        auto evdjo = evdja.at(iev).toObject();
        auto evd = new CognitiveIFFEvidence(this);
        evd->from_json(evdjo);
        auto evdsig = evd->evidence_signature();
        if (!this->evidences_.contains(evdsig)) {
            this->evidences_[evdsig] = evd;
        }
    }
}




}


