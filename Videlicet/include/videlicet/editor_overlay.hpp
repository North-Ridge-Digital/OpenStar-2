#pragma once
// What the scene editor draws over the scene in its render window (SCENE_EDITOR::do_redraw 00653B80), docs/ARTIST_VIEWPORT.md section 5: the selection overlay of the edited
// container (axes, bounding box) and the safe / title area frames. Drawn by the renderer after the scene passes (FrameSelection::overlay) with the
// drawing the embedding application provides (EditorGraphics).
#include <array>
#include <optional>
#include <vector>

namespace videlicet::render {

struct EditorOverlay {
    int width = 0, height = 0;  // the window (m_size)
    // editor_state bit 4 ("BB"): the selection overlay of the edited container
    bool selection_overlay = false;
    struct Selection {
        std::array<double, 16> matrix{};            // CONTAINER::get_matrix of the edited container (parent matrix, position, rotation, scaling, centre translation)
        std::array<float, 3> center{};              // transformation.center (as stored)
        std::optional<std::array<float, 6>> bounds; // CONTAINER::calculate_bounding_box: low x y z, high x y z in the container's own frame; none = no geometry in the subtree
        bool group = false;                         // the container has children (BB_COLOR_GROUP instead of BB_COLOR_OBJECT)
    };
    std::optional<Selection> selection;
    // SET_SAFE_AREA / SET_TITLE_AREA: the configuration's safe_area_size / title_area_size in percent
    std::optional<float> safe_area, title_area;
};

// What a side view draws before the scene (Viewingcamera::draw_grid 0067E7C0, draw_zoom_rectangle 0067D220): line segments in the frame of a matrix.
struct SideUnderlay {
    struct Line {
        float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
        int shade = 0;  // 0 GRID_MIDDLE_COLOR, 1 GRID_COLOR, 2 GRID_LIGHT_COLOR
    };
    std::array<double, 16> grid_model{};
    std::vector<Line> grid;
    bool zoom_rectangle = false;
    std::array<double, 16> zoom_model{};
    std::array<std::array<float, 2>, 4> zoom_vertices{};
};
// The drawing of both (draw_side_underlay, draw_editor_overlay, with the axis and area arithmetic of Editing_Tools) is editor code: VidelicetArtist, `videlicet_artist_gl`,
// handed to the engine through EngineOptions::editor_graphics (videlicet/editor_graphics.hpp).

}  // namespace videlicet::render
