#include "JsonSchemaValidator.h"
#include "I18nSettings.h"
#include "aos_kernel_i18n_global.h"

QMap<QString, QMap<QString, QString>> aos::JsonSchemaValidator::keyword_translations_;
QString aos::JsonSchemaValidator::sv_translations   = "translations";
QString aos::JsonSchemaValidator::sv_keyword        = "keyword";
QString aos::JsonSchemaValidator::sv_packs          = "packs";
QString aos::JsonSchemaValidator::sv_lang           = "lang";
QString aos::JsonSchemaValidator::sv_translation    = "translation";
aos::JsonSchemaValidator::JsonSchemaValidator(QObject *parent)
    : QObject(parent)
    , schema_(nullptr)
    , service_validator_(nullptr)
{

}

aos::JsonSchemaValidator::~JsonSchemaValidator()
{
    QMutexLocker locker_service_validator_mutex(&service_validator_mutex);
    if (this->service_validator_ != nullptr) {
        delete service_validator_;
    }
    QMutexLocker locker_schema_mutex(&schema_mutex);
    if (this->schema_ != nullptr) {
        delete schema_;
    }
}

void aos::JsonSchemaValidator::init_json_schema_validator(const QString &schema)
{
    rapidjson::Document sd;
    if (sd.Parse(schema.toStdString().c_str()).HasParseError()) {
        THROW_EXCEPTION_INFO(tr("Kernel Command Schema Parsed Failed @") + schema)
    } else {
        {
            QMutexLocker locker(&schema_mutex);
            this->schema_original_ = schema;
            if (this->schema_ != nullptr) {
                delete schema_;
            }
            this->schema_ = new rapidjson::SchemaDocument(sd);
        }
        {
            QMutexLocker locker_service_validator_mutex(&service_validator_mutex);
            if (this->service_validator_ != nullptr) {
                delete service_validator_;
            }
            this->service_validator_ = new rapidjson::SchemaValidator(*schema_);
        }
    }
}

bool aos::JsonSchemaValidator::validate_input(const QJsonObject &input_jo, QString &error)
{
    auto input_msg = aos::AosKernelCommon::json_object_to_string(input_jo);
    return _validate_input(input_msg, error);
}

bool aos::JsonSchemaValidator::validate_input(const QJsonValue &inputjv, QString &error)
{
    {
        QMutexLocker locker_service_validator_mutex(&service_validator_mutex);
        if (this->service_validator_ == nullptr) {
            return true;
        }
    }
    QString input_msg;
    switch (inputjv.type()) {
    case QJsonValue::Type::Bool: {
        input_msg = inputjv.toBool() ? "true" : "false";
        break;
    }
    case QJsonValue::Type::Null: {
        input_msg = "null";
        break;
    }
    case QJsonValue::Type::Array: {
        input_msg = aos::AosKernelCommon::json_array_to_string(inputjv.toArray());
        break;
    }
    case QJsonValue::Type::Double:
    {
        input_msg = QString::number(inputjv.toDouble());
        break;
    }
    case QJsonValue::Type::Object: {
        input_msg = aos::AosKernelCommon::json_object_to_string(inputjv.toObject());
        break;
    }
    case QJsonValue::Type::String: {
        input_msg = inputjv.toString();
        break;
    }
    case QJsonValue::Type::Undefined: {
        return false;
    }
    }
    return _validate_input(input_msg, error);
}

void aos::JsonSchemaValidator::init_schema_translation_settings(bool &ok)
{
    if (keyword_translations_.isEmpty()) {
        const auto instdir = aos::AosKernelCommon::get_installer_dir();
        const auto stransl = QString("%1/%2").arg(instdir).arg("data/schema/schema-translations.json");
        if (QFileInfo(stransl).exists()) {
            ok = true;
            auto stransljo = aos::AosKernelCommon::read_json_file_object(stransl);
            auto transls = stransljo[sv_translations].toArray();
            for (auto transl : transls) {
                auto transljo = transl.toObject();
                auto keyword = transljo[sv_keyword].toString();
                auto packs = transljo[sv_packs].toArray();
                QMap<QString, QString> packmap;
                for (auto pack : packs) {
                    auto packjo = pack.toObject();
                    auto lang = packjo[sv_lang].toString();
                    auto translation = packjo[sv_translation].toString();
                    packmap.insert(lang, translation);
                }
                keyword_translations_.insert(keyword, packmap);
            }
        } else {
            ok = false;
        }
    } else {
        ok = true;
    }

}

bool aos::JsonSchemaValidator::_validate_input(const QString &input_msg, QString &error)
{
    QMutexLocker locker_service_validator_mutex(&service_validator_mutex);
    if (this->service_validator_ == nullptr) {
        return true;
    }
    auto ok = false;
    init_schema_translation_settings(ok);
    rapidjson::Document d;
    d.Parse(input_msg.toStdString().c_str());
    this->service_validator_->Reset();
    if (!d.Accept(*service_validator_)) {
        auto keyword_string = service_validator_->GetInvalidSchemaKeyword();
        auto pack = keyword_translations_[keyword_string];
        auto& i18nsettings = aos::i18n::I18nSettings::get();
        auto lang = i18nsettings.get_current_language();
        auto langname = GET_STRUCT_INSTANCE(aos::i18n::i18n_language_enum2name)[lang];
        if (keyword_translations_.isEmpty()
            ||
            !keyword_translations_.contains(keyword_string)
            ||
            !pack.contains(langname)) {
            // 如果检查失败，则打印错误信息
            QJsonObject cmd_error_jo;
            rapidjson::StringBuffer sb;
            service_validator_->GetInvalidSchemaPointer().StringifyUriFragment(sb);
            cmd_error_jo["Invalid schema:"] = sb.GetString();
            cmd_error_jo["Invalid keyword:"] = keyword_string;
            sb.Clear();
            service_validator_->GetInvalidDocumentPointer().StringifyUriFragment(sb);
            cmd_error_jo["Invalid document:"] = sb.GetString();
            sb.Clear();
            error = aos::AosKernelCommon::json_object_to_string(cmd_error_jo, false);
        } else {
            error = pack[langname];
        }

        return false;
    } else {
        return true;
    }
}

