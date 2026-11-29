#include "SARParameters.h"

namespace sar {

SARParameters::SARParameters()
{

#if (defined(_WIN32)||defined(_WIN64)) /* WINDOWS */
#else /* UNIX */
    _M_PI = arma::datum::pi;

    Rc = 6e5;  // 景中心斜距
    Vr = 7560;  // 雷达有效速度
    Tr = 3e-6;  // 发射脉冲时宽
    Kr = 30e12;  // 距离调频率
    f0 = 3.2e9;  // 雷达工作频率
    deltaF = 200;  // 多普勒带宽
    Fr = 1e8;  // 距离向采样率
    Fa = 4000; // 500;  // 方位向采样率
    Na = 512; //512; //512;  // 距离线数
    Nr = 512; //512; //512;  // 距离线采样点数
    thetaC = 1.0 * _M_PI / 180.0;  // 波速中心斜视角
    R0 = Rc * cos(thetaC);  // 最短斜距
    etaC = -Rc * sin(thetaC) / Vr;  // 波束中心偏移时间
    c = 3e8;  // 光速
    lambda = c / f0;  // 波长
    fc = 2 * Vr * sin(thetaC) / lambda;  // 多普勒中心频率
    betaBW = deltaF * lambda / (2 * Vr * cos(thetaC));  // 方位向波束宽度
#endif
}

SARParameters::~SARParameters()
{

}

void SARParameters::update(double sat_hgt)
{
    // 通过高度更新景中心距离
    this->Rc = sat_hgt;
    this->R0 = sat_hgt * cos(thetaC);
    this->Vr = get_sat_speed_by_R0(sat_hgt);
    this->etaC = -Rc * sin(thetaC) / Vr;
    this->fc = 2 * Vr * sin(thetaC) / lambda;  // 多普勒中心频率
    this->betaBW = deltaF * lambda / (2 * Vr * cos(thetaC));  // 方位向波束宽度
}

double SARParameters::get_sat_speed_by_R0(double h)
{
    /**
        G = 6.674 * 10^(-11); % Gravitational constant, m^3 kg^-1 s^-2
        M = 5.972 * 10^24;    % Mass of Earth, kg
        R_earth = 6371 * 10^3; % Radius of Earth, m
        h = 600 * 10^3;       % Height of satellite, m
        % Orbital radius
        R = R_earth + h;

    % Orbital speed
            v = sqrt(G * M / R);

    % Display the result
            fprintf('The orbital speed of a satellite at 600 km altitude is %.2f km/s\n', v / 1000);
    *
    *
    */

    double G = 6.674e-11; // Gravitational constant, m^3 kg^-1 s^-2
    double M = 5.972e24;  // Mass of Earth, kg
    double R_earth = 6371e3; // Radius of Earth, m
    double R = R_earth + h; // Orbital radius
    double v = sqrt(G * M / R); // Orbital speed

    return v;
}

}


