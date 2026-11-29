//
// Created by MiratPH on 2024/4/12.
//
#ifndef COORDCONVERTERCPP_GEOTORADARCOORDCONVERTER_H
#define COORDCONVERTERCPP_GEOTORADARCOORDCONVERTER_H

#include <armadillo>

using namespace arma;

// Function to convert geographic coordinates to ECEF coordinates
vec geo_to_ecef(double lat, double lon, double alt) {
    // WGS84 ellipsoid constants
    const double a = 6378137.0; // semi-major axis, meters
    const double e_sq = 0.00669437999014; // eccentricity squared

    // Convert latitude and longitude from degrees to radians
    double lat_rad = datum::pi * lat / 180.0;
    double lon_rad = datum::pi * lon / 180.0;

    // Prime vertical radius of curvature
    double N = a / sqrt(1 - e_sq * pow(sin(lat_rad), 2));

    // ECEF coordinates
    double X = (N + alt) * cos(lat_rad) * cos(lon_rad);
    double Y = (N + alt) * cos(lat_rad) * sin(lon_rad);
    double Z = (N * (1 - e_sq) + alt) * sin(lat_rad);

    // Return as an Armadillo vector
    vec result(3);
    result(0) = X;
    result(1) = Y;
    result(2) = Z;

    return result;
}

// Function to convert ECEF coordinates to NED coordinates
vec ecef_to_ned(double x, double y, double z, double lat_ref, double lon_ref, double alt_ref) {
    // Convert reference position to ECEF coordinates
    vec ecef_ref = geo_to_ecef(lat_ref, lon_ref, alt_ref);

    // Compute the difference vector
    double dx = x - ecef_ref(0);
    double dy = y - ecef_ref(1);
    double dz = z - ecef_ref(2);

    // Convert the reference latitude and longitude from degrees to radians
    double lat_ref_rad = datum::pi * lat_ref / 180.0;
    double lon_ref_rad = datum::pi * lon_ref / 180.0;

    // Rotation matrix from ECEF to NED
    mat R(3, 3);
    R(0, 0) = -sin(lat_ref_rad) * cos(lon_ref_rad);
    R(0, 1) = -sin(lat_ref_rad) * sin(lon_ref_rad);
    R(0, 2) = cos(lat_ref_rad);
    R(1, 0) = -sin(lon_ref_rad);
    R(1, 1) = cos(lon_ref_rad);
    R(1, 2) = 0;
    R(2, 0) = -cos(lat_ref_rad) * cos(lon_ref_rad);
    R(2, 1) = -cos(lat_ref_rad) * sin(lon_ref_rad);
    R(2, 2) = -sin(lat_ref_rad);

    // Convert to NED
    vec diff = {dx, dy, dz};
    vec ned = R * diff;

    return ned;
}

//对于单位本身，以及雷达本身，后方为X，右方为Y，上方为Z

// Function to rotate unit coordinates by roll, pitch, and yaw
vec rotate_unit_coordinates(const vec& unit_coords, double roll, double pitch, double yaw) {
    // Convert angles from degrees to radians
    roll = datum::pi * roll / 180.0;
    pitch = datum::pi * pitch / 180.0;
    yaw = datum::pi * yaw / 180.0;

    // Roll matrix
    mat R_roll = {{1, 0, 0},
                  {0, cos(roll), sin(roll)},
                  {0, -sin(roll), cos(roll)}};

    // Pitch matrix
    mat R_pitch = {{cos(pitch), 0, -sin(pitch)},
                   {0, 1, 0},
                   {sin(pitch), 0, cos(pitch)}};

    // Yaw matrix
    mat R_yaw = {{cos(yaw), sin(yaw), 0},
                 {-sin(yaw), cos(yaw), 0},
                 {0, 0, 1}};

    // Combined rotation matrix
    mat R = R_yaw * R_pitch * R_roll;

    // Apply rotation
    vec rotated_coords = R * unit_coords;

    return rotated_coords;
}

// Function to calculate radar coordinates by applying an offset to unit coordinates
vec unit_to_radar_coords(const vec& unit_coords, double x_offset, double y_offset, double z_offset) {
    // Create an offset vector
    vec offset = {x_offset, y_offset, z_offset};

    // Calculate radar coordinates by applying the offset
    vec radar_coords = unit_coords - offset;

    return radar_coords;
}

