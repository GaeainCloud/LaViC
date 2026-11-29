#ifndef TimeSpaceMark_H
#define TimeSpaceMark_H

#include "instagent_export_globals.h"
#include <QObject>
#include <armadillo>
#include "InstagentGlobals.h"

namespace iagnt {

class Instagent;
class INSTAGENT_EXPORT TimeSpaceMark : public QObject
{
    Q_OBJECT
public:
    explicit TimeSpaceMark(Instagent* agent, QObject *parent);
    virtual ~TimeSpaceMark();
    void from_json(const QJsonObject &json);
    void to_json(QJsonObject& json) const;

    Instagent *agent() const;

    QString tsmarkKey() const;
    void setTsmarkKey(const QString &tsmarkKey);

    QString tsmarkKeyword() const;
    void setTsmarkKeyword(const QString &tsmarkKeyword);

    QString tsmarkName() const;
    void setTsmarkName(const QString &tsmarkName);

    QString tsmarkNameI18n() const;
    void setTsmarkNameI18n(const QString &tsmarkNameI18n);

    QString tsmarkGeojson() const;
    void setTsmarkGeojson(const QString &tsmarkGeojson);

    QStringList tsmarkTalk() const;
    void setTsmarkTalk(const QStringList &tsmarkTalk);

private:

    // agent_ is a pointer to the Instagent object that owns this tsmark
    Instagent* agent_;

    // the tsmark key, the signature
    QString tsmarkKey_;

    // the tsmakr keyword
    QString tsmarkKeyword_;

    // the tsmark name
    QString tsmarkName_;

    // the tsmark name i18n
    QString tsmarkNameI18n_;

    // the tsmark geojson
    // 一般用于静态的时空标绘的绘制
    QString tsmarkGeojson_;



    /**
     * @brief tsmarkTalk_
     * 时空标注的自然语言描述
     */
    QStringList tsmarkTalk_;
};

}



#endif // TimeSpaceMark_H
