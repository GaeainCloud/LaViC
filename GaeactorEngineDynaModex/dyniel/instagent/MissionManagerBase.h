#ifndef MISSIONMANAGERBASE_H
#define MISSIONMANAGERBASE_H

#include <QObject>
#include <QHash>
#include <armadillo>
#include "instagent_export_globals.h"

namespace iagnt {

class TaskPackageBase;
class DynamicsBase;
class TransitionManagerBase;
class INSTAGENT_EXPORT MissionManagerBase : public QObject
{
    Q_OBJECT
public:
    explicit MissionManagerBase(DynamicsBase* dynamics, QObject *parent);

    /**
     * @brief prepare
     * 准备执行任务前的准备，from_json后调用
     * @param errors, 准备数据时报错
     */
    void prepare(QStringList& errors);

    /**
     * @brief reset
     * 回到主航线上
     */
    void reset();

    /**
     * @brief step
     * 给定速度单步执行，不断给出经度纬度高度，以及姿态数据
     * @param dt，按照体系推演的单步时间步长给定
     * @param lon
     * @param lat
     * @param hgt
     * @param ref
     * @param roll, 一般为0，暂时不考虑滚转
     * @param pitch, 一般不为0，其实是根据当前的lolahgt和上一次的lolahgt，做高差计算的
     * @param azimuth, 一般不为0，其实是根据当前的lolahgt和上一次的lolahgt，做方位差计算的
     */
    void step(const double& dt,
              double& lon,
              double& lat,
              double& hgt,
              int& ref,
              double& roll,
              double& pitch,
              double& azimuth
              );

    void prestep(const double& abss,
                 double& lon,
                 double& lat,
                 double& hgt,
                 int& ref);

    /**
     * @brief position
     * 获取当前位置，原理同step
     * @param lon
     * @param lat
     * @param hgt
     * @param ref
     */
    void position(double& lon,
                  double& lat,
                  double& hgt,
                  int& ref
                  );

    /**
     * @brief attitude
     * 获取当前姿态，原理同step
     * @param roll
     * @param pitch
     * @param azimuth
     */
    void attitude(double& roll,
                  double& pitch,
                  double& azimuth);

    void prev_position(double& lon,
                  double& lat,
                  double& hgt,
                  int& ref);

    /**
     * @brief attitude
     * 获取当前姿态，原理同step
     * @param roll
     * @param pitch
     * @param azimuth
     */
    void prev_attitude(double& roll,
                  double& pitch,
                  double& azimuth);

    /**
     * @brief last_tangent_wps
     * 根据当前运行的最后的状态，构造切线航路点数据
     * 切线点是从倒数第二和倒数第一点共同构造出来两个点连线
     * @return
     */
    QJsonObject last_tangent_wps();

    /**
     * @brief last_wps
     * 将航路点最后一个点和一个目标点，共同构造一个小段的航路段
     * @param tgtlon
     * @param tgtlat
     * @param tgthgt
     * @param tgtref
     * @return
     */
    QJsonObject last_wps(const double tgtlon, const double tgtlat, const double tgthgt, const int tgtref);

    iagnt::TaskPackageBase *major_course(bool& ok);
    iagnt::TaskPackageBase *current_course(bool& ok);
    iagnt::TaskPackageBase *get_course(const int& index, bool& ok);

    /**
     * @brief 更换航线的系列操作
     */
    void clear_aux_course(const int& index);

    /**
     * @brief set_course
     *
     * @param index, update course index
     * @param wpkjo, the wpkjo
     */
    virtual void set_course(const int& index, const QJsonObject &wpkjo) = 0;

    /**
     * @brief set_course
     * @param index, update the course index
     * @param wps, the wpkjo
     */
    virtual void set_course(const int& index, const QList<arma::vec5>& wps) = 0;

    /**
     * @brief prepare_course
     * @param index, the course index
     */
    void prepare_course(const int& index);

    void shift_to_course(const int& index);

    void shift_back_to_major();

    bool has_course(const int& index);

    QList<int> get_course_indices() const;

    void init_transit(const int to_index);

    int major_course_index() const;

    int current_course_index() const;

    double current_total_distance(bool &ok);

    double summary_total_distance(bool &ok);

    virtual void reset_total_distance_if_using_closed_loop();

    /**
     * @brief is_overshot
     * 是否超过了设定的最终航点
     * @return
     */
    bool is_overshot();

    bool is_valid();

private:

    /**
     * @brief step
     * 给定速度单步执行，不断给出经度纬度高度，以及姿态数据
     * @param v，速度m/s
     * @param dt，按照体系推演的单步时间步长给定
     * @param lon
     * @param lat
     * @param hgt
     * @param ref
     * @param roll, 一般为0，暂时不考虑滚转
     * @param pitch, 一般不为0，其实是根据当前的lolahgt和上一次的lolahgt，做高差计算的
     * @param azimuth, 一般不为0，其实是根据当前的lolahgt和上一次的lolahgt，做方位差计算的
     */
    void _step(const double& v,
               const double& dt,
               double& lon,
               double& lat,
               double& hgt,
               int& ref,
               double& roll,
               double& pitch,
               double& azimuth
               );

    void _step_prev(double& lon,
               double& lat,
               double& hgt,
               int& ref,
               double& roll,
               double& pitch,
               double& azimuth
               );

    void _prestep(const double& abss,
                  double& lon,
                  double& lat,
                  double& hgt,
                  int& ref);

protected:

    DynamicsBase* dynamics_ = nullptr;

    /**
     * @brief major_course_index_
     */
    const int major_course_index_ = 0;

    /**
     * @brief current_course_index_
     */
    int current_course_index_ = 0;

    /**
     * @brief courses_
     */
    QHash<int, iagnt::TaskPackageBase*> courses_;



    //    /**
    //     * @brief dummy_task_package_
    //     */
    //    iagnt::LinearTaskPackage dummy_task_package_;

    /**
     * @brief transition_manager_
     */
    TransitionManagerBase* transition_manager_ = nullptr;

};

}


#endif // MISSIONMANAGERBASE_H
