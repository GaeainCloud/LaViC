#include "ScreenProjector.h"

ScreenProjector::ScreenProjector()
{
}

void ScreenProjector::update(double longitude,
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
                             double target_switch)
{
    this->longitude = longitude;
    this->latitude = latitude;
    this->aircraft_roll = aircraft_roll;
    this->lens_field_angle = lens_field_angle;
    this->gimbal_pitch = gimbal_pitch;
    this->gimbal_yaw = gimbal_yaw;
    this->ranging_distance = ranging_distance;
    this->altitude_asl = altitude_asl;
    this->altitude_terrain = altitude_terrain;
    this->target_longitude = target_longitude;
    this->target_latitude = target_latitude;
    this->target_high = target_high;
    this->target_switch = target_switch;
}

QJsonObject ScreenProjector::update_2d(bool &is_valid_change)
{
//    aos::FeatureCollectionObj featureCollection;

    double pitch = this->gimbal_pitch;
    double altasl = this->altitude_asl;
    double ter_alt = this->altitude_terrain;

    double vTargetLon = this->target_longitude;
    double vTargetLat = this->target_latitude;
    double vTargetAlt = this->target_high;

    if (pitch > -aosk_sensingmedia_screen_projection_limit_param)
    {
        is_valid_change = false;
        return QJsonObject();
    }
    is_valid_change = true;

    auto pp_00_00 = _project_one_screen_position(0.0, 0.0); // 左上角
    auto pp_00_10 = _project_one_screen_position(0.0, 1.0); // 左下角
    auto pp_10_10 = _project_one_screen_position(1.0, 1.0); // 右下角
    auto pp_10_00 = _project_one_screen_position(1.0, 0.0); // 右上角
    auto pp_05_00 = _project_one_screen_position(0.5, 0.5); // 中间
    auto pp_05_10 = _project_one_screen_position(0.5, 1);

    double vLon = this->longitude;
    double vLat = this->latitude;
    bool bSwitch = this->target_switch;
    double nDistance = get_distance(pp_05_00.at(0), pp_05_00.at(1), vLon, vLat);

    arma::vec2 flightPositon = {vLon, vLat};
    if (nDistance > 10)
    {
        pp_00_00 = _project_one_screen_position(0.0, 0.3);

        pp_10_00 = _project_one_screen_position(1, 0.3);

        //        pp_05_00 = _project_one_screen_position(0.5, 0.2);
    }

    std::vector<arma::vec2> seqpack;
    seqpack.push_back(pp_00_00);
    seqpack.push_back(pp_10_00);
    seqpack.push_back(pp_10_10);
    seqpack.push_back(pp_00_10);
    seqpack.push_back(pp_00_00);
    // repeat the first point to close the polygon
    ;

    std::vector<arma::vec2> seqpackLineString;
    seqpackLineString.push_back(flightPositon);
    seqpackLineString.push_back(pp_05_00);

    arma::vec2 pointpack = {pp_05_00.at(0), pp_05_00.at(1)};

    double nHorizontalDistance = nDistance * 1000; /*GetDistance(vTargetLon,vTargetLat,vLon,vLat) * 1000;*/
    double nSlopeDistance = pow(pow(nHorizontalDistance, 2) + pow(altasl - vTargetAlt, 2), 0.5);
    QString strSlopeDistance = QString("%1m").arg(QString::number(nSlopeDistance, 'f', 2));
    QString strHorizontalDistance = QString("%1m").arg(QString::number(nHorizontalDistance, 'f', 2));

    QJsonObject featureCollections;
    featureCollections["type"] = "FeatureCollection";
    QJsonArray features;

    // point GeoJSON object
    QJsonObject pointJson;
    {
        pointJson["type"] = "Feature";
        QJsonObject pointGeometry;
        pointGeometry["type"] = "Point";
        QJsonArray pointCoordinates;
        pointCoordinates.push_back(pp_05_00.at(0));
        pointCoordinates.push_back(pp_05_00.at(1));
        pointGeometry["coordinates"] = pointCoordinates;
        pointJson["geometry"] = pointGeometry;

        QJsonObject pointProperties;
        pointProperties["name"] = "point";
        pointJson["properties"] = pointProperties;

        features.push_back(pointJson);
    }

    // polygon GeoJSON object
    QJsonObject polygonJson;
    {
        polygonJson["type"] = "Feature";
        QJsonObject polygonGeometry;
        polygonGeometry["type"] = "Polygon";
        QJsonArray polygonCoordinates;
        QJsonArray polygonCoordinates0;
        for (auto &point : seqpack)
        {
            QJsonArray pointArray;
            pointArray.push_back(point.at(0));
            pointArray.push_back(point.at(1));
            polygonCoordinates0.push_back(pointArray);
        }
        polygonCoordinates.push_back(polygonCoordinates0);
        polygonGeometry["coordinates"] = polygonCoordinates;
        polygonJson["geometry"] = polygonGeometry;

        QJsonObject polygonProperties;
        polygonProperties["name"] = "polygon";
        polygonJson["properties"] = polygonProperties;

        features.push_back(polygonJson);
    }

    // line GeoJSON object
    QJsonObject lineJson;
    {
        lineJson["type"] = "Feature";
        QJsonObject lineGeometry;
        lineGeometry["type"] = "LineString";
        QJsonArray lineCoordinates;
        for (auto &point : seqpackLineString)
        {
            QJsonArray pointArray;
            pointArray.push_back(point.at(0));
            pointArray.push_back(point.at(1));
            lineCoordinates.push_back(pointArray);
        }
        lineGeometry["coordinates"] = lineCoordinates;
        lineJson["geometry"] = lineGeometry;

        QJsonObject lineProperties;
        lineProperties["name"] = "line";

        lineProperties["mapIcon"] = "";
        if (bSwitch)
        {
            lineProperties["markNote"] = QString("SD: %1 | HD:%2").arg(strSlopeDistance).arg(strHorizontalDistance);
        }
        lineJson["properties"] = lineProperties;

        features.push_back(lineJson);
    }

    featureCollections["features"] = features;
    
    return featureCollections;
}

