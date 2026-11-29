#ifndef POINTOFINTEREST_H
#define POINTOFINTEREST_H

#include "instagent_export_globals.h"
#include <QObject>
#include <armadillo>
#include "InstagentGlobals.h"

namespace iagnt {

class Instagent;
class InstagentVariablePoolwrtPOI;
class InstagentVariableDefs;
class INSTAGENT_EXPORT PointOfInterest : public QObject
{
    Q_OBJECT
public:
    explicit PointOfInterest(Instagent* agent, QObject *parent);
    virtual ~PointOfInterest();
    void from_json(const QJsonObject &json);
    void to_json(QJsonObject& json) const;

    QString poiKey() const;
    void setPoiKey(const QString &newPoiKey);

    QString poiKeyword() const;
    void setPoiKeyword(const QString &newPoiKeyword);

    POSITION_FRAME poiFrame() const;
    void setPoiFrame(POSITION_FRAME newPoiFrame);

    QStringList poiLabels() const;
    void setPoiLabels(const QStringList &newPoiLabels);

    double poiDirection() const;
    void setPoiDirection(double newPoiDirection);

    arma::vec3 poiPosition() const;
    void setPoiPosition(const arma::vec3 &newPoiPosition);

    QString poiGeojson() const;
    void setPoiGeojson(const QString &newPoiGeojson);

    QString poiName() const;
    void setPoiName(const QString &newPoiName);

    QString poiNameI18n() const;
    void setPoiNameI18n(const QString &newPoiNameI18n);

    InstagentVariableDefs *vardefs() const;

    InstagentVariablePoolwrtPOI *varpool() const;

private:


    void __load_vardefs__(const QJsonObject& jo);
    void __save_vardefs__(QJsonObject& jo) const;

    void __load_varpool__(const QJsonObject& jo);
    void __save_varpool__(QJsonObject& jo) const;

private:

    // agent_ is a pointer to the Instagent object that owns this POI
    Instagent* agent_;

    // the POI key, the signature
    QString poiKey_;

    // the POI keyword
    QString poiKeyword_;

    // the POI frame
    POSITION_FRAME poiFrame_;

    // the POI labels
    QStringList poiLabels_;

    // the POI direction
    // 0~360, North,East to near North
    double poiDirection_;

    // the POI position
    arma::vec3 poiPosition_;

    // the POI geojson
    QString poiGeojson_;

    // the POI name
    QString poiName_;

    // the POI name i18n
    QString poiNameI18n_;


    /**
     *
     * 实体的状态池，这个状态池可以被脚本（Axn和OODA）直接访问到
     *
     */
    iagnt::InstagentVariableDefs* vardefs_;

    /**
     * @brief varpool_
     * 参数池，参数实例化和运行时数据存储区域
     */
    InstagentVariablePoolwrtPOI* varpool_;


    /**
     * @brief poiTalk_
     * POI字段的自然语言描述
     */
    QStringList poiTalk_;



};


}



#endif // POINTOFINTEREST_H
