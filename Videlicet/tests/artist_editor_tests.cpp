#include <optional>
#include <functional>
#include <array>
// The engine side of opening a scene in the Artist UI (docs/ARTIST_SCENE_OPEN.md): the GUI queue's EDITOR / SCENE / TREE / container commands run against a synthetic
// scene in a temporary pool, the document session behind the editors, undo with its answer, SAVE to the save root and the refusals around it. Expected texts come from the
// decompiled formats (SCENETREE::get_nodes_loop 00657B60, CONTAINER::command DATA / PROPERTIES 0057B9D0, TRANSFORMATION::command DATA 006767B0, UNDOREDO::do_undo_redo
// 00678B70), not from the engine's own output.
#include "videlicet/icon.hpp"
#include "videlicet/plugin_census.hpp"
#include "videlicet/plugin_registry.hpp"
#include "videlicet/scene_edit.hpp"
#include "videlicet/scene_save.hpp"
#include "videlicet/viz_engine.hpp"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <cmath>
#include <cstring>
#include <sstream>
#include <stdexcept>

using namespace videlicet;
namespace fs = std::filesystem;

namespace {

void require(bool ok, const std::string& what) {
    if (!ok) throw std::runtime_error(what);
}
void expect(const std::string& actual, const std::string& wanted, const std::string& what) {
    if (actual != wanted) throw std::runtime_error(what + ": got <" + actual + "> wanted <" + wanted + ">");
}
std::string read_text(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    require(in.good(), "cannot read " + path.string());
    return std::string((std::istreambuf_iterator<char>(in)), {});
}

const fs::path root = fs::temp_directory_path() / "videlicet_artist_editor_tests";

// a scene with a small tree made by the A2 editor: Top { Mid { Leaf (alpha 50, position 3 4 5) } , Side }
void make_scene(bool with_rectangle = false) {
    fs::remove_all(root);
    fs::create_directories(root / "data" / "scene");
    fs::create_directories(root / "save");
    const std::string cfg = read_text(fs::path(VIDELICET_SCENE_EDIT_DATA) / "viz_cfg_hd.txt");
    {
        fs::create_directories(root / "cfg");
        std::ofstream out(root / "cfg" / "VIZ.cfg", std::ios::binary);
        out << cfg;
    }
    auto ed = scene_edit::SceneEditor::new_scene(scene_edit::SceneConfig::from_viz_cfg(cfg), "Test");
    ed.execute("SCENE*Test*TREE ADD");                     // 1
    ed.execute("SCENE*Test*TREE*1*NAME SET Top");
    ed.execute("SCENE*Test*TREE*1 ADD RIGHT");             // 1/1
    ed.execute("SCENE*Test*TREE*1/1*NAME SET Mid");
    ed.execute("SCENE*Test*TREE*1/1 ADD RIGHT");           // 1/1/1
    ed.execute("SCENE*Test*TREE*1/1/1*NAME SET Leaf");
    ed.execute("SCENE*Test*TREE*1/1 ADD BOTTOM");          // 1/2
    ed.execute("SCENE*Test*TREE*1/2*NAME SET Side");
    ed.execute("SCENE*Test*TREE*1/1/1*ALPHA SET");
    ed.execute("SCENE*Test*TREE*1/1/1*ALPHA*ALPHA SET 50");
    ed.execute("SCENE*Test*TREE*1/1/1*TRANSFORMATION*POSITION SET 3 4 5");
    // with_rectangle: Mid holds a 100 x 50 Rectangle (geometry plugin), a projected box with a real extent for the screen commands
    if (with_rectangle) {
        ed.set_plugin_catalog([](std::string_view kind, std::string_view name) -> std::optional<scene_edit::PluginSchema> {
            if (kind != "GEOM" || name != "Rectangle") return std::nullopt;
            scene_edit::PluginSchema schema;
            schema.name = "Rectangle";
            doc::PluginParameter w, h;
            w.name = "width";
            w.type = 1;
            const float wv = 100.0f, hv = 50.0f;
            std::memcpy(&w.scalar, &wv, 4);
            h.name = "height";
            h.type = 1;
            std::memcpy(&h.scalar, &hv, 4);
            schema.parameters = {w, h};
            return schema;
        });
        ed.execute("SCENE*Test*TREE*1/1*GEOM SET BUILT_IN*GEOM*Rectangle");
    }
    scene_save::save_scene_file(root / "data" / "scene" / "Test.peak", ed.document(), scene_edit::scene_file_header(1, 0));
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

// the answer of numbered command `number` (the text after "<n> "), or "(missing)"
std::string answer_of(const std::vector<std::string>& out, int number) {
    const std::string prefix = std::to_string(number) + " ";
    for (const auto& line : out)
        if (line.rfind(prefix, 0) == 0) return line.substr(prefix.size());
    return "(missing)";
}

// The editor's icon drawing is VidelicetArtist's (EngineOptions::editor_graphics, docs/SPLIT.md there): a stand-in of the icon size Scenepool::create_icon uses (153 x 115) shows
// that the engine asks for the icon and writes it beside the saved object (Pool::save_to_database); the pixels are tested in VidelicetArtist (artist_gl_unit).
int icons_drawn = 0;
runtime::Icon stand_in_icon(unsigned width, unsigned height) {
    ++icons_drawn;
    return runtime::Icon::from_rgb(width, height, std::vector<std::uint8_t>(std::size_t(width) * height * 3, 77));
}
viz::EngineOptions options(bool with_windows) {
    viz::EngineOptions o;
    o.editor_graphics.scene_icon = [](const scene::Scene&, const std::filesystem::path&, double) {return stand_in_icon(153, 115);};
    o.editor_graphics.geometry_icon = [](const scene::Scene&, const std::filesystem::path&) {return stand_in_icon(64, 64);};
    o.pool = root / "data";
    o.config_directory = root / "cfg";
    o.save_root = root / "save";
    if (with_windows) {
        static std::uintptr_t next = 500;
        o.editor_windows.open = [](std::uintptr_t, int, int) { return next++; };
    }
    return o;
}

void test_open_scene_protocol() {
    make_scene(true);
    viz::Engine engine(options(true));
    auto out = run_gui(engine, {
        "1 EDITOR CREATE SCENE", "2 EDITOR CREATE SCENE", "3 EDITOR CREATE BOGUS",
        "4 EDITOR*1 WINDOW_OPEN_ON_PARENT 0x10 600 338 MAIN",
        "5 SCENE*Test LOAD",
        "-1 EDITOR*1 SET_OBJECT SCENE*Test", "-1 EDITOR*2 SET_OBJECT SCENE*Test",
        "6 EDITOR*1 DEFAULT_CAMERA_GET",
        "7 SCENE*Test*TREE GET",
        "8 SCENE*Test*TREE*1/1 GET",
        "9 SCENE*Test*DEFAULT_CAMERA GET",
    });
    expect(answer_of(out, 1), "EDITOR*1", "first editor");
    expect(answer_of(out, 2), "EDITOR*2", "second editor");
    expect(answer_of(out, 3), "ERROR <3 EDITOR CREATE BOGUS > : invalid location", "unknown editor type");
    expect(answer_of(out, 4), "500", "window handle from the host callback");
    expect(answer_of(out, 5), "1", "scene loaded");
    expect(answer_of(out, 6), "1", "default camera");
    // the editor ids of the session start at the engine's object counter; the tree answer carries them
    const auto tree = answer_of(out, 7);
    const std::string names = " {1 ";
    require(tree.rfind(" {1 ", 0) == 0, "tree starts with the root path: " + tree);
    // " {<path> <number> <name>[ open]}" per container in pre order: names and paths in order
    std::vector<std::string> paths, labels;
    {
        std::size_t at = 0;
        while ((at = tree.find(" {", at)) != std::string::npos) {
            const auto end = tree.find('}', at);
            std::istringstream item(tree.substr(at + 2, end - at - 2));
            std::string path, number, name;
            item >> path >> number >> name;
            paths.push_back(path);
            labels.push_back(name);
            at = end;
        }
    }
    require(paths == (std::vector<std::string>{"1", "1/1", "1/1/1", "1/2"}) && labels == (std::vector<std::string>{"Top", "Mid", "Leaf", "Side"}), "tree order and names: " + tree);
    require(tree.find("Top 1}") != std::string::npos && tree.find("Mid 1}") != std::string::npos && tree.find("Leaf}") != std::string::npos && tree.find("Side}") != std::string::npos,
            "containers with children carry the open flag, leaves do not: " + tree);
    expect(answer_of(out, 9), "1", "SCENE DEFAULT_CAMERA GET through the document");
    const std::string sub = answer_of(out, 8);
    require(sub.rfind(" {1/1 ", 0) == 0 && sub.find("Leaf") != std::string::npos && sub.find("Side") != std::string::npos && sub.find("Top") == std::string::npos,
            "TREE*<node> GET lists the node, its subtree and its later siblings: " + sub);
    // container numbers: the #n of the tree answer address the document
    std::istringstream leaf_item(tree.substr(tree.find("{1/1/1 ") + 1));
    std::string leaf_path, leaf_number;
    leaf_item >> leaf_path >> leaf_number;
    const std::string leaf = "#" + leaf_number;
    out = run_gui(engine, {
        "10 " + leaf + "*DATA GET", "11 " + leaf + "*PROPERTIES GET", "12 " + leaf + "*ALPHA*ALPHA GET", "13 " + leaf + "*TRANSFORMATION GET",
        "14 " + leaf + "*TRANSFORMATION*DATA GET", "15 SCENE*Test*TREE*" + leaf + "*NAME GET", "16 SCENE*Test*TREE*#999999999*NAME GET",
        "17 SCENE*Test*TARGA3200*NUMBER_TARGA_TARGETS GET", "18 SCENE*Test*TARGA3200*CHANNEL*2*DATA GET", "19 SCENE*Test*CLIPPER3*ACTIVE GET", "20 SCENE*Test*CLIPPER1*DATA GET",
        "21 SCENE*Test*AUDIO*CHANNEL*1*DATA GET", "22 SCENE*Test*STAGE*DIRECTOR_DATA GET", "23 IMAGE GET_BUILT_IN",
    });
    expect(answer_of(out, 10), "Leaf 1 0 SCENE*Test*TREE*" + leaf + "*TRANSFORMATION SCENE*Test*TREE*" + leaf + "*ALPHA ", "DATA GET: name, active, locked, then the global locations of the objects");
    expect(answer_of(out, 11), " TRANSFORMATION ALPHA ", "PROPERTIES GET");
    expect(answer_of(out, 12), "50.000000", "alpha in percent");
    expect(answer_of(out, 13), "SCENE*Test*TREE*" + leaf + "*TRANSFORMATION", "TRANSFORMATION GET answers its global location");
    // the screen part: get_screen_data of the empty container (its box is the origin) through a new scene's camera (eye z 500, fov 45) at the 720 x 576 output:
    // (3, 4, 5) lands 1.404 px per unit right of and above the centre, y counted from the top; active, no texture: OK
    expect(answer_of(out, 14), "3.000000 4.000000 5.000000 -0.000000 -0.000000 -0.000000 0.000000 0.000000 0.000000 0.0 0.0 0.0 1.000000 1.000000 1.000000 0 NONE XY 364.213898 282.381470 0.000000 0.000000 OK",
           "TRANSFORMATION DATA GET (the centre is printed as -0.0 - center, which is -0.000000 for 0; CONTAINER::CONTAINER leaves billboard_axis 2 = XY)");
    {
        const std::string t = "SCENE*Test*TREE*" + leaf + "*TRANSFORMATION";
        const auto screen = run_gui(engine, {"40 " + t + "*SCREEN_POSITION GET", "41 " + t + "*FULL_2D_SCREEN_DATA GET", "42 " + t + "*SCREEN_SIZE GET",
                                             "43 " + t + "*SCREEN_SIZE SET 10 10", "44 " + t + "*SCALING GET", "45 " + t + "*SCREEN_POSITION SET 400 300",
                                             "46 " + t + "*SCREEN_POSITION GET", "47 " + t + "*POSITION GET", "48 " + leaf + "*ACTIVE SET 0", "49 " + t + "*DATA GET"});
        expect(answer_of(screen, 40), "364.213898 282.381470 1", "SCREEN_POSITION GET (get_screen_position 006761E0)");
        expect(answer_of(screen, 41), "364.2 282.4 0.0 0.0", "FULL_2D_SCREEN_DATA GET: centre and extent, %.1f");
        expect(answer_of(screen, 42), "0.000000 0.000000 1", "SCREEN_SIZE GET of an empty box");
        expect(answer_of(screen, 44), "1.000000 1.000000 1.000000", "SCREEN_SIZE SET of a zero size changes nothing");
        std::istringstream moved(answer_of(screen, 46));
        double x = 0, y = 0;
        int ok = 0;
        moved >> x >> y >> ok;
        require(ok == 1 && std::fabs(x - 400) < 0.01 && std::fabs(y - 300) < 0.01, "SCREEN_POSITION SET 400 300 moves the container there: " + answer_of(screen, 46));
        require(answer_of(screen, 47) != "3.000000 4.000000 5.000000", "the position changed: " + answer_of(screen, 47));
        require(answer_of(screen, 49).size() > 8 && answer_of(screen, 49).compare(answer_of(screen, 49).size() - 8, 8, " INVALID") == 0,
                "DATA GET of an inactive container ends INVALID: " + answer_of(screen, 49));
    }
    {
        // Mid's subtree box is its 100 x 50 rectangle (plus Leaf's empty box at 3 4 5 inside it): get_screen_data(bForce false) answers the left top corner, bForce true the
        // centre of the extent (FULL_2D_SCREEN_DATA, "%.1f"); both report the same size for an axis-aligned rectangle
        std::istringstream mid_item(tree.substr(tree.find("{1/1 ") + 1));
        std::string mid_path, mid_number;
        mid_item >> mid_path >> mid_number;
        const std::string t = "SCENE*Test*TREE*#" + mid_number + "*TRANSFORMATION";
        const auto screen = run_gui(engine, {"50 " + t + "*SCREEN_POSITION GET", "51 " + t + "*FULL_2D_SCREEN_DATA GET", "52 " + t + "*SCREEN_SIZE GET"});
        double px = 0, py = 0, fx = 0, fy = 0, fw = 0, fh = 0, sw = 0, sh = 0;
        int ok = 0, sok = 0;
        std::istringstream(answer_of(screen, 50)) >> px >> py >> ok;
        std::istringstream(answer_of(screen, 51)) >> fx >> fy >> fw >> fh;
        std::istringstream(answer_of(screen, 52)) >> sw >> sh >> sok;
        require(ok == 1 && sok == 1 && sw > 50 && sh > 25, "the rectangle has a screen box: " + answer_of(screen, 50) + " / " + answer_of(screen, 52));
        require(std::fabs(fw - sw) < 0.06 && std::fabs(fh - sh) < 0.06, "FULL_2D extent = SCREEN_SIZE of the rectangle: " + answer_of(screen, 51) + " / " + answer_of(screen, 52));
        require(std::fabs(fx - (px + sw / 2)) < 0.06 && std::fabs(fy - (py + sh / 2)) < 0.06,
                "FULL_2D is the centre, SCREEN_POSITION the left top corner: " + answer_of(screen, 51) + " / " + answer_of(screen, 50));
    }
    expect(answer_of(out, 15), "Leaf", "NAME GET");
    require(answer_of(out, 16).find("invalid") != std::string::npos || answer_of(out, 16).find("ERROR") != std::string::npos, "an unknown container number is an error");
    expect(answer_of(out, 17), "2", "NUMBER_TARGA_TARGETS: both graphics targets are TARGA3200 in a new scene, no channel is");
    expect(answer_of(out, 18).substr(0, 20), "1 INACTIVE 0.000000 ", "Targa channel data starts with the id and the target word");
    expect(answer_of(out, 19), "0 ", "CLIPPER ACTIVE GET keeps the trailing blank of its sprintf");
    expect(answer_of(out, 20), "0.000000 0.000000 0.000000 0.000000 0.000000 0.000000 0", "CLIPPER DATA GET");
    require(answer_of(out, 21).back() == '\n', "SoundChannel DATA GET ends with a line feed");
    expect(answer_of(out, 22), "{ #500342 Default } ", "DIRECTOR_DATA (stage numbers start 500000 above the document's: docs/OBJECT_MODEL.md \"Numbers\")");
    expect(answer_of(out, 23), "BUILT_IN*IMAGE*VIDEO1 BUILT_IN*IMAGE*VIDEO2 BUILT_IN*IMAGE*VIDEO3 BUILT_IN*IMAGE*VIDEO4 BUILT_IN*IMAGE*Dynamic ", "the four video inputs (Videomanager::Get_No_Channels is 4), then the dynamic image of this cfg");
}

void test_edit_undo_save() {
    make_scene();
    viz::Engine engine(options(false));
    auto out = run_gui(engine, {"1 EDITOR CREATE SCENE", "2 SCENE*Test LOAD", "-1 EDITOR*1 SET_OBJECT SCENE*Test", "3 SCENE*Test*TREE GET"});
    const auto tree = answer_of(out, 3);
    std::istringstream item(tree.substr(tree.find("{1/1/1 ") + 1));
    std::string path, number;
    item >> path >> number;
    const std::string leaf = "#" + number;
    // one user action: REMEMBER_START, the edit, REMEMBER_END (undo_functions.itk)
    out = run_gui(engine, {"-1 MAIN*UNDOREDO INITIALIZE", "4 MAIN*UNDOREDO*STATE GET", "-1 MAIN*UNDOREDO REMEMBER_START " + leaf + " &<Alpha", "-1 " + leaf + "*ALPHA*ALPHA SET 80",
                           "-1 MAIN*UNDOREDO REMEMBER_END", "5 " + leaf + "*ALPHA*ALPHA GET", "6 MAIN*UNDOREDO*STATE GET"});
    expect(answer_of(out, 4), "0 0 {} {}", "no steps after INITIALIZE");
    expect(answer_of(out, 5), "80.000001", "the edit changed the document (alpha is a float: 0.8f * 100 prints 80.000001)");
    expect(answer_of(out, 6), "1 0 {Alpha} {}", "one undo step with its info text");
    const auto document = engine.edited_scene_payload("Test");
    require(!document.empty(), "the engine exposes the edited document");
    const auto edited = scene_save::parse_scene(document);
    require(edited.tree.roots[0].children[0].children[0].children.empty() && edited.tree.roots[0].children[0].children[0].container.alpha->object.alpha > 0.79f, "payload carries alpha 0.8");
    out = run_gui(engine, {"7 MAIN*UNDOREDO UNDO", "8 " + leaf + "*ALPHA*ALPHA GET", "9 MAIN*UNDOREDO*STATE GET", "10 MAIN*UNDOREDO REDO", "11 " + leaf + "*ALPHA*ALPHA GET"});
    expect(answer_of(out, 7), "{ CONTAINER SCENE*Test*TREE*" + leaf + " } ", "UNDO answers the remembered objects, which undo_update_editor needs to refresh the editors");
    expect(answer_of(out, 8), "50.000000", "undone");
    expect(answer_of(out, 9), "0 1 {} {Alpha}", "one redo step");
    expect(answer_of(out, 10), "{ CONTAINER SCENE*Test*TREE*" + leaf + " } ", "REDO answers the objects too");
    expect(answer_of(out, 11), "80.000001", "redone");
    // SAVE writes only below the save root
    out = run_gui(engine, {"12 SCENE*Test SAVE", "13 SCENE*Test EXIST", "14 SCENE*Nope EXIST", "15 SCENE*Nope SAVE"});
    require(fs::exists(root / "save" / "scene" / "Test.peak"), "SAVE wrote the scene into the save root: " + answer_of(out, 12));
    bool announced = false;
    for (const auto& line : out) announced = announced || line == "0 ICON_CHANGED SCENE*Test";
    require(announced, "SAVE tells the GUI that the icon changed (command_cb)");
    expect(answer_of(out, 13), "1", "EXIST of the pool file");
    expect(answer_of(out, 14), "0", "EXIST of a missing scene");
    expect(answer_of(out, 15), "ERROR <15 SCENE*Nope SAVE > : Unknown SCENE: Nope", "SAVE of a scene that is not loaded");
    std::ifstream saved(root / "save" / "scene" / "Test.peak", std::ios::binary);
    const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(saved)), {});
    const auto reloaded = scene_save::load_scene_file(bytes);
    require(reloaded.scene.tree.roots[0].children[0].children[0].container.alpha->object.alpha > 0.79f, "the saved file reloads with the edited alpha");
    // the original pool file was not touched
    const auto original = scene_save::load_scene_file(std::vector<std::uint8_t>(std::istreambuf_iterator<char>(*std::make_unique<std::ifstream>(root / "data" / "scene" / "Test.peak", std::ios::binary)), {}));
    require(original.scene.tree.roots[0].children[0].children[0].container.alpha->object.alpha < 0.51f, "the pool file still holds alpha 0.5");
}

