// The render window's mouse handling: SCENE_EDITOR::OnXButtonDown 0064CD70, OnMouseMove 0064C150, OnXButtonUp 006521E0, OnKeyUp 0064BF30, select_container 0064D990,
// move_container 0064DEC0, perform_picking 00648740, Rendercamera::set_em_rotation 00624570 / set_em_orbit 006205E0 / set_em_position 006203C0 / set_em_fovy 0061E0C0,
// Vertex3D::unproject 004C5010 / get_rotations 004C4770, RENDERER_BASE UNPROJECT (renderbase_command 006375E0). docs/ARTIST_VIEWPORT.md says what is not reconstructed.
#include "videlicet/viewport.hpp"

#include "native_math.hpp"
#include "ops.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace videlicet::viewport {

using doc::Vec3;

namespace {
constexpr double kPi = 3.14159265358979323846;
float f32(double v) { return static_cast<float>(v); }
}  // namespace

// ---- camera editing -------------------------------------------------------------------------------------------------------------
void update_direction(CameraPose& pose) {
    // Rendercamera::Update_Direction 0061E9B0 (the same computation as the camera commands PAN / TILT / TWIST, camera_light_ops.cpp)
    const Vec3 d = pose.direction;
    const float squared = d.x * d.x + d.y * d.y + d.z * d.z;
    const double length = std::sqrt(static_cast<double>(squared));
    scene_edit::native_math::Matrix m;
    m.rotate_y(pose.pan);
    m.rotate_x(pose.tilt);
    pose.direction = m.apply(Vec3{0.0f, 0.0f, static_cast<float>(-0.0 - length)});
}

std::array<float, 2> get_rotations(const Vec3& v) {
    float xrot = 0, yrot = 0;
    if (v.z != 0.0f) {
        yrot = -f32(std::atan2(static_cast<double>(v.x), static_cast<double>(v.z)));
        const float squared = v.z * v.z + v.x * v.x;
        const float root = f32(std::sqrt(static_cast<double>(squared)));
        xrot = f32(std::atan2(static_cast<double>(v.y), static_cast<double>(root)));
    } else if (v.y != 0.0f) {
        yrot = -f32(std::atan2(static_cast<double>(v.x), 0.0));
        xrot = f32(std::atan2(static_cast<double>(v.y), static_cast<double>(std::fabs(v.x))));
    } else {
        yrot = f32(v.x >= 0.0f ? -(kPi / 2) : (kPi / 2));  // -0.0 - lfData[1], or lfData[1]
        xrot = 0.0f;
    }
    const double degrees = 180.0 / kPi;  // __basedata.lfData[3]
    return {f32(static_cast<double>(xrot) * degrees), f32(static_cast<double>(yrot) * degrees)};
}

CameraDrag begin_drag(const CameraPose& pose, int mouse_x, int mouse_y) {
    CameraDrag drag;
    drag.start = pose;
    // set_em_orbit: remember_point_of_interest = direction + position
    drag.point_of_interest = {pose.direction.x + pose.position.x, f32(static_cast<double>(pose.direction.y) + pose.position.y), f32(static_cast<double>(pose.direction.z) + pose.position.z)};
    drag.old_mouse_x = static_cast<float>(mouse_x);
    drag.old_mouse_y = static_cast<float>(mouse_y);
    return drag;
}

CameraPose em_rotation(const CameraPose& current, const CameraDrag& drag, unsigned pressed, int start_x, int start_y, int x, int y) {
    if (current.locked || pressed == 0) return current;
    CameraPose out = current;
    const double pan_delta = (static_cast<double>(static_cast<float>(start_x)) - static_cast<double>(static_cast<float>(x))) * 0.1;
    const float angle = f32(static_cast<double>(drag.start.pan) - pan_delta);
    const float twist_angle = f32(static_cast<double>(drag.start.twist) - pan_delta);
    const float tilt = f32((static_cast<double>(static_cast<float>(start_y)) - static_cast<double>(static_cast<float>(y))) * 0.1 + static_cast<double>(drag.start.tilt));
    switch (pressed) {
        case 1: out.pan = angle; update_direction(out); break;  // Pan_Absolute 00414610
        case 2: out.tilt = tilt; update_direction(out); break;  // Tilt_Absolute 00414630
        case 3:
            out.pan = angle;
            update_direction(out);
            out.tilt = tilt;
            update_direction(out);
            break;
        case 4: out.twist = twist_angle; update_direction(out); break;  // Twist_Absolute 00414650
        default: return current;
    }
    return out;
}

CameraPose em_orbit(const CameraPose& current, const CameraDrag& drag, unsigned pressed, int start_x, int start_y, int x, int y) {
    if (current.locked || pressed == 0) return current;
    CameraPose out = current;
    const float dx = static_cast<float>(start_x) - static_cast<float>(x);
    const float pan_angle = f32(static_cast<double>(dx) * 0.3);
    const float tilt_angle = f32((static_cast<double>(static_cast<float>(start_y)) - static_cast<double>(static_cast<float>(y))) * -0.3);
    const float factor = f32(1.0 - static_cast<double>(dx) * 0.005);
    const Vec3 poi = drag.point_of_interest;
    scene_edit::native_math::Matrix m;
    m.translate(poi.x, poi.y, poi.z);
    const Vec3 offset{drag.start.position.x - poi.x, drag.start.position.y - poi.y, drag.start.position.z - poi.z};
    if (pressed == 4) {
        m.scale(factor, factor, factor);
        m.translate(offset.x, offset.y, offset.z);
        out.position = {f32(m.m[12]), f32(m.m[13]), f32(m.m[14])};
        out.direction = {poi.x - out.position.x, poi.y - out.position.y, poi.z - out.position.z};
        return out;
    }
    if (pressed == 1 || pressed == 3) m.rotate_y(pan_angle);
    else if (pressed == 2) m.rotate_x(tilt_angle);
    else return current;
    m.translate(offset.x, offset.y, offset.z);
    out.position = {f32(m.m[12]), f32(m.m[13]), f32(m.m[14])};
    const Vec3 look{poi.x - out.position.x, poi.y - out.position.y, f32(-0.0 - static_cast<double>(poi.z - out.position.z))};
    const auto rotations = get_rotations(look);
    out.tilt = rotations[0];
    out.pan = rotations[1];
    update_direction(out);
    return out;
}

CameraPose em_position(const CameraPose& current, CameraDrag& drag, unsigned pressed, int x, int y) {
    if (current.locked) return current;
    // set_em_position mode 1: the offset of the mouse since the last call, split by the buttons, turned by the camera (set_position_relative 00620290)
    const float dx = drag.old_mouse_x - static_cast<float>(x);
    const double dy_double = static_cast<double>(drag.old_mouse_y) - static_cast<double>(y);
    drag.old_mouse_x = static_cast<float>(x);
    drag.old_mouse_y = static_cast<float>(y);
    float ox = dx, oy = f32(dy_double), oz = f32(-0.0 - dy_double);
    switch (pressed) {
        case 1: oy = 0; oz = 0; break;
        case 2: ox = 0; oz = 0; break;
        case 3: oz = 0; break;
        case 4: ox = 0; oy = 0; break;
        case 5: oy = 0; break;
        default: return current;
    }
    CameraPose out = current;
    scene_edit::native_math::Matrix m;
    m.rotate_z(current.twist);
    m.rotate_y(current.pan);
    m.rotate_x(current.tilt);
    const Vec3 moved = m.apply(Vec3{ox, oy, oz});
    out.position = {current.position.x + moved.x, current.position.y + moved.y, current.position.z + moved.z};
    return out;
}

