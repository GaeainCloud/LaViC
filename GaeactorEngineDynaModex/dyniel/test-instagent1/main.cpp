#include <iostream>
#include <QCoreApplication>
#include <QDateTime>
#include <QHash>
#include <QDebug>

#include "Instagent.h"
#include "InstagentGlobals.h"
#include "AosKernelCommon.h"

#include <QDateTime>

#include "matplot/matplot.h"

#include "Instagent.h"
#include "SphericalAngle.h"
#include "DynamicsBase.h"

#include <iomanip>

#include "ResourceSchedulerFactory.h"
#include "InstagentWaypointPack.h"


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

    iagnt::Instagent instg;

    iagnt::InstagentKeys c;
    QJsonObject jo;
    jo[c.key_recoveryProperty] = iagnt::InstagentRecoveryTransport;


//#define example_missile
#ifdef example_missile
 // missile
    QJsonArray wpja;
    wpja.append(QJsonArray({        119.56063151650466,
                            25.459990423800107,
                            0,
                            0,
                            0.0}));
    wpja.append(QJsonArray({            119.73098022803481,
                            25.346937530546626,
                            350,
                            0,
                            100.0}));

    wpja.append(QJsonArray({            119.89089942661326,
                            25.20547271915015,
                            500,
                            0,
                            200.0}));
    wpja.append(QJsonArray({            120.05429512951054,
                            25.019747373748032,
                            300,
                            0,
                            350.0}));
    wpja.append(QJsonArray({120.21769083240542,
                            24.811653417247385,
                            260,
                            0,
                            500.0}));
    wpja.append(QJsonArray({                        120.47842865617537,
                            24.505183789475637,
                            100,
                            0,
                            600.0}));
    wpja.append(QJsonArray({                        120.71135444541119,
                            24.26770888018696,
                            10,
                            0,
                            700.0}));
#endif

#define example_fixed_waypoints
#ifdef example_fixed_waypoints
    QString sourcejastr = R"(
        [
            {
                "wpsCore" :           [
                    119.2853900055863,
                    25.330854169607704,
                    0,
                    1,
                    0
                ]
            },
            {
                "wpsCore" :               [
                    119.62912911011483,
                    25.51636738246745,
                    500,
                    1,
                    35
                ]
            },
            {
                "wpsCore" :           [
                    120.07347478182248,
                    25.75823899550832,
                    1000,
                    1,
                    200
                ]
            },
            {
                "wpsCore" :           [
                    120.20761687139458,
                    25.83372319758017,
                    1000,
                    1,
                    300
                ]
            },
            {
                "wpsCore" :           [
                    120.68130612519593,
                    25.391461296796408,
                    1000,
                    1,
                    400
                ]
            },
            {
                "wpsCore" :           [
                    120.54297209532439,
                    25.285378896248858,
                    1000,
                    1,
                    500
                ]
            },
           {
                "wpsCore" :           [
                    120.27049597588177,
                    25.103307461926036,
                    1000,
                    1,
                    600
                ]
            },
            {
                "wpsCore" :         [
                    119.84291806537095,
                    24.818277917715122,
                    1000,
                    1,
                    700
                ]
            },
            {
                "wpsCore" :           [
                    119.20155119960407,
                    24.38759408788927,
                    1000,
                    1,
                    800
                ]
            }
        ]
    )";

    QJsonArray sourceja = aos::AosKernelCommon::string_to_json_array(sourcejastr);
//    QJsonArray wpja;
//    std::cout << "size : " << sourceja.size() << std::endl;
//    for (auto isj = 0, nsj = sourceja.size(); isj < nsj; ++isj) {
//        auto arr = sourceja.at(isj);
//        wpja.append(arr);
//    }
#endif

    QJsonArray wpja2;
    iagnt::SplineTaskPackage::refine_corners(sourceja, wpja2);
    auto wpkjoxx = iagnt::InstagentWaypointPack::build_default_wpk_by_agent(&instg,
                                                                          "TargetWpk",
                                                                          iagnt::wps_usage_rootinit,
                                                                          iagnt::POSITION_FRAME_ABS_LLA,
                                                                          wpja2);




    QJsonArray wpkja;
    wpkja.append(wpkjoxx);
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
        mssnjo1[dyncfg.key_dynKeyword] = "PursuerMission";
        mssnjo1[dyncfg.key_dynAsDefault] = true;
        mssnjo1[dyncfg.key_dynSettings] = QJsonObject();
        mssnja.append(mssnjo1);

        jo[c.key_missionableDynamics] = mssnja;
    }

    jo[c.key_operatable] = true;
    jo[c.key_initDynamics] = "PursuerMission";

    instg.from_json(jo);

    QStringList errors;
    instg.prepare(errors);

    {
        // output agent JSON file
        QJsonObject agentjson;
        instg.to_json(agentjson);
        aos::AosKernelCommon::write_json_file_object("./test-instagent1.json", agentjson);
    }

