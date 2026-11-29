#ifndef GAEAFLUX_H
#define GAEAFLUX_H

#include <QObject>
#include <QJsonValue>
#include <QString>
#include <atomic>
#include "gaeaflux_export_global.h"

namespace gaeaflux {

/**
 * apply myers singleton pattern to the class
*/

class GAEAFLUX_EXPORT GaeaFlux : public QObject
{
    Q_OBJECT
public:

    typedef std::function<void (const QString&, const QString&, const QString&, const QString&, const double&)> FLUX_SENT_DOUBLE__PARAMS_CALLBACK;
    typedef std::function<void (const QString&, const QString&, const QString&, const QString&, const int&)>    FLUX_SENT_INTEGER_PARAMS_CALLBACK;

    static GaeaFlux& getInstance();
    ~GaeaFlux() = default;

    void fluxSend(const QString& agentIdSnd,
                  const QString& agentIdRcv,
                  const QString& topic,
                  const QString& subtopic,
                  const double params);

    void fluxSend(const QString& agentIdSnd,
                  const QString& agentIdRcv,
                  const QString& topic,
                  const QString& subtopic,
                  const int params);
private:
    GaeaFlux();
    GaeaFlux(const GaeaFlux&) = default;
    GaeaFlux &operator=(const GaeaFlux&) = default;

public:
    void set_flux_sent_double__params_callback(FLUX_SENT_DOUBLE__PARAMS_CALLBACK flux_sent_double__params_callback);
    void set_flux_sent_integer_params_callback(FLUX_SENT_INTEGER_PARAMS_CALLBACK flux_sent_integer_params_callback);


private:
         // initialization status of the singleton
    std::atomic<bool> initialized_ = false;


signals:

    void sig_flux_sent_double__params(const QString& agentIdSnd,
                                      const QString& agentIdRcv,
                                      const QString& topic,
                                      const QString& subtopic,
                                      const double& params);

    void sig_flux_sent_integer_params(const QString& agentIdSnd,
                                      const QString& agentIdRcv,
                                      const QString& topic,
                                      const QString& subtopic,
                                      const int& params);



private:
    FLUX_SENT_DOUBLE__PARAMS_CALLBACK m_flux_sent_double__params_callback;
    FLUX_SENT_INTEGER_PARAMS_CALLBACK m_flux_sent_integer_params_callback;
};


}
#endif // GAEAFLUX_H
