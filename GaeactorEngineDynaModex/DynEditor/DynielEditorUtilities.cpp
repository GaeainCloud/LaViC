#include "DynielEditorUtilities.h"
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <stdexcept>
#include <QTextStream>

bool dyne::DynielEditorUtilities::is_json_object(QString subject)
{
    QJsonDocument doc = QJsonDocument::fromJson(subject.toUtf8());
    return doc.isObject();
}

bool dyne::DynielEditorUtilities::is_json_array(QString subject)
{
    QJsonDocument doc = QJsonDocument::fromJson(subject.toUtf8());
    return doc.isArray();
}

bool dyne::DynielEditorUtilities::is_json_file(const QString &path, QString &error)
{
    QFile file(path);
    if (!QFileInfo(path).exists()) {
        error =
            QObject::tr("No such json file ")
            + "("+ path + ")";
        return false;
    }
    if (!file.open(QIODevice::ReadOnly))
    {
        error =
            QObject::tr("Failed to open json file ")
            + "("+ path + ")";
        return false;
    }
    QByteArray qba = file.readAll();
    QJsonParseError e;
    QJsonDocument document = QJsonDocument::fromJson(qba, &e);
    if (e.error != QJsonParseError::NoError)
    {
        int char_offset = e.offset;
        QByteArray qba_left = qba.left(char_offset);
        int row = qba_left.count("\n");
        int offset = char_offset - qba_left.lastIndexOf("\n");
        error =
            e.errorString()
            + "\n @row: " + QString::number(row) +
            + "\n @offset: " + QString::number(offset);
        return false;
    }
    return true;
}

QJsonObject dyne::DynielEditorUtilities::read_json_file_object(const QString &path)
{

    auto read_json_file_device = [](QIODevice *file)
    {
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
            throw std::runtime_error(err.toStdString());
        }
        return document;
    };

    auto read_json_file = [&read_json_file_device](const QString &path)
    {
        QFile file(path);
        if (!QFileInfo(path).exists()) {
            QString err =
                QObject::tr("No such json file ")
                + "("+ path + ")";
            //        AOS_KERNEL_LOG_ERROR(err);
            throw std::runtime_error(err.toStdString());
        }
        if (!file.open(QIODevice::ReadOnly))
        {
            QString err =
                QObject::tr("Failed to open json file ")
                + "("+ path + ")";
            //        AOS_KERNEL_LOG_ERROR(err);
            throw std::runtime_error(err.toStdString());
        }
        QJsonDocument doc = read_json_file_device(&file);
        file.close();
        return doc;
    };

    QJsonDocument doc = read_json_file(path);
    if (!doc.isObject())
    {
        QString s;
        QTextStream ss(&s);
        ss << QObject::tr("The document is invalid json object.");
        //        AOS_KERNEL_LOG_ERROR(s);
        throw std::runtime_error(s.toStdString());
    }
    return doc.object();
}

void dyne::DynielEditorUtilities::write_json_file_object(const QString &path, QJsonObject obj)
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

QString dyne::DynielEditorUtilities::json_object_to_string(QJsonObject qjo, bool compact)
{
    QJsonDocument doc(qjo);
    if (compact) {
        return QString(doc.toJson(QJsonDocument::Compact));
    } else {
        return QString(doc.toJson(QJsonDocument::Indented));
    }
}

QJsonObject dyne::DynielEditorUtilities::string_to_json_object(QString in)
{
    QJsonObject obj;
    QJsonDocument doc = QJsonDocument::fromJson(in.toUtf8());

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
}
