#ifndef RADAREXECUTIONRESULTSINGLETON_H
#define RADAREXECUTIONRESULTSINGLETON_H

#include <QHash>
#include "MPARGlobals.h"
#include <armadillo>
#include "mpar_export_globals.h"
#include "concurrentqueue.h"

namespace mpar {

class OriginalPoint;
class RadarExecutionResult;
class MPAR_EXPORT RadarExecutionResultSingleton
{
public:

    static RadarExecutionResultSingleton& instance();

    /**
     * @brief getRadarExecutionResult
     * @param option
     * @return
     */
    RadarExecutionResult* getRadarExecutionResult(BeamRequestOptions option);

    /**
     * @brief getRadarExecutionOriginalListTotal
     * @return
     */
    const QList<OriginalPoint *> getRadarExecutionOriginalListTotal();

    void enqueueSigEnvelope();
    void enqueueSigEnvelope(const arma::mat& Sig);
    bool tryDequeueSigEnvelope(arma::mat& Sig);
    int queueSize();

private:

    RadarExecutionResultSingleton() = default;
    ~RadarExecutionResultSingleton() = default;
    RadarExecutionResultSingleton(const RadarExecutionResultSingleton&) = delete;
    RadarExecutionResultSingleton& operator=(const RadarExecutionResultSingleton&) = delete;


private:

    /**
     * @brief RadarExecutionResult_
     */
    static QHash<BeamRequestOptions, RadarExecutionResult*> RadarExecutionResults_;

    static std::atomic_bool initialized_;

    static moodycamel::ConcurrentQueue<arma::mat> queueSig;
};

}



#endif // RADAREXECUTIONRESULTSINGLETON_H
