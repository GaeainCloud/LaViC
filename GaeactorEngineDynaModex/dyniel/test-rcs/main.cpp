
#include <iostream>
#include <QCoreApplication>
#include "RCSFactory.h"
#include <armadillo>

int main(int argc, char *argv[]) {

    QCoreApplication app(argc, argv);

//    int i = 0;
//    std::cin >> i;
    {
        auto rcsmodel = rcsmdl::RCSFactory::build_RCS_default();
        auto rcs = rcsmodel->get_rcs_simple();

        std::cout << "RCS swelling III: " << rcs << std::endl;

        // compute the detection range
        // the transmit power W
        auto Pt = 4.0e6;

        // the wavelength of the radar signal
        auto freq = 2.5e9;
        auto c = 3.0e8;
        auto lambda = c / freq;

        // the antenna gain G
        auto G = 6000.0;
        auto Pr = 1.0e-13;
        auto L = 2.0;

        // the detection range R with Pt Pr relation holds
        // Pr = (Pt * G * G) / (4 * pi * R^2) * RCS * Ar / (4 * pi * R^2)
        // thus R^4 = Pt / Pr * G * G / Pr * RCS  * lambda^2 * L / (4 * pi)^3
        auto R = pow(Pt / Pr * G * G * rcs * lambda * lambda * L / pow(4 * arma::datum::pi, 3.0), 0.25);

        auto R4 = std::pow(450.0e3, 4.0);
        auto Lt = 2.0;
        auto pi3 = std::pow(12.56636, 3);
        auto G2 = 36.0e6;
        auto lbd2 = lambda * lambda;
        auto Pt2 = 1e-13 * pi3 * R4 * Lt / G2 / lbd2;

        std::cout << "Detection range (Reflection Wave Included): " << R << std::endl;
        std::cout << "Transmit Power: " << Pt2 << std::endl;

    }

    {
        auto Pt = 4.0e6;
        auto Pn = 1e-14;
        auto Gt = 1000;
        auto L = 1e-5;  // -50dB Loss rate
        auto lambda2 = 0.01 * 0.01;
        auto Gr = 16.0;
        auto pi4 = 4 * arma::datum::pi;
        auto R = std::sqrt(Pt / Pn / 8.0 * Gt * L / pi4 * lambda2 / pi4 * Gr);

        std::cout << "Spy Range: " << R << std::endl;
    }

    return 0;
}