// PARAM field 17 (plugin_catalog_build.py): `cfg:<key>` = a default the plugin reads from VIZ.cfg when it registers (CWMClient's texture size: CONFIGURATION_DATA::
// getMapServerParameters 0055CEF0), `1` = items built at run time (DataObject's type list)
void test_plugin_catalog_configured() {
    make_scene();
    const auto cfg = root / "cfg_ms";
    std::filesystem::create_directories(cfg);
    {
        std::ofstream out(cfg / "VIZ.cfg", std::ios::binary);
        out << "SECTION MAP_SERVER\nMapServerDefaultImageWidth = 640\nMapServerDefaultImageHeight = 300.7\n";
    }
    {
        std::ofstream(cfg / "types.dp", std::ios::binary) << "// comment\nZeta = { int a; };\nAlpha = { string s; };\n";
        std::ofstream(cfg / "DataPool.ini", std::ios::binary) << "# Nof_Extra_Types=7\nnof_extra_types = 2\n";
    }
    {
        std::ofstream out(root / "plugins_cfg.txt", std::ios::binary);
        out << "PLUGIN\tCwm\t2\tMaps\t0\t0\t0\n"
               "PARAM\t2\t0\ttextureWidth\tW\t0\t4\t4096\t0\t0\t0\t\t\t\t\t12\tcfg:MapServerDefaultImageWidth\n"
               "PARAM\t2\t0\ttextureHeight\tH\t0\t4\t4096\t0\t0\t0\t\t\t\t\t16\tcfg:MapServerDefaultImageHeight\n"
               "PLUGIN\tTyped\t2\tData\t0\t0\t0\n"
               "PARAM\t12\t0\tType\tType\t0\t0\t0\t400\t80\t0\t\t\t\t\t0\t1\n"
               "PARAM\t1\t0\tSpeed\tSpeed\t0.5\t0\t1\t0\t0\t0\t\t\t\t\t4\n"
               "PLUGIN\tSoftClip\t2\tTexture\t0\t0\t0\n"
               "PARAM\t2\t0\tpreferred_cpu\tPreferred CPU (0 = Any)\t0\t0\t0\t0\t0\t0\t\t\t\t\t0\tsys:cpus\n"
               "PLUGIN\tDpTyped\t2\tData\t0\t0\t0\n"
               "PARAM\t12\t0\tType\tType\t0\t0\t0\t400\t80\t0\t\t\t\t\t0\tdp:types\n";
    }
    auto o = options(false);
    o.config_directory = cfg;
    o.plugin_catalog = root / "plugins_cfg.txt";
    viz::Engine engine(o);
    auto out = run_gui(engine, {"1 BUILT_IN*FUNCTION*Cwm*PARAMETER GET", "2 BUILT_IN*FUNCTION*Typed*PARAMETER GET", "3 BUILT_IN*FUNCTION*DpTyped*PARAMETER GET"});
    // SoftClip's preferred_cpu: the maximum is the machine's processor count (GetSystemInfo dwNumberOfProcessors)
    expect(answer_of(run_gui(engine, {"5 BUILT_IN*FUNCTION*SoftClip*PARAMETER GET"}), 5),
           "{ \"preferred_cpu\" \"Preferred CPU (0 = Any)\" INT 0 0 " + std::to_string(videlicet::plugins::Registry::processor_count()) + "} ", "a maximum from the machine");
    // the DataPool types sorted by name, then DataPool.ini's Nof_Extra_Types (a commented line does not count) as Extra_Type_<n>
    expect(answer_of(out, 3), "{ \"Type\" \"Type\" LIST 0 400 80 \"Alpha\" \"Zeta\" \"Extra_Type_0\" \"Extra_Type_1\" } ", "a list of the DataPool types");
    expect(answer_of(out, 1), "{ \"textureWidth\" \"W\" INT 640 4 4096} { \"textureHeight\" \"H\" INT 300 4 4096} ", "defaults from SECTION MAP_SERVER (the height through atof, truncated)");
    require(answer_of(out, 2).find("built at run time") != std::string::npos, "a list whose items are built at run time is not answered: " + answer_of(out, 2));
    // no *.dp file: DataObject::onInit's "OBJECT TYPES NOT DEFINED"
    o.config_directory = root / "cfg";
    viz::Engine bare(o);
    expect(answer_of(run_gui(bare, {"4 BUILT_IN*FUNCTION*DpTyped*PARAMETER GET"}), 4), "{ \"Type\" \"Type\" LIST 0 400 80 \"OBJECT TYPES NOT DEFINED\" } ", "no DataPool types");
}

