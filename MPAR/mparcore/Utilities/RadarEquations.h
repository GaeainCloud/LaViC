#ifndef RADAREQUATIONS_H
#define RADAREQUATIONS_H

#include <iostream>
#include <armadillo>
#include "mpar_export_globals.h"

namespace mpar {

class EchoParams;
class MPAR_EXPORT RadarEquations
{
public:
    RadarEquations();

    /**
     * @brief ReceiveEchoPowerCalculate
     *
     * %ReceiveEchoPowerCalculate     计算目标回波功率
        %输入参数：
        %   param       输入计算参数，详见结构体定义
        %输出参数：
        %   RxPower     计算得到的三通道功率取值
        %   RxGain      三通道的接收增益值(用于信号正负号判决)

     */
    static void ReceiveEchoPowerCalculate(const EchoParams* echo,
                                          arma::vec3& PxPower,
                                          arma::vec3& RxGain);

    /**
     * @brief Marcumsq
     *
        % This function uses Parl's method to compute PD
        % Inputs
            % a    == sqrt(2.0 * 10^(.1*snr))
            % b    == sqrt(-2.0 * log(10^(-nfa)));
        %
        %Output
            % PD  == single pulse probability of dtection
        % max_test_value = 5000.;
     * @param snr
     * @param nfa
     * @return
     */
    static double Marcumsq(double snr,
                           double nfa);
};


}


#endif // RADAREQUATIONS_H