//#define out_geojson
#define out_matplot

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


    QString aux_wpja_str = R"(

        [
            [
              119.82588749907842,
              24.587734035902187,
1200,
1,
0
            ],
            [
              119.55439911100399,
              24.248289381060687,
1200,
1,
300
            ],
            [
              120.51068656750476,
              23.644657964876984,
1200,
1,
600
            ],
            [
              120.75786256261654,
              24.01161772117277,
1200,
1,
900
            ],
            [
              119.82588749907842,
              24.587734035902187,
1200,
1,
1200
            ],
            [
              119.82588749907842,
              24.587734035902187,
1200,
1,
1500
            ]
        ]
    )";

    {
        auto wpjatemp = aos::AosKernelCommon::string_to_json_array(aux_wpja_str);
        QJsonArray wpjatemp2;
        iagnt::InstagentWaypointEx twp;
        for (auto iw = 0, nw = wpjatemp.size(); iw < nw; ++iw) {
            auto atemp = wpjatemp.at(iw).toArray();
            assert(atemp.size() == 5);
            arma::vec5 atempvec;
            for (auto ia = 0, na = atemp.size(); ia < na; ++ia) {
                auto avalue = atemp.at(ia).toDouble();
                atempvec(ia) = avalue;
            }
            twp.from_arma(atempvec);
            QJsonObject wpjotemp;
            twp.to_json_object(wpjotemp);
            wpjatemp2.append(wpjotemp);
        }
        aux_wpja_str = aos::AosKernelCommon::json_array_to_string(wpjatemp2);
    }

    auto aux_wpja =  aos::AosKernelCommon::string_to_json_array(aux_wpja_str);
    auto aux_crs_index = 2;
    auto aux_wpja2 = aux_wpja;

    {
        iagnt::InstagentKeys c;
        QJsonObject wpjo2;
        wpjo2[c.key_waypoints] = aux_wpja2;
        QElapsedTimer t;
        t.start();
        iagnt::SplineTaskPackage::refine_corners(aux_wpja, aux_wpja2);

        auto dyn_cur = instg.current_dynamics_or_null();
        if (dyn_cur) {
            dyn_cur->prepare_mode(aux_crs_index, wpjo2);
        }
//        instg.set_aux_course(aux_crs_index, wpjo2);
//        instg.prepare_course(aux_crs_index);
        std::cout << "working freq(Hz): " << (std::pow(10.0, 9) / t.nsecsElapsed()) << std::endl;
    }


    const double tmax = 1000.0;
