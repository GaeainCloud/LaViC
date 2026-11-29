#include <math.h>
#include <cmath>
#include <iostream>
#include <QString>

#include "InstagentScript/ScriptEngineMIMORef.h"

#include "GaeaObjectSerializor.h"
#include "InstagentCommon.h"
#include "InstagentUtilities.h"

#include "SensorClusterCommon.h"

#include "InstagentWaypointPack.h"

struct Point {
    double x;
    double y;
    double z;
};

#define M_PI 3.141592653589793238462

/**
 * @brief get_intersection
 * @param xc, sphere center x
 * @param yc, sphere center y
 * @param zc, sphere center z
 * @param r
 * @param az
 * @param pch
 *
 *                 ^ z
 *                 |
 *                 |     y
 *                 |    /
 *                 |-------pitch (0-180)
 *                 |  /   |
 *                 | /    |
 *                 |/     |
 * ----------------o----------------->x
 *                /|      |
 *               / |      |
 *              /  |      |
 *             /   |-------
 *            /    |
 *                 |
 *
 *
 * @return intersection point coordinates
 */
Point get_intersection(double x, double y, double z, double r, double az, double pch) {
    if (az < 0 || az > 360) {
        throw "Invalid azimuth";
    }

    az = az * M_PI / 180;

    if (pch < 0 || pch > 360) {
        throw "Invalid pitch";
    }

    pch = pch * M_PI / 180;
    pch = pch >= M_PI ? 2 * M_PI - pch : pch;

    az = fmod(az, 2*M_PI);
    pch = fmod(pch, M_PI);

    double dx = sin(pch) * cos(az);
    double dy = sin(pch) * sin(az);
    double dz = cos(pch);

    double cx = 0 - x;
    double cy = 0 - y;
    double cz = 0 - z;

    double a = dx*dx + dy*dy + dz*dz;
    double b = 2*(cx*dx + cy*dy + cz*dz);
    double c = cx*cx + cy*cy + cz*cz - r*r;

    double d = b*b - 4*a*c;

    if (d < 0) {
        Point p;
        p.x = NAN;
        p.y = NAN;
        p.z = NAN;
        return p;
    }

    double t1 = (-b + sqrt(d)) / (2*a);
    Point p;
    p.x = x + t1*dx;
    p.y = y + t1*dy;
    p.z = z + t1*dz;

    return p;
}

