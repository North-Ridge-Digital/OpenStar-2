// The scene editor's overlays from the engine to the pixels: Videlicet's engine (EDITORPOOL, SCENE_EDITOR redraw, the interactor) with this repository's drawing handed in
// through EngineOptions::editor_graphics = artist_gl::editor_graphics(), exactly as videlicet-artist does. Videlicet's viewport_unit checks what the engine hands to the
// drawing (a recording EditorGraphics); artist_overlay_unit the drawing's arithmetic; this test checks the drawn pixels of the whole path (docs/ARTIST_VIEWPORT.md section 5):
// the red selection axis (AXIS_COLOR_X), BB_COLOR_OBJECT / BB_COLOR_GROUP, the safe / title areas (EV_SAFE_AREA_COLOR / EV_TITLE_AREA_COLOR), the side view's grid shades and
// the red zoom rectangle (Viewingcamera::draw_zoom_rectangle 0067D220). Fixture: Videlicet tests/scene_edit/viewport_boxes.edit (the scene of the UI scenario ed_viewport.tcl).
// Pass a directory as the first argument to also write the frames as .ppm files.
#include "videlicet/artist_gl.hpp"
#include "videlicet/artist_overlay.hpp"
#include "videlicet/editor_graphics.hpp"
#include "videlicet/scene_edit.hpp"
#include "videlicet/scene_save.hpp"
#include "videlicet/viewport.hpp"
#include "videlicet/viz_engine.hpp"

#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace videlicet;
namespace fs = std::filesystem;
namespace vp = videlicet::viewport;

