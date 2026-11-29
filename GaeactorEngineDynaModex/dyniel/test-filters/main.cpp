#include <iostream>
#include <QCoreApplication>

#include "KalmanFilterTools.h"


int main(int argc, char *argv[]) {

    QCoreApplication app(argc, argv);

//    int i = 0;
//    std::cin >> i;

    cgntvkf::KalmanFilter kf(0.001, &app);


    cgntvkf::ExtendedKalmanFilter ekf(0.001, &app);


    return 0;
}
