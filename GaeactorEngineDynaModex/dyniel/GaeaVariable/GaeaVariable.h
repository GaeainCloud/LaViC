#ifndef GaeaVariableSERIALIZOR_H
#define GaeaVariableSERIALIZOR_H

#include <QObject>
#include <QJsonObject>
#include <QJsonArray>
#include "gaeavariable_export_global.h"

enum GaeaVariableTypeEnum {

    GaeaVarTypeUnknwn = 0,   //
    GaeaVarTypeString = 10,  // String
    GaeaVarTypeDouble = 20,  // Double
    GaeaVarTypeIntger = 30,  // Integer
    GaeaVarTypeIntVec = 40,  // IntVector
    GaeaVarTypeDblVec = 50   // DoubleVector

};

class GaeaVariable_EXPORT GaeaVariableDef : public QObject
{
    Q_OBJECT
public:

    explicit GaeaVariableDef(QObject* parent);

    void from_json(const QJsonObject& variable);
    void to_json(QJsonObject& variable) const;

    void get_min_max_from_schema(double& min, double& max) const;

    QString varSignature;
    QString varKeyword;
    //    QString varType;
    GaeaVariableTypeEnum varType;
    QString varUnit;
    QString varLimits;
    QString varNameEn;
    QString varNoteEn;
    QString varNameI18n;
    QString varNoteI18n;
    QJsonObject varSchema;
    QJsonArray varDefault;

};

#endif // GaeaVariableSERIALIZOR_H
