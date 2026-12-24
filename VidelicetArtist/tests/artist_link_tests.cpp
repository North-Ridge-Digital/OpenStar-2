// Unit tests for the Viz Artist host's engine-facing logic (docs/ARTIST_TCL_HOST.md): the `everest` command's parsing and dispatch (a fake
// backend, no Tcl), the GUI facts (video output table), and the engine's GUI command queue with the startup commands of startup.itk.
#include "videlicet/artist_link.hpp"
#include "videlicet/gui_config.hpp"
#include "videlicet/pool_browse.hpp"
#include "videlicet/viz_engine.hpp"

#include <chrono>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace videlicet;

namespace {
void require(bool ok, const std::string& message) {
    if (!ok) throw std::runtime_error(message);
}
void expect(const std::string& actual, const std::string& expected, const std::string& what) {
    if (actual != expected) throw std::runtime_error(what + ": got <" + actual + "> expected <" + expected + ">");
}

struct FakeBackend : artist::Backend {
    bool accept = true;
    std::vector<std::string> sent, icon_requests;
    std::deque<std::vector<std::string>> batches;  // what the next poll_messages() calls return
    std::vector<artist::IconReply> icons;
    int polls = 0;
    bool connect() override { return accept; }
    void put_command(std::string c) override { sent.push_back(std::move(c)); }
    std::vector<std::string> poll_messages() override {
        ++polls;
        if (batches.empty()) return {};
        auto b = std::move(batches.front());
        batches.pop_front();
        return b;
    }
    void put_icon_request(std::string r) override { icon_requests.push_back(std::move(r)); }
    std::vector<artist::IconReply> poll_icons() override { return std::exchange(icons, {}); }
};

void test_everest_command() {
    FakeBackend backend;
    artist::Everest everest(backend);
    auto call = [&](std::vector<std::string> argv) { return everest.everest(argv); };

    auto r = call({"everest"});
    require(r.code == 1 && r.text == "Usage: everest [open put get] ?parameters?", "no subcommand gives the usage with open");
    r = call({"everest", "bogus"});
    require(r.code == 1 && r.text == "Usage: everest [put get] ?parameters?", "unknown subcommand");
    r = call({"everest", "put"});
    require(r.code == 1 && r.text == "Usage: everest [put get] ?parameters?", "put needs exactly one argument");
    r = call({"everest", "put", "a", "b"});
    require(r.code == 1, "put with two arguments");

    // before `open` the socket is not connected: put sends nothing and still answers ""
    r = call({"everest", "put", "-1 early"});
    require(r.code == 0 && r.text.empty() && backend.sent.empty(), "put before open sends nothing");
    r = call({"everest", "get"});
    require(r.code == 0 && r.text.empty() && backend.polls == 0, "get before open does not poll");

    backend.accept = false;
    r = call({"everest", "open"});
    require(r.code == 1 && !everest.opened(), "open fails when the backend refuses");
    backend.accept = true;
    r = call({"everest", "open"});
    require(r.code == 0 && r.text.empty() && everest.opened(), "open");

    r = call({"everest", "put", "7 MAIN*GLOBAL*SHOW_INFORMATION SET 1"});
    require(r.code == 0 && r.text.empty() && backend.sent.size() == 1 && backend.sent[0] == "7 MAIN*GLOBAL*SHOW_INFORMATION SET 1", "put forwards the command text unchanged");

    // get: one message per call, in order; the backend is only polled when the inbox is empty
    backend.batches.push_back({"7 first", "8 second"});
    backend.batches.push_back({"9 third"});
    require(call({"everest", "get"}).text == "7 first", "first message");
    require(backend.polls == 1, "one poll for the batch");
    require(call({"everest", "get"}).text == "8 second", "second message");
    require(backend.polls == 1, "no poll while messages are buffered");
    require(call({"everest", "get"}).text == "9 third", "third message from the next batch");
    r = call({"everest", "get"});
    require(r.code == 0 && r.text.empty(), "empty when nothing arrived");
    require(call({"everest", "get", "ignored"}).code == 0, "get ignores extra arguments");

    // process / RemoveWindowBorder
    std::uintptr_t processed = 0, borderless = 0;
    everest.process_window = [&](std::uintptr_t h) { processed = h; };
    everest.remove_window_border = [&](std::uintptr_t h) { borderless = h; };
    r = call({"everest", "process"});
    require(r.code == 1 && r.text == "Usage: everest process ?windowid?", "process usage");
    r = call({"everest", "process", "0"});
    require(r.code == 1 && r.text == "Invalid Window Handle" && processed == 0, "process 0 is an invalid handle");
    r = call({"everest", "process", "263"});
    require(r.code == 0 && processed == 263, "process takes a decimal handle (atoi)");
    r = call({"everest", "RemoveWindowBorder"});
    require(r.code == 1 && r.text == "Usage: everest RemoveWindowBorder ?windowid?", "RemoveWindowBorder usage");
    r = call({"everest", "RemoveWindowBorder", "zz"});
    require(r.code == 1 && r.text == "Invalid Window Handle", "non hex handle is 0");
    r = call({"everest", "RemoveWindowBorder", "1A0"});
    require(r.code == 0 && borderless == 0x1A0, "RemoveWindowBorder takes a hex handle (strtol base 16)");
}

void test_icon_commands() {
    FakeBackend backend;
    artist::Everest everest(backend);
    auto r = everest.send_icon_request({"send_everest_icon_request"});
    require(r.code == 1 && r.text == "Usage: get_everest_icon objectname [width height]", "icon request usage");
    require(everest.send_icon_request({"send_everest_icon_request", "a", "b"}).code == 1, "three words are not accepted");
    require(everest.send_icon_request({"send_everest_icon_request", "SCENE*x", "32"}).code == 1, "only 2 or 4 words");
    everest.everest({"everest", "open"});
    require(everest.send_icon_request({"send_everest_icon_request", "SCENE*x*TREE*1"}).code == 0, "name only");
    require(everest.send_icon_request({"send_everest_icon_request", "SCENE*y", "64", "64"}).code == 0, "name width height");
    require(backend.icon_requests.size() == 2 && backend.icon_requests[0] == "SCENE*x*TREE*1" && backend.icon_requests[1] == "SCENE*y 64 64",
            "request texts as the DLL formats them");

    require(everest.check_icon_queue().kind == artist::IconResult::Kind::none, "empty icon queue");
    backend.icons.push_back({"SCENE*none", 0, 0, {}});
    backend.icons.push_back({"SCENE*real", 2, 1, {1, 2, 3, 4, 5, 6}});
    auto icon = everest.check_icon_queue();
    require(icon.kind == artist::IconResult::Kind::error && icon.name == "SCENE*none", "zero size is an error reply");
    icon = everest.check_icon_queue();
    require(icon.kind == artist::IconResult::Kind::image && icon.name == "SCENE*real" && icon.image.width == 2 && icon.image.rgb.size() == 6, "image reply");
    require(everest.check_icon_queue().kind == artist::IconResult::Kind::none, "drained");
}

void test_video_output_table() {
    const auto hd = runtime::video_output_for("1080P_2997_SMPTE274");
    require(hd && hd->width == 1920 && hd->height == 1080 && !hd->interlaced && hd->system == "1080P_2997_SMPTE274", "1080P 29.97");
    expect(runtime::user_defined_answer(*hd), "1920 1080 29.970001 0 0 0 1", "USER_DEFINED answer of the i2 output");
    const auto i = runtime::video_output_for("1080i_5994_smpte274");
    require(i && i->interlaced && i->height == 1080, "case-insensitive match");
    expect(runtime::user_defined_answer(*i), "1920 1080 59.940002 0 0 0 1", "1080i 59.94 field rate");
    const auto sd = runtime::video_output_for("PAL DIGITAL");
    require(sd && sd->width == 720 && sd->height == 576 && sd->interlaced && sd->system == "576I_5000_SMPTE259_PAL", "PAL DIGITAL names the SDI system");
    expect(runtime::user_defined_answer(*sd), "720 576 50.000001 0 0 0 1", "PAL field rate");
    // the engine tests "PAL ANALOG" before "PAL DIGITAL": a line naming both takes the first
    const auto both = runtime::video_output_for("PAL ANALOG PAL DIGITAL");
    require(both && both->width == 768, "first match wins");
    require(!runtime::video_output_for("USER_DEFINED") && !runtime::video_output_for("FULLSCREEN") && !runtime::video_output_for("nonsense"),
            "no table entry for user defined, full screen and unknown systems");
    const auto p720 = runtime::video_output_for("720P_5994_SMPTE296");
    require(p720 && p720->width == 1280 && p720->height == 720 && !p720->interlaced, "720p");
    expect(runtime::key_hardware_type("INCA", "gfx", "no video"), "INCA (gfx, with no video))", "HARDWARE_TYPE keeps the doubled bracket");
}

std::vector<std::string> run_gui(viz::Engine& engine, const std::vector<std::string>& commands, std::uint32_t timecode = 0) {
    for (const auto& c : commands) engine.queue_gui(c);
    std::vector<std::string> out;
    for (std::size_t field = 0; field < commands.size() + 2; ++field) {
        engine.field(timecode, 0);
        for (auto& m : engine.take_gui_messages()) out.push_back(std::move(m));
    }
    return out;
}

void test_gui_queue_and_startup_commands() {
    const auto root = std::filesystem::temp_directory_path() / "videlicet_artist_link_tests";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root / "data" / "scene");
    {
        std::ofstream cfg(root / "VIZ.cfg");
        cfg << "SECTION VIDEO\noutput_system = 1080P_2997_SMPTE274\n";
    }
    viz::EngineOptions options;
    options.pool = root / "data";
    options.config_directory = root;
    options.graphics_name = "Test GPU";
    viz::Engine engine(options);

