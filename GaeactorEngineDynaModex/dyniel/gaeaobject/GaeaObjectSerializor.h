#ifndef GAEAOBJECTSERIALIZOR_H
#define GAEAOBJECTSERIALIZOR_H

#include <QObject>
#include <QJsonObject>
#include <QJsonArray>
#include "gaeaobject_export_global.h"

/**
 * 
 * 
 * This is a common class for serializing and deserializing GaeaObject.
 * This class use rapidjson to serialize and deserialize GaeaObject.
 * To serialize a GaeaObject, you should call serialize_jsonobject_to_jsonpoints() which will take a QJsonObject as parameter and
 * process the elements in the QJsonObject input recursively to convert them to a list of JSON pointers and return the result to 
 * a QJsonArray. 
 * To deserialize a GaeaObject, you should call deserialize_jsonpoints_to_jsonobject(). which will take a QJsonArray as parameter
 * which is the output of serialize_jsonobject_to_jsonpoints() and process the elements in the QJsonArray to reconstruct the
 * QJsonObject.
 * 
 * 
 * 
 * 
 * 
*/

class GAEAOBJECT_EXPORT GaeaObjectSerializor : public QObject
{
    Q_OBJECT
public:
    explicit GaeaObjectSerializor(QObject *parent = nullptr);

    /**
     * @brief serialize_jsonobject_to_jsonpointers
     * This function will take a QJsonObject as parameter and process the elements in the QJsonObject input recursively to convert them to a list of JSON pointers and return the result to a QJsonArray.
     * @param jo
     * @return
     */
    static QJsonArray serialize_jsonobject_to_jsonpointers(const QJsonObject& jo);

    /**
     * @brief deserialize_jsonpointers_to_jsonobject
     * This function will take a QJsonArray as parameter which is the output of serialize_jsonobject_to_jsonpoints() and process the elements in the QJsonArray to reconstruct the QJsonObject.
    */
    static QJsonObject deserialize_jsonpointers_to_jsonobject(const QJsonArray& ja);

};

#endif // GAEAOBJECTSERIALIZOR_H
