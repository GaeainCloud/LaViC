#ifndef ECHOPARAMS_H
#define ECHOPARAMS_H

#include <QObject>
#include <armadillo>
#include "mpar_export_globals.h"

namespace mpar {

class MPARParam;
class MPAR_EXPORT EchoParams : public QObject
{
    Q_OBJECT
public:
    explicit EchoParams(QObject* parent);

    /**
     % 设置用于计算雷达回波功率值的参数
        EchoParam.TransPower = MPARParam.TransPower; % 发射功率，W
        EchoParam.Carrier = MPARParam.Carrier; % 载波频率，Hz
        EchoParam.Range = TarPos(1); % 当前时刻目标距离，m
        EchoParam.ObjectRCS = TargetRCS; % 目标的RCS取值，m^2
        EchoParam.Gain = Gain; % [注意]：这里的增益值是一个三维的列向量(代表三通道增益值，而且有正负号！)，而不是一个值！
        EchoParam.RadarLoss = MPARParam.TransLoss + MPARParam.RecLoss + MPARParam.PropLoss; % 综合损耗值，dB

    */

public:

    double TransPower = 0.0;
    double Carrier = 0.0;
    double Range = 0.0;
    double ObjectRCS = 0.0;
    arma::vec3 Gain;
    double RadarLoss = 0.0;

public:

    void initialize(const MPARParam* mparparam);

    void update(const double TransPower,
                const double Carrier,
                const double Range,
                const double ObjectRCS,
                const arma::vec3& Gain,
                const double RadarLoss);
};

}



#endif // ECHOPARAMS_H
