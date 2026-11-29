#ifndef JSONSCHEMAVALIDATOR_H
#define JSONSCHEMAVALIDATOR_H

#include "AosKernelCommon.h"
#include "aosk_jsonschemavalidator_export_global.h"
#include "rapidjson/schema.h"
#include "rapidjson/stringbuffer.h"

namespace aos {

class AOS_KERNEL_VALIDATOR_EXPORT JsonSchemaValidator : public QObject
{
    Q_OBJECT
public:
    explicit JsonSchemaValidator(QObject* parent);
    virtual ~JsonSchemaValidator();

    void init_json_schema_validator(const QString& schema);

    bool validate_input(const QJsonObject& inputjo, QString& error);

    bool validate_input(const QJsonValue& inputjv, QString& error);

private:

    static void init_schema_translation_settings(bool& ok);

private:

    bool _validate_input(const QString& inputstr, QString& error);
    bool _validate_input(const QJsonValue& inputjv, QString& error);

private:

    QString schema_original_;
    QMutex schema_mutex;
    rapidjson::SchemaDocument * schema_;
    QMutex service_validator_mutex;
    rapidjson::SchemaValidator* service_validator_;

    //   keyword,   language,  translation
    static QMap<QString, QMap<QString, QString>> keyword_translations_;

private:

    static QString sv_translations;
    static QString sv_keyword     ;
    static QString sv_packs       ;
    static QString sv_lang        ;
    static QString sv_translation ;

};

}

#endif // JSONSCHEMAVALIDATOR_H
