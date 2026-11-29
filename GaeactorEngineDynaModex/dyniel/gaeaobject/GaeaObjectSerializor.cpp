#include "GaeaObjectSerializor.h"
#include <QStack>
#include "rapidjson/document.h"
#include "rapidjson/pointer.h"
#include "rapidjson/stringbuffer.h"
#include "rapidjson/writer.h"

#include <QJsonDocument>

#include <iostream>

GaeaObjectSerializor::GaeaObjectSerializor(QObject *parent)
    : QObject(nullptr)
{

}

QJsonArray GaeaObjectSerializor::serialize_jsonobject_to_jsonpointers(const QJsonObject &jo)
{
    QJsonArray result;
    // iterate through the QJsonObject and extract the JSON point path of each element
    // not that the JSON object might be deeply nested, so we have to avoid using recursion
    // we use a stack to store the JSON object and the JSON point path of each element
    // an example of input JSON object is as follows:
    // {
    //     "foo" : ["bar", "baz"],
    //     "pi" : 3.1416
    // }
    // the output of this function is a JSON array:
    // [
    //     {
    //          "/foo/0" : "bar"
    //     },
    //     {
    //          "/foo/1" : "baz"
    //     },
    //     {    
    //          "/pi" : 3.1416
    //     }
    // ]
    //
    // the value of each element is the value of the element in the original QJsonObject
    // the value are primitive types, so we can use QJsonValue to store them

    //                 jsonstashed, path, anchor (for jsonobject, string as key)
    //                                           (for jsonarray, integer as index)
    typedef std::tuple<QJsonValue, QString, QJsonValue> TupleType;

    auto get_jv = [](TupleType& current){
        return std::get<0>(current);
    };
    auto set_jv = [](TupleType& current, QJsonValue jv){
        std::get<0>(current) = jv;
    };

    auto get_path = [](TupleType& current){
        return std::get<1>(current);
    };
    auto set_path = [](TupleType& current, QString path){
        std::get<1>(current) = path;
    };

    auto get_anchor = [](TupleType& current){
        return std::get<2>(current);
    };
    auto set_anchor = [](TupleType& current, QJsonValue anchor){
        std::get<2>(current) = anchor;
    };

    auto build_json_element_object = [](const QString& key, const QJsonValue& value){
        QJsonObject o;
        o[key] = value;
        return o;
    };



    // iterate through the QJsonObject and extract the JSON point path of each element
    for (auto ijo = jo.begin(), njo = jo.end(); ijo != njo; ++ijo) {

        // the stack to store the start of a json value in case of the value is a json object or a json array
        QStack<QString> entry_stack;

        // the stack to store the json object and the json point path of each element
        QStack<TupleType> stack;

        // the json object and the json point path of the current element
        TupleType current;

        // the json object and the json point path of the current element
        set_jv(current, ijo.value());
        set_path(current, "/" + ijo.key());
        set_anchor(current, ijo.key());

        // push the current element to the stack
        stack.push(current);

        // iterate through the stack
        while (!stack.isEmpty()) {

            // pop the top element from the stack
            current = stack.pop();

            // get the json object and the json point path of the current element
            const QJsonValue& current_json_object = get_jv(current);
            const auto& current_json_point_path = get_path(current);

            QJsonValue current_json_value;
            switch(current_json_object.type()) {
            case QJsonValue::Object: {
                // get the json value of the current element
//                auto current_json_key = get_anchor(current).toString();
                current_json_value = current_json_object.toObject();
                break;
            }
            case QJsonValue::Array: {
//                auto current_json_key = get_anchor(current).toInt();
                current_json_value = current_json_object.toArray(); //[current_json_key];
                break;
            }
            default: {
                current_json_value = current_json_object;
                break;
            }
            }

            // if the json value is a json object or a json array
            if ((current_json_value.isObject() && !current_json_value.toObject().isEmpty())
                || (current_json_value.isArray() && !current_json_value.toArray().isEmpty())) {

                // if the json value is a json object
                if (current_json_value.isObject()) {

                    // get the json object of the json value
                    auto current_json_object = current_json_value.toObject();

                    // iterate through the json object
                    for (auto ijo = current_json_object.begin(), njo = current_json_object.end(); ijo != njo; ++ijo) {

                        // get the json point path of the current element
                        auto current_json_point_path_ex = current_json_point_path + "/" + ijo.key();

                        auto current_json_key = ijo.key();

                        // push the current element to the stack
                        stack.push({ijo.value(), current_json_point_path_ex, current_json_key});
                    }
                }
                // if the json value is a json array
                else if (current_json_value.isArray()) {

                    // get the json array of the json value
                    auto current_json_array = current_json_value.toArray();

                    // iterate through the json array
                    for (auto ija = current_json_array.begin(), nja = current_json_array.end(); ija != nja; ++ija) {

                        // get the json point path of the current element
                        auto current_json_point_path_ex = current_json_point_path + "/" + QString::number(ija - current_json_array.begin());

                        auto current_json_key = ija - current_json_array.begin();

                        // push the current element to the stack
                        switch (ija->type()) {
                        case QJsonValue::Array:
                            stack.push({ija->toArray(), current_json_point_path_ex, current_json_key});
                            break;
                        case QJsonValue::Object:
                            stack.push({ija->toObject(), current_json_point_path_ex, current_json_key});
                            break;
                        case QJsonValue::Double:
                            // stack.push({ija->toDouble(), current_json_point_path_ex, current_json_key});
                            result.push_back(build_json_element_object(current_json_point_path_ex, ija->toDouble()));
                            break;
                        case QJsonValue::Bool:
                            // stack.push({ija->toBool(), current_json_point_path_ex, current_json_key});
                            result.push_back(build_json_element_object(current_json_point_path_ex, ija->toBool()));
                            break;
                        case QJsonValue::String:
                            // stack.push({ija->toString(), current_json_point_path_ex, current_json_key});
                            result.push_back(build_json_element_object(current_json_point_path_ex, ija->toString()));
                            break;
                        default:
                            break;
                        }

                    }

                }

            }
            // if the json value is a primitive type
            else {

                // push the current element to the result

                result.push_back(build_json_element_object(current_json_point_path, current_json_value));

            }
            
        } // end of while (!stack.isEmpty())

    }

//    for (auto ir = 0, nr = result.size(); ir < nr; ++ir) {
//        std::cout << "path: " << result.at(ir).toObject().keys().first().toStdString() << std::endl;
//    }

    return result;
    
}

