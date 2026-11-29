
#include <iostream>
#include <QCoreApplication>

#include "ScreenProjector.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>

int main(int argc, char *argv[]) {

    QCoreApplication app(argc, argv);

    int i;
    std::cin >> i;

    ScreenProjector sp;

    {

        double longitude         = 103.25;
        double latitude          = 30.56;
        double aircraft_roll     = 0.0;
        double lens_field_angle  = 53.0;
        double gimbal_pitch      = -25.0;  // gimbal pitch
        double gimbal_yaw        = 12.0;
        double ranging_distance  = 1000;
        double altitude_asl      = 200000.0;
        double altitude_terrain  = 0.0;
        double target_longitude  = 103.26;
        double target_latitude   = 30.55;
        double target_high       = 0;
        double target_switch     = true;
        sp.update(longitude         ,
                  latitude          ,
                  aircraft_roll     ,
                  lens_field_angle  ,
                  gimbal_pitch      ,
                  gimbal_yaw        ,
                  ranging_distance  ,
                  altitude_asl      ,
                  altitude_terrain  ,
                  target_longitude  ,
                  target_latitude   ,
                  target_high       ,
                  target_switch);

        auto valid_change = false;
        auto json = sp.update_2d(valid_change);

        // write to file ScreenProjector.json
        QFile file("ScreenProjector.json");
        if (!file.open(QIODevice::WriteOnly)) {
            std::cerr << "Cannot open file for writing: " << qPrintable(file.errorString()) << std::endl;
            return 1;
        }

        QJsonDocument saveDoc(json);
        file.write(saveDoc.toJson());
        
    }

    return 0;
}
