#include "RadarEquations.h"
#include "ParameterSettings/EchoParams.h"

namespace mpar {

RadarEquations::RadarEquations()
{

}

void RadarEquations::ReceiveEchoPowerCalculate(const EchoParams *echo, arma::vec3 &PxPower, arma::vec3 &RxGain)
{
    /**
      C = 3.0e8; % 光速，m/s

        % 将发射功率转换为dB形式
        TransPower = 10.0*log10(param.TransPower);

        % 将波长转换为dB形式
        wl = C/param.Carrier;
        WaveLength = 10.0*log10(wl);

        % 将距离转换为dB形式
        Range = 10.0*log10(param.Range);

        % 将RCS转换为dB形式
        RCS = 10.0*log10(param.ObjectRCS);

        % 发射增益(和波束增益值)
        TxGain = 20.0*log10(param.Gain(1));

        % 方位差、俯仰差通道的接收增益值
        AzRxGain = 20.0*log10(abs(param.Gain(2))); % 注意：有可能是负值！
        ElRxGain = 20.0*log10(abs(param.Gain(3)));

        RxGain = [TxGain;AzRxGain;ElRxGain];

        % 计算到达雷达接收机前端的回波功率值(dB形式)
        Power = TransPower + TxGain + RxGain + 2*WaveLength + RCS - 30.0*log10(4*pi) - 4.0*Range - param.RadarLoss;

        % 转换为标准单位
        RxPower = zeros(3,1);
        for i = 1:3
            RxPower(i) = 10^(Power(i)/10.0);
        end

        RxGain = param.Gain; % 注意这里的接收增益值是带正负号的
     */

    const double C = 3.0e8; // 光速，m/s

    // 将发射功率转换为dB形式
    double TransPower = 10.0*log10(echo->TransPower);

    // 将波长转换为dB形式
    double wl = C/echo->Carrier;
    double WaveLength = 10.0*log10(wl);

    // 将距离转换为dB形式
    double Range = 10.0*log10(echo->Range);

    // 将RCS转换为dB形式
    double RCS = 10.0*log10(echo->ObjectRCS);

    // 发射增益(和波束增益值)
    double TxGain = 20.0*log10(echo->Gain(0));

    // 方位差、俯仰差通道的接收增益值
    double AzRxGain = 20.0*log10(std::abs(echo->Gain(1))); // 注意：有可能是负值！
    double ElRxGain = 20.0*log10(std::abs(echo->Gain(2)));

    RxGain = {TxGain, AzRxGain, ElRxGain};

    // 计算到达雷达接收机前端的回波功率值(dB形式)
    arma::vec3 Power = TransPower + TxGain + RxGain + 2*WaveLength + RCS - 30.0*log10(4*arma::datum::pi) - 4.0*Range - echo->RadarLoss;

    // 转换为标准单位
    for (int i = 0; i < 3; i++) {
        PxPower(i) = std::pow(10, Power(i)/10.0);
    }

    RxGain = echo->Gain; // 注意这里的接收增益值是带正负号的

}

double RadarEquations::Marcumsq(double snr, double nfa)
{
    /**
        a = sqrt(2.0 * 10^(0.1*snr));
        b = sqrt(-2.0 * log(10^(-nfa)));

        if (a < b)
        alphan0 = 1.0;
        dn = a ./ b;
        else
        alphan0 = 0.;
        dn = b ./ a;
        end
        alphan_1 = 0.;
        betan0 = 0.5;
        betan_1 = 0.;
        D1 = dn;
        n = 0;
        ratio = 2.0 ./ (a .* b);
        r1 = 0.0;
        betan = 0.0;
        alphan = 0.0;
        while betan < 1000.,
            n = n + 1;
            alphan = dn + ratio .* n .* alphan0 + alphan_1;
            betan = 1.0 + ratio .* n .* betan0 + betan_1;
            alphan_1 = alphan0;
            alphan0 = alphan;
            betan_1 = betan0;
            betan0 = betan;
            dn = dn .* D1;
        end
        PD = (alphan0 / (2.0 * betan0)) * exp( -(a-b).^2 / 2.0);
        if ( a >= b)
            PD = 1.0 - PD;
        end
     * 
     */

    double a = std::sqrt(2.0 * std::pow(10, 0.1*snr));
    double b = std::sqrt(-2.0 * std::log(std::pow(10, -nfa)));

    double alphan0, dn;
    if (a < b) {
        alphan0 = 1.0;
        dn = a / b;
    } else {
        alphan0 = 0.;
        dn = b / a;
    }

    double alphan_1 = 0.;
    double betan0 = 0.5;
    double betan_1 = 0.;
    double D1 = dn;
    int n = 0;
    double ratio = 2.0 / (a * b);
    double r1 = 0.0;
    double betan = 0.0;
    double alphan = 0.0;
    while (betan < 1000.) {
        n = n + 1;
        alphan = dn + ratio * n * alphan0 + alphan_1;
        betan = 1.0 + ratio * n * betan0 + betan_1;
        alphan_1 = alphan0;
        alphan0 = alphan;
        betan_1 = betan0;
        betan0 = betan;
        dn = dn * D1;
    }

    double PD = (alphan0 / (2.0 * betan0)) * std::exp( -(a-b)*(a-b) / 2.0);
    if (a >= b) {
        PD = 1.0 - PD;
    }

    return PD;
}

}


