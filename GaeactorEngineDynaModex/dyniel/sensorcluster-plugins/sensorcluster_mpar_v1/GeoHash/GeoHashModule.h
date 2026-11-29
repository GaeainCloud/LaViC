#ifndef GEOHASHMODULE_H
#define GEOHASHMODULE_H

#include <QObject>

class GeoHashModule
{
public:
    GeoHashModule();

    static std::string base32_encode(const std::string& binary_str);
    static std::string base32_decode(const std::string& base32_str);

    static std::string geohash_encode(double lat, double lon, int precision);
    static std::pair<double, double> geohash_decode(const std::string& geohash);

    static double haversine_distance(double lat1, double lon1, double lat2, double lon2);
    static bool query_max_match_locations(const QHash<QString, QString> geohash_index, double target_lat, double target_lon, double max_distance, QString& matchid);

    static bool query_max_match_locations(const QHash<QString, QVector<double>> geohash_index, double target_x, double target_y, double target_z, double max_distance, QString& matchid);
};

#endif // GEOHASHMODULE_H