namespace {

void require(bool ok, const std::string& what) {
    if (!ok) throw std::runtime_error(what);
}
std::string read_text(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    require(in.good(), "cannot read " + path.string());
    return std::string((std::istreambuf_iterator<char>(in)), {});
}
const fs::path data_dir = fs::path(VIDELICET_SCENE_EDIT_DATA);
fs::path dump_dir;
fs::path root;

void dump(const render::Image& image, const std::string& name) {
    if (dump_dir.empty()) return;
    std::ofstream out(dump_dir / (name + ".ppm"), std::ios::binary);
    out << "P6 " << image.width << " " << image.height << " 255\n";
    for (std::size_t i = 0; i < std::size_t(image.width) * image.height; ++i) out.write(reinterpret_cast<const char*>(&image.rgba[i * 4]), 3);
}

// the Boxes fixture with the unit's SAFE_AREA / TITLE_AREA sections (VIZ.cfg of the units: safe_area = 90, title_area = 80)
void make_boxes() {
    fs::remove_all(root);
    fs::create_directories(root / "data" / "scene");
    fs::create_directories(root / "cfg");
    fs::create_directories(root / "save");
    {
        std::ofstream out(root / "cfg" / "VIZ.cfg", std::ios::binary);
        out << read_text(data_dir / "viz_cfg_hd.txt") << "\nSECTION SAFE_AREA\nsafe_area = 90\n\nSECTION TITLE_AREA\ntitle_area = 80\n";
    }
    auto ed = scene_edit::SceneEditor::new_scene(scene_edit::SceneConfig::from_viz_cfg(read_text(data_dir / "viz_cfg_hd.txt")), "Boxes");
    ed.set_plugin_catalog(scene_edit::read_catalog(read_text(data_dir / "hd_domesticAds_EnhancedTags_EnhancedTags.catalog.txt")));
    std::istringstream script(read_text(data_dir / "viewport_boxes.edit"));
    for (std::string line; std::getline(script, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        const std::string from = "vptest/Boxes";
        for (auto at = line.find(from); at != std::string::npos; at = line.find(from)) line.replace(at, from.size(), "Boxes");
        ed.execute(line);
    }
    scene_save::save_scene_file(root / "data" / "scene" / "Boxes.peak", ed.document(), scene_edit::scene_file_header(1, 0));
}

int overlay_calls = 0, underlay_calls = 0;
viz::EngineOptions engine_options() {
    viz::EngineOptions o;
    o.editor_graphics = artist_gl::editor_graphics();  // the drawing videlicet-artist hands to the engine
    const auto overlay = o.editor_graphics.draw_editor_overlay;
    const auto underlay = o.editor_graphics.draw_side_underlay;
    require(overlay && underlay, "artist_gl::editor_graphics() provides both scene editor drawings");
    o.editor_graphics.draw_editor_overlay = [overlay](const render::EditorOverlay& x) {++overlay_calls;overlay(x);};
    o.editor_graphics.draw_side_underlay = [underlay](const render::SideUnderlay& x) {++underlay_calls;underlay(x);};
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
std::map<std::string, std::string> tree_numbers(const std::string& tree) {
    std::map<std::string, std::string> number;
    for (std::size_t at = 0; (at = tree.find('{', at)) != std::string::npos;) {
        const auto end = tree.find('}', at);
        std::istringstream item(tree.substr(at + 1, end - at - 1));
        std::string path, n;
        item >> path >> n;
        number[path] = n;
        at = end;
    }
    return number;
}
using Rgb = std::array<int, 3>;
Rgb pixel(const render::Image& image, int x, int y_from_top) {
    const std::size_t i = (std::size_t(y_from_top) * image.width + std::size_t(x)) * 4;
    return {image.rgba[i], image.rgba[i + 1], image.rgba[i + 2]};
}
bool near(const Rgb& c, const Rgb& want, int tolerance) {
    return std::abs(c[0] - want[0]) <= tolerance && std::abs(c[1] - want[1]) <= tolerance && std::abs(c[2] - want[2]) <= tolerance;
}
std::string text(const Rgb& c) {return std::to_string(c[0]) + " " + std::to_string(c[1]) + " " + std::to_string(c[2]);}
// pixels of a colour inside a rectangle (inclusive)
int count(const render::Image& image, const Rgb& want, int tolerance, int x0 = 0, int y0 = 0, int x1 = -1, int y1 = -1) {
    if (x1 < 0) x1 = int(image.width) - 1;
    if (y1 < 0) y1 = int(image.height) - 1;
    int n = 0;
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x)
            if (near(pixel(image, x, y), want, tolerance)) ++n;
    return n;
}
// the colour is found within one pixel of (x, y)
bool found_near(const render::Image& image, int x, int y, const Rgb& want, int tolerance) {
    return count(image, want, tolerance, x - 1, y - 1, x + 1, y + 1) > 0;
}

const Rgb red{255, 0, 0};                 // AXIS_COLOR_X (1 0 0)
const Rgb object_green{0, 255, 0};        // BB_COLOR_OBJECT (0 1 0), also AXIS_COLOR_Y
const Rgb group_yellow{255, 255, 128};    // BB_COLOR_GROUP (1 1 0.5)
const Rgb safe_green{128, 255, 128};      // EV_SAFE_AREA_COLOR (0.5 1 0.5)
const Rgb title_blue{128, 128, 179};      // EV_TITLE_AREA_COLOR (0.5 0.5 0.7)
const Rgb zoom_red{255, 51, 51};          // draw_zoom_rectangle (1 0.2 0.2)

void send(viz::Engine& engine, std::uintptr_t window, vp::Event::Kind kind, int x, int y, unsigned flags, unsigned keys, double time) {
    vp::Event e;
    e.kind = kind;
    e.x = x;
    e.y = y;
    e.flags = flags;
    e.keys = keys;
    e.time = time;
    engine.editor_input(window, e);
}

// The main window (camera 1 at (0 0 500), fovy 45, 400 x 300): the selection overlay of a box and of the group, the areas.
void test_main_window() {
    make_boxes();
    viz::Engine engine(engine_options());
    auto out = run_gui(engine, {"1 EDITOR CREATE SCENE", "2 EDITOR*1 WINDOW_OPEN_ON_PARENT 0x10 400 300 MAIN", "3 SCENE*Boxes LOAD", "-1 EDITOR*1 SET_OBJECT SCENE*Boxes",
                                "4 EDITOR*1 WINDOW_RESIZE 400 300", "5 SCENE*Boxes*TREE GET"});
    const auto window = std::uintptr_t(std::stoul(answer_of(out, 2)));
    const auto number = tree_numbers(answer_of(out, 5));
    const auto location = [&](const std::string& path) {return "SCENE*Boxes*TREE*#" + number.at(path);};
    const double scale = 150.0 / (500 * std::tan(22.5 * 3.14159265358979323846 / 180));  // pixels per unit at depth 500
    const int ax = int(200 + -250 * scale), ay = int(150 - 120 * scale);                    // box A's centre (-250 120 0)
    auto frames = engine.redraw_editors();
    require(frames.size() == 1 && frames[0].image.width == 400 && frames[0].image.height == 300, "one frame of the window size");
    dump(frames[0].image, "main_0_plain");
    require(count(frames[0].image, red, 15) == 0 && count(frames[0].image, object_green, 15) == 0, "no selection: no overlay colours");
    // select A with the mouse (OnXButtonDown / Up): BB is on in a new editor, so the frame carries A's axes and its bounding box
    send(engine, window, vp::Event::Kind::button_down, ax, ay, vp::mk::left, 0, 0);
    send(engine, window, vp::Event::Kind::button_up, ax, ay, 0, 0, 0.05);
    engine.field(0, 0);
    (void)engine.take_gui_messages();
    const int calls = overlay_calls;
    frames = engine.redraw_editors();
    require(frames.size() == 1 && overlay_calls == calls + 1, "the frame of the selection calls the editor's overlay drawing once");
    const auto& selected = frames[0].image;
    dump(selected, "main_1_A");
    // the x axis: from A's origin 1.2 times the half size (60 units = 43.5 pixels) to both sides, red; beyond that no red (A's centre is 18 pixels from the window's left
    // edge, so the left half runs out of the window)
    const int axis = int(60 * scale);
    require(ax == 18 && ay == 63, "A's centre pixel");
    for (const int dx : {-17, -10, 10, 40, axis - 2})
        require(found_near(selected, ax + dx, ay, red, 15), "red x axis at " + std::to_string(dx) + " pixels from A's centre: " + text(pixel(selected, ax + dx, ay)));
    require(count(selected, red, 15, ax + axis + 2, ay - 2, ax + axis + 20, ay + 2) == 0, "the axis ends at 1.2 times the half size");
    require(count(selected, red, 15, 0, 0, 399, ay - 3) == 0 && count(selected, red, 15, 0, ay + 3, 399, 299) == 0, "red only on A's x axis");
    // the y axis (AXIS_COLOR_Y = green) above and below A's box
    require(found_near(selected, ax, ay - 40, object_green, 15) && found_near(selected, ax, ay + 40, object_green, 15), "green y axis beyond A's box");
    // the bounding box: an object's box in BB_COLOR_OBJECT (green) on A's edges (50 units = 36 pixels), no group colour
    const int edge = int(50 * scale);
    require(found_near(selected, ax + edge, ay - 20, object_green, 15) && found_near(selected, ax + edge, ay + 20, object_green, 15) &&
                found_near(selected, ax + 20, ay - edge, object_green, 15) && found_near(selected, ax + 20, ay + edge, object_green, 15),
            "A's bounding box in BB_COLOR_OBJECT on its right, top and bottom edges");
    require(!found_near(selected, ax + edge, ay + edge + 10, object_green, 15) && !found_near(selected, ax + edge + 10, ay - 20, object_green, 15), "and not beyond them");
    require(count(selected, group_yellow, 12) == 0, "an object's box is not drawn in the group colour");
    // the group `Top` (it has children): its box spans A .. D in BB_COLOR_GROUP
    run_gui(engine, {"10 SCENE*Boxes*EDITED_OBJECT SET " + location("1"), "11 EDITOR*1 SET_BB 1"});
    frames = engine.redraw_editors();
    require(frames.size() == 1, "a frame for the group");
    dump(frames[0].image, "main_2_group");
    require(count(frames[0].image, group_yellow, 12) > 100, "the group's box in BB_COLOR_GROUP (1 1 0.5): " + std::to_string(count(frames[0].image, group_yellow, 12)));
    require(count(frames[0].image, object_green, 15, 0, 0, 399, 299) - count(selected, object_green, 15) < 0, "the object colour is not used for the group's box");
    // the safe and title areas (SET_SAFE_AREA / SET_TITLE_AREA, sizes from VIZ.cfg): 90 % -> (20 15)-(379 284), 80 % -> (40 30)-(359 269) in y-up pixels
    run_gui(engine, {"20 EDITOR*1 SET_BB 0", "21 EDITOR*1 SET_SAFE_AREA 1", "22 EDITOR*1 SET_TITLE_AREA 1"});
    frames = engine.redraw_editors();
    const auto& areas = frames.at(0).image;
    dump(areas, "main_3_areas");
    require(count(areas, red, 15) == 0, "BB off: no axes");
    const auto safe = render::overlay_area_rectangle(90, 400, 300), title = render::overlay_area_rectangle(80, 400, 300);
    require(safe[0] == 20 && safe[1] == 15 && safe[2] == 379 && safe[3] == 284 && title[0] == 40 && title[1] == 30 && title[2] == 359 && title[3] == 269, "area rectangles (the float margins 0.05f / 0.1f round the far sides down: 379 / 284, 359 / 269)");
    // y up -> rows from the top: row = 299 - y
    require(found_near(areas, safe[0], 299 - 150, safe_green, 12) && found_near(areas, safe[2], 299 - 150, safe_green, 12) && found_near(areas, 300, 299 - safe[1], safe_green, 12) &&
                found_near(areas, 300, 299 - safe[3], safe_green, 12),
            "the safe area frame in EV_SAFE_AREA_COLOR at 90 percent: " + text(pixel(areas, safe[0], 149)));
    require(found_near(areas, title[0], 299 - 150, title_blue, 12) && found_near(areas, title[2], 299 - 150, title_blue, 12) && found_near(areas, 300, 299 - title[1], title_blue, 12) &&
                found_near(areas, 300, 299 - title[3], title_blue, 12),
            "the title area frame in EV_TITLE_AREA_COLOR at 80 percent: " + text(pixel(areas, title[0], 149)));
    require(count(areas, safe_green, 12, 25, 20, 374, 279) == 0, "nothing of the safe frame inside it");
    // all overlays off: the frame equals the plain one
    run_gui(engine, {"23 EDITOR*1 SET_SAFE_AREA 0", "24 EDITOR*1 SET_TITLE_AREA 0"});
    frames = engine.redraw_editors();
    require(count(frames.at(0).image, safe_green, 12) == 0 && count(frames.at(0).image, title_blue, 12) == 0, "areas off");
}

// A side view (SET_CAMERA FRONT): 400 x 300, half height 500 = 0.3 pixels per unit; the grid in its three shades, the zoom rectangle in red while the mouse is down.
void test_side_view() {
    make_boxes();
    viz::Engine engine(engine_options());
    auto out = run_gui(engine, {"1 EDITOR CREATE SCENE", "2 EDITOR*1 WINDOW_OPEN_ON_PARENT 0x20 400 300 SIDE", "3 SCENE*Boxes LOAD", "-1 EDITOR*1 SET_OBJECT SCENE*Boxes",
                                "-1 EDITOR*1 SET_CAMERA FRONT 0"});
    const auto window = std::uintptr_t(std::stoul(answer_of(out, 2)));
    const int calls = underlay_calls;
    auto frames = engine.redraw_editors();
    require(frames.size() == 1 && underlay_calls == calls + 1, "the side view calls the editor's underlay drawing");
    const auto& side = frames[0].image;
    dump(side, "side_0_grid");
    // Viewingcamera::draw_grid: the axes GRID_MIDDLE_COLOR (0.6 1 0.6), every 100 units (30 pixels) GRID_COLOR (0.2), every 200 GRID_LIGHT_COLOR (0.5)
    const auto column = [&](const render::Image& image, int x, int y, const Rgb& want) {return found_near(image, x, y, want, 6);};
    require(column(side, 200, 250, {153, 255, 153}), "the vertical axis is GRID_MIDDLE_COLOR at x = 200: " + text(pixel(side, 200, 250)));
    require(column(side, 230, 250, {51, 51, 51}) && column(side, 170, 250, {51, 51, 51}), "the lines at +-100 units are GRID_COLOR");
    require(column(side, 260, 250, {128, 128, 128}), "the line at 200 units is GRID_LIGHT_COLOR");
    require(count(side, zoom_red, 12) == 0, "no zoom rectangle before Z + drag");
    // Z + left button: the rectangle from (100 90) to (160 135) (window y from the top)
    send(engine, window, vp::Event::Kind::button_down, 100, 90, vp::mk::left, vp::key::z, 3);
    send(engine, window, vp::Event::Kind::move, 160, 135, vp::mk::left, vp::key::z, 3.1);
    frames = engine.redraw_editors();
    const auto& zooming = frames.at(0).image;
    dump(zooming, "side_1_zoom_rectangle");
    require(found_near(zooming, 100, 112, zoom_red, 12) && found_near(zooming, 160, 112, zoom_red, 12) && found_near(zooming, 130, 90, zoom_red, 12) &&
                found_near(zooming, 130, 135, zoom_red, 12),
            "the zoom rectangle's four sides in (1 0.2 0.2): " + text(pixel(zooming, 100, 112)));
    require(count(zooming, zoom_red, 12, 0, 0, 97, 299) == 0 && count(zooming, zoom_red, 12, 163, 0, 399, 299) == 0 && count(zooming, zoom_red, 12, 103, 93, 157, 132) == 0,
            "red only on the rectangle's outline");
    send(engine, window, vp::Event::Kind::button_up, 160, 135, 0, 0, 3.2);
    frames = engine.redraw_editors();
    dump(frames.at(0).image, "side_2_zoomed");
    require(count(frames.at(0).image, zoom_red, 12) == 0, "the rectangle is gone after the release");
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1) dump_dir = argv[1];
    root = fs::temp_directory_path() / "videlicet_artist_engine_tests";
    try {
        test_main_window();
        test_side_view();
    } catch (const std::exception& e) {
        std::cerr << "artist_engine test failed: " << e.what() << "\n";
        return 1;
    }
    fs::remove_all(root);
    std::cout << "artist_engine tests passed\n";
    return 0;
}
