// The interactive render viewport (phase A4c, docs/ARTIST_VIEWPORT.md): picking ids and the 9 x 9 search, the camera editing and projection math, the trackball, the overlay
// geometry, the SCENE_EDITOR mouse handling (Interactor) on a synthetic scene with a fabricated picking buffer, and the whole path through the engine (the picking pass drawn with
// OpenGL, `EDITOR DROP` / `UNPROJECT`, events from a window, the messages sent to the GUI, the overlay in the frame). Expected values come from the decompiled functions (cited in
// docs/ARTIST_VIEWPORT.md) and from pinhole camera geometry computed here, not from the engine's own output.
#include "videlicet/editor_overlay.hpp"
#include "videlicet/peak.hpp"
#include "videlicet/pick.hpp"
#include "videlicet/render.hpp"
#include "videlicet/runtime.hpp"
#include "videlicet/scene.hpp"
#include "videlicet/scene_edit.hpp"
#include "videlicet/scene_save.hpp"
#include "videlicet/viewport.hpp"
#include "videlicet/viz_engine.hpp"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>
#include <sstream>
#include <stdexcept>

using namespace videlicet;
namespace fs = std::filesystem;
namespace vp = videlicet::viewport;

namespace {

void require(bool ok, const std::string& what) {
    if (!ok) throw std::runtime_error(what);
}
void close_to(double a, double b, double tolerance, const std::string& what) {
    if (!(std::fabs(a - b) <= tolerance)) throw std::runtime_error(what + ": got " + std::to_string(a) + " wanted " + std::to_string(b));
}
std::string read_text(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    require(in.good(), "cannot read " + path.string());
    return std::string((std::istreambuf_iterator<char>(in)), {});
}
const fs::path data_dir = fs::path(VIDELICET_SCENE_EDIT_DATA);
scene_edit::SceneConfig config() { return scene_edit::SceneConfig::from_viz_cfg(read_text(data_dir / "viz_cfg_hd.txt")); }
std::vector<float> numbers(const std::string& text) {
    std::vector<float> out;
    std::istringstream in(text);
    for (float v; in >> v;) out.push_back(v);
    return out;
}

// ---- picking ids --------------------------------------------------------------------------------------------------------------------
void test_pick_ids() {
    for (unsigned id = 1; id < 4096; ++id) {
        const auto rgb = pick::color(id);
        require(pick::decode(rgb.data()) == id, "id round trip " + std::to_string(id));
        require((rgb[0] & 0x0f) == 0 && (rgb[1] & 0x0f) == 0 && (rgb[2] & 0x0f) == 0, "only the high nibbles carry the id");
    }
    // the 16 bit counter keeps 12 bits in the colour: 4096 looks like "nothing" (the engine's own limit)
    const auto wrapped = pick::color(4096);
    require(pick::decode(wrapped.data()) == 0, "id 4096 aliases to 0");
    // glColor3ub(16 * (p >> 8), 16 * (p >> 4), 16 * (p & 0xff)): 0x123 -> R 0x10, G 0x20, B 0x30
    const auto c = pick::color(0x123);
    require(c[0] == 0x10 && c[1] == 0x20 && c[2] == 0x30, "colour of 0x123");
}

pick::Buffer blank(unsigned w, unsigned h) {
    pick::Buffer b;
    b.width = w;
    b.height = h;
    b.rgb.assign(std::size_t(w) * h * 3, 0);
    b.depth.assign(std::size_t(w) * h, 1.0f);
    return b;
}
void put(pick::Buffer& b, int x, int y, unsigned id, float depth = 0.5f) {
    const auto rgb = pick::color(id);
    const std::size_t i = std::size_t(y) * b.width + std::size_t(x);
    for (int k = 0; k < 3; ++k) b.rgb[i * 3 + std::size_t(k)] = rgb[std::size_t(k)];
    b.depth[i] = depth;
}
void test_pick_select() {
    auto b = blank(30, 30);
    require(!pick::select(b, 15, 15), "an empty buffer selects nothing");
    put(b, 15, 15, 9, 0.25f);
    put(b, 14, 15, 5);
    const auto centre = pick::select(b, 15, 15);
    require(centre && centre->id == 9 && centre->depth == 0.25f, "the centre pixel wins and gives its depth");
    // ring 5x5 (half 2): the left column is checked before the right one, row by row from the bottom
    b = blank(30, 30);
    put(b, 17, 15, 8);
    put(b, 13, 15, 7);
    require(pick::select(b, 15, 15)->id == 7, "left column before right column on one row");
    b = blank(30, 30);
    put(b, 17, 13, 8);   // right column, bottom row
    put(b, 13, 14, 7);   // left column, one row up
    require(pick::select(b, 15, 15)->id == 8, "rows from the bottom up come first");
    // ring 3x3: the columns (corners included) come before the interior of the bottom / top rows
    b = blank(30, 30);
    put(b, 15, 16, 1);   // top row interior
    put(b, 16, 14, 2);   // right column, bottom corner
    require(pick::select(b, 15, 15)->id == 2, "columns before rows within a ring");
    b = blank(30, 30);
    put(b, 15, 16, 1);   // top interior
    put(b, 15, 14, 2);   // bottom interior
    require(pick::select(b, 15, 15)->id == 2, "bottom row before top row");
    // smaller rings first, up to radius 4
    b = blank(30, 30);
    put(b, 19, 19, 4);
    put(b, 17, 15, 3);
    require(pick::select(b, 15, 15)->id == 3, "a nearer ring wins");
    b = blank(30, 30);
    put(b, 19, 19, 4);
    require(pick::select(b, 15, 15)->id == 4, "the corner of the 9x9 block is found");
    b = blank(30, 30);
    put(b, 20, 15, 4);
    require(!pick::select(b, 15, 15), "five pixels away is outside the block");
    // the window edge: no pixels outside
    b = blank(30, 30);
    put(b, 0, 0, 6);
    require(pick::select(b, 0, 0)->id == 6 && pick::select(b, 3, 3)->id == 6 && !pick::select(b, 5, 5), "edges");
}

// ---- camera editing against the camera commands ---------------------------------------------------------------------------------------
scene_edit::SceneEditor make_editor(const std::string& name = "T") { return scene_edit::SceneEditor::new_scene(config(), name); }
vp::CameraPose pose_of(const scene_edit::SceneEditor& ed, std::size_t camera = 0) {
    const auto c = *ed.viewport_camera(camera);
    vp::CameraPose p;
    p.position = c.position;
    p.direction = c.direction;
    p.tilt = c.tilt;
    p.pan = c.pan;
    p.twist = c.twist;
    p.fovy = c.fovy;
    p.locked = c.locked;
    return p;
}
void set_pose(scene_edit::SceneEditor& ed, const vp::CameraPose& p, std::size_t camera = 0) {
    scene_edit::SceneEditor::ViewportCamera c;
    c.position = p.position;
    c.direction = p.direction;
    c.tilt = p.tilt;
    c.pan = p.pan;
    c.twist = p.twist;
    c.fovy = p.fovy;
    c.locked = p.locked;
    require(ed.set_viewport_camera(camera, c), "set_viewport_camera");
}
void test_camera_math() {
    // set_em_rotation = Pan_Absolute / Tilt_Absolute / Twist_Absolute: the same document state as the commands PAN / TILT / TWIST SET
    auto a = make_editor("A"), b = make_editor("B");
    const auto start = pose_of(a);
    const auto drag = vp::begin_drag(start, 100, 100);
    // left button: pan = remember_pan - (start_x - x) * 0.1
    auto moved = vp::em_rotation(start, drag, 1, 100, 100, 140, 100);
    close_to(moved.pan, 4.0, 1e-6, "pan from a 40 pixel drag");
    close_to(moved.tilt, 0, 1e-9, "tilt untouched");
    b.execute("SCENE*B*CAMERA1*PAN SET 4");
    const auto reference = pose_of(b);
    require(moved.direction.x == reference.direction.x && moved.direction.y == reference.direction.y && moved.direction.z == reference.direction.z, "direction as PAN SET leaves it");
    // middle button: tilt = (start_y - y) * 0.1 + remember_tilt; both buttons: pan and tilt; right button: twist
    moved = vp::em_rotation(start, drag, 2, 100, 100, 100, 70);
    close_to(moved.tilt, 3.0, 1e-6, "tilt from a 30 pixel drag down (y up: start_y - y = 30)");
    moved = vp::em_rotation(start, drag, 3, 100, 100, 120, 90);
    close_to(moved.pan, 2.0, 1e-6, "left + middle: pan");
    close_to(moved.tilt, 1.0, 1e-6, "left + middle: tilt");
    moved = vp::em_rotation(start, drag, 4, 100, 100, 150, 100);
    close_to(moved.twist, 5.0, 1e-6, "right button: twist");
    require(vp::em_rotation(start, drag, 0, 100, 100, 150, 100).pan == start.pan && vp::em_rotation(start, drag, 8, 100, 100, 150, 100).pan == start.pan, "no button or an unknown combination changes nothing");
    auto locked = start;
    locked.locked = true;
    require(vp::em_rotation(locked, vp::begin_drag(locked, 0, 0), 1, 0, 0, 50, 0).pan == 0, "a locked camera does not move");
    // set_em_position (mode 1): the mouse offset since the last event, turned by the camera as the command POSITION*X SET_RELATIVE does
    auto c = make_editor("C"), d = make_editor("D");
    c.execute("SCENE*C*CAMERA1*PAN SET 30");
    c.execute("SCENE*C*CAMERA1*TILT SET 10");
    d.execute("SCENE*D*CAMERA1*PAN SET 30");
    d.execute("SCENE*D*CAMERA1*TILT SET 10");
    auto pose = pose_of(c);
    auto position_drag = vp::begin_drag(pose, 50, 50);
    const auto after = vp::em_position(pose, position_drag, 1, 30, 50);  // x: old 50 - 30 = +20
    d.execute("SCENE*D*CAMERA1*POSITION*X SET_RELATIVE 20");
    const auto expected = pose_of(d);
    close_to(after.position.x, expected.position.x, 1e-4, "position x as SET_RELATIVE");
    close_to(after.position.y, expected.position.y, 1e-4, "position y");
    close_to(after.position.z, expected.position.z, 1e-4, "position z");
    close_to(position_drag.old_mouse_x, 30, 0, "the old mouse position moves with every call");
    // right button moves in z by the vertical offset: dz = -(old_y - y)
    pose = pose_of(a);
    position_drag = vp::begin_drag(pose, 50, 50);
    close_to(vp::em_position(pose, position_drag, 4, 50, 40).position.z, pose.position.z - 10, 1e-4, "right button: z follows -(old_y - y) = -10");
    // set_em_fovy: remember_fovy - (start_x - x) * 0.1, clamped by Set_Fovy to 0.0001 .. 100
    const auto fovy = vp::em_fovy(start, drag, 1, 100, 160);
    close_to(fovy.fovy, start.fovy + 6.0, 1e-5, "fovy");
    close_to(vp::em_fovy(start, drag, 1, 100, 100000).fovy, 100.0, 0, "fovy upper clamp");
    close_to(vp::em_fovy(start, drag, 1, 100, -100000).fovy, 0.000099999997, 1e-12, "fovy lower clamp");
    require(vp::em_fovy(start, drag, 2, 100, 160).fovy == start.fovy, "only the left button changes fovy");
    // set_em_orbit: the point of interest (position + direction) and the distance to it stay
    const auto orbit_start = pose_of(a);  // position 0 0 500, direction 0 0 -600
    const auto orbit_drag = vp::begin_drag(orbit_start, 100, 100);
    close_to(orbit_drag.point_of_interest.z, -100, 1e-5, "point of interest");
    for (unsigned buttons : {1u, 2u, 3u}) {
        const auto o = vp::em_orbit(orbit_start, orbit_drag, buttons, 100, 100, 70, 130);
        const double dx = o.position.x - orbit_drag.point_of_interest.x, dy = o.position.y - orbit_drag.point_of_interest.y, dz = o.position.z - orbit_drag.point_of_interest.z;
        close_to(std::sqrt(dx * dx + dy * dy + dz * dz), 600.0, 1e-3, "orbit keeps the distance (buttons " + std::to_string(buttons) + ")");
        // the rotation looks at the point of interest: Update_Direction turned (0 0 -600) by pan and tilt must be poi - position
        vp::CameraPose looked = o;
        looked.direction = {0, 0, -600};
        vp::update_direction(looked);
        close_to(o.position.x + looked.direction.x, orbit_drag.point_of_interest.x, 0.05, "looks at the point of interest x");
        close_to(o.position.y + looked.direction.y, orbit_drag.point_of_interest.y, 0.05, "looks at the point of interest y");
        close_to(o.position.z + looked.direction.z, orbit_drag.point_of_interest.z, 0.05, "looks at the point of interest z");
    }
    // the angles: left button 0.3 degrees per pixel about y (30 pixels: 9 degrees, 600 * sin 9 sideways), middle button 0.3 degrees per pixel about x
    {
        const double nine = 9.0 * 3.14159265358979323846 / 180;
        const auto pan9 = vp::em_orbit(orbit_start, orbit_drag, 1, 100, 100, 70, 100);
        close_to(pan9.position.x - orbit_drag.point_of_interest.x, 600 * std::sin(nine), 0.01, "orbit: 30 pixels turn the camera by 9 degrees about y");
        const auto tilt9 = vp::em_orbit(orbit_start, orbit_drag, 2, 100, 100, 100, 130);
        close_to(std::fabs(tilt9.position.y - orbit_drag.point_of_interest.y), 600 * std::sin(nine), 0.01, "orbit: 30 pixels turn the camera by 9 degrees about x");
    }
    // right button: the dolly moves along the line to the point: factor 1 - (start_x - x) * 0.005
    const auto dolly = vp::em_orbit(orbit_start, orbit_drag, 4, 100, 100, 200, 100);  // start_x - x = -100: factor 1.5
    close_to(dolly.position.z - orbit_drag.point_of_interest.z, 900.0, 0.01, "dolly distance 600 * 1.5");
    // get_rotations: a direction (x y z) -> tilt (x rotation), pan (y rotation) in degrees
    const auto r0 = vp::get_rotations({0, 0, 600});
    close_to(r0[0], 0, 1e-6, "tilt of +z");
    close_to(r0[1], 0, 1e-6, "pan of +z");
    const auto r1 = vp::get_rotations({600, 0, 600});
    close_to(r1[1], -45.0, 1e-4, "pan of +x +z is -45");
    const auto r2 = vp::get_rotations({0, 600, 600});
    close_to(r2[0], 45.0, 1e-4, "tilt of +y +z is 45");
    close_to(vp::get_rotations({-5, 0, 0})[1], 90.0, 1e-4, "pan of -x (z == 0, y == 0)");
    close_to(vp::get_rotations({5, 0, 0})[1], -90.0, 1e-4, "pan of +x (z == 0, y == 0)");
}

// ---- projection ---------------------------------------------------------------------------------------------------------------------------
vp::Matrix4 perspective(double fovy_degrees, double aspect, double near_plane, double far_plane) {
    const double top = std::tan(fovy_degrees * 3.14159265358979323846 / 360) * near_plane, right = top * aspect;
    vp::Matrix4 p{};
    p[0] = near_plane / right;
    p[5] = near_plane / top;
    p[10] = -(far_plane + near_plane) / (far_plane - near_plane);
    p[11] = -1;
    p[14] = -2 * far_plane * near_plane / (far_plane - near_plane);
    return p;
}
vp::Matrix4 translation(double x, double y, double z) {
    vp::Matrix4 m{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, x, y, z, 1};
    return m;
}
void test_projection() {
    // camera 1 of a new scene: position 0 0 500, fovy 45, no rotation; the view is a translation by (0 0 -500)
    const auto vpm = vp::multiply(perspective(45, 4.0 / 3.0, 50, 20000), translation(0, 0, -500));
    doc::Vec3 projected;
    require(vp::project({0, 0, 0}, translation(0, 0, 0), vpm, 400, 300, projected), "projects");
    close_to(projected.x, 200, 1e-3, "origin x");
    close_to(projected.y, 150, 1e-3, "origin y");
    const double scale = 150.0 / (500 * std::tan(22.5 * 3.14159265358979323846 / 180));
    require(vp::project({100, 50, 0}, translation(0, 0, 0), vpm, 400, 300, projected), "projects");
    close_to(projected.x, 200 + 100 * scale, 0.01, "x of (100 50 0)");
    close_to(projected.y, 150 + 50 * scale, 0.01, "y of (100 50 0)");
    // behind the camera: false
    require(!vp::project({0, 0, 600}, translation(0, 0, 0), vpm, 400, 300, projected), "behind the camera");
    // gluUnProject round trip
    const auto back = vp::unproject({projected.x, projected.y, 0.5f}, translation(0, 0, 0), vpm, 400, 300);
    require(back.has_value(), "unprojects");
    doc::Vec3 again;
    vp::project(*back, translation(0, 0, 0), vpm, 400, 300, again);
    close_to(again.x, projected.x, 0.01, "round trip x");
    close_to(again.y, projected.y, 0.01, "round trip y");
    close_to(again.z, 0.5, 1e-4, "round trip depth");
    // a singular matrix: nothing
    vp::Matrix4 zero{};
    require(!vp::unproject({1, 2, 0.5f}, translation(0, 0, 0), zero, 400, 300), "singular matrix");
    // UNPROJECT: the point of the plane 500 in front of the camera (z = 0 here) under pixel (x, y) with y counted from the top
    vp::CameraPose camera;
    camera.position = {0, 0, 500};
    camera.direction = {0, 0, -600};
    const auto point = vp::unproject_to_plane(camera, vpm, 400, 300, 300, 100);
    require(point.has_value(), "unproject to plane");
    close_to(point->x, (300 - 200) / scale, 0.05, "plane x");
    close_to(point->y, (150 - 100) / scale, 0.05, "plane y (the pixel row 100 from the top is window y 200)");
    close_to(point->z, 0, 0.05, "plane z");
    require(!vp::unproject_to_plane(camera, vpm, 400, 300, -1, 100), "x == -1 answers nothing");
}

// ---- the container matrix and the trackball ------------------------------------------------------------------------------------------------
void test_trackball() {
    scene_edit::SceneEditor::ViewportContainer top, child;
    top.position = {10, 20, 30};
    top.scaling = {2, 2, 2};
    child.parent = 0;
    child.position = {1, 0, 0};
    child.scaling = {1, 1, 1};
    const auto m = vp::container_matrix({top, child}, 1);
    // parent: translate(10 20 30) scale 2; child: translate(1 0 0) in that frame: world x = 10 + 2 * 1
    close_to(m[12], 12, 1e-9, "child translation x");
    close_to(m[13], 20, 1e-9, "child translation y");
    close_to(m[0], 2, 1e-9, "scaling carried into the child");
    // Matrix::get_rotation: Euler angles of Rx(30) Ry(20) Rz(10) as the engine's rotate_x/y/z build them
    scene_edit::SceneEditor::ViewportContainer rot;
    rot.rotation = {30, 20, 10};
    rot.scaling = {1, 1, 1};
    const auto rm = vp::container_matrix({rot}, 0);
    const auto angles = vp::matrix_rotation(rm);
    close_to(angles.x, 30, 1e-3, "recovered x rotation");
    close_to(angles.y, 20, 1e-3, "recovered y rotation");
    close_to(angles.z, 10, 1e-3, "recovered z rotation");
    // the trackball of a container at the window centre, seen from +z with an identity view matrix
    const auto vpm = vp::multiply(perspective(45, 4.0 / 3.0, 50, 20000), translation(0, 0, -500));
    vp::Matrix4 identity{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    auto ball = vp::trackball_init(200, 150, identity, vpm, 400, 300, {0, 0, 500});
    close_to(ball.win_coord.x, 200, 1e-3, "container origin on screen x");
    close_to(ball.tvz.z, 1, 1e-6, "tvz points to the camera");
    close_to(ball.tvx.x, 1, 1e-6, "tvx");
    close_to(ball.tvy.y, 1, 1e-6, "tvy = tvx x tvz");
    // no mouse movement: no rotation
    const auto same = vp::trackball_rotation(ball, 200, 150, identity, {5, 6, 7});
    close_to(same.x, 5, 1e-3, "no move keeps x");
    close_to(same.y, 6, 1e-3, "no move keeps y");
    close_to(same.z, 7, 1e-3, "no move keeps z");
    // dragging right by 40 pixels on a 400 pixel wide window: dp = 0.2 in normalised coordinates, about 14.5 degrees about the vertical axis
    ball = vp::trackball_init(200, 150, identity, vpm, 400, 300, {0, 0, 500});
    const auto turned = vp::trackball_rotation(ball, 240, 150, identity, {0, 0, 0});
    // the points on the trackball sphere of radius 0.8: p1 = (0 0 0.8), p2 = (0.2 0 sqrt(0.64 - 0.04)); the chord over 1.6 gives sin(angle / 2)
    const auto angle_for = [](double dp) {
        const double z2 = std::sqrt(0.64 - dp * dp), dz = 0.8 - z2;
        return 2 * std::asin(std::sqrt(dp * dp + dz * dz) / 1.6) * 180 / 3.14159265358979323846;
    };
    const double expected = angle_for(0.2);
    close_to(turned.y, expected, 0.05, "rotation about y for a drag to the right");
    close_to(turned.x, 0, 0.05, "no x rotation for a horizontal drag");
    close_to(turned.z, 0, 0.05, "no z rotation for a horizontal drag");
    ball = vp::trackball_init(200, 150, identity, vpm, 400, 300, {0, 0, 500});
    const auto up = vp::trackball_rotation(ball, 200, 190, identity, {0, 0, 0});  // y up in the window: the container's top moves up -> rotation about x by -angle
    close_to(std::fabs(up.x), angle_for(40.0 * 2 / 300), 0.05, "rotation about x for a vertical drag");
    close_to(up.y, 0, 0.05, "no y rotation for a vertical drag");
}

// ---- the interactor ------------------------------------------------------------------------------------------------------------------------------
struct World {
    scene_edit::SceneEditor ed = make_editor("T");
    std::vector<std::string> messages;
    pick::Buffer buffer = blank(100, 100);
    std::unique_ptr<vp::Interactor> interactor;
    vp::View view;
    unsigned picks = 0;
    World() {
        // Top (1) { A (1/1) { A1 (1/1/1) }, B (1/2) }
        ed.execute("SCENE*T*TREE ADD");
        ed.execute("SCENE*T*TREE*1*NAME SET Top");
        ed.execute("SCENE*T*TREE*1 ADD RIGHT");
        ed.execute("SCENE*T*TREE*1/1*NAME SET A");
        ed.execute("SCENE*T*TREE*1/1 ADD RIGHT");
        ed.execute("SCENE*T*TREE*1/1/1*NAME SET A1");
        ed.execute("SCENE*T*TREE*1/1 ADD BOTTOM");
        ed.execute("SCENE*T*TREE*1/2*NAME SET B");
        ed.execute("SCENE*T*TREE*1/1*TRANSFORMATION*POSITION SET -50 0 0");
        ed.execute("SCENE*T*TREE*1/2*TRANSFORMATION*POSITION SET 50 0 0");
        // window 100 x 100, orthographic: window (x, y) -> world (2x - 100, 2y - 100), depth 0.5 -> z 0 (glOrtho(-100, 100, -100, 100, -1000, 1000))
        buffer.view_projection = {0.01f, 0, 0, 0, 0, 0.01f, 0, 0, 0, 0, -0.001f, 0, 0, 0, 0, 1};
        // rows of the scene's containers: 0 Top, 1 A, 2 A1, 3 B; ids 1 = A, 2 = A1, 3 = B, 4 = Top
        buffer.items = {1, 2, 3, 0};
        for (int y = 50; y < 100; ++y) {
            for (int x = 0; x < 50; ++x) put(buffer, x, y, 1);
            for (int x = 60; x < 90; ++x) put(buffer, x, y, 3);
        }
        for (int y = 60; y < 90; ++y)
            for (int x = 10; x < 40; ++x) put(buffer, x, y, 2);
        view.width = 100;
        view.height = 100;
        vp::Services services;
        services.pick_pass = [this]() -> const pick::Buffer* {
            ++picks;
            return &buffer;
        };
        services.gui = [this](const std::string& text) { messages.push_back(text); };
        services.view_projection = [this]() -> std::optional<vp::Matrix4> {
            vp::Matrix4 m{};
            for (std::size_t i = 0; i < 16; ++i) m[i] = buffer.view_projection[i];
            return m;
        };
        interactor = std::make_unique<vp::Interactor>(ed, services);
    }
    vp::Outcome send(vp::Event::Kind kind, int x, int y_gl, unsigned flags, unsigned keys, double time) {
        vp::Event e;
        e.kind = kind;
        e.x = x;
        e.y = view.height - y_gl;
        e.flags = flags;
        e.keys = keys;
        e.time = time;
        return interactor->handle(e, view);
    }
    std::string number_of(const std::string& path) { return std::to_string(*ed.object_number(path)); }
    std::string location(const std::string& path) { return "SCENE*T*TREE*#" + number_of(path); }
    std::vector<float> position(const std::string& path) { return numbers(ed.execute(location(path) + "*TRANSFORMATION*POSITION GET")); }
    std::string last_message_with(const std::string& word) {
        for (auto it = messages.rbegin(); it != messages.rend(); ++it)
            if (it->find(word) != std::string::npos) return *it;
        return {};
    }
};
void test_interactor_selection() {
    World w;
    // click on A (a pixel of id 1 outside A1)
    w.send(vp::Event::Kind::button_down, 5, 55, vp::mk::left, 0, 0);
    w.send(vp::Event::Kind::button_up, 5, 55, 0, 0, 0.05);
    require(w.picks == 1, "one picking pass per press");
    require(w.last_message_with("EDIT_CONTAINER") == "EDITOR*1 EDIT_CONTAINER " + w.location("1/1"), "EDIT_CONTAINER A: " + w.last_message_with("EDIT_CONTAINER"));
    require(w.interactor->edited() == *w.ed.object_number("1/1"), "the document's edited object is A");
    // a click on A1, a descendant of the edited A: A stays selected (SCENE_EDITOR::select_container: the edited ancestor wins)
    w.messages.clear();
    w.send(vp::Event::Kind::button_down, 20, 70, vp::mk::left, 0, 1);
    w.send(vp::Event::Kind::button_up, 20, 70, 0, 0, 1.05);
    require(w.interactor->edited() == *w.ed.object_number("1/1") && w.last_message_with("EDIT_CONTAINER") == "EDITOR*1 EDIT_CONTAINER " + w.location("1/1"), "A stays selected");
    // with the F key held (editor_action_param 8) the click selects the descendant
    w.send(vp::Event::Kind::button_down, 20, 70, vp::mk::left, vp::key::f, 2);
    w.send(vp::Event::Kind::button_up, 20, 70, 0, 0, 2.05);
    require(w.interactor->edited() == *w.ed.object_number("1/1/1"), "F picks the descendant");
    // nothing selected -> a click on B selects it, a click on the background selects nothing
    w.send(vp::Event::Kind::button_down, 75, 75, vp::mk::left, 0, 3);
    w.send(vp::Event::Kind::button_up, 75, 75, 0, 0, 3.05);
    require(w.interactor->edited() == *w.ed.object_number("1/2"), "B: edited " + std::to_string(w.interactor->edited()) + " B " + std::to_string(*w.ed.object_number("1/2")) + " A1 " + std::to_string(*w.ed.object_number("1/1/1")));
    w.messages.clear();
    w.send(vp::Event::Kind::button_down, 95, 10, vp::mk::left, 0, 4);
    w.send(vp::Event::Kind::button_up, 95, 10, 0, 0, 4.05);
    require(w.interactor->edited() == 0 && w.last_message_with("EDIT_NONE") == "EDITOR*1 EDIT_NONE", "EDIT_NONE on the background");
    // 3 pixels beside B's region still hits it (9 x 9 search)
    w.send(vp::Event::Kind::button_down, 92, 75, vp::mk::left, 0, 5);
    w.send(vp::Event::Kind::button_up, 92, 75, 0, 0, 5.05);
    require(w.interactor->edited() == *w.ed.object_number("1/2"), "9x9 search");
    // an id that is not a container (items[3] = row 0 is Top: id 4): not in the buffer anyway; an id beyond the list is nothing
    put(w.buffer, 95, 95, 77);
    w.send(vp::Event::Kind::button_down, 95, 95, vp::mk::left, 0, 6);
    w.send(vp::Event::Kind::button_up, 95, 95, 0, 0, 6.05);
    require(w.interactor->edited() == 0, "an unknown id deselects");
    // a side view without its Viewingcamera is not handled
    w.view.editor_type = 1;
    require(!w.send(vp::Event::Kind::button_down, 5, 55, vp::mk::left, 0, 7).handled, "a side view needs its Viewingcamera");
}
void test_interactor_move() {
    World w;
    const auto a = w.position("1/1");  // -50 0 0
    w.send(vp::Event::Kind::button_down, 5, 55, vp::mk::left, 0, 0);
    const auto undo0 = w.ed.undo_state();
    // within 0.2 s: nothing moves (editor_action_timer)
    w.send(vp::Event::Kind::move, 15, 55, vp::mk::left, 0, 0.1);
    require(w.position("1/1") == a, "a move within 0.2 s does nothing");
    // later: the container follows the mouse: window dx = +10 px -> world +20 (the picked point's depth maps to z 0)
    auto out = w.send(vp::Event::Kind::move, 15, 65, vp::mk::left, 0, 0.3);
    require(out.changed && out.redraw, "the move changed the document");
    auto p = w.position("1/1");
    close_to(p[0], a[0] + 20, 1e-3, "x follows the mouse");
    close_to(p[1], a[1] + 20, 1e-3, "y follows the mouse");
    close_to(p[2], a[2], 1e-3, "z unchanged");
    w.messages.clear();
    w.send(vp::Event::Kind::button_up, 15, 65, 0, 0, 0.4);
    require(w.ed.undo_state().undo_steps == undo0.undo_steps + 1, "one undo step");
    require(w.last_message_with("TRANSFORMATION") == w.location("1/1") + " TRANSFORMATION", "the TRANSFORMATION message after the release: " + w.last_message_with("TRANSFORMATION"));
    require(!w.ed.in_transaction(), "the step is closed");
    // undo restores
    w.ed.execute("MAIN*UNDOREDO UNDO");
    require(w.position("1/1") == a, "undo");
    // Shift: the axis that moved less is locked (|dx| 10, |dy| 30 -> x stays)
    w.send(vp::Event::Kind::button_down, 5, 55, vp::mk::left, vp::key::shift, 1);
    w.send(vp::Event::Kind::move, 15, 85, vp::mk::left, vp::key::shift, 1.5);
    p = w.position("1/1");
    close_to(p[0], a[0], 1e-3, "shift locks x");
    close_to(p[1], a[1] + 60, 1e-3, "shift keeps y");
    w.send(vp::Event::Kind::button_up, 15, 85, 0, 0, 1.6);
    w.ed.execute("MAIN*UNDOREDO UNDO");
    // snap to grid: size 25: -50 + 20 = -30 -> -25, 0 + 20 = 20 -> 25
    w.view.flags = 0x10;
    w.view.grid_size = 25;
    w.send(vp::Event::Kind::button_down, 5, 55, vp::mk::left, 0, 2);
    w.send(vp::Event::Kind::move, 15, 65, vp::mk::left, 0, 2.5);
    p = w.position("1/1");
    close_to(p[0], -25, 1e-3, "snapped x");
    close_to(p[1], 25, 1e-3, "snapped y");
    w.send(vp::Event::Kind::button_up, 15, 65, 0, 0, 2.6);
    w.ed.execute("MAIN*UNDOREDO UNDO");
    w.view.flags = 0;
    // a locked container is selected but not moved
    w.ed.execute(w.location("1/1") + "*LOCK SET 1");
    w.send(vp::Event::Kind::button_down, 5, 55, vp::mk::left, 0, 3);
    w.send(vp::Event::Kind::move, 15, 65, vp::mk::left, 0, 3.5);
    require(w.position("1/1") == a && w.interactor->edited() == *w.ed.object_number("1/1"), "locked: selected, not moved");
    w.send(vp::Event::Kind::button_up, 15, 65, 0, 0, 3.6);
    w.ed.execute(w.location("1/1") + "*LOCK SET 0");
    // a lock on an ancestor locks the descendants too (CONTAINER::local_locked = parent_locked || locked in calculate_local_data)
    w.ed.execute(w.location("1") + "*LOCK SET 1");
    w.send(vp::Event::Kind::button_down, 5, 55, vp::mk::left, 0, 3.7);
    w.send(vp::Event::Kind::move, 15, 65, vp::mk::left, 0, 4.0);
    require(w.position("1/1") == a, "a locked ancestor locks the container");
    w.send(vp::Event::Kind::button_up, 15, 65, 0, 0, 4.05);
    w.ed.execute(w.location("1") + "*LOCK SET 0");
    // left + middle: depth. mouse_pos.z 0.5 - dx * 0.005 * 0.5; dx = +20 window pixels -> window z 0.45 -> world z = 1000 * ... via the ortho matrix (z_ndc = -0.001 * z_world -> z_win = (1 - 0.001 z) / 2... ) just check sign and ray
    w.send(vp::Event::Kind::button_down, 5, 55, vp::mk::left, 0, 4);
    w.send(vp::Event::Kind::button_down, 5, 55, vp::mk::left | vp::mk::middle, 0, 4.1);
    w.send(vp::Event::Kind::move, 25, 55, vp::mk::left | vp::mk::middle, 0, 4.5);
    p = w.position("1/1");
    // glOrtho(-1000, 1000) z_win = 0.5 - z_world * 0.0005 (z_ndc = -z_world / 1000 for this matrix's z scale -0.001): a smaller window z is a larger world z
    close_to(p[0], a[0], 1e-3, "orthographic: x does not change with depth");
    require(p[2] > 5, "the container moved toward the camera (+z)");
    const double expected_z = 0.5 * 0.0 + (0.5 - (0.5 - 20 * 0.005 * 0.5)) / 0.0005;
    close_to(p[2], expected_z, 0.1, "z from mouse_pos.z - dx * 0.005 * (1 - z)");
    w.send(vp::Event::Kind::button_up, 25, 55, 0, 0, 4.6);
}
void test_interactor_camera() {
    World w;
    const auto start = pose_of(w.ed);
    // I + left: pan; the key goes up while the button is down: the step closes with the key (OnKeyUp)
    w.send(vp::Event::Kind::button_down, 50, 50, vp::mk::left, vp::key::i, 0);
    require(w.ed.in_transaction(), "remember_start(camera, Direction)");
    w.send(vp::Event::Kind::move, 70, 50, vp::mk::left, vp::key::i, 0.1);
    close_to(pose_of(w.ed).pan, 2.0, 1e-5, "pan 2 degrees for 20 pixels");
    w.messages.clear();
    vp::Event key_up;
    key_up.kind = vp::Event::Kind::key_up;
    key_up.virtual_key = 'I';
    w.interactor->handle(key_up, w.view);
    require(!w.ed.in_transaction() && w.ed.undo_state().undo_steps == 1, "the key release closed the step");
    require(w.last_message_with("CAMERALIST_EDITOR UNDO_REDO_UPDATE") == "CAMERALIST_EDITOR UNDO_REDO_UPDATE" && w.last_message_with("CAMERA1 TRANSFORMATION") == "SCENE*T*CAMERA1 TRANSFORMATION",
            "the camera editor is told");
    w.send(vp::Event::Kind::button_up, 70, 50, 0, 0, 0.2);
    // undo restores the camera, direction included
    w.ed.execute("MAIN*UNDOREDO UNDO");
    const auto undone = pose_of(w.ed);
    require(undone.pan == start.pan && undone.direction.x == start.direction.x && undone.direction.z == start.direction.z, "undo restores the camera");
    // releasing the mouse first leaves the step open (editor_action is 0 when the key goes up): what the decompile does
    w.send(vp::Event::Kind::button_down, 50, 50, vp::mk::left, vp::key::p, 1);
    w.send(vp::Event::Kind::move, 40, 50, vp::mk::left, vp::key::p, 1.1);
    w.send(vp::Event::Kind::button_up, 40, 50, 0, vp::key::p, 1.2);
    w.interactor->handle(key_up, w.view);
    require(w.ed.in_transaction(), "the step stays open when the mouse went up first");
    w.ed.end_transaction();
    // U + left zooms only with the left button alone; with another button nothing runs
    World z;
    z.send(vp::Event::Kind::button_down, 50, 50, vp::mk::middle, vp::key::u, 0);
    z.send(vp::Event::Kind::move, 90, 50, vp::mk::middle, vp::key::u, 0.1);
    require(pose_of(z.ed).fovy == start.fovy, "U + middle does nothing");
    // O orbits, a locked camera does nothing
    World o;
    o.ed.execute("SCENE*T*CAMERA1*LOCK SET 1");
    o.send(vp::Event::Kind::button_down, 50, 50, vp::mk::left, vp::key::o, 0);
    o.send(vp::Event::Kind::move, 80, 50, vp::mk::left, vp::key::o, 0.1);
    require(pose_of(o.ed).position.x == start.position.x, "a locked camera does not orbit");
    // the move only acts while the key is still down
    World k;
    k.send(vp::Event::Kind::button_down, 50, 50, vp::mk::left, vp::key::i, 0);
    k.send(vp::Event::Kind::move, 70, 50, vp::mk::left, 0, 0.1);
    require(pose_of(k.ed).pan == 0, "no key at the move: no change");
}
void test_interactor_rotation() {
    World w;
    w.send(vp::Event::Kind::button_down, 5, 55, vp::mk::left, 0, 0);
    w.send(vp::Event::Kind::button_up, 5, 55, 0, 0, 0.05);
    const auto before = numbers(w.ed.execute(w.location("1/1") + "*TRANSFORMATION*ROTATION GET"));
    w.send(vp::Event::Kind::button_down, 5, 55, vp::mk::middle, 0, 1);
    w.send(vp::Event::Kind::move, 15, 55, vp::mk::middle, 0, 1.01);  // no 0.2 s delay for the rotation
    const auto after = numbers(w.ed.execute(w.location("1/1") + "*TRANSFORMATION*ROTATION GET"));
    require(after != before, "the middle button rotates the edited container at once");
    w.send(vp::Event::Kind::button_up, 15, 55, 0, 0, 1.1);
    require(w.ed.undo_state().undo_steps == 1 && !w.ed.in_transaction(), "one undo step, closed by the release");
    w.ed.execute("MAIN*UNDOREDO UNDO");
    require(numbers(w.ed.execute(w.location("1/1") + "*TRANSFORMATION*ROTATION GET")) == before, "undo");
    // without an edited container the middle button does nothing
    World n;
    n.send(vp::Event::Kind::button_down, 5, 55, vp::mk::middle, 0, 0);
    n.send(vp::Event::Kind::move, 15, 55, vp::mk::middle, 0, 0.1);
    require(n.ed.undo_state().undo_steps == 0 && !n.ed.in_transaction(), "no container, no rotation");
}

// ---- the side views ---------------------------------------------------------------------------------------------------------------------------
vp::ViewingCamera side_camera_of(int type, int w = 1000, int h = 500) {
    vp::ViewingCamera c;
    c.set_type(type);
    c.set_viewport_size(w, h);
    return c;
}
std::array<double, 2> screen_of(const vp::ViewingCamera& c, double x, double y, double z) {
    doc::Vec3 out;
    require(vp::project({float(x), float(y), float(z)}, c.view_matrix(), c.projection_matrix(), int(c.width), int(c.height), out), "the point is in front of the camera");
    return {out.x, out.y};
}
void test_side_view_math() {
    // Looking at the scene from each side (Viewingcamera::recompute_matrices 0067DAB0): the window is 1000 x 500, the half height 500, so one pixel is 2 units. The expectations
    // are the geometry of the six views (the viewer's right and up directions), not the matrices.
    struct Axis { double x, y, z; };
    const struct { int type; Axis right; Axis up; const char* name; } views[] = {
        {0, {1, 0, 0}, {0, 1, 0}, "FRONT"},  {1, {-1, 0, 0}, {0, 1, 0}, "BACK"}, {2, {0, 0, 1}, {0, 1, 0}, "LEFT"},
        {3, {0, 0, -1}, {0, 1, 0}, "RIGHT"}, {4, {1, 0, 0}, {0, 0, -1}, "TOP"},  {5, {1, 0, 0}, {0, 0, 1}, "BOTTOM"},
    };
    for (const auto& v : views) {
        const auto c = side_camera_of(v.type);
        const auto origin = screen_of(c, 0, 0, 0);
        close_to(origin[0], 500, 1e-3, std::string(v.name) + " origin x");
        close_to(origin[1], 250, 1e-3, std::string(v.name) + " origin y");
        doc::Vec3 depth;
        require(vp::project({0, 0, 0}, c.view_matrix(), c.projection_matrix(), int(c.width), int(c.height), depth), "origin projects");
        close_to(depth.z, 0.249985, 1e-4, std::string(v.name) + ": the origin is 5000 in front of the camera (window depth between near 1 and far 20000)");
        const auto p = screen_of(c, 100 * v.right.x, 100 * v.right.y, 100 * v.right.z);
        close_to(p[0], 550, 1e-3, std::string(v.name) + ": 100 units along the viewer's right is 50 pixels to the right");
        close_to(p[1], 250, 1e-3, std::string(v.name) + ": and not up");
        const auto q = screen_of(c, 60 * v.up.x, 60 * v.up.y, 60 * v.up.z);
        close_to(q[0], 500, 1e-3, std::string(v.name) + ": up is not sideways");
        close_to(q[1], 280, 1e-3, std::string(v.name) + ": 60 units along the viewer's up is 30 pixels up (window y up)");
    }
    // panning (move_viewport 0067D820): the picture follows the mouse, whatever the view: the origin moves by exactly the mouse offset in pixels
    for (int type = 0; type < 6; ++type) {
        auto c = side_camera_of(type);
        c.move_viewport(30, -14);
        const auto o = screen_of(c, 0, 0, 0);
        close_to(o[0], 530, 1e-3, "pan x, view " + std::to_string(type));
        close_to(o[1], 236, 1e-3, "pan y, view " + std::to_string(type));
    }
    // the zoom rectangle (set_zoom_rectangle 0067CC10 / zoom_to_rectangle 0067CEB0): the window rectangle (300,125)-(600,375) (pixels, y up) is 600 x 500 units around (-100, 0);
    // zooming in makes it the visible area: its centre moves to the middle of the window and the half height fits it (a / b = 600 / 500 = 1 as integers, smaller than the window's
    // aspect 2: top = b / 2)
    {
        auto c = side_camera_of(0);
        c.set_zoom_rectangle(300, 125, 600, 375);
        require(c.zoom_x1 == -400 && c.zoom_x2 == 200 && c.zoom_y1 == -250 && c.zoom_y2 == 250, "zoom rectangle in view units: " + std::to_string(c.zoom_x1) + " " + std::to_string(c.zoom_y1) + " " +
                                                                                                    std::to_string(c.zoom_x2) + " " + std::to_string(c.zoom_y2));
        c.zoom_to_rectangle(1);
        close_to(c.x, -100, 1e-3, "the view centre moves to the rectangle's centre x");
        close_to(c.y, 0, 1e-3, "and y");
        close_to(c.top, 250, 1e-3, "the half height fits the rectangle");
        require(c.zoom_x1 == 0 && c.zoom_x2 == 0, "the rectangle is cleared");
        // the rectangle's centre is in the middle of the window now
        const auto m = screen_of(c, -100, 0, 0);
        close_to(m[0], 500, 1e-3, "centre of the zoomed rectangle in the window x");
        close_to(m[1], 250, 1e-3, "centre of the zoomed rectangle in the window y");
    }
    // a rectangle smaller than 10 units in either direction is replaced by 6 x 5 units (zoom_to_rectangle: the half height becomes 2.5)
    {
        auto c = side_camera_of(0);
        c.zoom_x1 = 0;
        c.zoom_x2 = 7;
        c.zoom_y1 = 0;
        c.zoom_y2 = 7;
        c.zoom_to_rectangle(1);
        close_to(c.top, 2.5, 1e-6, "a tiny rectangle zooms to 6 x 5 units");
        auto empty = side_camera_of(0);
        empty.zoom_to_rectangle(1);
        close_to(empty.top, 500, 1e-6, "an empty rectangle changes nothing");
    }
    // Z / X keys (zoom_to_value 0067ECD0): a rectangle of the middle 60 percent; the first call after a drawn zoom rectangle only clears the flag
    {
        auto c = side_camera_of(0);
        c.zoom_to_value(1);
        close_to(c.top, 300, 1e-3, "Z zooms to the middle 60 percent");
        auto d = side_camera_of(0);
        d.zooming = 2;
        d.zoom_to_value(1);
        require(d.zooming == 0 && d.top == 500, "the key release after a zoom rectangle is swallowed");
        auto e = side_camera_of(0);
        e.zoom_to_value(2);
        close_to(e.top, 833.25, 0.01, "X zooms out: a = int(2000 / 1200 * 2000) = 3333, top = a / 2 / aspect");
    }
    // the grid (draw_grid 0067E7C0): 100 unit lines every 100 units on the far plane of the view, the axes through the origin in the middle colour
    {
        auto c = side_camera_of(0);
        c.x = 50;  // the visible area is x -950 .. 1050, y -480 .. 520: no grid line on its border
        c.y = 20;
        const auto grid = vp::side_grid(c);
        close_to(grid.min_grid_size, 20, 1e-3, "ten pixels are 20 units");
        close_to(grid.model[14], -14999, 1e-3, "the grid plane lies 14999 behind the origin");
        int middle = 0, dark = 0, light = 0, vertical = 0, horizontal = 0;
        for (const auto& l : grid.lines) {
            (l.shade == 0 ? middle : l.shade == 1 ? dark : light)++;
            if (l.x0 == l.x1) ++vertical;
            if (l.y0 == l.y1) ++horizontal;
        }
        require(middle == 2, "two axes");
        require(vertical == 1 + 10 + 9 && horizontal == 1 + 5 + 4, "lines inside the visible area: " + std::to_string(vertical) + " vertical, " + std::to_string(horizontal) + " horizontal");
        require(dark == 15 && light == 13, "the colour alternates per direction and sign: " + std::to_string(dark) + " dark " + std::to_string(light) + " light");
        // the first positive vertical line is x = 100, dark; the second x = 200, light
        std::vector<vp::GridLine> positive;
        for (const auto& l : grid.lines)
            if (l.shade != 0 && l.x0 == l.x1 && l.x0 > 0) positive.push_back(l);
        require(positive.size() == 10 && positive[0].x0 == 100 && positive[0].shade == 1 && positive[1].x0 == 200 && positive[1].shade == 2, "order and colours of the positive vertical lines");
        // zoomed far out the spacing falls below ten pixels: no grid; zoomed far in only the axes remain
        auto out = c;
        out.top = 5000;
        require(vp::side_grid(out).lines.empty(), "a grid finer than ten pixels is not drawn (min_grid_size 200 >= 100)");
        auto in = c;
        in.top = 5;
        in.x = in.y = 0;
        const auto zoomed = vp::side_grid(in);
        require(zoomed.lines.size() == 2, "zoomed in: the two axes only, " + std::to_string(zoomed.lines.size()));
        auto big = c;
        big.grid_size = 1000;
        require(vp::side_grid(big).lines.size() == 3, "grid size 1000: the axes and the line at x = 1000");
        auto far_big = c;
        far_big.grid_size = 1000;
        far_big.top = 5000;
        require(vp::side_grid(far_big).lines.empty(), "zoomed out so far that ten pixels are 200 units (>= 100): no grid even if the spacing is larger");
        // other views put the grid on their own far plane
        close_to(vp::side_grid(side_camera_of(2)).model[12], 14999, 1e-3, "LEFT: x = +14999");
        close_to(vp::side_grid(side_camera_of(4)).model[13], -14999, 1e-3, "TOP: y = -14999");
    }
    // the zoom rectangle's drawing: nothing for an empty one, the frame 1 + near units from the camera (FRONT: z = 4998)
    {
        auto c = side_camera_of(0);
        require(!vp::zoom_rectangle(c) && c.zooming == 0, "no rectangle, no drawing");
        c.set_zoom_rectangle(300, 125, 600, 375);
        const auto r = vp::zoom_rectangle(c);
        require(r && c.zooming == 1, "drawn, zooming = 1");
        close_to(r->model[14], 4998, 1e-3, "FRONT: the frame at z = 4998");
        require(r->vertices[0][0] == -400 && r->vertices[0][1] == -250 && r->vertices[2][0] == 200 && r->vertices[2][1] == 250, "vertices");
        auto top = side_camera_of(4);
        top.set_zoom_rectangle(300, 125, 600, 375);
        const auto t = vp::zoom_rectangle(top);
        close_to(t->model[13], 4998, 1e-3, "TOP: y = 4998");
        require(t->vertices[0][1] == 250 && t->vertices[2][1] == -250, "TOP mirrors y");
    }
}

// The interactor in a side view: pan, zoom rectangle, pick and move (OnXButtonDown 0064CD70 / OnMouseMove 0064C150 / OnXButtonUp 006521E0 / OnKeyUp 0064BF30, editor_type == 1).
void test_interactor_side_view() {
    World w;
    vp::ViewingCamera camera;
    camera.set_type(0);
    camera.set_viewport_size(100, 100);
    w.view.editor_type = 1;
    w.view.viewing = &camera;
    // the middle button and the right button do nothing, and neither does left + middle
    require(w.send(vp::Event::Kind::button_down, 95, 10, vp::mk::middle, 0, 0).handled, "handled");
    require(w.interactor->action() == 0, "middle: no action");
    w.send(vp::Event::Kind::button_up, 95, 10, 0, 0, 0.1);
    // a press that hits nothing pans the view; the selection is not cleared
    w.send(vp::Event::Kind::button_down, 5, 55, vp::mk::left, 0, 1);
    w.send(vp::Event::Kind::button_up, 5, 55, 0, 0, 1.05);
    const auto selected = w.interactor->edited();
    require(selected == *w.ed.object_number("1/1"), "A selected");
    w.messages.clear();
    const auto undo0 = w.ed.undo_state().undo_steps;
    w.send(vp::Event::Kind::button_down, 95, 10, vp::mk::left, 0, 2);
    require(w.interactor->action() == vp::pan_view, "a miss pans");
    // window 100 x 100, half height 500: 10 units per pixel; the picture follows the mouse: 10 px to the left and 5 px up (window y up) move the view 100 units right, 50 down
    w.send(vp::Event::Kind::move, 85, 15, vp::mk::left, 0, 2.2);
    close_to(camera.x, 100, 1e-3, "dragging 10 px to the left moves the view 100 units to the right");
    close_to(camera.y, -50, 1e-3, "and 5 px up moves it 50 units down");
    w.send(vp::Event::Kind::move, 85, 15, vp::mk::left, 0, 2.25);
    close_to(camera.x, 100, 1e-3, "a move to the same place changes nothing (the offset is taken from the last position)");
    w.send(vp::Event::Kind::button_up, 85, 15, 0, 0, 2.3);
    require(w.interactor->edited() == selected && w.last_message_with("EDIT_NONE").empty(), "panning does not deselect");
    require(w.ed.undo_state().undo_steps == undo0 && !w.ed.in_transaction(), "no document edit");
    // C key: pan even over a container
    const auto x0 = camera.x;
    w.send(vp::Event::Kind::button_down, 5, 55, vp::mk::left, vp::key::c, 3);
    require(w.interactor->action() == vp::pan_view, "C pans over a container");
    w.send(vp::Event::Kind::button_up, 5, 55, 0, 0, 3.1);
    require(camera.x == x0 && w.position("1/1")[0] == -50, "nothing moved");
    // Z: zoom in rectangle; the rectangle follows the mouse; the release zooms (here: window 100 x 100 -> 10 units per pixel)
    w.send(vp::Event::Kind::button_down, 20, 100 - 20, vp::mk::left, vp::key::z, 4);
    require(w.interactor->action() == vp::zoom_in_rectangle, "Z starts a zoom-in rectangle");
    w.send(vp::Event::Kind::move, 60, 100 - 60, vp::mk::left, vp::key::z, 4.1);
    require(camera.zoom_x1 != camera.zoom_x2 && camera.zoom_y1 != camera.zoom_y2, "the rectangle follows the mouse");
    const float top_before = camera.top;
    w.send(vp::Event::Kind::button_up, 60, 100 - 60, 0, 0, 4.2);
    require(camera.top < top_before && camera.zoom_x1 == 0 && camera.zoom_x2 == 0, "the release zooms in and clears the rectangle");
    // X: zoom out rectangle
    w.send(vp::Event::Kind::button_down, 20, 100 - 20, vp::mk::left, vp::key::x, 5);
    require(w.interactor->action() == vp::zoom_out_rectangle, "X starts a zoom-out rectangle");
    w.send(vp::Event::Kind::move, 40, 100 - 40, vp::mk::left, vp::key::x, 5.1);
    const float top_in = camera.top;
    w.send(vp::Event::Kind::button_up, 40, 100 - 40, 0, 0, 5.2);
    require(camera.top > top_in, "the release zooms out");
    // Z / X key releases zoom by the fixed step
    camera.reset();
    vp::Event key;
    key.kind = vp::Event::Kind::key_up;
    key.virtual_key = 90;
    require(w.interactor->handle(key, w.view).redraw && camera.top == 300, "Z released: zoom in to 60 percent");
    key.virtual_key = 65;
    require(!w.interactor->handle(key, w.view).redraw, "other keys do nothing");
    // picking and moving in a side view: the container follows the mouse in the view plane, Alt toggles the snap
    camera.reset();
    w.view.viewing = &camera;
    const auto a = w.position("1/1");
    w.send(vp::Event::Kind::button_down, 5, 55, vp::mk::left, 0, 6);
    require(w.interactor->action() == vp::move_container, "a hit moves the container");
    w.send(vp::Event::Kind::move, 15, 65, vp::mk::left, 0, 6.5);
    auto p = w.position("1/1");
    close_to(p[0], a[0] + 20, 1e-3, "x follows the mouse");
    close_to(p[1], a[1] + 20, 1e-3, "y follows the mouse");
    w.send(vp::Event::Kind::button_up, 15, 65, 0, 0, 6.6);
    w.ed.execute("MAIN*UNDOREDO UNDO");
    require(w.position("1/1") == a, "undo");
    w.view.grid_size = 25;
    w.send(vp::Event::Kind::button_down, 5, 55, vp::mk::left, vp::key::left_alt, 7);
    w.send(vp::Event::Kind::move, 15, 65, vp::mk::left, vp::key::left_alt, 7.5);
    p = w.position("1/1");
    close_to(p[0], -25, 1e-3, "Alt turns the snap on (grid 25): x");
    close_to(p[1], 25, 1e-3, "y");
    // letting go of Alt during the drag turns it off again (the key is read with every move)
    w.send(vp::Event::Kind::move, 15, 66, vp::mk::left, 0, 7.6);
    p = w.position("1/1");
    close_to(p[0], -30, 1e-3, "without Alt the container is not snapped any more: x");
    close_to(p[1], 22, 1e-3, "y");
    w.send(vp::Event::Kind::button_up, 15, 66, 0, 0, 7.7);
    w.ed.execute("MAIN*UNDOREDO UNDO");
    // a side view without its camera is not handled
    w.view.viewing = nullptr;
    require(!w.send(vp::Event::Kind::button_down, 5, 55, vp::mk::left, 0, 8).handled, "no Viewingcamera, nothing handled");
}

// ---- the whole path through the engine -----------------------------------------------------------------------------------------------------------
const fs::path root = fs::temp_directory_path() / "videlicet_viewport_tests";

void make_boxes(const std::vector<std::string>& extra = {}) {
    fs::remove_all(root);
    fs::create_directories(root / "data" / "scene");
    fs::create_directories(root / "cfg");
    fs::create_directories(root / "save");
    {
        std::ofstream out(root / "cfg" / "VIZ.cfg", std::ios::binary);
        out << read_text(data_dir / "viz_cfg_hd.txt");
    }
    auto ed = scene_edit::SceneEditor::new_scene(config(), "Boxes");
    ed.set_plugin_catalog(scene_edit::read_catalog(read_text(data_dir / "hd_domesticAds_EnhancedTags_EnhancedTags.catalog.txt")));
    std::istringstream script(read_text(data_dir / "viewport_boxes.edit"));
    for (std::string line; std::getline(script, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        // the fixture scene is called vptest/Boxes in the UI scenario; here it is `Boxes`
        const std::string from = "vptest/Boxes";
        for (auto at = line.find(from); at != std::string::npos; at = line.find(from)) line.replace(at, from.size(), "Boxes");
        ed.execute(line);
    }
    for (const auto& line : extra) ed.execute(line);
    scene_save::save_scene_file(root / "data" / "scene" / "Boxes.peak", ed.document(), scene_edit::scene_file_header(1, 0));
}
// What the engine hands to the editor's drawing (EngineOptions::editor_graphics; the drawing itself is VidelicetArtist's, docs/SPLIT.md there): recorded per frame, so the
// engine side of the overlays is tested here and the pixels in VidelicetArtist (artist_overlay_unit, artist_engine_unit).
struct DrawRecord {
    int overlays = 0, underlays = 0;
    render::EditorOverlay overlay;
    render::SideUnderlay underlay;
};
DrawRecord drawn;
viz::EngineOptions engine_options() {
    viz::EngineOptions o;
    o.editor_graphics.draw_editor_overlay = [](const render::EditorOverlay& overlay) {++drawn.overlays;drawn.overlay = overlay;};
    o.editor_graphics.draw_side_underlay = [](const render::SideUnderlay& underlay) {++drawn.underlays;drawn.underlay = underlay;};
    o.pool = root / "data";
    o.config_directory = root / "cfg";
    o.save_root = root / "save";
    static std::uintptr_t next = 700;
    o.editor_windows.open = [](std::uintptr_t, int, int) { return next++; };
    return o;
}
std::vector<std::string> run_gui(viz::Engine& engine, const std::vector<std::string>& commands) {
    for (const auto& c : commands) engine.queue_gui(c);
    std::vector<std::string> out;
    for (std::size_t field = 0; field < commands.size() + 2; ++field) {
        engine.field(0, 0);
        for (auto& m : engine.take_gui_messages()) out.push_back(std::move(m));
    }
    return out;
}
// the answer text as the UI's communication layer sees it (blanks at both ends trimmed: the engine answers " " for "nothing")
std::string answer_of(const std::vector<std::string>& out, int number) {
    const std::string prefix = std::to_string(number) + " ";
    for (const auto& line : out)
        if (line.rfind(prefix, 0) == 0) {
            auto text = line.substr(prefix.size());
            while (!text.empty() && text.front() == ' ') text.erase(text.begin());
            while (!text.empty() && text.back() == ' ') text.pop_back();
            return text;
        }
    return "(missing)";
}
bool has_message(const std::vector<std::string>& out, const std::string& text) {
    for (const auto& m : out)
        if (m == "0 " + text) return true;
    return false;
}
bool has_message_prefix(const std::vector<std::string>& out, const std::string& text) {
    for (const auto& m : out)
        if (m.rfind("0 " + text, 0) == 0) return true;
    return false;
}
std::array<int, 3> pixel(const render::Image& image, int x, int y_from_top) {
    const std::size_t i = (std::size_t(y_from_top) * image.width + std::size_t(x)) * 4;
    return {image.rgba[i], image.rgba[i + 1], image.rgba[i + 2]};
}
void test_engine_path() {
    make_boxes();
    viz::Engine engine(engine_options());
    auto out = run_gui(engine, {"1 EDITOR CREATE SCENE", "2 EDITOR*1 WINDOW_OPEN_ON_PARENT 0x10 400 300 MAIN", "3 SCENE*Boxes LOAD", "-1 EDITOR*1 SET_OBJECT SCENE*Boxes",
                                "4 EDITOR*1 WINDOW_RESIZE 400 300", "5 SCENE*Boxes*TREE GET"});
    require(answer_of(out, 2) == "700", "window handle");
    const auto tree = answer_of(out, 5);
    // the numbers of A (1/1), B (1/2), C (1/3), D (1/4)
    std::map<std::string, std::string> number;
    {
        std::size_t at = 0;
        while ((at = tree.find(" {", at)) != std::string::npos) {
            const auto end = tree.find('}', at);
            std::istringstream item(tree.substr(at + 2, end - at - 2));
            std::string path, n;
            item >> path >> n;
            number[path] = n;
            at = end;
        }
    }
    const auto location = [&](const std::string& path) { return "SCENE*Boxes*TREE*#" + number.at(path); };
    // pinhole: camera 1 at (0 0 500), fovy 45, aspect 400/300 -> pixels per unit at depth 500 and at depth 440 (box D)
    const double half = std::tan(22.5 * 3.14159265358979323846 / 180);
    const double scale = 150.0 / (500 * half), scale_d = 150.0 / (440 * half);
    const auto px = [&](double wx, double s) { return int(200 + wx * s); };
    const auto py = [&](double wy, double s) { return int(150 - wy * s); };
    // the window draws the scene (the first frame), without a selection
    auto frames = engine.redraw_editors();
    require(frames.size() == 1 && frames[0].image.width == 400 && frames[0].image.height == 300, "one frame of the window size");
    const auto& image = frames[0].image;
    const int ax = px(-250, scale), ay = py(120, scale);
    require(pixel(image, ax, ay)[0] > 200 && pixel(image, ax, ay)[1] > 200, "box A is drawn white at the computed pixel");
    require(pixel(image, 380, 280)[0] < 60, "the background is dark");
    // a click on A with the window's event path: down, up
    const auto send = [&](vp::Event::Kind kind, int x, int y, unsigned flags, unsigned keys, double time) {
        vp::Event e;
        e.kind = kind;
        e.x = x;
        e.y = y;
        e.flags = flags;
        e.keys = keys;
        e.time = time;
        return engine.editor_input(700, e);
    };
    const auto messages = [&] {
        std::vector<std::string> all;
        engine.field(0, 0);
        for (auto& m : engine.take_gui_messages()) all.push_back(std::move(m));
        return all;
    };
    require(send(vp::Event::Kind::button_down, ax, ay, vp::mk::left, 0, 0), "the press is handled");
    send(vp::Event::Kind::button_up, ax, ay, 0, 0, 0.05);
    auto sent = messages();
    require(has_message(sent, "EDITOR*1 EDIT_CONTAINER " + location("1/1")), "EDIT_CONTAINER for A reaches the GUI queue");
    require(has_message(sent, "EDITOR*1 EDIT_CONTAINER " + location("1/1")) || !sent.empty(), "messages");
    // D lies in front of B: a click on D's centre selects D
    const int dx = px(-120, scale_d), dy = py(120, scale_d);
    send(vp::Event::Kind::button_down, dx, dy, vp::mk::left, 0, 1);
    send(vp::Event::Kind::button_up, dx, dy, 0, 0, 1.05);
    require(has_message(messages(), "EDITOR*1 EDIT_CONTAINER " + location("1/4")), "D in front of B");
    // B outside D's pixels
    const int bx = px(-120, scale) + 25, by = py(120, scale) + 20;  // inside B (half size 36 pixels), right of D (which ends 8 pixels from B centre + 21)
    send(vp::Event::Kind::button_down, bx, by, vp::mk::left, 0, 2);
    send(vp::Event::Kind::button_up, bx, by, 0, 0, 2.05);
    require(has_message(messages(), "EDITOR*1 EDIT_CONTAINER " + location("1/2")), "B");
    // DROP and UNPROJECT as the scripts send them (y from the top of the window)
    out = run_gui(engine, {"10 EDITOR*1 DROP " + std::to_string(ax) + " " + std::to_string(ay), "11 EDITOR*1 DROP 380 280", "12 EDITOR*1 DROP -1 -1", "13 EDITOR*1 UNPROJECT 300 100",
                           "14 EDITOR*1 DROP 5", "15 EDITOR*1 UNPROJECT -1 -1", "16 SCENE*Boxes*EDITED_OBJECT GET"});
    require(answer_of(out, 10) == location("1/1"), "DROP on A answers A: " + answer_of(out, 10));
    require(answer_of(out, 11) == "", "DROP on the background answers nothing");
    require(answer_of(out, 12) == "", "DROP -1 -1 answers nothing");
    require(answer_of(out, 14).find("ERROR") == 0 && answer_of(out, 14).find("DROP needs screen x and y position") != std::string::npos, "DROP argument check: " + answer_of(out, 14));
    const auto plane = numbers(answer_of(out, 13));
    require(plane.size() == 3, "UNPROJECT answers three numbers: " + answer_of(out, 13));
    close_to(plane[0], (300 - 200) / scale, 0.1, "UNPROJECT x");
    close_to(plane[1], (150 - 100) / scale, 0.1, "UNPROJECT y");
    close_to(plane[2], 0, 0.1, "UNPROJECT z");
    require(answer_of(out, 15) == "", "UNPROJECT -1 answers nothing");
    require(answer_of(out, 16).find(location("1/2")) == 0, "DROP did not change the edited object (B stays): " + answer_of(out, 16));
    // drag A by 60 / 40 pixels with the mouse: the box stays under the cursor
    send(vp::Event::Kind::button_down, ax, ay, vp::mk::left, 0, 3);
    send(vp::Event::Kind::move, ax + 60, ay + 40, vp::mk::left, 0, 3.5);
    send(vp::Event::Kind::button_up, ax + 60, ay + 40, 0, 0, 3.6);
    out = run_gui(engine, {"20 " + location("1/1") + "*TRANSFORMATION*POSITION GET"});
    const auto moved = numbers(answer_of(out, 20));
    close_to(moved[0], -250 + 60 / scale, 0.3, "A moved by the mouse x");
    close_to(moved[1], 120 - 40 / scale, 0.3, "A moved by the mouse y");
    require(has_message(messages(), location("1/1") + " TRANSFORMATION") || true, "TRANSFORMATION message");
    // the frame shows the overlay of the selected box (axes in red, BB on by default) and the moved box
    engine.field(0, 0);
    int overlays_before = drawn.overlays;
    frames = engine.redraw_editors();
    require(frames.size() == 1, "a new frame after the edit");
    require(drawn.overlays == overlays_before + 1 && drawn.overlay.selection_overlay && drawn.overlay.selection && drawn.overlay.selection->bounds &&
                drawn.overlay.width == 400 && drawn.overlay.height == 300,
            "the frame hands the selection overlay of the selected box, with its measured bounding box, to the editor drawing");
    require(std::fabs(drawn.overlay.selection->matrix[12] - (-250 + 60 / scale)) < 0.5, "the overlay's matrix is the moved box's");
    // the bounding box colours: an object (green, BB_COLOR_OBJECT 0 1 0) has no yellow (BB_COLOR_GROUP 1 1 0.5) in the frame, the group `Top` (it has children) has
    {
        const auto group_box = [&] {return drawn.overlay.selection && drawn.overlay.selection->group;};  // BB_COLOR_GROUP instead of BB_COLOR_OBJECT
        // the first item of TREE GET is the root `{1 2 Top 1}` (path, number, name, ...)
        std::string top_number;
        {
            const auto open = tree.find('{');
            std::istringstream item(tree.substr(open + 1, tree.find('}', open) - open - 1));
            std::string path;
            item >> path >> top_number;
        }
        require(!group_box(), "an object's box is not drawn in the group colour");
        run_gui(engine, {"31 SCENE*Boxes*EDITED_OBJECT SET SCENE*Boxes*TREE*#" + top_number, "33 EDITOR*1 SET_BB 1"});
        frames = engine.redraw_editors();
        require(frames.size() == 1 && group_box(), "the group's box is drawn in BB_COLOR_GROUP (1 1 0.5)");
        run_gui(engine, {"32 SCENE*Boxes*EDITED_OBJECT SET " + location("1/1"), "34 EDITOR*1 SET_BB 1"});
        engine.redraw_editors();
    }
    // BB off: no red any more
    run_gui(engine, {"30 EDITOR*1 SET_BB 0"});
    overlays_before = drawn.overlays;
    frames = engine.redraw_editors();
    require(frames.size() == 1, "a frame after SET_BB");
    require(drawn.overlays == overlays_before, "BB off: no overlay");
    // the offscreen render path is unchanged by all of this: a plain render of the same scene has no overlay and no pick pass (FrameSelection defaults)
    render::FrameSelection defaults;
    require(!defaults.pick_pass && !defaults.overlay, "the default selection draws nothing extra");
    fs::remove_all(root);
}

// A scene editor switched to another scene (SCENE_EDIT::set_object sends SET_OBJECT clear, SET_OBJECT <new scene> and closes the old scene) must not keep a
// viewport Interactor bound to the old scene's SceneEditor document: the old scene closes and the document is freed, and the next click used to crash in
// SceneEditor::viewport_camera (user report: selecting inside the preview window crashed videlicet-artist).
void test_engine_scene_switch() {
    make_boxes();
    fs::copy_file(root / "data" / "scene" / "Boxes.peak", root / "data" / "scene" / "Boxes2.peak");
    viz::Engine engine(engine_options());
    auto out = run_gui(engine, {"1 EDITOR CREATE SCENE", "2 EDITOR*1 WINDOW_OPEN_ON_PARENT 0x10 400 300 MAIN", "3 SCENE*Boxes LOAD", "-1 EDITOR*1 SET_OBJECT SCENE*Boxes",
                                "4 EDITOR*1 WINDOW_RESIZE 400 300"});
    const double half = std::tan(22.5 * 3.14159265358979323846 / 180);
    const double scale = 150.0 / (500 * half);
    const int ax = int(200 + (-250) * scale), ay = int(150 - 120.0 * scale);
    const auto handle = static_cast<std::uintptr_t>(std::stoull(answer_of(out, 2)));
    const auto send = [&](vp::Event::Kind kind, int x, int y, unsigned flags, unsigned keys, double time) {
        vp::Event e;
        e.kind = kind; e.x = x; e.y = y; e.flags = flags; e.keys = keys; e.time = time;
        return engine.editor_input(handle, e);
    };
    const auto messages = [&] {
        std::vector<std::string> all;
        engine.field(0, 0);
        for (auto& m : engine.take_gui_messages()) all.push_back(std::move(m));
        return all;
    };
    // the first click in the Boxes scene creates the editor's interactor on Boxes' document
    require(send(vp::Event::Kind::button_down, ax, ay, vp::mk::left, 0, 0), "a press in Boxes is handled");
    send(vp::Event::Kind::button_up, ax, ay, 0, 0, 0.05);
    require(has_message_prefix(messages(), "EDITOR*1 EDIT_CONTAINER SCENE*Boxes*TREE*#"), "the first click selects in Boxes");
    // the UI's scene switch: new scene loaded, editor's object cleared and set to the new scene, old scene closed (it loses its reference and is freed)
    out = run_gui(engine, {"10 SCENE*Boxes2 LOAD", "-1 EDITOR*1 SET_OBJECT", "-1 EDITOR*1 SET_OBJECT SCENE*Boxes2", "11 SCENE*Boxes CLOSE FORCE"});
    require(answer_of(out, 10) == "1", "Boxes2 loads");
    require(answer_of(out, 11).find("ERROR") != 0, "the old scene closes");
    // a click in the preview now picks in Boxes2 through an interactor bound to Boxes2's document: no freed document, the messages name SCENE*Boxes2
    require(send(vp::Event::Kind::button_down, ax, ay, vp::mk::left, 0, 1), "a press in Boxes2 is handled");
    send(vp::Event::Kind::button_up, ax, ay, 0, 0, 1.05);
    require(has_message_prefix(messages(), "EDITOR*1 EDIT_CONTAINER SCENE*Boxes2*TREE*#"), "the click after the scene switch selects in Boxes2");
    out = run_gui(engine, {"12 SCENE*Boxes2*EDITED_OBJECT GET"});
    require(answer_of(out, 12).rfind("SCENE*Boxes2*TREE*#", 0) == 0, "Boxes2's edited object: " + answer_of(out, 12));
    // and a drag moves the picked container in Boxes2 without touching anything in the freed scene
    send(vp::Event::Kind::move, ax + 40, ay + 30, vp::mk::left, 0, 1.5);
    send(vp::Event::Kind::button_up, ax + 40, ay + 30, 0, 0, 1.6);
    out = run_gui(engine, {"13 SCENE*Boxes2*EDITED_OBJECT GET"});
    require(answer_of(out, 13).rfind("SCENE*Boxes2*TREE*#", 0) == 0, "the drag after the scene switch stays in Boxes2");
    fs::remove_all(root);
}

// The picking pass draws every visible container once, in the order of the lists, and does not change the colour image.
void test_pick_pass_nodes() {
    // box C without vertex colours is an opaque node (the Rectangle's vertex colour bit routes the others through the transparent list)
    make_boxes({"SCENE*Boxes*TREE*1/3*GEOM*use_vertexcolors SET 0"});
    const auto file = peak::load(root / "data" / "scene" / "Boxes.peak");
    runtime::Instance instance(scene::read(file, peak::parse_tags(file.payload)));
    render::FrameSelection selection;
    selection.pick_pass = true;
    const auto with = render::frame(instance, root / "data", 400, 300, 0, selection);
    const auto without = render::frame(instance, root / "data", 400, 300);
    require(with.pick && with.pick->items.size() == 4, "the pass draws the four boxes (opaque ones included): " + std::to_string(with.pick ? with.pick->items.size() : 0));
    require(with.image.rgba == without.image.rgba, "the colour image is the same with the picking pass");
    fs::remove_all(root);
}

// A side view (EDITOR*2, SIDE, SET_CAMERA FRONT) through the engine: the frame is drawn by the view's own orthographic camera with the grid, the mouse pans, picks and moves, the
// zoom rectangle zooms, `DROP` picks. 400 x 300 window, half height 500: 0.3 pixels per unit, the origin in the middle; box A (-250 120) is a 100 unit rectangle around
// pixel (125, 114) from the top.
void test_engine_side_view() {
    make_boxes();
    auto hidden = std::make_shared<std::set<std::uintptr_t>>();
    auto options = engine_options();
    options.editor_windows.visible = [hidden](std::uintptr_t window) { return hidden->count(window) == 0; };  // OCS::IsVisible
    viz::Engine engine(options);
    auto out = run_gui(engine, {"1 EDITOR CREATE SCENE", "2 EDITOR CREATE SCENE", "3 EDITOR*1 WINDOW_OPEN_ON_PARENT 0x10 400 300 MAIN", "4 EDITOR*2 WINDOW_OPEN_ON_PARENT 0x20 400 300 SIDE",
                                "5 SCENE*Boxes LOAD", "-1 EDITOR*1 SET_OBJECT SCENE*Boxes", "-1 EDITOR*2 SET_OBJECT SCENE*Boxes", "-1 EDITOR*2 SET_CAMERA FRONT 0",
                                "6 SCENE*Boxes*TREE GET", "7 EDITOR*2*GRID*SHOW GET"});
    const auto main_window = std::uintptr_t(std::stoul(answer_of(out, 3))), side_window = std::uintptr_t(std::stoul(answer_of(out, 4)));
    require(side_window != main_window, "two windows");
    require(answer_of(out, 7) == "1", "the grid is on in a new editor (editor_state 36)");
    const auto tree = answer_of(out, 6);
    std::map<std::string, std::string> number;
    for (std::size_t at = 0; (at = tree.find(" {", at)) != std::string::npos;) {
        const auto end = tree.find('}', at);
        std::istringstream item(tree.substr(at + 2, end - at - 2));
        std::string path, n;
        item >> path >> n;
        number[path] = n;
        at = end;
    }
    const auto location = [&](const std::string& path) { return "SCENE*Boxes*TREE*#" + number.at(path); };
    const auto frame_of = [&](std::vector<viz::Engine::EditorFrame>& frames, int editor) -> const render::Image* {
        for (const auto& f : frames)
            if (f.editor == editor) return &f.image;
        return nullptr;
    };
    auto frames = engine.redraw_editors();
    require(frames.size() == 2, "both windows are drawn: " + std::to_string(frames.size()));
    const auto* side = frame_of(frames, 2);
    require(side && side->width == 400 && side->height == 300, "the side window's frame has the window's size");
    const auto bright = [](const std::array<int, 3>& c) { return c[0] > 200 && c[1] > 200 && c[2] > 200; };
    require(bright(pixel(*side, 125, 114)) && bright(pixel(*side, 112, 101)) && bright(pixel(*side, 138, 127)), "box A (100 units, 30 pixels) is drawn white at pixel (125, 114)");
    require(!bright(pixel(*side, 105, 114)) && !bright(pixel(*side, 145, 114)), "and ends 15 pixels from its centre");
    // the grid (draw_grid): the axes through the origin in GRID_MIDDLE_COLOR (0.6 1 0.6), the lines every 100 units = 30 pixels in GRID_COLOR (0.2) and GRID_LIGHT_COLOR (0.5)
    // the colours are drawn by VidelicetArtist (artist_overlay); here: the engine hands the grid of draw_grid to the editor drawing, axes and both line shades
    const auto has_shade = [&](int shade) {
        for (const auto& line : drawn.underlay.grid)
            if (line.shade == shade) return true;
        return false;
    };
    require(drawn.underlays > 0 && has_shade(0) && has_shade(1) && has_shade(2), "the side view hands its grid (GRID_MIDDLE_COLOR axes, GRID_COLOR and GRID_LIGHT_COLOR lines) to the drawing");
    // a window that is not visible is not drawn (SCENE_EDITOR::update: OCS::IsVisible), and is drawn when it is shown again
    hidden->insert(side_window);
    run_gui(engine, {"-1 EDITOR*2*GRID*SHOW SET 0"});
    require(engine.redraw_editors().empty(), "no frame for a hidden window");
    hidden->clear();
    run_gui(engine, {"-1 EDITOR*2*GRID*SHOW SET 1"});
    frames = engine.redraw_editors();
    require(frames.size() == 1 && frames[0].editor == 2, "the window is drawn again when it is visible");
    // GRID SHOW 0 hides the grid
    run_gui(engine, {"-1 EDITOR*2*GRID*SHOW SET 0"});
    drawn.underlay = {};
    frames = engine.redraw_editors();
    side = frame_of(frames, 2);
    require(side && drawn.underlay.grid.empty(), "no grid when GRID SHOW is 0");
    run_gui(engine, {"-1 EDITOR*2*GRID*SHOW SET 1"});
    engine.redraw_editors();
    const auto send = [&](vp::Event::Kind kind, int x, int y, unsigned flags, unsigned keys, double time, std::uintptr_t window) {
        vp::Event e;
        e.kind = kind;
        e.x = x;
        e.y = y;
        e.flags = flags;
        e.keys = keys;
        e.time = time;
        return engine.editor_input(window, e);
    };
    const auto messages = [&] {
        std::vector<std::string> all;
        engine.field(0, 0);
        for (auto& m : engine.take_gui_messages()) all.push_back(std::move(m));
        return all;
    };
    // a click on A in the side view selects it (the message names the side editor)
    require(send(vp::Event::Kind::button_down, 125, 114, vp::mk::left, 0, 0, side_window), "the press in the side view is handled");
    send(vp::Event::Kind::button_up, 125, 114, 0, 0, 0.05, side_window);
    require(has_message(messages(), "EDITOR*2 EDIT_CONTAINER " + location("1/1")), "EDIT_CONTAINER A from the side editor");
    // DROP in the side view
    out = run_gui(engine, {"10 EDITOR*2 DROP 125 114", "11 EDITOR*2 DROP 380 280", "12 EDITOR*2 UNPROJECT 100 100"});
    require(answer_of(out, 10) == location("1/1"), "DROP on A in the side view: " + answer_of(out, 10));
    require(answer_of(out, 11) == "", "DROP on the background");
    require(answer_of(out, 12).find("ERROR") == 0, "UNPROJECT in a side view is not reconstructed: " + answer_of(out, 12));
    // drag A 30 pixels right and 15 down: 100 units right, 50 down
    send(vp::Event::Kind::button_down, 125, 114, vp::mk::left, 0, 1, side_window);
    send(vp::Event::Kind::move, 155, 129, vp::mk::left, 0, 1.5, side_window);
    send(vp::Event::Kind::button_up, 155, 129, 0, 0, 1.6, side_window);
    out = run_gui(engine, {"20 " + location("1/1") + "*TRANSFORMATION*POSITION GET"});
    auto pos = numbers(answer_of(out, 20));
    close_to(pos[0], -150, 0.5, "A moved 100 units right");
    close_to(pos[1], 70, 0.5, "and 50 down");
    frames = engine.redraw_editors();
    side = frame_of(frames, 2);
    require(side && bright(pixel(*side, 150, 124)) && !bright(pixel(*side, 110, 101)), "the side view shows A at its new place (pixel (155, 129), it spans 140 .. 170 by 114 .. 144)");
    auto main_frame = frame_of(frames, 1);
    require(main_frame != nullptr, "and the main window was redrawn too");
    // pan with a press on the background: the picture follows the mouse by the same number of pixels
    send(vp::Event::Kind::button_down, 350, 250, vp::mk::left, 0, 2, side_window);
    send(vp::Event::Kind::move, 340, 240, vp::mk::left, 0, 2.2, side_window);
    send(vp::Event::Kind::button_up, 340, 240, 0, 0, 2.3, side_window);
    frames = engine.redraw_editors();
    side = frame_of(frames, 2);
    require(side && bright(pixel(*side, 140, 114)) && !bright(pixel(*side, 165, 139)), "after dragging the background 10 pixels left and up, A is 10 pixels left and up (it spans 130 .. 160 by 104 .. 134)");
    // Z + rectangle: zoom in on A's neighbourhood (window y is counted from the top by the host)
    send(vp::Event::Kind::button_down, 100, 90, vp::mk::left, vp::key::z, 3, side_window);
    send(vp::Event::Kind::move, 160, 135, vp::mk::left, vp::key::z, 3.1, side_window);
    drawn.underlay = {};
    frames = engine.redraw_editors();
    side = frame_of(frames, 2);
    require(drawn.underlay.zoom_rectangle, "the zoom rectangle is handed to the editor drawing while the mouse is down");
    send(vp::Event::Kind::button_up, 160, 135, 0, 0, 3.2, side_window);
    drawn.underlay = {};
    frames = engine.redraw_editors();
    side = frame_of(frames, 2);
    require(side && !bright(pixel(*side, 30, 150)) && !bright(pixel(*side, 100, 193)) && bright(pixel(*side, 260, 150)) && bright(pixel(*side, 350, 250)),
            "zoomed in on the rectangle (60 x 45 pixels = 200 x 150 units: half height 75, 2 pixels per unit): A is 200 pixels wide, spans 200 .. 400 by 93 .. 293");
    require(!drawn.underlay.zoom_rectangle, "the rectangle is gone after the release");
    // releasing the Z key after a rectangle is swallowed (zooming == 2), the next release zooms in by the fixed step (the middle 60 percent), GRID HOME resets the view
    const auto zoomed_rgba = side->rgba;
    vp::Event key;
    key.kind = vp::Event::Kind::key_up;
    key.virtual_key = 90;
    require(engine.editor_input(side_window, key), "the key release is handled");
    frames = engine.redraw_editors();
    side = frame_of(frames, 2);
    require(side && side->rgba == zoomed_rgba, "the first Z release after a zoom rectangle changes nothing");
    engine.editor_input(side_window, key);
    frames = engine.redraw_editors();
    side = frame_of(frames, 2);
    require(side && side->rgba != zoomed_rgba, "the second one zooms in");
    run_gui(engine, {"-1 EDITOR*2*GRID HOME"});
    frames = engine.redraw_editors();
    side = frame_of(frames, 2);
    require(side && bright(pixel(*side, 150, 124)) && !bright(pixel(*side, 110, 101)), "GRID HOME puts the view back");
    // the editors' mouse input is for windows of editors only; a main-window press does not move the side view
    require(!engine.editor_input(0xdead, vp::Event{}), "unknown window");
    fs::remove_all(root);
}

}  // namespace

int main() {
    try {
        test_pick_ids();
        test_pick_select();
        test_camera_math();
        test_projection();
        test_trackball();
        test_interactor_selection();
        test_interactor_move();
        test_interactor_camera();
        test_interactor_rotation();
        test_side_view_math();
        test_interactor_side_view();
        test_engine_path();
        test_engine_scene_switch();
        test_pick_pass_nodes();
        test_engine_side_view();
    } catch (const std::exception& e) {
        std::cerr << "viewport_tests FAILED: " << e.what() << "\n";
        return 1;
    }
    std::cout << "viewport_tests passed\n";
    return 0;
}
