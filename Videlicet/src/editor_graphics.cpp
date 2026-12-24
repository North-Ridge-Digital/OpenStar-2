#include "videlicet/editor_graphics.hpp"

#include <algorithm>
#include <cmath>

// The parts of the editor graphics interface that are engine arithmetic, not drawing: the glyph file format the engine writes (Fontpool::command GET_BITMAPS) and the
// GEOM_EDITOR trackball that the engine's mouse handling runs (moved here from artist_gl.cpp when the editor's drawing went to VidelicetArtist).
namespace videlicet::editor_graphics {

std::vector<std::uint8_t> glyph_pgm(const GlyphBitmap& glyph) {
    const std::string header = "P5 " + std::to_string(glyph.width) + " " + std::to_string(glyph.height) + " 255 ";
    std::vector<std::uint8_t> bytes(header.begin(), header.end());
    bytes.insert(bytes.end(), glyph.pixels.begin(), glyph.pixels.end());
    return bytes;
}

void Trackball::set_mouse_movement(int old_x, int old_y, int x, int y) {
    // Trackball::Set_Mouse_Movement 00673910: p = 2 * coordinate / size - 1 (float arithmetic), the quaternion of the drag (Trackball::trackball 00673620) added to rvec
    static int count = 0;  // add_quats 00672DD0: the file-level counter that renormalises every 97 additions
    const float w = float(editor_width), h = float(editor_height);
    const float p1x = float(double(float(old_x)) * 2.0 / w - 1.0), p1y = float(double(float(old_y)) * 2.0 / h - 1.0);
    const float p2x = float(double(float(x)) * 2.0 / w - 1.0), p2y = float(double(float(y)) * 2.0 / h - 1.0);
    std::array<float, 4> q{};
    if (p1x == p2x && p1y == p2y) {
        q = {0, 0, 0, 1};
    } else {
        const auto project = [](float px, float py) {  // tb_project_to_sphere with r = 0.8
            const float d = float(std::sqrt(double(py * py + px * px)));
            if (0.7071067811865476 * 0.800000011920929 <= double(d)) {
                const float t = float(0.800000011920929 / 1.4142135623730951);
                return float(double(t * t) / double(d));
            }
            return float(std::sqrt(0.6400000190734865 - double(d) * double(d)));
        };
        const float z1 = project(p1x, p1y), z2 = project(p2x, p2y);
        std::array<float, 3> a{z1 * p2y - z2 * p1y, z2 * p1x - z1 * p2x, p1y * p2x - p1x * p2y};
        const float dx = p1x - p2x, dy = p1y - p2y, dz = z1 - z2;
        float t = float(std::sqrt(double(dy * dy + dx * dx + dz * dz)) / 1.600000023841858);
        t = std::clamp(t, -1.0f, 1.0f);
        const float phi = float(std::asin(double(t))) * 2.0f;
        const float len = float(std::sqrt(double(a[0] * a[0] + a[1] * a[1] + a[2] * a[2])));
        const float scale = float(1.0 / double(len));
        a = {a[0] * scale, a[1] * scale, a[2] * scale};
        const float s = float(std::sin(double(phi * 0.5f)));
        q = {a[0] * s, a[1] * s, a[2] * s, float(std::cos(double(phi * 0.5f)))};
    }
    // add_quats(q, rvec, rvec)
    const auto& q1 = q;
    const auto q2 = rvec;
    const std::array<float, 3> t1{q1[0] * q2[3], q1[1] * q2[3], q1[2] * q2[3]};
    const std::array<float, 3> t2{q2[0] * q1[3], q2[1] * q1[3], q2[2] * q1[3]};
    const std::array<float, 3> tf{q2[1] * q1[2] - q2[2] * q1[1], q1[0] * q2[2] - q2[0] * q1[2], q2[0] * q1[1] - q1[0] * q2[1]};
    std::array<float, 4> dest{tf[0] + (t2[0] + t1[0]), tf[1] + (t2[1] + t1[1]), (tf[2] + (t2[2] + t1[2])), q1[3] * q2[3] - (q2[1] * q1[1] + q2[0] * q1[0] + q2[2] * q1[2])};
    ++count;
    if (count > 97) {
        const float sum = dest[1] * dest[1] + dest[0] * dest[0] + dest[2] * dest[2] + dest[3] * dest[3];
        for (auto& v : dest) v = v / sum;  // normalize by the squared length, as the engine does
        count = 0;
    }
    rvec = dest;
    const float qx = rvec[0], qy = rvec[1], qz = rvec[2], qw = rvec[3];
    m = {1.0f - (qy * qy + qz * qz) * 2.0f, (qy * qx - qw * qz) * 2.0f, (qy * qw + qz * qx) * 2.0f, 0.0f,
         (qy * qx + qw * qz) * 2.0f, 1.0f - (qx * qx + qz * qz) * 2.0f, (qy * qz - qw * qx) * 2.0f, 0.0f,
         (qz * qx - qy * qw) * 2.0f, (qy * qz + qw * qx) * 2.0f, 1.0f - (qx * qx + qy * qy) * 2.0f, 0.0f,
         0.0f, 0.0f, 0.0f, 1.0f};
}

}  // namespace videlicet::editor_graphics