CameraPose em_fovy(const CameraPose& current, const CameraDrag& drag, unsigned pressed, int start_x, int x) {
    if (current.locked || pressed != 1) return current;
    CameraPose out = current;
    const float v = f32(static_cast<double>(drag.start.fovy) - (static_cast<double>(static_cast<float>(start_x)) - static_cast<double>(static_cast<float>(x))) * 0.1);
    out.fovy = v > 100.0f ? 100.0f : (v < 0.0001f ? 0.000099999997f : v);  // Rendercamera::Set_Fovy 00412080
    return out;
}

// ---- projection ------------------------------------------------------------------------------------------------------------------
Matrix4 multiply(const Matrix4& a, const Matrix4& b) {
    Matrix4 out{};
    for (int col = 0; col < 4; ++col)
        for (int row = 0; row < 4; ++row) {
            double sum = 0;
            for (int k = 0; k < 4; ++k) sum += a[k * 4 + row] * b[col * 4 + k];
            out[col * 4 + row] = sum;
        }
    return out;
}

std::optional<Matrix4> invert(const Matrix4& m) {
    // Gauss-Jordan with partial pivoting
    double a[4][8];
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c) {
            a[r][c] = m[c * 4 + r];
            a[r][4 + c] = r == c ? 1.0 : 0.0;
        }
    for (int col = 0; col < 4; ++col) {
        int pivot = col;
        for (int r = col + 1; r < 4; ++r)
            if (std::fabs(a[r][col]) > std::fabs(a[pivot][col])) pivot = r;
        if (std::fabs(a[pivot][col]) < 1e-300) return std::nullopt;
        if (pivot != col)
            for (int c = 0; c < 8; ++c) std::swap(a[pivot][c], a[col][c]);
        const double d = a[col][col];
        for (int c = 0; c < 8; ++c) a[col][c] /= d;
        for (int r = 0; r < 4; ++r) {
            if (r == col) continue;
            const double f = a[r][col];
            if (f == 0) continue;
            for (int c = 0; c < 8; ++c) a[r][c] -= f * a[col][c];
        }
    }
    Matrix4 out{};
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c) out[c * 4 + r] = a[r][4 + c];
    return out;
}

namespace {
std::optional<std::array<double, 4>> transform_point(const Matrix4& m, double x, double y, double z, double w) {
    return std::array<double, 4>{m[0] * x + m[4] * y + m[8] * z + m[12] * w, m[1] * x + m[5] * y + m[9] * z + m[13] * w, m[2] * x + m[6] * y + m[10] * z + m[14] * w,
                                 m[3] * x + m[7] * y + m[11] * z + m[15] * w};
}
}  // namespace

std::optional<Vec3> unproject(const Vec3& window, const Matrix4& model, const Matrix4& view_projection, int width, int height) {
    // gluUnProject with viewport (0, 0, width, height): window coordinates to normalised device coordinates, then the inverse of projection * model
    if (width <= 0 || height <= 0) return std::nullopt;
    const auto inverse = invert(multiply(view_projection, model));
    if (!inverse) return std::nullopt;
    const double nx = window.x * 2.0 / width - 1.0, ny = window.y * 2.0 / height - 1.0, nz = 2.0 * window.z - 1.0;
    const auto p = transform_point(*inverse, nx, ny, nz, 1.0);
    if (!p || (*p)[3] == 0.0) return std::nullopt;
    const double inv_w = 1.0 / (*p)[3];
    return Vec3{f32((*p)[0] * inv_w), f32((*p)[1] * inv_w), f32((*p)[2] * inv_w)};
}

std::optional<Vec3> unproject_to_plane(const CameraPose& camera, const Matrix4& view_projection, int width, int height, int x, int y) {
    if (x == -1 || width <= 0 || height <= 0) return std::nullopt;
    // two points of the pixel's line: the clip space points (nx, ny, 0.01, 1) and (nx, ny, 0.99, 1) solved against the camera's result matrix (Matrix::SolveGauss 0062EF20
    // solves M * w = (x, y, z, 1) and divides by w[3]), exactly as the decompile does (they are not normalised device coordinates)
    const float nx = f32(static_cast<double>(2 * x) / static_cast<double>(width) - 1.0);
    const float ny = f32(static_cast<double>(2 * (height - y)) / static_cast<double>(height) - 1.0);
    const auto inverse = invert(view_projection);
    if (!inverse) return std::nullopt;
    const auto solve = [&](float z) -> std::optional<Vec3> {
        const auto p = transform_point(*inverse, nx, ny, z, 1.0);
        if (!p || std::fabs((*p)[3]) < 2.220446049250313e-16) return std::nullopt;
        const double inv_w = 1.0 / (*p)[3];
        return Vec3{f32((*p)[0] * inv_w), f32((*p)[1] * inv_w), f32((*p)[2] * inv_w)};
    };
    const auto near_point = solve(f32(0.01)), far_point = solve(f32(0.99));
    if (!near_point || !far_point) return std::nullopt;
    // the viewing direction: (0, 0, -1) turned by rotate_y(pan) then rotate_x(tilt), normalised
    scene_edit::native_math::Matrix m;
    m.rotate_y(camera.pan);
    m.rotate_x(camera.tilt);
    Vec3 direction = m.apply(Vec3{0, 0, -1});
    const double length = std::sqrt(static_cast<double>(direction.x) * direction.x + static_cast<double>(direction.y) * direction.y + static_cast<double>(direction.z) * direction.z);
    if (length > 0) direction = {f32(direction.x / length), f32(direction.y / length), f32(direction.z / length)};
    const Vec3 plane_point{f32(static_cast<double>(direction.x) * 500.0 + camera.position.x), f32(static_cast<double>(direction.y) * 500.0 + camera.position.y),
                           f32(static_cast<double>(direction.z) * 500.0 + camera.position.z)};
    const Vec3 line_direction{far_point->x - near_point->x, far_point->y - near_point->y, far_point->z - near_point->z};
    // Intersect_Plane_with_Line 0062BAC0
    const float d = f32((-0.0 - static_cast<double>(direction.x)) * plane_point.x - static_cast<double>(plane_point.y) * direction.y - static_cast<double>(plane_point.z) * direction.z);
    float denominator = f32(static_cast<double>(line_direction.x) * direction.x + static_cast<double>(line_direction.y) * direction.y + static_cast<double>(line_direction.z) * direction.z);
    if (denominator == 0.0f) denominator = 1.0f;
    const float t = f32(-0.0 - (static_cast<double>(direction.y) * near_point->y + static_cast<double>(near_point->x) * direction.x + static_cast<double>(direction.z) * near_point->z + d) / denominator);
    return Vec3{f32(near_point->x + static_cast<double>(line_direction.x) * t), f32(near_point->y + static_cast<double>(line_direction.y) * t),
                f32(near_point->z + static_cast<double>(line_direction.z) * t)};
}

// ---- the trackball ----------------------------------------------------------------------------------------------------------------
namespace {
using NativeMatrix = scene_edit::native_math::Matrix;
// Matrix::rotate(angle, x, y, z) 005DDCE0: M = M * R(axis, angle), the glRotate matrix of the normalised axis
void rotate_axis(NativeMatrix& m, float angle, const Vec3& axis) {
    const double radians = static_cast<double>(angle) * (kPi / 180.0);
    double x = axis.x, y = axis.y, z = axis.z;
    const double length = std::sqrt(x * x + y * y + z * z);
    if (length > 0.0) {
        x /= length;
        y /= length;
        z /= length;
    }
    const double c = std::cos(radians), s = std::sin(radians), t = 1.0 - c;
    const double r[3][3] = {{c + x * x * t, x * y * t - z * s, x * z * t + y * s}, {x * y * t + z * s, c + y * y * t, y * z * t - x * s}, {x * z * t - y * s, y * z * t + x * s, c + z * z * t}};
    for (int row = 0; row < 4; ++row) {
        const double a = m.m[row], b = m.m[4 + row], d = m.m[8 + row];
        m.m[row] = a * r[0][0] + b * r[1][0] + d * r[2][0];
        m.m[4 + row] = a * r[0][1] + b * r[1][1] + d * r[2][1];
        m.m[8 + row] = a * r[0][2] + b * r[1][2] + d * r[2][2];
    }
}
Vec3 normalized(Vec3 v) {
    const float squared = v.x * v.x + v.y * v.y + v.z * v.z;
    const float length = f32(std::sqrt(static_cast<double>(squared)));
    if (length > 0.0f) v = {v.x / length, v.y / length, v.z / length};
    return v;
}
}  // namespace

