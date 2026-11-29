#include "CognitiveClusterCommon.h"
#include <stdexcept>
#include <iostream>
#include <QJsonDocument>

namespace cgntv {

QString CognitiveClusterCommon::get_plugins_dir(const QString &plugin_category_name)
{
    return QString("./apps/DynaModex/%1/plugins").arg(plugin_category_name);
}

QString CognitiveClusterCommon::get_plugins_path(const QString &plugin_full_name)
{
    QString prefix = "";
    QString suffix = ".dll";
#if defined (Q_OS_WIN)
    suffix = ".dll";
#elif defined (Q_OS_MAC)
    prefix = "lib";
    suffix = ".dylib";
#elif defined (Q_OS_LINUX)
    prefix = "lib";
    suffix = ".so";
#else
#error "Current aos-kernel only runnable on Win/Mac/Linux systems."
#endif

    // e.g. cgntviff_xxxxx -> cgntviff
    // extract datalink from cgntviff_xxxxx

    QString str = plugin_full_name;
    QString extracted = "cognitivecluster";//str.left(str.indexOf("_"));
    
    return get_plugins_dir(extracted) + "/" + prefix + plugin_full_name + suffix;
}

QString CognitiveClusterCommon::get_plugin_type(const QString &plugin_full_name)
{
    // e.g. cgntviff_xxxxx -> cgntviff
    // extract datalink from cgntviff_xxxxx
    QString str = plugin_full_name;
    QString extracted = str.left(str.indexOf("_"));
    // e.g. return cgntviff
    return extracted;
}

QString CognitiveClusterCommon::get_plugin_json_path(const QString &plugin_full_name)
{
    QString str = plugin_full_name;
    QString extracted = "cognitivecluster";//str.left(str.indexOf("_"));
    return QString("%1/%2.json").arg(get_plugins_dir(extracted)).arg(plugin_full_name);
}

QString CognitiveClusterCommon::jsonobject_to_string(const QJsonObject &jo)
{
    QJsonDocument doc(jo);
    return doc.toJson(QJsonDocument::Compact);
}

QJsonObject CognitiveClusterCommon::string_to_jsonobject(const QString &str)
{
    QJsonDocument doc = QJsonDocument::fromJson(str.toUtf8());
    return doc.object();
}

QJsonObject CognitiveClusterCommon::read_json_file_object(const QString &path)
{
    auto read_json_file_from_device = [](QIODevice *file){
        QByteArray qba = file->readAll();
        QJsonParseError error;
        QJsonDocument document = QJsonDocument::fromJson(qba, &error);
        if (error.error != QJsonParseError::NoError)
        {
            int char_offset = error.offset;
            QByteArray qba_left = qba.left(char_offset);
            int row = qba_left.count("\n");
            int offset = char_offset - qba_left.lastIndexOf("\n");
            QString err =
                error.errorString()
                + "\n @row: " + QString::number(row) +
                + "\n @offset: " + QString::number(offset);
            CGNTVCLSTR_THROW_EXCEPTION_INFO(err)
        }
        return document;
    };
    auto read_json_file_from_path = [&read_json_file_from_device](const QString& path){
        QFile file(path);
        if (!QFileInfo(path).exists()) {
            QString err =
                QObject::tr("No such json file ")
                + "("+ path + ")";
            CGNTVCLSTR_THROW_EXCEPTION_INFO(err)
        }
        if (!file.open(QIODevice::ReadOnly))
        {
            QString err =
                QObject::tr("Failed to open json file ")
                + "("+ path + ")";
            CGNTVCLSTR_THROW_EXCEPTION_INFO(err)
        }
        QJsonDocument doc = read_json_file_from_device(&file);
        file.close();
        return doc;
    };
    QJsonDocument doc = read_json_file_from_path(path);
    if (!doc.isObject())
    {
        QString s;
        QTextStream ss(&s);
        ss << QObject::tr("The document is invalid json object.");
        CGNTVCLSTR_THROW_EXCEPTION_INFO(s)
    }
    return doc.object();
}

void CognitiveClusterCommon::write_json_file_object(const QString &path, QJsonObject obj)
{
    QJsonDocument doc;
    doc.setObject(obj);
    QFile file(path);
    if (file.open(QFile::WriteOnly))
    {
        file.write(doc.toJson());
        file.flush();
    }
}

void CognitiveClusterCommon::throw_message_error(const QString &errmsg)
{
    std::cerr << errmsg.toStdString() << std::endl;
}


}
