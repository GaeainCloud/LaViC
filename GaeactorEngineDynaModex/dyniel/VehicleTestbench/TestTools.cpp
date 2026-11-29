#include "TestTools.h"
#include <QJsonDocument>
#include <QTextStream>
#include <QFile>
#include <QFileInfo>

TestTools::TestTools()
{

}

QJsonObject TestTools::read_json_file_object(const QString &path)
{
    auto read_json_file_by_file = [](QIODevice *file){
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
            //        AOS_KERNEL_LOG_ERROR(err);
            return QJsonDocument();
        }
        return document;
    };
    auto read_json_file_by_path = [&read_json_file_by_file](const QString& path) {
        QFile file(path);
        if (!QFileInfo(path).exists()) {
            QString err =
                QObject::tr("No such json file ")
                + "("+ path + ")";
            //        AOS_KERNEL_LOG_ERROR(err);
            return QJsonDocument();
        }
        if (!file.open(QIODevice::ReadOnly))
        {
            QString err =
                QObject::tr("Failed to open json file ")
                + "("+ path + ")";
            //        AOS_KERNEL_LOG_ERROR(err);
            return QJsonDocument();
        }
        QJsonDocument doc = read_json_file_by_file(&file);
        file.close();
        return doc;
    };

    QJsonDocument doc = read_json_file_by_path(path);
    if (!doc.isObject())
    {
        QString s;
        QTextStream ss(&s);
        ss << QObject::tr("The document is invalid json object.");
        //        AOS_KERNEL_LOG_ERROR(s);
        return QJsonObject();
    }
    return doc.object();
}

void TestTools::write_json_file_object(const QString &path, QJsonObject obj)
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
