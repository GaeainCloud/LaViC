#include "DynielCommon.h"
#include "DynielGlobals.h"

#include <QJsonParseError>

std::default_random_engine dyn::DynielCommon::rd_generator_(
        std::
        chrono::
        duration_cast<std::
        chrono::
        nanoseconds>(std::
                     chrono::
                     system_clock::
                     now().time_since_epoch()).count());


QString dyn::DynielCommon::getEnvRootPath()
{
    const DynielCommon tmp;
    QString root_dir = qApp->applicationDirPath();
    auto build_anchor_file_path = [&tmp](const QString& root_dir){
        auto anchor_file_path = QString("%1/DynielEnvironment/%2").arg(root_dir).arg(tmp.environment_anchor_file);
        return anchor_file_path;
    };

    auto env_dir = QString("%1/DynielEnvironment").arg(root_dir);

    // might start application in e.g.: bin/win64/debug folder
    if (env_dir.trimmed().isEmpty() || !QDir(env_dir).exists()) {
        return dyn::EmptyStr;
    }

    if (QFileInfo(build_anchor_file_path(root_dir)).exists()) {
        return QDir::fromNativeSeparators(env_dir);
    } else {
        QString checkdir = root_dir;
        auto dcheckdir = QDir(checkdir);
        while(dcheckdir.cdUp()) {
            auto dir_current = dcheckdir.path();
            if (QFileInfo(build_anchor_file_path(dir_current)).exists()) {
                return QDir::fromNativeSeparators(dir_current);
            }
        }
    }
    return dyn::EmptyStr;
}

QString dyn::DynielCommon::getConfigFilePath(const QString &configSignature, bool directMode)
{
    if (directMode) {
        // env-root-path/dynielbase/configs/<configSignature>.dyniel.json
        return QString("./%1.dyniel.json").arg(configSignature);
    } else {
        // env-root-path/dynielbase/configs/<configSignature>.dyniel.json
        return QString("%1/dynielbase/configs/%2.dyniel.json")
                .arg(getEnvRootPath())
                .arg(configSignature);
    }
}

QString dyn::DynielCommon::getModelPath(const QString &configSignature, const QString &modelName, bool directMode)
{
#if defined(_WIN64)
    QString suffix = ".dll";
#elif defined(_WIN32)
    QString suffix = ".dll";
#elif defined(__APPLE__)
    QString suffix = ".dylib";
#else
    QString suffix = ".so";
#endif

    if (directMode) {
        // ./<modelName><suffix>
        return QString("./%1%2")
                .arg(modelName)
                .arg(suffix);
    } else {
        // env-root-path/dynielbase/configs/<configSignature>/<modelName><suffix>
        return QString("%1/dynielbase/configs/%2/%3%4")
                .arg(getEnvRootPath())
                .arg(configSignature)
                .arg(modelName)
                .arg(suffix);
    }
}

quint32 dyn::DynielCommon::generateRandomPositiveInteger()
{
    std::uniform_int_distribution<quint32> u(0, UINT32_MAX);
    return u(rd_generator_);
}

QString dyn::DynielCommon::_generateSignature(quint16 sigSize)
{
    const static QString chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz1234567890";
    std::uniform_int_distribution<quint16> u(0, chars.size() - 1);
    QString result;
    for(int i=0; i < sigSize; ++i)
    {
        auto index =  u(rd_generator_);
        QChar nextChar = chars.at(index);
        result.append(nextChar);
    }
    return result;


}

QString dyn::DynielCommon::generateSignatureSize7()
{
    return _generateSignature(dyn::shortSignatureSize);
}

QString dyn::DynielCommon::generateSignatureSize12()
{
    return _generateSignature(dyn::longSignatureSize);
}

QJsonObject dyn::DynielCommon::readJsonObject(const QString &jsonFilePath, QString& error)
{
    auto doc = readJsonDocument(jsonFilePath, error);
    if (!error.isEmpty()) {
        return QJsonObject();
    } else if (!doc.isObject()) {
        error = "JSON Document is not a json object.";
        return QJsonObject();
    } else {
        error = dyn::EmptyStr;
        return doc.object();
    }
}

QJsonArray dyn::DynielCommon::readJsonArray(const QString &jsonFilePath, QString& error)
{
    auto doc = readJsonDocument(jsonFilePath, error);
    if (!error.isEmpty()) {
        return QJsonArray();
    } else if (!doc.isArray()) {
        error = "JSON Document is not a json array.";
        return QJsonArray();
    } else {
        error = dyn::EmptyStr;
        return doc.array();
    }
}

QJsonDocument dyn::DynielCommon::readJsonDocument(const QString &jsonFilePath, QString& error)
{
    auto read_json_file = [](QIODevice* file, QString& e){
        QByteArray qba = file->readAll();
            QJsonParseError error;
            QJsonDocument document = QJsonDocument::fromJson(qba, &error);
            if (error.error != QJsonParseError::NoError)
            {
                int char_offset = error.offset;
                QByteArray qba_left = qba.left(char_offset);
                int row = qba_left.count("\n");
                int offset = char_offset - qba_left.lastIndexOf("\n");
                e =
                        error.errorString()
                        + "\n @row: " + QString::number(row) +
                        + "\n @offset: " + QString::number(offset);
                return QJsonDocument();
            }
            return document;
    };
    QFile file(jsonFilePath);
    if (!QFileInfo(jsonFilePath).exists()) {
        error = "JSON Document not found.";
        return QJsonDocument();
    }
    if (!file.open(QIODevice::ReadOnly)) {
        error = "JSON Document failed to open.";
        return QJsonDocument();
    }
    QString err;
    auto doc = read_json_file(&file, err);
    file.close();

    if (!err.isEmpty()) {
        error = err;
        return QJsonDocument();
    }
    return doc;

}

