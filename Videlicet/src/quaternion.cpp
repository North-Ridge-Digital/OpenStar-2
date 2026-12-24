// AN_CHANNEL_ROTATE::DoAnimateCalculation 004296C0's QUATERNION segment, shared by playback (RotationTrack) and the Artist's KEY UPDATE.
#include "videlicet/runtime.hpp"
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace videlicet::runtime {
namespace {

// QUATERNION (viz.exe 00427F80 ..): x, y, z, w as doubles; the matrices of the conversions are the engine's float Matrix. The angle constants are __basedata.lfData
// (CvPvwLicenseClient::updateBaseData 00590F40: [0] pi, [2] pi / 180, [3] 180 / pi).
struct Quaternion {
    double x = 0, y = 0, z = 0, w = 1;
};
using FloatMatrix = std::array<float, 16>;
constexpr double kPi = 3.141592653589793, kDegToRad = 0.0174532925199433, kRadToDeg = 57.29577951308232;
FloatMatrix identity_matrix() {return {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};}
// Matrix::rotate_x 005DD710 / rotate_y 005DD8B0 / rotate_z 005DDA50: the angle in radians is stored as a float before cos / sin; two rows (x: 1 and 2, y: 0 and 2, z: 0 and 1)
// are mixed, each element rounded to float
void rotate_rows(FloatMatrix& m, float angle, int a, int b, bool y_axis) {
    if (angle == 0.0f) return;
    const float radians = static_cast<float>(static_cast<double>(angle) * kDegToRad);
    const double c = std::cos(static_cast<double>(radians)), s = std::sin(static_cast<double>(radians));
    for (int i = 0; i < 4; ++i) {
        const double p = m[static_cast<std::size_t>(4 * a + i)], q = m[static_cast<std::size_t>(4 * b + i)];
        if (y_axis) {  // rotate_y: row 0 = r0 c - r2 s, row 2 = r2 c + r0 s
            m[static_cast<std::size_t>(4 * a + i)] = static_cast<float>(p * c - q * s);
            m[static_cast<std::size_t>(4 * b + i)] = static_cast<float>(q * c + p * s);
        } else {  // rotate_x (rows 1, 2) and rotate_z (rows 0, 1): row a = ra c + rb s, row b = rb c - ra s
            m[static_cast<std::size_t>(4 * a + i)] = static_cast<float>(p * c + q * s);
            m[static_cast<std::size_t>(4 * b + i)] = static_cast<float>(q * c - p * s);
        }
    }
}
// QUATERNION::set(Matrix &) 00427FB0, with the sign flip of x, y, z at its end
Quaternion quaternion_of(const FloatMatrix& m) {
    Quaternion q;
    const double v2 = m[5], v3 = m[10], trace = static_cast<double>(m[0]) + v2 + v3;
    std::size_t big = m[0] <= v2 ? 5 : 0;
    if (m[big] <= v3) big = 10;
    if (m[big] <= trace) {
        const double s = std::sqrt(trace + 1.0);
        q.x = (static_cast<double>(m[6]) - m[9]) * (0.5 / s);
        q.y = (static_cast<double>(m[8]) - m[2]) * (0.5 / s);
        q.z = (static_cast<double>(m[1]) - m[4]) * (0.5 / s);
        q.w = s * 0.5;
    } else {
        double f, p, n;
        if (big == 5) {
            const double s = std::sqrt(static_cast<double>(m[5]) - m[0] - v3 + 1.0);
            f = 0.5 / s;
            q.x = (static_cast<double>(m[4]) + m[1]) * f;
            q.y = s * 0.5;
            q.z = (static_cast<double>(m[9]) + m[6]) * f;
            p = m[8];
            n = m[2];
        } else if (big == 10) {
            const double s = std::sqrt(v3 - (static_cast<double>(m[0]) + m[5]) + 1.0);
            f = 0.5 / s;
            q.x = (static_cast<double>(m[8]) + m[2]) * f;
            q.y = (static_cast<double>(m[9]) + m[6]) * f;
            q.z = s * 0.5;
            p = m[1];
            n = m[4];
        } else {
            const double s = std::sqrt(static_cast<double>(m[0]) - m[5] - v3 + 1.0);
            f = 0.5 / s;
            q.x = s * 0.5;
            q.y = (static_cast<double>(m[4]) + m[1]) * f;
            q.z = (static_cast<double>(m[8]) + m[2]) * f;
            p = m[6];
            n = m[9];
        }
        q.w = (p - n) * f;
    }
    q.x *= -1.0;
    q.y *= -1.0;
    q.z *= -1.0;
    return q;
}
// QUATERNION::set(float, float, float) 00428B80 (AN_KEY_ROTATE::set_value 00428F40 and Load keep the key's quaternion so): rotate_x, then y, then z of the identity
Quaternion quaternion_of(const std::array<float, 3>& degrees) {
    auto m = identity_matrix();
    rotate_rows(m, degrees[0], 1, 2, false);
    rotate_rows(m, degrees[1], 0, 2, true);
    rotate_rows(m, degrees[2], 0, 1, false);
    return quaternion_of(m);
}
// QUATERNION::interpolate 00428430: slerp with `spin` extra half turns of the half angle (spin * pi); `t` is a float parameter and keeps the sine ratio as a float
Quaternion interpolate(const Quaternion& a, const Quaternion& b, float t, int spin) {
    double dot = b.x * a.x + b.w * a.w + b.y * a.y + b.z * a.z, sign = 1.0, from;
    if (dot < 0.0) {
        dot = -0.0 - dot;
        sign = -1.0;
    }
    if (1.0 - dot <= 0.0001) from = 1.0 - static_cast<double>(t);
    else {
        const double theta = std::acos(dot), sin_theta = std::sin(theta);
        const double phi = static_cast<double>(t) * (static_cast<double>(spin) * kPi + theta);
        from = std::sin(theta - phi) / sin_theta;
        t = static_cast<float>(std::sin(phi) / sin_theta);
    }
    const auto to = static_cast<float>(static_cast<double>(t) * sign);
    return {to * b.x + a.x * from, to * b.y + a.y * from, to * b.z + a.z * from, to * b.w + from * a.w};
}
}  // namespace

// Matrix::get_rotation 00428880's last step: the factor __basedata.lfData[3] (180 / pi) is converted to float (cvtpd2ps) and back to double before the multiply,
// so the product is float(x * 57.295780181884766), not float(x * 57.29577951308232): the last bit differs for about one angle in seven.
float matrix_radians_to_degrees(float radians) {
    const double factor = static_cast<double>(static_cast<float>(kRadToDeg));
    return static_cast<float>(static_cast<double>(radians) * factor);
}

namespace {

// QUATERNION::get(float &, float &, float &) 00428C40: the matrix of QUATERNION::get(Matrix &) 004282A0, then Matrix::get_rotation 00428880 (degrees)
std::array<float, 3> euler_of(const Quaternion& q) {
    auto m = identity_matrix();
    const double xz = q.z * q.x * 2.0, wx = q.w * q.x * 2.0, xx = q.x * q.x * 2.0, zz = q.z * q.z * 2.0, wz = q.w * q.z * 2.0, xy = q.y * q.x * 2.0, wy = q.w * q.y * 2.0;
    const double yy = q.y * q.y * 2.0, yz = q.z * q.y * 2.0;
    m[0] = static_cast<float>(1.0 - (zz + yy));
    m[1] = static_cast<float>(xy - wz);
    m[4] = static_cast<float>(wz + xy);
    m[5] = static_cast<float>(1.0 - (zz + xx));
    m[10] = static_cast<float>(1.0 - (yy + xx));
    m[8] = static_cast<float>(xz - wy);
    m[9] = static_cast<float>(yz + wx);
    m[2] = static_cast<float>(wy + xz);
    m[6] = static_cast<float>(yz - wx);
    float x = 0, y = 0, z = 0;  // DoAnimateCalculation's locals; untouched for a degenerate matrix
    const double c0 = static_cast<double>(m[0] * m[0]);
    const float r0 = static_cast<float>(static_cast<double>(m[1] * m[1]) + c0 + static_cast<double>(m[2] * m[2]));
    const float r1 = m[4] * m[4] + m[5] * m[5] + m[6] * m[6];
    const float r2 = m[8] * m[8] + m[9] * m[9] + m[10] * m[10];
    const float tiny = 0.00000011920929f;
    if (r0 > tiny && r1 > tiny && r2 > tiny) {
        const float cos_y = static_cast<float>(std::sqrt(static_cast<double>(static_cast<float>(static_cast<double>(m[4] * m[4] / r1) + c0 / r0))));
        const auto root = [](float v) {return static_cast<float>(std::sqrt(static_cast<double>(v)));};
        if (cos_y <= 0.0000019073486f) {
            x = static_cast<float>(std::atan2(static_cast<double>(m[6] / root(r0)), static_cast<double>(m[5] / root(r1))));
            y = static_cast<float>(std::atan2(static_cast<double>(m[8] / root(r2)), static_cast<double>(cos_y)));
            z = 0.0f;
        } else {
            x = static_cast<float>(std::atan2(static_cast<double>(-m[9]), static_cast<double>(m[10])));
            y = static_cast<float>(std::atan2(static_cast<double>(m[8] / root(r2)), static_cast<double>(cos_y)));
            z = static_cast<float>(std::atan2(static_cast<double>(-m[4] / root(r1)), static_cast<double>(m[0] / root(r0))));
        }
    }
    return {matrix_radians_to_degrees(x), matrix_radians_to_degrees(y), matrix_radians_to_degrees(z)};
}

}  // namespace

std::array<float, 3> quaternion_rotation(const std::array<float, 3>& before, const std::array<float, 3>& after, float t, std::int32_t spins) {
    return euler_of(interpolate(quaternion_of(before), quaternion_of(after), t, spins));
}

}  // namespace videlicet::runtime
