#include "GaeaVariable.h"
#include <QStack>
#include "rapidjson/document.h"
#include "rapidjson/pointer.h"
#include "rapidjson/stringbuffer.h"
#include "rapidjson/writer.h"

#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QUuid>

#include <iostream>

GaeaVariableDef::GaeaVariableDef(QObject *parent)
    : QObject(nullptr)
    , varSignature(QUuid::createUuid().toString())
{

}

void GaeaVariableDef::from_json(const QJsonObject &variable)
{
    // lambda function to convert QString to QJsonArray
    auto toQJsonArray = [](const QString &str) -> QJsonArray {
        QJsonDocument doc = QJsonDocument::fromJson(str.toUtf8());
        return doc.array();
    };

    auto toQJsonObject = [](const QString &str) -> QJsonObject {
        QJsonDocument doc = QJsonDocument::fromJson(str.toUtf8());
        return doc.object();
    };

    /**
     *
     *  {
     *      "varKeyword" : "f",
     *      "varType" : "Double",
     *      "varUnit" : "MHz",
     *      "varLimits" : "f>=0.01",
     *      "varNameEn" : "System Frequency(MHz)",
     *      "varNoteEn" : "System Frequency(MHz)",
     *      "varNameI18n" : "系统的频率(MHz)",
     *      "varNoteI18n" : "系统的频率(MHz)",
     *      "varDefault" : "1.0"
     *  }
     *
     */
    this->varSignature = variable["varSignature"].toString();
    if (this->varSignature.isEmpty()) {
        // use uuid as signature
        this->varSignature = QUuid::createUuid().toString();
    }
    this->varKeyword = variable["varKeyword"].toString();
    auto vtype = variable["varType"].toString();
    if (vtype == "String") {
        this->varType = GaeaVarTypeString;
    } else if (vtype == "Integer") {
        this->varType = GaeaVarTypeIntger;
    } else if (vtype == "Double") {
        this->varType = GaeaVarTypeDouble;
    } else if (vtype == "IntVector") {
        this->varType = GaeaVarTypeIntVec;
    } else if (vtype == "DoubleVector") {
        this->varType = GaeaVarTypeDblVec;
    } else {
        this->varType = GaeaVarTypeUnknwn;
    }
    this->varUnit = variable["varUnit"].toString();
    this->varLimits = variable["varLimits"].toString();
    this->varNameEn = variable["varNameEn"].toString();
    this->varNoteEn = variable["varNoteEn"].toString();
    this->varNameI18n = variable["varNameI18n"].toString();
    this->varNoteI18n = variable["varNoteI18n"].toString();
    this->varSchema = toQJsonObject(variable["varSchema"].toString());

    this->varDefault = QJsonArray();
    auto varjv =  variable["varDefault"];
    switch(varjv.type()) {
    case QJsonValue::Double: {
        if (this->varType == GaeaVarTypeIntger) {
            this->varDefault.append(varjv.toInt(0));
        } else if (this->varType == GaeaVarTypeDouble) {
            this->varDefault.append(varjv.toDouble(0.0));
        } else {
            this->varDefault.append(varjv.toDouble(0.0));
        }
        break;
    }
    case QJsonValue::Bool: {
        this->varDefault.append(varjv.toBool(false));
        break;
    }
    case QJsonValue::Array: {
        this->varDefault = varjv.toArray();
        break;
    }
    case QJsonValue::Object: {
        this->varDefault.append(varjv.toObject());
        break;
    }
    case QJsonValue::String: {
        if (vtype != GaeaVarTypeString) {
            // default value mismatch
            // try to convert the string to correct value
            switch(varType) {
            case GaeaVarTypeDouble: {
                this->varDefault.append(varjv.toString().toDouble());
                break;
            }
            case GaeaVarTypeIntger: {
                this->varDefault.append(varjv.toString().toInt());
                break;
            }
            case GaeaVarTypeIntVec: {
                auto jastr = varjv.toString();
                auto ja = toQJsonArray(jastr);
                this->varDefault = ja;
                break;
            }
            case GaeaVarTypeDblVec: {
                auto jastr = varjv.toString();
                auto ja = toQJsonArray(jastr);
                this->varDefault = ja;
                break;
            }
            case GaeaVarTypeUnknwn: {
                break;
            }
            case GaeaVarTypeString:
                break;
            }
        } else {
            this->varDefault.append(varjv.toString());
        }
        break;
    }
    case QJsonValue::Null:
    case QJsonValue::Undefined:
        break;
    }
}

void GaeaVariableDef::to_json(QJsonObject &variable) const
{
    // lambda function to convert QJsonArray to QString
    auto toQStringByJsonArray = [](const QJsonArray &arr) -> QString {
        QJsonDocument doc(arr);
        return doc.toJson(QJsonDocument::Compact);
    };

    auto toQStringByJsonObject = [](const QJsonObject &obj) -> QString {
        QJsonDocument doc(obj);
        return doc.toJson(QJsonDocument::Compact);
    };

    variable["varSignature"] = this->varSignature;
    variable["varKeyword"] = this->varKeyword;
    switch (this->varType) {
    case GaeaVarTypeString:
        variable["varType"] = "String";
        break;
    case GaeaVarTypeIntger:
        variable["varType"] = "Integer";
        break;
    case GaeaVarTypeDouble:
        variable["varType"] = "Double";
        break;
    case GaeaVarTypeIntVec:
        variable["varType"] = "IntVector";
        break;
    case GaeaVarTypeDblVec:
        variable["varType"] = "DoubleVector";
        break;
    default:
        variable["varType"] = "Unknown";
        break;
    }
    variable["varUnit"] = this->varUnit;
    variable["varLimits"] = this->varLimits;
    variable["varNameEn"] = this->varNameEn;
    variable["varNoteEn"] = this->varNoteEn;
    variable["varNameI18n"] = this->varNameI18n;
    variable["varNoteI18n"] = this->varNoteI18n;
    variable["varSchema"] = toQStringByJsonObject(this->varSchema);
    variable["varDefault"] = toQStringByJsonArray(this->varDefault);
}

void GaeaVariableDef::get_min_max_from_schema(double &min, double &max) const
{
    if (this->varSchema.isEmpty()) {
        min = 0.0;
        max = 0.0;
        return;
    }
    auto schema = this->varSchema;
    if (schema.contains("min")) {
        min = schema["min"].toDouble();
    } else {
        min = 0.0;
    }
    if (schema.contains("max")) {
        max = schema["max"].toDouble();
    } else {
        max = 0.0;
    }
}

