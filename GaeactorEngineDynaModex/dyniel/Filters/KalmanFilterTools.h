#ifndef KALMANFILTERTOOLS_H
#define KALMANFILTERTOOLS_H

#include <QObject>
#include <armadillo>

#include "Filters_export_globals.h"

namespace cgntvkf {

// 卡尔曼滤波器类
class FILTERS_EXPORT KalmanFilter : public QObject
{
    Q_OBJECT
private:
    // 状态向量
    arma::vec x;
    // 状态协方差矩阵
    arma::mat P;
    // 观测模型矩阵
    arma::mat H;
    // 过程模型矩阵
    arma::mat F;
    // 观测噪声协方差矩阵
    arma::mat R;
    // 过程噪声协方差矩阵
    arma::mat Q;

    double dt = 0.1;

public:

    KalmanFilter(double dt0, QObject* parent);
    void predict(const arma::vec& u);
    void update(const arma::vec& z);

    /**
     * @brief measure
     * @param z, 例如z0，z1是经纬度
     */
    void measure(const arma::vec& z);

    /**
     * @brief get_state
     * @return 例如获得经纬度估计值x1,x2
     */
    const arma::vec &get_state() const;
    double getDt() const;
    void setDt(double newDt);
};


// 假设系统具有以下非线性状态转移方程：
// x(t+1) = x(t) + v(t)*dt + noise
// y(t+1) = y(t) + u(t)*dt + noise
// 其中，(x, y)是位置，(v, u)是速度，dt是时间间隔，noise是过程噪声
// 观测模型为：
// z_x = x + noise
// z_y = y + noise
// 其中，(z_x, z_y)是观测到的位置，noise是观测噪声

class FILTERS_EXPORT ExtendedKalmanFilter : public QObject
{
    Q_OBJECT
private:
    // 状态向量 [x, y, v, u]'
    arma::vec x;
    // 状态协方差矩阵
    arma::mat P;
    // 观测噪声协方差矩阵
    arma::mat R;
    // 过程噪声协方差矩阵
    arma::mat Q;
    // 时间间隔
    double dt;

    // 计算状态转移雅可比矩阵
    arma::mat state_transition_jacobian(const arma::vec& x);

    // 计算观测雅可比矩阵
    arma::mat observation_jacobian(const arma::vec& x);

public:

    ExtendedKalmanFilter(double dt, QObject* parent);

    void predict(const arma::vec& u);
    void update(const arma::vec& z);
    void measure(const arma::vec& z);

    const arma::vec& get_state() const;
    double getDt() const;
    void setDt(double newDt);
};

}



#endif // KALMANFILTERTOOLS_H
