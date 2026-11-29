#include <math.h>
#include <iostream>
#include <QString>
#include <QCoreApplication>
#include "PathPlannerPlugins.h"
#include "PathPlannerFactory.h"
#include "InstagentCommon.h"

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    int i;
    std::cin >> i;

    {
        auto pathplanner = iagnt::PathPlannerFactory::build_pathplanner_or_null("iagnt_pathplanner_trailorcar_v2",
                                                                                nullptr,
                                                                                nullptr);
        arma::vec5 P    {113.30446447271493, 23.39893540128618  ,0.0,0.0,0.0};
        arma::vec5 PEX  {113.30418835204142, 23.39899234802931  ,0.0,0.0,0.0};
        arma::vec5 PBN  {113.30560928712794, 23.399072073371684 ,0.0,0.0,0.0};
        arma::vec5 PBNEX{113.30532385901546, 23.39934826456343  ,0.0,0.0,0.0};
        //    arma::vec5 P    {113.30396940021087,
        //                     23.395405730134893,0.0,0.0,0.0};
        //    arma::vec5 PEX  {113.30394966816114,
        //                     23.395317640351696,0.0,0.0,0.0};
        //    arma::vec5 PBN  {113.30355943861352,
        //                     23.39627906604386,0.0,0.0,0.0};
        //    arma::vec5 PBNEX{113.30416268319443,
        //                     23.396094798436838,0.0,0.0,0.0};
        QList<arma::vec5> BoundPoints;
        iagnt::PathPlanningResult result = pathplanner->pathplan(P, PEX, PBN, PBNEX, BoundPoints);
        auto wpsja = iagnt::PathPlannerBase::pathplanningresult2waypointsjo(result);
        QJsonObject wpsjo;
        wpsjo["wps"] = wpsja;
        iagnt::InstagentCommon::write_json_file_object("./wpsjo.json", wpsjo);
    }

    return app.exec();
}
