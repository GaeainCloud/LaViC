#include <math.h>
#include <iostream>
#include <QString>

#include <pybind11/numpy.h>
#include <pybind11/embed.h>

#include <pybind11/stl.h>
#include <array>
#include <vector>

using namespace pybind11::literals;
namespace py = pybind11;

int main()
{

    int i;
    std::cin >> i;

    py::scoped_interpreter guard{}; // Start the interpreter

    try
    {
        py::module_ sys = py::module_::import("sys");
        sys.attr("path").attr("insert")(0, "."); // Add the current directory to sys.path

        py::module_ hybrid_astar_package = py::module_::import("MotionPlanning.hybrid_astar_package");
        // get function pathplan from astarpkg
        py::function pathplan = hybrid_astar_package.attr("pathplan");

        /**
         * prepare the input
         * in Python:
         * 
            astart = [
                    [
                        113.30446447271493,
                        23.39893540128618
                    ],
                    [
                        113.30418835204142,
                        23.39899234802931
                    ]
                    ]

            aend =  [
                    [
                        113.30560928712794,
                        23.399072073371684
                    ],
                    [
                        113.30532385901546,
                        23.39934826456343
                    ]
                    ]


            abound = [
                    [
                    113.3058853714374,
                    23.399711094942674
                    ],
                    [
                    113.30416116459838,
                    23.400065052867575
                    ],
                    [
                    113.30392522050477,
                    23.39898860141561
                    ],
                    [
                    113.30412713420037,
                    23.398865756303223
                    ],
                    [
                    113.30428821141811,
                    23.398543027073856
                    ],
                    [
                    113.3058036984815,
                    23.398195311476044
                    ],
                    [
                    113.3058853714374,
                    23.399711094942674
                    ]
                ]        

         * 
         * 
         * 
         * 
        */

        std::vector<std::array<double, 2>> abound_data = {
            {113.3058853714374, 23.399711094942674},
            {113.30416116459838, 23.400065052867575},
            {113.30392522050477, 23.39898860141561},
            {113.30412713420037, 23.398865756303223},
            {113.30428821141811, 23.398543027073856},
            {113.3058036984815, 23.398195311476044},
            {113.3058853714374, 23.399711094942674}
        };
        py::array_t<double> abound = py::cast(abound_data);

        std::vector<std::array<double, 2>> astart_data = {
            {113.30446447271493, 23.39893540128618},
            {113.30418835204142, 23.39899234802931}
        };
        py::array_t<double> astart = py::cast(astart_data);

        std::vector<std::array<double, 2>> aend_data = {
            {113.30560928712794, 23.399072073371684},
            {113.30532385901546, 23.39934826456343}
        };
        py::array_t<double> aend = py::cast(aend_data);

        std::cout << "Started." << std::endl;
        // call path, geojson = astarpkg.pathplan(abound, astart, aend)
        py::tuple result = pathplan(abound, astart, aend);
        std::cout << "Finished." << std::endl;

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


    }
    catch (py::error_already_set &e)
    {
        std::cerr << "Python error: " << e.what() << std::endl;
    }

    return 0;
}
