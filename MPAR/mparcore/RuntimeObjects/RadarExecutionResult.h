#ifndef RADAREXECUTIONRESULT_H
#define RADAREXECUTIONRESULT_H

#include <QObject>
#include <armadillo>
#include "MPARGlobals.h"
#include "mpar_export_globals.h"

namespace mpar {

class OriginalPointList;
class MPAR_EXPORT RadarExecutionResult : public QObject
{
    Q_OBJECT
public:
    explicit RadarExecutionResult(QObject *parent = nullptr);

public:

    UUID uuid_ = 1;

    OriginalPointList* OriginalPointList_ = nullptr;

    // 一次信息(包络检波信号，进行了归一化和dB操作)
    arma::mat Sig;

    // 评估结果值
    arma::vec Eva;

    int Usage = 0;

    void reset();

};

}



#endif // RADAREXECUTIONRESULT_H
