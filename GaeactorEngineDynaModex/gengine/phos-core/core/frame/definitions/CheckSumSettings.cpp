#include "CheckSumSettings.h"
#include "CheckSum.h"
#include "CheckSumBase.h"
#include "CheckSumInterface.h"
#include "aos_kernel_global_json_suffix.h"

aos::CheckSumSettings::CheckSumSettings(QObject *parent)
    : QObject (parent)
    , start_index_(0)
    , end_index_(1)
    , temp_checksum_plugin_(nullptr)
{

}

void aos::CheckSumSettings::from_json(QJsonObject jo)
{
    this->start_index_ = jo[aos::FRAMA_GENERAL_CHECKSUM_START_INDEX].toInt();
    this->end_index_ = jo[aos::FRAMA_GENERAL_CHECKSUM_END_INDEX].toInt();
    this->priority_ = jo[aos::FRAMA_GENERAL_CHECKSUM_PRIORITY].toInt();
    auto mmsgkey = jo[aos::FRAMA_GENERAL_CHECKSUM_MATCHING_MSGKEY].toString("").toUtf8();
    if (mmsgkey.isEmpty()) {
        this->matching_msgkey_ = QByteArray();
    } else {
        this->matching_msgkey_.append(QByteArray::fromHex(mmsgkey));
    }

    this->param_checksummed_ = jo[aos::FRAMA_GENERAL_CHECKSUM_PARAM_NAME].toString().toUtf8();
    this->checksum_plugin_name_ = jo[aos::FRAMA_GENERAL_CHECKSUM_PLUGIN].toString();
    this->endianness_ = static_cast<aos::Endianness>(jo[aos::FRAMA_GENERAL_CHECKSUM_ENDIANNESS].toInt());
    if (jo.contains(aos::FRAMA_GENERAL_CHECKSUM_SETTINGS)) {
        this->checksum_settings_jo_ = jo[aos::FRAMA_GENERAL_CHECKSUM_SETTINGS].toObject();
    } else if (jo.contains(GET_QSTRING_FROM_CONST_CHAR_PTR(aos::FRAMA_GENERAL_CHECKSUM_SETTINGS) + GET_QSTRING_FROM_CONST_CHAR_PTR(aos::json_object_string_suffix))) {
        auto jos = jo[GET_QSTRING_FROM_CONST_CHAR_PTR(aos::FRAMA_GENERAL_CHECKSUM_SETTINGS) + GET_QSTRING_FROM_CONST_CHAR_PTR(aos::json_object_string_suffix)].toString();
        this->checksum_settings_jo_ = aos::AosKernelCommon::string_to_json_object(jos);
    } else {
        this->checksum_settings_jo_ = QJsonObject();
    }

}

void aos::CheckSumSettings::to_json(QJsonObject &tjo)
{
    QJsonObject jo;

    jo[aos::FRAMA_GENERAL_CHECKSUM_START_INDEX] = this->start_index();
    jo[aos::FRAMA_GENERAL_CHECKSUM_END_INDEX] = this->end_index();
    jo[aos::FRAMA_GENERAL_CHECKSUM_PRIORITY] = this->priority();
    if (this->matching_msgkey_.isEmpty()) {
        jo[aos::FRAMA_GENERAL_CHECKSUM_MATCHING_MSGKEY] = QString();
    } else {
        jo[aos::FRAMA_GENERAL_CHECKSUM_MATCHING_MSGKEY] = QString(this->matching_msgkey_.toHex());
    }

    jo[aos::FRAMA_GENERAL_CHECKSUM_PARAM_NAME] = QString(this->param_checksummed());
    jo[aos::FRAMA_GENERAL_CHECKSUM_PLUGIN] = this->checksum_plugin_name();
    jo[aos::FRAMA_GENERAL_CHECKSUM_ENDIANNESS] = this->endianness();
    jo[aos::FRAMA_GENERAL_CHECKSUM_SETTINGS] = this->checksum_settings_jo();
    jo[GET_QSTRING_FROM_CONST_CHAR_PTR(aos::FRAMA_GENERAL_CHECKSUM_SETTINGS) + GET_QSTRING_FROM_CONST_CHAR_PTR(aos::json_object_string_suffix)]
        = aos::AosKernelCommon::json_object_to_string(this->checksum_settings_jo());

    tjo = jo;
}


