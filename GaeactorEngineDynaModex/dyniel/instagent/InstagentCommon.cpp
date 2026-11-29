#include "InstagentCommon.h"
#include <QJsonDocument>
#include <QDir>
#include <stdexcept>
#include <iostream>
#include "GengineCommon.h"

std::default_random_engine iagnt::InstagentCommon::rd_generator_(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch()).count());
int iagnt::InstagentCommon::SIGNATURE_WIDTH = 10;

void iagnt::InstagentCommon::throw_message_error(const QString &errmsg)
{
    std::cerr << errmsg.toStdString() << std::endl;
}

QStringList iagnt::InstagentCommon::json_array_to_stringlist(const QJsonArray &ja)
{
    QStringList list;
    for (int ija = 0, nja = ja.size(); ija < nja; ++ija) {
        QString ba = ja[ija].toString();
        list.append(ba);
    }
    return list;
}

QJsonArray iagnt::InstagentCommon::stringlist_to_json_array(const QStringList &sl)
{
    QJsonArray ja;
    for (int i = 0, n = sl.size(); i < n; ++i) {
        ja.append(sl[i]);
    }
    return ja;
}

QString iagnt::InstagentCommon::json_array_to_string(const QJsonArray &qja, bool compact)
{
    QJsonDocument doc(qja);
    if (compact) {
        return QString(doc.toJson(QJsonDocument::Compact));
    } else {
        return QString(doc.toJson(QJsonDocument::Indented));
    }
}

QJsonArray iagnt::InstagentCommon::string_to_json_array(const QString &string)
{
    QJsonArray array;
    QJsonDocument doc = QJsonDocument::fromJson(string.toUtf8());

    // check validity of the document
    if(!doc.isNull())
    {
        if(doc.isArray())
        {
            array = doc.array();
        }
        else
        {
            return array;
        }
    }
    else
    {
        return array;
    }
    return array;
}

QByteArray iagnt::InstagentCommon::uint64_to_id_bytearray(uint64_t id)
{
    const quint32 nbits = 16;
    QByteArray by(nbits, 'f');
    memcpy(by.data(), &id, sizeof(id));
    return by;
}

uint64_t iagnt::InstagentCommon::id_bytearray_to_uint64(const QByteArray &by)
{
    quint64 result = 0;
    memcpy(&result, by.data(), by.size());
    return result;
}

QString iagnt::InstagentCommon::uint64_to_id_qstring(uint64_t id)
{
    const auto ba = uint64_to_id_bytearray(id);
    return QString(ba.toHex());
}

uint64_t iagnt::InstagentCommon::id_qstring_to_uint64(const QString &qs)
{
    const auto idba = QByteArray::fromHex(qs.toUtf8());
    const auto id = iagnt::InstagentCommon::id_bytearray_to_uint64(idba);
    return id;
}

QByteArray iagnt::InstagentCommon::generate_random_64bit_id()
{
    return gng::GengineCommon::generate_random_64bit_id();
}

quint64 iagnt::InstagentCommon::generate_random_positive_uint64()
{
    return gng::GengineCommon::generate_random_positive_uint64();
}

QString iagnt::InstagentCommon::generate_random_string()
{
    auto generate_random_string_core = [](const int length,
                                          const QString& possibleCharacters) {
        QString randomString;
        for(int i=0; i<length; ++i)
        {
            auto random = generate_random_positive_uint64();
            auto index =  random % possibleCharacters.length();
            QChar nextChar = possibleCharacters.at(index);
            randomString.append(nextChar);
        }
        return randomString;
    };

    const QString possibleCharacters("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789");

    return generate_random_string_core(SIGNATURE_WIDTH, possibleCharacters);

}

QString iagnt::InstagentCommon::get_home_dir()
{
    // extract root dir
    auto homedir = QDir::homePath();
    return homedir;
}

quint64 iagnt::InstagentCommon::extract_key_number(const QString &key)
{
    // skip numbers in key prefix if necessary
    // use regular expression to extract the number after underscore _
    // given k3y_1234567890 to return 1234567890

    QRegularExpression re(R"(^[a-zA-Z0-9]+_([0-9]+)$)");
    QRegularExpressionMatch match = re.match(key);
    if (match.hasMatch()) {
        QString number = match.captured(1);
        return number.toULongLong();
    } else {
        return 0;
    }

    // auto extract_key_number_core = [](const QString& key) {
    //     QString number;
    //     for (int i = 0, n = key.size(); i < n; ++i) {
    //         if (key[i].isDigit()) {
    //             number.append(key[i]);
    //         }
    //     }
    //     return number;
    // };

    // auto number = extract_key_number_core(key);
    // return number.toULongLong();
}

QString iagnt::InstagentCommon::get_plugins_dir(const QString &plugin_category_name)
{
//    auto root = qApp->applicationDirPath();
//    return QString("%1/apps/DynaModex/%2/plugins").arg(root).arg(plugin_category_name);
    return QString("./apps/DynaModex/%1/plugins").arg(plugin_category_name);
}

