#ifndef VEHICLESTANLEYPURSUITMISSIONMANAGER_H
#define VEHICLESTANLEYPURSUITMISSIONMANAGER_H

#include <QObject>
#include "instagent_export_globals.h"
#include "MissionManagerBase.h"

namespace iagnt {

class DynamicsBase;
class INSTAGENT_EXPORT VehicleStanleyPursuitMissionManager : public MissionManagerBase
{
    Q_OBJECT
public:
    explicit VehicleStanleyPursuitMissionManager(DynamicsBase* dynamics, QObject *parent);
    virtual ~VehicleStanleyPursuitMissionManager();
    /**
     * @brief set_course
     *
     * @param index, update course index
     * @param wpkjo, the wpkjo
     */
    virtual void set_course(const int& index, const QJsonObject &wpkjo) override;

    /**
     * @brief set_course
     * @param index, update the course index
     * @param wps, the wps
     */
    virtual void set_course(const int& index, const QList<arma::vec5>& wps) override;

    /**
     * @brief reset_total_distance_if_using_closed_loop
     * 闭合路径线
     */
    virtual void reset_total_distance_if_using_closed_loop() override;


};

}


#endif // VEHICLESTANLEYPURSUITMISSIONMANAGER_H