Vec3 matrix_rotation(const Matrix4& m) {
    const double v5 = m[0] * m[0];
    const float v6 = f32(m[1] * m[1] + v5 + m[2] * m[2]);
    const float v8 = f32(m[4] * m[4] + m[5] * m[5] + m[6] * m[6]);
    const float v9 = f32(m[8] * m[8] + m[9] * m[9] + m[10] * m[10]);
    float x = 0, y = 0, z = 0;
    if (v6 > 0.00000011920929f && v8 > 0.00000011920929f && v9 > 0.00000011920929f) {
        const float v10 = f32(std::sqrt(f32(m[4] * m[4] / v8 + v5 / v6)));
        if (v10 <= 0.0000019073486f) {
            x = f32(std::atan2(f32(m[6] / f32(std::sqrt(v6))), f32(m[5] / f32(std::sqrt(v8)))));
            y = f32(std::atan2(f32(m[8] / f32(std::sqrt(v9))), v10));
            z = 0;
        } else {
            x = f32(std::atan2(-m[9], m[10]));
            y = f32(std::atan2(f32(m[8] / f32(std::sqrt(v9))), v10));
            z = f32(std::atan2(f32(-m[4] / f32(std::sqrt(v8))), f32(m[0] / f32(std::sqrt(v6)))));
        }
    }
    const double degrees = 180.0 / kPi;  // lfData[3]
    return {f32(x * degrees), f32(y * degrees), f32(z * degrees)};
}

bool project(const Vec3& point, const Matrix4& view, const Matrix4& proj, int width, int height, Vec3& out) {
    // Vertex3D::project 004C4D40
    const double vx = view[0] * point.x + view[4] * point.y + view[8] * point.z + view[12];
    const double vy = view[1] * point.x + view[5] * point.y + view[9] * point.z + view[13];
    const double vz = view[2] * point.x + view[6] * point.y + view[10] * point.z + view[14];
    out = {f32(vx), f32(vy), f32(vz)};
    const float w = f32(proj[3] * out.x + proj[7] * out.y + proj[11] * out.z + proj[15]);
    if (w <= 0.0f) return false;
    const double cx = proj[0] * out.x + proj[4] * out.y + proj[8] * out.z + proj[12];
    const double cy = proj[1] * out.x + proj[5] * out.y + proj[9] * out.z + proj[13];
    const double cz = proj[2] * out.x + proj[6] * out.y + proj[10] * out.z + proj[14];
    out = {f32(f32(cx) / w * static_cast<float>(width) * 0.5 + static_cast<float>(width / 2)), f32(f32(cy) / w * static_cast<float>(height) * 0.5 + static_cast<float>(height / 2)),
           f32((f32(cz) / w + 1.0) * 0.5)};
    return true;
}

Trackball trackball_init(int mouse_x, int mouse_y, const Matrix4& view_matrix, const Matrix4& view_projection, int width, int height, const Vec3& camera_position) {
    Trackball ball;
    ball.width = width;
    ball.height = height;
    project({0, 0, 0}, view_matrix, view_projection, width, height, ball.win_coord);
    ball.old_x = f32(static_cast<double>(width) * 0.5 - ball.win_coord.x + mouse_x);
    ball.old_y = f32(static_cast<double>(height) * 0.5 - ball.win_coord.y + mouse_y);
    const Vec3 origin{f32(view_matrix[12]), f32(view_matrix[13]), f32(view_matrix[14])};  // (0 0 0) * view_matrix
    ball.tvz = {camera_position.x - origin.x, camera_position.y - origin.y, camera_position.z - origin.z};
    if (ball.tvz.z == 0.0f && ball.tvz.x == 0.0f) ball.tvx = {1, 0, 0};
    else ball.tvx = {ball.tvz.z, 0, f32(-0.0 - ball.tvz.x)};
    ball.tvz = normalized(ball.tvz);
    ball.tvx = normalized(ball.tvx);
    ball.tvy = {ball.tvx.z * ball.tvz.y - ball.tvx.y * ball.tvz.z, ball.tvx.x * ball.tvz.z - ball.tvz.x * ball.tvx.z, ball.tvz.x * ball.tvx.y - ball.tvx.x * ball.tvz.y};
    return ball;
}

namespace {
// Trackball::trackball 00673620 (the SGI trackball with TRACKBALLSIZE 0.8): the quaternion for the mouse moving from p1 to p2 (normalised window coordinates)
std::array<float, 4> trackball_quaternion(float p1x, float p1y, float p2x, float p2y) {
    if (p1x == p2x && p1y == p2y) return {0, 0, 0, 1};
    const double sqrt2 = std::sqrt(2.0), sqrt_half = std::sqrt(0.5);  // lfData[4], lfData[5] (assumed)
    const auto depth = [&](float x, float y) -> float {
        const float d = f32(std::sqrt(f32(y * y + x * x)));
        if (sqrt_half * 0.800000011920929 <= d) {
            const float t = f32(0.800000011920929 / sqrt2);
            return f32(static_cast<double>(t) * t / d);
        }
        return f32(std::sqrt(f32(0.6400000190734865 - static_cast<double>(d) * d)));
    };
    const float z1 = depth(p1x, p1y), z2 = depth(p2x, p2y);
    float a[3] = {f32(z1 * p2y - z2 * p1y), f32(z2 * p1x - z1 * p2x), f32(p1y * p2x - p1x * p2y)};
    const float dx = p1x - p2x, dy = p1y - p2y, dz = z1 - z2;
    float t = f32(f32(std::sqrt(f32(dy * dy + dx * dx + dz * dz))) / 1.600000023841858);
    if (t > 1.0f) t = 1.0f;
    if (t < -1.0f) t = -1.0f;
    const float phi = f32(std::asin(t));
    const float angle = phi + phi;
    // Trackball::axis_to_quat 00673510
    const double length = std::sqrt(static_cast<double>(a[0]) * a[0] + static_cast<double>(a[1]) * a[1] + static_cast<double>(a[2]) * a[2]);
    const double scale = 1.0 / length;
    for (float& v : a) v = f32(v * scale);
    const float half = f32(angle * 0.5);
    const float sine = f32(std::sin(half));
    return {f32(a[0] * sine), f32(a[1] * sine), f32(a[2] * sine), f32(std::cos(half))};
}
}  // namespace