    // The GUI queue is not behind the control-mode gate: the same command from the ext_queue is denied silently.
    require(!engine.execute("5 @KEY GET DATE1").has_value(), "ext_queue: denied outside control mode");
    auto out = run_gui(engine, {"1 @KEY GET DATE1"});
    require(out.size() == 1 && out[0] == "1 -1", "GUI queue: licence query answered without control mode");

    // startup.itk / startup_gui.itk, in the order the scripts send them
    out = run_gui(engine, {
        "2 @KEY GET NR1",
        "3 MAIN*HARDWARE*VIDEO_OUTPUT GET",
        "4 MAIN*HARDWARE*SYSTEM GET",
        "5 MAIN*HARDWARE*GRAPHICS GET",
        "6 MAIN*CONFIGURATION*GUI-OUTPUT*GEOMETRY GET",
        "7 MAIN*SYSTEM_GLOBALS*EDITOR_SIZE GET",
        "8 MAIN*SYSTEM_GLOBALS*OUTPUT_SIZE GET",
        "9 MAIN*SYSTEM_GLOBALS*OUTPUT_POS GET",
        "10 MAIN*CONFIGURATION*VIDEO*OUTPUT GET",
        "11 MAIN*CONFIGURATION*VIDEO*USER_DEFINED GET",
        "-1 MAIN*GLOBAL*SHOW_INFORMATION SET 1",
        "12 MAIN*GLOBAL*SHOW_INFORMATION GET",
    });
    const std::vector<std::string> expected = {
        "2 -1", "3 VIDEO_HARDWARE_CLIPSTATION", "4 INCA", "5 Test GPU", "6 SCREEN", "7 1920 1080", "8 1920 1080", "9 0 0",
        "10 1080P_2997_SMPTE274", "11 1920 1080 29.970001 0 0 0 1", "12 1",
    };
    require(out.size() == expected.size(), "number of answers: " + std::to_string(out.size()));
    for (std::size_t i = 0; i < expected.size(); ++i) expect(out[i], expected[i], "startup answer " + std::to_string(i));

