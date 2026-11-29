#include "EchoParams.h"
#include "MPARParam.h"

namespace mpar {


EchoParams::EchoParams(QObject *parent)
    : QObject(parent)
{

}

void EchoParams::initialize(const MPARParam *mparparam)
{

    // EchoParam.RadarLoss = MPARParam.TransLoss + MPARParam.RecLoss + MPARParam.PropLoss; % 综合损耗值，dB
    this->RadarLoss = mparparam->signalParam.TransLoss
                      + mparparam->signalParam.RecLoss
            + mparparam->signalParam.PropLoss;
}

void EchoParams::update(const double TransPower,
                        const double Carrier,
                        const double Range,
                        const double ObjectRCS,
                        const arma::vec3 &Gain,
                        const double RadarLoss)
{
    // Echo
    this->TransPower = TransPower;
    this->Carrier = Carrier;
    this->Range = Range;
    this->ObjectRCS = ObjectRCS;
    this->Gain = Gain;
    this->RadarLoss = RadarLoss;
}

}


