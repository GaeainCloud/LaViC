#include "iagnt_pathplanner_foo.h"

iagnt_pathplanner_foo::iagnt_pathplanner_foo(QObject *parent)
    : iagnt::PathPlannerBase(parent)
{
    this->loadConfigFromJson(this->native_plugin_name_);
}

iagnt_pathplanner_foo::~iagnt_pathplanner_foo()
{
}

iagnt::PathPlannerBase *iagnt_pathplanner_foo::create_plugin(QObject *parent)
{
    iagnt_pathplanner_foo* t(new iagnt_pathplanner_foo(parent));
    return t;
}

iagnt::PathPlanningResult iagnt_pathplanner_foo::pathplan(const arma::vec5 &P,
                                                          const arma::vec5 &PEX,
                                                          const arma::vec5 &PBN,
                                                          const arma::vec5 &PBNEX,
                                                          const QList<arma::vec5>& BoundPoints)
{
    return iagnt::PathPlanningResult();
}




