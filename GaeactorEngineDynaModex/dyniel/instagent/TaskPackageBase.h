#ifndef TASKPACKAGEBASE_H
#define TASKPACKAGEBASE_H


#include "instagent_export_globals.h"
#include "InstagentWaypointEx.h"

namespace iagnt {

class INSTAGENT_EXPORT TaskPackageBase : public QObject
{
    Q_OBJECT
public:
    explicit TaskPackageBase(QObject* parent);

    virtual void alloc_waypoint_size(int isize);
    virtual void append_waypoint(const iagnt::InstagentWaypointEx& wp);
    virtual void fetch_waypoint(const int index, iagnt::InstagentWaypointEx& wp);
    virtual void load_waypoints(const QJsonArray& wpja);

    bool is_single_waypoint();
    virtual void prepare(QJsonObject settingsjo = QJsonObject()) = 0;

    void clear();
    virtual void reset();

    int waypoint_size() const;
    void set_waypoint_size(int sz);

    void set_current_totals(double new_current_totals);
    double current_totals() const;
    void increment_current_totals(double delta_total);
    double summary_totals() const;

    bool overshoot();
    void prev_position(double &lon, double &lat, double &hgt, int &ref);
    void prevprev_position(double &lon, double &lat, double &hgt, int &ref);

    bool isValid();

    /**
     * @brief head_tail_connected
     * @return true if 1st and last point in waypoints are less than 0.1m
     */
    bool is_head_tail_connected(double epsilon = 0.1);

public:

    virtual void step(const double& v,
                      const double& dt,
                      double& lon,
                      double& lat,
                      double&hgt,
                      int& ref,
                      double& roll,
                      double& pitch,
                      double& azimuth) = 0;

    virtual void step_prev(double& lon,
                      double& lat,
                      double&hgt,
                      int& ref,
                      double& roll,
                      double& pitch,
                      double& azimuth) = 0;



    virtual void prestep(const double& abss,
                         double& lon,
                         double& lat,
                         double&hgt,
                         int& ref);

    virtual void position(double& lon, double& lat, double& hgt, int& ref) = 0;
    /**
     * @brief position
     * 使用绝对s偏移量计算位置
     * @param abss
     * @param lon
     * @param lat
     * @param hgt
     * @param ref
     */
    virtual void position(const double abss, double& lon, double& lat, double& hgt, int& ref);
    virtual void position_and_extended(double& lon, double& lat, double& hgt, int& ref,
                                       double& lonx, double& latx, double& hgtx, int& refx) = 0;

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
                                       double& lon0, double& lat0, double& hgt0, int& ref0) = 0;


protected:

    /**
     * @brief _get_nearest_ref
     * 如果dref < 0.5 那么返回0（使用绝对海拔高度）
     * 如果dref >= 0.5 那么返回1（使用相对地面高度）
     * @param dref
     * @return
     */
    int _get_nearest_ref(double dref);

    /**
     * @brief _get_nearest_useext
     * @param duseext
     * @return
     */
    int _get_nearest_useext(double duseext);


protected:

    virtual void barycentric_interpolate_(const double s,
                                          double& lon,
                                          double& lat,
                                          double& hgt,
                                          int& ref);


protected:

    // running indexes
    double current_totals_ = 0;
    double summary_totals_ = 0;

    int size_ = 0;

    /**
     * @brief 原始路径点数据列表
     *
     */
    std::vector<double> auto_wps_lon_;
    std::vector<double> auto_wps_lat_;
    std::vector<double> auto_wps_hgt_;
    std::vector<double> auto_wps_ref_;
    std::vector<double> auto_wps_t_;

    std::vector<double> auto_wps_usx_;
    std::vector<double> auto_wps_spd_;
    std::vector<double> auto_wps_rll_;
    std::vector<double> auto_wps_pch_;
    std::vector<double> auto_wps_yaw_;
    std::vector<double> auto_wps_ywx_;

    // interpolation vectors
    arma::vec lnr_lon_;
    arma::vec lnr_lat_;
    arma::vec lnr_hgt_;
    arma::vec lnr_ref_;

    arma::vec lnr_sgs_;

    arma::vec lnr_usx_;
    arma::vec lnr_spd_;
    arma::vec lnr_rll_;
    arma::vec lnr_pch_;
    arma::vec lnr_yaw_;
    arma::vec lnr_ywx_;


    // 上次数据
    double lon_prev_;
    double lat_prev_;
    double hgt_prev_;
    int    ref_prev_;

//    double useext_prev_;
//    double speed_prev_;
//    double yaw_prev_;
//    double yawex_prev_;

    double roll_prev_;
    double pitch_prev_;
    double azimuth_prev_;

    // 上上次数据
    double lon_prevprev_;
    double lat_prevprev_;
    double hgt_prevprev_;
    int    ref_prevprev_;

//    double useext_prevprev_;
//    double speed_prevprev_;
//    double roll_prevprev_;
//    double pitch_prevprev_;
//    double yaw_prevprev_;
//    double yawex_prevprev_;

    std::atomic<bool> m_bValid;
};

}



#endif // TASKPACKAGEBASE_H