Vec3 trackball_rotation(Trackball& ball, int mouse_x, int mouse_y, const Matrix4& view_matrix, const Vec3& current_rotation) {
    const int mx = static_cast<int>(static_cast<double>(ball.width) * 0.5 - ball.win_coord.x + mouse_x);
    const int my = static_cast<int>(static_cast<double>(ball.height) * 0.5 - ball.win_coord.y + mouse_y);
    // Load_Matrix(identity) 006729D0 resets the accumulated quaternion to the identity, Set_Mouse_Movement 00673910 then adds the one step (add_quats 00672DD0 with the identity
    // changes nothing): the matrix of this call is that of the single quaternion, built as Trackball::build_rotmatrix 006721C0 does
    const auto q = trackball_quaternion(f32(static_cast<float>(static_cast<int>(ball.old_x)) * 2.0 / ball.width - 1.0), f32(static_cast<float>(static_cast<int>(ball.old_y)) * 2.0 / ball.height - 1.0),
                                        f32(static_cast<float>(mx) * 2.0 / ball.width - 1.0), f32(static_cast<float>(my) * 2.0 / ball.height - 1.0));
    Matrix4 tb{};
    tb[0] = 1.0 - (q[1] * q[1] + q[2] * q[2]) * 2.0;
    tb[1] = (q[1] * q[0] - q[3] * q[2]) * 2.0;
    tb[2] = (q[1] * q[3] + q[0] * q[2]) * 2.0;
    tb[4] = (q[1] * q[0] + q[3] * q[2]) * 2.0;
    tb[5] = 1.0 - (q[0] * q[0] + q[2] * q[2]) * 2.0;
    tb[6] = (q[1] * q[2] - q[0] * q[3]) * 2.0;
    tb[8] = (q[2] * q[0] - q[1] * q[3]) * 2.0;
    tb[9] = (q[1] * q[2] + q[3] * q[0]) * 2.0;
    tb[10] = 1.0 - (q[0] * q[0] + q[1] * q[1]) * 2.0;
    tb[15] = 1.0;
    // the view's rotation undone: M = Rz(-z) Ry(-y) Rx(-x) of the view matrix's Euler angles, and the press-time view axes carried through it
    const Vec3 view_angles = matrix_rotation(view_matrix);
    NativeMatrix undo;
    undo.rotate_z(f32(-0.0 - view_angles.z));
    undo.rotate_y(f32(-0.0 - view_angles.y));
    undo.rotate_x(f32(-0.0 - view_angles.x));
    const Vec3 vx = undo.apply(ball.tvx), vy = undo.apply(ball.tvy), vz = undo.apply(ball.tvz);
    // the container's current rotation as a matrix, turned by the three Euler angles of the trackball matrix about those axes
    NativeMatrix r;
    r.rotate_x(current_rotation.x);
    r.rotate_y(current_rotation.y);
    r.rotate_z(current_rotation.z);
    const Vec3 steps = matrix_rotation(tb);
    rotate_axis(r, steps.x, vx);
    rotate_axis(r, steps.y, vy);
    rotate_axis(r, steps.z, vz);
    Matrix4 result{};
    for (int i = 0; i < 16; ++i) result[static_cast<std::size_t>(i)] = r.m[i];
    ball.old_x = static_cast<float>(mx);
    ball.old_y = static_cast<float>(my);
    return matrix_rotation(result);
}

// ---- the side views' camera -------------------------------------------------------------------------------------------------------------
void ViewingCamera::set_type(int t) {
    type = t;
    switch (t) {  // 0067CE10
        case 0: z = 5000.0f; break;
        case 1: z = -5000.0f; break;
        case 2: x = -5000.0f; break;
        case 3: x = 5000.0f; break;
        case 4: y = 5000.0f; break;
        case 5: y = -5000.0f; break;
        default: break;
    }
}
void ViewingCamera::set_viewport_size(int w, int h) {
    width = static_cast<float>(w);
    height = static_cast<float>(h);
    aspect = static_cast<float>(w) / static_cast<float>(h);
}
void ViewingCamera::reset() { viewport::reset(*this); }
void ViewingCamera::move_viewport(int dx, int dy) {
    const double span = static_cast<double>(top) * 2.0;
    const float v4 = static_cast<float>(height / span);                   // pixels per unit, vertical
    const float v5 = static_cast<float>(width / (aspect * span));         // horizontal (the decompile's names are swapped: v4 divides x, v5 divides y)
    switch (type) {
        case 0:
            x = x + static_cast<float>(-dx) / v4;
            y = y + static_cast<float>(-dy) / v5;
            break;
        case 1:
            x = x + static_cast<float>(dx) / v4;
            y = y + static_cast<float>(-dy) / v5;
            break;
        case 2:
            y = y + static_cast<float>(-dy) / v5;
            z = z + static_cast<float>(-dx) / v4;
            break;
        case 3:
            y = y + static_cast<float>(-dy) / v5;
            z = z + static_cast<float>(dx) / v4;
            break;
        case 4:
            x = x + static_cast<float>(-dx) / v4;
            z = static_cast<float>(z + static_cast<double>(static_cast<float>(dy) / v5));
            break;
        case 5:
            x = x + static_cast<float>(-dx) / v4;
            z = static_cast<float>(z + static_cast<double>(static_cast<float>(-dy) / v5));
            break;
        default: break;
    }
}
void ViewingCamera::set_zoom_rectangle(float x1, float y1, float x2, float y2) {
    zoom_x1 = static_cast<int>((x1 * 2.0 - width) * top / height);
    zoom_y1 = static_cast<int>((y1 * 2.0 / height - 1.0) * top);
    zoom_x2 = static_cast<int>((x2 * 2.0 - width) * top / height);
    zoom_y2 = static_cast<int>((y2 * 2.0 / height - 1.0) * top);
}
void ViewingCamera::zoom_to_rectangle(int how) {
    const int centre_y = (zoom_y2 + zoom_y1) / 2, centre_x = (zoom_x1 + zoom_x2) / 2;
    int a = 0, b = 0;
    if (how == 1) {
        a = std::abs(zoom_x2 - zoom_x1);
        b = std::abs(zoom_y2 - zoom_y1);
        if (a == 0 || b == 0) return;
        if (a < 10 || b < 10) {
            a = 6;
            b = 5;
        }
    } else if (how == 2) {
        const double w = std::abs(zoom_x2 - zoom_x1), h = std::abs(zoom_y2 - zoom_y1);
        if (w == 0 || h == 0) return;
        a = static_cast<int>(aspect * top * 2.0 / static_cast<float>(w) * (aspect * top * 2.0));
        b = static_cast<int>(top * 2.0 / static_cast<float>(h) * (top * 2.0));
        if (a == 0 || b == 0) return;
        if (a > 1000000 || b > 1000000) {
            a = 950000;
            b = 650000;
        }
    } else {
        a = how;
        b = how;
    }
    top = aspect <= static_cast<double>(static_cast<float>(a / b)) ? static_cast<float>(static_cast<double>(a) * 0.5 / aspect) : static_cast<float>(static_cast<double>(b) * 0.5);
    switch (type) {
        case 0:
            x = x + static_cast<float>(centre_x);
            y = y + static_cast<float>(centre_y);
            break;
        case 1:
            x = x + static_cast<float>(-centre_x);
            y = y + static_cast<float>(centre_y);
            break;
        case 2:
            y = y + static_cast<float>(centre_y);
            z = z + static_cast<float>(centre_x);
            break;
        case 3:
            y = y + static_cast<float>(centre_y);
            z = z + static_cast<float>(-centre_x);
            break;
        case 4:
            x = x + static_cast<float>(centre_x);
            z = z + static_cast<float>(-centre_y);
            break;
        case 5:
            x = x + static_cast<float>(centre_x);
            z = z + static_cast<float>(centre_y);
            break;
        default: break;
    }
    if (zooming == 1) zooming = 2;
    zoom_x1 = zoom_y1 = zoom_x2 = zoom_y2 = 0;
}
void ViewingCamera::zoom_to_value(int how) {
    if (zooming != 0) {
        if (zooming == 2) zooming = 0;
        return;
    }
    // the rectangle of the window's middle 60 percent, then zoom_to_rectangle (the float / double mix of the decompile: only the first and third values are rounded to float)
    const double w = width, h = height;
    const double v7 = w * 0.2000000029802322;
    const float left = static_cast<float>(v7);
    const float upper = static_cast<float>(h - h * 0.2000000029802322);
    const float right = static_cast<float>(w - v7);
    const float lower = static_cast<float>(h * 0.2000000029802322);
    zoom_x1 = static_cast<int>((left * 2.0 - w) * top / h);
    zoom_y1 = static_cast<int>((upper * 2.0 / h - 1.0) * top);
    zoom_x2 = static_cast<int>((right * 2.0 - w) * top / h);
    zoom_y2 = static_cast<int>((lower * 2.0 / h - 1.0) * top);
    zoom_to_rectangle(how);
}
Matrix4 ViewingCamera::view_matrix() const {
    scene_edit::native_math::Matrix m;
    switch (type) {  // recompute_matrices 0067DAB0
        case 0: m.translate(f32(-0.0 - x), f32(-0.0 - y), -5000.0f); break;
        case 1:
            m.rotate_y(180.0f);
            m.translate(f32(-0.0 - x), f32(-0.0 - y), 5000.0f);
            break;
        case 2:
            m.rotate_y(90.0f);
            m.translate(5000.0f, f32(-0.0 - y), f32(-0.0 - z));
            break;
        case 3:
            m.rotate_y(-90.0f);
            m.translate(-5000.0f, f32(-0.0 - y), f32(-0.0 - z));
            break;
        case 4:
            m.rotate_x(90.0f);
            m.translate(f32(-0.0 - x), -5000.0f, f32(-0.0 - z));
            break;
        case 5:
            m.rotate_x(-90.0f);
            m.translate(f32(-0.0 - x), 5000.0f, f32(-0.0 - z));
            break;
        default: break;
    }
    Matrix4 out{};
    for (int i = 0; i < 16; ++i) out[static_cast<std::size_t>(i)] = m.m[i];
    return out;
}
Matrix4 ViewingCamera::projection_matrix() const {
    const double right = static_cast<double>(aspect) * top, left = -right, upper = top, lower = -static_cast<double>(top);
    Matrix4 p{};
    p[0] = 2.0 / (right - left);
    p[5] = 2.0 / (upper - lower);
    p[10] = 2.0 / (near_plane - far_plane);
    p[12] = (left + right) / (left - right);
    p[13] = (lower + upper) / (lower - upper);
    p[14] = (near_plane + far_plane) / (near_plane - far_plane);
    p[15] = 1.0;
    return p;
}
Matrix4 ViewingCamera::result_matrix() const { return multiply(projection_matrix(), view_matrix()); }

