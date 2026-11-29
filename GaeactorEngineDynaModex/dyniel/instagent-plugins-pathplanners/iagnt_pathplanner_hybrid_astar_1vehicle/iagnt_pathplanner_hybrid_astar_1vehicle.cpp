#include "iagnt_pathplanner_hybrid_astar_1vehicle.h"

#include "InstagentWaypointPack.h"
#include "InstagentUtilities.h"

iagnt_pathplanner_hybrid_astar_1vehicle::iagnt_pathplanner_hybrid_astar_1vehicle(QObject *parent)
    : iagnt::PathPlannerBase(parent)
{
    this->loadConfigFromJson(this->native_plugin_name_);
}

iagnt_pathplanner_hybrid_astar_1vehicle::~iagnt_pathplanner_hybrid_astar_1vehicle()
{
}

iagnt::PathPlannerBase *iagnt_pathplanner_hybrid_astar_1vehicle::create_plugin(QObject *parent)
{
    iagnt_pathplanner_hybrid_astar_1vehicle* t(new iagnt_pathplanner_hybrid_astar_1vehicle(parent));
    return t;
}

iagnt::PathPlanningResult iagnt_pathplanner_hybrid_astar_1vehicle::pathplan(const arma::vec5 &P,
                                                                    const arma::vec5 &PEX,
                                                                    const arma::vec5 &PBN,
                                                                    const arma::vec5 &PBNEX,
                                                                    const QList<arma::vec5>& BoundPoints)
{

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
    // = {
//        {113.3058853714374, 23.399711094942674},
//        {113.30416116459838, 23.400065052867575},
//        {113.30392522050477, 23.39898860141561},
//        {113.30412713420037, 23.398865756303223},
//        {113.30428821141811, 23.398543027073856},
//        {113.3058036984815, 23.398195311476044},
//        {113.3058853714374, 23.399711094942674}
//    };
    py::array_t<double> abound = py::cast(abound_data);

    std::vector<std::array<double, 2>> astart_data = {
        // {113.30446447271493, 23.39893540128618},
        // {113.30418835204142, 23.39899234802931}
        {P(0), P(1)},
        {PEX(0), PEX(1)}
    };
    py::array_t<double> astart = py::cast(astart_data);

    std::vector<std::array<double, 2>> aend_data = {
        // {113.30560928712794, 23.399072073371684},
        // {113.30532385901546, 23.39934826456343}
        {PBN(0), PBN(1)},
        {PBNEX(0), PBNEX(1)}
    };
    py::array_t<double> aend = py::cast(aend_data);

    // std::cout << "Started." << std::endl;
    // call path, geojson = astarpkg.pathplan(abound, astart, aend)
    py::tuple result = pathplan(abound, astart, aend);
    // std::cout << "Finished." << std::endl;

    // get the result
    // get path, path is an object
    // get path.x
    // get path.y
    // get path.yaw
    // get path.direction
    py::object path = result[0];
    py::array_t<double> path_x = path.attr("x").cast<py::array_t<double>>();
    py::array_t<double> path_y = path.attr("y").cast<py::array_t<double>>();
    py::array_t<double> path_yaw = path.attr("yaw").cast<py::array_t<double>>();
    py::array_t<double> path_direction = path.attr("direction").cast<py::array_t<double>>();

    // get geojson
    std::string geojson = result[1].cast<std::string>();

     std::cout << geojson << std::endl;

    // convert result[2] and result[3] to xx, yy
    py::array_t<double> lons = result[2].cast<py::array_t<double>>();
    py::array_t<double> lats = result[3].cast<py::array_t<double>>();


    iagnt::PathPlanningResult result0;
    // get the path point size
    int path_size = lons.size();
    // build result0
    result0.clear();
    for (int i = 0; i < path_size; i++) {
        arma::vec5 part1 = arma::vec5({lons.at(i), lats.at(i), 0.0, 0.0, static_cast<double>(i)});
        arma::vec6 part2 = arma::vec6({1.0,
                                       0.0,
                                       0.0,
                                       0.0,
                                       iagnt::InstagentUtilities::yaw2azimuth(path_yaw.at(i)),
                                       0.0});
        result0.push_back(qMakePair(part1, part2));
    }

    return result0;

}






