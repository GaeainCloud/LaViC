#ifndef DYNIELCONFIGS_H
#define DYNIELCONFIGS_H

#include <QObject>
#include <QJsonObject>
#include <QJsonArray>
#include <QHash>


namespace dyn {

class DynielOneVarMapping;
class DynielConfigs : public QObject
{
    Q_OBJECT
public:
    explicit DynielConfigs(QObject *parent = nullptr);
    virtual ~DynielConfigs();
    /**
     * @brief decorateFingerprint
     * fingerprint is originally generate in the form of XXXXXXXXXXXX
     * `decorateFingerprint` will decorate the fingerprint to <alias>_XXXXXXXXXXXX
     * @param alias
     */
    void decorateFingerprint(const QString& alias);

    void from(const QJsonObject& jo);
    void to(QJsonObject& jo);

    void insertOneFromMapping(dyn::DynielOneVarMapping* mapping);
    void insertOneToMapping(dyn::DynielOneVarMapping* mapping);

    void removeOneFromMapping(const QString& mapSig);
    void removeOneToMapping(const QString& mapSig);

    dyn::DynielOneVarMapping* getOneFromMapping(const QString& mapSig);
    dyn::DynielOneVarMapping* getOneToMapping(const QString& mapSig);

    QStringList fromModelMapSigs() const;

    QStringList toModelMapSigs() const;

    QString modelName() const;
    void setModelName(const QString &newModelName);

    QString fingerprint() const;

    bool wellConfigured() const;
    void setWellConfigured(bool wellConfigured);

    QString voucher() const;
    void setVoucher(const QString &newVoucher);

    bool getDirectMode() const;
    void setDirectMode(bool newDirectMode);

private:

    QString modelName_;

    /**
     * @brief fingerprint_
     * the fingerprint to indicate the running settings of current dyniel
     */
    QString fingerprint_;

    /**
     * @brief voucher_
     * the voucher to indicate the running instance of current dyniel
     */
    QString voucher_;

    QStringList fromModelMapSigs_;
    QHash<QString, dyn::DynielOneVarMapping*> fromModelMaps_;
    QStringList toModelMapSigs_;
    QHash<QString, dyn::DynielOneVarMapping*> toModelMaps_;

    bool transientWellConfigured_ = false;

    /**
     * @brief transientDirectMode
     * true : use the config file in current directory
     * false: use the config file in DynielEnvironment directory
     */
    bool transientDirectMode = false;




};


}


#endif // DYNIELCONFIGS_H