void test_plugin_catalog() {
    make_scene();
    {
        std::ofstream out(root / "plugins.txt", std::ios::binary);
        out << "PLUGIN\tDemo\t2\tTools\t0\n"
               "PARAM\t1\t0\tSpeed\tSpeed\t0.5\t-1\t100\t0\t0\t0\t\t\t\t\n"
               "PARAM\t5\t0\tAxis\tAxis\t1\t0\t0\t0\t0\t0\t\t\t\tX\x1f"
               "Y\n"
               "PLUGIN\tSceneOnly\t4\t\t0\n"
               "PLUGIN\tGeo\t1\t\t1\n"
               "PARAM\t2\t0\tN\tN\t3\t0\t9\t0\t0\t0\t\t\t\t\n"
               "PLUGIN\tShade\t8\t\t0\n"
               "PLUGIN\tDyn\t2\tTools\t0\t1\n"
               "PLUGIN\tGuiy\t2\tTools\t0\t0\t1\n"
               "PLUGIN\tStopped\t2\tTools\t0\t0\t0\n"  // plugin-gui: the rules of its PLUGIN_GUI_STATUS could not be extracted
               "GUISTOP\tvirtual call on the plugin object\n"
               "PLUGIN\tRuled\t2\tTools\t0\t0\t0\n"  // plugin-gui: the GUI status rules of PLUGIN_GUI_STATUS (plugin_gui_status.hpp): Amount is shown while On is set
               "PARAM\t3\t0\tOn\tOn\t0\t0\t1\t0\t0\t0\t\t\t\t\t0\n"
               "PARAM\t1\t0\tAmount\tAmount\t5\t0\t10\t0\t0\t0\t\t\t\t\t4\n"
               "GUI\tshow\tAmount\t(i 0)\t\n";
    }
    auto o = options(false);
    o.plugin_catalog = root / "plugins.txt";
    viz::Engine engine(o);
    auto out = run_gui(engine, {"1 FUNCTION GET_BUILT_IN", "2 FUNCTION GET_BUILT_IN PLUGINTYPE_SCENE", "3 BUILT_IN*FUNCTION*Demo*PARAMETER GET", "4 BUILT_IN*FUNCTION*Nope*PARAMETER GET",
                                "5 BUILT_IN*GEOM*Geo*PARAMETER GET", "6 GEOM GET_BUILT_IN", "7 SHADER GET_BUILT_IN", "8 FUNCTION GET_BUILT_IN PLUGINTYPE_BOGUS", "16 BUILT_IN*FUNCTION*Dyn*PARAMETER GET",
                                "9 EDITOR CREATE SCENE", "10 SCENE*Test LOAD", "-1 EDITOR*1 SET_OBJECT SCENE*Test", "11 SCENE*Test*TREE GET", "21 FUNCTION GET_BUILT_IN_GROUPS", "22 FUNCTION GET_BUILT_IN_GROUPS PLUGINTYPE_SCENE",
                                "23 SHADER GET_BUILT_IN_GROUPS", "24 SHADER NOPE", "25 FUNCTION GET_BUILT_IN_GROUPS PLUGINTYPE_BOGUS"});
    // the registered ones first (an incomplete one by name), then the census names that have no registration (as the list is without a catalog)
    std::string census_tail;
    for (const auto& known : videlicet::census::plugin_statuses()) census_tail += " BUILT_IN*FUNCTION*" + std::string(known.name);
    require(!census_tail.empty(), "the census has function plugins");
    expect(answer_of(out, 1), " BUILT_IN*FUNCTION*Demo BUILT_IN*FUNCTION*Dyn BUILT_IN*FUNCTION*Guiy BUILT_IN*FUNCTION*Stopped BUILT_IN*FUNCTION*Ruled" + census_tail, "function plugins of the catalog (container type), an incomplete one by name, then the census");
    const auto first_census = std::string(videlicet::census::plugin_statuses().front().name);
    const auto census_out = run_gui(engine, {"17 BUILT_IN*FUNCTION*" + first_census + "*PARAMETER GET"});
    require(answer_of(census_out, 17).find("no registration was extracted") != std::string::npos, "a census plugin without a registration is not answered: " + answer_of(census_out, 17));
    require(answer_of(out, 16).find("could not be extracted") != std::string::npos, "an incomplete registration is not answered: " + answer_of(out, 16));
    expect(answer_of(out, 2), " BUILT_IN*FUNCTION*SceneOnly", "scene function plugins");
    expect(answer_of(out, 3), "{ \"Speed\" \"Speed\" FLOAT 0.500000 -1.000000 100.000000} { \"Axis\" \"Axis\" RADIO 1 \"X\" \"Y\" } ", "PARAMETER GET");
    expect(answer_of(out, 4), "ERROR <4 BUILT_IN*FUNCTION*Nope*PARAMETER GET > : unknown plugin", "an unregistered plugin");
    expect(answer_of(out, 5), "{ \"N\" \"N\" INT 3 0 9} USE_LOD", "a geometry plugin that uses LOD");
    expect(answer_of(out, 6), "BUILT_IN*GEOM*TEXT BUILT_IN*GEOM*CLOCK BUILT_IN*GEOM*POLYGON BUILT_IN*GEOM*Geo", "geometry plugins after the three built-in objects");
    expect(answer_of(out, 7), " BUILT_IN*SHADER*Shade", "shader plugins");
    expect(answer_of(out, 8), "ERROR <8 FUNCTION GET_BUILT_IN PLUGINTYPE_BOGUS > : FUNCTION got wrong argument", "unknown plugin type");
    // GET_BUILT_IN_GROUPS (FUNCTIONMANAGER::command 005C6410, SHADERMANAGER::command 00479BB0): " { BUILT_IN*<kind>*<name> <folder> } " per plugin of the type
    std::string group_tail;
    for (const auto& known : videlicet::census::plugin_statuses()) group_tail += " { BUILT_IN*FUNCTION*" + std::string(known.name) + "  } ";
    expect(answer_of(out, 21), " { BUILT_IN*FUNCTION*Demo Tools }  { BUILT_IN*FUNCTION*Dyn Tools }  { BUILT_IN*FUNCTION*Guiy Tools }  { BUILT_IN*FUNCTION*Stopped Tools }  { BUILT_IN*FUNCTION*Ruled Tools } " + group_tail, "function plugin groups: the registration's folder, the census names without one");
    expect(answer_of(out, 22), " { BUILT_IN*FUNCTION*SceneOnly  } ", "scene function plugin groups (an empty folder)");
    expect(answer_of(out, 23), " { BUILT_IN*SHADER*Shade  } ", "shader plugin groups");
    expect(answer_of(out, 24), "ERROR <24 SHADER NOPE > : SHADER needs command GET_BUILT_IN or GET_BUILT_IN_GROUPS", "an unknown SHADER command");
    expect(answer_of(out, 25), "ERROR <25 FUNCTION GET_BUILT_IN_GROUPS PLUGINTYPE_BOGUS > : FUNCTION got wrong argument", "GET_BUILT_IN_GROUPS checks the plugin type as GET_BUILT_IN");
    // the catalog also serves the editing session: a function plugin added to a container gets the registration's defaults
    const auto tree = answer_of(out, 11);
    std::istringstream item(tree.substr(tree.find("{1/2 ") + 1));
    std::string path, number;
    item >> path >> number;
    const std::string side = "#" + number;
    out = run_gui(engine, {"12 " + side + "*FUNCTION SET BUILT_IN*FUNCTION*Demo", "13 " + side + "*FUNCTION*Demo*Speed GET", "14 " + side + "*FUNCTION*Demo*Axis GET", "15 " + side + "*PROPERTIES GET",
                                "17 " + side + "*FUNCTION SET BUILT_IN*FUNCTION*Guiy", "18 " + side + "*FUNCTION*Guiy*DATA GET",
                                "29 " + side + "*FUNCTION SET BUILT_IN*FUNCTION*Stopped", "34 " + side + "*FUNCTION*Stopped*DATA GET", "30 " + side + "*FUNCTION SET BUILT_IN*FUNCTION*Ruled", "31 " + side + "*FUNCTION*Ruled*DATA GET", "32 " + side + "*FUNCTION*Ruled*On SET 1",
                                "33 " + side + "*FUNCTION*Ruled*DATA GET"});
    expect(answer_of(out, 13), "0.500000", "the new plugin carries the registered default of a float");
    expect(answer_of(out, 14), "1", "and of a radio");
    expect(answer_of(out, 15), " TRANSFORMATION FUNCTION*Demo ", "PROPERTIES lists the function type");
    // the 7th field of a PLUGIN line says the plugin sets GUI state at run time: its DATA GET is an explicit error (Plugin::command 00607C60)
    require(answer_of(out, 18).find("evSendGuiStatus") != std::string::npos, "a plugin with run time GUI state: " + answer_of(out, 18));
    require(answer_of(out, 34).find("virtual call on the plugin object") != std::string::npos, "the reason the rules could not be extracted is reported: " + answer_of(out, 34));
    // a plugin whose PLUGIN_GUI_STATUS rules the catalog carries: the shown flag of Amount follows On (data offset 0), through the engine's catalog glue
    expect(answer_of(out, 31), " { 0 1 1 }  { 5.000000 1 0 } ", "Amount is hidden while On is off");
    expect(answer_of(out, 33), " { 1 1 1 }  { 5.000000 1 1 } ", "Amount is shown once On is set");
}

