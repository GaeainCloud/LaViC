#ifndef SARPARAMETERS_H
#define SARPARAMETERS_H

#include "sar_export_globals.h"
#include <armadillo>

namespace sar {

class SAR_EXPORT SARParameters {
   public:
    SARParameters();
    ~SARParameters();
    /**
        Rc=6e5; %景中心斜距
        Vr=7560; %雷达有效速度
        Tr=3e-6; %发射脉冲时宽
        Kr=30e12; %距离调频率
        f0=3.2e9; %雷达工作频率
        deltaF=200; %多普勒带宽
        Fr=1e8; %距离向采样率
        Fa=500; %方位向采样率
        Na=512; %距离线数
        Nr=512; %距离线采样点数
        thetaC=1*pi/180; %波速中心斜视角
        R0=Rc*cos(thetaC); %最短斜距
        etaC=-Rc*sin(thetaC)/Vr; %波束中心偏移时间
        c=3e8; %光速
        lamda=c/f0; %波长
        fc=2*Vr*sin(thetaC)/lamda; %多普勒中心频率
        betaBW=deltaF*lamda/(2*Vr*cos(thetaC)); %方位向波束宽度
     *
     */
#if (defined(_WIN32)||defined(_WIN64)) /* WINDOWS */
    const double _M_PI = arma::datum::pi;

    double Rc = 6e5;  // 景中心斜距
    double Vr = 7560;  // 雷达有效速度
    double Tr = 3e-6;  // 发射脉冲时宽
    double Kr = 30e12;  // 距离调频率
    double f0 = 3.2e9;  // 雷达工作频率
    double deltaF = 200;  // 多普勒带宽
    double Fr = 1e8;  // 距离向采样率
    double Fa = 4000; // 500;  // 方位向采样率
    int Na = 512; //512; //512;  // 距离线数
    int Nr = 512; //512; //512;  // 距离线采样点数
    double thetaC = 1.0 * _M_PI / 180.0;  // 波速中心斜视角
    double R0 = Rc * cos(thetaC);  // 最短斜距
    double etaC = -Rc * sin(thetaC) / Vr;  // 波束中心偏移时间
    double c = 3e8;  // 光速
    double lambda = c / f0;  // 波长
    double fc = 2 * Vr * sin(thetaC) / lambda;  // 多普勒中心频率
    double betaBW = deltaF * lambda / (2 * Vr * cos(thetaC));  // 方位向波束宽度
#else /* UNIX */

    double _M_PI = 0;

    double Rc = 0;  // 景中心斜距
    double Vr = 0;  // 雷达有效速度
    double Tr = 0;  // 发射脉冲时宽
    double Kr = 0;  // 距离调频率
    double f0 = 0;  // 雷达工作频率
    double deltaF = 0;  // 多普勒带宽
    double Fr = 0;  // 距离向采样率
    double Fa = 0; // 500;  // 方位向采样率
    int Na = 0; //512; //512;  // 距离线数
    int Nr = 0; //512; //512;  // 距离线采样点数
    double thetaC = 0;  // 波速中心斜视角
    double R0 = 0;  // 最短斜距
    double etaC = 0;  // 波束中心偏移时间
    double c = 0;  // 光速
    double lambda = 0;  // 波长
    double fc = 0;  // 多普勒中心频率
    double betaBW = 0;  // 方位向波束宽度
#endif


    void update(double Rc);

    /**
     * @brief get_sat_speed_by_R0
     * @param R0 景中心距离，使用卫星高度，通过高度计算卫星速度
     * @return
     */
    double get_sat_speed_by_R0(double R0);
};

}   // namespace sar

#endif   // SARPARAMETERS_H