namespace {
Matrix4 to_matrix4(const scene_edit::native_math::Matrix& m) {
    Matrix4 out{};
    for (int i = 0; i < 16; ++i) out[static_cast<std::size_t>(i)] = m.m[i];
    return out;
}
}  // namespace

SideGrid side_grid(const ViewingCamera& camera) {
    SideGrid grid;
    // get_viewing_size 0067E390: the grid plane lies at the far end of the view, 14999 (far - 5000 - 1) from the origin
    scene_edit::native_math::Matrix m;
    const float far_offset = f32(camera.far_plane - 5000.0 - 1.0);
    switch (camera.type) {
        case 0: m.translate(0.0f, 0.0f, f32(-0.0 - far_offset)); break;
        case 1: m.translate(0.0f, 0.0f, far_offset); break;
        case 2:
            m.translate(far_offset, 0.0f, 0.0f);
            m.rotate_y(90.0f);
            break;
        case 3:
            m.translate(f32(-0.0 - far_offset), 0.0f, 0.0f);
            m.rotate_y(-90.0f);
            break;
        case 4:
            m.translate(0.0f, f32(-0.0 - far_offset), 0.0f);
            m.rotate_x(90.0f);
            break;
        case 5:
            m.translate(0.0f, far_offset, 0.0f);
            m.rotate_x(-90.0f);
            break;
        default: break;
    }
    grid.model = to_matrix4(m);
    const Matrix4 result = camera.result_matrix();
    const int w = static_cast<int>(camera.width), h = static_cast<int>(camera.height);
    const auto tl_window = unproject({0.0f, 0.0f, 0.0f}, grid.model, result, w, h);
    const auto br_window = unproject({camera.width, camera.height, 0.0f}, grid.model, result, w, h);
    const auto d1 = unproject({0.0f, 0.0f, 0.0f}, grid.model, result, w, h);
    const auto d2 = unproject({10.0f, 0.0f, 0.0f}, grid.model, result, w, h);
    if (!tl_window || !br_window || !d1 || !d2) return grid;
    float left = tl_window->x, bottom = tl_window->y, right = br_window->x, top = br_window->y;
    switch (camera.type) {
        case 1: case 2: case 3: std::swap(left, right); break;
        case 4: case 5: std::swap(bottom, top); break;
        default: break;
    }
    grid.min_grid_size = static_cast<double>(d2->x) - d1->x;
    if (grid.min_grid_size < 0.0) grid.min_grid_size = static_cast<double>(static_cast<float>(grid.min_grid_size * -1.0));
    const int size = camera.grid_size;
    if (size <= 0 || !(static_cast<double>(static_cast<float>(size)) > grid.min_grid_size && grid.min_grid_size < 100.0)) return grid;
    auto& lines = grid.lines;
    const auto fl = [](int g) { return static_cast<float>(g); };
    if (left <= 0.0f && right >= 0.0f) lines.push_back({0.0f, top, 0.0f, bottom, 0});
    if (bottom <= 0.0f && top >= 0.0f) lines.push_back({right, 0.0f, left, 0.0f, 0});
    int count = 0;
    for (int g = size; static_cast<double>(right) >= fl(g); g += size)
        if (fl(g) >= static_cast<double>(left)) lines.push_back({fl(g), top, fl(g), bottom, count++ % 2 != 0 ? 2 : 1});
    count = 0;
    for (int g = size; static_cast<double>(top) >= fl(g); g += size)
        if (fl(g) >= static_cast<double>(bottom)) lines.push_back({right, fl(g), left, fl(g), count++ % 2 != 0 ? 2 : 1});
    count = 0;
    for (int g = -size; fl(g) >= static_cast<double>(left); g -= size)
        if (static_cast<double>(right) >= fl(g)) lines.push_back({fl(g), top, fl(g), bottom, count++ % 2 != 0 ? 2 : 1});
    count = 0;
    for (int g = -size; fl(g) >= static_cast<double>(bottom); g -= size)
        if (static_cast<double>(top) >= fl(g)) lines.push_back({right, fl(g), left, fl(g), count++ % 2 != 0 ? 2 : 1});
    return grid;
}

