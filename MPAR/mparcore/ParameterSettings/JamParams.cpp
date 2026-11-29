#include "JamParams.h"
#include "MPARParam.h"

namespace mpar {
JamParams::JamParams(QObject *parent) : QObject(parent)
{

}

void JamParams::initialize(const MPARParam *mparparam)
{
    /**
    JamCalc.TransPower = JamParam.TransPower; % 发射功率，W
    JamCalc.Carrier = JamParam.JammerRF; % 载波频率，Hz
    JamCalc.Range = TargetPos(1); % 当前时刻目标(自卫式干扰)距离，m
    JamCalc.TxGain = JamParam.TransGain; % 干扰机天线发射增益值，dB
    JamCalc.Gain = Gain; % [注意]：这里的增益值是一个三维的列向量，因为考虑的是自卫式干扰，增益值可以直接使用
    JamCalc.Br = TxSig.BW/JamParam.FMBandwidth; % 干扰带宽失配因子
    JamCalc.JamLoss = JamParam.TransLoss + RadarParam.RecLoss + JamParam.PropLoss; % 综合损耗值，叠加了雷达接收损耗
     *
     */

    TransPower = mparparam->jammerParam.TransPower; // 发射功率，W
    Carrier = mparparam->jammerParam.JammerRF; // 载波频率，Hz
    TxGain = mparparam->jammerParam.TransGain; // 干扰机天线发射增益值，dB

    Br = mparparam->TxSigPattern_->BW / mparparam->jammerParam.FMBandwidth; // 干扰带宽失配因子
    JamLoss = mparparam->jammerParam.TransLoss + mparparam->signalParam.RecLoss + mparparam->jammerParam.PropLoss; // 综合损耗值，叠加了雷达接收损耗
}

void JamParams::update(const double TransPower,
                       const double Carrier,
                       const double Range,
                       const double ObjectRCS,
                       const double TxGain,
                       const arma::vec3 &Gain,
                       const double Br,
                       const double JamLoss)
{
    this->TransPower = TransPower;
    this->Carrier = Carrier;
    this->Range = Range;
    this->ObjectRCS = ObjectRCS;
    this->TxGain = TxGain;
    this->Gain = Gain;
    this->Br = Br;
    this->JamLoss = JamLoss;
}
}


