#include <QCoreApplication>
#include <iostream>
#include <armadillo>
//#include "Utilities.h"

#include "SARCore.h"

int main(int argc, char *argv[])
{

    int i;
    std::cin >> i;
//    QCoreApplication a(argc, argv);

    sar::SARCore sar;
    sar.init();

    // 卫星高度视为景中心距离
    double sar_hgt = 600000.0; // km

    // // 构造目标列表
    std::vector<arma::vec3> targets;
    targets.push_back(arma::vec3{-50, 0, 1});
    targets.push_back(arma::vec3{-50, +1000, 1});
    targets.push_back(arma::vec3{+100, +100, 1});
    targets.push_back(arma::vec3{0, 0, 1});
    arma::mat arleighburker;
    // arleighburker.load("ArleighBurkeClassDestroyer_diffraction_projection_points.txt", arma::raw_ascii);

    sar.update(sar_hgt, targets, arleighburker);

    std::cout << "test sar exec.\n";
    // 读取： ArleighBurkeClassDestroyer_diffraction_projection_points.txt
    // 每一行都是一个偏移量x和y，以及散射点

    // 需要填满targets数组
//    std::vector<arma::vec3> targets;
//    std::ifstream f("ArleighBurkeClassDestroyer_diffraction_projection_points.txt");
//    if (f.is_open()) {
//        std::string line;
//        while (std::getline(f, line)) {
//            std::istringstream iss(line);
//            double x, y, z;
//            if (!(iss >> x >> y >> z)) { break; } // error
//            targets.push_back(arma::vec3{x, y, z});
//        }
//        f.close();
//        sar.update(sar_hgt, targets);
//    }


    return 0; //a.exec();
}
