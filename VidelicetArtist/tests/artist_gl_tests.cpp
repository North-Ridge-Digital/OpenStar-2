// artist_gl (src/artist_gl.cpp): the OpenGL drawn pieces of the Artist object editors, with synthetic fonts, pictures and trees (docs/ARTIST_GL.md). The expected values are worked
// out by hand from the decompiled functions named at each group.
#include "videlicet/artist_gl.hpp"

#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace videlicet;

namespace {
[[noreturn]] void fail(const std::string& what) { throw std::runtime_error(what); }
void require(bool ok, const std::string& what) {
    if (!ok) fail(what);
}
bool near(float a, float b, float eps = 1e-5f) { return std::fabs(a - b) <= eps; }

// a font with one character 'A' (65): a quad from (2, 2) to (8, 8) in a 10 x 10 box
render::Font make_font() {
    render::Font font;
    font.bounds = {0, 0, 10, 10};
    font.first_character = 32;
    font.last_character = 70;
    font.outline_done = true;
    font.pair_advances.assign(65536, 0.0f);
    auto& character = font.characters[65];
    character.used = true;
    character.name = "A";
    character.advance = {9, 0};
    render::CachedFontSubgeometry mesh;
    mesh.word_count = 1;
    render::CachedFontBatch batch;
    batch.primitive = 7;  // GL_QUADS
    for (const auto& [x, y] : {std::pair{2.0f, 2.0f}, {8.0f, 2.0f}, {8.0f, 8.0f}, {2.0f, 8.0f}}) {
        render::CachedFontVertex vertex;
        vertex.position = {x, y, 0.0f};
        batch.vertices.push_back(vertex);
    }
    mesh.batches.push_back(batch);
    character.geometry.subgeometry[{2, 0}] = mesh;
    for (std::size_t i = 0; i < 65536; ++i) font.pair_advances[i] = 9.0f;
    return font;
}

// Geompool::create_icon 004C1C90: the model matrix of the icon from the bounds of the tree
void geometry_view() {
    // a flat box in the xy plane: no rotation, scale 1 / 10, the front of the box (z 2) 2.2 behind the camera plus the scaled depth
    auto view = artist_gl::geometry_icon_view({-10, -5, 0}, {10, 5, 2});
    require(!view.rotate_x && !view.rotate_y, "xy is the largest face: no rotation");
    require(near(view.scale, 0.1f), "scale 1 / 10");
    require(near(view.model[0], 0.1f) && near(view.model[5], 0.1f) && near(view.model[10], 0.1f), "the diagonal is the scale");
    require(near(view.model[12], 0.0f) && near(view.model[13], 0.0f) && near(view.model[14], -2.4f), "translation (0, 0, -2.2 - 2 * 0.1)");
    // an off centre box: the centre moves to the origin
    view = artist_gl::geometry_icon_view({0, 0, 0}, {20, 10, 0});
    require(near(view.scale, 0.1f) && near(view.model[12], -1.0f) && near(view.model[13], -0.5f), "centre (10, 5) scaled by 0.1 is moved to the origin");
    // the xz face is the largest by far: a quarter turn about x (rotate_x(-90)): the second column becomes -z, the third +y
    view = artist_gl::geometry_icon_view({-10, -1, -10}, {10, 1, 10});
    require(view.rotate_x && !view.rotate_y, "the xz face is the largest");
    require(near(view.model[4], 0.0f) && near(view.model[5], 0.0f, 1e-5f) && near(view.model[6], -0.1f) && near(view.model[9], 0.1f), "rotate_x(-90) then the scale: " + std::to_string(view.model[6]) + " " + std::to_string(view.model[9]));
    // the yz face: a quarter turn about y
    view = artist_gl::geometry_icon_view({-1, -10, -10}, {1, 10, 10});
    require(!view.rotate_x && view.rotate_y, "the yz face is the largest");
    // the xz face 4 percent larger than the xy face is not enough (the limit is 10 percent), 20 percent is
    view = artist_gl::geometry_icon_view({-10, -5, 0}, {10, 5, 10.4f});
    require(!view.rotate_x && !view.rotate_y, "an xz face 4 percent above xy keeps the front");
    view = artist_gl::geometry_icon_view({-10, -5, 0}, {10, 5, 12.0f});
    require(view.rotate_x && !view.rotate_y, "an xz face 20 percent above xy turns");
    // within 10 percent of the xy face: no rotation; with the OEM preference m_bKeepFrontGeomIcon: none either
    view = artist_gl::geometry_icon_view({-10, -10, -0.5f}, {10, 10, 0.5f});
    require(!view.rotate_x && !view.rotate_y, "a thin box keeps its front");
    view = artist_gl::geometry_icon_view({-10, -1, -10}, {10, 1, 10}, true);
    require(!view.rotate_x && !view.rotate_y, "m_bKeepFrontGeomIcon keeps the front");
    // an empty box: scale 0
    view = artist_gl::geometry_icon_view({0, 0, 0}, {0, 0, 0});
    require(view.scale == 0.0f, "a box without extent has scale 0");
}

// Trackball 00673910 / 00673620 / 00672DD0
void trackball() {
    artist_gl::Trackball ball;
    ball.set_editor_size(200, 100);
    ball.set_mouse_movement(100, 50, 100, 50);  // no movement: the identity quaternion
    require(ball.rvec[0] == 0 && ball.rvec[1] == 0 && ball.rvec[2] == 0 && ball.rvec[3] == 1, "no drag, no rotation");
    require(ball.m[0] == 1 && ball.m[5] == 1 && ball.m[10] == 1 && ball.m[1] == 0, "the identity matrix");
    ball.set_mouse_movement(100, 50, 140, 50);  // a horizontal drag turns about the vertical axis
    require(std::fabs(ball.rvec[0]) < 1e-6f && std::fabs(ball.rvec[2]) < 1e-6f && std::fabs(ball.rvec[1]) > 0.05f, "a horizontal drag is a rotation about y");
    float length = 0;
    for (float v : ball.rvec) length += v * v;
    require(near(length, 1.0f, 1e-4f), "a unit quaternion");
    // the matrix is a rotation: orthonormal rows
    for (int row = 0; row < 3; ++row) {
        float sum = 0;
        for (int col = 0; col < 3; ++col) sum += ball.m[std::size_t(row * 4 + col)] * ball.m[std::size_t(row * 4 + col)];
        require(near(sum, 1.0f, 1e-4f), "row " + std::to_string(row) + " has unit length");
    }
    ball.set_mouse_movement(140, 50, 100, 50);  // and back
    require(near(ball.m[0], 1.0f, 1e-3f) && near(ball.m[5], 1.0f, 1e-3f) && near(ball.m[10], 1.0f, 1e-3f), "dragging back undoes the rotation");
}

// Fontpool::bitmap_all_characters 00480560
void glyph_bitmaps() {
    const auto font = make_font();
    require(!artist_gl::font_glyph_bitmaps(font, 0, 200, 200, 200).has_value(), "more than 0x4000 pixels is the engine's -1");
    require(!artist_gl::font_glyph_bitmaps(font, 0, 200, 150, 150).has_value(), "150 x 150 is above 0x4000 (16384) pixels");
    require(artist_gl::font_glyph_bitmaps(font, 0, 200, 128, 128).has_value(), "128 x 128 is exactly 0x4000 pixels: allowed");
    std::vector<int> progress;
    const auto bitmaps = artist_gl::font_glyph_bitmaps(font, 0, 200, 20, 20, [&](int percent) { progress.push_back(percent); });
    require(bitmaps && bitmaps->size() == 1, "one used character");
    const auto& glyph = bitmaps->front();
    require(glyph.code == 65 && glyph.name == "A" && glyph.width == 20 && glyph.height == 20 && glyph.pixels.size() == 400, "the glyph");
    require(glyph.pixels[10 * 20 + 10] == 0, "the quad is black");
    require(glyph.pixels[0] == 200 && glyph.pixels[19] == 200 && glyph.pixels[399] == 200, "the background is 200 (the first argument)");
    require(progress == std::vector<int>({0}), "the progress messages are at the counters 0, 44, 89, 133 and 178 (this range has 39 characters)");
    const auto pgm = artist_gl::glyph_pgm(glyph);
    const std::string header(pgm.begin(), pgm.begin() + 13);
    require(header == "P5 20 20 255 ", "P5 header: " + header);
    require(pgm.size() == std::string("P5 20 20 255 ").size() + 400, "the file is the header and the rows");
    // an odd width: the rows of the readback are padded to 4 bytes, the file keeps only the width
    const auto odd = artist_gl::font_glyph_bitmaps(font, 0, 0, 13, 7);
    require(odd && odd->front().pixels.size() == 13 * 7, "13 x 7 bitmap");
}

// Fontpool::create_icon 0047F830: 130 x 30, white background, the first used characters in the default material under GL_LIGHTING without a light
void font_icon() {
    const auto font = make_font();
    const auto icon = artist_gl::font_icon(font);
    require(icon.width() == 130 && icon.height() == 30, "130 x 30");
    const auto rgb = icon.rgb();
    require(rgb[0] == 255 && rgb[1] == 255 && rgb[2] == 255, "the corner is the background 1.0");
    // 'A' is drawn: some pixel is the lit default material (0.2 ambient material * 0.2 global ambient = 0.04 -> 10)
    bool dark = false;
    for (std::size_t i = 0; i < rgb.size(); i += 3)
        if (rgb[i] == 10 && rgb[i + 1] == 10 && rgb[i + 2] == 10) dark = true;
    require(dark, "the glyph has the colour 10, 10, 10 of the unlit default material");
}

// the editor windows
void editor_frames() {
    const auto font = make_font();
    auto frame = artist_gl::font_editor_frame(font, 2, "A", 'f', 60, 40);
    require(frame.width == 60 && frame.height == 40 && frame.rgba.size() == 60 * 40 * 4, "font frame size");
    require(frame.rgba[0] == 178 && frame.rgba[1] == 178 && frame.rgba[2] == 178 && frame.rgba[3] == 255, "the font editor clears to 0.7 gray: " + std::to_string(frame.rgba[0]));
    bool black = false;
    for (std::size_t i = 0; i < frame.rgba.size(); i += 4)
        if (frame.rgba[i] == 0 && frame.rgba[i + 1] == 0 && frame.rgba[i + 2] == 0) black = true;
    require(black, "the glyph is black");
    // FONT_EDITOR::redraw 0047D0F0 centres the string vertically ((ury - v11) * 0.5): in a tall window the margins above and below the black rows agree
    {
        const auto tall = artist_gl::font_editor_frame(font, 2, "A", 'f', 40, 120);
        int first = -1, last = -1;
        for (int row = 0; row < 120; ++row)
            for (int col = 0; col < 40; ++col) {
                const std::size_t at = (std::size_t(row) * 40 + std::size_t(col)) * 4;
                if (tall.rgba[at] < 60 && tall.rgba[at + 1] < 60 && tall.rgba[at + 2] < 60) {
                    if (first < 0) first = row;
                    last = row;
                }
            }
        require(first >= 0, "the glyph is drawn in the tall window");
        const int above = first, below = 119 - last;
        require(std::abs(above - below) <= 2, "vertical centring: " + std::to_string(above) + " above, " + std::to_string(below) + " below");
    }
    // IMAGE_EDITOR::redraw: 0.8 gray (204), the picture at zoom 2 centred (4 x 2 RGB -> 8 x 4 pixels in a 20 x 10 window): lower left (6, 3)
    const std::vector<std::uint8_t> pixels{255, 0, 0, 0, 255, 0, 0, 0, 255, 255, 255, 0,   // row 0 (the bottom row of the window)
                                           10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 110, 120};
    artist_gl::ImagePixels picture{4, 2, 0x1907, pixels.data()};
    artist_gl::ImageEditorView view;
    view.view = 1;
    view.zoom = 2;
    auto image = artist_gl::image_editor_frame(picture, view, 20, 10);
    require(view.lower_left_x == 6 && view.lower_left_y == 3, "lower left of the picture: " + std::to_string(view.lower_left_x) + " " + std::to_string(view.lower_left_y));
    require(image.rgba[0] == 204 && image.rgba[1] == 204 && image.rgba[2] == 204, "the background is 0.8 gray");
    const auto at = [&](int x, int y_from_bottom) {
        const std::size_t row = std::size_t(9 - y_from_bottom);
        return std::array<int, 3>{image.rgba[(row * 20 + std::size_t(x)) * 4], image.rgba[(row * 20 + std::size_t(x)) * 4 + 1], image.rgba[(row * 20 + std::size_t(x)) * 4 + 2]};
    };
    require(at(6, 3) == std::array<int, 3>({255, 0, 0}) && at(7, 4) == std::array<int, 3>({255, 0, 0}), "the first pixel covers 2 x 2 window pixels");
    require(at(8, 3) == std::array<int, 3>({0, 255, 0}), "the second pixel");
    require(at(6, 5) == std::array<int, 3>({10, 20, 30}) && at(13, 6) == std::array<int, 3>({100, 110, 120}), "the second picture row is above the first");
    // the alpha view of an alpha only picture shows the values as gray
    const std::vector<std::uint8_t> alpha{0, 100, 200, 255};
    artist_gl::ImagePixels alpha_picture{4, 1, 0x1906, alpha.data()};
    artist_gl::ImageEditorView alpha_view;
    alpha_view.view = 2;
    auto alpha_image = artist_gl::image_editor_frame(alpha_picture, alpha_view, 20, 10);
    const auto alpha_at = [&](int x) {
        const std::size_t row = std::size_t(9 - alpha_view.lower_left_y);
        return int(alpha_image.rgba[(row * 20 + std::size_t(x)) * 4]);
    };
    require(alpha_at(alpha_view.lower_left_x) == 0 && alpha_at(alpha_view.lower_left_x + 1) == 100 && alpha_at(alpha_view.lower_left_x + 3) == 255, "the alpha view draws the alpha values as luminance");
    // the marching ants of the crop mode: the rectangle lies on the picture's edge offsets
    artist_gl::ImageEditorView crop;
    crop.mode = 3;
    crop.crop_left = 1;
    crop.crop_right = 1;
    crop.crop_top = 0;
    crop.crop_bottom = 0;
    artist_gl::image_editor_frame(picture, crop, 20, 10);
    require(crop.x1 == crop.lower_left_x + 1 && crop.x2 == crop.lower_left_x + 4 - 1 && crop.y1 == crop.lower_left_y && crop.y2 == crop.lower_left_y + 2, "the rectangle of the crop mode");
    require(crop.stipple == 0x807Fu, "the stipple pattern 255 (low bit set) rotates right by one bit per frame: " + std::to_string(crop.stipple));
    // MATERIAL_EDITOR::redraw: a black window with the lit sphere in the middle
    artist_gl::MaterialSpec spec;
    auto material = artist_gl::material_editor_frame(spec, 80, 60);
    require(material.rgba[0] == 0 && material.rgba[1] == 0 && material.rgba[2] == 0 && material.rgba[3] == 255, "the material editor clears to black");
    const std::size_t center = (30 * 80 + 40) * 4;
    require(material.rgba[center] > 100, "the sphere is lit in the middle: " + std::to_string(material.rgba[center]));
}

// the scene icon of a scene without geometry: black, 153 x 115
void scene_icon() {
    scene::Scene empty;
    empty.cameras.push_back(scene::Camera{});
    const auto icon = artist_gl::scene_icon(empty, ".", 0, 0, 0);
    require(icon.width() == 153 && icon.height() == 115, "153 x 115");
    for (auto byte : icon.rgb())
        if (byte != 0) fail("an empty scene draws nothing on the black background");
}
}  // namespace

int main() {
    try {
        geometry_view();
        trackball();
        glyph_bitmaps();
        font_icon();
        editor_frames();
        scene_icon();
    } catch (const std::exception& e) {
        std::cerr << "artist_gl test failed: " << e.what() << "\n";
        return 1;
    }
    std::cout << "artist_gl tests passed\n";
    return 0;
}
