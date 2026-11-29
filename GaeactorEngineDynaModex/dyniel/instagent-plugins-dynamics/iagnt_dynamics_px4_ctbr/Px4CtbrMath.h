#ifndef PX4CTBRMATH_H
#define PX4CTBRMATH_H

#include <algorithm>
#include <cmath>

namespace px4_ctbr {

constexpr double kPi = 3.14159265358979323846;
constexpr double kDegToRad = kPi / 180.0;
constexpr double kRadToDeg = 180.0 / kPi;

struct Vec3
{
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

struct Quat
{
    double w = 1.0;
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

inline double clamp(double value, double min_value, double max_value)
{
    return std::max(min_value, std::min(max_value, value));
}

inline double sqr(double value)
{
    return value * value;
}

inline Vec3 operator+(const Vec3& lhs, const Vec3& rhs)
{
    return {lhs.x + rhs.x, lhs.y + rhs.y, lhs.z + rhs.z};
}

inline Vec3 operator-(const Vec3& lhs, const Vec3& rhs)
{
    return {lhs.x - rhs.x, lhs.y - rhs.y, lhs.z - rhs.z};
}

inline Vec3 operator-(const Vec3& value)
{
    return {-value.x, -value.y, -value.z};
}

inline Vec3 operator*(const Vec3& value, double scale)
{
    return {value.x * scale, value.y * scale, value.z * scale};
}

inline Vec3 operator*(double scale, const Vec3& value)
{
    return value * scale;
}

inline Vec3 operator/(const Vec3& value, double scale)
{
    return {value.x / scale, value.y / scale, value.z / scale};
}

inline Vec3& operator+=(Vec3& lhs, const Vec3& rhs)
{
    lhs.x += rhs.x;
    lhs.y += rhs.y;
    lhs.z += rhs.z;
    return lhs;
}

inline double norm(const Vec3& value)
{
    return std::sqrt(sqr(value.x) + sqr(value.y) + sqr(value.z));
}

inline Quat operator+(const Quat& lhs, const Quat& rhs)
{
    return {lhs.w + rhs.w, lhs.x + rhs.x, lhs.y + rhs.y, lhs.z + rhs.z};
}

inline Quat operator*(const Quat& value, double scale)
{
    return {value.w * scale, value.x * scale, value.y * scale, value.z * scale};
}

inline Quat multiply(const Quat& lhs, const Quat& rhs)
{
    return {
        lhs.w * rhs.w - lhs.x * rhs.x - lhs.y * rhs.y - lhs.z * rhs.z,
        lhs.w * rhs.x + lhs.x * rhs.w + lhs.y * rhs.z - lhs.z * rhs.y,
        lhs.w * rhs.y - lhs.x * rhs.z + lhs.y * rhs.w + lhs.z * rhs.x,
        lhs.w * rhs.z + lhs.x * rhs.y - lhs.y * rhs.x + lhs.z * rhs.w
    };
}

inline Quat normalize(const Quat& value)
{
    const double length = std::sqrt(sqr(value.w) + sqr(value.x) + sqr(value.y) + sqr(value.z));
    if (length <= 1e-12 || !std::isfinite(length)) {
        return {};
    }
    return {value.w / length, value.x / length, value.y / length, value.z / length};
}

inline double normalize360(double deg)
{
    double value = std::fmod(deg, 360.0);
    if (value < 0.0) {
        value += 360.0;
    }
    return value;
}

inline Quat quatFromEulerDeg(double roll_deg, double pitch_deg, double yaw_deg)
{
    const double cr = std::cos(roll_deg * kDegToRad * 0.5);
    const double sr = std::sin(roll_deg * kDegToRad * 0.5);
    const double cp = std::cos(pitch_deg * kDegToRad * 0.5);
    const double sp = std::sin(pitch_deg * kDegToRad * 0.5);
    const double cy = std::cos(yaw_deg * kDegToRad * 0.5);
    const double sy = std::sin(yaw_deg * kDegToRad * 0.5);

    return normalize({
        cy * cp * cr + sy * sp * sr,
        cy * cp * sr - sy * sp * cr,
        sy * cp * sr + cy * sp * cr,
        sy * cp * cr - cy * sp * sr
    });
}

inline void quatToMatrix(const Quat& q, double r[3][3])
{
    const double ww = q.w * q.w;
    const double xx = q.x * q.x;
    const double yy = q.y * q.y;
    const double zz = q.z * q.z;
    const double wx = q.w * q.x;
    const double wy = q.w * q.y;
    const double wz = q.w * q.z;
    const double xy = q.x * q.y;
    const double xz = q.x * q.z;
    const double yz = q.y * q.z;

    r[0][0] = ww + xx - yy - zz;
    r[0][1] = 2.0 * (xy - wz);
    r[0][2] = 2.0 * (xz + wy);
    r[1][0] = 2.0 * (xy + wz);
    r[1][1] = ww - xx + yy - zz;
    r[1][2] = 2.0 * (yz - wx);
    r[2][0] = 2.0 * (xz - wy);
    r[2][1] = 2.0 * (yz + wx);
    r[2][2] = ww - xx - yy + zz;
}

inline Vec3 rotateBodyToNed(const Quat& q_nb, const Vec3& body)
{
    double r[3][3];
    quatToMatrix(q_nb, r);
    return {
        r[0][0] * body.x + r[0][1] * body.y + r[0][2] * body.z,
        r[1][0] * body.x + r[1][1] * body.y + r[1][2] * body.z,
        r[2][0] * body.x + r[2][1] * body.y + r[2][2] * body.z
    };
}

inline Vec3 rotateNedToBody(const Quat& q_nb, const Vec3& ned)
{
    double r[3][3];
    quatToMatrix(q_nb, r);
    return {
        r[0][0] * ned.x + r[1][0] * ned.y + r[2][0] * ned.z,
        r[0][1] * ned.x + r[1][1] * ned.y + r[2][1] * ned.z,
        r[0][2] * ned.x + r[1][2] * ned.y + r[2][2] * ned.z
    };
}

inline void eulerFromQuatDeg(const Quat& q_nb, double& roll_deg, double& pitch_deg, double& yaw_deg)
{
    double r[3][3];
    quatToMatrix(q_nb, r);

    const double sin_pitch = clamp(-r[2][0], -1.0, 1.0);
    const double pitch = std::asin(sin_pitch);
    const double roll = std::atan2(r[2][1], r[2][2]);
    const double yaw = std::atan2(r[1][0], r[0][0]);

    roll_deg = roll * kRadToDeg;
    pitch_deg = pitch * kRadToDeg;
    yaw_deg = normalize360(yaw * kRadToDeg);
}

} // namespace px4_ctbr

#endif // PX4CTBRMATH_H
