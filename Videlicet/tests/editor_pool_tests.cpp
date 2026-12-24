// EDITORPOOL / editor command tests (src/editor_pool.cpp): the answers and error texts of EDITORPOOL::command 005ABD80, create_editor 005AB810 and the renderbase /
// SCENE_EDITOR commands the Artist UI sends, against a fake scene pool. No window, no OpenGL.
#include "../src/editor_pool.hpp"

#include <cstdlib>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <string>

using namespace videlicet::viz;

namespace {

[[noreturn]] void fail(const std::string& what) { throw std::runtime_error(what); }
void require(bool ok, const std::string& what) {
    if (!ok) fail(what);
}
void expect(const std::string& actual, const std::string& wanted, const std::string& what) {
    if (actual != wanted) fail(what + ": got <" + actual + "> wanted <" + wanted + ">");
}

struct Fixture {
    std::set<std::string> scenes{"Alpha", "Beta"};
    std::map<std::string, int> references;
    std::map<std::string, int> default_camera{{"Alpha", 1}, {"Beta", 0}};  // default_camera + 1: 0 means the multi camera
    std::vector<std::string> attached;
    std::vector<std::string> window_calls;
    std::uintptr_t next_window = 1000;
    bool windows_work = true;
    EditorPool pool;
    Fixture() : pool(hooks()) {}
    EditorHooks hooks() {
        EditorHooks h;
        h.find_scene = [this](const std::string& object) -> std::optional<std::string> {
            if (object.rfind("SCENE*", 0) != 0) return std::nullopt;
            const auto name = object.substr(6);
            if (!scenes.count(name)) return std::nullopt;
            return name;
        };
        h.find_material = [](const std::string& object) -> std::optional<std::string> {
            if (object == "MATERIAL*pool/Red") return std::string("pool/Red");
            return std::nullopt;
        };
        h.find_pool_object = [](const std::string& object) -> std::optional<std::string> {
            if (object == "FONT*pool/Fnt" || object == "GEOM*pool/Box" || object == "IMAGE*pool/Pic" || object == "IMAGE*pool/Alpha") return object;
            return std::nullopt;
        };
        h.pool_image_format = [](const std::string& object) -> std::optional<unsigned> {
            if (object == "IMAGE*pool/Pic") return 0x1908u;    // RGBA
            if (object == "IMAGE*pool/Alpha") return 0x1906u;  // ALPHA
            return std::nullopt;
        };
        h.reference = [this](const std::string& scene, int delta) { references[scene] += delta; };
        h.default_camera = [this](const std::string& scene) { return default_camera[scene]; };
        h.open_window = [this](std::uintptr_t parent, int w, int hgt) -> std::uintptr_t {
            window_calls.push_back("open " + std::to_string(parent) + " " + std::to_string(w) + "x" + std::to_string(hgt));
            return windows_work ? next_window++ : 0;
        };
        h.resize_window = [this](std::uintptr_t window, int w, int hgt) { window_calls.push_back("resize " + std::to_string(window) + " " + std::to_string(w) + "x" + std::to_string(hgt)); };
        h.show_window = [this](std::uintptr_t window, bool show) { window_calls.push_back(std::string(show ? "show " : "hide ") + std::to_string(window)); };
        h.close_window = [this](std::uintptr_t window) { window_calls.push_back("close " + std::to_string(window)); };
        h.scene_attached = [this](const std::string& scene, bool on) { attached.push_back((on ? "+" : "-") + scene); };
        return h;
    }
    // the text of the reply: answer, "ERR <text>", "PENDING <text>" or "" (no reply)
    std::string run(std::vector<std::string> fields, const std::string& verb, std::vector<std::string> args = {}) {
        const auto r = pool.command(fields, verb, args);
        if (r.error) return "ERR " + *r.error;
        if (r.pending) return "PENDING " + *r.pending;
        if (r.answer) return *r.answer;
        return "";
    }
};

void test_create_close_info() {
    Fixture f;
    expect(f.run({}, "CREATE", {"SCENE"}), "EDITOR*1", "the first editor is EDITOR*1 (number_of_editors starts at 1)");
    expect(f.run({}, "CREATE", {"SCENE"}), "EDITOR*2", "the second");
    expect(f.run({}, "CREATE", {"RENDERER"}), "EDITOR*3", "a renderer editor");
    expect(f.run({}, "CREATE", {"BOGUS"}), "ERR invalid location", "unknown type");
    expect(f.run({}, "CREATE", {"SCENE*Nope"}), "ERR invalid location", "a scene that is not loaded");
    expect(f.run({}, "CREATE", {}), "ERR invalid location", "no argument");
    expect(f.run({}, "INFO"), "", "INFO prints to the console only");
    expect(f.run({}, "BOGUS"), "ERR Editorpool: need commands CREATE, CLOSE or INFO", "unknown EDITOR verb");
    expect(f.run({"9"}, "SET_OBJECT"), "ERR invalid editor", "an editor that does not exist");
    expect(f.run({"0"}, "SET_OBJECT"), "ERR invalid editor", "slot 0 is empty");
    expect(f.run({"2"}, "CLOSE"), "", "CLOSE answers nothing");
    expect(f.run({"2"}, "SET_OBJECT"), "ERR invalid editor", "a closed editor is gone");
    expect(f.run({}, "CREATE", {"SCENE"}), "EDITOR*4", "numbers are never reused (the slot of 2 stays empty)");
    expect(std::to_string(f.pool.number_of_editors()), "5", "number_of_editors counts every creation");
    // CREATE with a scene location makes a scene editor that already shows it
    expect(f.run({}, "CREATE", {"SCENE*Alpha"}), "EDITOR*5", "create_editor with an object of type SCENE");
    require(f.pool.find(5)->scene() == "Alpha" && f.references["Alpha"] == 1, "the new scene editor shows the scene and holds a reference");
}

void test_set_object_and_references() {
    Fixture f;
    f.run({}, "CREATE", {"SCENE"});
    f.run({}, "CREATE", {"SCENE"});
    expect(f.run({"1"}, "SET_OBJECT", {"SCENE*Nope"}), "ERR unknown object", "SET_OBJECT of an unknown object");
    expect(f.run({"1"}, "SET_OBJECT", {"IMAGE*x"}), "ERR unknown object", "SET_OBJECT of a non-scene");
    expect(f.run({"1"}, "SET_OBJECT", {"SCENE*Alpha"}), "", "SET_OBJECT answers nothing");
    expect(f.run({"2"}, "SET_OBJECT", {"SCENE*Alpha"}), "", "second editor");
    require(f.references["Alpha"] == 2, "every editor holds a reference of the scene (RENDERER_BASE::set_scene create_reference)");
    expect(f.attached.size() == 2 ? f.attached[0] + f.attached[1] : "?", "+Alpha+Alpha", "the engine is told a scene gets attached");
    expect(f.run({"1"}, "SET_OBJECT", {"SCENE*Beta"}), "", "switching the scene");
    require(f.references["Alpha"] == 1 && f.references["Beta"] == 1, "the old scene lost the reference, the new one has it");
    expect(f.run({"1"}, "SET_OBJECT"), "", "an empty argument clears the layer");
    require(f.references["Beta"] == 0 && f.pool.find(1)->scene().empty(), "cleared");
    // other layers
    expect(f.run({"1", "BACK_LAYER"}, "SET_OBJECT", {"SCENE*Alpha"}), "", "BACK_LAYER is layer 0");
    require(f.pool.find(1)->layers[0] == "Alpha" && f.references["Alpha"] == 2, "layer 0 holds the scene");
    expect(f.run({"1", "BACK_LAYER"}, "SET_OBJECT"), "", "cleared");
    expect(f.run({"1", "FRONT_LAYER"}, "SET_OBJECT"), "", "FRONT_LAYER is layer 12 and empty already");
    // CLOSE releases what the editor held
    f.run({"2"}, "CLOSE");
    require(f.references["Alpha"] == 0, "closing an editor releases its scene");
}

void test_default_camera() {
    Fixture f;
    f.run({}, "CREATE", {"SCENE"});
    expect(f.run({"1"}, "DEFAULT_CAMERA_GET"), "", "no scene: the empty answer");
    expect(f.run({"1", "OBJECT_TYPE"}, "GET"), "SCENE_EDITOR", "ON[SCENE_EDITOR::get_object_type 00647C30 = 57]");
    f.run({"1"}, "SET_OBJECT", {"SCENE*Alpha"});
    expect(f.run({"1"}, "DEFAULT_CAMERA_GET"), "1", "default_camera + 1");
    f.default_camera["Alpha"] = 3;
    expect(f.run({"1"}, "DEFAULT_CAMERA_GET"), "3", "another camera");
    f.run({"1"}, "SET_OBJECT", {"SCENE*Beta"});
    expect(f.run({"1"}, "DEFAULT_CAMERA_GET"), "MULTI", "default_camera + 1 <= 0 is the multi camera");
}

void test_window_commands() {
    Fixture f;
    f.run({}, "CREATE", {"SCENE"});
    expect(f.run({"1"}, "WINDOW_OPEN_ON_PARENT", {"0x2a", "600", "338"}), "1000", "the answer is the decimal window handle (sprintf %lu)");
    require(f.window_calls.back() == "open 42 600x338", "the parent is read as hexadecimal, then width and height");
    require(f.pool.find(1)->window == 1000 && f.pool.find(1)->window_type == 0, "no type word: the type stays");
    f.run({}, "CREATE", {"SCENE"});
    expect(f.run({"2"}, "WINDOW_OPEN_ON_PARENT", {"0x10", "10", "20", "SIDE"}), "1001", "second window");
    require(f.pool.find(2)->window_type == 2, "SIDE is window type 2");
    f.run({}, "CREATE", {"SCENE"});
    f.run({"3"}, "WINDOW_OPEN_ON_PARENT", {"0x10", "10", "20", "MAIN"});
    require(f.pool.find(3)->window_type == 1, "MAIN is window type 1");
    f.run({}, "CREATE", {"SCENE"});
    expect(f.run({"4"}, "WINDOW_OPEN_ON_PARENT", {"0x10", "10"}), "ERR WINDOW_OPEN_ON_PARENT needs windowID, width and height as argument", "too few arguments");
    expect(f.run({"4"}, "WINDOW_OPEN", {"10"}), "ERR WINDOW_OPEN needs width and height as argument", "WINDOW_OPEN needs two");
    f.windows_work = false;
    expect(f.run({"4"}, "WINDOW_OPEN_ON_PARENT", {"0x10", "10", "20"}), "ERR visual not possible", "a window that cannot be made");
    f.windows_work = true;
    expect(f.run({"1"}, "WINDOW_RESIZE", {"800", "450"}), "", "WINDOW_RESIZE answers nothing");
    require(f.window_calls.back() == "resize 1000 800x450" && f.pool.find(1)->width == 800, "the window was resized");
    f.window_calls.clear();
    f.run({"1"}, "WINDOW_RESIZE", {"800", "450"});
    require(f.window_calls.empty(), "the same size does not resize");
    expect(f.run({"1"}, "WINDOW_RESIZE", {"800"}), "ERR WINDOW_RESIZE needs width and height as argument", "WINDOW_RESIZE needs two");
    f.run({"1"}, "WINDOW_HIDE");
    f.run({"1"}, "WINDOW_SHOW");
    require(f.window_calls[0] == "hide 1000" && f.window_calls[1] == "show 1000", "show / hide");
    f.run({"1"}, "CLOSE");
    require(f.window_calls.back() == "close 1000", "CLOSE closes the window");
    expect(f.run({"2"}, "WINDOW_GET_ID"), "0x10", "WINDOW_GET_ID answers the parent as 0x%x");
}

void test_scene_editor_commands() {
    Fixture f;
    f.run({}, "CREATE", {"SCENE"});
    expect(f.run({"1"}, "SET_CAMERA", {"1", "1"}), "ERR cannot set camera without scene", "SET_CAMERA without a scene");
    expect(f.run({"1"}, "SET_CAMERA"), "ERR need camera number or FRONT, BACK, TOP, BOTTOM, LEFT, RIGHT or PERSPECTIVE as argument", "SET_CAMERA without argument");
    f.run({"1"}, "SET_OBJECT", {"SCENE*Alpha"});
    expect(f.run({"1"}, "SET_CAMERA", {"3", "1"}), "", "numbered camera");
    require(f.pool.find(1)->camera == 3 && f.pool.find(1)->view == "PERSPECTIVE", "render_camno = 3");
    expect(f.run({"1"}, "SET_CAMERA", {"TOP", "0"}), "", "named view");
    require(f.pool.find(1)->view == "TOP", "the view is TOP");
    expect(f.run({"1"}, "RESET_CAMERA", {"1"}), "", "RESET_CAMERA");
    expect(f.run({"1"}, "SET_KEY", {"1"}), "", "SET_KEY");
    expect(f.run({"1"}, "SET_KEY"), "ERR SET_KEY needs argument (0 or 1)", "SET_KEY needs an argument");
    require((f.pool.find(1)->flags & 2) != 0, "bit 2 is the key");
    // SCENE_EDITOR::SCENE_EDITOR 00647A00: editor_state = 36 = bounding box (4) + grid (0x20) in a new editor
    require(f.pool.find(1)->flags == (2u | 0x24u), "a new editor starts with editor_state 36");
    expect(f.run({"1", "GRID", "SIZE"}, "GET"), "100", "GRID SIZE GET: Viewingcamera::grid_size 100");
    expect(f.run({"1", "GRID", "SIZE"}, "SET", {"25"}), "", "GRID SIZE SET");
    expect(f.run({"1", "GRID", "SIZE"}, "GET"), "25", "GRID SIZE GET after SET");
    // the six Viewingcameras of SCENE_EDITOR (00647A00): SET_CAMERA FRONT .. BOTTOM picks viewing_camno, GRID*SIZE belongs to the current one, GRID HOME / RESET_CAMERA reset its view
    require(f.pool.find(1)->viewing_camno == 4 && f.pool.find(1)->side_view(), "TOP is viewing camera 4, a side view");
    f.run({"1"}, "SET_CAMERA", {"FRONT", "0"});
    require(f.pool.find(1)->viewing_camno == 0, "FRONT is viewing camera 0");
    expect(f.run({"1", "GRID", "SIZE"}, "GET"), "100", "the FRONT camera has its own grid size");
    f.run({"1"}, "SET_CAMERA", {"TOP", "0"});
    expect(f.run({"1", "GRID", "SIZE"}, "GET"), "25", "and the TOP camera kept 25");
    f.pool.find(1)->viewing[4].x = 70;
    f.pool.find(1)->viewing[4].top = 80;
    f.run({"1", "GRID"}, "HOME");
    require(f.pool.find(1)->viewing[4].x == 0 && f.pool.find(1)->viewing[4].top == 500 && f.pool.find(1)->viewing[4].grid_size == 25, "GRID HOME resets the view (Viewingcamera::reset), not the grid size");
    f.pool.find(1)->viewing[4].top = 80;
    f.run({"1"}, "RESET_CAMERA");
    require(f.pool.find(1)->viewing[4].top == 500, "RESET_CAMERA is the same reset");
    require(f.pool.find(1)->viewing[4].y == 0 && f.pool.find(1)->viewing[4].z == 0, "the reset puts the position to the origin (the view matrix does not use the 5000)");
    f.run({"1"}, "SET_CAMERA", {"1", "1"});
    require(!f.pool.find(1)->side_view() && f.pool.find(1)->camera == 1, "a numbered camera is not a side view");
    f.run({"1"}, "SET_CAMERA", {"TOP", "0"});
    f.run({"1"}, "SET_BB", {"0"});
    f.run({"1"}, "SET_BB", {"1"});
    f.run({"1"}, "SET_WIREFRAME", {"1"});
    f.run({"1"}, "SET_FILL", {"1"});
    require(f.pool.find(1)->flags == (2u | 4u | 1u | 0x100u | 0x20u), "key 2, bounding box 4, wireframe 1, fill 0x100, grid 0x20");
    f.run({"1"}, "SET_BB", {"0"});
    require((f.pool.find(1)->flags & 4) == 0, "cleared again");
    f.run({"1", "GRID", "SHOW"}, "SET", {"1"});
    expect(f.run({"1", "GRID", "SHOW"}, "GET"), "1", "GRID SHOW");
    expect(f.run({"1", "GRID", "SNAP"}, "GET"), "0", "GRID SNAP");
    expect(f.run({"1", "GRID", "SHOW"}, "BOGUS"), "ERR SHOW need command SET or GET", "GRID SHOW verb error");
    expect(f.run({"1"}, "SET_RAMPLE_AREA", {"0"}), "", "SET_RAMPLE_AREA");
    expect(f.run({"1"}, "SET_SAFE_AREA", {"1"}), "", "SET_SAFE_AREA");
    expect(f.run({"1"}, "GET_SAFE_AREA"), "1", "GET_SAFE_AREA");
    expect(f.run({"1"}, "GET_TITLE_AREA"), "0", "GET_TITLE_AREA");
    expect(f.run({"1"}, "SET_SAFE_AREA", {"1", "2"}), "ERR SET_SAFE_AREA needs one argument", "area command argument count");
    // HUD and CSC (RENDERER_BASE::renderbase_command 006375E0): run time editor state
    expect(f.run({"1", "HUD"}, "GET"), "", "no head up display at first");
    f.run({"1", "HUD"}, "SET", {"CAMERA"});
    expect(f.run({"1", "HUD"}, "GET"), "CAMERA ", "HUD SET CAMERA");
    require(f.pool.find(1)->hud == 1u, "the CAMERA word is bit 1");
    f.run({"1", "HUD"}, "SET", {});
    expect(f.run({"1", "HUD"}, "GET"), "", "HUD SET without a word clears it");
    expect(f.run({"1", "CSC"}, "GET"), "0", "no calibration marker at first");
    f.run({"1", "CSC"}, "SHOW");
    expect(f.run({"1", "CSC"}, "GET"), "1", "CSC SHOW");
    f.run({"1", "CSC"}, "HIDE");
    expect(f.run({"1", "CSC"}, "GET"), "0", "CSC HIDE");
    expect(f.run({"1"}, "STOP"), "ERR SCENEEDITOR: unknown command <STOP>", "the scene editor has no STOP (only the Unix GUI sends it)");
    expect(f.run({"1"}, "SET_PERFORMANCE", {"2"}), "", "SET_PERFORMANCE");
    expect(f.run({"1"}, "SET_PERFORMANCE"), "ERR SET_PERFORMANCE needs one argument", "SET_PERFORMANCE needs an argument");
    expect(f.run({"1"}, "DROP", {"1", "2"}).substr(0, 7), "PENDING", "picking is not reconstructed: said so, not faked");
    f.run({}, "CREATE", {"IMAGE"});
    expect(f.run({"2"}, "SET_OBJECT", {"SCENE*Alpha"}), "ERR unknown object", "an image editor holds images, not scenes");
}

// FONT_EDITOR::command 0047D890, GEOM_EDITOR::command 004B4440, IMAGE_EDITOR::command 005CED70 (src/object_editor_command.cpp)
void test_object_editors() {
    Fixture f;
    expect(f.run({}, "CREATE", {"FONT*pool/Fnt"}), "EDITOR*1", "create_editor with a font object");
    expect(f.run({}, "CREATE", {"GEOM*pool/Box"}), "EDITOR*2", "create_editor with a geometry object");
    expect(f.run({}, "CREATE", {"IMAGE*pool/Pic"}), "EDITOR*3", "create_editor with an image object");
    expect(f.run({}, "CREATE", {"FONT*pool/Missing"}), "ERR invalid location", "an unknown font: root_get_object_for_location finds nothing");
    expect(f.pool.find(1)->type + f.pool.find(2)->type + f.pool.find(3)->type, "FONTGEOMIMAGE", "the editor types");
    expect(f.pool.find(2)->object, "GEOM*pool/Box", "the editor holds its object");
    // the window: the answer is the window handle, the type word is not needed
    expect(f.run({"1"}, "WINDOW_OPEN_ON_PARENT", {"1a2b", "300", "200"}), "1000", "WINDOW_OPEN_ON_PARENT answers the window");
    require(f.window_calls.back() == "open 6699 300x200", "the window is a child of 0x1a2b: " + f.window_calls.back());
    expect(f.run({"1"}, "WINDOW_OPEN_ON_PARENT", {"1a2b", "300"}), "ERR WINDOW_OPEN_ON_PARENT needs windowID, width and height as argument", "too few arguments");
    expect(f.run({"2"}, "WINDOW_OPEN", {"64"}), "ERR WINDOW_OPEN needs width and height as argument", "WINDOW_OPEN needs two");
    expect(f.run({"2"}, "WINDOW_OPEN", {"64", "48"}), "1001", "WINDOW_OPEN");
    f.windows_work = false;
    expect(f.run({"3"}, "WINDOW_OPEN", {"64", "48"}), "ERR visual not possible", "no window can be made");
    f.windows_work = true;
    expect(f.run({"1"}, "WINDOW_RESIZE", {"320", "240"}), "", "WINDOW_RESIZE");
    require(f.window_calls.back() == "resize 1000 320x240", "the window is resized: " + f.window_calls.back());
    require(f.pool.find(1)->dirty, "a resized editor needs a new frame");
    // FONT_EDITOR: STRING / RESOLUTION / DRAW_STYLE
    auto& font = f.pool.find(1)->view_state;
    expect(std::to_string(font.resolution) + std::string(1, font.draw_mode), "2f", "FONT_EDITOR::FONT_EDITOR: resolution 2, draw mode 102 (FILLED)");
    expect(f.run({"1", "STRING"}, "SET", {"Hello", "World"}), "", "STRING SET");
    expect(font.text, "Hello World", "the whole argument text is the string");
    expect(f.run({"1", "STRING"}, "SET", {}), "", "an empty STRING SET");
    expect(font.text, " ", "an empty string is one blank (the 32 of the low word)");
    expect(f.run({"1", "RESOLUTION"}, "SET", {"4"}), "", "RESOLUTION SET");
    expect(std::to_string(font.resolution), "4", "the resolution");
    expect(f.run({"1", "RESOLUTION"}, "SET", {"6"}), "ERR RESOLUTION needs one argument between 0 and 5 incl.", "RESOLUTION above 5");
    expect(f.run({"1", "RESOLUTION"}, "SET", {"-1"}), "ERR RESOLUTION needs one argument between 0 and 5 incl.", "RESOLUTION below 0 (an unsigned compare)");
    expect(std::to_string(font.resolution), "4", "an invalid resolution changes nothing");
    expect(f.run({"1", "DRAW_STYLE"}, "SET", {"OUTLINE"}), "", "DRAW_STYLE OUTLINE");
    expect(std::string(1, font.draw_mode), "o", "outline is 111");
    expect(f.run({"1", "DRAW_STYLE"}, "SET", {"WIREFRAME"}), "", "DRAW_STYLE WIREFRAME");
    expect(std::string(1, font.draw_mode), "w", "wireframe is 119");
    expect(f.run({"1", "DRAW_STYLE"}, "SET", {"FILLED"}), "", "DRAW_STYLE FILLED");
    expect(f.run({"1", "DRAW_STYLE"}, "SET", {"DOTTED"}), "ERR DRAW_STYLE needs paramter FILLED, OUTLINE or WIREFRAME", "an unknown style (the engine's spelling)");
    expect(f.run({"1", "NOTHING"}, "SET", {"1"}), "", "an unknown location of the font editor does nothing");
    expect(f.run({"1"}, "DRAW_STYLE", {"FILLED"}), "ERR Fonteditor: need location", "no location");
    expect(f.run({"1"}, "SET_OBJECT", {"FONT*pool/Fnt"}), "", "SET_OBJECT is Editor::_command, before the location test");
    expect(f.run({"1"}, "SET_OBJECT", {"FONT*pool/Nope"}), "ERR unknown object", "SET_OBJECT of an unknown object");
    expect(f.run({"1"}, "SET_OBJECT", {"IMAGE*pool/Pic"}), "ERR unknown object", "SET_OBJECT of an object of another pool");
    expect(f.run({"1"}, "SET_OBJECT", {""}), "", "an empty argument clears the object");
    expect(f.pool.find(1)->object, "", "cleared");
    // GEOM_EDITOR: everything but the window and OBJECT_TYPE goes to Editor::_command, SET_OBJECT only with a location
    expect(f.run({"2"}, "SET_OBJECT", {"GEOM*pool/Box"}), "ERR Geometryeditor: need location", "GEOM_EDITOR::command reaches Editor::_command only with a location");
    expect(f.run({"2", "ANYTHING"}, "SET_OBJECT", {"GEOM*pool/Box"}), "", "with a location it does");
    expect(f.run({"2", "ANYTHING"}, "BOGUS"), "", "other verbs are ignored");
    // OBJECT_TYPE GET: ON[get_object_type()] (FONT_EDITOR 73, GEOM_EDITOR 74, IMAGE_EDITOR 75 of the table ?ON@@3PAPBDA)
    expect(f.run({"1", "OBJECT_TYPE"}, "GET"), "FONT_EDITOR", "ON[73]");
    expect(f.run({"2", "OBJECT_TYPE"}, "GET"), "GEOM_EDITOR", "ON[74]");
    expect(f.run({"3", "OBJECT_TYPE"}, "GET"), "IMAGE_EDITOR", "ON[75]");
    expect(f.run({"2", "OBJECT_TYPE"}, "SET"), "", "OBJECT_TYPE with another verb goes to Editor::_command, which ignores it");
    // IMAGE_EDITOR
    auto& image = f.pool.find(3)->view_state;
    expect(f.run({"3", "ZOOM"}, "SET", {"200"}), " ", "ZOOM SET answers a blank");
    expect(std::to_string(image.image_zoom), "2", "zoom = (int)(200 / 100.0)");
    expect(f.run({"3", "ZOOM"}, "SET", {"150"}), " ", "ZOOM SET 150");
    expect(std::to_string(image.image_zoom), "1", "the zoom is truncated");
    expect(f.run({"3", "ZOOM"}, "SET", {"9"}), "ERR Zoomfactor must be between 10 and 1000", "ZOOM below 10");
    expect(f.run({"3", "ZOOM"}, "SET", {"1001"}), "ERR Zoomfactor must be between 10 and 1000", "ZOOM above 1000");
    expect(f.run({"3", "ZOOM"}, "GET"), "ERR need command SET", "ZOOM needs SET");
    expect(f.run({"3", "MODE"}, "SET", {"CROP"}), " ", "MODE SET CROP");
    expect(std::to_string(image.image_mode), "3", "crop is mode 3");
    expect(f.run({"3", "MODE"}, "SET", {"SCALE"}), " ", "MODE SET SCALE");
    expect(std::to_string(image.image_mode), "1", "scale is mode 1");
    expect(f.run({"3", "MODE"}, "SET", {"STRETCH"}), " ", "MODE SET STRETCH");
    expect(std::to_string(image.image_mode), "2", "stretch is mode 2");
    expect(f.run({"3", "MODE"}, "SET", {"FLIP"}), " ", "MODE SET FLIP");
    expect(std::to_string(image.image_mode), "4", "flip is mode 4");
    expect(f.run({"3", "MODE"}, "SET", {"NONE"}), " ", "MODE SET NONE");
    expect(std::to_string(image.image_mode), "0", "none is mode 0");
    expect(f.run({"3", "MODE"}, "SET", {"SPIN"}), "ERR need parameter CROP, SCALE, STRETCH, FLIP or NONE", "an unknown mode");
    expect(f.run({"3", "MODE"}, "GET"), "ERR need command SET", "MODE needs SET");
    expect(f.run({"3", "MODE/CROP"}, "SET", {"1", "2", "3", "4"}), " ", "MODE/CROP SET");
    expect(std::to_string(image.crop_left) + std::to_string(image.crop_right) + std::to_string(image.crop_top) + std::to_string(image.crop_bottom), "1234", "left, right, top, bottom");
    expect(f.run({"3", "MODE/CROP"}, "SET", {"1", "2", "3"}), "ERR need left, right, top and bottom offset as arguments", "MODE/CROP needs four");
    expect(f.run({"3", "MODE/SCALE"}, "SET", {"64", "32"}), " ", "MODE/SCALE SET");
    expect(std::to_string(image.scale_x) + "x" + std::to_string(image.scale_y), "64x32", "the scale size");
    expect(f.run({"3", "MODE/SCALE"}, "SET", {"64"}), "ERR need width ans height arguments", "the engine's spelling");
    expect(f.run({"3", "MODE/STRETCH"}, "SET", {"10", "20"}), " ", "MODE/STRETCH SET");
    expect(std::to_string(image.stretch_x) + "x" + std::to_string(image.stretch_y), "10x20", "the stretch size");
    expect(f.run({"3", "VIEW"}, "SET", {"RGB"}), " ", "VIEW SET RGB of an RGBA image");
    expect(std::to_string(image.image_view), "1", "view 1 shows the colours");
    expect(f.run({"3", "VIEW"}, "SET", {"ALPHA"}), " ", "VIEW SET ALPHA of an RGBA image");
    expect(std::to_string(image.image_view), "2", "view 2 shows the alpha");
    expect(f.run({"3", "VIEW"}, "SET", {"GREEN"}), "ERR need argument RGB, or ALPHA", "an unknown view");
    expect(f.run({"3", "VIEW"}, "GET"), "ERR need command SET", "VIEW needs SET");
    expect(f.run({"3", "VIDEO"}, "SET", {"1"}), "ERR no Video available", "a pool image has no video source");
    expect(f.run({"3", "ELSEWHERE"}, "SET", {"1"}), "ERR invalid location", "an unknown location");
    expect(f.run({"3"}, "ZOOM", {"1"}), "ERR need location", "no location");
    expect(f.run({}, "CREATE", {"IMAGE*pool/Alpha"}), "EDITOR*4", "an alpha only image");
    expect(f.run({"4", "VIEW"}, "SET", {"RGB"}), "ERR can not view image in RGB", "an ALPHA image cannot be viewed as RGB (PICTURE::get_format - 6407 > 3)");
    expect(f.run({"4", "VIEW"}, "SET", {"ALPHA"}), " ", "but as alpha");
    expect(f.run({"3"}, "SET_OBJECT", {"IMAGE*pool/Alpha"}), "", "SET_OBJECT takes another image");
    expect(std::to_string(f.pool.find(3)->view_state.image_view), "0", "the view is chosen again when the first frame is made (IMAGE_EDITOR::set_object)");
    expect(f.run({"3"}, "CLOSE"), "", "CLOSE");
}

}  // namespace

