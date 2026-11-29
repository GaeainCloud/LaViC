#ifndef PATHPLANNERBASE_H
#define PATHPLANNERBASE_H

#include <QObject>
#include <QList>
#include <QJsonObject>
#include <QJsonArray>
#include <armadillo>
#include "instagent_export_globals.h"

namespace iagnt {
class Instagent;
typedef QList<QPair<arma::vec5, arma::vec6>> PathPlanningResult;
}

namespace iagnt {

class INSTAGENT_EXPORT PathPlannerBase : public QObject
{
    Q_OBJECT
public:
    explicit PathPlannerBase(QObject *parent = nullptr);
    virtual ~PathPlannerBase();

    /**
     * @brief pathplan
     * 路径规划接口
     *
     * @param P 规划起始点
     * @param PEX 规划起始点向量终点
     * @param PBN 规划终止点
     * @param PBNEX 规划终止点向量终点
     * @param BoundPoints 路径规划边界包围点列表，可以留空，如果非空要至少给三个点
     * @return 规划后路径点数据，每个点数据都可以构造一个wps点数据
     * 前五个分量构造lon,lat,hgt,hgtref,vtime
     * 后六个分量构造useExt,speed,roll,pitch,yaw,yawEx
     */
    virtual PathPlanningResult pathplan(const arma::vec5& P,
                                       const arma::vec5& PEX,
                                       const arma::vec5& PBN,
                                       const arma::vec5& PBNEX,
                                       const QList<arma::vec5>& BoundPoints) = 0;

    iagnt::Instagent *agent() const;
    void bind_agent(iagnt::Instagent *newAgent);

    /**
     * @brief pathplanningresult2geojson
     * 路径规划结果转化为geojson
     * @param ppresult
     * @return
     */
    static QJsonObject pathplanningresult2geojson(const PathPlanningResult& ppresult);

    /**
     * @brief pathplanningresult2waypointsjo
     * 路径规划结果转化为wps的JsonArray
     * @param ppresult
     * @return
     */
    static QJsonArray pathplanningresult2waypointsjo(const PathPlanningResult& ppresult);

protected:

    void loadConfigFromJson(const QString& full_plugin_name);

private:

    iagnt::Instagent* agent_ = nullptr;

};

}


#endif // PATHPLANNERBASE_H
