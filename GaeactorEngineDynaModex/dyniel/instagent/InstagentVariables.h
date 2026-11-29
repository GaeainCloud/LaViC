#ifndef INSTAGENTVARIABLES_H
#define INSTAGENTVARIABLES_H

#include <QObject>
#include <QJsonObject>
#include <QJsonArray>
#include <QHash>
#include "InstagentVariableGlobals.h"
#include "instagent_export_globals.h"

namespace iagnt {

class Instagent;
class I18nLabel;
class INSTAGENT_EXPORT InstagentOneVariableDef : public QObject {
    Q_OBJECT
public:
    explicit InstagentOneVariableDef(QObject *parent = nullptr);
    virtual ~InstagentOneVariableDef();
    void from_json(const QJsonObject& jo);
    void to_json(QJsonObject& jo);

    QString varSig() const;

    QString varKeyword() const;
    void setVarKeyword(const QString &newVarKeyword);

    QString varName() const;
    void setVarName(const QString &newVarName);

    QString varNameI18n() const;
    void setVarNameI18n(const QString &newVarNameI18n);

    AgentVardefType varType() const;
    void setVarType(const AgentVardefType &newVarType);

    QString stdCode() const;
    void setStdCode(const QString &newStdCode);

    QString varDefault() const;
    void setVarDefault(const QString &newVarDefault);

    QJsonArray& varDefaultRawRef();

    QString varSchema() const;
    void setVarSchema(const QString &newVarSchema);

    int32_t access() const;
    void setAccess(const int32_t& newAccess);

    QString decorator() const;
    void setDecorator(const QString &newDecorator);

    QJsonObject decoratorSettings() const;
    void setDecoratorSettings(const QJsonObject &newDecoratorSettings);

private:

    void _load_variant(const QJsonObject& jo);
    void _save_variant(QJsonObject& jo);

private:

    QString varSig_;
    QString varKeyword_;
    QString varName_;
    QString varNameI18n_;
    AgentVardefType varType_;
    QString stdCode_;
    QString varSchema_;
    I18nLabel* i18Label_ = nullptr;

    /**
     * @brief varDefault_
     * 原始数据存储使用JSONArray
     *
     * [3.14]        Number
     * [3]           Integer
     * ["foo"]       String
     * ["1e3f8d779"] Bytes
     * [103.123, 30.123, 0,0] Position (X/Y/Z)
     * [103.123, 30.123, 0,0, 0] Location (Lon/Lat/Hgt/Ref)
     * [{103.123, 30.123, 0,0, 0},{103.456, 30.456, 0,0,0}] Waypoints
     */
    QJsonArray varDefault_;

    /**
     * @brief decorator_
     */
    QString decorator_ = "";
    int32_t m_access = 0;

    QJsonObject decoratorSettings_;

};




class INSTAGENT_EXPORT InstagentVariableDefs : public QObject
{
    Q_OBJECT
public:
    explicit InstagentVariableDefs(QObject *parent = nullptr);
    virtual ~InstagentVariableDefs();
    void from_json(const QJsonObject& jo);
    void to_json(QJsonObject& jo);

    void clear_resource();

    /**
     * @brief examplify
     * 收集所有的默认值，按照varnames的顺序构造JSON
     * @return
     */
    QJsonObject examplify();

    bool has_vardef(const QString& varname);
    bool insert_vardef(InstagentOneVariableDef* vardef);
    bool remove_vardef(const QString& varname);
    QStringList varkeywords() const;
    InstagentOneVariableDef* vardef_or_null(const QString& varname);

private:

    /**
     * @brief varkeywords_
     * use  keywords to keep the order
     */
    QStringList varkeywords_;

    /**
     * @brief vardefs_
     * variable keyword -> variable definition
     */
    QHash<QString, InstagentOneVariableDef*> vardefs_;

};

}


#endif // INSTAGENTVARIABLES_H