// MATERIAL_EDITOR::command 005DC680: an editor created for a material object, its preview window, resize and SET_OBJECT; every other verb is accepted and ignored
void test_material_editor() {
    Fixture f;
    expect(f.run({}, "CREATE", {"MATERIAL*pool/Red"}), "EDITOR*1", "create_editor with an object of type MATERIAL");
    require(f.pool.find(1)->type == "MATERIAL" && f.pool.find(1)->object == "pool/Red", "a MATERIAL editor that shows the material");
    expect(f.run({}, "CREATE", {"MATERIAL*pool/Nope"}), "ERR invalid location", "a material that does not exist");
    expect(f.run({"1"}, "WINDOW_OPEN_ON_PARENT", {"0x2a", "160", "120"}), "1000", "the answer is the decimal window handle");
    require(f.window_calls.back() == "open 42 160x120", "the parent is hexadecimal, then width and height");
    expect(f.run({"1"}, "WINDOW_OPEN_ON_PARENT", {"0x10", "10"}), "ERR WINDOW_OPEN_ON_PARENT needs windowID, width and height as argument", "too few arguments");
    expect(f.run({"1"}, "WINDOW_OPEN", {"10"}), "ERR WINDOW_OPEN needs width and height as argument", "WINDOW_OPEN needs two");
    expect(f.run({"1"}, "WINDOW_OPEN", {"64", "48"}), "1001", "WINDOW_OPEN without a parent");
    require(f.window_calls.back() == "open 0 64x48", "no parent window");
    f.windows_work = false;
    expect(f.run({"1"}, "WINDOW_OPEN", {"64", "48"}), "ERR visual not possible", "a window that cannot be made");
    f.windows_work = true;
    expect(f.run({"1"}, "WINDOW_RESIZE", {"200", "100"}), "", "WINDOW_RESIZE answers nothing");
    require(f.window_calls.back() == "resize 1001 200x100", "the preview window was resized");
    expect(f.run({"1"}, "WINDOW_RESIZE", {"200"}), "ERR WINDOW_RESIZE needs width and height as argument", "WINDOW_RESIZE needs two");
    expect(f.run({"1"}, "SET_OBJECT", {"MATERIAL*pool/Nope"}), "ERR unknown object", "SET_OBJECT of an unknown material");
    expect(f.run({"1"}, "SET_OBJECT", {"MATERIAL*pool/Red"}), "", "SET_OBJECT answers nothing");
    expect(f.run({"1", "OBJECT_TYPE"}, "GET"), "MATERIAL_EDITOR", "ON[MATERIAL_EDITOR::get_object_type 005DC2C0 = 72]");
    expect(f.run({"1"}, "SET_OBJECT"), "", "an empty argument clears the object");
    require(f.pool.find(1)->object.empty(), "cleared");
    expect(f.run({"1"}, "REDRAW"), "", "other verbs are accepted and ignored");
}

int main() {
    try {
        test_material_editor();
        test_create_close_info();
        test_set_object_and_references();
        test_default_camera();
        test_window_commands();
        test_scene_editor_commands();
        test_object_editors();
    } catch (const std::exception& e) {
        std::cerr << "editor pool test failed: " << e.what() << "\n";
        return 1;
    }
    std::cout << "editor pool tests passed\n";
    return 0;
}
