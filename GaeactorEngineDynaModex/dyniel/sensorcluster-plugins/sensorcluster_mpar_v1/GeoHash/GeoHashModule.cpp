#include "GeoHashModule.h"
#include <bitset>
#include <cmath>
#include <QHash>

const std::string BASE32_CHARS = "0123456789bcdefghjkmnpqrstuvwxyz";

GeoHashModule::GeoHashModule() {}

std::string GeoHashModule::base32_encode(const std::string &binary_str)
{
    std::string base32_str;
    for(size_t i = 0, si = binary_str.size(); i < si; i+=5){
        std::string chunk = binary_str.substr(i, 5);
        int index = std::stoi(chunk, nullptr, 2);
        base32_str += BASE32_CHARS[index];
    }
    return base32_str;
}

std::string GeoHashModule::base32_decode(const std::string &base32_str)
{
    std::string binary_str;
    for(char c: base32_str){
        size_t index = BASE32_CHARS.find(c);
        if(index != std::string::npos){
            binary_str += std::bitset<5>(index).to_string();
        }
    }
    return binary_str;
}

std::string GeoHashModule::geohash_encode(double lat, double lon, int precision)
{
    std::string geohash;
    double lat_min = -90.0, lat_max = 90.0;
    double lon_min = -180.0, lon_max = 180.0;
    bool is_even = true;

    std::string binary_str;

    while (geohash.size() < precision) {
        if(is_even){
            double lon_mid = (lon_min + lon_max) / 2;
            if(lon > lon_mid) {
                binary_str += '1';
                lon_min = lon_mid;
            } else {
                binary_str += "0";
                lon_max = lon_mid;
            }
        } else {
            double lat_mid = (lat_min + lat_max) / 2;
            if(lat > lat_mid){
                binary_str += '1';
                lat_min = lat_mid;
            } else {
                binary_str += '0';
                lat_max = lat_mid;
            }
        }
        is_even = !is_even;

        if(binary_str.size() >= 5){
            geohash += base32_encode(binary_str.substr(0, 5));
            binary_str = binary_str.substr(5);
        }
    }
    return geohash;
}

std::pair<double, double> GeoHashModule::geohash_decode(const std::string &geohash)
{
    double lat_min = -90.0, lat_max = 90.0;
    double lon_min = -180.0, lon_max = 180.0;
    bool is_even = true;

    std::string binary_str = base32_decode(geohash);
    for(char c: binary_str){
        if(is_even){
            double lon_mid = (lon_min + lon_max) / 2;
            if(c == '1'){
                lon_min = lon_mid;
            } else {
                lon_max = lon_mid;
            }
        } else {
            double lat_mid = (lat_min + lat_max) / 2;
            if(c == '1'){
                lat_min = lat_mid;
            } else {
                lat_max = lat_mid;
            }
        }
        is_even = !is_even;
    }

    double lat = (lat_min + lat_max) / 2;
    double lon = (lon_min + lon_max) / 2;
    return std::make_pair(lat, lon);
}

double GeoHashModule::haversine_distance(double lat1, double lon1, double lat2, double lon2)
{
    const double R = 6371.0;  // km
    const double pi = 3.14159265358979;
    double dLat = (lat2 - lat1) * pi / 180.0;
    double dLon = (lon2 - lon1) * pi / 180.0;
    double a = sin(dLat / 2) * sin(dLat / 2) +
               cos(lat1 * pi / 180.0) * cos(lat2 * pi / 180.0) *
                   sin(dLon / 2) * sin(dLon / 2);
    double c = 2 * atan2(sqrt(a), sqrt(1 - a));
    return R * c;
}

bool GeoHashModule::query_max_match_locations(const QHash<QString, QString> geohash_index, double target_lat, double target_lon, double max_distance, QString &matchid)
{
    std::string geohash = geohash_encode(target_lat, target_lon, 8);

    // 查找与 GeoHash 前缀匹配的位置
    double min_distance = 0;
    QString matchkey;
    for (const auto& key : geohash_index.keys()) {
        std::string target_hash = geohash_index.value(key).toStdString();
        // if (target_hash.substr(0, geohash.size()) == geohash)
        {
            auto location = geohash_decode(target_hash);
            double distance = haversine_distance(target_lat, target_lon, location.first, location.second);
            if(min_distance == 0){
                min_distance = distance;
                matchkey = key;
            } else if(distance < min_distance){
                min_distance = distance;
                matchkey = key;
            }
        }
    }
    if(min_distance < max_distance){
        matchid = matchkey;
        return true;
    }
    return false;
}

bool GeoHashModule::query_max_match_locations(const QHash<QString, QVector<double> > geohash_index, double target_x, double target_y, double target_z, double max_distance, QString &matchid)
{
    auto calcuate_distance = [](double x1, double y1, double z1,
                                double x2, double y2, double z2){
            return std::sqrt(std::pow(x2 - x1, 2) + std::pow(y2 - y1, 2)/* + std::pow(z2 - z1, 2)*/);
    };

    double min_distance = 0;
    QString matchkey;
    for (const auto& key : geohash_index.keys()) {
        auto p1 = geohash_index.value(key);
        auto distance = calcuate_distance(p1[0], p1[1], p1[2], target_x, target_y, target_z);
        if(min_distance == 0){
            min_distance = distance;
            matchkey = key;
        } else if(distance < min_distance){
            min_distance = distance;
            matchkey = key;
        }
    }
    if(min_distance < max_distance){
        matchid = matchkey;
        return true;
    }
    return false;
}
