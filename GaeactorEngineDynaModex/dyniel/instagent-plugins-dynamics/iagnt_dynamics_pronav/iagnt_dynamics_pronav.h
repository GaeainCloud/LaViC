#ifndef iagnt_dynamics_pronav_H
#define iagnt_dynamics_pronav_H


#include "DynamicsPlugins.h"
#include "DynamicsGlobals.h"


class iagnt_dynamics_pronav
    : public iagnt::DynamicsBase
    , public iagnt::DynamicsInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "iagnt_dynamics_pronav.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(iagnt::DynamicsInterface)

public:
    iagnt_dynamics_pronav(QObject* parent = nullptr);
    virtual ~iagnt_dynamics_pronav();

    iagnt::DynamicsBase* create_plugin(QObject* parent = nullptr) override;

    void initialize(const QJsonObject& initjo) override;
    void finalize() override;

    QJsonObject build_runtime_last_tangent_waypoints() override;
    void update_runtime_major_waypoints(const QJsonObject &wpkjo) override;
    void prepare(QStringList &errors) override;

    /**
     * @brief is_navigating
     * @return
     */
    virtual bool is_navigating() override;

    virtual iagnt::NavigationReturnType navigate(const double &dt,
                                                 const double &tgtlon,
                                                 const double &tgtlat,
                                                 const double &tgthgt,
                                                 const int &tgtref,
                                                 const double &sim_timestamp);

    void step(double& lon,
              double& lat,
              double& hgt,
              int& ref,
              double& roll,
              double& pitch,
              double& azimuth) override;

    void position(double& lon,
                  double& lat,
                  double& hgt,
                  int& ref) override;

    void attitude(double& roll,
                    double& pitch,
                    double& azimuth) override;

    void prev_position(double& lon,
                       double& lat,
                       double& hgt,
                       int& ref) override;

    void prev_attitude(double& roll,
                       double& pitch,
                       double& azimuth) override;

    void quit() override;

private:
    iagnt::NavigationReturnType get_new_aux_wps(const double &dt,
                                               const double &tgtlon,
                                               const double &tgtlat,
                                               const double &tgthgt,
                                               const int &tgtref,
                                               const double &tgtsimtimestamp,
                                               double &curlon,
                                               double &curlat,
                                               double &curhgt,
                                               int &curref,
                                               double &a_x,
                                               double &a_y,
                                               double &a_z);

    bool advance_on_current_heading(const double &dt);




private:

    const QString native_plugin_name_ = "iagnt_dynamics_pronav";


private:

    enum NavigateIterationFlag {

        NavigateIterationFlagExited = 0,
        NavigateIterationFlagRunning = 1, // and more
        NavigateIterationFlagRunning2 = 2

    };

    int ping_index = 10000;

    /**
     * @brief navigate_iterations_
     * navigate_iterations_ == 0, navigate exited
     * navigate_iterations_ == 1 and more, navigate initialized and running
     */
    quint64 navigate_iterations_ = NavigateIterationFlagExited;

    double tgtlon_prev_ = 0.0;
    double tgtlat_prev_ = 0.0;
    double tgthgt_prev_ = 0.0;
    int    tgtref_prev_ = 0;
    double tgtsimtimestamp_prev_ = 0.0;

    double curlon_prev_ = 0.0;
    double curlat_prev_ = 0.0;
    double curhgt_prev_ = 0.0;
    int    curref_prev_ = 0;


    double roll_prev_ = 0.0;
    double pitch_prev_ = 0.0;
    double azimuth_prev_ = 0.0;

    double roll_ = 0.0;
    double pitch_ = 0.0;
    double azimuth_ = 0.0;

    // 用于进行经纬度坐标和笛卡尔坐标的转换
    double reflon_ = 0.0;
    double reflat_ = 0.0;
    double refhgt_ = 0.0;
    int    refref_ = 0;
    double refsimtimestamp_ = 0.0;

    double a_x_prev_ = 0.0;
    double a_y_prev_ = 0.0;
    double a_z_prev_ = 0.0;


    //    double tgtdt_;
    double tgtlon_= 0.0;
    double tgtlat_= 0.0;
    double tgthgt_= 0.0;
    int tgtref_= 0;
    double tgtsimtimestamp_= 0.0;
    iagnt::NavigationReturnType navtype_ = iagnt::NavigationReturnIteratedGracefully;

    double curlon_ = 0.0;
    double curlat_ = 0.0;
    double curhgt_ = 0.0;
    int curref_ = 0;

    enum E_NAVIGATE_TARTEGT_PREPARE_FALG {

        E_NAVIGATE_TARTEGT_PREPARE_FALG_RESET = 0,
        E_NAVIGATE_TARTEGT_PREPARE_FALG_ONE = 1, // and more
        E_NAVIGATE_TARTEGT_PREPARE_FALG_TWO = 2

    };
    E_NAVIGATE_TARTEGT_PREPARE_FALG m_bUpdateNavigateTgt = E_NAVIGATE_TARTEGT_PREPARE_FALG_RESET;

    bool m_has_navigation_target = false;
    double m_last_dt = 0.0;

    double m_max_g=100;
    int m_N=5;
    double m_max_internal_dt = 0.1;


};





#endif // iagnt_dynamics_pronav_H
