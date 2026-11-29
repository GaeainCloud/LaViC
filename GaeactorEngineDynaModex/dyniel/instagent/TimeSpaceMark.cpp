#include "TimeSpaceMark.h"
#include <QJsonObject>
#include <QJsonArray>
#include "InstagentCommon.h"

namespace iagnt {

TimeSpaceMark::TimeSpaceMark(Instagent* agent, QObject *parent)
    : QObject{nullptr}
    , agent_(agent)
    , tsmarkKey_(QString("tsmark_%1").arg(iagnt::InstagentCommon::generate_random_string()))
{

}

TimeSpaceMark::~TimeSpaceMark()
{

}


void TimeSpaceMark::from_json(const QJsonObject &json)
{
    InstagentTimeSpaceMarkKeys k;
    if (json.contains(k.key_tsmarkKey)) {
        tsmarkKey_ = json[k.key_tsmarkKey].toString();
    }
    tsmarkKeyword_ = json[k.key_tsmarkKeyword].toString();
    tsmarkName_ = json[k.key_tsmarkName].toString();
    tsmarkNameI18n_ = json[k.key_tsmarkNameI18n].toString();
    tsmarkGeojson_ = json[k.key_tsmarkGeojson].toString();
    auto tsmarkja = json[k.key_tsmarkTalk].toArray();
    tsmarkTalk_ =  iagnt::InstagentCommon::json_array_to_stringlist(tsmarkja);
}

void TimeSpaceMark::to_json(QJsonObject &tjson) const
{
    QJsonObject json;
    InstagentTimeSpaceMarkKeys k;

    json[k.key_tsmarkKey] = tsmarkKey_;
    json[k.key_tsmarkKeyword] = tsmarkKeyword_;
    json[k.key_tsmarkName] = tsmarkName_;
    json[k.key_tsmarkNameI18n] = tsmarkNameI18n_;
    json[k.key_tsmarkGeojson] = tsmarkGeojson_;
    json[k.key_tsmarkTalk] = iagnt::InstagentCommon::stringlist_to_json_array(tsmarkTalk_);

    tjson = json;
}

Instagent *TimeSpaceMark::agent() const
{
    return agent_;
}

QString TimeSpaceMark::tsmarkKey() const
{
    return tsmarkKey_;
}
void TimeSpaceMark::setTsmarkKey(const QString &tsmarkKey)
{
    tsmarkKey_ = tsmarkKey;
}
QString TimeSpaceMark::tsmarkKeyword() const
{
    return tsmarkKeyword_;
}
void TimeSpaceMark::setTsmarkKeyword(const QString &tsmarkKeyword)
{
    tsmarkKeyword_ = tsmarkKeyword;
}
QString TimeSpaceMark::tsmarkName() const
{
    return tsmarkName_;
}
void TimeSpaceMark::setTsmarkName(const QString &tsmarkName)
{
    tsmarkName_ = tsmarkName;
}
QString TimeSpaceMark::tsmarkNameI18n() const
{
    return tsmarkNameI18n_;
}
void TimeSpaceMark::setTsmarkNameI18n(const QString &tsmarkNameI18n)
{
    tsmarkNameI18n_ = tsmarkNameI18n;
}
QString TimeSpaceMark::tsmarkGeojson() const
{
    return tsmarkGeojson_;
}
void TimeSpaceMark::setTsmarkGeojson(const QString &tsmarkGeojson)
{
    tsmarkGeojson_ = tsmarkGeojson;
}
QStringList TimeSpaceMark::tsmarkTalk() const
{
    return tsmarkTalk_;
}
void TimeSpaceMark::setTsmarkTalk(const QStringList &tsmarkTalk)
{
    tsmarkTalk_ = tsmarkTalk;
}
}
