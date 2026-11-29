#include "Filler.h"


aos::Filler::Filler(QObject *parent)
    : QObject(parent)
{

}


void aos::Filler::from_json(const QJsonObject &jo)
{
    this->filler_type_ = static_cast<aos::FillerType>(jo[aos::FRAMA_GENERAL_FILLER_TYPE].toInt());
    this->filler_name_ = jo[aos::FRAMA_GENERAL_FILLER_NAME].toString().toUtf8();
    this->filler_hint_param_type_ = static_cast<aos::FillerHintParamType>(jo[aos::FRAMA_GENERAL_FILLER_HINT_PARAM_TYPE].toInt(aos::FillerHintFramaParam));
    this->filler_hint_param_ = jo[aos::FRAMA_GENERAL_FILLER_HINT_PARAM].toString().toUtf8();
    this->filler_target_param_name_ = jo[aos::FRAMA_GENERAL_FILLER_TARGET_PARAM].toString().toUtf8();
}

void aos::Filler::to_json(QJsonObject &jo)
{
    jo[aos::FRAMA_GENERAL_FILLER_TYPE] = this->filler_type();
    jo[aos::FRAMA_GENERAL_FILLER_NAME] = QString(this->filler_name());
    jo[aos::FRAMA_GENERAL_FILLER_HINT_PARAM_TYPE] = this->filler_hint_param_type();
    jo[aos::FRAMA_GENERAL_FILLER_HINT_PARAM] = QString(this->filler_hint_param());
    jo[aos::FRAMA_GENERAL_FILLER_TARGET_PARAM] = QString(this->filler_target_param_name());
}

aos::FillerType aos::Filler::filler_type() const
{
    return filler_type_;
}

void aos::Filler::set_filler_type(const aos::FillerType &filler_type)
{
    filler_type_ = filler_type;
}

QByteArray aos::Filler::filler_hint_param() const
{
    return filler_hint_param_;
}

void aos::Filler::set_filler_hint_param(const QByteArray &filler_hint_param_name)
{
    filler_hint_param_ = filler_hint_param_name;
}

aos::FillerType aos::Filler::filler_type(const QJsonObject &jo)
{
    return static_cast<aos::FillerType>(jo[aos::FRAMA_GENERAL_FILLER_TYPE].toInt());
}

QByteArray aos::Filler::filler_name() const
{
    return filler_name_;
}

void aos::Filler::set_filler_name(const QByteArray &filler_name)
{
    filler_name_ = filler_name;
}

void aos::Filler::rename_parameters_in_filler(QByteArray fromba, QByteArray toba)
{
    rename(this->filler_hint_param_, fromba, toba);
    rename(this->filler_target_param_name_, fromba, toba);
}

void aos::Filler::rename(QByteArray &parameter, QByteArray fromba, QByteArray toba)
{
    if (parameter == fromba && toba.startsWith(QByteArray(aos::PARAM_NAME_TYPE_PREFIX))) {
        parameter = fromba;
    }
}

aos::FillerHintParamType aos::Filler::filler_hint_param_type() const
{
    return filler_hint_param_type_;
}

void aos::Filler::set_filler_hint_param_type(const aos::FillerHintParamType &filler_hint_param_type)
{
    filler_hint_param_type_ = filler_hint_param_type;
}

QByteArray aos::Filler::filler_target_param_name() const
{
    return filler_target_param_name_;
}

void aos::Filler::set_filler_target_param_name(const QByteArray &filler_target_param_name)
{
    filler_target_param_name_ = filler_target_param_name;
}

void aos::Filler::clear_filler_target_param_name()
{
    this->filler_target_param_name_.clear();
}