void test_save_refusals() {
    make_scene();
    // no save root
    {
        auto o = options(false);
        o.save_root.clear();
        viz::Engine engine(o);
        const auto out = run_gui(engine, {"1 SCENE*Test LOAD", "2 SCENE*Test SAVE"});
        require(answer_of(out, 2).find("refused") != std::string::npos, "no save root: SAVE is refused: " + answer_of(out, 2));
        require(!fs::exists(root / "data" / "scene" / "Test.peak.tmp"), "nothing written");
    }
    // a save root inside the pool
    {
        auto o = options(false);
        o.save_root = root / "data" / "inside";
        viz::Engine engine(o);
        const auto out = run_gui(engine, {"1 SCENE*Test LOAD", "2 SCENE*Test SAVE"});
        require(answer_of(out, 2).find("refused") != std::string::npos, "a save root inside the pool is refused: " + answer_of(out, 2));
        require(!fs::exists(root / "data" / "inside"), "nothing was created inside the pool");
    }
    // a save root inside the configuration directory
    {
        auto o = options(false);
        o.save_root = root / "cfg" / "inside";
        viz::Engine engine(o);
        const auto out = run_gui(engine, {"1 SCENE*Test LOAD", "2 SCENE*Test SAVE"});
        require(answer_of(out, 2).find("refused") != std::string::npos, "a save root inside the configuration directory is refused: " + answer_of(out, 2));
        require(!fs::exists(root / "cfg" / "inside"), "nothing was created inside the configuration directory");
    }
    // a save root that contains the pool: the target path still lies inside the pool only if it does; here the pool is below the root, the target is below `scene`
    {
        auto o = options(false);
        o.save_root = root;  // contains the pool (root/data) and the configuration directory (root/cfg): refused
        viz::Engine engine(o);
        const auto out = run_gui(engine, {"1 SCENE*Test LOAD", "2 SCENE*Test SAVE"});
        require(answer_of(out, 2).find("refused") != std::string::npos, "a save root that contains the pool and the configuration directory is refused: " + answer_of(out, 2));
    }
    // SAVE from the TCP command port (not the GUI) never writes
    {
        viz::Engine engine(options(false));
        engine.execute("1 MAIN SWITCH_EXTERNAL");
        engine.execute("2 SCENE*Test LOAD");
        engine.execute("3 SCENE*Test SAVE");
        require(!fs::exists(root / "save" / "scene" / "Test.peak"), "SAVE over TCP is not reconstructed and writes nothing");
    }
}

