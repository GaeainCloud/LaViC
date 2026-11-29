#ifndef TESTTOOLS_H
#define TESTTOOLS_H


#include <QJsonObject>
#include <QJsonArray>

class TestTools
{
public:
    TestTools();

    static QJsonObject read_json_file_object(const QString& path);
    static void write_json_file_object(const QString& path, QJsonObject obj);
};

#endif // TESTTOOLS_H
