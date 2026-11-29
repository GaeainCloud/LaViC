#include <QCoreApplication>
#include "DemserviceStandalone.h"
#include <iostream>
#include <chrono>

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    // Set up code that uses the Qt event loop here.
    // Call a.quit() or a.exit() to quit the application.
    // A not very useful example would be including
    // #include <QTimer>
    // near the top of the file and calling
    // QTimer::singleShot(5000, &a, &QCoreApplication::quit);
    // which quits the application after 5 seconds.

    // If you do not need a running Qt event loop, remove the call
    // to a.exec() or use the Non-Qt Plain C++ Application template.
    {
        DemserviceStandalone::getInstance().initializeElevationPath("E:/Gaea/bin/win64/data/HGT");
        double slon = 118;
        double slat = 26;
        double slon1 = 117;
        double slat1 = 26;
        double slon2 = 116;
        double slat2 = 26;
        double slon3 = 115;
        double slat3 = 26;
        for(int m = 0; m < 5; m++){
            auto start = std::chrono::high_resolution_clock::now();
            for(int i = 0; i < 10000000; i++){
                {
                    double delta = i * 0.000000001;
                    double lon = slon + delta;
                    double lat = slat + delta;
                    float hgt = DemserviceStandalone::getInstance().getElevation(lon,lat);
                    // std::cout << "num: " << i << " hgt: " << hgt << "\n";
                }
                {
                    double delta = i * 0.000000001;
                    double lon1 = slon1 + delta;
                    double lat1 = slat1 + delta;
                    float hgt1 = DemserviceStandalone::getInstance().getElevation(lon1,lat1);
                    // std::cout << "num: " << i << " hgt1: " << hgt1 << "\n";
                }
                {
                    double delta = i * 0.000000001;
                    double lon2 = slon2 + delta;
                    double lat2 = slat2 + delta;
                    float hgt2 = DemserviceStandalone::getInstance().getElevation(lon2,lat2);
                    // std::cout << "num: " << i << " hgt2: " << hgt2 << "\n";
                }
                {
                    double delta = i * 0.000000001;
                    double lon3 = slon3 + delta;
                    double lat3 = slat3 + delta;
                    float hgt3 = DemserviceStandalone::getInstance().getElevation(lon3,lat3);
                    // std::cout << "num: " << i << " hgt3: " << hgt3 << "\n";
                }
            }
            auto end = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
            std::cout << "40,000,000 elevation queries took " << duration.count() << " milliseconds\n";
        }
    }
    return a.exec();
}
