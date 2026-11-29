#include "RadarExecutionResultSingleton.h"
#include "RadarExecutionResult.h"
#include "RouteFusionSingleton.h"

namespace mpar {

QHash<BeamRequestOptions, RadarExecutionResult*> RadarExecutionResultSingleton::RadarExecutionResults_;
std::atomic_bool RadarExecutionResultSingleton::initialized_ = false;
moodycamel::ConcurrentQueue<arma::mat> RadarExecutionResultSingleton::queueSig;

RadarExecutionResultSingleton &RadarExecutionResultSingleton::instance()
{
    static RadarExecutionResultSingleton instance;
    if (!initialized_) {
        RadarExecutionResults_.insert(BEAM_REQ_SRB, new RadarExecutionResult());
        RadarExecutionResults_.insert(BEAM_REQ_CRB, new RadarExecutionResult());
        RadarExecutionResults_.insert(BEAM_REQ_TRB, new RadarExecutionResult());
        RadarExecutionResults_.insert(BEAM_REQ_RRB, new RadarExecutionResult());
        RadarExecutionResults_.insert(BEAM_REQ_VRB, new RadarExecutionResult());
        RadarExecutionResults_.insert(BEAM_REQ_LRB, new RadarExecutionResult());
        RadarExecutionResults_.insert(BEAM_REQ_IRB, new RadarExecutionResult());
        initialized_ = true;
    }
    return instance;
}

RadarExecutionResult *RadarExecutionResultSingleton::getRadarExecutionResult(BeamRequestOptions option)
{
    return this->RadarExecutionResults_[option];
}

const QList<OriginalPoint *> RadarExecutionResultSingleton::getRadarExecutionOriginalListTotal()
{
    QList<OriginalPoint *> templist;
    auto build_templist = [this, &templist](BeamRequestOptions option){
        auto result = getRadarExecutionResult(option);
        auto points = result->OriginalPointList_->getOriginalPoints();
        templist.append(points);
    };

    build_templist(BEAM_REQ_SRB);
    build_templist(BEAM_REQ_CRB);
    build_templist(BEAM_REQ_TRB);
    build_templist(BEAM_REQ_LRB);
    build_templist(BEAM_REQ_RRB);
    build_templist(BEAM_REQ_VRB);
    build_templist(BEAM_REQ_IRB);

    return templist;
}

void RadarExecutionResultSingleton::enqueueSigEnvelope()
{
    auto result = getRadarExecutionResult(BEAM_REQ_CRB);
    queueSig.enqueue(result->Sig);
}

void RadarExecutionResultSingleton::enqueueSigEnvelope(const arma::mat &Sig)
{
    queueSig.enqueue(Sig);
}

bool RadarExecutionResultSingleton::tryDequeueSigEnvelope(arma::mat &Sig)
{
    return queueSig.try_dequeue(Sig);
}

int RadarExecutionResultSingleton::queueSize()
{
    return queueSig.size_approx();
}




}

