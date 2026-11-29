#ifndef DYNIELEDITORUTILITIES_H
#define DYNIELEDITORUTILITIES_H

#include <QJsonObject>
#include <QJsonArray>

namespace dyne {


class DynielEditorUtilities
{
public:

    static bool is_json_object(QString subject);
    static bool is_json_array(QString subject);
    static bool is_json_file(const QString& path, QString& error);

    static QJsonObject read_json_file_object(const QString& path);
    static void write_json_file_object(const QString& path, QJsonObject obj);

    static QString json_object_to_string(QJsonObject qjo, bool compact = true);
    static QJsonObject string_to_json_object(QString string);
};



}


#endif // DYNIELEDITORUTILITIES_H
