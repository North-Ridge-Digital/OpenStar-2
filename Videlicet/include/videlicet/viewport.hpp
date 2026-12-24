#pragma once
// The mouse and keyboard handling of the editors' render window (SCENE_EDITOR in viz.exe), phase A4c of docs/VIZ_ARTIST_REPLICA_PLAN.md; every function names the viz.exe
// function it follows and docs/ARTIST_VIEWPORT.md lists what is and is not reconstructed. Platform free: the host window (src/artist/host.cpp) turns Win32 messages into
// `Event`s, the engine (src/viz_engine.cpp) supplies the picking pass and the GUI queue through `Services`; the scene is edited through the A2 document (SceneEditor).
#include "videlicet/pick.hpp"
#include "videlicet/scene_edit.hpp"
#include "videlicet/viewing_state.hpp"

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace videlicet::viewport {

// OCS::GetKeyboardState 006C2F00: the word the editor reads with every mouse event. The keys are polled with GetKeyState, so the host must pass the state at the time of the event.
namespace key {
constexpr unsigned left_ctrl = 0x1, left_alt = 0x2, shift = 0x4, c = 0x8, z = 0x10, x = 0x20, f = 0x40, o = 0x80, i = 0x100, p = 0x200, u = 0x400, v = 0x800, n = 0x1000,
                   right_ctrl = 0x2000, right_alt = 0x8000;
}
// The `nFlags` of the Windows mouse messages (MK_*).
namespace mk {
constexpr unsigned left = 0x1, right = 0x2, shift = 0x4, control = 0x8, middle = 0x10;
}
// SCENE_EDITOR::editor_action (the values the handlers store and test).
enum Action : int {
    none = 0,
    move_container = 1,   // left button on a picked container
    move_depth = 2,       // left + middle button
    pan_view = 3,         // side views
    menu = 4,             // right button: the editor's own popup menu
    scale = 5,            // scale handles
    rotate_container = 6, // middle button: trackball rotation
    zoom_in_rectangle = 7, zoom_out_rectangle = 8,  // side views, Z / X key
    camera_direction = 9, // I key: pan / tilt / twist of the viewed camera
    camera_orbit = 10,    // O key: orbit around the point of interest
    camera_position = 11, // P key: move the camera
    camera_zoom = 12,     // U key: field of view
    rubber_band = 14,     // right control + left button
};

// ---- camera editing (Rendercamera::set_em_*) -------------------------------------------------------------------------------------
// The members of the viewed camera the mouse changes (position, rotation = tilt / pan / twist, the direction vector, fovy) and the lock.
struct CameraPose {
    doc::Vec3 position, direction;
    float tilt = 0, pan = 0, twist = 0, fovy = 45;
    bool locked = false;
};
// What Rendercamera remembers while a drag runs (remember_pan / _tilt / _twist, remember_pos, remember_point_of_interest, remember_fovy, old_mouse_x / _y).
struct CameraDrag {
    CameraPose start;
    doc::Vec3 point_of_interest;
    float old_mouse_x = 0, old_mouse_y = 0;
};
// The `init` calls (set_em_rotation 00624570, set_em_orbit 006205E0, set_em_position 006203C0, set_em_fovy 0061E0C0 with init = true) store the starting state.
CameraDrag begin_drag(const CameraPose& pose, int mouse_x, int mouse_y);
// The moves. `pressed` is SCENE_EDITOR::mouse_pressed (1 left, 2 middle, 4 right button); the mouse positions are window pixels with y up. A locked camera and `pressed == 0` change
// nothing. set_em_position (mode 1) is incremental: it moves by the mouse delta since the previous call and keeps `drag.old_mouse_*`.
CameraPose em_rotation(const CameraPose& current, const CameraDrag& drag, unsigned pressed, int start_x, int start_y, int x, int y);
CameraPose em_orbit(const CameraPose& current, const CameraDrag& drag, unsigned pressed, int start_x, int start_y, int x, int y);
CameraPose em_position(const CameraPose& current, CameraDrag& drag, unsigned pressed, int x, int y);
CameraPose em_fovy(const CameraPose& current, const CameraDrag& drag, unsigned pressed, int start_x, int x);
// Vertex3D::get_rotations 004C4770: tilt (x rotation) and pan (y rotation) in degrees of a direction vector.
std::array<float, 2> get_rotations(const doc::Vec3& direction);
// Rendercamera::Update_Direction 0061E9B0 on a pose.
void update_direction(CameraPose& pose);

// ---- projection (Vertex3D::project 004C4D40 / unproject 004C5010, RENDERER_BASE UNPROJECT 006375E0) -----------------------------------
using Matrix4 = std::array<double, 16>;  // column major like OpenGL / Matrix::mat
Matrix4 multiply(const Matrix4& a, const Matrix4& b);
std::optional<Matrix4> invert(const Matrix4& m);
// gluUnProject(win_x, win_y, win_z, model, proj, viewport (0, 0, width, height)) of Vertex3D::unproject; nullopt when the matrix is singular (the vertex stays unchanged).
std::optional<doc::Vec3> unproject(const doc::Vec3& window, const Matrix4& model, const Matrix4& view_projection, int width, int height);
// CONTAINER::get_matrix of the row's container as the renderer builds it: the chain of translate(position), rotations, scale, translate(centre) from the root.
Matrix4 container_matrix(const std::vector<scene_edit::SceneEditor::ViewportContainer>& rows, std::size_t row);
// `<editor> UNPROJECT x y` (RENDERER_BASE::renderbase_command 006375E0): the point of the plane through camera position + 500 * view direction, perpendicular to the viewing
// direction, that the pixel (x, y) (window pixels, y down as the script sends them) shows. Answered as "%f %f %f". nullopt: " " for x == -1 or an unusable matrix.
std::optional<doc::Vec3> unproject_to_plane(const CameraPose& camera, const Matrix4& view_projection, int width, int height, int x, int y);

// ---- rotating a container with the middle button (Trackball 00672xxx / 00673xxx, SCENE_EDITOR::OnXButtonDown case 2 and OnMouseMove case 6) -----------------------------------------
// The constants lfData[4] and lfData[5] (sqrt 2 and sqrt 0.5 in the SGI trackball this is) are read from the engine's dongle at run time (BASEDATA_INITIALIZE 00697790) and are
// not in the binary: they are an assumption of this reconstruction, like the standard algorithm they belong to.
struct Trackball {
    int width = 0, height = 0;
    float old_x = 0, old_y = 0;      // old_mouse_x / _y
    doc::Vec3 win_coord;              // the container origin in window pixels at the press
    doc::Vec3 tvx, tvy, tvz;          // the view axes at the press (tvz points from the container's origin to the camera)
};
// Vertex3D::project 004C4D40: window position of `point` (window pixels, y up, depth 0..1); false when it is behind the camera (w <= 0), `out` is then the view space point.
bool project(const doc::Vec3& point, const Matrix4& view, const Matrix4& proj, int width, int height, doc::Vec3& out);
// Trackball::init 00673170. `view_matrix` is the container's matrix without the centre translation and with the inverse scaling (what OnXButtonDown builds).
Trackball trackball_init(int mouse_x, int mouse_y, const Matrix4& view_matrix, const Matrix4& view_projection, int width, int height, const doc::Vec3& camera_position);
// Trackball::get_rotation 00673EE0: the container's new rotation (x y z degrees) for the mouse at (mouse_x, mouse_y), from its current rotation; moves the old mouse position.
doc::Vec3 trackball_rotation(Trackball& ball, int mouse_x, int mouse_y, const Matrix4& view_matrix, const doc::Vec3& current_rotation);
// Matrix::get_rotation 00428880 (degrees).
doc::Vec3 matrix_rotation(const Matrix4& m);

// ---- the side views' camera (Viewingcamera, viz.exe 0067Cxxx - 0067Exxx) -----------------------------------------------------------------------------------
// An orthographic camera looking at the scene from one of six sides: `type` is `edit_type` (0 FRONT, 1 BACK, 2 LEFT, 3 RIGHT, 4 TOP, 5 BOTTOM). `x`, `y`, `z` is the offset of the
// view (pos), `top` the half height of the visible volume (500), near 1, far 20000 (Viewingcamera::Viewingcamera 0067E6E0).
struct ViewingCamera : ViewingState {
    ViewingCamera() = default;
    explicit ViewingCamera(const ViewingState& state) : ViewingState(state) {}
    void set_type(int t);                          // set_type 0067CE10
    void set_viewport_size(int w, int h);          // 006478F0
    void reset();                                  // reset 0067CDB0
    void move_viewport(int dx, int dy);            // move_viewport 0067D820 (mouse offset in window pixels, y up)
    void set_zoom_rectangle(float x1, float y1, float x2, float y2);  // 0067CC10
    void zoom_to_rectangle(int how);               // 0067CEB0 (1 zoom in to the rectangle, 2 zoom out so that the window fits into it)
    void zoom_to_value(int how);                   // 0067ECD0 (the key presses of Z and X)
    Matrix4 view_matrix() const;                   // recompute_matrices 0067DAB0
    Matrix4 projection_matrix() const;             // the orthographic matrix of recompute_matrices
    Matrix4 result_matrix() const;                 // projection * view
    std::array<double, 4> frustum() const { return {-static_cast<double>(aspect) * top, static_cast<double>(aspect) * top, -static_cast<double>(top), static_cast<double>(top)}; }
};

// What a side view draws before the scene (SCENE_EDITOR::do_redraw 00653B80): the grid (Viewingcamera::draw_grid 0067E7C0 with get_viewing_size 0067E390) and the zoom
// rectangle (draw_zoom_rectangle 0067D220). Both are lists of line segments in the local frame of `model`, which the caller loads as the modelview matrix.
struct GridLine {
    float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    int shade = 0;  // 0 GRID_MIDDLE_COLOR (the axes through the origin), 1 GRID_COLOR (every second line), 2 GRID_LIGHT_COLOR
};
struct SideGrid {
    Matrix4 model{};
    double min_grid_size = 0;  // scene units of ten window pixels (the grid is drawn when the spacing is larger than that and the value is below 100)
    std::vector<GridLine> lines;
};
SideGrid side_grid(const ViewingCamera& camera);
struct ZoomRectangle {
    Matrix4 model{};
    std::array<std::array<float, 2>, 4> vertices{};  // a GL_LINE_LOOP
};
// Nothing for an empty rectangle. Like draw_zoom_rectangle this sets `zooming` to 1 when there is a rectangle to draw.
std::optional<ZoomRectangle> zoom_rectangle(ViewingCamera& camera);

// ---- the interactor --------------------------------------------------------------------------------------------------------------
struct Event {
    enum class Kind { button_down, button_up, move, key_down, key_up } kind = Kind::move;
    int x = 0, y = 0;       // client pixels, y down (the window procedure flips it: OCS::WindowProc 006C3160 passes cy - y)
    unsigned flags = 0;     // MK_* of the message (button_down / button_up / move)
    unsigned keys = 0;      // key:: bits sampled with the event
    unsigned virtual_key = 0;  // key_down / key_up
    double time = 0;        // seconds, any origin (the 0.2 s drag delay of the move actions is measured with it)
};
struct View {  // what the editor shows, taken from the editor object at the time of the event
    int width = 0, height = 0;
    int camera = 1;            // render_camno[6] (1 based)
    int editor_type = 0;       // 0: a camera of the scene, 1: one of the six side views (not reconstructed)
    unsigned flags = 0;        // SCENE_EDITOR editor_state bits: 0x10 snap to grid, 0x8 silent pick
    int grid_size = 100;       // Viewingcamera::grid_size of the shown camera (snap to grid)
    ViewingCamera* viewing = nullptr;  // editor_type 1: the side view's camera, which the pan and zoom actions change
    std::string editor_location = "EDITOR*1";  // the editor's global location (the first word of the messages sent to the GUI)
};
struct Services {
    // Draws the picking pass of the editor's current view (Editor::draw_scene_for_picking) and returns it; nullptr when the view cannot be drawn.
    std::function<const pick::Buffer*()> pick_pass;
    // A message for the GUI (command_cb): the text after the leading "0 ".
    std::function<void(const std::string&)> gui;
    // The camera's projection * view of the editor's current view (RENDERER_BASE camera[6]->result_matrix); needed by the actions that start without a picking pass.
    std::function<std::optional<Matrix4>()> view_projection;
};
struct Outcome {
    bool redraw = false;       // Editor::set_object_changed(-1)
    bool changed = false;      // the document was edited
    bool handled = false;
};

// The container a picking hit stands for, in the terms of the document: its row of `viewport_containers()`.
class Interactor {
public:
    Interactor(scene_edit::SceneEditor& document, Services services);
    Outcome handle(const Event& event, const View& view);
    int action() const { return action_; }
    unsigned mouse_pressed() const { return mouse_pressed_; }
    // SCENE::edited_object as a container number (0 = none).
    std::uint32_t edited() const;
    void set_edited(std::uint32_t number);

private:
    Outcome button_down(const Event&, const View&);
    Outcome button_up(const Event&, const View&);
    Outcome mouse_move(const Event&, const View&);
    Outcome key_up(const Event&, const View&);
    bool perform_picking(const View&, int x, int y);
    void select(const View&, std::size_t row, float depth, int x, int y);
    void deselect(const View&);
    void remember_start(const std::string& object_location, const std::string& info);
    void remember_end();
    std::string scene_location() const;
    std::string container_location(std::uint32_t number) const;
    std::string camera_location(int camera) const;
    std::optional<std::size_t> row_of(std::uint32_t number) const;
    void move(const View&, int x, int y, bool depth_only);
    Matrix4 rotation_view_matrix(std::size_t row) const;
    scene_edit::SceneEditor& document_;
    Services services_;
    int action_ = 0;
    unsigned mouse_pressed_ = 0, key_pressed_ = 0, param_ = 0, state_ = 0;
    int pressed_x_ = 0, pressed_y_ = 0, saved_x_ = 0, saved_y_ = 0;
    double timer_start_ = 0, now_ = 0;
    // the container being dragged
    doc::Vec3 saved_pos_{}, picked_coord_{}, mouse_pos_{};
    viewport::Matrix4 view_projection_{};
    CameraDrag drag_;
    Trackball ball_;
    std::vector<scene_edit::SceneEditor::ViewportContainer> rows_;
};

}  // namespace videlicet::viewport