// Scene level commands of A4a: SCENE NEW, SAVE_TO_DATABASE, SAVE_AS, the database listing with the saved scenes, CLOSE, and what is refused.
void test_scene_level() {
    make_scene();
    viz::Engine engine(options(false));
    auto out = run_gui(engine, {"1 EDITOR CREATE SCENE", "2 SCENE*Test LOAD", "-1 EDITOR*1 SET_OBJECT SCENE*Test", "3 SCENE*Test*TREE GET", "4 SCENE GET_ALL_GROUPS", "5 SCENE GET"});
    expect(answer_of(out, 4), "", "the pool has no folder (the answer is whitespace-trimmed on the GUI path)");
    expect(answer_of(out, 5), "SCENE*Test ", "one scene");
    // SAVE_AS into a new folder: the file goes to the save root, both icons are announced, the answer is 1
    out = run_gui(engine, {"6 SCENE*Folder/Copy EXIST", "7 SCENE*Test SAVE_AS SCENE*Folder/Copy", "8 SCENE*Folder/Copy EXIST", "9 SCENE GET_ALL_GROUPS", "10 SCENE*Folder GET",
                           "11 SCENE*Test SAVE_AS Folder/Copy", "12 SCENE*Test SAVE_AS SCENE*../Escape", "13 SCENE*Test SAVE_AS SCENE*C:/Escape", "14 SCENE*Nope SAVE_AS SCENE*X",
                           "15 SCENE*Test SAVE_AS", "16 SCENE*Test SAVE_AS SCENE*#7"});
    expect(answer_of(out, 6), "0", "target does not exist yet");
    expect(answer_of(out, 7), "1", "SAVE_AS answers 1");
    require(fs::exists(root / "save" / "scene" / "Folder" / "Copy.peak"), "SAVE_AS wrote below the save root");
    require(!fs::exists(root / "data" / "scene" / "Folder"), "nothing in the pool");
    int icons = 0;
    for (const auto& line : out) icons += line == "0 ICON_CHANGED SCENE*Folder/Copy" || line == "0 ICON_CHANGED SCENE*Test";
    expect(std::to_string(icons), "2", "ICON_CHANGED for the target and the source");
    expect(answer_of(out, 8), "1", "EXIST sees the saved scene");
    expect(answer_of(out, 9), "SCENE*Folder ", "the database lists the folder the editor created");
    expect(answer_of(out, 10), "SCENE*Folder/Copy ", "and its scene");
    expect(answer_of(out, 11), "ERROR <11 SCENE*Test SAVE_AS Folder/Copy > : invalid location as parameter", "SAVE_AS wants the pool prefix");
    require(answer_of(out, 12).find("refused") != std::string::npos && !fs::exists(root / "save" / "Escape.peak") && !fs::exists(root / "Escape.peak.peak"), "a .. location is refused: " + answer_of(out, 12));
    require(answer_of(out, 13).find("refused") != std::string::npos, "a drive location is refused: " + answer_of(out, 13));
    expect(answer_of(out, 14), "ERROR <14 SCENE*Nope SAVE_AS SCENE*X > : Invalid Location", "unknown source");
    require(answer_of(out, 15).find("need location as parameter") != std::string::npos, "no target: " + answer_of(out, 15));
    require(answer_of(out, 16).find("refused") != std::string::npos, "a #n target is refused: " + answer_of(out, 16));
    // the copy loads from the save root and carries the content
    out = run_gui(engine, {"17 SCENE*Folder/Copy LOAD", "-1 EDITOR*1 SET_OBJECT SCENE*Folder/Copy", "18 SCENE*Folder/Copy*TREE GET"});
    expect(answer_of(out, 17), "1", "the saved scene loads");
    require(answer_of(out, 18).find("Leaf") != std::string::npos, "with its tree: " + answer_of(out, 18));
    // SCENE NEW: `#n` in the pool, nothing written; SAVE_TO_DATABASE writes it, CLOSE drops it
    out = run_gui(engine, {"19 SCENE NEW"});
    const auto created = answer_of(out, 19);
    require(created.rfind("SCENE*#", 0) == 0, "NEW answers SCENE*#n: " + created);
    out = run_gui(engine, {"20 " + created + " SAVE_TO_DATABASE SCENE*Fresh/New", "21 " + created + " SAVE", "22 " + created + " CLOSE", "23 SCENE*Fresh/New LOAD", "-1 EDITOR*1 SET_OBJECT SCENE*Fresh/New",
                           "24 SCENE*Fresh/New*TREE GET", "25 SCENE NEW SCENE*Other"});
    require(fs::exists(root / "save" / "scene" / "Fresh" / "New.peak"), "SAVE_TO_DATABASE wrote the new scene: " + answer_of(out, 20));
    expect(answer_of(out, 20), "1", "SAVE_TO_DATABASE answers 1");
    require(answer_of(out, 21).find("refused") != std::string::npos && !fs::exists(root / "save" / "scene" / (created.substr(6) + ".peak")), "SAVE of a `#n` scene is refused: " + answer_of(out, 21));
    expect(answer_of(out, 23), "1", "the new scene loads from the save root");
    expect(answer_of(out, 24), "", "a new scene has no container");
    require(answer_of(out, 25).find("ERROR") != std::string::npos || answer_of(out, 25) == "(missing)", "NEW with a location is not reconstructed");
    // the saved new scene is the A2 native scene
    {
        std::ifstream in(root / "save" / "scene" / "Fresh" / "New.peak", std::ios::binary);
        const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
        const auto loaded = scene_save::load_scene_file(bytes);
        const auto native = scene_edit::SceneEditor::new_scene(scene_edit::SceneConfig::from_viz_cfg(read_text(root / "cfg" / "VIZ.cfg")), "x").document();
        require(loaded.scene.tree.roots.empty() && loaded.scene.cameras.size() == native.cameras.size() && loaded.scene.targa.has_value() == native.targa.has_value(),
                "the saved new scene is the native new scene");
    }
    // IS_CHANGED: a scene is unchanged until an edit, and SAVE makes it unchanged again (Pool save_changed)
    out = run_gui(engine, {"30 SCENE*Test IS_CHANGED", "-1 EDITOR*1 SET_OBJECT SCENE*Test", "31 SCENE*Test IS_CHANGED", "32 SCENE*Test*TREE GET"});
    expect(answer_of(out, 30), "0", "IS_CHANGED of a scene without an edit");
    expect(answer_of(out, 31), "0", "IS_CHANGED with the editor open");
    {
        const auto tree = answer_of(out, 32);
        std::istringstream item(tree.substr(tree.find("{1 ") + 1));
        std::string path, number;
        item >> path >> number;
        out = run_gui(engine, {"-1 #" + number + "*NAME SET Renamed", "33 SCENE*Test IS_CHANGED", "34 SCENE*Test SAVE", "35 SCENE*Test IS_CHANGED", "36 SCENE*Nope IS_CHANGED"});
        expect(answer_of(out, 33), "1", "IS_CHANGED after an edit");
        expect(answer_of(out, 35), "0", "IS_CHANGED after SAVE");
        require(answer_of(out, 36).find("Unknown SCENE: Nope") != std::string::npos, "IS_CHANGED of an unknown scene: " + answer_of(out, 36));
    }
    // COPY writes below the save root (the pool's Test is the source), MOVE and DELETE only touch what the editor saved there; pool files are refused
    // (A6a: the engine's COPY and MOVE do not create folders, __copySrcDest 006E3470 opens the target with _open; the folder is made first, as the UI's Add button does)
    out = run_gui(engine, {"39 SCENE ADD_GROUP Dup", "40 SCENE*Test COPY SCENE*Dup/One", "41 SCENE*Dup/One EXIST", "42 SCENE*Dup/One MOVE SCENE*Dup/Two", "43 SCENE*Dup/One EXIST", "44 SCENE*Dup/Two EXIST",
                           "45 SCENE*Dup/Two DELETE", "46 SCENE*Dup/Two EXIST", "47 SCENE*Nope/Missing DELETE", "48 SCENE*Test DELETE", "53 SCENE*Test DELETE", "49 SCENE*Test MOVE SCENE*Elsewhere",
                           "50 SCENE*Test COPY Dup/Three", "51 SCENE*../Escape COPY SCENE*X", "52 SCENE*Test COPY SCENE*../Escape"});
    expect(answer_of(out, 40), "0", "COPY answers 0");
    expect(answer_of(out, 41), "1", "the copy exists");
    expect(answer_of(out, 42), "0", "MOVE answers 0");
    expect(answer_of(out, 43), "0", "the moved scene is gone from its old name");
    expect(answer_of(out, 44), "1", "and exists under the new one");
    expect(answer_of(out, 45), "0", "DELETE answers 0");
    expect(answer_of(out, 46), "0", "deleted");
    require(answer_of(out, 47).find("Can not delete. File <") != std::string::npos, "DELETE of a missing scene: " + answer_of(out, 47));
    expect(answer_of(out, 48), "0", "DELETE removes the copy SAVE wrote below the save root");
    require(answer_of(out, 53).find("refused") != std::string::npos && fs::exists(root / "data" / "scene" / "Test.peak"), "DELETE of a pool scene is refused: " + answer_of(out, 53));
    require(answer_of(out, 49).find("ERROR") != std::string::npos, "MOVE of a scene that only the pool has is refused: " + answer_of(out, 49));
    expect(answer_of(out, 50), "ERROR <50 SCENE*Test COPY Dup/Three > : invalid location as parameter", "COPY wants the pool prefix");
    require(answer_of(out, 51).find("refused") != std::string::npos && answer_of(out, 52).find("refused") != std::string::npos, "a .. location is refused by COPY");
    // the icon channel: the .icon file next to the pool file, the saved copy's first (ICON::Load 005CC380 reads the "P6 w h 255" file)
    {
        const std::vector<std::uint8_t> red = {255, 0, 0, 0, 255, 0, 0, 0, 255, 10, 20, 30};
        const auto bytes = runtime::Icon::from_rgb(2, 2, red).save_bytes();
        std::ofstream(root / "data" / "scene" / "Test.icon", std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
        const auto icon = engine.icon_for_request("SCENE*Test 64 64");
        require(icon && icon->width == 2 && icon->height == 2 && icon->rgb == red, "the pool's .icon file is the icon");
        require(!engine.icon_for_request("SCENE*Nope 64 64"), "no .icon, no icon");
        require(!engine.icon_for_request("SCENE*../Test 64 64") && !engine.icon_for_request("RENDERER 1"), "a .. location, the renderer");
        {   // the saved copy has the icon Scenepool::create_icon draws (EditorGraphics::scene_icon, here the stand-in: Pool::save_to_database writes it with the scene)
            const auto copy = engine.icon_for_request("SCENE*Folder/Copy");
            require(icons_drawn > 0 && copy && copy->width == 153 && copy->height == 115 && copy->rgb.size() == 153u * 115u * 3u && copy->rgb[0] == 77,
                    "a scene saved by the editor gets its icon file");
        }
        fs::create_directories(root / "save" / "scene");
        const std::vector<std::uint8_t> blue = {0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255};
        const auto saved = runtime::Icon::from_rgb(2, 2, blue).save_bytes();
        std::ofstream(root / "save" / "scene" / "Test.icon", std::ios::binary).write(reinterpret_cast<const char*>(saved.data()), std::streamsize(saved.size()));
        const auto newer = engine.icon_for_request("SCENE*Test");
        require(newer && newer->rgb == blue, "the save root's icon wins");
        std::ofstream(root / "save" / "scene" / "Test.icon", std::ios::binary) << "P5 broken";
        require(!engine.icon_for_request("SCENE*Test"), "a file that is not a P6 icon is no icon");
    }
    // not from the TCP port
    {
        viz::Engine tcp(options(false));
        tcp.execute("1 MAIN SWITCH_EXTERNAL");
        tcp.execute("2 SCENE*Test LOAD");
        tcp.execute("3 SCENE*Test SAVE_AS SCENE*Tcp/Copy");
        require(!fs::exists(root / "save" / "scene" / "Tcp"), "SAVE_AS over TCP writes nothing");
    }
    // no save root: refused
    {
        auto o = options(false);
        o.save_root.clear();
        viz::Engine bare(o);
        const auto refused = run_gui(bare, {"1 SCENE*Test LOAD", "2 SCENE*Test SAVE_AS SCENE*Folder/Copy"});
        require(answer_of(refused, 2).find("refused") != std::string::npos, "no save root: SAVE_AS refused: " + answer_of(refused, 2));
    }
}

// Container commands added for the editors: BOUNDING_BOX / STATISTICS of a subtree without geometry, SCENE NUMBER_OF_MASK_BITS.
void test_container_commands() {
    make_scene();
    viz::Engine engine(options(false));
    auto out = run_gui(engine, {"1 EDITOR CREATE SCENE", "2 SCENE*Test LOAD", "-1 EDITOR*1 SET_OBJECT SCENE*Test", "3 SCENE*Test*TREE GET"});
    const auto tree = answer_of(out, 3);
    std::istringstream item(tree.substr(tree.find("{1 ") + 1));
    std::string path, number;
    item >> path >> number;
    const std::string top = "#" + number;
    out = run_gui(engine, {"4 SCENE*Test*NUMBER_OF_MASK_BITS GET", "5 " + top + "*BOUNDING_BOX GET", "6 " + top + "*STATISTICS GET", "7 " + top + "*GEOM*TYPE GET"});
    expect(answer_of(out, 4), "6", "NUMBER_OF_MASK_BITS: the HD configuration enables shadows, so 6 (SCENE::command 006411B0: 8 without shadows)");
    expect(answer_of(out, 5), "0 0 0 0 0 0 0 0 0", "no active geometry: an empty bounding box");
    expect(answer_of(out, 6), "4 0 0", "four containers, no vertices, no triangles");
    require(answer_of(out, 7).find("ERROR") != std::string::npos, "a container without geometry has no GEOM TYPE: " + answer_of(out, 7));
}

// CAMERA*DATA GET reads VID_output_size_x / _y (the centre shift in pixels): with the SD unit's USER_DEFINED output system that is the record's size (Set_Output 005661C0),
// which the scene commands get like the named systems' (a round 4 session on the SD unit's own VIZ.cfg met the stop that came from asking only the named systems).
void test_user_defined_camera() {
    make_scene();
    const std::string cfg = read_text(root / "cfg" / "VIZ.cfg") + "\nSECTION VIDEO\noutput_system = USER_DEFINED 720 480 29.970001 0 0 0 1\n";
    std::ofstream(root / "cfg" / "VIZ.cfg", std::ios::binary) << cfg;
    viz::Engine engine(options(false));
    const auto out = run_gui(engine, {"1 EDITOR CREATE SCENE", "2 SCENE*Test LOAD", "-1 EDITOR*1 SET_OBJECT SCENE*Test", "3 MAIN*SYSTEM_GLOBALS*OUTPUT_SIZE GET", "4 SCENE*Test*CAMERA1*DATA GET"});
    expect(answer_of(out, 3), "720 480", "USER_DEFINED: the record's output size");
    require(answer_of(out, 4).find("ERROR") == std::string::npos && answer_of(out, 4) != "(missing)", "USER_DEFINED: CAMERA*DATA GET answers: " + answer_of(out, 4));
}

}  // namespace

