#pragma once
// Picking in the render window, as viz.exe does it (docs/ARTIST_VIEWPORT.md section 3). The engine draws the scene a second time with every container in a flat colour that
// encodes its position in the draw order, reads the pixels back around the click and decodes the colour; there is no ray casting. Header only and platform free: the renderer
// (src/render.cpp) colours the items with `color`, the viewport (src/scene_edit/viewport.cpp) decodes with `select`, the tests use both on synthetic buffers.
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace videlicet::pick {

// Editor::draw_scene_for_picking 005A7700 (and Picking::operator++ 00598F60, `add word ptr [esi+10h], 1`): the 16 bit counter `picking` is incremented before every node and
// glColor3ub(16 * (p >> 8), 16 * (p >> 4), 16 * (p & 0xff)) is issued, i.e. the low 12 bits of the counter sit in the high nibbles of red (bits 8-11), green (4-7) and blue (0-3).
inline std::array<std::uint8_t, 3> color(unsigned counter) {
    const unsigned p = counter & 0xffffu;
    return {static_cast<std::uint8_t>(16u * (p >> 8)), static_cast<std::uint8_t>(16u * (p >> 4)), static_cast<std::uint8_t>(16u * (p & 0xffu))};
}

// Picking::_get_selected 005E4B50: (pixel[2] >> 4) + (pixel[1] & 0xF0) + 16 * (pixel[0] & 0xF0). 0 = nothing.
inline unsigned decode(const std::uint8_t* rgb) { return (rgb[2] >> 4) + (rgb[1] & 0xF0u) + 16u * (rgb[0] & 0xF0u); }

// The result of the picking draw: what glReadPixels would return from the engine's window (rows from the bottom, three bytes per pixel, one float depth per pixel).
struct Buffer {
    unsigned width = 0, height = 0;
    std::vector<std::uint8_t> rgb;
    std::vector<float> depth;
    std::array<float, 16> view_projection{};  // the camera's result matrix (projection * view) of this draw: what Vertex3D::unproject takes as `proj`
    std::vector<std::size_t> items;           // the render model container drawn for counter value i + 1
    bool empty() const { return width == 0 || height == 0; }
};

struct Hit {
    unsigned id = 0;  // the decoded counter value (1 based position in the draw order)
    float depth = 0;  // Picking::z_value: the depth of the pixel that carried the id
};

// Picking::get_selected 005E4BB0 (called by Picking::execute_select 005E54D0 with the pressed position): reads a 9x9 block around (x, y) (window pixels, y up) and answers the
// id of the centre pixel when it has one, else the first pixel with an id on the rings of 3x3, 5x5, 7x7 and 9x9 around it. A ring is walked as the decompile does: the left and the
// right column from the bottom row up (left first), then the interior of the bottom and the top row from left to right (bottom first). Outside the window there is no pixel.
inline std::optional<Hit> select(const Buffer& buffer, int x, int y) {
    const auto at = [&](int px, int py) -> std::optional<Hit> {
        if (px < 0 || py < 0 || px >= static_cast<int>(buffer.width) || py >= static_cast<int>(buffer.height)) return std::nullopt;
        const std::size_t index = static_cast<std::size_t>(py) * buffer.width + static_cast<std::size_t>(px);
        if (index * 3 + 2 >= buffer.rgb.size()) return std::nullopt;
        const unsigned id = decode(&buffer.rgb[index * 3]);
        if (id == 0) return std::nullopt;
        return Hit{id, index < buffer.depth.size() ? buffer.depth[index] : 0.0f};
    };
    if (const auto centre = at(x, y)) return centre;
    for (int side = 3; side <= 9; side += 2) {
        const int half = side / 2;
        for (int row = 0; row < side; ++row) {
            if (const auto hit = at(x - half, y - half + row)) return hit;
            if (const auto hit = at(x + half, y - half + row)) return hit;
        }
        for (int column = 1; column < side - 1; ++column) {
            if (const auto hit = at(x - half + column, y - half)) return hit;
            if (const auto hit = at(x - half + column, y + half)) return hit;
        }
    }
    return std::nullopt;
}

}  // namespace videlicet::pick