std::optional<ZoomRectangle> zoom_rectangle(ViewingCamera& camera) {
    if (camera.zoom_x1 == camera.zoom_x2 || camera.zoom_y1 == camera.zoom_y2) return std::nullopt;
    camera.zooming = 1;
    // draw_zoom_rectangle 0067D220 places the frame 1 + near units from the camera's end of the axis (for BACK, LEFT and BOTTOM the decompile has the sign the other way round, so
    // the frame lies on the far side there: kept as it is)
    ZoomRectangle rect;
    scene_edit::native_math::Matrix m;
    float sx = 1.0f, sy = 1.0f;
    const float near_side = f32(5000.0 - camera.near_plane - 1.0);
    const float far_side = f32(-0.0 - (static_cast<float>(-0.0 - camera.near_plane) - 5000.0 - 1.0));
    switch (camera.type) {
        case 0: m.translate(camera.x, camera.y, near_side); break;
        case 1:
            m.translate(camera.x, camera.y, far_side);
            sx = -1.0f;
            break;
        case 2:
            m.translate(far_side, camera.y, camera.z);
            m.rotate_y(90.0f);
            sx = -1.0f;
            break;
        case 3:
            m.translate(near_side, camera.y, camera.z);
            m.rotate_y(-90.0f);
            sx = -1.0f;
            break;
        case 4:
            m.translate(camera.x, near_side, camera.z);
            m.rotate_x(90.0f);
            sy = -1.0f;
            break;
        case 5:
            m.translate(camera.x, far_side, camera.z);
            m.rotate_x(-90.0f);
            sy = -1.0f;
            break;
        default: break;
    }
    rect.model = to_matrix4(m);
    const float x1 = static_cast<float>(camera.zoom_x1) * sx, x2 = static_cast<float>(camera.zoom_x2) * sx;
    const float y1 = static_cast<float>(camera.zoom_y1) * sy, y2 = static_cast<float>(camera.zoom_y2) * sy;
    rect.vertices = {{{x1, y1}, {x1, y2}, {x2, y2}, {x2, y1}}};
    return rect;
}

// ---- the interactor --------------------------------------------------------------------------------------------------------------
namespace {
std::string float_text(float v) {
    char buffer[64];
    std::snprintf(buffer, sizeof buffer, "%.9g", static_cast<double>(v));
    return buffer;
}
CameraPose to_pose(const scene_edit::SceneEditor::ViewportCamera& c) {
    CameraPose p;
    p.position = c.position;
    p.direction = c.direction;
    p.tilt = c.tilt;
    p.pan = c.pan;
    p.twist = c.twist;
    p.fovy = c.fovy;
    p.locked = c.locked;
    return p;
}
scene_edit::SceneEditor::ViewportCamera to_camera(const CameraPose& p) {
    scene_edit::SceneEditor::ViewportCamera c;
    c.position = p.position;
    c.direction = p.direction;
    c.tilt = p.tilt;
    c.pan = p.pan;
    c.twist = p.twist;
    c.fovy = p.fovy;
    c.locked = p.locked;
    return c;
}
// Matrix of a container as the renderer builds it (CONTAINER::get_matrix): the chain of translate(position), rotations, scale, translate(centre) from the root.
void apply_container(scene_edit::native_math::Matrix& m, const scene_edit::SceneEditor::ViewportContainer& c) {
    m.translate(c.position.x, c.position.y, c.position.z);
    if (c.reverse_rotation_order) {
        m.rotate_z(c.rotation.z);
        m.rotate_y(c.rotation.y);
        m.rotate_x(c.rotation.x);
    } else {
        m.rotate_x(c.rotation.x);
        m.rotate_y(c.rotation.y);
        m.rotate_z(c.rotation.z);
    }
    m.scale(c.scaling.x, c.scaling.y, c.scaling.z);
    m.translate(c.center.x, c.center.y, c.center.z);
}
}  // namespace

Matrix4 container_matrix(const std::vector<scene_edit::SceneEditor::ViewportContainer>& rows, std::size_t row) {
    std::vector<std::size_t> chain;
    for (int at = static_cast<int>(row); at >= 0; at = rows[static_cast<std::size_t>(at)].parent) chain.push_back(static_cast<std::size_t>(at));
    scene_edit::native_math::Matrix m;
    for (auto it = chain.rbegin(); it != chain.rend(); ++it) apply_container(m, rows[*it]);
    Matrix4 out{};
    for (int i = 0; i < 16; ++i) out[static_cast<std::size_t>(i)] = m.m[i];
    return out;
}

Interactor::Interactor(scene_edit::SceneEditor& document, Services services) : document_(document), services_(std::move(services)) {}

std::string Interactor::scene_location() const { return "SCENE*" + document_.location(); }
std::string Interactor::container_location(std::uint32_t number) const { return scene_location() + "*TREE*#" + std::to_string(number); }
std::string Interactor::camera_location(int camera) const { return scene_location() + "*CAMERA" + std::to_string(camera); }

std::optional<std::size_t> Interactor::row_of(std::uint32_t number) const {
    for (std::size_t i = 0; i < rows_.size(); ++i)
        if (rows_[i].number == number) return i;
    return std::nullopt;
}

std::uint32_t Interactor::edited() const {
    // SCENE::edited_object: the document keeps it as a location "SCENE*<scene>*TREE*#<n>[*<part>]"
    std::string text;
    try {
        text = document_.execute(scene_location() + "*EDITED_OBJECT GET");
    } catch (const std::exception&) {
        return 0;
    }
    const auto at = text.find("*TREE*#");
    if (at == std::string::npos) return 0;
    return static_cast<std::uint32_t>(std::atoi(text.c_str() + at + 7));
}

void Interactor::set_edited(std::uint32_t number) {
    try {
        document_.execute(scene_location() + "*EDITED_OBJECT SET" + (number ? " " + container_location(number) : std::string()));
    } catch (const std::exception&) {
    }
}

void Interactor::remember_start(const std::string& object_location, const std::string& info) {
    if (document_.in_transaction()) return;  // UNDOREDO::remember_start 00678E50 does nothing while a step is open
    document_.execute("MAIN*UNDOREDO REMEMBER_START " + object_location + " &<" + info);
}

void Interactor::remember_end() { document_.execute("MAIN*UNDOREDO REMEMBER_END"); }

Outcome Interactor::handle(const Event& event, const View& view) {
    now_ = event.time;
    if (view.editor_type > 1 || view.width <= 0 || view.height <= 0) return {};
    if (view.editor_type == 1 && !view.viewing) return {};
    switch (event.kind) {
        case Event::Kind::button_down: return button_down(event, view);
        case Event::Kind::button_up: return button_up(event, view);
        case Event::Kind::move: return mouse_move(event, view);
        case Event::Kind::key_up: return key_up(event, view);
        case Event::Kind::key_down: key_pressed_ = event.keys; return {};
    }
    return {};
}

bool Interactor::perform_picking(const View& view, int x, int y) {
    const pick::Buffer* buffer = services_.pick_pass ? services_.pick_pass() : nullptr;
    if (!buffer || buffer->empty()) return false;
    view_projection_ = {};
    for (int i = 0; i < 16; ++i) view_projection_[static_cast<std::size_t>(i)] = buffer->view_projection[static_cast<std::size_t>(i)];
    const auto hit = pick::select(*buffer, x, y);
    if (!hit || hit->id == 0 || hit->id > buffer->items.size()) return false;
    const std::size_t row = buffer->items[hit->id - 1];
    rows_ = document_.viewport_containers();
    if (row >= rows_.size()) return false;
    select(view, row, hit->depth, x, y);
    return true;
}

void Interactor::select(const View& view, std::size_t row, float depth, int x, int y) {
    // SCENE_EDITOR::select_container 0064D990: pick_parent is true for every container of an edited scene (SCENE::update_local_data passes pick = true down the tree) and the
    // pick options of a container are never saved, so the picked container is the one that was drawn, except that a click on a descendant of the container that is already
    // edited keeps that container selected (unless the F key is held: editor_action_param 8)
    std::size_t tree_node = row;
    const std::uint32_t edited_number = edited();
    if (edited_number != 0 && (param_ & 8) == 0) {
        for (int p = rows_[tree_node].parent; p >= 0; p = rows_[static_cast<std::size_t>(p)].parent)
            if (rows_[static_cast<std::size_t>(p)].number == edited_number) {
                tree_node = static_cast<std::size_t>(p);
                break;
            }
    }
    set_edited(rows_[tree_node].number);
    if ((view.flags & 8) == 0) {
        const auto& container = rows_[tree_node];
        saved_pos_ = container.position;
        scene_edit::native_math::Matrix m;
        if (container.parent >= 0) {
            std::vector<int> chain;
            for (int p = container.parent; p >= 0; p = rows_[static_cast<std::size_t>(p)].parent) chain.push_back(p);
            for (auto it = chain.rbegin(); it != chain.rend(); ++it) apply_container(m, rows_[static_cast<std::size_t>(*it)]);
        }
        m.translate(saved_pos_.x, saved_pos_.y, saved_pos_.z);
        Matrix4 model{};
        for (int i = 0; i < 16; ++i) model[static_cast<std::size_t>(i)] = m.m[i];
        picked_coord_ = unproject({static_cast<float>(x), static_cast<float>(y), depth}, model, view_projection_, view.width, view.height).value_or(Vec3{});
        if (services_.gui) services_.gui(view.editor_location + " EDIT_CONTAINER " + container_location(container.number));
        mouse_pos_ = {static_cast<float>(x), static_cast<float>(y), depth};
    }
}

