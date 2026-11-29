#include "CommClusterCommon.h"
#include <stdexcept>
#include <iostream>
#include <QJsonDocument>

namespace cmmstk {

void CommClusterCommon::bytearray2intbits(const QByteArray &ba, std::vector<int> &intbits)
{
    // 1 byte = 8 bits
    // each bit use an integer to represent

    intbits.resize(ba.size() * 8);
    for (int i = 0; i < ba.size(); i++)
    {
        for (int j = 0; j < 8; j++)
        {
            intbits[i * 8 + j] = (ba[i] >> j) & 0x01;
        }
    }

}

void CommClusterCommon::intbits2bytearray(const std::vector<int> &intbits, QByteArray &ba)
{
    // recover the byte array from the integer bits
    // 1 byte = 8 bits
    // each bit use an integer to represent

    ba.resize(intbits.size() / 8);
    for (int i = 0; i < ba.size(); i++)
    {
        ba[i] = 0;
        for (int j = 0; j < 8; j++)
        {
            ba[i] = ba[i] | (intbits[i * 8 + j] << j);
        }
    }
}

double CommClusterCommon::canonical_snr_correction(const double &snr)
{
    if (snr < 30.0)
    {
        return snr;
    }
    // use mt19937 to generate random number
    // the correction is a random number between 20~30

    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(2000, 3000);
    return dis(gen) / 100.0;
}

void CommClusterCommon::intbits_copy(const std::vector<int> &from_int_bits, std::vector<int> &to_int_bits)
{
    // use the target bit size as reference
    auto tgt_size = to_int_bits.size();
    if (from_int_bits.size() < tgt_size)
    {
        // if the source bit size is smaller than the target bit size
        // copy the source bit size and keep the target bit size unchanged
        std::copy(from_int_bits.begin(), from_int_bits.end(), to_int_bits.begin());
        // make the rest of the target bit size to be 0
        std::fill(to_int_bits.begin() + from_int_bits.size(), to_int_bits.end(), 0);
    } else {
        // if the source bit size is larger than the target bit size
        // copy the target bit size and keep the target bit size unchanged
        std::copy(from_int_bits.begin(), from_int_bits.begin() + tgt_size, to_int_bits.begin());
    }
}

void CommClusterCommon::floatbits_copy(const std::vector<float> &from_float_bits, std::vector<float> &to_float_bits)
{
    // use the target bit size as reference
    auto tgt_size = to_float_bits.size();
    if (from_float_bits.size() < tgt_size)
    {
        // if the source bit size is smaller than the target bit size
        // copy the source bit size and keep the target bit size unchanged
        std::copy(from_float_bits.begin(), from_float_bits.end(), to_float_bits.begin());
        // make the rest of the target bit size to be 0
        std::fill(to_float_bits.begin() + from_float_bits.size(), to_float_bits.end(), 0.0);
    } else {
        // if the source bit size is larger than the target bit size
        // copy the target bit size and keep the target bit size unchanged
        std::copy(from_float_bits.begin(), from_float_bits.begin()+ tgt_size, to_float_bits.begin());
    }
}

double CommClusterCommon::sum_snrs(const std::vector<double> &snrs)
{
    // reference noise power
    auto pN = 1.0;
    auto pS0 = 0.0;
    for (auto snr : snrs)
    {
        // sum the snr
        auto pS = pN * std::pow(10.0, snr / 10.0);
        pS0 += pS;
    }
    // calculate the total snr
    auto snr0 = 10.0 * std::log10(pS0 / pN);
    auto snr0ret = snr0;
//    if (fabs(snr0) < 30.0)
//    {
//        snr0ret = snr0;
//    }
//    else
//    {
//        // use mt19937 to generate random number
//        // the correction is a random number between 20~30

//        static std::random_device rd;
//        static std::mt19937 gen(rd());
//        std::uniform_int_distribution<> dis(2000, 3000);
//        snr0ret =  dis(gen) / 100.0;
//    }
    return snr0ret;
}

double CommClusterCommon::sum_sinrs(const std::vector<double> &sinrs)
{
    return sum_snrs(sinrs);
}

void CommClusterCommon::resize_intbits_if_not_equal_size(const std::size_t &n, std::vector<int> &ref_bits)
{
    if (ref_bits.size() != n) {
        ref_bits.resize(n);
    }
}

void CommClusterCommon::resize_floatbits_if_not_equal_size(const std::size_t &n, std::vector<float> &ref_bits)
{
    if (ref_bits.size() != n) {
        ref_bits.resize(n);
    }
}

QString CommClusterCommon::get_plugins_dir(const QString &plugin_category_name)
{
    return QString("./apps/DynaModex/%1/plugins").arg(plugin_category_name);
}

QString CommClusterCommon::get_plugins_path(const QString &plugin_full_name)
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

    // e.g. cmmstk1dlk_xxxxx -> cmmstk1dlk
    // extract datalink from cmmstk1dlk_xxxxx

    QString str = plugin_full_name;
    QString extracted = "commcluster";//str.left(str.indexOf("_"));
    
    return get_plugins_dir(extracted) + "/" + prefix + plugin_full_name + suffix;
}

QString CommClusterCommon::get_plugins_json_path(const QString &plugin_full_name)
{
    QString prefix = "";
    QString suffix = ".json";
    // e.g. cmmstk1dlk_xxxxx -> cmmstk1dlk
    // extract datalink from cmmstk1dlk_xxxxx

    QString str = plugin_full_name;
    QString extracted = "commcluster";//str.left(str.indexOf("_"));

    return get_plugins_dir(extracted) + "/" + prefix + plugin_full_name + suffix;
}

QString CommClusterCommon::get_plugin_type(const QString &plugin_full_name)
{
    // e.g. cmmstk1dlk_xxxxx -> cmmstk1dlk
    // extract datalink from cmmstk1dlk_xxxxx
    QString str = plugin_full_name;
    QString extracted = str.left(str.indexOf("_"));
    // e.g. return cmmstk1dlk
    return extracted;
}

QJsonObject CommClusterCommon::read_json_file_object(const QString &path)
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
            CMMCLSTR_THROW_EXCEPTION_INFO(err)
        }
        return document;
    };
    auto read_json_file_from_path = [&read_json_file_from_device](const QString& path){
        QFile file(path);
        if (!QFileInfo(path).exists()) {
            QString err =
                QObject::tr("No such json file ")
                + "("+ path + ")";
            CMMCLSTR_THROW_EXCEPTION_INFO(err)
        }
        if (!file.open(QIODevice::ReadOnly))
        {
            QString err =
                QObject::tr("Failed to open json file ")
                + "("+ path + ")";
            CMMCLSTR_THROW_EXCEPTION_INFO(err)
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
        CMMCLSTR_THROW_EXCEPTION_INFO(s)
    }
    return doc.object();
}

void CommClusterCommon::write_json_file_object(const QString &path, QJsonObject obj)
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

QString CommClusterCommon::jsonobject_to_string(const QJsonObject &jo)
{
    QJsonDocument doc(jo);
    return doc.toJson(QJsonDocument::Compact);
}

QJsonObject CommClusterCommon::string_to_jsonobject(const QString &str)
{
    QJsonDocument doc = QJsonDocument::fromJson(str.toUtf8());
    return doc.object();
}

void CommClusterCommon::throw_message_error(const QString &errmsg)
{
    std::cerr << errmsg.toStdString() << std::endl;
}


}