QJsonObject GaeaObjectSerializor::deserialize_jsonpointers_to_jsonobject(const QJsonArray &ja)
{
    // use the input json array to reconstruct the json object
    // the input json array is the output of serialize_jsonobject_to_jsonpoints()
    // an example of input json array:
    // [
    //     {
    //         "path/to/element": <value>
    //     },
    //     {
    //         "path/to/element": <value>
    //     },
    //     ...
    // ]
    // the value of each element is the value of the element in the original QJsonObject
    // the value are primitive types, so we can use QJsonValue to store them


    // create a rapid json document
    rapidjson::Document d;

    // Assuming `d` is your rapidjson::Document
    rapidjson::Document::AllocatorType& allocator = d.GetAllocator();

    for (auto ija = 0, nja = ja.size(); ija < nja; ++ija) {

        auto elementObject = ja[ija].toObject();
        // get the path of the current element
        auto current_json_point_path_qstring = elementObject.keys().first();
        std::string current_json_point_path_std = current_json_point_path_qstring.toStdString();
        const char* current_json_point_path = current_json_point_path_std.c_str();
        auto current_json_pointer_value = elementObject[current_json_point_path_qstring];

//        std::cout << "applying: " << current_json_point_path_std << std::endl;

        // use the path to set the value of the current element to document directly
        switch (current_json_pointer_value.type()) {
            case QJsonValue::Null:
                rapidjson::Pointer(current_json_point_path).Set(d, rapidjson::Value(rapidjson::kNullType), d.GetAllocator());
                break;
            case QJsonValue::Bool:
                rapidjson::Pointer(current_json_point_path).Set(d, current_json_pointer_value.toBool(), d.GetAllocator());
                break;
            case QJsonValue::Type::Double:
                rapidjson::Pointer(current_json_point_path).Set(d, current_json_pointer_value.toDouble(), d.GetAllocator());
                break;
            case QJsonValue::Type::String:
                {
                    std::string str = current_json_pointer_value.toString().toStdString();
                    rapidjson::Value strVal;
                    strVal.SetString(str.c_str(), str.length(), allocator);
                    rapidjson::Pointer(current_json_point_path).Set(d, strVal, d.GetAllocator());
                }
                break;
            case QJsonValue::Type::Array:
                {
                    if (current_json_pointer_value.toArray().isEmpty())
                    {
                        rapidjson::Pointer(current_json_point_path).Set(d, rapidjson::Value(rapidjson::kArrayType), d.GetAllocator());
                    }
                }
                break;
            case QJsonValue::Type::Object:
                {
                    if (current_json_pointer_value.toObject().isEmpty())
                    {
                        rapidjson::Pointer(current_json_point_path).Set(d, rapidjson::Value(rapidjson::kObjectType), d.GetAllocator());
                    }
                }
                break;
            default:
                break;
        }

    }

    // dump the rapid json document to a string
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    d.Accept(writer);
    std::string json = buffer.GetString();

    // convert json string to qjsonobject
    auto string_to_json_object = [](QString string) {

        QJsonObject obj;
        QJsonDocument doc = QJsonDocument::fromJson(string.toUtf8());

        // check validity of the document
        if(!doc.isNull())
        {
            if(doc.isObject())
            {
                obj = doc.object();
            }
            else
            {
                return obj;
            }
        }
        else
        {
            return obj;
        }
        return obj;
    };

    return string_to_json_object(QString::fromStdString(json));

}