    // @KEY details (CLicense::command)
    out = run_gui(engine, {"20 @KEY GET NR68", "21 @KEY GET NR69", "22 @KEY GET HARDWARE_TYPE", "23 @KEY GET SYSID", "24 @KEY GET DATE2", "25 @KEY GE"});
    require(out.size() == 6, "@KEY answers");
    expect(out[0], "20 -1", "feature 68 exists");
    expect(out[1], "21 ERROR <21 @KEY GET NR69 > : Access to Invalid Feature NumberNR69", "feature 69 does not exist (the engine joins the texts without a blank)");
    expect(out[2], "22 INCA (Test GPU, with no video))", "HARDWARE_TYPE");
    expect(out[3], "23 00 00 00 00 00 00 00 00", "SYSID without a dongle");
    expect(out[4], "24 -1", "DATE2");
    expect(out[5], "25 ERROR <25 @KEY GE > : Location @KEY needs command.", "command shorter than 3");

    // GUI-OUTPUT sublocations
    out = run_gui(engine, {"30 MAIN*CONFIGURATION*GUI-OUTPUT*CHANNEL GET", "31 MAIN*CONFIGURATION*GUI-OUTPUT*CHANNEL SET 2", "32 MAIN*CONFIGURATION*GUI-OUTPUT*CHANNEL GET",
                           "33 MAIN*CONFIGURATION*GUI-OUTPUT*CHANNEL SET SCREEN", "34 MAIN*CONFIGURATION*GUI-OUTPUT*GEOMETRY SET 1",
                           "35 MAIN*CONFIGURATION*GUI-OUTPUT*OTHER GET", "36 MAIN*CONFIGURATION*GUI-OUTPUT GET"});
    require(out.size() == 7, "GUI-OUTPUT answers");
    expect(out[0], "30 SCREEN", "channel default");
    expect(out[1], "31 ", "channel SET answers blank");
    expect(out[2], "32 2", "channel number");
    expect(out[3], "33 ", "channel SCREEN");
    expect(out[4], "34 ERROR <34 MAIN*CONFIGURATION*GUI-OUTPUT*GEOMETRY SET 1 > : Location GEOMETRY needs command GET", "GEOMETRY is GET only");
    expect(out[5], "35 ERROR <35 MAIN*CONFIGURATION*GUI-OUTPUT*OTHER GET > : Location GUI-OUTPUT needs sublocation CHANNEL or GEOMETRY", "unknown sublocation");
    expect(out[6], "36 ERROR <36 MAIN*CONFIGURATION*GUI-OUTPUT GET > : invalid location", "no sublocation");