QString iagnt::InstagentCommon::get_plugins_path(const QString &plugin_full_name)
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

    // e.g. iagnt_dynamics_xxxxx -> dynamics
    // e.g. iagnt_rscheduler_xxxxx -> rscheduler
    // e.g. iagnt_vardecorator_xxxxx -> vardecorator
    // e.g. iagnt_pathplanner_xxxxx -> pathplanner

    QString str = plugin_full_name;
    int start = str.indexOf("_") + 1; // Find the position of the first underscore
    int end = str.indexOf("_", start); // Find the position of the next underscore after "start"
    QString extracted = str.mid(start, end - start); // Extract the substring between the two underscores

    return get_plugins_dir(extracted) + "/" + prefix + plugin_full_name + suffix;
}

QString iagnt::InstagentCommon::get_dynamics_plugins_dir()
{
    return get_plugins_dir("dynamics");
}

QString iagnt::InstagentCommon::get_dynamics_plugin_path(const QString &plugin_full_name)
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
    return get_dynamics_plugins_dir() + "/" + prefix + plugin_full_name + suffix;
}

QString iagnt::InstagentCommon::get_dynamics_plugin_json_path(const QString &plugin_full_name)
{
    return QString("%1/%2.json").arg(get_dynamics_plugins_dir()).arg(plugin_full_name);
}

QString iagnt::InstagentCommon::get_rscheduler_plugins_dir()
{
    return QString("%1/%2").arg("./apps/DynaModex/rscheduler").arg("plugins");
}

QString iagnt::InstagentCommon::get_rscheduler_plugin_path(const QString &plugin_full_name)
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
    return get_rscheduler_plugins_dir() + "/" + prefix + plugin_full_name + suffix;
}

QString iagnt::InstagentCommon::get_rscheduler_plugin_json_path(const QString &plugin_full_name)
{
    return QString("%1/%2.json").arg(get_rscheduler_plugins_dir()).arg(plugin_full_name);
}

QString iagnt::InstagentCommon::get_vardecorator_plugins_dir()
{
    return QString("%1/%2").arg("./apps/DynaModex/vardecorator").arg("plugins");
}

QString iagnt::InstagentCommon::get_vardecorator_plugin_path(const QString &plugin_full_name)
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
    return get_vardecorator_plugins_dir() + "/" + prefix + plugin_full_name + suffix;
}

QString iagnt::InstagentCommon::get_vardecorator_plugin_json_path(const QString &plugin_full_name)
{
    return QString("%1/%2.json").arg(get_vardecorator_plugins_dir()).arg(plugin_full_name);
}

QJsonObject iagnt::InstagentCommon::read_json_file_object(const QString &path)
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
            THROW_EXCEPTION_INFO(err)
        }
        return document;
    };
    auto read_json_file_from_path = [&read_json_file_from_device](const QString& path){
        QFile file(path);
        if (!QFileInfo(path).exists()) {
            QString err =
                QObject::tr("No such json file ")
                + "("+ path + ")";
            THROW_EXCEPTION_INFO(err)
        }
        if (!file.open(QIODevice::ReadOnly))
        {
            QString err =
                QObject::tr("Failed to open json file ")
                + "("+ path + ")";
            THROW_EXCEPTION_INFO(err)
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
        THROW_EXCEPTION_INFO(s)
    }
    return doc.object();
}

void iagnt::InstagentCommon::write_json_file_object(const QString &path, QJsonObject obj)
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

QString iagnt::InstagentCommon::json_object_to_string(QJsonObject qjo, bool compact)
{
    QJsonDocument doc(qjo);
    if (compact) {
        return QString(doc.toJson(QJsonDocument::Compact));
    } else {
        return QString(doc.toJson(QJsonDocument::Indented));
    }
}

QJsonObject iagnt::InstagentCommon::string_to_json_object(QString string)
{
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
}

bool iagnt::InstagentCommon::is_json_object(QString subject)
{
    QJsonDocument doc = QJsonDocument::fromJson(subject.toUtf8());
    return doc.isObject();
}

bool iagnt::InstagentCommon::is_json_array(QString subject)
{
    QJsonDocument doc = QJsonDocument::fromJson(subject.toUtf8());
    return doc.isArray();
}

bool iagnt::InstagentCommon::is_json_file(const QString &path, QString &error)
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



QString iagnt::InstagentCommon::get_dynamodex_assets_root_dir()
{
    // extract root dir
    QString root_dir = "./";
    auto dynamodex_root_dir = root_dir + "/DynaModexAssets";

    // check file DynaModexAssets/dynamodex_root_anchor_a580999553368079 exists
    auto anchor_file = dynamodex_root_dir + "/dynamodex_root_anchor_a580999553368079";
    if (!QFile::exists(anchor_file)) {
        // throw exception
        throw std::runtime_error("DynaModexAssets/dynamodex_root_anchor_a580999553368079 does not exist");
    }
    
    return dynamodex_root_dir;
}
