#pragma once
// The OpenGL drawn pieces of the Artist object editors and icons (docs/ARTIST_GL.md): the engine draws them into an offscreen render area (ICON_EDITOR / OCS_open with
// a pbuffer) and reads them back; here they are drawn into a render context of the process and read back the same way. The engine (Videlicet) calls them through
// viz::EditorGraphics; this library is the editor's half of the split (docs/SPLIT.md).
#include "videlicet/editor_graphics.hpp"
#include "videlicet/font.hpp"
#include "videlicet/icon.hpp"
#include "videlicet/render.hpp"
#include "videlicet/scene.hpp"

#include <array>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace videlicet::artist_gl {

// The data types of the interface are the engine's (Videlicet include/videlicet/editor_graphics.hpp): what its editor command handlers keep and pass to the drawing.
using editor_graphics::GeometryEditorView;
using editor_graphics::GlyphBitmap;
using editor_graphics::ImageEditorView;
using editor_graphics::ImagePixels;
using editor_graphics::MaterialSpec;
using editor_graphics::Trackball;
using editor_graphics::glyph_pgm;

// Everything below as the engine's EditorGraphics (src/artist_graphics.cpp): the embedding application (videlicet-artist, the tests) puts it into EngineOptions::editor_graphics.
viz::EditorGraphics editor_graphics();

// Scenepool::create_icon 00656070 (the branch without a scene editor showing the scene): ICON_EDITOR::init with the scene's camera 0 (background 0, GL_LIGHTING on), the scene
// tree drawn by Editor::draw_scene into 153 x 115 (a zero size selects that), ICON_EDITOR::store 005CC720 (GL_RGB readback, rows flipped). `aspect` is the aspect of the
// scene camera's projection (0: the icon's own); the engine takes it from the scene (the camera's aspect member is set by the scene's output aspect).
runtime::Icon scene_icon(const scene::Scene& scene, const std::filesystem::path& pool, unsigned width = 0, unsigned height = 0, double aspect = 0,
                        std::vector<std::string>* warnings = nullptr);

// The model matrix Geompool::create_icon 004C1C90 builds for a tree with the bounds `low` / `high` (root local): translate to the centre of the x / y extent and back by 2.2 plus the
// front of the box, a quarter turn about x or y when another face of the box is clearly the largest (`keep_front_icon` is the OEM preference m_bKeepFrontGeomIcon), the uniform
// scale 1 / (largest half extent in x and y). Column major, as the engine's Matrix.
struct GeometryView {
    std::array<float, 16> model{};
    float scale = 0;
    bool rotate_x = false, rotate_y = false;
};
GeometryView geometry_icon_view(const std::array<float, 3>& low, const std::array<float, 3>& high, bool keep_front_icon = false);
// Geompool::create_icon 004C1C90 for a pool geometry (a container tree: `geometry` is what GeometryPool::load returns): 64 x 64 by default, the icon editor's Generalcamera
// (45 degrees, near 1, far 20000), two fixed directional lights, background 0.
runtime::Icon geometry_icon(const scene::Scene& geometry, const std::filesystem::path& pool, unsigned width = 0, unsigned height = 0, bool keep_front_icon = false,
                            std::vector<std::string>* warnings = nullptr);

// Fontpool::bitmap_all_characters: every used character from 32 to the last character (Fonts::Get_Last_Character), drawn black on `background` / 255 gray at the
// resolution `resolution` (Fonts::fd.RES, 0 after a load; `RESOLUTION SET`) into a width x height area. nullopt when width * height > 0x4000 (the engine's -1) or
// no render area can be made. `progress` receives the percentages of the "creating bitmaps: %2d%% done" messages (0, 20, 40, 60, 80).
std::optional<std::vector<GlyphBitmap>> font_glyph_bitmaps(const render::Font& font, int resolution, float background, int width, int height,
                                                           const std::function<void(int)>& progress = {});
// Fontpool::create_icon 0047F830: 130 x 30 by default, background 1.0, lit with the default material and no light (the glyphs come out dark gray), the first 13 used characters
// of the sample string "ABCabc123!@#$DEF...", spaced by the pair advance.
runtime::Icon font_icon(const render::Font& font, int resolution = 0, unsigned width = 0, unsigned height = 0);

// ---- the windows of the object editors (EDITOR CREATE FONT* / GEOM* / IMAGE* / MATERIAL*), docs/ARTIST_GL.md section 4 --------------------------------------------------
// Each draws one frame the way the editor's redraw does (OCS render window: the same OpenGL calls) and reads it back: RGBA, rows top first, alpha 255.

// GEOM_EDITOR::redraw 004B3550. `rotation` is Trackball::m (the quaternion's matrix), the translations are trans_x / y / z of the editor (the mouse moves them by 1/200 of a pixel
// unit). Window size = the frame size; the Generalcamera has near 0.01, far 200 and the aspect of the window (GEOM_EDITOR::command WINDOW_OPEN).
render::Image geometry_editor_frame(const scene::Scene& geometry, const std::filesystem::path& pool, unsigned width, unsigned height, const GeometryEditorView& view,
                                    std::vector<std::string>* warnings = nullptr);


// The UI colours of the object editor windows (not of the objects they show): the stock values are the editors' own (Viz Classic); a UI theme (docs/ARTIST_THEMES.md,
// the host's `artist_theme gl`) sets others. The geometry and material windows draw no UI colour (their black is the object's view) and keep it.
struct EditorPalette {
    std::array<float, 3> font_background{0.69999999f, 0.69999999f, 0.69999999f};  // FONT_EDITOR::redraw's clear
    std::array<float, 3> font_ink{0.0f, 0.0f, 0.0f};                                // the glyphs' colour
    std::array<float, 3> image_background{0.80000001f, 0.80000001f, 0.80000001f};  // IMAGE_EDITOR::redraw's clear around the picture
};
void set_editor_palette(const EditorPalette& palette);
const EditorPalette& editor_palette();

// FONT_EDITOR::redraw 0047D0F0: the test string in the font at `resolution` (0..5) on a 0.7 gray, `draw_mode` 'f' filled (meshes and outlines), 'o' outline, 'w' wire frame.
render::Image font_editor_frame(const render::Font& font, int resolution, const std::string& text, char draw_mode, unsigned width, unsigned height);

// IMAGE_EDITOR::redraw 005CE490 + redraw_editing 005CDED0 for a picture that is no video: glDrawPixels at the given zoom on a 0.8 gray, `view` 1 the colours, 2 the alpha channel,
// then the marching ants rectangle of the mode (0 none, 1 scale, 2 stretch, 3 crop, 4 flip).
render::Image image_editor_frame(const ImagePixels& picture, ImageEditorView& view, unsigned width, unsigned height);

// MATERIAL_EDITOR::redraw 005DC3D0 -> Material::draw_icon 005B3AF0: the material on a lit sphere (radius 1.27, 20 x 20, two point lights at (+-100, 100, 100)). The Peak logo that
// the engine draws on top (PEAKLOGO / PEAKKUGEL, built by init_peaklogo 005B2C20 from contour tables) is not reconstructed.
render::Image material_editor_frame(const MaterialSpec& material, unsigned width, unsigned height);

}  // namespace videlicet::artist_gl
