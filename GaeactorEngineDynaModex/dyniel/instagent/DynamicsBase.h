#ifndef DYNAMICSBASE_H
#define DYNAMICSBASE_H

#include <QObject>
#include <QJsonObject>
#include <QList>
#include "DynamicsGlobals.h"
#include "instagent_export_globals.h"
#include "InstagentWaypointEx.h"

namespace iagnt {

struct INSTAGENT_EXPORT DynamicsHandOverPosition {

    double handover_lon_ = 0;
    double handover_lat_ = 0;
    double handover_hgt_ = 0;
    int    handover_ref_ = 0;

};

struct INSTAGENT_EXPORT DynamicsHandOverAttitude {

    double handover_roll_ = 0;
    double handover_pitch_ = 0;
    double handover_azimuth_ = 0;

};

class Instagent;
class InstagentWaypointPack;
class DynamicsSettings;
class INSTAGENT_EXPORT DynamicsBase : public QObject
{
    Q_OBJECT
public:
    explicit DynamicsBase(Instagent* agent,
                          QObject *parent);

    /**
     * 这个构造函数调用后应当马上调用bind_agent()函数更新agent对象
     */
    explicit DynamicsBase(QObject *parent);
    virtual ~DynamicsBase();

    /**
     * @brief bind_agent
     * 这个函数定位接口函数，用于动力学的插件实例实现时可以复写接口
     * @param newAgent
     */
    virtual void bind_agent(Instagent *newAgent);

    /**
     * @brief agent
     * 只可以在动力学内部访问
     * @return
     */
    Instagent *agent() const;

    virtual void initialize(const QJsonObject& initjo);
    virtual void finalize();

//    /**
//     * @brief dynamics_category
//     * 动力学分类
//     * @return
//     */
//    DynamicsPositioningCategory dynamics_category() const;

    /**
     * @brief update_runtime_major_waypoints
     * 更新运行时航路点，会将现有的航路点数据全部初始化更新
     * @param wpkjo
     */
    virtual void update_runtime_major_waypoints(const QJsonObject &wpkjo) = 0;

    /**
     * @brief extract_position_correction
     * 提取位置矫正值
     * @param wpkjo
     * @param lon_corr
     * @param lat_corr
     * @param hgt_corr
     * return true if good correction built, otherwise false
     */
    bool extract_position_correction(const QJsonArray &wpkjo,
                                     double& lon_corr,
                                     double& lat_corr,
                                     double& hgt_corr);

    void apply_position_correction(iagnt::InstagentWaypoint& wp,
                                   const double& lon_corr,
                                   const double& lat_corr,
                                   const double& hgt_corr);

    /**
     * @brief prepare
     * @param errors
     */
    virtual void prepare(QStringList &errors);

    /**
     * @brief build_runtime_last_tangent_waypoints
     * 根据动力学运行一段时间后，保留最后两个点，构造切线航路点序列
     * 一般构造后的航路点序列包含两个点。
     * @return
     */
    virtual QJsonObject build_runtime_last_tangent_waypoints() = 0;

    /**
     * @brief build_runtime_last_targeting_waypoints
     * 根据动力学运行一段时间后，保留最后一个点，而后将最后一个点和目标点，构造指向目标点的点序列
     * 一般构造后的航路点序列包含两个点（最后一点和目标点）
     * @param tgtlon
     * @param tgtlat
     * @param tgthgt
     * @param tgtref
     * @return
     */
    virtual QJsonObject build_runtime_last_targeting_waypoints(const double tgtlon,
                                                               const double tgtlat,
                                                               const double tgthgt,
                                                               const int tgtref);

    /**
     * @brief prestep
     * 构造预计路径点序列，更新到agent中备用
     * @param ndt，预计航路时间延伸多少个nstp*dt时间步，最少3步推进
     * @param nstp，预计航路时间每单步延伸多少个dt
     * @return
     */
    virtual void prestep(const double predicted_dist, quint32 nstp);

    /**
     * @brief current_total_distance
     * 积累路程数据，可以被覆盖
     * @return
     */
    double current_total_distance();
    double summary_total_distance();

    /**
     * @brief plot_reset
     * 调试函数
     */
    virtual void plot_reset(){};

    /**
     * @brief plot_reset
     * 调试函数
     */
    virtual void plot_show(){};

protected:

    void update_current_total_distance(double total_distance);
    void update_summary_total_distance(double total_distance);

public:

    /**
     * @brief is_navigating
     * 是否在导航状态
     * @return
     */
    virtual bool is_navigating();

    /**
     * @brief navigate
     * 当前的动力学是否处于导航导引状态
     * @param dt
     * @param tgtlon
     * @param tgtlat
     * @param tgthgt
     * @param tgtref
     * @return
     */
    virtual NavigationReturnType navigate(const double &dt,
                                          const double& tgtlon,
                                          const double& tgtlat,
                                          const double& tgthgt,
                                          const int& tgtref,
                                          const double &sim_timestamp);

public:

    /**
     * @brief step
     * 单步更新状态的函数
     *
     * @param lon
     * @param lat
     * @param hgt
     * @param ref
     * @param roll
     * @param pitch
     * @param azimuth
     */
    virtual void step(double& lon,
                      double& lat,
                      double& hgt,
                      int& ref,
                      double& roll,
                      double& pitch,
                      double& azimuth) = 0;