    // Check_Command: the GUI queue is read once per field, and not in a field whose ext_queue command ran in control mode.
    engine.queue_gui("40 MAIN*GLOBAL*SHOW_INFORMATION GET");
    engine.queue_gui("41 MAIN*GLOBAL*SHOW_INFORMATION GET");
    engine.field(0, 0);
    require(engine.take_gui_messages().size() == 1, "one GUI command per field");
    engine.field(0, 0);
    require(engine.take_gui_messages().size() == 1, "the second one in the next field");
    engine.queue(1, "50 MAIN SWITCH_EXTERNAL");
    engine.field(0, 0);
    (void)engine.take_replies();
    engine.queue(1, "51 MAIN VERSION");
    engine.queue_gui("42 MAIN*GLOBAL*SHOW_INFORMATION GET");
    engine.field(0, 0);
    require(engine.take_gui_messages().empty() && !engine.take_replies().empty(), "an ext command in control mode takes the field");
    engine.field(0, 0);
    const auto later = engine.take_gui_messages();
    require(later.size() == 1 && later[0] == "42 1", "the GUI command runs in the next field");

    // an unknown pool is an error answer on the GUI queue too
    out = run_gui(engine, {"60 FOO SET 1"});
    require(out.size() == 1, "one answer for the unknown pool");
    expect(out[0], "60 ERROR <60 FOO SET 1 > : unknown pool", "error answer on the GUI queue");
    std::filesystem::remove_all(root);
}
void touch(const std::filesystem::path& file, long seconds = 1274387505) {
    std::filesystem::create_directories(file.parent_path());
    std::ofstream(file) << "x";
    const auto system = std::chrono::sys_seconds{std::chrono::seconds{seconds}};
    std::filesystem::last_write_time(file, std::chrono::clock_cast<std::filesystem::file_time_type::clock>(system));
}