void Interactor::deselect(const View& view) {
    if (services_.gui) services_.gui(view.editor_location + " EDIT_NONE");
    set_edited(0);
}

// the view matrix OnXButtonDown / OnMouseMove build for the trackball: the container's matrix, translated by minus the centre and scaled by the inverse scaling
Matrix4 Interactor::rotation_view_matrix(std::size_t row) const {
    scene_edit::native_math::Matrix m;
    const auto base = container_matrix(rows_, row);
    for (int i = 0; i < 16; ++i) m.m[i] = base[static_cast<std::size_t>(i)];
    const auto& c = rows_[row];
    m.translate(f32(-0.0 - c.center.x), f32(-0.0 - c.center.y), f32(-0.0 - c.center.z));
    m.scale(1.0f / c.scaling.x, 1.0f / c.scaling.y, 1.0f / c.scaling.z);
    Matrix4 out{};
    for (int i = 0; i < 16; ++i) out[static_cast<std::size_t>(i)] = m.m[i];
    return out;
}

Outcome Interactor::button_down(const Event& event, const View& view) {
    Outcome out;
    const int x = event.x, y = view.height - event.y;
    pressed_x_ = saved_x_ = x;
    pressed_y_ = saved_y_ = y;
    key_pressed_ = event.keys;
    timer_start_ = now_;
    state_ |= 0x80u;
    if (event.flags & mk::left) mouse_pressed_ |= 1u;
    if (event.flags & mk::middle) mouse_pressed_ |= 2u;
    if (event.flags & mk::right) mouse_pressed_ |= 4u;
    out.handled = out.redraw = true;
    if (view.editor_type == 1) {
        // the side views (OnXButtonDown 0064CD70, editor_type == 1): Z / X start a zoom rectangle, C or a press that hits nothing pans the view, a hit container is moved
        // (Alt toggles the grid snap); the middle button's trackball and the right button's menu are not reconstructed; left + middle does nothing here
        if (mouse_pressed_ == 1) {
            const unsigned keys = key_pressed_;
            if (keys & key::z) {
                view.viewing->set_zoom_rectangle(static_cast<float>(x), static_cast<float>(y), static_cast<float>(x), static_cast<float>(y));
                action_ = zoom_in_rectangle;
            } else if (keys & key::x) {
                view.viewing->set_zoom_rectangle(static_cast<float>(x), static_cast<float>(y), static_cast<float>(x), static_cast<float>(y));
                action_ = zoom_out_rectangle;
            } else if ((keys & key::c) || !perform_picking(view, x, y)) {
                action_ = pan_view;
            } else {
                action_ = move_container;
                if (keys & key::shift) param_ |= 1u;
                if (keys & key::left_ctrl) param_ |= 2u;
                if (keys & key::left_alt) param_ |= 4u;
            }
        }
        return out;
    }
    const int camera_number = view.camera;
    const auto camera = document_.viewport_camera(static_cast<std::size_t>(camera_number - 1));
    const unsigned keys = key_pressed_;
    if (keys & key::i) {  // camera direction: remember_start(camera, "Direction"), set_em_rotation(init)
        if (camera) {
            remember_start(camera_location(camera_number), "Direction");
            drag_ = begin_drag(to_pose(*camera), x, y);
            action_ = camera_direction;
        }
    } else if (!(keys & key::o)) {
        if (keys & key::u) {  // zoom: remember_start(camera, "Zoom"), set_em_fovy(init); only the left button runs it
            if (camera) {
                remember_start(camera_location(camera_number), "Zoom");
                drag_ = begin_drag(to_pose(*camera), x, y);
                if (mouse_pressed_ == 1) action_ = camera_zoom;
            }
        } else if (keys & key::p) {  // position: remember_start(camera, "Position"), set_em_position(init)
            if (camera) {
                remember_start(camera_location(camera_number), "Position");
                drag_ = begin_drag(to_pose(*camera), x, y);
                action_ = camera_position;
            }
        } else {
            switch (mouse_pressed_) {
                case 1:
                    if (keys & key::right_ctrl) {
                        action_ = rubber_band;
                    } else {
                        if (keys & key::f) param_ |= 8u;
                        if (perform_picking(view, x, y)) {
                            action_ = move_container;
                            if (keys & key::shift) param_ |= 1u;
                            if (keys & key::left_ctrl) param_ |= 2u;
                        } else {
                            deselect(view);
                        }
                    }
                    break;
                case 2: {  // middle button: the trackball rotates the edited container (with the scale handles shown, action 5 would scale it: not reconstructed)
                    const std::uint32_t number = edited();
                    rows_ = document_.viewport_containers();
                    const auto row = row_of(number);
                    const auto matrix = services_.view_projection ? services_.view_projection() : std::nullopt;
                    if (number != 0 && row && matrix && camera) {
                        view_projection_ = *matrix;
                        ball_ = trackball_init(x, y, rotation_view_matrix(*row), *matrix, view.width, view.height, camera->position);
                        action_ = rotate_container;
                    }
                    break;
                }
                case 3:
                    action_ = move_depth;
                    break;
                default:
                    break;  // right button (the popup menu with the scale / rotation / centre handles): not reconstructed
            }
        }
    } else if (camera) {  // O key: orbit
        remember_start(camera_location(camera_number), "Position");
        drag_ = begin_drag(to_pose(*camera), x, y);
        action_ = camera_orbit;
    }
    return out;
}