//    const double dt = 5.0;

    double lon = 0.0;
    double lat = 0.0;
    double hgt = 0.0;
    int ref = 0;
    {
//        QElapsedTimer t;
//        t.start();
        auto tic = QDateTime::currentMSecsSinceEpoch();
#ifdef out_matplot
        std::vector<double> lons;
        std::vector<double> lats;
        std::vector<double> hgts;
#endif

        instg.set_speed(600);
        instg.set_runtime_delta_t(5.0);
        const auto dt = instg.runtime_delta_t();

        auto transit_once = false;
        auto transit_twice = false;
        for (auto t = 0; t < tmax; t += dt) {

            // time traversal, pumping positions
            // use iceoryx to zero-copy and transfer to data consumer
            double roll = 0.0;
            double pitch = 0.0;
            double azimuth = 0.0;
            instg.step(lon, lat, hgt, ref, roll, pitch, azimuth);

            if (hgt < 0) {
                break;
            }

            if (t > 500 && !transit_once) {
//                instg.init_transit(aux_crs_index);
                auto dyn0 = instg.current_dynamics_or_null();
                if (dyn0) {
                    dyn0->shift_mode(aux_crs_index);
                }
                transit_once = true;
            }

            if (t > 900 && !transit_twice) {
//                instg.init_transit(instg.major_course_index());
                auto dyn0 = instg.current_dynamics_or_null();
                if (dyn0) {
                    auto major_crs_idx = dyn0->get_mode_default();
                    dyn0->shift_mode(major_crs_idx);
                }
                transit_twice = true;
            }

#ifdef out_geojson
            coords.append(QJsonArray() << lon << lat << hgt);
#endif

#ifdef out_matplot
            lons.push_back(lon);
            lats.push_back(lat);
            hgts.push_back(hgt);
#endif

        }

        auto toc = QDateTime::currentMSecsSinceEpoch();

        std::cout << "stepping freq(Hz): " << ((tmax / dt) * std::pow(10.0, 3) / fabs(toc - tic)) << std::endl;

#ifdef out_matplot
        auto l = matplot::plot3(lons, lats, hgts);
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

    {
#define out_projgeojson
#ifdef out_projgeojson
        QString projjstr = R"(

    {
      "type": "FeatureCollection",
      "features": [
        {
          "type": "Feature",
          "properties": {},
          "geometry": {
            "coordinates": [
            ],
            "type": "Polygon"
          }
        }
      ]
    }

    )";

        QJsonObject projjson  = aos::AosKernelCommon::string_to_json_object(projjstr);
        QJsonArray coords;
        QJsonArray coords2;
        std::cout << "proj: " << std::endl;
#endif


        ifldmd::SpherialAngleHorizontalBorderParameters condparams;
        ifldmd::SpherialAngleVerticalBorderParameters condparams2;
        ifldmd::SphericalAngle sa(nullptr);
        sa.init_dpitch_and_dazimuth(65, 55, 0);

        std::vector<arma::vec2> polygon;
        QList<arma::vec2> polygon2;

        {

            auto ticprj = QDateTime::currentMSecsSinceEpoch();
            const auto count = 1;
            for (auto j = 0; j < count; ++j) {
                sa.project_vertically_scan_horizontally(103.1234567,  // longitude
                                                        30.1234567,   // latitude
                                                        700,          // height
                                                        0,            // reference
                                                        5000,         // radius
                                                        175,          // spherical angle pitch   视平面中心俯仰角
                                                        355,          // spherical angle azimuth 视平面中心方位角
                                                        polygon,      // generate polygon
                                                        condparams
                                                        );
                sa.project_vertically_scan_vertically(103.1234567,  // longitude
                                                      30.1234567,   // latitude
                                                      700000,          // height
                                                      1,            // reference
                                                      5000,         // radius
                                                      90,          // spherical angle pitch   视平面中心俯仰角
                                                      215,          // spherical angle azimuth 视平面中心方位角
                                                      polygon2,      // generate polygon
                                                      condparams2);
            }
            auto tocprj = QDateTime::currentMSecsSinceEpoch();
            std::cout << "projection freq(Hz): " << (count * std::pow(10.0, 3) / fabs(tocprj - ticprj)) << std::endl;
        }


        for (size_t j = 0, nj = polygon.size(); j < nj; ++j) {

            double projlon = static_cast<double>(polygon.at(j)(0));
            double projlat = static_cast<double>(polygon.at(j)(1));

#ifdef out_projgeojson
            std::cout << "------" << std::endl;
            std::cout << std::setprecision(10) << projlon << "/" << projlat << std::endl;
            coords.append(QJsonArray() << projlon << projlat);
#endif
        }



#ifdef out_projgeojson
        {
            // output geojson to display and debug
            auto fja = projjson["features"].toArray();
            auto fjo = fja[0].toObject();
            auto gjo = fjo["geometry"].toObject();
            auto gja = gjo["coordinates"].toArray();
            gja.append(coords);
            gjo["coordinates"] = gja;
            fjo["geometry"] = gjo;
            fja[0] = fjo;
            projjson["features"] = fja;
            aos::AosKernelCommon::write_json_file_object("./projjson.json", projjson);
        }
#endif



        for (auto j = 0, nj = polygon2.size(); j < nj; ++j) {

            double projlon = static_cast<double>(polygon2.at(j)(0));
            double projlat = static_cast<double>(polygon2.at(j)(1));

#ifdef out_projgeojson
            std::cout << "------2" << std::endl;
            std::cout << std::setprecision(10) << projlon << "/" << projlat << std::endl;
            coords2.append(QJsonArray() << projlon << projlat);
#endif
        }

#ifdef out_projgeojson
        {
            // output geojson to display and debug
            auto fja = projjson["features"].toArray();
            auto fjo = fja[0].toObject();
            auto gjo = fjo["geometry"].toObject();
            auto gja = QJsonArray(); // gjo["coordinates"].toArray();
            gja.append(coords2);
            gjo["coordinates"] = gja;
            fjo["geometry"] = gjo;
            fja[0] = fjo;
            projjson["features"] = fja;
            aos::AosKernelCommon::write_json_file_object("./projjson2.json", projjson);
        }
#endif

    }

    {
        // test plugin loading
        auto rschdlr = iagnt::ResourceSchedulerFactory::build_rscheduler_or_null("iagnt_rscheduler_parkingpath", &instg, qApp);
        assert(rschdlr);
    }


    //dc.terminate();
    return 0; //app.exec();
}
