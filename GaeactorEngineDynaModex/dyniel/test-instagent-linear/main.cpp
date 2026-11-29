#include <iostream>
#include <QCoreApplication>
#include <QDateTime>
#include <QHash>
#include <QDebug>

#include "Instagent.h"
#include "InstagentWaypointPack.h"
#include "InstagentGlobals.h"
#include "AosKernelCommon.h"
#include "InstagentCommon.h"

#include <QDateTime>

#include "matplot/matplot.h"

#include "Instagent.h"
#include "SphericalAngle.h"

#include <iomanip>

#include "DynamicsBase.h"

    int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    int i;
    std::cin >> i;

    auto build_json_array = [](QJsonArray& wpja, QJsonArray wp5){
        QJsonObject jo;
        jo["wpsCore"] = wp5;
        wpja.append(jo);
    };

    iagnt::Instagent instg_target;

    iagnt::InstagentKeys c;
    {
        QJsonObject jo;
        jo[c.key_recoveryProperty] = iagnt::InstagentRecoveryTransport;


#define example_missile
#ifdef example_missile
        // missile
        QJsonArray wpja;
        build_json_array(wpja, {119.56063151650466,
                                25.459990423800107,
                                0,
                                0,
                                0.0});
        build_json_array(wpja, {119.73098022803481,
                                25.346937530546626,
                                350,
                                0,
                                100.0});
        build_json_array(wpja, {119.89089942661326,
                                25.20547271915015,
                                500,
                                0,
                                200.0});
        build_json_array(wpja, {120.05429512951054,
                                25.019747373748032,
                                300,
                                0,
                                350.0});
        build_json_array(wpja, {120.21769083240542,
                                24.811653417247385,
                                260,
                                0,
                                500.0});
        build_json_array(wpja, {120.47842865617537,
                                24.505183789475637,
                                100,
                                0,
                                600.0});
        build_json_array(wpja, {120.71135444541119,
                                24.26770888018696,
                                10,
                                0,
                                700.0});

#endif

        auto wpkjo = iagnt::InstagentWaypointPack::build_default_wpk_by_agent(&instg_target,
                                                                             "TargetWpk",
                                                                             iagnt::wps_usage_rootinit,
                                                                             iagnt::POSITION_FRAME_ABS_LLA,
                                                                             wpja);

        aos::AosKernelCommon::write_json_file_object("./wpk-example.json", wpkjo);

        QJsonArray wpkja;
        wpkja.append(wpkjo);
        jo[c.key_waypoints] = wpkja;
        jo[c.key_locatable] = false;
        jo[c.key_missionable] = true;
        jo[c.key_navigatable] = false;
        jo[c.key_freelanceable] = false;

        {
            iagnt::InstagentDynamicsKeys dyncfg;
            QJsonArray mssnja;

            QJsonObject mssnjo1;
            mssnjo1[dyncfg.key_dynPluginName] = "iagnt_dynamics_linear_trajectory";
            mssnjo1[dyncfg.key_dynKeyword] = "TargetMission";
            mssnjo1[dyncfg.key_dynAsDefault] = true;
            mssnjo1[dyncfg.key_dynSettings] = QJsonObject();
            mssnja.append(mssnjo1);

            jo[c.key_missionableDynamics] = mssnja;
        }

        jo[c.key_initDynamics] = "TargetMission";

        jo[c.key_operatable] = true;

        iagnt::AgentStopConditionKeys sc;
        QJsonObject stopjo;
        stopjo[sc.key_stopCondType] = 0;
        stopjo[sc.key_vicinityDist] = 150;
        jo[c.key_stopCond] = stopjo;

        instg_target.from_json(jo);

        QStringList errors;
        instg_target.prepare(errors);

        aos::AosKernelCommon::write_json_file_object("./dyn_target.json", jo);
    }


    iagnt::Instagent instg_pursuer;
    {
        QJsonObject jo;
        jo[c.key_recoveryProperty] = iagnt::InstagentRecoveryTransport;

        iagnt::AgentStopConditionKeys sc;
        QJsonObject stopjo;
        stopjo[sc.key_stopCondType] = 0;
        stopjo[sc.key_vicinityDist] = 150;
        jo[c.key_stopCond] = stopjo;


#define example_missile
#ifdef example_missile
        // missile
        QJsonArray wpja;
        build_json_array(wpja, {119.52063157750466,
                                24.339990423800107,
                                0,
                                0,
                                0.0});
        build_json_array(wpja, {119.62063159050466,
                                24.439990423800107,
                                80,
                                0,
                                100.0});
        build_json_array(wpja, {119.72062251650478,
                                24.65990423800107,
                                110,
                                0,
                                200.0});

//        wpja.append(QJsonObject()["wpsCore"] = QJsonArray({119.52063157750466,
//                                24.339990423800107,
//                                0,
//                                0,
//                                0.0}));
//        wpja.append(QJsonObject()["wpsCore"] = QJsonArray({119.62063159050466,
//                                24.439990423800107,
//                                80,
//                                0,
//                                100.0}));
//        wpja.append(QJsonObject()["wpsCore"] = QJsonArray({119.72062251650478,
//                                24.65990423800107,
//                                110,
//                                0,
//                                200.0}));

#endif


        auto wpkjo = iagnt::InstagentWaypointPack::build_default_wpk_by_agent(&instg_pursuer,
                                                                 "PursuerWpk",
                                                                 iagnt::wps_usage_rootinit,
                                                                 iagnt::POSITION_FRAME_ABS_LLA,
                                                                 wpja);
        QJsonArray wpkja;
        wpkja.append(wpkjo);
        jo[c.key_waypoints] = wpkja;

        jo[c.key_locatable] = false;
        jo[c.key_missionable] = true;
        jo[c.key_navigatable] = true;
        jo[c.key_freelanceable] = false;

        {
            iagnt::InstagentDynamicsKeys dyncfg;
            QJsonArray mssnja;

            QJsonObject mssnjo1;
            mssnjo1[dyncfg.key_dynPluginName] = "iagnt_dynamics_linear_trajectory";
            mssnjo1[dyncfg.key_dynKeyword] = "PursuerMission";
            mssnjo1[dyncfg.key_dynAsDefault] = true;
            mssnjo1[dyncfg.key_dynSettings] = QJsonObject();
            mssnja.append(mssnjo1);

            jo[c.key_missionableDynamics] = mssnja;
        }

        {
            iagnt::InstagentDynamicsKeys dyncfg;
            QJsonArray mssnja;

            QJsonObject mssnjo1;
            mssnjo1[dyncfg.key_dynPluginName] = "iagnt_dynamics_pronav";
            mssnjo1[dyncfg.key_dynKeyword] = "PursuerProNav";
            mssnjo1[dyncfg.key_dynAsDefault] = true;
            mssnjo1[dyncfg.key_dynSettings] = QJsonObject();
            mssnja.append(mssnjo1);

            jo[c.key_navigatableDynamics] = mssnja;
        }

        jo[c.key_operatable] = true;

        jo[c.key_initDynamics] = "PursuerMission";

        instg_pursuer.from_json(jo);

        QStringList errors;
        instg_pursuer.prepare(errors);

        aos::AosKernelCommon::write_json_file_object("./dyn_pursuer.json", jo);

    }


