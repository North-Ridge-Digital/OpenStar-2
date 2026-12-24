#pragma once
// The few engine math routines whose rounding shows in saved values: Matrix::rotate_x/y/z 005DD710 / 005DD8B0 / 005DDA50, Matrix::scale 005DD340,
// Vertex3D::operator*= 004C4C40 (row vector times matrix) and TRANSFORMATION::set_center 006755F0. The matrix holds doubles (the decompiler's float casts are
// artefacts; checked against the corpus: SCENE::SCENE's camera directions only reproduce with double sin/cos and no float rounding of the elements).
#include "videlicet/scene_doc.hpp"

#include <cmath>

namespace videlicet::scene_edit::native_math {

struct Matrix {
    double m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    static constexpr double kDegrees = 3.14159265358979323846 / 180.0;  // __basedata.lfData[2]
    void rotate_y(float angle) {
        if (angle == 0.0f) return;
        const double a = static_cast<double>(angle) * kDegrees, c = std::cos(a), s = std::sin(a);
        for (int col = 0; col < 4; ++col) {
            const double m0 = m[col], m8 = m[8 + col];
            m[col] = m0 * c - m8 * s;
            m[8 + col] = m8 * c + m0 * s;
        }
    }
    void rotate_x(float angle) {
        if (angle == 0.0f) return;
        const double a = static_cast<double>(angle) * kDegrees, c = std::cos(a), s = std::sin(a);
        for (int col = 0; col < 4; ++col) {
            const double m4 = m[4 + col], m8 = m[8 + col];
            m[4 + col] = m4 * c + m8 * s;
            m[8 + col] = m8 * c - m4 * s;
        }
    }
    void rotate_z(float angle) {
        if (angle == 0.0f) return;
        const double a = static_cast<double>(angle) * kDegrees, c = std::cos(a), s = std::sin(a);
        for (int col = 0; col < 4; ++col) {
            const double m0 = m[col], m4 = m[4 + col];
            m[col] = m0 * c + m4 * s;
            m[4 + col] = m4 * c - m0 * s;
        }
    }
    // Matrix::translate(x, y, z) 005DCDC0: the translation is applied first, i.e. the offset is transformed by the matrix and added to its translation column
    void translate(float x, float y, float z) {
        for (int row = 0; row < 4; ++row) m[12 + row] += m[row] * x + m[4 + row] * y + m[8 + row] * z;
    }
    void scale(float x, float y, float z) {
        if (x != 0.0f) for (int i = 0; i < 4; ++i) m[i] *= x;
        if (y != 0.0f) for (int i = 4; i < 8; ++i) m[i] *= y;
        if (z != 0.0f) for (int i = 8; i < 12; ++i) m[i] *= z;
    }
    // Vertex3D::operator*=(Matrix): v' = (m[0] x + m[4] y + m[8] z + m[12], m[1] x + m[5] y + m[9] z + m[13], m[2] x + m[6] y + m[10] z + m[14])
    doc::Vec3 apply(doc::Vec3 v) const {
        const double x = v.x, y = v.y, z = v.z;
        return {static_cast<float>(m[0] * x + m[4] * y + m[8] * z + m[12]), static_cast<float>(m[1] * x + m[5] * y + m[9] * z + m[13]),
                static_cast<float>(m[2] * x + m[6] * y + m[10] * z + m[14])};
    }
};

// TRANSFORMATION::set_center 006755F0
inline void set_center(doc::TransformationDoc& t, doc::Vec3 c) {
    const doc::Vec3 diff{c.x - t.center.x, c.y - t.center.y, c.z - t.center.z};  // float differences
    t.center = c;
    Matrix m;
    // auto_rotation == 2 (FOLLOW_PATH) first rotates by track_rot, runtime state that is zero in a file: a no-op here
    m.rotate_x(t.rotation.rot.x);
    m.rotate_y(t.rotation.rot.y);
    m.rotate_z(t.rotation.rot.z);
    m.scale(t.scaling.scale.x, t.scaling.scale.y, t.scaling.scale.z);
    const doc::Vec3 moved = m.apply(diff);
    t.position.pos.x = t.position.pos.x - moved.x;
    t.position.pos.y = t.position.pos.y - moved.y;
    t.position.pos.z = t.position.pos.z - moved.z;
}

// ROTATION::set_relative_x / _y / _z 0063D8C0 / 0063D9C0 / 0063DAC0: an identity Matrix turned by rot.x, rot.y, rot.z and then by `value` about the one axis,
// read back by Matrix::get_rotation 00428880. This Matrix is the engine's float one (16 floats): Matrix::rotate_x 005DD710 rounds the angle in radians, its cosine and
// its sine to float and every new element to float after a double multiply add. rotate_y / rotate_z are taken to round the same way (INFERRED from rotate_x).
struct FloatMatrix {
    float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    // the pair (i, j) of every column: m[i] = m[i] c + m[j] s, m[j] = m[j] c - m[i] s (rotate_x: 4 / 8, rotate_z: 0 / 4, rotate_y: 8 / 0)
    void turn(float angle, int i, int j) {
        if (angle == 0.0f) return;
        const float a = static_cast<float>(static_cast<double>(angle) * Matrix::kDegrees);
        const float c = static_cast<float>(std::cos(static_cast<double>(a))), s = static_cast<float>(std::sin(static_cast<double>(a)));
        for (int col = 0; col < 4; ++col) {
            const double mi = m[i + col], mj = m[j + col];
            m[i + col] = static_cast<float>(mi * c + mj * s);
            m[j + col] = static_cast<float>(mj * c - mi * s);
        }
    }
    void rotate_x(float a) { turn(a, 4, 8); }
    void rotate_y(float a) { turn(a, 8, 0); }
    void rotate_z(float a) { turn(a, 0, 4); }
    // Matrix::get_rotation 00428880 (radians to degrees by __basedata.lfData[3] rounded to float); a degenerate matrix leaves the outputs as they were
    void get_rotation(float& x, float& y, float& z) const {
        const double c0 = static_cast<double>(m[0] * m[0]);
        const float r0 = static_cast<float>(static_cast<double>(m[1] * m[1]) + c0 + static_cast<double>(m[2] * m[2]));
        const float r1 = m[4] * m[4] + m[5] * m[5] + m[6] * m[6];
        const float r2 = m[8] * m[8] + m[9] * m[9] + m[10] * m[10];
        const float tiny = 0.00000011920929f;
        const auto root = [](float v) { return static_cast<float>(std::sqrt(static_cast<double>(v))); };
        if (r0 > tiny && r1 > tiny && r2 > tiny) {
            const float cos_y = static_cast<float>(std::sqrt(static_cast<double>(static_cast<float>(static_cast<double>(m[4] * m[4] / r1) + c0 / r0))));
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
        const double k = static_cast<float>(180.0 / 3.14159265358979323846);
        x = static_cast<float>(static_cast<double>(x) * k);
        y = static_cast<float>(static_cast<double>(y) * k);
        z = static_cast<float>(static_cast<double>(z) * k);
    }
};

// `axis` 0 / 1 / 2 = X / Y / Z
inline void rotation_set_relative(doc::Vec3& rot, int axis, float value) {
    FloatMatrix m;
    m.rotate_x(rot.x);
    m.rotate_y(rot.y);
    m.rotate_z(rot.z);
    if (axis == 0) m.rotate_x(value);
    else if (axis == 1) m.rotate_y(value);
    else m.rotate_z(value);
    float x = value, y = 0.0f, z = 0.0f;  // the outputs are the caller's locals: `value` and two uninitialised floats (a degenerate matrix cannot come from rotations)
    m.get_rotation(x, y, z);
    rot = {x, y, z};
}

}  // namespace videlicet::scene_edit::native_math