    /**
     * @brief position
     * 获取当前位置，原理同step
     * @param lon
     * @param lat
     * @param hgt
     * @param ref
     */
    virtual void position(double& lon,
                          double& lat,
                          double& hgt,
                          int& ref
                          ) = 0;

    /**
     * @brief attitude
     * 获取当前姿态，原理同step
     * @param roll
     * @param pitch
     * @param azimuth
     */
    virtual void attitude(double& roll,
                          double& pitch,
                          double& azimuth) = 0;

    /**
     * @brief position
     * 获取当前位置，原理同step
     * @param lon
     * @param lat
     * @param hgt
     * @param ref
     */
    virtual void prev_position(double& lon,
                          double& lat,
                          double& hgt,
                          int& ref
                          ) = 0;

    /**
     * @brief attitude
     * 获取当前姿态，原理同step
     * @param roll
     * @param pitch
     * @param azimuth
     */
    virtual void prev_attitude(double& roll,
                          double& pitch,
                          double& azimuth) = 0;

public:

    /**
     * @brief prepare_mode
     * 准备模式运行数据
     * @param mode
     * @param pjo
     * @return true if succeeded
     */
    virtual bool prepare_mode(int mode, QJsonObject pjo);

    /**
     * @brief get_modes
     * 返回模式列表
     * @return
     */
    virtual QList<int> get_modes() const;

    /**
     * @brief get_mode_default
     * 获得默认模式值
     * @return
     */
    virtual int get_mode_default() const;

    /**
     * @brief shift_mode
     * 切换模式，从模式中选择一个进行切换
     * @param mode
     * @return true if succeeded
     */
    virtual bool shift_mode(int mode);


    /**
     * @brief get_mode_details
     * 返回模式列表索引
     * 模式列表索引与模式细节的列表项一致
     * @param
     * @return
     *
     */
    virtual QList<int> get_mode_details(QJsonArray& mode_details) const;

    /**
     * @brief check_mode
     * 检查给定模式mode下的pjo参数是否正确
     * @param mode
     * @param pjo
     * @return
     */
    virtual bool check_mode(int mode, QJsonObject pjo);

    /**
     * @brief get_current_mode
     * 获取当前工作模式
     * @return
     */
    virtual int get_current_mode();

    /**
     * @brief prepare_and_shift_mode
     * 准备并切换模式，对于动力学切换航线时很有意义
     * @param mode
     * @param pjo
     * @return
     */
    bool prepare_and_shift_mode(int mode, QJsonObject pjo);

    /**
     * @brief quit
     * 如果退出了当前的动力学，那么实体Instagent会接管切换后的退出信号
     */
    virtual void quit() = 0;


    /**
     * @brief running_status
     * 实体当前的工作状态
     * 0 - 停止状态
     * 1 - 运行状态
     * @return
     */
    virtual AgentDynamicsWorkingStatus working_status();

public:

    /**
     * @brief sync_to_agent
     * 同步参数数据刷新到Agent
     */
    virtual void sync_to_agent();

    virtual void handle_collision_event(const QJsonObject &collision_event)
    {
        (void)collision_event;
    }

    void check_and_handle_collision_event();

public:

    void load_handover_position_and_attitude();

    DynamicsHandOverPosition handover_position() const;
    void set_handover_position(const DynamicsHandOverPosition &newHandover_position);

    DynamicsHandOverAttitude handover_attitude() const;
    void set_handover_attitude(const DynamicsHandOverAttitude &newHandover_attitude);

    DynamicsSettings *settings() const;

    QString plugin_note() const;
    void setPlugin_note(const QString &newPlugin_note);

    QString plugin_note_i18n() const;
    void setPlugin_note_i18n(const QString &newPlugin_note_i18n);

    QString plugin_signature() const;

    iagnt::InstagentWaypointPack *current_wpk() const;

    QJsonObject plugin_default_settings() const;
    void set_plugin_default_settings(const QJsonObject &new_plugin_default_settings);

    bool dynamics_prepared() const;

protected:

    void load_config_from_json(const QString& plugin_name);

signals:

    /**
     * @brief sig_dynamics_quit
     * 退出动力学，Instagent会根据退出信号采取相应的切换逻辑
     * @param quit_info
     */
    void sig_dynamics_quit(QJsonObject quit_info);

protected:

    QString plugin_name() const;
    void set_plugin_name(const QString& plugin_name);

private:

    QString plugin_name_;
    QString plugin_note_;
    QString plugin_note_i18n_;
    QString plugin_signature_;

    QJsonObject plugin_default_settings_;

private:

//    DynamicsPositioningCategory dynamics_category_;

    Instagent* agent_;

    DynamicsHandOverPosition handover_position_;
    DynamicsHandOverAttitude handover_attitude_;

    DynamicsSettings* settings_;

    iagnt::InstagentWaypointPack* cur_wpk_ = nullptr;

    /**
     * @brief dynamics_prepared_
     */
    std::atomic_bool dynamics_prepared_ = false;

    std::atomic<double> default_current_total_dist_ = 0.0;
    std::atomic<double> default_summary_total_dist_ = 0.0;
};


}



#endif // DYNAMICSBASE_H
