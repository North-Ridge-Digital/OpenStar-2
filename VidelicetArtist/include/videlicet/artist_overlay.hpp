#pragma once
// The drawing of the scene editor's overlays (SCENE_EDITOR::do_redraw 00653B80, docs/ARTIST_VIEWPORT.md section 5). The data (render::EditorOverlay, render::SideUnderlay) is the
// engine's (Videlicet include/videlicet/editor_overlay.hpp); the engine calls these through viz::EditorGraphics (artist_gl::editor_graphics()).
#include "videlicet/editor_overlay.hpp"

#include <array>

namespace videlicet::render {

// Draws with the current OpenGL context (projection * view loaded); the matrices and attributes are restored.
void draw_side_underlay(const SideUnderlay& underlay);

// The axis lengths of Editing_Tools::set_parameter 005972B0 (left, right, up, down, front, back) for a centre and the bounding box.
std::array<float, 6> overlay_axis_lengths(const std::array<float, 3>& center, const std::array<float, 3>& low, const std::array<float, 3>& high);
// The rectangle of Editing_Tools::draw_areas 005A1BD0 (case 0 / 1, one size for both axes): left, bottom, right, top in window pixels (y up).
std::array<int, 4> overlay_area_rectangle(float size_percent, int width, int height);
// Draws with the current OpenGL context: the camera's projection (projection * view) must be loaded, the modelview is replaced.
void draw_editor_overlay(const EditorOverlay& overlay);

}  // namespace videlicet::render