// processCommandNow 00550C30 answers EDITOR_SIZE / OUTPUT_SIZE / OUTPUT_POS from CONFIGURATION_DATA::Set_Output 005661C0's members: an SD unit's
// "USER_DEFINED 720 480 29.970001 0 0 0 1" (editor locked to the output) is 720 x 480; unlocked or FULLSCREEN the editor is 720 x 576.
void test_system_globals() {
    const auto ask = [](const std::string& output_system, std::optional<std::pair<int, int>> desktop = std::make_pair(1280, 1024)) {
        const fs::path dir = root / ("cfg_" + std::to_string(std::hash<std::string>{}(output_system)));
        fs::create_directories(dir);
        {
            std::ofstream out(dir / "VIZ.cfg", std::ios::binary);
            out << "SECTION VIDEO\noutput_system = " << output_system << "\n";
        }
        auto o = options(false);
        o.config_directory = dir;
        o.desktop_size = desktop;
        viz::Engine engine(o);
        const auto out = run_gui(engine, {"1 MAIN*SYSTEM_GLOBALS*EDITOR_SIZE GET", "2 MAIN*SYSTEM_GLOBALS*OUTPUT_SIZE GET", "3 MAIN*SYSTEM_GLOBALS*OUTPUT_POS GET"});
        return std::array<std::string, 3>{answer_of(out, 1), answer_of(out, 2), answer_of(out, 3)};
    };
    const auto sd = ask("USER_DEFINED 720 480 29.970001 0 0 0 1");
    expect(sd[0], "720 480", "SD unit: editor locked to the output size");
    expect(sd[1], "720 480", "SD unit: output size");
    expect(sd[2], "0 0", "SD unit: output position");
    const auto unlocked = ask("USER_DEFINED 800 600 25 10 20 0 0");
    expect(unlocked[0], "720 576", "unlocked editor: 720 x 576");
    expect(unlocked[1], "800 600", "the record's output size");
    expect(unlocked[2], "10 20", "the record's position (style 0)");
    // the position styles place the output against the desktop (1280 x 1024 here); every style but 0 adds 20 to y
    const auto styled = ask("USER_DEFINED 800 600 25 10 20 3 1");
    expect(styled[0], "800 600", "locked editor");
    expect(styled[2], "-240 -192", "style 3: centred, (800 - 1280) / 2, (600 - 1024) / 2 + 20");
    expect(ask("USER_DEFINED 800 600 25 10 20 1 1")[2], "-479 -404", "style 1: x - desktop + 1, y - desktop + 20");
    expect(ask("USER_DEFINED 800 600 25 10 20 2 1")[2], "0 -404", "style 2");
    expect(ask("USER_DEFINED 800 600 25 10 20 4 1")[2], "-479 20", "style 4");
    expect(ask("USER_DEFINED 800 600 25 10 20 5 1")[2], "0 20", "style 5");
    const auto full = ask("FULLSCREEN");
    expect(full[0], "720 576", "FULLSCREEN editor");
    expect(full[1], "1280 1024", "FULLSCREEN output is the desktop");
    const auto hd = ask("1080P_2997_SMPTE274");
    expect(hd[0], "1920 1080", "named system: the editor is the output size");
    expect(hd[1], "1920 1080", "named system output");
}

int main() {
    try {
        test_system_globals();
        test_user_defined_camera();
        test_scene_level();
        test_container_commands();
        test_open_scene_protocol();
        test_edit_undo_save();
        test_plugin_catalog();
        test_plugin_catalog_configured();
        test_save_refusals();
    } catch (const std::exception& e) {
        std::cerr << "artist editor test failed: " << e.what() << "\n";
        return 1;
    }
    fs::remove_all(root);
    std::cout << "artist editor tests passed\n";
    return 0;
}
