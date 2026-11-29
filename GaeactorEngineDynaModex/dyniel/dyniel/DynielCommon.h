#ifndef DYNIELCOMMON_H
#define DYNIELCOMMON_H

#include <QString>
#include <QCoreApplication>
#include <QFileInfo>
#include <QDir>
#include <QJsonObject>
#include <QJsonArray>
#include <random>

namespace dyn {

class DynielCommon
{
public:

    static QString getEnvRootPath();

    /**
     * @brief getConfigFilePath
     * use config signature to build the config file path
     * config file path = env-root-path/dynielbase/configs/DYNIEL_<configSignature>.dyniel.json
     * @param configSignature
     * @return
     */
    static QString getConfigFilePath(const QString& configSignature, bool directMode);
    static QString getModelPath(const QString& configSignature, const QString& modelName, bool directMode);

    static quint32 generateRandomPositiveInteger();
    static QString generateSignatureSize7();
    static QString generateSignatureSize12();

    static QJsonObject readJsonObject(const QString& jsonFilePath, QString& error);
    static QJsonArray readJsonArray(const QString& jsonFilePath, QString& error);
    static QJsonDocument readJsonDocument(const QString& jsonFilePath, QString& error);

private:

    static QString _generateSignature(quint16 sigSize);

private:

    const QString environment_anchor_file = "general-K6LNwmSZHlh7.anchor.txt";
    static std::default_random_engine rd_generator_;

};


}


#endif // DYNIELCOMMON_H
