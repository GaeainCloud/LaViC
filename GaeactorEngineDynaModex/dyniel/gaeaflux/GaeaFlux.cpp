#include "GaeaFlux.h"
#include <QSettings>

namespace gaeaflux
{


GaeaFlux &GaeaFlux::getInstance()
{
    // use Myers singleton pattern
    static GaeaFlux instance;

    return instance;
}



void GaeaFlux::set_flux_sent_integer_params_callback(FLUX_SENT_INTEGER_PARAMS_CALLBACK _flux_sent_integer_params_callback)
{
    m_flux_sent_integer_params_callback = std::move(_flux_sent_integer_params_callback);
}

void GaeaFlux::set_flux_sent_double__params_callback(FLUX_SENT_DOUBLE__PARAMS_CALLBACK _flux_sent_double__params_callback)
{
    m_flux_sent_double__params_callback = std::move(_flux_sent_double__params_callback);

}


void GaeaFlux::fluxSend(const QString& agentIdSnd,
                        const QString& agentIdRcv,
                        const QString& current_varname,
                        const QString& target_varname,
                        const double params)
{
    if(m_flux_sent_double__params_callback)
    {
        m_flux_sent_double__params_callback(agentIdSnd,
                                            agentIdRcv,
                                            current_varname,
                                            target_varname,
                                            params);
    }
    else
    {
        emit sig_flux_sent_double__params(agentIdSnd,
                                          agentIdRcv,
                                          current_varname,
                                          target_varname,
                                          params);
    }
}

void GaeaFlux::fluxSend(const QString& agentIdSnd,
                        const QString& agentIdRcv,
                        const QString& current_varname,
                        const QString& target_varname,
                        const int params)
{
    if(m_flux_sent_integer_params_callback)
    {
        m_flux_sent_integer_params_callback(agentIdSnd,
                                            agentIdRcv,
                                            current_varname,
                                            target_varname,
                                            params);
    }
    else
    {
        emit sig_flux_sent_integer_params(agentIdSnd,
                                          agentIdRcv,
                                          current_varname,
                                          target_varname,
                                          params);
    }
}


GaeaFlux::GaeaFlux()
    : m_flux_sent_double__params_callback (nullptr)
    , m_flux_sent_integer_params_callback(nullptr)
{
    // get settings from lavic.ini file
    QSettings settings("lavic.ini", QSettings::IniFormat);

    // initialize the singleton with atomic operation
    this->initialized_ = true;
}



}
