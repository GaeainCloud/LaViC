#ifndef iagnt_dynamics_linear_trajectory_H
#define iagnt_dynamics_linear_trajectory_H


#include "DynamicsPlugins.h"

namespace iagnt {

class LinearMissionManager;
class Instagent;

}

class iagnt_dynamics_linear_trajectory
    : public iagnt::DynamicsBase
    , public iagnt::DynamicsInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "iagnt_dynamics_linear_trajectory.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(iagnt::DynamicsInterface)

public:
    iagnt_dynamics_linear_trajectory(QObject* parent = nullptr);
    virtual ~iagnt_dynamics_linear_trajectory();

    iagnt::DynamicsBase* create_plugin(QObject* parent = nullptr) override;

    /**
     * @brief bind_agent
     * use virtual function to override parent class bind_agent interface
     * @param agent
     */
    virtual void bind_agent(iagnt::Instagent *agent) override;

    void initialize(const QJsonObject& initjo) override;
    void finalize() override;

    QJsonObject build_runtime_last_tangent_waypoints() override;
    void update_runtime_major_waypoints(const QJsonObject &wpkjo) override;

    virtual QJsonObject build_runtime_last_targeting_waypoints(const double tgtlon,
                                                               const double tgtlat,
                                                               const double tgthgt,
                                                               const int tgtref) override;

    void prepare(QStringList &errors) override;

    void step(double& lon,
              double& lat,
              double& hgt,
              int& ref,
              double& roll,
              double& pitch,
              double& azimuth) override;

    virtual void prestep(const double predicted_dist, quint32 nstp) override;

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

    virtual iagnt::AgentDynamicsWorkingStatus working_status() override;

    /**
     * @brief prepare_mode
     * 复写准备模式方法
     * 如果是简单航线动力学，则会准备更新航线号
     * @param mode
     * @param pjo
     * @return
     */
    virtual bool prepare_mode(int mode, QJsonObject pjo) override;

    /**
     * @brief get_modes
     * 返回模式列表
     * 如果是简单航线动力学，则会多航线的航线号
     * @return 如果成功返回true
     */
    virtual QList<int> get_modes() const override;

    /**
     * @brief get_mode_default
     * 返回默认模式
     * 如果是简单航线动力学，则会返回主航线号
     * @return
     */
    virtual int get_mode_default() const override;

    /**
     * @brief shift_mode
     * 切换模式
     * 单航线动力学，则会切换其他航线
     * @param mode
     * @return
     */
    virtual bool shift_mode(int mode) override;


private:

    const QString native_plugin_name_ = "iagnt_dynamics_linear_trajectory";

private:

    iagnt::LinearMissionManager* linear_mission_manager_;

    //20231009 lj add
    double lon_prev_ = 0.0;
    double lat_prev_ = 0.0;
    double hgt_prev_ = 0.0;
    int    ref_prev_ = 0;

    double roll_prev_ = 0.0;
    double pitch_prev_ = 0.0;
    double azimuth_prev_ = 0.0;

    QJsonObject wpkjo_;

};





#endif // iagnt_dynamics_linear_trajectory_H
