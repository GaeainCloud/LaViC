#include "iagnt_pathplanner_trailorcar_v2.h"
#include "InstagentUtilities.h"
#include "InstagentCommon.h"

iagnt_pathplanner_trailorcar_v2::iagnt_pathplanner_trailorcar_v2(QObject *parent)
    : iagnt::PathPlannerBase(parent)
{
    this->loadConfigFromJson(this->native_plugin_name_);
}

iagnt_pathplanner_trailorcar_v2::~iagnt_pathplanner_trailorcar_v2()
{
}

iagnt::PathPlannerBase *iagnt_pathplanner_trailorcar_v2::create_plugin(QObject *parent)
{
    iagnt_pathplanner_trailorcar_v2* t(new iagnt_pathplanner_trailorcar_v2(parent));
    return t;
}

iagnt::PathPlanningResult iagnt_pathplanner_trailorcar_v2::pathplan(const arma::vec5 &P,
                                                                                         const arma::vec5 &PEX,
                                                                                         const arma::vec5 &PBN,
                                                                                         const arma::vec5 &PBNEX,
                                                                                         const QList<arma::vec5>& BoundPoints)
{
    // get the intersection point of P/PEX, PBN/PBNEX vectors by using x,y coordinates
    auto loni = 0.0;
    auto lati = 0.0;
    auto up = 0.0;
    auto upbn = 0.0;
    auto angle180 = iagnt::InstagentUtilities::lonlat_angle_m180_p180(P(0), P(1),
                                                                      PEX(0), PEX(1),
                                                                      PBN(0), PBN(1),
                                                                      PBNEX(0), PBNEX(1));

    bool intersected = iagnt::InstagentUtilities::lonlat_intersection(P(0), P(1),
                                                                      PEX(0), PEX(1),
                                                                      PBN(0), PBN(1),
                                                                      PBNEX(0), PBNEX(1),
                                                                      loni, lati,
                                                                      up, upbn);
    if (!intersected) {
        // 此时说明P-PEX向量和PBN-PBNEX向量是共线的，此时不用构造复杂的运行路径，直接生成平凡的P到PBN的运行路径即可

    }

#ifdef USE_PYTHON_PATHPLANNER
    py::scoped_interpreter guard{}; // Start the interpreter

    py::module_ sys = py::module_::import("sys");
    sys.attr("path").attr("insert")(0, "."); // Add the current directory to sys.path

    py::module_ hybrid_astar_package = py::module_::import("MotionPlanning.hybrid_astar_package");
    // get function pathplan from astarpkg
    py::function pathplan = hybrid_astar_package.attr("pathplan");

    std::vector<std::array<double, 2>> abound_data;
    if (BoundPoints.isEmpty()) {
        std::vector<arma::vec2> samples;
        iagnt::InstagentUtilities::sample_2point_bound_points(P(0), P(1),
                                                              PBN(0), PBN(1),
                                                              1,
                                                              9,
                                                              samples);
        // update the samples to abound_data
        for (const arma::vec2& sample : samples) {
            std::array<double, 2> sample_data = {sample(0), sample(1)};
            abound_data.push_back(sample_data);
        }
    } else {
        // directly use the BoundPoints
        for (const arma::vec5& bound_point : BoundPoints) {
            std::array<double, 2> bound_point_data = {bound_point(0), bound_point(1)};
            abound_data.push_back(bound_point_data);
        }
    }
    py::array_t<double> abound = py::cast(abound_data);
#else

#endif

    // result data
    iagnt::PathPlanningResult result0;
    // build result0
    result0.clear();

    auto virtual_t_cursor = 0.0;

#ifdef USE_PYTHON_PATHPLANNER
    auto make_segment = [&result0, &pathplan, &abound, &virtual_t_cursor](double lon1, double lat1,
                                                                          double lon2, double lat2,
                                                                          double lon3, double lat3,
                                                                          double lon4, double lat4,
                                                                          bool reverse_path){
        std::vector<std::array<double, 2>> astart_data = {
            {lon1, lat1},
            {lon2, lat2}
        };
        py::array_t<double> astart = py::cast(astart_data);

        std::vector<std::array<double, 2>> aend_data = {
            {lon3, lat3},
            {lon4, lat4}
        };
        py::array_t<double> aend = py::cast(aend_data);

        // std::cout << "Started." << std::endl;
        // call path, geojson = astarpkg.pathplan(abound, astart, aend)
        py::tuple result = pathplan(abound, astart, aend);

        py::object path = result[0];
        py::array_t<double> path_x = path.attr("x").cast<py::array_t<double>>();
        py::array_t<double> path_y = path.attr("y").cast<py::array_t<double>>();
        py::array_t<double> path_yaw = path.attr("yaw").cast<py::array_t<double>>();
        py::array_t<double> path_direction = path.attr("direction").cast<py::array_t<double>>();

        // get geojson
        std::string geojson = result[1].cast<std::string>();

//        std::cout << geojson << std::endl;

        // convert result[2] and result[3] to xx, yy
        py::array_t<double> lons = result[2].cast<py::array_t<double>>();
        py::array_t<double> lats = result[3].cast<py::array_t<double>>();

        // get the path point size
        int path_size = lons.size();

        if (reverse_path) {
            for (int i = path_size - 1; i >= 0; --i) {
                arma::vec5 part1 = arma::vec5({lons.at(i), lats.at(i), 0.0, 0.0, virtual_t_cursor});
                arma::vec6 part2 = arma::vec6({1.0,
                                               0.0,
                                               0.0,
                                               0.0,
                                               iagnt::InstagentUtilities::yaw2azimuth(path_yaw.at(i)),
                                               0.0});
                result0.push_back(qMakePair(part1, part2));
                virtual_t_cursor += 1.0;
            }
        } else {
            for (int i = 0; i < path_size; ++i) {
                arma::vec5 part1 = arma::vec5({lons.at(i), lats.at(i), 0.0, 0.0, virtual_t_cursor});
                arma::vec6 part2 = arma::vec6({1.0,
                                               0.0,
                                               0.0,
                                               0.0,
                                               iagnt::InstagentUtilities::yaw2azimuth(path_yaw.at(i)),
                                               0.0});
                result0.push_back(qMakePair(part1, part2));
                virtual_t_cursor += 1.0;
            }
        }

        return;

    };
#else
    auto make_segment = [&result0, &virtual_t_cursor](double lon1, double lat1,
                                                      double lon2, double lat2,
                                                      double lon3, double lat3,
                                                      double lon4, double lat4,
                                                      bool reverse_path){

        QList<arma::vec2> path;
        QList<double> azimuths;
        const int nsamples = 30;
        iagnt::InstagentUtilities::lonlat_spline(lon1, lat1,
                                                 lon2, lat2,
                                                 lon3, lat3,
                                                 lon4, lat4, 10.0, nsamples, path, azimuths);

        // get the path point size
        int path_size = nsamples;

        if (reverse_path) {
            for (int i = path_size - 1; i >= 0; --i) {
                arma::vec5 part1 = arma::vec5({path.at(i)(0), path.at(i)(1), 0.0, 0.0, virtual_t_cursor});
                arma::vec6 part2 = arma::vec6({1.0,
                                               0.0,
                                               0.0,
                                               0.0,
                                               0.0,
                                               azimuths.at(i)});
                result0.push_back(qMakePair(part1, part2));
                virtual_t_cursor += 1.0;
            }
        } else {
            for (int i = 0; i < path_size; ++i) {
                arma::vec5 part1 = arma::vec5({path.at(i)(0), path.at(i)(1), 0.0, 0.0, virtual_t_cursor});
                arma::vec6 part2 = arma::vec6({1.0,
                                               0.0,
                                               0.0,
                                               0.0,
                                               0.0,
                                               azimuths.at(i)});
                result0.push_back(qMakePair(part1, part2));
                virtual_t_cursor += 1.0;
            }
        }

        return;

    };
#endif

    auto reverse_generate = true;

    // 判断交点相对于PBN的位置
    if (upbn >= 0.0) {
        // 当交点I位于PBN的正方向延长线上，此时upbn >= 0.0, PBN可以直接作为倒车停止点K
        /**
         *
         *   (K)
         *   PBN  PBNEX   I
         *    +---+>------+-----
         *         .      |
         *             .  |
         *               .|
         *                .
         *                .
         *                .
         *                .
         *                .
         *                *P
         *                |
         *                +PEX
         *                V
         *
         */

        // 此时让PBN作为起始点，P作为终止点求解运动轨迹然后将计算结果列表，
        // 从尾部到头部组装成所需要的P到PBN的位置列表
        double slon  = PBN(0);
        double slat  = PBN(1);
        double slonx = PBNEX[0];
        double slatx = PBNEX[1];

        double elon  = P(0);
        double elat  = P(1);
        double elonx = PEX(0);
        double elatx = PEX(1);

        make_segment(slon, slat,
                     slonx, slatx,
                     elon, elat,
                     elonx, elatx,
                     reverse_generate);

    } else {
        // 当交点I位于PBN的负方向延长线上，此时upbn < 0.0，K点可以在临近I并沿着PBN负方向延长一个小量
        /**
         *
         *
         *    K    I              PBN  PBNEX
         *    +->--+---------------+---+>
         *      .  |
         *        .|
         *         .
         *         .
         *         .
         *         .
         *         .
         *         *P
         *         |
         *         +PEX
         *         V
         *
         */
        // 此时可以选取两个向量交点I作为倒车停止点
        make_segment(loni, lati,
                     PBN[0], PBN[1],
                     P[0], P[1],
                     PEX[0], PEX[1],
                     reverse_generate);

        make_segment(loni, lati,
                     PBN[0], PBN[1],
                     PBN[0], PBN[1],
                     PBNEX[0], PBNEX[1],
                     !reverse_generate);

    }

    auto geojson = iagnt::PathPlannerBase::pathplanningresult2geojson(result0);
    iagnt::InstagentCommon::write_json_file_object("./iagnt_pathplanner_trailorcar_v2.json", geojson);
    
    return result0;
}