int main() {

    //
    int i = 0;
    std::cin >> i;

    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    double r = 5.0;

    double az = 0;
    double pch = 179.99;

    Point p = get_intersection(x, y, z, r, az, pch);

    if (isnan(p.x)) {
        std::cout << "No intersection\n";
    }
    else {
        std::cout << "Intersection at (" << p.x << ", " << p.y << ", " << p.z << ")\n";
    }

    std::cout << "sizeof QByteArray " << sizeof(QByteArray) << std::endl;

    {
        iagnt::ScriptEngineMIMORef mimo;
        mimo.set_expression(R"(
                                var x: = 1;
                                if (x == 1) {
                                     return [];
                                };
                                var y := 23;
                            )"
                            );
        QStringList error;
        mimo.engage(error);
        std::cout << "Error: " << error.join("\n").toStdString() << std::endl;
    }

    {
//        int i;
//        std::cin >> i;
        auto jo = iagnt::InstagentCommon::read_json_file_object("./bigjson-for-test.json");
        auto ja = GaeaObjectSerializor::serialize_jsonobject_to_jsonpointers(jo);
        for (auto ija = 0, nja = ja.size(); ija < nja; ++ija) {
            auto jo = ja.at(ija).toObject();
            if (!jo.isEmpty()) {
                std::cout << ja.at(ija).toObject().keys().first().toStdString() << std::endl;
            }
        }
        auto jo2 = GaeaObjectSerializor::deserialize_jsonpointers_to_jsonobject(ja);
        iagnt::InstagentCommon::write_json_file_object("./bigjson-for-test-compare.json", jo2);

        assert(jo == jo2);

    }

    {
        // test barycentric interpolation
        arma::vec x = {0.0,    1.0, 2.0,  3.0,  4.0, 5.0,  5.0,    6.0};
        arma::vec y = {10.0, -20.0, 9.0, 90.0, 88.0, 1.5, -5.0, 1000.0};

        auto xi1 = -20.0;
        auto yi1 = iagnt::InstagentUtilities::barycentric_interpolation(x, y, xi1);

        std::cout << "extrapolated yi1: " << yi1 << std::endl;

        auto xi2 = 5.0;
        auto yi2 = iagnt::InstagentUtilities::barycentric_interpolation(x, y, xi2);

        std::cout << "extrapolated yi2: " << yi2 << std::endl;

        auto xi3 = 4.1;
        auto yi3 = iagnt::InstagentUtilities::barycentric_interpolation(x, y, xi3);

        std::cout << "extrapolated yi3: " << yi3 << std::endl;

    }

    {
        auto extracted = iagnt::InstagentCommon::extract_key_number("k3y_1234567890");
        assert(extracted == 1234567890);
        std::cout << "extracted key number: " << extracted << std::endl;

        extracted = iagnt::InstagentCommon::extract_key_number("k3y_1234");
        assert(extracted == 1234);
        std::cout << "extracted key number: " << extracted << std::endl;
    }

    {
        // lon/lat vector intersections
        auto lon1 = 113.30446447271493; auto lat1 = 23.39893540128618  ;
        auto lon2 = 113.30418835204142; auto lat2 = 23.39899234802931  ;
        auto lon3 = 113.30560928712794; auto lat3 = 23.399072073371684 ;
        auto lon4 = 113.30532385901546; auto lat4 = 23.39934826456343  ;
        auto loni = 0.0;
        auto lati = 0.0;
        auto intersected = iagnt::InstagentUtilities::lonlat_intersection(lon1,
                                                                          lat1,
                                                                          lon2,
                                                                          lat2,
                                                                          lon3,
                                                                          lat3,
                                                                          lon4,
                                                                          lat4,
                                                                          loni,
                                                                          lati);

        if (intersected) {
            std::cout << "Intersection at (" << loni << ", " << lati << ")\n";
            // output the points in geojson in order:
            // lon2, lat2
            // lon1, lat1
            // loni, lati
            // lon3, lat3
            // lon4, lat4
            QJsonObject geojson;
            QJsonArray coordinates;
            // in geometry type of LineString
            coordinates.append(QJsonArray({lon2, lat2}));
            coordinates.append(QJsonArray({lon1, lat1}));
            coordinates.append(QJsonArray({loni, lati}));
            coordinates.append(QJsonArray({lon3, lat3}));
            coordinates.append(QJsonArray({lon4, lat4}));
            geojson.insert("type", "LineString");
            geojson.insert("coordinates", coordinates);
            std::cout << iagnt::InstagentCommon::json_object_to_string(geojson).toStdString()
                      << std::endl;

            // write geojson to file
            iagnt::InstagentCommon::write_json_file_object("./geojson-intersection.json", geojson);

        }
        else {
            std::cout << "No intersection\n";
        }

    }

    {
        // lon/lat vector intersections
        auto lon1 = 113.30396940021087;
        auto lat1 = 23.395405730134893;
        auto lon2 = 113.30394966816114;
        auto lat2 = 23.395317640351696;
        auto lon3 = 113.30355943861352;
        auto lat3 = 23.396279066043860;
        auto lon4 = 113.30416268319443;
        auto lat4 = 23.396094798436838;
        auto loni = 0.0;
        auto lati = 0.0;
        auto u12 = 0.0;
        auto u34 = 0.0;
        auto intersected = iagnt::InstagentUtilities::lonlat_intersection(lon1,
                                                                          lat1,
                                                                          lon2,
                                                                          lat2,
                                                                          lon3,
                                                                          lat3,
                                                                          lon4,
                                                                          lat4,
                                                                          loni,
                                                                          lati,
                                                                          u12,
                                                                          u34);

        if (intersected) {
            std::cout << "Intersection at (" << loni << ", " << lati << ")\n";
            // output the points in geojson in order:
            // lon2, lat2
            // lon1, lat1
            // loni, lati
            // lon3, lat3
            // lon4, lat4
            QJsonObject geojson;
            QJsonArray coordinates;
            // in geometry type of LineString
            coordinates.append(QJsonArray({lon2, lat2}));
            coordinates.append(QJsonArray({lon1, lat1}));
            coordinates.append(QJsonArray({loni, lati}));
            coordinates.append(QJsonArray({lon3, lat3}));
            coordinates.append(QJsonArray({lon4, lat4}));
            geojson.insert("type", "LineString");
            geojson.insert("coordinates", coordinates);
            std::cout << iagnt::InstagentCommon::json_object_to_string(geojson).toStdString()
                      << std::endl;

            // write geojson to file
            iagnt::InstagentCommon::write_json_file_object("./geojson-intersection-u1234.json", geojson);

            assert(u12 < 0.0);
            assert(u34 < 1.0);

        }
        else {
            std::cout << "No intersection\n";
        }

    }

    {
        // test rotate lon/lat
        auto lonref = 103.0;
        auto latref = 30.0;
        auto lon = 103.1;
        auto lat = 30.1;

        QJsonObject geojson;
        QJsonArray coordinates;

        for (auto a = 0.0; a < 360.0; a += 30.0) {
            auto lonr = 0.0;
            auto latr = 0.0;
            iagnt::InstagentUtilities::rotate_lon_lat(lonref, latref, lon, lat, a, lonr, latr);
            coordinates.append(QJsonArray({lonr, latr}));
        }

        geojson.insert("type", "LineString");
        geojson.insert("coordinates", coordinates);

        iagnt::InstagentCommon::write_json_file_object("./geojson-rotate-test.json", geojson);

        // 2024-04-12 test passed
        /**
         *
            {
                "coordinates": [
                    [
                        102.88452994616208,
                        30.08651514205697
                    ],
                    [
                        102.85005045944443,
                        30.02492431083336
                    ],
                    [
                        102.85574983102406,
                        29.956655030650044
                    ],
                    [
                        102.90010091888885,
                        29.9
                    ],
                    [
                        102.971219884862,
                        29.870139888593073
                    ],
                    [
                        103.05005045944442,
                        29.875075689166643
                    ],
                    [
                        103.11547005383792,
                        29.91348485794303
                    ],
                    [
                        103.14994954055557,
                        29.97507568916664
                    ],
                    [
                        103.14425016897594,
                        30.043344969349956
                    ],
                    [
                        103.09989908111115,
                        30.1
                    ],
                    [
                        103.028780115138,
                        30.129860111406927
                    ],
                    [
                        102.94994954055558,
                        30.124924310833357
                    ],
                    [
                        102.88452994616208,
                        30.08651514205697
                    ]
                ],
                "type": "LineString"
            }

         *
         */



    }

    {

        // test lon/lat -> x/y -> lon/lat
        auto lonref = 103.0;
        auto latref = 30.0;
        auto lon = 103.1;
        auto lat = 30.1;
        double x = 0.0;
        double y = 0.0;
        iagnt::InstagentUtilities::lonlat2xy(lon, lat, lonref, latref, x, y);
        double lonres = 0.0;
        double latres = 0.0;
        iagnt::InstagentUtilities::xy2lonlat(x, y, lonref, latref, lonres, latres);
        std::cout << "lonres/latres:" << lonres << "," << latres << std::endl;
    }

    {
        auto lonref = 103.0;
        auto latref = 30.0;
        std::vector<arma::vec2> ring_sector;
        iagnt::InstagentUtilities::sampling_on_ring_sector(lonref, latref, 5000, 3000, -5, 120, ring_sector);

        QJsonObject geojson;
        QJsonArray coordinates;

        for (int ip = 0, np = ring_sector.size(); ip < np; ++ip) {
            coordinates.append(QJsonArray({ring_sector.at(ip)(0),
                                           ring_sector.at(ip)(1)}));
        }

        geojson.insert("type", "LineString");
        geojson.insert("coordinates", coordinates);

        iagnt::InstagentCommon::write_json_file_object("./geojson-ring-sector.json", geojson);

        std::cout << "Ring Sector geojson generated." << std::endl;


    }

    {
        auto rcs = 0.0;
        for (auto i = 0; i < 100000; ++i) {
            rcs += snscr::SensorClusterCommon::get_swelling_iii_rcs(1.0);
        }
        rcs = rcs / 100000.0;
        std::cout << "Swelling III RCS: " << rcs << std::endl;
    }

    {
        // test move onsite

        iagnt::InstagentWaypointEx twp;
        auto rebuild_tempwp = [&twp](arma::vec5 input){
            twp.from_arma(input);
            QJsonObject twpjo;
            twp.to_json_object(twpjo);
            return twpjo;
        };

        QJsonArray wpsja;
        wpsja.append(rebuild_tempwp({            112.101436594669,
                                     12.920506049104489,
                                    0,
                                    0,
                                    0.0}));
        wpsja.append(rebuild_tempwp({            112.22342321386469,
                                     16.292652174895707,
                                    80,
                                    0,
                                    100.0}));
        wpsja.append(rebuild_tempwp({            115.41710085709929,
                                     19.325607232316443,
                                    110,
                                    0,
                                    200.0}));
        wpsja.append(rebuild_tempwp({                        115.89198933928446,
                                     22.343645789695287,
                                     110,
                                     0,
                                     200.0}));

        iagnt::InstagentWaypointPack wpk(nullptr, nullptr);
        wpk.setWps(wpsja);

        const auto heading_before = iagnt::InstagentUtilities::lonlat_direction(
            wpk.wps().first()->lon_, wpk.wps().first()->lat_,
            wpk.wps().last()->lon_, wpk.wps().last()->lat_);


        double target_longitude = 0.0;
        double target_latitude = 0.0;
        auto lon = 43.64570398140316;
        auto lat = 17.420974633981288;
        iagnt::InstagentWaypointPack::move_onsite(lon, lat, -55,
                                                  target_longitude, target_latitude,
                                                  wpk, false);

        const auto heading_after = iagnt::InstagentUtilities::lonlat_direction(
            wpk.wps().first()->lon_, wpk.wps().first()->lat_,
            wpk.wps().last()->lon_, wpk.wps().last()->lat_);
        const auto heading_error = std::fabs(
            iagnt::InstagentUtilities::canonical_direction_0_360(
                heading_after - heading_before + 180.0) - 180.0);
        if (heading_error > 1e-6) {
            qCritical() << "move_onsite changed an authored course without an explicit target"
                        << heading_before << heading_after << heading_error;
            return 1;
        }

        // output geojson
        QJsonObject geojson;
        QJsonArray coordinates;
        for (auto wps : wpk.wps()) {
            auto lon = wps->lon_;
            auto lat = wps->lat_;
            coordinates.append(QJsonArray({lon, lat}));
        }
        geojson.insert("type", "LineString");
        geojson.insert("coordinates", coordinates);
        iagnt::InstagentCommon::write_json_file_object("./geojson-move-onsite.json", geojson);

    }

    return 0;
}
