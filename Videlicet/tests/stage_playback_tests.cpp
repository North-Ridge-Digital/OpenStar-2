// The Stage editor's playback through the engine (phase A5, docs/ARTIST_ANIMATION.md): the timeline editor's STAGE SHOW / START / STOP / CONTINUE and the director forms move the
// directors of the render model the editor windows draw, the window is drawn again, and the pose matches the runtime's pose for that time. The expected pixel positions come
// from pinhole camera geometry computed here (camera 1 at z 500, fovy 45, aspect 4:3), the expected poses from runtime::Instance on the saved file, not from the engine's output.
#include "videlicet/peak.hpp"
#include "videlicet/render.hpp"
#include "videlicet/runtime.hpp"
#include "videlicet/scene.hpp"
#include "videlicet/scene_edit.hpp"
#include "videlicet/scene_save.hpp"
#include "videlicet/viz_engine.hpp"
#include "videlicet/viz_protocol.hpp"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <stdexcept>

using namespace videlicet;
namespace fs = std::filesystem;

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
const fs::path root = fs::temp_directory_path() / "videlicet_stage_playback_tests";

scene_edit::SceneConfig config() { return scene_edit::SceneConfig::from_viz_cfg(read_text(data_dir / "viz_cfg_hd.txt")); }

// one rectangle that moves from x -200 to x 200 in two seconds (two Pos keys), one more that stays
void make_scene() {
    fs::remove_all(root);
    fs::create_directories(root / "data" / "scene");
    fs::create_directories(root / "cfg");
    fs::create_directories(root / "save");
    {
        std::ofstream out(root / "cfg" / "VIZ.cfg", std::ios::binary);
        out << read_text(data_dir / "viz_cfg_hd.txt");
    }
    auto ed = scene_edit::SceneEditor::new_scene(config(), "Move");
    ed.set_plugin_catalog(scene_edit::read_catalog(read_text(data_dir / "hd_domesticAds_EnhancedTags_EnhancedTags.catalog.txt")));
    for (const char* line : {"SCENE*Move*TREE ADD", "SCENE*Move*TREE*1*NAME SET Top", "SCENE*Move*TREE*1 ADD RIGHT", "SCENE*Move*TREE*1/1*NAME SET Mover",
                             "SCENE*Move*TREE*1/1*GEOM SET BUILT_IN*GEOM*Rectangle", "SCENE*Move*TREE*1/1*TRANSFORMATION*POSITION SET -200 0 0", "SCENE*Move*TREE*1/1 ADD BOTTOM",
                             "SCENE*Move*TREE*1/2*NAME SET Fixed", "SCENE*Move*TREE*1/2*GEOM SET BUILT_IN*GEOM*Rectangle", "SCENE*Move*TREE*1/2*TRANSFORMATION*POSITION SET 0 -150 0",
                             "SCENE*Move*TREE*1/1*ANIMATION CREATE", "SCENE*Move*TREE*1/1*ANIMATION*TRANSFORMATION*POSITION*POSITION ADD 0",
                             "SCENE*Move*TREE*1/1*ANIMATION*TRANSFORMATION*POSITION*POSITION ADD 2",
                             "SCENE*Move*TREE*1/1*ANIMATION*TRANSFORMATION*POSITION*POSITION*KEY*1*VALUE SET -200 0 0",
                             "SCENE*Move*TREE*1/1*ANIMATION*TRANSFORMATION*POSITION*POSITION*KEY*2*VALUE SET 200 0 0"})
        ed.execute(line);
    scene_save::save_scene_file(root / "data" / "scene" / "Move.peak", ed.document(), scene_edit::scene_file_header(1, 0));
}
// The same mover with a timed Pause event (1.0 s, 0.5 s): the editors' view playback must hold the pose at 1.0 s during the pause.
void make_pause_scene() {
    fs::remove_all(root);
    fs::create_directories(root / "data" / "scene");
    fs::create_directories(root / "cfg");
    fs::create_directories(root / "save");
    {
        std::ofstream out(root / "cfg" / "VIZ.cfg", std::ios::binary);
        out << read_text(data_dir / "viz_cfg_hd.txt");
    }
    auto ed = scene_edit::SceneEditor::new_scene(config(), "PauseMove");
    ed.set_plugin_catalog(scene_edit::read_catalog(read_text(data_dir / "hd_domesticAds_EnhancedTags_EnhancedTags.catalog.txt")));
    for (const char* line : {"SCENE*PauseMove*TREE ADD", "SCENE*PauseMove*TREE*1*NAME SET Top", "SCENE*PauseMove*TREE*1 ADD RIGHT", "SCENE*PauseMove*TREE*1/1*NAME SET Mover",
                             "SCENE*PauseMove*TREE*1/1*GEOM SET BUILT_IN*GEOM*Rectangle", "SCENE*PauseMove*TREE*1/1*TRANSFORMATION*POSITION SET -200 0 0",
                             "SCENE*PauseMove*TREE*1/1*ANIMATION CREATE", "SCENE*PauseMove*TREE*1/1*ANIMATION*TRANSFORMATION*POSITION*POSITION ADD 0",
                             "SCENE*PauseMove*TREE*1/1*ANIMATION*TRANSFORMATION*POSITION*POSITION ADD 2",
                             "SCENE*PauseMove*TREE*1/1*ANIMATION*TRANSFORMATION*POSITION*POSITION*KEY*1*VALUE SET -200 0 0",
                             "SCENE*PauseMove*TREE*1/1*ANIMATION*TRANSFORMATION*POSITION*POSITION*KEY*2*VALUE SET 200 0 0",
                             "SCENE*PauseMove*STAGE*DIRECTOR*Default ADD 1.0 PAUSE",
                             "SCENE*PauseMove*STAGE*DIRECTOR*Default*KEY*1*PAUSE_LENGTH SET 0.5"})
        ed.execute(line);
    scene_save::save_scene_file(root / "data" / "scene" / "PauseMove.peak", ed.document(), scene_edit::scene_file_header(1, 0));
}
viz::EngineOptions engine_options() {
    viz::EngineOptions o;
    o.pool = root / "data";
    o.config_directory = root / "cfg";
    // The fixture's VIZ.cfg excerpt has no output_system (the engine would step at PAL's 50 Hz): these checks are about the
    // frame arithmetic at the NTSC field rate, so it is given explicitly. The rate from VIZ.cfg is cfg_tests' output_field_rate.
    o.field_rate = 60000.0 / 1001.0;
    o.save_root = root / "save";
    static std::uintptr_t next = 800;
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
// the mean x of the white pixels above the window's middle (the moving rectangle sits on y = 0, the fixed one 150 units below it)
double mover_x(const render::Image& image, int* count = nullptr) {
    double sum = 0;
    int n = 0;
    for (int y = 0; y < int(image.height) / 2 + 20; ++y)
        for (int x = 0; x < int(image.width); ++x) {
            const std::size_t i = (std::size_t(y) * image.width + std::size_t(x)) * 4;
            if (image.rgba[i] > 200 && image.rgba[i + 1] > 200 && image.rgba[i + 2] > 200) {
                sum += x;
                ++n;
            }
        }
    if (count) *count = n;
    return n ? sum / n : -1;
}
std::size_t white_pixels(const render::Image& image) {
    std::size_t n = 0;
    for (std::size_t i = 0; i + 3 < image.rgba.size(); i += 4)
        if (image.rgba[i] > 200 && image.rgba[i + 1] > 200 && image.rgba[i + 2] > 200) ++n;
    return n;
}

void test_stage_playback() {
    make_scene();
    // the runtime's pose of the saved file at the times the test asks for
    const auto file = peak::load(root / "data" / "scene" / "Move.peak");
    runtime::Instance reference(scene::read(file, peak::parse_tags(file.payload)));
    reference.configure_playback(1001.0 / 60000.0);
    require(reference.directors().size() >= 1, "the scene has the Default director");
    const auto pose_x = [&](double seconds) {
        reference.show_director(0, seconds);
        return double(reference.pose()[1].position.value().x);  // the second container (the first child; the root is 0)
    };
    close_to(pose_x(0), -200, 1e-3, "reference pose at 0 s");
    close_to(pose_x(2), 200, 1e-3, "reference pose at 2 s");

    viz::Engine engine(engine_options());
    auto out = run_gui(engine, {"1 EDITOR CREATE SCENE", "2 EDITOR*1 WINDOW_OPEN_ON_PARENT 0x10 400 300 MAIN", "3 SCENE*Move LOAD", "-1 EDITOR*1 SET_OBJECT SCENE*Move",
                                "4 EDITOR*1 WINDOW_RESIZE 400 300"});
    require(answer_of(out, 2) == "800", "window handle");
    // pinhole: camera 1 at (0 0 500), fovy 45, aspect 400/300
    const double scale = 150.0 / (500 * std::tan(22.5 * 3.14159265358979323846 / 180));
    const auto px = [&](double wx) { return 200 + wx * scale; };
    auto frames = engine.redraw_editors();
    require(frames.size() == 1, "the first frame");
    int count = 0;
    close_to(mover_x(frames[0].image, &count), px(-200), 3, "time 0: the rectangle is at x -200");
    require(count > 50, "and drawn");
    const auto initial_whites = white_pixels(frames[0].image);

    // SHOW (the scrub of the timeline editor) moves the stage and the window is drawn again; the pose is the runtime's pose
    for (double seconds : {1.0, 2.0, 0.5}) {
        char command[96];
        std::snprintf(command, sizeof command, "10 SCENE*Move*STAGE SHOW %f", seconds);
        run_gui(engine, {command});
        frames = engine.redraw_editors();
        require(frames.size() == 1, "a new frame after SHOW");
        close_to(mover_x(frames[0].image), px(pose_x(seconds)), 3, "SHOW " + std::to_string(seconds) + " s: the rectangle is where the runtime puts it");
    }
    // the same on one director, by name, and its timeline
    out = run_gui(engine, {"11 SCENE*Move*STAGE*DIRECTOR*Default SHOW 1.5", "12 SCENE*Move*STAGE*DIRECTOR*Default GET_TIMELINE", "13 SCENE*Move*STAGE*DIRECTOR*Default*DIRECTION GET"});
    close_to(std::atof(answer_of(out, 12).c_str()), 90 * 1001.0 / 60000.0, 1e-6, "GET_TIMELINE is current_frame * refresh_rate (90 fields of 1001/60000 s): " + answer_of(out, 12));
    require(answer_of(out, 12) == "1.501500", "GET_TIMELINE prints %f: " + answer_of(out, 12));
    require(answer_of(out, 13) == "NORMAL", "DIRECTION GET: " + answer_of(out, 13));
    frames = engine.redraw_editors();
    require(frames.size() == 1, "a frame after the director's SHOW");
    close_to(mover_x(frames[0].image), px(pose_x(1.5)), 3, "director SHOW 1.5 s");

    // the timeline editor addresses the director by the number DIRECTOR_DATA GET gave it: `#n SHOW t`, `<scene>*STAGE*DIRECTOR*#n START`, `#n GET_TIMELINE`
    out = run_gui(engine, {"14 SCENE*Move*STAGE*DIRECTOR_DATA GET"});
    const auto list = answer_of(out, 14);
    require(list.rfind("{ #", 0) == 0 && list.find(" Default }") != std::string::npos, "DIRECTOR_DATA GET lists the director: " + list);
    const auto number = list.substr(2, list.find(' ', 2) - 2);  // "#<n>"
    out = run_gui(engine, {"15 " + number + " SHOW 1.0", "16 " + number + " GET_TIMELINE", "17 SCENE*Move*STAGE*DIRECTOR*" + number + "*DIRECTION GET"});
    close_to(std::atof(answer_of(out, 16).c_str()), 60 * 1001.0 / 60000.0, 1e-6, "#n GET_TIMELINE after #n SHOW 1.0 (60 fields): " + answer_of(out, 16));
    require(answer_of(out, 17) == "NORMAL", "DIRECTION GET of #n: " + answer_of(out, 17));
    frames = engine.redraw_editors();
    require(frames.size() == 1, "a frame after #n SHOW");
    close_to(mover_x(frames[0].image), px(pose_x(1.0)), 3, "#n SHOW 1.0 moved the rectangle");

    // START: the stage runs with the engine's fields and the window follows; STOP answers the time and leaves the pose there
    run_gui(engine, {"20 SCENE*Move*STAGE START"});
    double last = -1000;
    for (int step = 0; step < 4; ++step) {
        for (int field = 0; field < 15; ++field) engine.field(0, 0);
        frames = engine.redraw_editors();
        require(frames.size() == 1, "the window is drawn while the stage runs");
        const double x = mover_x(frames[0].image);
        require(x > last, "the rectangle moves on while the stage runs");
        last = x;
    }
    out = run_gui(engine, {"21 SCENE*Move*STAGE STOP"});
    const double stopped = std::atof(answer_of(out, 21).c_str());
    require(stopped > 0.4 && stopped < 1.5, "STOP answers the time the stage reached: " + answer_of(out, 21));
    frames = engine.redraw_editors();
    close_to(mover_x(frames[0].image), px(pose_x(stopped)), 3, "after STOP the rectangle is at the runtime's pose of that time");
    const auto resting = mover_x(frames[0].image);
    for (int field = 0; field < 20; ++field) engine.field(0, 0);
    frames = engine.redraw_editors();
    require(frames.empty() || mover_x(frames[0].image) == resting, "a stopped stage stays where it is");
    out = run_gui(engine, {"22 SCENE*Move*STAGE*DIRECTOR*Default GET_TIMELINE"});
    require(std::fabs(std::atof(answer_of(out, 22).c_str()) - stopped) < 1e-4, "GET_TIMELINE after STOP");

    // CONTINUE runs on from the time STOP left
    out = run_gui(engine, {"23 SCENE*Move*STAGE CONTINUE"});
    for (int field = 0; field < 10; ++field) engine.field(0, 0);
    run_gui(engine, {"24 SCENE*Move*STAGE STOP"});
    out = run_gui(engine, {"25 SCENE*Move*STAGE*DIRECTOR*Default GET_TIMELINE"});
    require(std::atof(answer_of(out, 25).c_str()) > stopped, "CONTINUE ran on from where STOP left");

    // STAGE START REVERSE (AN_STAGE::command 45D8F0 -> Start_animation 45D030): the stage end is the master time, the
    // director starts at its end and the rectangle runs backwards; DIRECTION GET answers REVERSE while it runs
    run_gui(engine, {"40 SCENE*Move*STAGE START REVERSE"});
    out = run_gui(engine, {"41 SCENE*Move*STAGE*DIRECTOR*Default*DIRECTION GET", "47 SCENE*Move*TREE*1/1*TRANSFORMATION*POSITION GET", "48 SCENE*Move*STAGE*DIRECTOR*Default GET_TIMELINE"});
    // run_gui lets the engine run fields while it answers: the pose is master - clock (the stage end 2 s minus GET_TIMELINE)
    const double started_clock = std::atof(answer_of(out, 48).c_str());
    require(started_clock < 0.2, "the reverse clock starts at 0: " + answer_of(out, 48));
    // (the member is asked one field before the timeline: it lies between the end and the pose of end - clock)
    const double started_x = std::atof(answer_of(out, 47).c_str());
    require(started_x <= pose_x(2.0) + 1e-2 && started_x >= pose_x(2.0 - started_clock) - 1e-2 && started_x > 150,
            "START REVERSE: the member is a pose near the end, at or after end - clock: " + answer_of(out, 47));
    require(answer_of(out, 41) == "REVERSE", "DIRECTION GET during STAGE START REVERSE: " + answer_of(out, 41));
    frames = engine.redraw_editors();
    require(frames.size() == 1, "a frame after START REVERSE");
    // (the window is drawn some fields later still: at or behind the member, well right of the middle)
    require(mover_x(frames[0].image) <= px(started_x) + 3 && mover_x(frames[0].image) >= px(pose_x(1.75)) - 3,
            "START REVERSE: the window shows a pose near the end: " + std::to_string(mover_x(frames[0].image)));
    last = 1e9;
    for (int step = 0; step < 3; ++step) {
        for (int field = 0; field < 15; ++field) engine.field(0, 0);
        frames = engine.redraw_editors();
        require(frames.size() == 1, "the window is drawn while the stage runs backwards");
        const double x = mover_x(frames[0].image);
        require(x < last, "the rectangle moves back while the stage runs in reverse");
        last = x;
    }
    out = run_gui(engine, {"42 SCENE*Move*STAGE STOP", "43 SCENE*Move*STAGE*DIRECTOR*Default*DIRECTION GET"});
    require(answer_of(out, 43) == "NORMAL", "STOP clears the reverse flag: " + answer_of(out, 43));
    // Stop_animation 43B010 turns the reverse clock back into the pose and answers it: end - (45 fields and the few run_gui let pass)
    const double stop_pose = std::atof(answer_of(out, 42).c_str());
    require(stop_pose <= 2.0 - 45 * 1001.0 / 60000.0 + 1e-3 && stop_pose > 0.8, "STOP after a reverse play answers the pose: " + answer_of(out, 42));
    out = run_gui(engine, {"49 SCENE*Move*STAGE*DIRECTOR*Default GET_TIMELINE", "50 SCENE*Move*TREE*1/1*TRANSFORMATION*POSITION GET"});
    close_to(std::atof(answer_of(out, 49).c_str()), stop_pose, 1e-4, "GET_TIMELINE after the reverse STOP is the pose");
    close_to(std::atof(answer_of(out, 50).c_str()), pose_x(stop_pose), 1e-2, "the member stays at the pose STOP answered");
    // CONTINUE REVERSE from a shown time: the answer is the first director's code (CONTINUE)
    out = run_gui(engine, {"44 SCENE*Move*STAGE SHOW 1.5", "45 SCENE*Move*STAGE CONTINUE REVERSE"});
    require(answer_of(out, 45) == "CONTINUE", "STAGE CONTINUE REVERSE answer: " + answer_of(out, 45));
    for (int field = 0; field < 30; ++field) engine.field(0, 0);
    frames = engine.redraw_editors();
    require(frames.size() == 1, "a frame after CONTINUE REVERSE");
    require(mover_x(frames[0].image) <= px(pose_x(1.5 - 30 * 1001.0 / 60000.0)) + 3 && mover_x(frames[0].image) >= px(pose_x(0.75)) - 3,
            "CONTINUE REVERSE ran 30 fields (and a few) back from 1.5 s: " + std::to_string(mover_x(frames[0].image)));
    run_gui(engine, {"46 SCENE*Move*STAGE STOP"});

    // an edit rebuilds the render model: the stage stays at its time (the editors show the pose, edits do not rewind the timeline)
    run_gui(engine, {"30 SCENE*Move*STAGE SHOW 1", "31 SCENE*Move*TREE*1/2*TRANSFORMATION*POSITION SET 0 -140 0"});
    frames = engine.redraw_editors();
    require(frames.size() == 1, "a frame after the edit");
    close_to(mover_x(frames[0].image), px(pose_x(1.0)), 3, "after an edit the stage is still at 1 s");
    require(white_pixels(frames[0].image) > initial_whites / 2, "and both rectangles are drawn");
    fs::remove_all(root);
}

// A paused timeline in the editors' view keeps its pose for the pause length, then moves on (the user report "pauses aren't pausing in Videlicet Artist").
void test_stage_playback_pause() {
    make_pause_scene();
    const auto file = peak::load(root / "data" / "scene" / "PauseMove.peak");
    runtime::Instance reference(scene::read(file, peak::parse_tags(file.payload)));
    reference.configure_playback(1001.0 / 60000.0);
    const auto pose_x = [&](double seconds) {
        reference.show_director(0, seconds);
        return double(reference.pose()[1].position.value().x);
    };
    viz::Engine engine(engine_options());
    auto out = run_gui(engine, {"1 EDITOR CREATE SCENE", "2 EDITOR*1 WINDOW_OPEN_ON_PARENT 0x10 400 300 MAIN", "3 SCENE*PauseMove LOAD", "-1 EDITOR*1 SET_OBJECT SCENE*PauseMove",
                                "4 EDITOR*1 WINDOW_RESIZE 400 300"});
    require(answer_of(out, 2) != "(missing)", "window handle");
    const double scale = 150.0 / (500 * std::tan(22.5 * 3.14159265358979323846 / 180));
    const auto px = [&](double wx) { return 200 + wx * scale; };
    run_gui(engine, {"10 SCENE*PauseMove*STAGE START"});
    // 1.0 s at 60000/1001 fields per second: 60 fields; the pause holds the pose at 1.0 s (x = 0) for 0.5 s
    for (int field = 0; field < 68; ++field) engine.field(0, 0);
    auto frames = engine.redraw_editors();
    require(frames.size() == 1, "a frame inside the pause");
    close_to(mover_x(frames[0].image), px(0.0), 4, "the pose is held at 1.0 s during the pause");
    for (int field = 0; field < 12; ++field) engine.field(0, 0);
    // still inside the pause: the position stays at the 1.0 s pose (x = 0)
    out = run_gui(engine, {"20 SCENE*PauseMove*STAGE*DIRECTOR*Default GET_TIMELINE", "21 SCENE*PauseMove*TREE*1/1*TRANSFORMATION*POSITION GET"});
    close_to(std::atof(answer_of(out, 21).c_str()), pose_x(1.0), 0.5, "the position during the pause is the 1.0 s pose");
    // after the pause ends the movement continues: 90 more fields (1.5 s)
    for (int field = 0; field < 90; ++field) engine.field(0, 0);
    out = run_gui(engine, {"22 SCENE*PauseMove*TREE*1/1*TRANSFORMATION*POSITION GET"});
    const double after = std::atof(answer_of(out, 22).c_str());
    require(after > 0.5 && after <= 200.001, "the mover moves on after the pause: " + answer_of(out, 22));
    fs::remove_all(root);
}

// A5b: the document carries the live pose (AN_POSITION::Animate writes it into the object) and KEY UPDATE records it; an action key's EXECUTE runs its text through the interpreter
void test_live_pose_engine() {
    make_scene();
    const auto file = peak::load(root / "data" / "scene" / "Move.peak");
    runtime::Instance reference(scene::read(file, peak::parse_tags(file.payload)));
    reference.configure_playback(1001.0 / 60000.0);
    const auto pose_x = [&](double seconds) {
        reference.show_director(0, seconds);
        return double(reference.pose()[1].position.value().x);
    };
    viz::Engine engine(engine_options());
    auto out = run_gui(engine, {"1 EDITOR CREATE SCENE", "2 EDITOR*1 WINDOW_OPEN_ON_PARENT 0x10 400 300 MAIN", "3 SCENE*Move LOAD", "-1 EDITOR*1 SET_OBJECT SCENE*Move", "4 EDITOR*1 WINDOW_RESIZE 400 300"});
    const std::string member = "SCENE*Move*TREE*1/1*TRANSFORMATION*POSITION GET";
    out = run_gui(engine, {"5 " + member});
    close_to(std::atof(answer_of(out, 5).c_str()), -200, 1e-3, "the authored position before any playback: " + answer_of(out, 5));
    out = run_gui(engine, {"6 SCENE*Move*STAGE SHOW 1.0", "7 " + member, "8 MAIN*UNDOREDO*STATE GET"});
    close_to(std::atof(answer_of(out, 7).c_str()), pose_x(1.0), 1e-3, "after SHOW 1.0 the position member is the runtime's pose: " + answer_of(out, 7));
    require(std::atoi(answer_of(out, 8).c_str()) == 0, "a SHOW is no undo step: " + answer_of(out, 8));
    // a timecode time argument: `T00:00:01:00` is one second (convert_timecode_to_second 005CAB90), `F30` thirty fields (convert_frame_to_second 005CBBF0)
    out = run_gui(engine, {"50 SCENE*Move*STAGE SHOW T00:00:01:00", "51 " + member});
    close_to(std::atof(answer_of(out, 51).c_str()), pose_x(1.0), 1e-3, "SHOW T00:00:01:00 is 1 s: " + answer_of(out, 51));
    out = run_gui(engine, {"52 SCENE*Move*STAGE SHOW F60", "53 " + member});
    close_to(std::atof(answer_of(out, 53).c_str()), pose_x(60 * 1001.0 / 60000.0), 1e-3, "SHOW F60 is 60 fields: " + answer_of(out, 53));
    // an action key's EXECUTE: its text goes to the interpreter (THIS_SCENE is the scene), here a SHOW that moves the member
    out = run_gui(engine, {"30 SCENE*Move*STAGE*DIRECTOR*Default*ACTION ADD a1", "31 SCENE*Move*STAGE*DIRECTOR*Default*ACTION*a1 ADD 1",
                           "32 SCENE*Move*STAGE*DIRECTOR*Default*ACTION*a1*KEY*1*VALUE SET THIS_SCENE*STAGE SHOW 0.25",
                           "33 SCENE*Move*STAGE*DIRECTOR*Default*ACTION*a1*KEY*1 EXECUTE", "34 " + member});
    close_to(std::atof(answer_of(out, 34).c_str()), pose_x(0.25), 1e-3, "EXECUTE ran the key's SHOW: " + answer_of(out, 34));
    // TASK mode (AN_KEY_ACTION::execute 00448060 mode 1 -> threadRunCommand 00447CA0): the text is an operating system command line for system(), not an engine
    // command; without a task runner the engine runs nothing and says so in its log
    out = run_gui(engine, {"35 SCENE*Move*STAGE*DIRECTOR*Default*ACTION*a1*KEY*1*MODE SET TASK", "36 SCENE*Move*STAGE*DIRECTOR*Default*ACTION*a1*KEY*1*VALUE SET THIS_SCENE*STAGE SHOW 1.5",
                           "37 SCENE*Move*STAGE*DIRECTOR*Default*ACTION*a1*KEY*1 EXECUTE", "38 " + member});
    close_to(std::atof(answer_of(out, 38).c_str()), pose_x(0.25), 1e-3, "a TASK key's text is not run as an engine command: " + answer_of(out, 38));
    bool told = false;
    for (const auto& line : engine.take_log()) told = told || line.find("action key TASK <THIS_SCENE*STAGE SHOW 1.5>: not run") != std::string::npos;
    require(told, "the log says the TASK command was not run");
    {
        auto options = engine_options();
        std::vector<std::string> ran;
        options.task_runner = [&](const std::string& command) { ran.push_back(command); };
        viz::Engine tasks(options);
        run_gui(tasks, {"1 EDITOR CREATE SCENE", "2 EDITOR*1 WINDOW_OPEN_ON_PARENT 0x10 400 300 MAIN", "3 SCENE*Move LOAD", "-1 EDITOR*1 SET_OBJECT SCENE*Move"});
        run_gui(tasks, {"2 SCENE*Move*STAGE*DIRECTOR*Default*ACTION ADD t1", "3 SCENE*Move*STAGE*DIRECTOR*Default*ACTION*t1 ADD 1",
                        "4 SCENE*Move*STAGE*DIRECTOR*Default*ACTION*t1*KEY*1*MODE SET TASK", "5 SCENE*Move*STAGE*DIRECTOR*Default*ACTION*t1*KEY*1*VALUE SET  echo one ;echo two\\;three",
                        "6 SCENE*Move*STAGE*DIRECTOR*Default*ACTION*t1*KEY*1 EXECUTE"});
        require(ran.size() == 2 && ran[0] == "echo one" && ran[1] == "echo two;three", "the runner gets each trimmed command, a backslash joining the next field: " + std::to_string(ran.size()));
    }
    require(viz::task_action_error("x y", 0) == "Could not execute ACTION <x y>" && viz::task_action_error("x", 2) == "\nCommand interpreter cannot be found." &&
                viz::task_action_error("x", 12) == "\nNot enough memory is available to execute command",
            "threadRunCommand error texts");
    // START / STOP: the member follows the running stage (the per field tick writes the pose) and stays at the pose of the stop time
    run_gui(engine, {"20 SCENE*Move*STAGE START"});
    for (int field = 0; field < 40; ++field) engine.field(0, 0);
    // the member is asked first, alone: no STAGE command ran the view since the last field tick, so only the per field tick can have written it
    out = run_gui(engine, {"41 " + member});
    const double running_x = std::atof(answer_of(out, 41).c_str());
    out = run_gui(engine, {"40 SCENE*Move*STAGE*DIRECTOR*Default GET_TIMELINE"});
    close_to(running_x, pose_x(std::atof(answer_of(out, 40).c_str())), 12.0, "mid-run: the member is the pose of the running stage (timeline " + answer_of(out, 40) + "): " + std::to_string(running_x));
    require(running_x > -150, "mid-run: the member left the authored -200: " + std::to_string(running_x));
    out = run_gui(engine, {"21 SCENE*Move*STAGE STOP", "22 " + member});
    const double stopped = std::atof(answer_of(out, 21).c_str());
    close_to(std::atof(answer_of(out, 22).c_str()), pose_x(stopped), 2.0, "after STOP the member is the pose of the stop time " + answer_of(out, 21) + ": " + answer_of(out, 22));
    // KEY UPDATE at the shown time records the live pose: the channel already gives it, so no key is added
    const std::string channel = "SCENE*Move*TREE*1/1*ANIMATION*TRANSFORMATION*POSITION*POSITION";
    out = run_gui(engine, {"6 SCENE*Move*STAGE SHOW 1.0", "9 SCENE*Move*TREE*1/1*ANIMATION*KEY UPDATE 1.0", "10 " + channel + "*KEY*3*TIME GET"});
    require(answer_of(out, 10).find("nvalid") != std::string::npos || answer_of(out, 10).find("ERROR") != std::string::npos || answer_of(out, 10) == "(missing)", "KEY UPDATE on the path adds no key: " + answer_of(out, 10));
    // the member the viewport's drag would set, then KEY UPDATE: a third key holds it
    out = run_gui(engine, {"11 SCENE*Move*TREE*1/1*TRANSFORMATION*POSITION SET 50 60 0", "12 SCENE*Move*TREE*1/1*ANIMATION*KEY UPDATE 1.0", "13 " + channel + "*KEY*2*VALUE GET", "14 " + channel + "*KEY*2*TIME GET"});
    require(answer_of(out, 13).rfind("50.000000 60.000000", 0) == 0, "KEY UPDATE recorded the live position as a key: " + answer_of(out, 13));
    // the key is unlocked and interior, so rebuild_frame_values 00426C10 retimes it by the path length: inside the keys' range
    const double key_time = std::atof(answer_of(out, 14).c_str());
    require(key_time > 0.3 && key_time < 1.7, "the recorded key lies between its neighbours after the retiming: " + answer_of(out, 14));
    fs::remove_all(root);
}
}  // namespace

