#ifndef DYNIELONEVARMAPPING_H
#define DYNIELONEVARMAPPING_H

#include <QObject>
#include <QJsonObject>
#include <QJsonArray>

#include "DynielGlobals.h"

namespace dyn {

class DynielOneVarMapping : public QObject
{
    Q_OBJECT
public:
    explicit DynielOneVarMapping(QObject *parent = nullptr);

    void from(const QJsonObject& jo);
    void to(QJsonObject& jo);

    QString mapSig() const;

    IndexType mapTyp() const;
    void setMapTyp(IndexType newMapTyp);

    qint32 mapIdx() const;
    void setMapIdx(qint32 newMapIdx);

private:

    QString     mapSig_    = dyn::EmptyStr;
    IndexType   mapTyp_    = dyn::IndexType::Unknown;
    qint32      mapIdx_    = dyn::varIndexDefault;
};

}



#endif // DYNIELONEVARMAPPING_H