arma::vec2 ScreenProjector::_project_one_screen_position(double pixel_u, double pixel_v)
{
    // use update data to build GeoJSON as sensing media

    double rollAngle = this->aircraft_roll;
    double fieldAngle = this->lens_field_angle;
    double pitch = this->gimbal_pitch;
    double yaw = this->gimbal_yaw;
    double rangingValue = this->ranging_distance;
    double altasl = this->altitude_asl;
    double ter_alt = this->altitude_terrain; // 实际值是场高，暂时未用，待改
    double vLon = this->longitude;
    double vLat = this->latitude;

    //    auto& demservice_standalone = DemserviceStandalone::getInstance();
    //    demservice_standalone.initializeElevationPath(QString("%1/HGT").arg(aos::AosKernelCommon::get_root_dir()));

    ter_alt = 0.0; // demservice_standalone.getElevation(vLon, vLat);

    if (pitch > -aosk_sensingmedia_screen_projection_limit_param)
    {
        pitch = -aosk_sensingmedia_screen_projection_limit_param;
    }

    //    if(fieldAngle < aosk_sensingmedia_screen_projection_limit_param)
    //    {
    //        fieldAngle = aosk_sensingmedia_screen_projection_limit_param;
    //    }
    int R_on = 0;
    {
        double x, y, z;
        double sigma_um = fieldAngle * arma::datum::pi / 180.0; // 水平视场角
        double sigma_vm = (sigma_um / 1920.0) * 1080.0;
        double phiPitch = pitch * arma::datum::pi / 180.0;

        double sigma_u = atan((2 * pixel_u - 1) * tan(sigma_um * 0.5) / 1);
        double sigma_v = -atan((2 * pixel_v - 1) * tan(sigma_vm * 0.5) / 1);
        arma::vec3 Pu = get_dcm(from_euler(rollAngle * arma::datum::pi / 180.0, phiPitch, yaw * arma::datum::pi / 180.0));
        double H = altasl - ter_alt; // 飞机的海拔高度-地形的海拔高度
        if (H < 20)
        {
            H = 0;
        }
        else
        {
            H = H - 20;
        }
        double R = rangingValue; // 35;//激光测距值
        double Hr = 0.0;
        arma::vec3 Pc;

        if (R_on != 1)
        {
            R = static_cast<int>(abs(H / Pu(2)));
        }
        Pc = Pu * R;
        if (R_on != 1)
            Hr = H;
        else
            Hr = abs(Pc(2));
        double P12 = sqrt(pow(Pc(0), 2) + pow(Pc(1), 2));
        double phi_s = rollAngle * arma::datum::pi / 180.0;
        double c_phi_s = cos(phi_s);
        double s_phi_s = sin(phi_s);
        double Pc_s1 = c_phi_s * Pc(0) - s_phi_s * Pc(1);
        double Pc_s2 = s_phi_s * Pc(0) + c_phi_s * Pc(1);
        double varphi = abs(arma::datum::pi * 0.5 + phiPitch); // Math.Acos(Hr / R);//算角度

        double e6 = 0.000001; // 1e-6
        double sigma_v1 = varphi + sigma_v;
        if (sigma_v1 >= (arma::datum::pi / 2 - e6))
            sigma_v1 = (arma::datum::pi / 2 - e6);
        double dv = Hr * tan(sigma_v1) - P12;
        double du = Hr / cos(sigma_v1) * tan(sigma_u);
        if (P12 > e6)
        {
            x = (dv * Pc_s1 - du * Pc_s2) / P12 + Pc(0);
            y = (dv * Pc_s2 + du * Pc_s1) / P12 + Pc(1);
        }
        else
        {
            x = dv * c_phi_s + du * s_phi_s;
            y = dv * s_phi_s - du * c_phi_s;
        }

        z = Hr;
        //        if (x != 0 || y != 0)
        if (abs(x - 0.0) > e6 || abs(y - 0.0) > e6)
        {
            double dLat = x * 89.83204953368922f * 1e-7f;
            double dLng = (y * 89.83204953368922f * 1e-7f) / cos(vLat / 57.3);
            vLat += dLat;
            vLon += dLng;
        }
    }

    // build result longitude and latitude
    //    auto rlon = 0.0;
    //    auto rlat = 0.0;
    // aos::PointPack result({vLon, vLat});
    arma::vec2 result = {vLon, vLat};

    return result;
}

