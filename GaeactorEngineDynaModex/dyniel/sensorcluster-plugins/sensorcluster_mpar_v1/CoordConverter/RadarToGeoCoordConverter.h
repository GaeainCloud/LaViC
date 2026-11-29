//
// Created by MiratPH on 2024/4/12.
//

#ifndef COORDCONVERTERCPP_RADARTOGEOCOORDCONVERTER_H
#define COORDCONVERTERCPP_RADARTOGEOCOORDCONVERTER_H

#include <armadillo>
#include "GeoToRadarCoordConverter.h"

using namespace arma;

vec ecef_to_geo(double X, double Y, double Z) {
    // WGS84 ellipsoid constants
    const double a = 6378137.0; // semi-major axis, meters
    const double e_sq = 0.00669437999014; // eccentricity squared
    const double b = a * sqrt(1 - e_sq); // semi-minor axis derived from eccentricity

    // Longitude
    double lon_rad = atan2(Y, X);
    double lon = lon_rad * 180.0 / datum::pi;

    // Preliminary calculation for latitude
    double p = sqrt(X * X + Y * Y); // Distance to z-axis
    double lat_rad = atan2(Z, p * (1 - e_sq)); // Initial approximation of latitude
    double lat;
    double N;

    // Iterative solution for latitude to account for the ellipsoidal shape of the Earth
    for (int i = 0; i < 5; ++i) { // 5 iterations are usually sufficient
        N = a / sqrt(1 - e_sq * pow(sin(lat_rad), 2));
        double h = p / cos(lat_rad) - N;
        lat = lat_rad * 180.0 / datum::pi;

        double delta_lat_rad = atan2(Z + e_sq * N * sin(lat_rad), p);
        lat_rad = delta_lat_rad;
    }

    // Compute final altitude
    N = a / sqrt(1 - e_sq * pow(sin(lat_rad), 2));
    double alt = p / cos(lat_rad) - N;

    // Return as an Armadillo vector
    vec result(3);
    result(0) = lat;
    result(1) = lon;
    result(2) = alt;

    return result;
}

vec ned_to_ecef(double x, double y, double z, double lat_ref, double lon_ref, double alt_ref) {
    // Convert reference position to ECEF coordinates
    vec ecef_ref = geo_to_ecef(lat_ref, lon_ref, alt_ref);

    // Convert the reference latitude and longitude from degrees to radians
    double lat_ref_rad = datum::pi * lat_ref / 180.0;
    double lon_ref_rad = datum::pi * lon_ref / 180.0;

    // Inverse rotation matrix for NED to ECEF (transpose of the original ECEF to NED rotation matrix)
    mat R_inv(3, 3);
    R_inv(0, 0) = -sin(lat_ref_rad) * cos(lon_ref_rad);
    R_inv(0, 1) = -sin(lon_ref_rad);
    R_inv(0, 2) = -cos(lat_ref_rad) * cos(lon_ref_rad);
    R_inv(1, 0) = -sin(lat_ref_rad) * sin(lon_ref_rad);
    R_inv(1, 1) = cos(lon_ref_rad);
    R_inv(1, 2) = -cos(lat_ref_rad) * sin(lon_ref_rad);
    R_inv(2, 0) = cos(lat_ref_rad);
    R_inv(2, 1) = 0;
    R_inv(2, 2) = -sin(lat_ref_rad);

    // Convert from NED
    vec ned = {x, y, z};
    vec diff = R_inv * ned;

    // Compute the ECEF coordinates
    vec ecef = {diff(0) + ecef_ref(0), diff(1) + ecef_ref(1), diff(2) + ecef_ref(2)};

    return ecef;
}

vec reverse_rotate_unit_coordinates(const vec& rotated_coords, double roll, double pitch, double yaw) {
    // Convert angles from degrees to radians
    roll = datum::pi * roll / 180.0;
    pitch = datum::pi * pitch / 180.0;
    yaw = datum::pi * yaw / 180.0;

    // Inverse Roll matrix
    mat R_inv_roll = {{1, 0, 0},
                      {0, cos(roll), -sin(roll)},
                      {0, sin(roll), cos(roll)}};

    // Inverse Pitch matrix
    mat R_inv_pitch = {{cos(pitch), 0, sin(pitch)},
                       {0, 1, 0},
                       {-sin(pitch), 0, cos(pitch)}};

    // Inverse Yaw matrix
    mat R_inv_yaw = {{cos(yaw), -sin(yaw), 0},
                     {sin(yaw), cos(yaw), 0},
                     {0, 0, 1}};

    // Combined inverse rotation matrix, reversing the original matrix sequence
    mat R_inv = R_inv_roll * R_inv_pitch * R_inv_yaw;

    // Apply inverse rotation
    vec unit_coords = R_inv * rotated_coords;

    return unit_coords;
}

vec radar_to_unit_coords(const vec& radar_coords, double x_offset, double y_offset, double z_offset) {
    // Create an offset vector
    vec offset = {x_offset, y_offset, z_offset};

    // Calculate unit coordinates by adding the offset
    vec unit_coords = radar_coords + offset;

    return unit_coords;
}

vec reverse_rotate_radar_coords(const vec& rotated_radar_coords, double roll, double pitch, double yaw) {
    // Get the combined rotation matrix for the radar
    mat R = radar_rotation_matrices(roll, pitch, yaw);

    // Compute the inverse of the rotation matrix, which is the transpose of the rotation matrix
    // because rotation matrices are orthogonal
    mat R_inv = R.t();

    // Apply the inverse rotation to the rotated radar coordinates to retrieve the original coordinates
    vec radar_coords = R_inv * rotated_radar_coords;

    return radar_coords;
}

// Function to revert the swapping of X and Y coordinates, and negate the Y (now former X)
vec centric_to_radar(const vec& output_coords) {
    vec radar_coords(3);
    radar_coords(0) = -output_coords(1);  // Negate the new X (former Y) and swap back
    radar_coords(1) = output_coords(0);   // Swap Y with X
    radar_coords(2) = output_coords(2);   // Z remains unchanged

    return radar_coords;
}

vec radar_to_geo_output(const vec& radar_coords, double radar_roll, double radar_pitch, double radar_yaw, double radar_lat, double radar_lon, double radar_alt){

    vec rotated_radar_coords_reversed = centric_to_radar(radar_coords);
    vec radar_coord_reversed = reverse_rotate_radar_coords(rotated_radar_coords_reversed, radar_roll, radar_pitch, radar_yaw);
    vec rotated_unit_coord_reversed = radar_to_unit_coords(radar_coord_reversed, 0, 0, 0);
    vec unit_coord_reversed = reverse_rotate_unit_coordinates(rotated_unit_coord_reversed, 0, 0, 0);
    vec ned_coord_reversed = {-unit_coord_reversed(0), unit_coord_reversed(1), -unit_coord_reversed(2)};
    vec ecef_coord_reversed = ned_to_ecef(ned_coord_reversed(0), ned_coord_reversed(1), ned_coord_reversed(2), radar_lat, radar_lon, radar_alt);
    vec long_lat_alt_reversed = ecef_to_geo(ecef_coord_reversed(0), ecef_coord_reversed(1), ecef_coord_reversed(2));
    return long_lat_alt_reversed;
}

#endif //COORDCONVERTERCPP_RADARTOGEOCOORDCONVERTER_H