int aos::CheckSumSettings::priority() const
{
    return priority_;
}

int aos::CheckSumSettings::start_index() const
{
    return start_index_;
}

int aos::CheckSumSettings::end_index() const
{
    return end_index_;
}

QByteArray aos::CheckSumSettings::param_checksummed() const
{
    return param_checksummed_;
}

void aos::CheckSumSettings::set_priority(int priority)
{
    priority_ = priority;
}

void aos::CheckSumSettings::set_start_index(int start_index)
{
    start_index_ = start_index;
}

void aos::CheckSumSettings::set_end_index(int end_index)
{
    end_index_ = end_index;
}

void aos::CheckSumSettings::set_param_checksummed(const QByteArray &param_check_summed)
{
    param_checksummed_ = param_check_summed;
}

QString aos::CheckSumSettings::checksum_plugin_name() const
{
    return checksum_plugin_name_;
}

void aos::CheckSumSettings::set_checksum_plugin_name(const QString &checksum_plugin_name)
{
    checksum_plugin_name_ = checksum_plugin_name;
}

aos::CheckSumBase *aos::CheckSumSettings::get_checksum_plugin_or_null()
{
    if (this->checksum_plugin_name() == aos::EMPTY_STR) {
        return nullptr;
    }
    if (this->temp_checksum_plugin_ == nullptr) {
        // not initialized
        this->temp_checksum_plugin_ = aos::CheckSum::get(this->checksum_plugin_name(), nullptr);
        this->temp_checksum_plugin_->apply_settings(this->checksum_settings_jo());
        return this->temp_checksum_plugin_;
    } else if (this->temp_checksum_plugin_->plugin_name() == this->checksum_plugin_name()) {
        return this->temp_checksum_plugin_;
    } else {
        // this->temp_checksum_plugin_->plugin_name() != this->checksum_plugin_name()
        // release old one
        auto p = this->temp_checksum_plugin_;
        p->deleteLater();
        this->temp_checksum_plugin_ = aos::CheckSum::get(this->checksum_plugin_name(), nullptr);
        this->temp_checksum_plugin_->apply_settings(this->checksum_settings_jo());
        return this->temp_checksum_plugin_;
    }
}

aos::Endianness aos::CheckSumSettings::endianness() const
{
    return endianness_;
}

void aos::CheckSumSettings::set_endianness(const aos::Endianness &endianness)
{
    endianness_ = endianness;
}

void aos::CheckSumSettings::rename_parameter_checksummed(QByteArray fromba, QByteArray toba)
{
    if (this->param_checksummed_ == fromba && toba.startsWith(QByteArray(aos::PARAM_NAME_TYPE_PREFIX))) {
        this->set_param_checksummed(toba);
    }
}

QJsonObject aos::CheckSumSettings::checksum_settings_jo() const
{
    return checksum_settings_jo_;
}

void aos::CheckSumSettings::set_checksum_settings_jo(const QJsonObject &checksum_settings_jo)
{
    checksum_settings_jo_ = checksum_settings_jo;
}

QByteArray aos::CheckSumSettings::matching_msgkey() const
{
    return matching_msgkey_;
}

QString aos::CheckSumSettings::matching_msgkey_display() const
{
    if (this->matching_msgkey_.isEmpty()) {
        return aos::msgkey_wildcard;
    } else {
        return this->matching_msgkey_.toHex();
    }
}

void aos::CheckSumSettings::set_matching_msgkey(const QByteArray &matching_msgkey)
{
    this->matching_msgkey_ = matching_msgkey;
}