void test_pool_browser() {
    const auto root = std::filesystem::temp_directory_path() / "videlicet_pool_browse_tests";
    std::filesystem::remove_all(root);
    const auto db = root / "scene";
    touch(db / "a.peak");
    touch(db / "z.peak", 1364828391);
    touch(db / "b.icon");
    touch(db / "dom" / "x.peak");
    touch(db / "dom" / "sub" / "deep.peak");
    std::filesystem::create_directories(db / "empty");
    std::filesystem::create_directories(db / ".svn");
    std::filesystem::create_directories(db / "bad(name)");
    const viz::PoolBrowser pool(db, "SCENE");

    expect(pool.get(""), "SCENE*a SCENE*z ", "GET lists the .peak files, not the icons");
    expect(pool.get("dom"), "SCENE*dom/x ", "GET in a folder");
    expect(pool.get("empty"), " ", "GET of a folder without scenes answers a blank");
    expect(pool.get("missing"), " ", "GET of a missing folder answers a blank");
    expect(pool.get_detail(""), "{SCENE*a {} {} {} 1274387505 } {SCENE*z {} {} {} 1364828391 } ", "GET_DETAIL with the modification time as %010ld");
    expect(pool.get_detail("dom/sub"), "{SCENE*dom/sub/deep {} {} {} 1274387505 } ", "GET_DETAIL in a nested folder");
    expect(pool.get_detail("a"), "{SCENE*a {} {} {} 1274387505 } ", "GET_DETAIL of one scene");
    expect(pool.get_detail("dom/x"), "{SCENE*dom/x {} {} {} 1274387505 } ", "GET_DETAIL of one scene in a folder");
    expect(pool.get_detail("nothing"), " ", "GET_DETAIL of nothing");
    expect(pool.get_groups(""), "SCENE*dom SCENE*empty ", "GET_GROUPS skips .svn and names with ( ) and the .peak / .icon files");
    expect(pool.get_groups("dom"), "SCENE*dom/sub ", "GET_GROUPS of a folder");
    expect(pool.get_groups("empty"), " ", "GET_GROUPS without sub folders answers a blank");
    expect(pool.get_groups_detail(""), "{ SCENE*dom  1 } { SCENE*empty  0 } ", "GET_GROUPS_DETAIL: the flag tells whether a folder has sub folders");
    expect(pool.get_all_groups(), "SCENE*dom SCENE*dom/sub SCENE*empty ", "GET_ALL_GROUPS walks the whole pool");
    expect(pool.get_groups_down("dom"), "SCENE*dom/sub ", "GET_GROUPS_DOWN lists below a folder");
    require(viz::valid_pool_folder_name("Azul") && !viz::valid_pool_folder_name(".svn") && !viz::valid_pool_folder_name("a/b") && !viz::valid_pool_folder_name("q?") &&
                !viz::valid_pool_folder_name("100%") && viz::valid_pool_folder_name("a b"),
            "folder name rules");
    std::filesystem::remove_all(root);
}

