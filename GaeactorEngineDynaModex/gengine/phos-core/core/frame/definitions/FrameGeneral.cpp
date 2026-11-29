#include "FrameGeneral.h"
#include "CheckSumSettings.h"
#include "fillers.h"

aos::FrameGeneral::FrameGeneral(QObject *parent)
    : QObject (parent)
{

}

void aos::FrameGeneral::from_json(QJsonObject jo)
{
    const QString sig = jo[aos::FRAMA_GENERAL_SIGNATURE].toString();
    if (this->signature().trimmed().isEmpty()) {
        if (!sig.trimmed().isEmpty()) {
            this->signature_ = sig;
        } else {
            this->signature_ = aos::AosKernelCommon::generate_signature();
        }
    }
    this->name_ = jo[aos::FRAMA_GENERAL_NAME].toString();
    this->note_ = jo[aos::FRAMA_GENERAL_NOTE].toString();
    this->frame_length_fixed_ = jo[aos::FRAMA_GENERAL_FRAME_LENGTH_FIXED].toInt();

    QJsonArray spsbi_ja = jo[aos::FRAMA_GENERAL_STABLE_PARAM_START_BYTE_INDICES].toArray();
    for (int isj = 0, nsj = spsbi_ja.size(); isj < nsj; ++isj) {
        int spsbi = spsbi_ja[isj].toInt();
        this->stable_param_start_byte_indices_.append(spsbi);
    }

    QJsonArray payload_range_indices_ja = jo[aos::FRAMA_GENERAL_PAYLOAD_RANGE_INDICES].toArray();
    QList<int> payload_range_indices = aos::AosKernelCommon::json_array_to_ints(payload_range_indices_ja);
    set_payload_range_indices(payload_range_indices.toVector());

    QJsonArray checksum_ja = jo[aos::FRAMA_GENERAL_CHECK_SUMS].toArray();
    for (int icj = 0, ncj = checksum_ja.size(); icj < ncj; ++icj) {
        QJsonObject checksum_jo = checksum_ja[icj].toObject();
        aos::CheckSumSettings* css = new aos::CheckSumSettings(this);
        css->from_json(checksum_jo);
        add_checksum_settings(css);
    }

    QJsonArray filler_ja = jo[aos::FRAMA_GENERAL_FILLERS].toArray();
    for (int ifj = 0, nfj = filler_ja.size(); ifj < nfj; ++ifj) {
        QJsonObject filler_jo = filler_ja[ifj].toObject();
        auto filler_type = aos::Filler::filler_type(filler_jo);
        switch (filler_type) {
        case aos::FillerRepeater: {
            aos::Filler* filler = new aos::Repeater(this);
            filler->from_json(filler_jo);
            this->fillers_.insert(filler->filler_name(), filler);
            break;
        }
        case aos::FillerInferrerGeneral: {
            aos::Filler* filler = new aos::InferrerGeneral(this);
            filler->from_json(filler_jo);
            this->fillers_.insert(filler->filler_name(), filler);
            break;
        }
        }
    }
}

void aos::FrameGeneral::to_json(QJsonObject &jo)
{
    jo[aos::FRAMA_GENERAL_SIGNATURE] = this->signature();
    jo[aos::FRAMA_GENERAL_NAME] = this->name();
    jo[aos::FRAMA_GENERAL_NOTE] = this->note();
    jo[aos::FRAMA_GENERAL_FRAME_LENGTH_FIXED] = this->frame_length_fixed_;

    QJsonArray spsbi_ja;
    for (int i = 0, n = this->stable_param_start_byte_indices_.size();i < n; ++i) {
        spsbi_ja.append(this->stable_param_start_byte_indices_[i]);
    }
    jo[aos::FRAMA_GENERAL_STABLE_PARAM_START_BYTE_INDICES] = spsbi_ja;

    jo[aos::FRAMA_GENERAL_PAYLOAD_RANGE_INDICES] =
        aos::AosKernelCommon::ints_to_json_array(this->payload_range_indices().toList());

    {
        QJsonArray checksum_ja;
        auto ckeys = this->checksums_.keys();
        for (auto ckey : ckeys) {
            auto submap = this->checksums_.value(ckey);
            auto css = submap.values();
            for (auto cs : css) {
                QJsonObject checksum_jo;
                cs->to_json(checksum_jo);
                checksum_ja.append(checksum_jo);
            }
        }
        jo[aos::FRAMA_GENERAL_CHECK_SUMS] = checksum_ja;
    }

    QJsonArray filler_ja;
    QMapIterator<QByteArray, aos::Filler*> iterf(this->fillers_);
    while (iterf.hasNext()) {
        iterf.next();
        QJsonObject filler_jo;
        iterf.value()->to_json(filler_jo);
        filler_ja.append(filler_jo);
    }
    jo[aos::FRAMA_GENERAL_FILLERS] = filler_ja;
}

void aos::FrameGeneral::set_name(const QString &name)
{
    name_ = name;
}

QString aos::FrameGeneral::signature() const
{
    return signature_;
}

QString aos::FrameGeneral::name() const
{
    return name_;
}
