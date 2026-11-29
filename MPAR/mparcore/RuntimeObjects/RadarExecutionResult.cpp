#include "RadarExecutionResult.h"
#include "RouteFusionSingleton.h"

namespace mpar {

RadarExecutionResult::RadarExecutionResult(QObject *parent)
    : QObject(parent)
    , OriginalPointList_(new OriginalPointList(this))
{

}

void RadarExecutionResult::reset()
{
    uuid_ = 1;
    OriginalPointList_->purgeOriginalPointList();
    Sig = arma::mat();
    Eva = arma::vec8();
    Usage = 0;
}

}