void test_gui_configuration_and_pools() {
    const auto root = std::filesystem::temp_directory_path() / "videlicet_artist_link_pools";
    std::filesystem::remove_all(root);
    touch(root / "data" / "scene" / "Main" / "One.peak");
    touch(root / "data" / "geom" / "g.peak");
    touch(root / "data" / "font" / "f.peak");
    touch(root / "data" / "material" / "m.peak");
    {
        std::ofstream cfg(root / "VIZ.cfg");
        // a VIZ.cfg as the engine reads it (CONFIGURATION_DATA::Load 0055C200: a line belongs to the SECTION above it; A6b)
        cfg << "SECTION VIDEO\noutput_system = 720P_5994_SMPTE296\noutput_aspect = 1.777778\nSECTION IMPORT\nimport-default = C:\\Program Files\\vizrt\\viz\nimport2-alias = Foo\nimport2-path = \\\\server\\share\\x\n"
               "SECTION ARCHIVE\narchive2-alias = Arc\narchive2-path = D:\\arch\nSECTION GUI-IMAGE-IMPORT\ncombine3-rgb = a.tif\nSECTION MAP_SERVER\nMapServerActive = 1\nSECTION RENDER_OPTIONS\ndynamic_image = 2\n"
               "SECTION SAFE_AREA\nsafe_area = 90\nSECTION TITLE_AREA\ntitle_area = 80\nSECTION AUDIO\nactive = 1\ndevice = Star Embedded Audio\ndelay = 2\n"
               "SECTION MULTICAMERA\nstate = ACTIVE\nhost_id = 3\nSECTION SCREEN_LAYOUT\nName1 = lay\nScreen1-width = 1920\n";
    }
    viz::EngineOptions options;
    options.pool = root / "data";
    options.config_directory = root;
    options.path_aliases.emplace_back("C:/Program Files/vizrt/viz", root / "local");
    viz::Engine engine(options);
    const auto out = run_gui(engine, {
        "1 SCENE GET_DETAIL",
        "2 SCENE*Main GET",
        "3 SCENE GET_GROUPS_DETAIL",
        "4 GEOM GET_DETAIL",
        "5 FONT GET",
        "6 MATERIAL GET_ALL_GROUPS",
        "7 IMAGE GET_BUILT_IN",
        "8 GEOM GET_BUILT_IN",
        "9 SHADER GET_BUILT_IN",
        "10 MAIN*CONFIGURATION*IMPORT*PATH_DEFAULT GET",
        "11 MAIN*CONFIGURATION*IMPORT*2*ALIAS GET",
        "12 MAIN*CONFIGURATION*IMPORT*2*PATH GET",
        "13 MAIN*CONFIGURATION*IMPORT*7*PATH GET",
        "14 MAIN*CONFIGURATION*ARCHIVE*2*ALIAS GET",
        "15 MAIN*CONFIGURATION*ARCHIVE*2*PATH GET",
        "16 MAIN*CONFIGURATION*ARCHIVE*2*ALIAS SET Changed",
        "17 MAIN*CONFIGURATION*ARCHIVE*2*ALIAS GET",
        "18 MAIN*CONFIGURATION*GUI-IMAGE-IMPORT*3*RGB GET",
        "19 MAIN*CONFIGURATION*GUI-IMAGE-IMPORT*3*ALPHA GET",
        "20 MAIN*CONFIGURATION*MAP_SERVER*ACTIVE GET",
        "21 MAIN*CONFIGURATION*MAP_SERVER*DLL_FOUND GET",
        "22 MAIN*CONFIGURATION*VIDEO*ASPECT GET",
        "23 MAIN*CONFIGURATION*VIDEO*SUPPORTED_FORMATS GET",
        "24 MAIN*SYSTEM*FLICKER_FILTER_SUPPORTED GET",
        "25 DEVICE GET_MAX_NUMBER",
        "26 DEVICE GET_BUILT_IN",
        "27 DEVICE*4*NAME GET",
        "28 DEVICE*3*TYPE GET",
        "29 DEVICE*DATA GET",
        "30 FUNCTION GET_BUILT_IN PLUGINTYPE_CONTAINER",
        "31 FUNCTION GET_BUILT_IN PLUGINTYPE_BOGUS",
        "32 TRIO*ACTIVE GET",
        "33 TRIO*ACTIVE SET 1",
        "34 TRIO*ACTIVE GET",
        "35 TRIO*ON_AIR_BUTTON_NAME GET",
        "36 TRIO*CHANGED_SCENES ADD SCENE*a",
        "37 TRIO*CHANGED_SCENES ADD SCENE*a",
        "38 TRIO*CHANGED_SCENES ADD SCENE*b",
        "39 TRIO*CHANGED_SCENES GET",
        "40 TRIO*CHANGED_SCENES CLEAR",
        "41 TRIO*CHANGED_SCENES GET",
        "42 TRIO WAKE_UP_TRIO",
        "43 MAIN*CONFIGURATION*SAFE_AREA GET",
        "44 MAIN*CONFIGURATION*TITLE_AREA GET",
        "45 MAIN*CONFIGURATION*SAFE_AREA SET 85.5",
        "46 MAIN*CONFIGURATION*SAFE_AREA GET",
        "47 MAIN*CONFIGURATION*AUDIO*ACTIVE GET",
        "48 MAIN*CONFIGURATION*AUDIO*DEVICE GET",
        "49 MAIN*CONFIGURATION*AUDIO*DELAY GET",
        "50 MAIN*CONFIGURATION*MULTICAMERA*STATE GET",
        "51 MAIN*CONFIGURATION*MULTICAMERA*HOST_ID GET",
        "52 MAIN*CONFIGURATION*SCREEN_LAYOUT*1 GET",
    });
    const auto find = [&](const std::string& number) -> std::string {
        for (const auto& line : out)
            if (line.rfind(number + " ", 0) == 0) return line;
        return "(missing " + number + ")";
    };
    expect(find("1"), "1  ", "the scene root holds no .peak file itself: GET_DETAIL answers a blank");
    expect(find("2"), "2 SCENE*Main/One ", "SCENE*Main GET");
    expect(find("3"), "3 { SCENE*Main  0 } ", "folders of the scene pool");
    expect(find("4"), "4 {GEOM*g {} {} {} 1274387505 } ", "geometry pool");
    expect(find("5"), "5 FONT*f ", "font pool");
    expect(find("6"), "6 ", "no folders: GET_ALL_GROUPS answers the empty string");
    expect(find("7"), "7 BUILT_IN*IMAGE*VIDEO1 BUILT_IN*IMAGE*VIDEO2 BUILT_IN*IMAGE*VIDEO3 BUILT_IN*IMAGE*VIDEO4 BUILT_IN*IMAGE*Dynamic ", "four video inputs (Videomanager::Get_No_Channels is 4) and the dynamic image from the cfg");
    expect(find("8"), "8 BUILT_IN*GEOM*TEXT BUILT_IN*GEOM*CLOCK BUILT_IN*GEOM*POLYGON", "built-in geometries");
    expect(find("9"), "9 ", "no shader plugins listed");
    expect(find("10"), "10 " + (root / "local").generic_string(), "import default: slashes replaced, then the unit's install prefix mapped onto a local directory (the UI must not be sent a C: path)");
    expect(find("11"), "11 Foo", "import alias");
    expect(find("12"), "12 \\\\server/share/x", "a network path keeps its leading double backslash (replaceAllSlashes starts at index 3)");
    expect(find("13"), "13 ", "an index above 6 gets no answer text from the handler (the command still answers a blank)");
    expect(find("14"), "14 Arc", "archive alias");
    expect(find("15"), "15 D:/arch", "archive path");
    expect(find("17"), "17 Changed", "SET changes the in-memory value");
    expect(find("18"), "18 a.tif", "combine rgb");
    expect(find("19"), "19 ", "combine alpha is empty");
    expect(find("20"), "20 1", "map server active from the cfg");
    expect(find("21"), "21 0", "no map server DLL");
    expect(find("22"), "22 1.777778", "aspect");
    require(find("23").rfind("23 480I_5994_SMPTE259_NTSC 576I_5000_SMPTE259_PAL", 0) == 0, "supported formats");
    expect(find("24"), "24 1", "flicker filter");
    expect(find("25"), "25 10", "maximum device number");
    expect(find("26"), "26  BUILT_IN*DEVICE*DataDevice BUILT_IN*DEVICE*I2AudioControl", "device plugins (in name order; no catalog, no plugin directory)");
    expect(find("27"), "27 I2AudioControl", "device 4");
    expect(find("28"), "28 Inactive", "an unused device");
    require(find("29").find("{ {I2 Audio Control } YES -1 NO NO NO NO NO NO } ") != std::string::npos && find("29").find("{ {DataPool Device } NO -1") != std::string::npos, "device data");
    require(find("30").rfind("30  BUILT_IN*FUNCTION*DataPool", 0) == 0, "function plugins start with the census list");
    expect(find("31"), "31 ERROR <31 FUNCTION GET_BUILT_IN PLUGINTYPE_BOGUS > : FUNCTION got wrong argument", "unknown plugin type");
    expect(find("32"), "32 0", "TRIO inactive");
    expect(find("34"), "34 1", "TRIO active after SET");
    expect(find("35"), "35 Trio", "button name");
    expect(find("39"), "39 SCENE*a SCENE*b ", "changed scenes without duplicates");
    expect(find("41"), "41 ", "cleared");
    expect(find("42"), "42 ERROR <42 TRIO WAKE_UP_TRIO > : Could not activate Trio, because WAKE_UP_HANDLER is not set", "no Trio window");
    expect(find("43"), "43 90.000000", "safe area (SECTION SAFE_AREA safe_area, answered with %f)");
    expect(find("44"), "44 80.000000", "title area");
    expect(find("46"), "46 85.500000", "SAFE_AREA SET changes the in-memory value");
    expect(find("47"), "47 1", "audio active");
    expect(find("48"), "48 Star Embedded Audio", "audio device");
    expect(find("49"), "49 2.000000", "audio delay");
    expect(find("50"), "50 ACTIVE", "multicamera state");
    expect(find("51"), "51 3", "multicamera host id");
    expect(find("52"), "52 1920 0 0 0 0 0 0 0 0.000000 0.000000 lay 0 0 0 0 0 0 0 0 0 0 0.000000 0.000000 0.000000 0.000000 0.000000", "screen layout 1 (Name1, Screen1-width) and zeros");
    bool announced = false;
    for (const auto& line : out) announced = announced || line == "0 TRIO_COMMAND UPDATE_TRIO_STATE";
    require(announced, "TRIO*ACTIVE SET tells the GUI (command_cb, an unnumbered `0 <command>` message)");
    std::filesystem::remove_all(root);
}
}  // namespace

int main() {
    try {
        test_everest_command();
        test_icon_commands();
        test_video_output_table();
        test_pool_browser();
        test_gui_queue_and_startup_commands();
        test_gui_configuration_and_pools();
    } catch (const std::exception& error) {
        std::cerr << "artist link test failed: " << error.what() << '\n';
        return 1;
    }
    std::cout << "artist link tests passed\n";
    return 0;
}
