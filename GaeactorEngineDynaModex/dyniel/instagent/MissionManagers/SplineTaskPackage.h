#ifndef SPLINETASKPACKAGE_H
#define SPLINETASKPACKAGE_H

#include "instagent_export_globals.h"
#include "InstagentWaypointEx.h"
#include <spline.hpp>
#include <QReadWriteLock>
#include <QMutex>
#include "TaskPackageBase.h"

namespace iagnt {

class INSTAGENT_EXPORT SplineTaskPackage : public TaskPackageBase {

    Q_OBJECT
public:

    explicit SplineTaskPackage(QObject* parent, double typical_turning_radius = 500);

    SplineTaskPackage(const SplineTaskPackage& other);
    SplineTaskPackage& operator=(const SplineTaskPackage& other);

    virtual void append_waypoint(const iagnt::InstagentWaypointEx& wp) override;

    virtual void prepare(QJsonObject settingsjo = QJsonObject()) override;

    virtual void reset() override;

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

    virtual void prestep(const double& abss,
                         double& lon,
                         double& lat,
                         double&hgt,
                         int& ref) override;

    virtual void position(double& lon, double& lat, double& hgt, int& ref) override;
    virtual void position_and_extended(double& lon, double& lat, double& hgt, int& ref,
                                       double& lonx, double& latx, double& hgtx, int& refx) override;

    /**
     * @brief position_and_preenter
     * interpolate -0.005, -0.001 returned values
     * @param lonprv
     * @param latprv
     * @param hgtprv
     * @param refprv
     * @param lon0
     * @param lat0
     * @param hgt0
     * @param ref0
     */
    virtual void position_and_preenter(double& lonprv, double& latprv, double& hgtprv, int& refprv,
                                       double& lon0, double& lat0, double& hgt0, int& ref0) override;

    double typical_turning_radius() const;
    void set_typical_turning_radius(double newTypical_turning_radius);

    static void refine_corners(const QJsonArray& wpja,
                               QJsonArray& rwpja);


private:

    /**
     * @brief _get_nearest_ref
     * 如果dref < 0.5 那么返回0（使用绝对海拔高度）
     * 如果dref >= 0.5 那么返回1（使用相对地面高度）
     * @param dref
     * @return
     */
    int _get_nearest_ref(double dref);

private:

    double typical_turning_radius_ = 500; // 500 m

    std::vector<double> rebuilt_wps_lon_;
    std::vector<double> rebuilt_wps_lat_;
    std::vector<double> rebuilt_wps_hgt_;
    std::vector<double> rebuilt_wps_ref_;
    std::vector<double> rebuilt_wps_sgs_;

    std::vector<double> rebuilt_wps_usx_;
    std::vector<double> rebuilt_wps_spd_;
    std::vector<double> rebuilt_wps_rll_;
    std::vector<double> rebuilt_wps_pch_;
    std::vector<double> rebuilt_wps_yaw_;
    std::vector<double> rebuilt_wps_ywx_;

    QMutex m_step_mutex;

    QReadWriteLock spl_mutx;
    cubic_spline spl_lon_;
    cubic_spline spl_lat_;
    cubic_spline spl_hgt_;
    cubic_spline spl_ref_;
    double virt_t_max_ = 0; // time max

    cubic_spline spl_usx_;
    cubic_spline spl_spd_;
    cubic_spline spl_rll_;
    cubic_spline spl_pch_;
    cubic_spline spl_yaw_;
    cubic_spline spl_ywx_;

};


}

#endif // SPLINETASKPACKAGE_H
