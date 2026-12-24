#pragma once
// The OpenGL drawn pieces of the editor (icons, the windows of the pool object editors, the scene editor's overlays) as the engine calls them. In viz.exe they are engine
// functions (Scenepool::create_icon 00656070, Geompool::create_icon 004C1C90, Fontpool::bitmap_all_characters 00480560, GEOM_EDITOR::redraw 004B3550, FONT_EDITOR::redraw
// 0047D0F0, IMAGE_EDITOR::redraw 005CE490, MATERIAL_EDITOR::redraw 005DC3D0, SCENE_EDITOR::do_redraw 00653B80); in this project they live in the editor's repository
// (VidelicetArtist, library `videlicet_artist_gl`) and the embedding application hands them to the engine through EngineOptions::editor_graphics, the same way it hands over
// the editor windows (EditorWindowHost). An engine without them (`videlicet serve`, the engine's own tests) draws no editor pieces: saved objects get no `.icon`,
// `FONT GET_BITMAPS` answers the engine's "ERROR creating bitmaps", the object editor windows and the overlays stay undrawn.
// The data types below are the interface: what the engine's command handlers keep per editor and pass to the drawing.
#include "videlicet/editor_overlay.hpp"
#include "videlicet/font.hpp"
#include "videlicet/icon.hpp"
#include "videlicet/render.hpp"
#include "videlicet/scene.hpp"

#include <array>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace videlicet::editor_graphics {

// One glyph of Fontpool::bitmap_all_characters 00480560: the character, its name (Fonts::Get_Character_Name) and the 8 bit gray bitmap (GL_RED readback), top row first.
struct GlyphBitmap {
    int code = 0;
    std::string name;
    int width = 0, height = 0;
    std::vector<std::uint8_t> pixels;
};
// The file the engine writes for a glyph (`<DB_DIR>/<code>.pgm`): "P5 <w> <h> 255 " and the rows, top first.
std::vector<std::uint8_t> glyph_pgm(const GlyphBitmap& glyph);

// GEOM_EDITOR::redraw 004B3550. `rotation` is Trackball::m (the quaternion's matrix), the translations are trans_x / y / z of the editor (the mouse moves them by 1/200 of a pixel
// unit). Window size = the frame size; the Generalcamera has near 0.01, far 200 and the aspect of the window (GEOM_EDITOR::command WINDOW_OPEN).
struct GeometryEditorView {
    float trans_x = 0, trans_y = 0, trans_z = 0;
    std::array<float, 16> rotation{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
};

// Trackball (005 sources 00673910 Set_Mouse_Movement, 00673620 trackball, 00672DD0 add_quats, 00673510 axis_to_quat): the accumulated rotation of the mouse drags.
struct Trackball {
    std::array<float, 4> rvec{0, 0, 0, 1};   // the accumulated quaternion
    std::array<float, 16> m{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};  // Trackball::m, the matrix of rvec
    int editor_width = 0, editor_height = 0;  // Trackball::Set_Editor_Size
    void set_editor_size(int width, int height) {editor_width = width;editor_height = height;}
    void set_mouse_movement(int old_x, int old_y, int x, int y);
};

// IMAGE_EDITOR::redraw 005CE490 + redraw_editing 005CDED0 for a picture that is no video: glDrawPixels at the given zoom on a 0.8 gray, `view` 1 the colours, 2 the alpha channel,
// then the marching ants rectangle of the mode (0 none, 1 scale, 2 stretch, 3 crop, 4 flip).
struct ImageEditorView {
    int view = 1, zoom = 1, mode = 0;
    int crop_left = 0, crop_right = 0, crop_top = 0, crop_bottom = 0;
    int scale_x = 0, scale_y = 0, stretch_x = 0, stretch_y = 0;
    unsigned stipple = 255;  // the stipple pattern (IMAGE_EDITOR ctor: 255), rotated by one bit per redraw
    // outputs of the frame: where the picture sits in the window and the rectangle of the mode (redraw_editing), which the mouse handles are tested against
    int lower_left_x = 0, lower_left_y = 0;
    int x1 = -1, y1 = -1, x2 = -1, y2 = -1;
};
struct ImagePixels {unsigned width = 0, height = 0, format = 0; const std::uint8_t* data = nullptr;};

// MATERIAL_EDITOR::redraw 005DC3D0 -> Material::draw_icon 005B3AF0: the material on a lit sphere (radius 1.27, 20 x 20, two point lights at (+-100, 100, 100)).
struct MaterialSpec {
    std::array<float, 3> ambient{0.2f, 0.2f, 0.2f}, diffuse{0.8f, 0.8f, 0.8f}, emission{0, 0, 0}, specular{0.2f, 0.2f, 0.2f}, color{0, 0, 0};
    float shininess = 25.6f, alpha = 1.0f;
    bool enlighted = true;
};

}  // namespace videlicet::editor_graphics

namespace videlicet::viz {

// What the embedding application provides (VidelicetArtist: artist::editor_graphics()). Every member may be empty; the engine then leaves that piece undrawn.
struct EditorGraphics {
    // Scenepool::create_icon 00656070 / Geompool::create_icon 004C1C90 of a saved scene / pool geometry (the default icon sizes). `aspect`: the output aspect (0: the icon's own).
    std::function<runtime::Icon(const scene::Scene& scene, const std::filesystem::path& pool, double aspect)> scene_icon;
    std::function<runtime::Icon(const scene::Scene& geometry, const std::filesystem::path& pool)> geometry_icon;
    // Fontpool::bitmap_all_characters 00480560: nullopt for the engine's -1.
    std::function<std::optional<std::vector<editor_graphics::GlyphBitmap>>(const render::Font& font, int resolution, float background, int width, int height)> font_glyph_bitmaps;
    // The object editor windows, one frame each (RGBA, rows top first).
    std::function<render::Image(const render::Font& font, int resolution, const std::string& text, char draw_mode, unsigned width, unsigned height)> font_editor_frame;
    std::function<render::Image(const scene::Scene& geometry, const std::filesystem::path& pool, unsigned width, unsigned height,
                                const editor_graphics::GeometryEditorView& view, std::vector<std::string>* warnings)> geometry_editor_frame;
    std::function<render::Image(const editor_graphics::ImagePixels& picture, editor_graphics::ImageEditorView& view, unsigned width, unsigned height)> image_editor_frame;
    std::function<render::Image(const editor_graphics::MaterialSpec& material, unsigned width, unsigned height)> material_editor_frame;
    // SCENE_EDITOR::do_redraw: drawn with the current OpenGL context inside the scene pass (FrameSelection::underlay / overlay).
    std::function<void(const render::SideUnderlay& underlay)> draw_side_underlay;
    std::function<void(const render::EditorOverlay& overlay)> draw_editor_overlay;
};

}  // namespace videlicet::viz