arma::mat33 ScreenProjector::from_euler(double roll, double pitch, double yaw)
{
    double cp = cos(pitch);
    double sp = sin(pitch);
    double sr = sin(roll);
    double cr = cos(roll);
    double sy = sin(yaw);
    double cy = cos(yaw);

    arma::vec3 a;
    a(0) = cp * cy;
    a(1) = (sr * sp * cy) - (cr * sy);
    a(2) = (cr * sp * cy) + (sr * sy);
    arma::vec3 b;
    b(0) = cp * sy;
    b(1) = (sr * sp * sy) + (cr * cy);
    b(2) = (cr * sp * sy) - (sr * cy);
    arma::vec3 c;
    c(0) = -sp;
    c(1) = sr * cp;
    c(2) = cr * cp;
    arma::mat33 result;
    result.col(0) = a;
    result.col(1) = b;
    result.col(2) = c;
    return result;
}

arma::vec3 ScreenProjector::get_dcm(arma::mat33 m)
{
    return arma::vec3({m(0, 0), m(0, 1), m(0, 2)});
}

double ScreenProjector::get_distance(double lon1, double lat1, double lon2, double lat2)
{
    const auto _M_PI = arma::datum::pi;
    double dLat1InRad = lat1 * (_M_PI / 180);
    double dLong1InRad = lon1 * (_M_PI / 180);
    double dLat2InRad = lat2 * (_M_PI / 180);
    double dLong2InRad = lon2 * (_M_PI / 180);
    double dLongitude = dLong2InRad - dLong1InRad;
    double dLatitude = dLat2InRad - dLat1InRad;

    double a = pow(sin(dLatitude / 2), 2) + cos(dLat1InRad) * cos(dLat2InRad) * pow(sin(dLongitude / 2), 2);
    double c = 2 * atan2(sqrt(a), sqrt(1 - a));
    double dDistance = (6378137 / 1000.0) * c;
    return dDistance;
}