//#define out_geojson
#ifdef out_geojson
    QString jstr = R"(

    {
      "type": "FeatureCollection",
      "features": [
        {
          "type": "Feature",
          "properties": {},
          "geometry": {
            "coordinates": [
            ],
            "type": "LineString"
          }
        }
      ]
    }

    )";

    QJsonObject json  = aos::AosKernelCommon::string_to_json_object(jstr);
    QJsonArray coords;
#endif

#define out_matplot


    const double tmax = 1200.0;
    const double dt = 1;


    {
//        QElapsedTimer t;
//        t.start();
        auto tic = QDateTime::currentMSecsSinceEpoch();
#ifdef out_matplot
        std::vector<double> lons_tgt;
        std::vector<double> lats_tgt;
        std::vector<double> hgts_tgt;

        std::vector<double> lons_chs;
        std::vector<double> lats_chs;
        std::vector<double> hgts_chs;

#endif
        auto v_target = 180;
        instg_target.set_speed(v_target);
        instg_target.set_runtime_delta_t(dt);

        auto v_pursuer = 210;
        instg_pursuer.set_speed(v_pursuer);
        instg_pursuer.set_runtime_delta_t(dt);
        auto transit_once = false;

        for (double t = 0; t < tmax; t += dt) {

            // time traversal, pumping positions
            // use iceoryx to zero-copy and transfer to data consumer
            double lon_tgt = 0.0;
            double lat_tgt = 0.0;
            double hgt_tgt = 0.0;
            int ref_tgt = 0;
            double roll_tgt = 0.0;
            double pitch_tgt = 0.0;
            double azimuth_tgt = 0.0;
            instg_target.step(lon_tgt,
                              lat_tgt,
                              hgt_tgt,
                              ref_tgt,
                              roll_tgt,
                              pitch_tgt,
                              azimuth_tgt);

            double lon_chs = 0.0;
            double lat_chs = 0.0;
            double hgt_chs = 0.0;
            int ref_chs = 0;
            double simtimestamp = 0.0;
            double roll_chs = 0.0;
            double pitch_chs= 0.0;
            double azimuth_chs = 0.0;


            instg_pursuer.step(lon_chs, lat_chs, hgt_chs, ref_chs, roll_chs, pitch_chs, azimuth_chs);
            auto cur_dyn = instg_pursuer.current_dynamics_or_null();
            if  (cur_dyn && cur_dyn->is_navigating()) {
                auto exited = cur_dyn->navigate(dt, lon_tgt, lat_tgt, hgt_tgt, ref_tgt,simtimestamp);
                if (exited != iagnt::NavigationReturnIteratedGracefully) {
                    std::cout << "Exit since " << exited << std::endl;
                    break;
                }
            }


            if (t > 350 && !transit_once) {

                cur_dyn->load_handover_position_and_attitude();
                auto hpos = cur_dyn->handover_position();
                auto hatt = cur_dyn->handover_attitude();
                auto wpsjo = cur_dyn->build_runtime_last_tangent_waypoints();
                instg_pursuer.shift_dynamics_by_default_category(iagnt::DynamicsCategoryNavigatable);

                auto shift_dyn = instg_pursuer.current_dynamics_or_null();
                if (shift_dyn) {
                    shift_dyn->set_handover_position(hpos);
                    shift_dyn->set_handover_attitude(hatt);
                    shift_dyn->update_runtime_major_waypoints(wpsjo);
                    QStringList errors;
                    shift_dyn->prepare(errors);
                }
                transit_once = true;
            }

//            if (hgt_tgt < 0) {
//                break;
//            }

//            if (hgt_chs > 1000) {
//                break;
//            }



#ifdef out_geojson
            coords.append(QJsonArray() << lon << lat << hgt);
#endif

#ifdef out_matplot
            lons_tgt.push_back(lon_tgt);
            lats_tgt.push_back(lat_tgt);
            hgts_tgt.push_back(hgt_tgt);

            lons_chs.push_back(lon_chs);
            lats_chs.push_back(lat_chs);
            hgts_chs.push_back(hgt_chs);
#endif

        }  // end loop on time

        auto toc = QDateTime::currentMSecsSinceEpoch();

        std::cout << "stepping freq(Hz): " << ((tmax / dt) * std::pow(10.0, 3) / fabs(toc - tic)) << std::endl;

#ifdef out_matplot
        // auto l = matplot::plot3(lons_tgt, lats_tgt, hgts_tgt, lons_chs, lats_chs, hgts_chs);
        auto l1 = matplot::plot3(lons_tgt, lats_tgt, hgts_tgt);
        // plot l1 and l2 together
        matplot::hold(matplot::on);
        auto l2 = matplot::plot3(lons_chs, lats_chs, hgts_chs);
        // set l2 with dash dot line
        l2->line_style("-.");
        
        matplot::show();
#endif

#ifdef out_geojson
        // output geojson to display and debug
        auto fja = json["features"].toArray();
        auto fjo = fja[0].toObject();
        auto gjo = fjo["geometry"].toObject();
        gjo["coordinates"] = coords;
        fjo["geometry"] = gjo;
        fja[0] = fjo;
        json["features"] = fja;
        aos::AosKernelCommon::write_json_file_object("./splined.json", json);
#endif
    }



    //dc.terminate();
    return 0; //app.exec();
}