void Interactor::move(const View& view, int x, int y, bool depth_only) {
    // SCENE_EDITOR::move_container 0064DEC0
    const std::uint32_t number = edited();
    rows_ = document_.viewport_containers();
    const auto row = row_of(number);
    if (!row) return;
    const auto& container = rows_[*row];
    if ((state_ & 0x80u) != 0) {
        remember_start(container_location(number) + "*TRANSFORMATION*POSITION", "Position");
        state_ &= ~0x80u;
    }
    scene_edit::native_math::Matrix m;
    {
        std::vector<int> chain;
        for (int p = container.parent; p >= 0; p = rows_[static_cast<std::size_t>(p)].parent) chain.push_back(p);
        for (auto it = chain.rbegin(); it != chain.rend(); ++it) apply_container(m, rows_[static_cast<std::size_t>(*it)]);
    }
    m.translate(saved_pos_.x, saved_pos_.y, saved_pos_.z);
    Matrix4 model{};
    for (int i = 0; i < 16; ++i) model[static_cast<std::size_t>(i)] = m.m[i];
    Vec3 new_pos{};
    if (!depth_only) {
        float mx = static_cast<float>(x), my = static_cast<float>(y);
        if (param_ & 1u) {  // shift: lock the axis that moved less
            if (std::abs(static_cast<int>(mx - mouse_pos_.x)) <= std::abs(static_cast<int>(my - mouse_pos_.y))) mx = mouse_pos_.x;
            else my = mouse_pos_.y;
        }
        const auto moved = unproject({mx, my, mouse_pos_.z}, model, view_projection_, view.width, view.height);
        if (!moved) return;
        new_pos = {saved_pos_.x + (moved->x - picked_coord_.x), saved_pos_.y + f32(static_cast<double>(moved->y) - picked_coord_.y), saved_pos_.z + f32(static_cast<double>(moved->z) - picked_coord_.z)};
        const bool snap = (view.flags & 0x10u) != 0;
        if (snap != ((param_ & 4u) != 0)) {
            // Viewingcamera::snap_to_grid 0067D6F0
            const int size = view.grid_size;
            const auto snap_axis = [size](float v) {
                const double half = size / 2;
                return v < 0 ? static_cast<float>(size * static_cast<int>((v - half) / size)) : static_cast<float>(size * static_cast<int>((half + v) / size));
            };
            new_pos = {snap_axis(new_pos.x), snap_axis(new_pos.y), snap_axis(new_pos.z)};
        }
    } else {
        float z = f32(static_cast<double>(mouse_pos_.z) - (x - saved_x_) * 0.004999999888241291 * (1.0 - mouse_pos_.z));
        if (z > 0.99999f) z = 0.99998999f;
        if (z < 0.00001f) z = 0.0000099999997f;
        mouse_pos_.z = z;
        const auto moved = unproject({mouse_pos_.x, mouse_pos_.y, z}, model, view_projection_, view.width, view.height);
        if (!moved) return;
        new_pos = {f32((static_cast<double>(saved_pos_.x) + moved->x) - picked_coord_.x), f32((static_cast<double>(saved_pos_.y) + moved->y) - picked_coord_.y),
                   f32((static_cast<double>(saved_pos_.z) + moved->z) - picked_coord_.z)};
    }
    document_.execute(container_location(number) + "*TRANSFORMATION*POSITION SET " + float_text(new_pos.x) + " " + float_text(new_pos.y) + " " + float_text(new_pos.z));
}

Outcome Interactor::mouse_move(const Event& event, const View& view) {
    Outcome out;
    key_pressed_ = event.keys;
    if (action_ == 0) return out;
    out.handled = out.redraw = true;
    const int x = event.x, y = view.height - event.y;
    const int camera_index = view.camera - 1;
    const auto camera_move = [&](unsigned required_key, auto&& edit) {
        if (!(key_pressed_ & required_key)) return;
        const auto camera = document_.viewport_camera(static_cast<std::size_t>(camera_index));
        if (!camera) return;
        const CameraPose before = to_pose(*camera);
        const CameraPose after = edit(before);
        if (document_.set_viewport_camera(static_cast<std::size_t>(camera_index), to_camera(after))) out.changed = true;
    };
    switch (action_) {
        case pan_view:
            if (view.viewing) view.viewing->move_viewport(x - saved_x_, y - saved_y_);
            break;
        case zoom_in_rectangle:
        case zoom_out_rectangle:
            if (view.viewing)
                view.viewing->set_zoom_rectangle(static_cast<float>(pressed_x_), static_cast<float>(pressed_y_), static_cast<float>(x), static_cast<float>(y));
            break;
        case camera_direction:
            camera_move(key::i, [&](const CameraPose& c) { return em_rotation(c, drag_, mouse_pressed_, pressed_x_, pressed_y_, x, y); });
            break;
        case camera_orbit:
            camera_move(key::o, [&](const CameraPose& c) { return em_orbit(c, drag_, mouse_pressed_, pressed_x_, pressed_y_, x, y); });
            break;
        case camera_position:
            camera_move(key::p, [&](const CameraPose& c) { return em_position(c, drag_, mouse_pressed_, x, y); });
            break;
        case camera_zoom:
            camera_move(key::u, [&](const CameraPose& c) { return em_fovy(c, drag_, mouse_pressed_, pressed_x_, x); });
            break;
        default: {
            // the edit actions need an unlocked edited container
            const std::uint32_t number = edited();
            rows_ = document_.viewport_containers();
            const auto row = row_of(number);
            if (number != 0 && row && rows_[*row].locked) break;
            if (action_ == rotate_container) {
                if (number == 0 || !row) break;
                if ((state_ & 0x80u) != 0) {
                    remember_start(container_location(number) + "*TRANSFORMATION*ROTATION", "Rotation");
                    state_ &= ~0x80u;
                }
                const Vec3 rotation = trackball_rotation(ball_, x, y, rotation_view_matrix(*row), rows_[*row].rotation);
                document_.execute(container_location(number) + "*TRANSFORMATION*ROTATION SET " + float_text(rotation.x) + " " + float_text(rotation.y) + " " + float_text(rotation.z));
                out.changed = true;
                break;
            }
            if (action_ == move_container || action_ == move_depth) {
                if (action_ == move_container) {  // the keys are read again with every move (OnMouseMove 0064C150)
                    if (view.editor_type == 1) param_ = (key_pressed_ & key::left_alt) ? (param_ | 4u) : (param_ & ~4u);
                    param_ = (key_pressed_ & key::shift) ? (param_ | 1u) : (param_ & ~1u);
                }
                if (now_ - timer_start_ < 0.2) return out;  // the 0.2 s drag delay (editor_action_timer)
                if (number == 0 || !row) break;
                move(view, x, y, action_ == move_depth);
                out.changed = true;
            }
            break;
        }
    }
    saved_x_ = x;
    saved_y_ = y;
    return out;
}

Outcome Interactor::button_up(const Event& event, const View& view) {
    Outcome out;
    (void)event;
    out.handled = out.redraw = true;
    const std::uint32_t number = edited();
    switch (action_) {
        case move_container:
            if ((param_ & 2u) != 0) {
                if (services_.gui) services_.gui(view.editor_location + " TREE_CHANGED");
                state_ &= ~0x40u;
            }
            [[fallthrough]];
        case move_depth:
        case scale:
        case rotate_container:
            if (number != 0) {
                remember_end();
                if (services_.gui) services_.gui(container_location(number) + " TRANSFORMATION");
            }
            break;
        case zoom_in_rectangle:
            if (view.viewing) view.viewing->zoom_to_rectangle(1);
            break;
        case zoom_out_rectangle:
            if (view.viewing) view.viewing->zoom_to_rectangle(2);
            break;
        default:
            break;
    }
    state_ &= ~0x80u;
    mouse_pressed_ = 0;
    action_ = 0;
    param_ = 0;
    return out;
}

Outcome Interactor::key_up(const Event& event, const View& view) {
    Outcome out;
    // SCENE_EDITOR::OnKeyUp 0064BF30: in a side view the X and Z keys zoom out / in by a fixed step (Viewingcamera::zoom_to_value)
    if (view.editor_type == 1 && view.viewing && (event.virtual_key == 88 || event.virtual_key == 90)) {
        view.viewing->zoom_to_value(event.virtual_key == 88 ? 2 : 1);
        out.handled = out.redraw = true;
    }
    // SCENE_EDITOR::OnKeyUp 0064BF30: releasing a key while a camera action (9..12) runs closes the undo step of the action. (Releasing the mouse button first sets
    // editor_action to 0 and leaves the step open: that is what the decompile does.)
    if (action_ >= camera_direction && action_ <= camera_zoom) {
        remember_end();
        if (services_.gui) {
            services_.gui("CAMERALIST_EDITOR UNDO_REDO_UPDATE");
            services_.gui(camera_location(view.camera) + " TRANSFORMATION");
        }
        out.handled = out.redraw = true;
    }
    return out;
}

}  // namespace videlicet::viewport
