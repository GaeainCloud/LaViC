#include "KalmanFilterTools.h"



namespace cgntvkf {
//KalmanFilterTools::KalmanFilterTools(QObject *parent)
//    : QObject{parent}
//    , kf_(new KalmanFilter(0.1, this))
//{

//}

//KalmanFilter *KalmanFilterTools::kf() const
//{
//    return kf_;
//}

//ExtendedKalmanFilter *KalmanFilterTools::efk() const
//{
//    return efk_;
//}

KalmanFilter::KalmanFilter(double dt0, QObject *parent)
    : QObject(parent)
    , dt(dt0) {

    if (dt0 < 1E-20) {
        dt = 0.1;
    }
    // 初始化状态
    x.zeros(4);
    // 初始化状态协方差矩阵
    P.eye(4, 4) * 1000;
    // 初始化观测模型矩阵
    H << 1 << 0 << 0 << 0 << arma::endr
      << 0 << 1 << 0 << 0;
    // 初始化过程模型矩阵
    F << 1 << 0 << dt << 0 << arma::endr
      << 0 << 1 << 0 << dt << arma::endr
      << 0 << 0 << 1 << 0 << arma::endr
      << 0 << 0 << 0 << 1;
    // 设置观测噪声协方差矩阵
    R.eye(2, 2) * 1;
    // 设置过程噪声协方差矩阵
    Q.eye(4, 4) * 0.1;
}

void KalmanFilter::predict(const arma::vec &u) {
    // 预测下一状态
    x = F * x + u;
    // 更新状态协方差矩阵
    P = F * P * F.t() + Q;
}

void KalmanFilter::update(const arma::vec &z) {
    // 计算卡尔曼增益
    arma::mat K = P * H.t() * arma::inv(H * P * H.t() + R);
    // 更新状态
    x = x + K * (z - H * x);
    // 更新状态协方差矩阵
    P = (arma::eye(4, 4) - K * H) * P;
}

void KalmanFilter::measure(const arma::vec &z) {
    // 预测
    predict(arma::vec());
    // 校正
    update(z);
}

const arma::vec &KalmanFilter::get_state() const {
    return x;
}

double KalmanFilter::getDt() const
{
    return dt;
}

void KalmanFilter::setDt(double newDt)
{
    dt = newDt;
}

arma::mat ExtendedKalmanFilter::state_transition_jacobian(const arma::vec &x) {
    arma::mat F(4, 4, arma::fill::eye);
    F.submat(0, 2, 1, 3) = {dt, 0, 0, dt};
    return F;
}

arma::mat ExtendedKalmanFilter::observation_jacobian(const arma::vec &x) {
    arma::mat H(2, 4, arma::fill::eye);
    return H.head_cols(2);
}

ExtendedKalmanFilter::ExtendedKalmanFilter(double dt, QObject* parent)
    : QObject(parent), dt(dt) {
    x.zeros(4);
    P.eye(4, 4) * 1000;
    R.eye(2, 2) * 1;
    Q.eye(4, 4) * 0.1;
}

void ExtendedKalmanFilter::predict(const arma::vec &u) {
    // 计算状态转移雅可比矩阵
    arma::mat F = state_transition_jacobian(x);
    // 预测下一状态
    arma::vec dx = {u(0) * dt, u(1) * dt, u(0), u(1)};
    x = F * x + dx;
    // 更新状态协方差矩阵
    P = F * P * F.t() + Q;
}

void ExtendedKalmanFilter::update(const arma::vec &z) {
    // 计算观测雅可比矩阵
    arma::mat H = observation_jacobian(x);
    // 计算卡尔曼增益
    arma::mat K = P * H.t() * inv(H * P * H.t() + R);
    // 更新状态
    x = x + K * (z - H * x);
    // 更新状态协方差矩阵
    P = (arma::eye(4, 4) - K * H) * P;
}

void ExtendedKalmanFilter::measure(const arma::vec &z) {
    predict({0, 0});  // 假设没有控制输入
    update(z);
}

const arma::vec &ExtendedKalmanFilter::get_state() const {
    return x;
}

double ExtendedKalmanFilter::getDt() const
{
    return dt;
}

void ExtendedKalmanFilter::setDt(double newDt)
{
    dt = newDt;
}

}
