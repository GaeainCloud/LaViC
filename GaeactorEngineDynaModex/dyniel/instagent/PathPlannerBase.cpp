#include "PathPlannerBase.h"
#include "InstagentWaypointPack.h"

namespace iagnt {

PathPlannerBase::PathPlannerBase(QObject *parent)
    : QObject{parent}
    , agent_(nullptr)
{

}

PathPlannerBase::~PathPlannerBase()
{

}

iagnt::Instagent *PathPlannerBase::agent() const
{
    return this->agent_;
}

void PathPlannerBase::bind_agent(iagnt::Instagent *newAgent)
{
    this->agent_ = newAgent;
}

QJsonObject PathPlannerBase::pathplanningresult2geojson(const PathPlanningResult &ppresult)
{
    QJsonObject geojson;
    QJsonArray coordinates;
    for (auto point : ppresult) {
        auto part1 = point.first;
        auto part2 = point.second;
        coordinates.append(QJsonArray({part1(0), part1(1)}));
    };
    geojson.insert("type", "LineString");
    geojson.insert("coordinates", coordinates);
    return geojson;
}

QJsonArray PathPlannerBase::pathplanningresult2waypointsjo(const PathPlanningResult &ppresult)
{
    QJsonArray wpsja;
    for (auto point : ppresult) {
        auto part1 = point.first;
        auto part2 = point.second;
        QJsonObject resultjo;
        QJsonArray wpsCoreja;
        wpsCoreja.append(part1(0));
        wpsCoreja.append(part1(1));
        wpsCoreja.append(part1(2));
        wpsCoreja.append(part1(3));
        wpsCoreja.append(part1(4));
        resultjo["wpsCore"] = wpsCoreja;

        resultjo["useExt"] = part2(0);
        resultjo["speed"]  = part2(1);
        resultjo["roll"]   = part2(2);
        resultjo["pitch"]  = part2(3);
        resultjo["yaw"]    = part2(4);
        resultjo["yawEx"]  = part2(5);

        wpsja.append(resultjo);
    }

    return wpsja;

}

void PathPlannerBase::loadConfigFromJson(const QString &full_plugin_name)
{

}

}





