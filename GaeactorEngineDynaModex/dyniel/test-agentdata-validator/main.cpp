#include <math.h>
#include <iostream>
#include <QString>
#include <QFile>
#include <QTextStream>

#include <rapidjson/document.h>
#include "rapidjson/schema.h"
#include "rapidjson/stringbuffer.h"

QString read_json_file(QString file_path) {
    QFile file(file_path);

    // open the file
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        std::cout << "Error: file not found" << std::endl;
        return "";
    }

    // read the file
    QTextStream in(&file);
    QString json = in.readAll();
    file.close();

    return json;
}

int main(int argc, char *argv[]) {

    // check if the input is valid
    if (argc != 2) {
        std::cout << "Error: invalid input. \ntest-agentdata-validator.exe <agentdata>.json is required." << std::endl;
        return 1;
    }

    // absorb the input from main.cpp
    QString input = argv[1];

    // convert the input to a agentdata.json file
    // read json file from 1st argument
    QString file_path = QString("./%1").arg(input);
    QString json = read_json_file(file_path);

    // rea json schema file from 2nd argument
    QString schema_path = QString("./agentdata-schema.json");
    QString schema = read_json_file(schema_path);

    // use rapidjson to load the schema and validate the json file
    rapidjson::Document d;
    rapidjson::Document s;
    d.Parse(json.toStdString().c_str());
    s.Parse(schema.toStdString().c_str());

    // check if the json file is valid
    if (d.IsObject() && s.IsObject()) {
        rapidjson::SchemaDocument sd(s);
        rapidjson::SchemaValidator validator(sd);
        if (d.Accept(validator)) {
            std::cout << "Valid JSON" << std::endl;
            return 0;
        } else {
            std::cout << "Invalid JSON" << std::endl;
            // Output diagnostic information
            rapidjson::StringBuffer sb;
            validator.GetInvalidSchemaPointer().StringifyUriFragment(sb);
            std::cout << "Invalid schema: " << sb.GetString() << std::endl;
            std::cout << "Invalid keyword: " << validator.GetInvalidSchemaKeyword() << std::endl;
            sb.Clear();
            validator.GetInvalidDocumentPointer().StringifyUriFragment(sb);
            std::cout << "Invalid document: " << sb.GetString() << std::endl;

            return 1;
        }
    } else {
        std::cout << "Invalid JSON" << std::endl;
        return 1;
    }

}
