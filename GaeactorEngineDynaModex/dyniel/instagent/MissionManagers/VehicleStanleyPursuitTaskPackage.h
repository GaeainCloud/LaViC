#ifndef VEHICLESTANLEYPURSUITTASKPACKAGE_H
#define VEHICLESTANLEYPURSUITTASKPACKAGE_H

#include <QObject>
#include "instagent_export_globals.h"
#include "InstagentWaypoint.h"
#include "LinearTaskPackage.h"

namespace iagnt {

class VehicleModel;
class INSTAGENT_EXPORT VehicleStanleyPursuitTaskPackage : public LinearTaskPackage
{
    Q_OBJECT
public:
    explicit VehicleStanleyPursuitTaskPackage(QObject *parent = nullptr);
    virtual ~VehicleStanleyPursuitTaskPackage();
    virtual void prepare(QJsonObject settingsjo = QJsonObject()) override;

    virtual void step(const double& v,
                      const double& dt,
                      double& lon,
                      double& lat,
                      double&hgt,
                      int& ref,
                      double& roll,
                      double& pitch,
                      double& azimuth) override;

    virtual void step_prev(double& lon,
                           double& lat,
                           double&hgt,
                           int& ref,
                           double& roll,
                           double& pitch,
                           double& azimuth) override;

    virtual void position(double& lon, double& lat, double& hgt, int& ref) override;

private:

    /**

    class TargetCourse:

        def __init__(self, cx, cy):
            self.cx = cx
            self.cy = cy
            self.old_nearest_point_index = None

        def search_target_index(self, vehicle):

            if self.old_nearest_point_index is None:
                # 搜索距离车辆最近的点
                dx = [vehicle.x - icx for icx in self.cx]
                dy = [vehicle.y - icy for icy in self.cy]
                d = np.hypot(dx, dy)
                ind = np.argmin(d)
                self.old_nearest_point_index = ind
            else:
                ind = self.old_nearest_point_index
                distance_this_index = math.hypot(self.cx[ind] - vehicle.x, self.cy[ind] - vehicle.y)
                while True:
                    distance_next_index = math.hypot(self.cx[ind+1] - vehicle.x, self.cy[ind+1] - vehicle.y)
                    if distance_this_index < distance_next_index:
                        break
                    ind = ind + 1 if (ind + 1) < len(self.cx) else ind
                    distance_this_index = distance_next_index
                self.old_nearest_point_index = ind

            Lf = k * vehicle.v + Lfc  # 根据速度更新预瞄距离

            # 搜索预瞄点索引
            while Lf > math.hypot(self.cx[ind] - vehicle.x, self.cy[ind] - vehicle.y):
                if (ind + 1) >= len(self.cx):
                    break
                ind += 1

            return ind, Lf
     */



    struct TargetCourse {

        TargetCourse();

        arma::vec cx_;
        arma::vec cy_;
        arma::vec cyaw_;
        int old_nearest_point_index_ = -1;

        void calc_target_index(VehicleModel* vehicle, const int last_index, int& index, double& error_front_axle);

        void stanley_steer_control(VehicleModel* vehicle, int last_target_idx, double& delta, int& current_target_idx);

    };

    TargetCourse* trajectory_;
    VehicleModel* vehicle_;
    int target_index_ = -1;
    double Lf_ = 0.0; // 预瞄点长度

    double plon_ = 0.0;
    double plat_ = 0.0;
    double phgt_ = 0.0;
    int    pref_ = 0;

    double roll_ = 0.0;
    double pitch_ = 0.0;
    double azimuth_ = 0.0;

    double lon0_ = 0.0;
    double lat0_ = 0.0;

    double pazimuth_ = 0.0;


};

}


#endif // VehicleStanleyPursuitTaskPackage_H
