#ifndef SCREENPROJECTOR_H
#define SCREENPROJECTOR_H


#include <armadillo>
#include <QJsonObject>
#include <QJsonArray>

class ScreenProjector
{
public:
    ScreenProjector();

    void update(double longitude,
                double latitude,
                double aircraft_roll,
                double lens_field_angle,
                double gimbal_pitch,
                double gimbal_yaw,
                double ranging_distance,
                double altitude_asl,
                double altitude_terrain,
                double target_longitude,
                double target_latitude,
                double target_high,
                double target_switch);

    QJsonObject update_2d(bool& is_valid_change);

    /**
         * @brief _project_one_screen_position
         * project one screen position up to the ground location
         * @param pixelu
         * @param pixelv
         * @return
         */
    arma::vec2 _project_one_screen_position(double pixelu, double pixelv);
    arma::mat33 from_euler(double roll, double pitch, double yaw);
    arma::vec3 get_dcm(arma::mat33 m);
    double get_distance(double lon1, double lat1,double lon2,double lat2);

private:

    const int aosk_sensingmedia_screen_projection_limit_param = 20;

    double longitude;
    double latitude;
    double aircraft_roll;
    double lens_field_angle;
    double gimbal_pitch;
    double gimbal_yaw;
    double ranging_distance;
    double altitude_asl;
    double altitude_terrain;
    double target_longitude;
    double target_latitude;
    double target_high;
    double target_switch;
};

#endif // SCREENPROJECTOR_H
