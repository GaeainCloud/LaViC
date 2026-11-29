#ifndef SPLINEMISSIONMANAGER_H
#define SPLINEMISSIONMANAGER_H

#include <QObject>
#include "SplineTaskPackage.h"
#include "instagent_export_globals.h"
#include "MissionManagerBase.h"

namespace iagnt {

class DynamicsBase;
class TransitionManagerBase;
class INSTAGENT_EXPORT SplineMissionManager : public MissionManagerBase
{
    Q_OBJECT
public:
    explicit SplineMissionManager(DynamicsBase* dynamics, QObject *parent);
    virtual ~SplineMissionManager();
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



#endif // SPLINEMISSIONMANAGER_H
