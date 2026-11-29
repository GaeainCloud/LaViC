#include "iagnt_pathplanner_trailercar_v1.h"

iagnt_pathplanner_trailercar_v1::iagnt_pathplanner_trailercar_v1(QObject *parent)
    : iagnt::PathPlannerBase(parent)
{
    this->loadConfigFromJson(this->native_plugin_name_);
}

iagnt_pathplanner_trailercar_v1::~iagnt_pathplanner_trailercar_v1()
{
}

iagnt::PathPlannerBase *iagnt_pathplanner_trailercar_v1::create_plugin(QObject *parent)
{
    iagnt_pathplanner_trailercar_v1* t(new iagnt_pathplanner_trailercar_v1(parent));
    return t;
}

iagnt::PathPlanningResult iagnt_pathplanner_trailercar_v1::pathplan(const arma::vec5 &P,
                                                                              const arma::vec5 &PEX,
                                                                              const arma::vec5 &PBN,
                                                                              const arma::vec5 &PBNEX,
                                                                              const QList<arma::vec5>& BoundPoints)
{
    iagnt::PathPlanningResult result;
    return result;
}




