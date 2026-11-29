#include "PropagatorCommon.h"
#include <stdexcept>
#include <iostream>
#include <QJsonDocument>
#include <armadillo>

namespace ppgt {

QString PropagatorCommon::get_plugins_absolute_dir()
{
    return QString("%1/apps/DynaModex/propagator/plugins").arg(QCoreApplication::applicationDirPath());
}

QString PropagatorCommon::get_plugins_dir(const QString &plugin_category_name)
{
    return QString("./apps/DynaModex/%1/plugins").arg(plugin_category_name);
}

QString PropagatorCommon::get_plugins_path(const QString &plugin_full_name)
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

    // e.g. propagator_xxxxx -> propagator
    // extract propagator from propagator_xxxxx

    QString str = plugin_full_name;
    QString extracted = str.left(str.indexOf("_"));
    
    return get_plugins_dir(extracted) + "/" + prefix + plugin_full_name + suffix;
}

QString PropagatorCommon::get_propagator_json_path(const QString &plugin_full_name)
{
    QString str = plugin_full_name;
    QString extracted = str.left(str.indexOf("_"));
    return QString("%1/%2.json").arg(get_plugins_dir(extracted)).arg(plugin_full_name);
}

QJsonObject PropagatorCommon::read_json_file_object(const QString &path)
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
            PROPAGATOR_THROW_EXCEPTION_INFO(err)
        }
        return document;
    };
    auto read_json_file_from_path = [&read_json_file_from_device](const QString& path){
        QFile file(path);
        if (!QFileInfo(path).exists()) {
            QString err =
                QObject::tr("No such json file ")
                + "("+ path + ")";
            PROPAGATOR_THROW_EXCEPTION_INFO(err)
        }
        if (!file.open(QIODevice::ReadOnly))
        {
            QString err =
                QObject::tr("Failed to open json file ")
                + "("+ path + ")";
            PROPAGATOR_THROW_EXCEPTION_INFO(err)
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
        PROPAGATOR_THROW_EXCEPTION_INFO(s)
    }
    return doc.object();
}

void PropagatorCommon::write_json_file_object(const QString &path, QJsonObject obj)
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

double PropagatorCommon::compute_bigcircle_distance(double lon1, double lat1, double lon2, double lat2)
{
    // longitude and latitude are in degrees, convert them to radians
    lon1 = lon1 * arma::datum::pi / 180.0;
    lon2 = lon2 * arma::datum::pi / 180.0;
    lat1 = lat1 * arma::datum::pi / 180.0;
    lat2 = lat2 * arma::datum::pi / 180.0;

    // haversine formula
    double dlon = lon2 - lon1;
    double dlat = lat2 - lat1;
    double a = std::pow(std::sin(dlat / 2.0), 2.0) + std::cos(lat1) * std::cos(lat2) * std::pow(std::sin(dlon / 2.0), 2.0);
    double c = 2.0 * std::atan2(std::sqrt(a), std::sqrt(1.0 - a));
    return 6371.0 * c;
}

void PropagatorCommon::throw_message_error(const QString &errmsg)
{
    std::cerr << errmsg.toStdString() << std::endl;
}


}