// Function to create and return combined rotation matrices for radar orientation based on roll, pitch, and yaw
mat radar_rotation_matrices(double roll, double pitch, double yaw) {
    // Convert angles from degrees to radians
    roll = datum::pi * roll / 180.0;
    pitch = datum::pi * pitch / 180.0;
    yaw = datum::pi * yaw / 180.0;

    // Rotation matrix for roll
    mat R_roll = {{1, 0, 0},
                  {0, cos(roll), sin(roll)},
                  {0, -sin(roll), cos(roll)}};

    // Corrected rotation matrix for pitch (to ensure positive pitch moves the back down)
    mat R_pitch = {{cos(pitch), 0, -sin(pitch)},
                   {0, 1, 0},
                   {sin(pitch), 0, cos(pitch)}};

    // Rotation matrix for yaw
    mat R_yaw = {{cos(yaw), sin(yaw), 0},
                 {-sin(yaw), cos(yaw), 0},
                 {0, 0, 1}};

    // Combined rotation matrix, yaw -> pitch -> roll
    mat R_combined = R_yaw * R_pitch * R_roll;

    return R_combined;
}

// Function to rotate radar coordinates based on roll, pitch, and yaw angles
vec rotate_radar_coords(const vec& radar_coords, double roll, double pitch, double yaw) {
    // Get the combined rotation matrix for the radar
    mat R = radar_rotation_matrices(roll, pitch, yaw);

    // Apply rotation to the radar coordinates
    vec rotated_radar_coords = R * radar_coords;

    return rotated_radar_coords;
}

// Function to swap the X and Y coordinates, and negate the X (now former Y)
vec radar_to_output_coords(const vec& rotated_radar_coords) {
    vec output_coords(3);
    output_coords(0) = rotated_radar_coords(1);  // Swap X with Y
    output_coords(1) = -rotated_radar_coords(0); // Negate the new Y (former X)
    output_coords(2) = rotated_radar_coords(2);  // Z remains unchanged

    return output_coords;
}

// Function to calculate the full transformation chain from geographic coordinates to output coordinates
vec geo_to_radar_output(double lat_ref, double lon_ref, double alt_ref,
                        double lat_target, double lon_target, double alt_target,
                        double unit_roll, double unit_pitch, double unit_yaw,
                        vec radar_offset, double radar_roll, double radar_pitch, double radar_yaw) {
    // Convert target geographic coordinates to ECEF
    vec ecef_target = geo_to_ecef(lat_target, lon_target, alt_target);

    // Convert ECEF to NED relative to the reference position
    vec ned = ecef_to_ned(ecef_target(0), ecef_target(1), ecef_target(2), lat_ref, lon_ref, alt_ref);

    // Convert NED to unit coordinates
    vec unit_coords = {-ned(0), ned(1), -ned(2)};

    // Rotate the unit coordinates
    vec rotated_unit_coords = rotate_unit_coordinates(unit_coords, unit_roll, unit_pitch, unit_yaw);

    // Convert unit coordinates to radar coordinates
    vec radar_coords = unit_to_radar_coords(rotated_unit_coords, radar_offset(0), radar_offset(1), radar_offset(2));

    // Rotate the radar coordinates
    vec rotated_radar_coords = rotate_radar_coords(radar_coords, radar_roll, radar_pitch, radar_yaw);

    // Convert radar coordinates to output coordinates
    vec output_coords = radar_to_output_coords(rotated_radar_coords);

    return output_coords;
}

vec geo_to_radar_output_without_euler(double lat_ref, double lon_ref, double alt_ref,
                                      double lat_target, double lon_target, double alt_target)
{
    double unit_roll = 0, unit_pitch = 0, unit_yaw = 0;
    vec radar_offset = {0,0,0};
    double radar_roll = 0, radar_pitch = 0, radar_yaw = 0;

    return geo_to_radar_output(lat_ref, lon_ref, alt_ref, lat_target, lon_target, alt_target,
                               unit_roll, unit_pitch, unit_yaw, radar_offset,
                               radar_roll, radar_pitch, radar_yaw);
}

#endif //COORDCONVERTERCPP_GEOTORADARCOORDCONVERTER_H
