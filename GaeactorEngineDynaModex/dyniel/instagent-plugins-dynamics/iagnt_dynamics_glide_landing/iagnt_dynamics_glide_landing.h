#ifndef iagnt_dynamics_glide_landing_H
#define iagnt_dynamics_glide_landing_H

#include "DynamicsPlugins.h"

class iagnt_dynamics_glide_landing
    : public iagnt::DynamicsBase
    , public iagnt::DynamicsInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "iagnt_dynamics_glide_landing.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(iagnt::DynamicsInterface)

public:
    iagnt_dynamics_glide_landing(QObject* parent = nullptr);
    virtual ~iagnt_dynamics_glide_landing();

    iagnt::DynamicsBase* create_plugin(QObject* parent = nullptr) override;

    void initialize(const QJsonObject& initjo) override;
    void finalize() override;

    QJsonObject build_runtime_last_tangent_waypoints() override;
    void update_runtime_major_waypoints(const QJsonObject &jo) override;
    void prepare(QStringList &errors) override;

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
                                                 const double &sim_timestamp) override;


private:

    const QString native_plugin_name_ = "iagnt_dynamics_glide_landing";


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

    double curlon_prev_ = 0.0;
    double curlat_prev_ = 0.0;
    double curhgt_prev_ = 0.0;
    int    curref_prev_ = 0;

    double roll_prev_ = 0.0;
    double pitch_prev_ = 0.0;
    double azimuth_prev_ = 0.0;

    double roll_;
    double pitch_;
    double azimuth_;

    // 用于进行经纬度坐标和笛卡尔坐标的转换
    double reflon_ = 0.0;
    double reflat_ = 0.0;
    double refhgt_ = 0.0;
    int    refref_ = 0;

    double a_x_prev_ = 0.0;
    double a_y_prev_ = 0.0;
    double a_z_prev_ = 0.0;


    //    double tgtdt_;
    double tgtlon_;
    double tgtlat_;
    double tgthgt_;
    int tgtref_;
    iagnt::NavigationReturnType navtype_;

    double curlon_;
    double curlat_;
    double curhgt_;
    int curref_;

    enum E_NAVIGATE_TARTEGT_PREPARE_FALG {

        E_NAVIGATE_TARTEGT_PREPARE_FALG_RESET = 0,
        E_NAVIGATE_TARTEGT_PREPARE_FALG_ONE = 1, // and more
        E_NAVIGATE_TARTEGT_PREPARE_FALG_TWO = 2

    };
    E_NAVIGATE_TARTEGT_PREPARE_FALG m_bUpdateNavigateTgt = E_NAVIGATE_TARTEGT_PREPARE_FALG_RESET;





};





#endif // iagnt_dynamics_glide_landing_H
