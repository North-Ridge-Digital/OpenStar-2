#pragma once
// The data of one side view's camera (Viewingcamera in viz.exe, 0x18C bytes, six per SCENE_EDITOR): docs/ARTIST_VIEWPORT.md section 7. Kept apart from the camera's
// methods (viewport.hpp) so that the editor pool can store it without knowing the math.
namespace videlicet::viewport {

struct ViewingState {
    int type = 0;                                  // edit_type: 0 FRONT, 1 BACK, 2 LEFT, 3 RIGHT, 4 TOP, 5 BOTTOM
    float x = 0, y = 0, z = 0;                     // pos.pos (set_type puts the camera 5000 away on its axis)
    float top = 500, near_plane = 1, far_plane = 20000;  // half height of the view, fNear, fFar (Viewingcamera::Viewingcamera 0067E6E0)
    float width = 0, height = 0, aspect = 1;       // the window (SCENE_EDITOR::do_redraw sets them before every frame)
    int zoom_x1 = 0, zoom_y1 = 0, zoom_x2 = 0, zoom_y2 = 0;  // zoom rectangle in view units
    int zooming = 0;                               // draw_zoom_rectangle sets 1, zoom_to_rectangle turns it into 2 (zoom_to_value)
    int grid_size = 100;                           // GRID*SIZE
};

// Viewingcamera::reset 0067CDB0
inline void reset(ViewingState& state) {
    state.x = state.y = state.z = 0;
    state.near_plane = 1.0f;
    state.far_plane = 20000.0f;
    state.top = 500.0f;
}

}  // namespace videlicet::viewport
