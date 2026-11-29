#ifndef JAMPARAMS_H
#define JAMPARAMS_H

#include <QObject>
#include <armadillo>
#include "mpar_export_globals.h"

namespace mpar {

class MPARParam;
class MPAR_EXPORT JamParams : public QObject
{
    Q_OBJECT
public:
    explicit JamParams(QObject *parent = nullptr);

public:

    double TransPower = 0.0;
    double Carrier = 0.0;
    double Range = 0.0;
    double ObjectRCS = 0.0;
    double TxGain = 1.0;
    arma::vec3 Gain;
    double Br = 0.0;
    double JamLoss = 0.0;

public:

    void initialize(const MPARParam* mparparam);

    void update(const double TransPower,
                const double Carrier,
                const double Range,
                const double ObjectRCS,
                const double TxGain,
                const arma::vec3& Gain,
                const double Br,
                const double JamLoss);
};

}



#endif // JAMPARAMS_H