// Get_Vertical_Retrace_Counter 664B20 on air: the TSii VITC frame count (VideoOutStar::WaitForNextField 725B10). A slow field makes
// the counter jump, AN_DIRECTOR::Update 439100 adds the whole delta, and a V<n> timed command fires at the first field at or past n.
// Offline (+1 per field) the same slow field costs nothing but wall time, so the director is three frames on.
std::string tcp_answer(viz::Engine& engine, int number) {
    const std::string prefix = std::to_string(number) + " ";
    for (auto& reply : engine.take_replies()) {
        if (reply.payload.rfind(prefix, 0) == 0) {
            auto text = reply.payload.substr(prefix.size());
            while (!text.empty() && (text.back() == '\0' || text.back() == ' ')) text.pop_back();
            return text;
        }
    }
    return "<no answer>";
}
void test_vitc_retrace_counter() {
    make_scene();
    for (const bool vitc : {true, false}) {
        auto o = engine_options();
        o.field_rate = 30000.0 / 1001.0;  // the units' 1080P_2997 / USER_DEFINED 29.97 step
        o.retrace_from_timecode = vitc;
        viz::Engine engine(o);
        const std::uint32_t tc0 = 1000000;  // 09:15:33:10 as frame + 30 * seconds; even, as Start_animation aligns the counter
        std::uint32_t tc = tc0 - 5;
        const auto field = [&](std::uint32_t at) { tc = at; engine.field(tc, 0); };
        engine.queue(1, "0 MAIN SWITCH_EXTERNAL");  // control mode, as the i2 controller's first command
        engine.queue(1, "1 SCENE*Move LOAD");
        field(tc0 - 4); field(tc0 - 3); field(tc0 - 2); field(tc0 - 1);
        require(tcp_answer(engine, 1) == "1", "LOAD answered");
        engine.queue(1, "2 SCENE*Move*STAGE START");
        field(tc0);          // START at counter tc0 (offline: whatever the counter is)
        field(tc0 + 1);      // one frame
        field(tc0 + 31);     // a slow field: 30 frames went by on the wall clock
        engine.queue(1, "3 SCENE*Move*STAGE*DIRECTOR*Default GET_TIMELINE");
        field(tc0 + 32);     // the command is read before the director update of this field
        const double period = 1001.0 / 30000.0;
        // Start_animation keeps the counter's even part (last_retrace = counter & ~1): offline START runs at counter 5, so 3 frames.
        const double frames = vitc ? 31 : 3;
        close_to(std::atof(tcp_answer(engine, 3).c_str()), frames * period, 1e-5,
                 std::string(vitc ? "VITC counter: the slow field advances director time by its 30 frames"
                                  : "offline counter: +1 per field whatever the wall clock did"));
        // V<n>: due when the counter reaches n. The counter jumps past it in one slow field and the command fires in that field.
        engine.queue(1, "V" + std::to_string(vitc ? tc0 + 40 : engine.field_counter() + 8) + " SCENE*Move*STAGE*DIRECTOR*Default SHOW 0.25");
        field(tc0 + 33);     // queued and scheduled
        field(tc0 + 60);     // VITC: 27 frames late, past n; offline: one more field
        engine.queue(1, "4 SCENE*Move*STAGE*DIRECTOR*Default GET_TIMELINE");
        field(tc0 + 61);
        const double after = std::atof(tcp_answer(engine, 4).c_str());
        if (vitc) require(after < 0.5, "VITC counter: the V command fired in the slow field (SHOW 0.25 then one frame): " + std::to_string(after));
        if (vitc) {
            // Drop-frame VITC across a minute boundary: the unit's director jumps two extra frames (counter +3), as 725B10 counts the
            // raw HH:MM:SS:FF; 10 frames of 29.97 Hz around 00:00:59:29 -> 00:01:00:02 advance it by 12 frames.
            engine.queue(1, "5 SCENE*Move*STAGE START");  // restarts at this counter (no jump from the earlier fields)
            const auto counter_at = [](long long k) {
                const long long ms = k * 1001 / 30 + 1;
                return viz::vitc_retrace_counter(viz::vitc_from_time_of_day(10, int(ms / 60000), int(ms / 1000 % 60), int(ms % 1000)));
            };
            field(counter_at(1794));
            engine.queue(1, "6 SCENE*Move*STAGE*DIRECTOR*Default GET_TIMELINE");
            field(counter_at(1795));
            const double before = std::atof(tcp_answer(engine, 6).c_str());
            for (long long k = 1796; k <= 1804; ++k) field(counter_at(k));
            engine.queue(1, "7 SCENE*Move*STAGE*DIRECTOR*Default GET_TIMELINE");
            field(counter_at(1805));
            const double jumped = std::atof(tcp_answer(engine, 7).c_str()) - before;
            close_to(jumped, 12 * period, 1e-5, "drop-frame minute: 10 frames advance the director by 12 frames");
        }
        else require(after > 0.1 && std::abs(after - 0.25) > 0.01, "offline counter: V<n> is still n - 8 fields away: " + std::to_string(after));
    }
}

int main() {
    int failed = 0;
    try {
        test_vitc_retrace_counter();
        std::cout << "PASS VITC retrace counter (on air) and +1 per field (offline)\n";
    } catch (const std::exception& e) {
        std::cout << "FAIL VITC retrace counter: " << e.what() << "\n";
        ++failed;
    }
    try {
        test_stage_playback();
        std::cout << "PASS stage playback through the engine\n";
    } catch (const std::exception& e) {
        std::cout << "FAIL stage playback through the engine: " << e.what() << "\n";
        ++failed;
    }
    try {
        test_stage_playback_pause();
        std::cout << "PASS stage playback pause holds the editors' pose\n";
    } catch (const std::exception& e) {
        std::cout << "FAIL stage playback pause: " << e.what() << "\n";
        ++failed;
    }
    try {
        test_live_pose_engine();
        std::cout << "PASS live pose, KEY UPDATE and KEY EXECUTE through the engine\n";
    } catch (const std::exception& e) {
        std::cout << "FAIL live pose, KEY UPDATE and KEY EXECUTE through the engine: " << e.what() << "\n";
        ++failed;
    }
    std::cout << (4 - failed) << "/4 test groups passed\n";
    return failed;
}
