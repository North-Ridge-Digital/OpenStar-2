// The archive (docs/ARTIST_ADMIN.md): ARCHIVE::command 00539170, Save_header 00537790, Save_list 005371B0, Import_object 00537A20, is_importable 005383B0,
// Add_referenced_objects 00538840 and the evFile blob primitives, against synthetic pools in a directory below the working directory (the build directory).
// The expected bytes are written here from the decompile, independently of src/archive.cpp.
#include "videlicet/archive.hpp"
#include "videlicet/peak.hpp"
#include "videlicet/peak_writer.hpp"
#include "videlicet/viz_engine.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <stdexcept>

using namespace videlicet;
namespace fs = std::filesystem;
namespace archive = videlicet::viz::archive;

namespace {

void require(bool ok, const std::string& what) {
    if (!ok) throw std::runtime_error(what);
}
void expect(const std::string& actual, const std::string& wanted, const std::string& what) {
    if (actual != wanted) throw std::runtime_error(what + ": got <" + actual + "> wanted <" + wanted + ">");
}
const fs::path work = fs::path(VIDELICET_TEST_WORK) / "archive";

void write_bytes(const fs::path& path, const std::vector<std::uint8_t>& bytes) {
    fs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
}
std::vector<std::uint8_t> read_bytes(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    return std::vector<std::uint8_t>((std::istreambuf_iterator<char>(in)), {});
}

// a token stream the way evFile writes it: FE hi lo, data with FE doubled
struct Stream {
    std::vector<std::uint8_t> b;
    void token(std::uint16_t t) { b.push_back(0xFE); b.push_back(std::uint8_t(t >> 8)); b.push_back(std::uint8_t(t)); }
    void data(const std::vector<std::uint8_t>& d) { for (auto x : d) { b.push_back(x); if (x == 0xFE) b.push_back(0xFE); } }
    void str(const std::string& s) {
        const std::uint32_t n = std::uint32_t(s.size());
        data({std::uint8_t(n), std::uint8_t(n >> 8), std::uint8_t(n >> 16), std::uint8_t(n >> 24)});
        data(std::vector<std::uint8_t>(s.begin(), s.end()));
    }
};
// a Peak file with the given payload (compression 1) as the pools hold them
std::vector<std::uint8_t> peak_file(const Stream& s, std::uint16_t type = 7, const char* kind = "Peak_Scene") {
    peak::Header h;
    h.type_id = type;
    h.kind = kind;
    h.version = "0";
    h.block_size = 102400;
    h.flags = 1u | (1u << 8);
    return peak::encode_file(h, s.b);
}

const std::vector<std::uint8_t> icon_bytes = {'P', '6', ' ', '1', ' ', '1', ' ', '2', '5', '5', '\n', 0xFE, 0xFE, 1, 0xFE, 0x00, 0xFF};
const std::vector<std::uint8_t> asset_bytes = {'a', 's', 's', 'e', 't', 0xFE, 0x7F};

// <work>/pool/<dir>/...: a scene that refers to a geometry, a font, two images (one built in) and a resource file; the geometry refers to an image
void make_pool() {
    fs::remove_all(work);
    Stream scene;
    scene.token(0x300); scene.str("ignored text, not a reference");
    scene.token(0x309); scene.str("GEOM*G/Cube");
    scene.token(0x309); scene.str("GEOM*G/Missing");   // not in the database: skipped
    scene.token(0x218); scene.str("FONT*F/Arial");
    scene.token(0x258); scene.str("IMAGE*I/Pic");
    scene.token(0x258); scene.str("BUILT_IN*IMAGE*Dynamic");   // built in: skipped
    scene.token(0xA05); scene.str("IMAGE*I/Pic");              // twice: once in the list
    scene.token(0xF10); scene.str("$DATA_ROOT/ext/a b.tif");
    write_bytes(work / "pool/scene/Main/Intro.peak", peak_file(scene));
    write_bytes(work / "pool/scene/Main/Intro.icon", icon_bytes);
    write_bytes(work / "pool/scene/Main/Intro.asset", asset_bytes);
    Stream geom;
    geom.token(0x258); geom.str("IMAGE*I/Other");
    write_bytes(work / "pool/geom/G/Cube.peak", peak_file(geom, 4, "Peak_Geom"));
    write_bytes(work / "pool/geom/G/Cube.icon", icon_bytes);
    Stream plain;
    plain.token(0x301); plain.str("x");
    for (const char* f : {"font/F/Arial", "image/I/Pic", "image/I/Other"}) write_bytes(work / ("pool/" + std::string(f) + ".peak"), peak_file(plain, 5, "Peak_Image"));
    write_bytes(work / "pool/image/I/Pic.icon", icon_bytes);
    fs::create_directories(work / "cfg");
    std::ofstream(work / "cfg" / "VIZ.cfg") << "SECTION VIDEO\noutput_system = 1080P_2997_SMPTE274\nSECTION FILE_COMPRESSION\nArchives = 1\n";
    write_bytes(work / "cfg/data/ext/a b.tif", {1, 2, 3, 0xFE, 4});   // $DATA_ROOT is ./data, relative to the unit
}

viz::EngineOptions options_for(const char* pool_dir, const char* save_dir) {
    viz::EngineOptions options;
    options.pool = work / pool_dir;
    options.config_directory = work / "cfg";
    options.save_root = work / save_dir;
    return options;
}
std::vector<std::string> run_gui(viz::Engine& engine, const std::vector<std::string>& commands) {
    for (const auto& c : commands) engine.queue_gui(c);
    std::vector<std::string> out;
    for (int field = 0; field < int(commands.size()) + 3; ++field) {
        engine.field(std::uint32_t(field), std::uint64_t(field) * 16);
        for (auto& m : engine.take_gui_messages()) out.push_back(std::move(m));
    }
    return out;
}
std::string find(const std::vector<std::string>& out, const std::string& number) {
    for (const auto& line : out) if (line.rfind(number + " ", 0) == 0 || line == number) return line;
    return "(missing " + number + ")";
}

// ---- the lists --------------------------------------------------------------------------------------------------------------------------------------------
void test_lists_and_references() {
    make_pool();
    viz::Engine engine(options_for("pool", "save1"));
    auto out = run_gui(engine, {"1 ARCHIVE*SCENE ADD SCENE*Main/Intro SCENE*Main/Nope", "2 ARCHIVE*SCENE GET", "3 ARCHIVE*GEOM GET", "4 ARCHIVE*FONT GET", "5 ARCHIVE*IMAGE GET",
                                 "6 ARCHIVE*RESOURCES GET", "7 ARCHIVE*MATERIAL GET", "8 ARCHIVE*BOGUS GET", "9 ARCHIVE*SCENE BOGUS", "10 ARCHIVE GET"});
    expect(find(out, "2"), "2 SCENE*Main/Intro ", "the scene is listed, the one that is not in the database is not");
    expect(find(out, "3"), "3 GEOM*G/Cube ", "a geometry the scene refers to (and exists) is added, the missing one is not");
    expect(find(out, "4"), "4 FONT*F/Arial ", "font");
    expect(find(out, "5"), "5 IMAGE*I/Other IMAGE*I/Pic ", "images: the geometry's first (the scan recurses at the geometry token), then the scene's; the built in image and the repeated one are not added");
    expect(find(out, "6"), "6 $DATA_ROOT/ext/a|b.tif ", "a resource file: spaces become '|'");
    expect(find(out, "7"), "7 ", "no material");
    expect(find(out, "8").substr(0, 22), "8 ERROR <8 ARCHIVE*BOG", "unknown pool");
    require(find(out, "8").find("invalid POOL") != std::string::npos, "invalid POOL");
    require(find(out, "9").find("invalid command") != std::string::npos, "invalid command");
    require(find(out, "10").find("Invalid Location") != std::string::npos, "ARCHIVE alone has no pool");
    out = run_gui(engine, {"11 ARCHIVE*IMAGE REMOVE IMAGE*I/Other", "12 ARCHIVE*IMAGE GET", "13 ARCHIVE*SCENE REMOVE_ALL", "14 ARCHIVE*SCENE GET", "15 ARCHIVE*IMAGE SIMPLE_ADD IMAGE*I/Other", "16 ARCHIVE*IMAGE GET"});
    expect(find(out, "12"), "12 IMAGE*I/Pic ", "REMOVE");
    expect(find(out, "14"), "14 ", "REMOVE_ALL");
    expect(find(out, "16"), "16 IMAGE*I/Pic IMAGE*I/Other ", "SIMPLE_ADD");
}

// ---- STORE: the bytes -------------------------------------------------------------------------------------------------------------------------------------
void test_store_bytes() {
    make_pool();
    viz::Engine engine(options_for("pool", "save1"));
    auto out = run_gui(engine, {"1 ARCHIVE STORE \"" + (work / "save1/archive/none").generic_string() + "\"", "2 ARCHIVE*GEOM SIMPLE_ADD GEOM*G/Cube",
                                 "3 ARCHIVE STORE \"" + (work / "save1/archive/one").generic_string() + "\"", "4 ARCHIVE STORE \"" + (work / "save1/archive/one").generic_string() + "\"",
                                 "5 ARCHIVE STORE \"" + (work / "save1/archive/one").generic_string() + "\" FORCE", "6 ARCHIVE STORE \"" + (work / "elsewhere/one").generic_string() + "\"",
                                 "7 ARCHIVE STORE"});
    require(find(out, "1").find("no Objects selected") != std::string::npos, "an empty archive is refused: " + find(out, "1"));
    expect(find(out, "3"), "3 " + (work / "save1/archive/one").generic_string() + ".eva", "STORE answers the file name with .eva");
    require(find(out, "4").find("exists, can not create Archive") != std::string::npos, "an existing archive is not replaced: " + find(out, "4"));
    expect(find(out, "5"), "5 " + (work / "save1/archive/one").generic_string() + ".eva", "FORCE replaces it");
    require(find(out, "6").find("is refused") != std::string::npos, "an archive outside the save root is refused: " + find(out, "6"));
    require(find(out, "7").find("STORE needs archive name as argument") != std::string::npos, "STORE without a name: " + find(out, "7"));
    const auto file = peak::load(work / "save1/archive/one.eva");
    require(file.header.type_id == 1 && file.header.kind == "Peak_Archive", "the header is Peak_Archive (type 1)");
    require(((file.header.flags >> 8) & 255) == 1, "compressed with the Archives level of VIZ.cfg");
    // the expected payload, built here: the header block with one geometry entry (no children), then the entry with its files
    Stream want;
    want.token(0xF0C);
    for (std::uint16_t list : {0xF00, 0xF01, 0xF02, 0xF03, 0xF0D, 0xF11}) {
        want.token(list);
        if (list == 0xF01) {
            want.token(0xF05); want.str("GEOM*G/Cube");
            want.token(0xF09);
            want.token(std::uint16_t(~0xF09));
        }
        want.token(std::uint16_t(~list));
    }
    want.token(std::uint16_t(~0xF0C));
    want.token(0xF04);
    want.token(0xF05); want.str("GEOM*G/Cube");
    want.token(0xF07);
    want.token(0xF0B);
    const auto peak_bytes = read_bytes(work / "pool/geom/G/Cube.peak");
    want.data({1});                                                     // raw
    want.data({std::uint8_t(peak_bytes.size()), std::uint8_t(peak_bytes.size() >> 8), std::uint8_t(peak_bytes.size() >> 16), std::uint8_t(peak_bytes.size() >> 24)});
    want.b.insert(want.b.end(), peak_bytes.begin(), peak_bytes.end());  // raw: the bytes as they are, not escaped
    want.token(std::uint16_t(~0xF0B));
    want.token(std::uint16_t(~0xF07));
    want.token(0xF06);
    want.token(0xF0B);
    want.data({0});                                                     // not raw: escaped
    want.data({std::uint8_t(icon_bytes.size()), 0, 0, 0});
    want.data(icon_bytes);
    want.token(std::uint16_t(~0xF0B));
    want.token(std::uint16_t(~0xF06));
    want.token(std::uint16_t(~0xF04));
    // (the geometry has no .asset file: no F08 block)
    require(file.payload == want.b, "the payload equals the one built from the decompile (" + std::to_string(file.payload.size()) + " against " + std::to_string(want.b.size()) + " bytes)");
}

// ---- STORE, then IMPORT into another pool --------------------------------------------------------------------------------------------------------------------
void test_round_trip() {
    make_pool();
    {
        viz::Engine engine(options_for("pool", "save1"));
        auto out = run_gui(engine, {"1 ARCHIVE*SCENE ADD SCENE*Main/Intro", "2 ARCHIVE STORE \"" + (work / "save1/archive/all").generic_string() + "\""});
        require(find(out, "2").find(".eva") != std::string::npos, "stored: " + find(out, "2"));
    }
    const std::string eva = (work / "save1/archive/all.eva").generic_string();
    fs::create_directories(work / "empty");
    viz::Engine engine(options_for("empty", "save2"));
    fs::create_directories(work / "save2/archive");
    fs::copy_file(work / "save1/archive/all.eva", work / "save2/archive/all.eva");
    write_bytes(work / "save2/archive/readme.txt", {'h', 'i'});
    const std::string eva2 = (work / "save2/archive/all.eva").generic_string();
    // what the Import view lists for the directory
    auto out = run_gui(engine, {"1 MAIN IS_IMPORTABLE " + (work / "save2/archive").generic_string(), "2 MAIN IS_IMPORTABLE " + eva2, "3 MAIN IS_IMPORTABLE " + (work / "save2/archive/readme.txt").generic_string(), "4 MAIN IS_IMPORTABLE " + (work / "cfg/VIZ.cfg").generic_string()});
    const std::string expected_contents = "ARCHIVE { { SCENE*Main/Intro { GEOM*G/Cube FONT*F/Arial IMAGE*I/Pic $DATA_ROOT/ext/a|b.tif } } { GEOM*G/Cube { IMAGE*I/Other } } { FONT*F/Arial { } } "
                                          "{ IMAGE*I/Other { } } { IMAGE*I/Pic { } } { $DATA_ROOT/ext/a|b.tif { } } } ";
    expect(find(out, "2"), "2 " + expected_contents, "is_importable lists every entry of the header with its children");
    require(find(out, "1").find("{" + expected_contents + " \"all.eva\" ") != std::string::npos, "the directory lists the archive: " + find(out, "1"));
    expect(find(out, "3"), "3 0", "a file nothing knows answers 0");
    expect(find(out, "4"), "4 0", "a file outside the save root is read like any local file (viz.exe reads any local path): VIZ.cfg is not importable");
    // import two of the objects (the geometry is not imported with the scene: the import list names what is wanted)
    out = run_gui(engine, {"1 ARCHIVE IMPORT \"" + eva2 + "\" SCENE*Main/Intro GEOM*G/Cube IMAGE*I/Pic", "2 SCENE GET_ALL_GROUPS", "3 GEOM*G GET"});
    expect(find(out, "1"), "1 ", "a successful import answers nothing");
    for (const char* f : {"scene/Main/Intro.peak", "scene/Main/Intro.icon", "scene/Main/Intro.asset", "geom/G/Cube.peak", "geom/G/Cube.icon", "image/I/Pic.peak", "image/I/Pic.icon"}) {
        require(fs::exists(work / "save2" / f), std::string("imported ") + f);
        require(read_bytes(work / "save2" / f) == read_bytes(work / "pool" / f), std::string("byte for byte: ") + f);
    }
    require(!fs::exists(work / "save2/font/F/Arial.peak"), "what was not named is not imported");
    require(!fs::exists(work / "save2/geom/G/Cube.asset"), "no asset block, no asset file");
    // objects that exist are not replaced without IMPORT_FORCE, and the answer names them
    write_bytes(work / "save2/geom/G/Cube.icon", read_bytes(work / "pool/geom/G/Cube.icon"));
    write_bytes(work / "save2/scene/Main/Intro.peak", {9, 9, 9});
    out = run_gui(engine, {"1 ARCHIVE IMPORT \"" + eva2 + "\" SCENE*Main/Intro IMAGE*I/Pic"});
    expect(find(out, "1"), "1 SCENE*Main/Intro IMAGE*I/Pic ", "the objects that exist are answered");
    require(read_bytes(work / "save2/scene/Main/Intro.peak").size() == 3, "and nothing was replaced");
    out = run_gui(engine, {"2 ARCHIVE IMPORT_FORCE \"" + eva2 + "\" SCENE*Main/Intro"});
    expect(find(out, "2"), "2 ", "IMPORT_FORCE");
    require(read_bytes(work / "save2/scene/Main/Intro.peak") == read_bytes(work / "pool/scene/Main/Intro.peak"), "IMPORT_FORCE replaces it");
    // IMPORT_ALL imports everything the archive lists (the resource goes to <save root>/resources)
    fs::remove_all(work / "save2/scene");
    fs::remove_all(work / "save2/geom");
    out = run_gui(engine, {"1 ARCHIVE IMPORT_ALL \"" + eva2 + "\""});
    require(fs::exists(work / "save2/font/F/Arial.peak") && fs::exists(work / "save2/image/I/Other.peak") && fs::exists(work / "save2/scene/Main/Intro.peak"), "IMPORT_ALL imports every entry");
    require(fs::exists(work / "save2/resources/data/ext/a b.tif") && read_bytes(work / "save2/resources/data/ext/a b.tif") == read_bytes(work / "cfg/data/ext/a b.tif"), "a resource file ($DATA_ROOT/ext/a b.tif of the unit lands below <save root>/resources)");
    out = run_gui(engine, {"1 ARCHIVE IMPORT \"" + (work / "save2/archive/missing.eva").generic_string() + "\" SCENE*A", "2 ARCHIVE IMPORT \"" + eva2 + "\"", "3 ARCHIVE IMPORT_ALL"});
    // Import_object 00537A20: evFile::open fails -> -1, no file counted
    expect(find(out, "1"), "1 ERROR <1 ARCHIVE IMPORT \"" + (work / "save2/archive/missing.eva").generic_string() + "\" SCENE*A > : failed to import 0 files (error -1)", "a missing archive");
    expect(find(out, "2"), "2 ", "a quoted archive and no objects imports nothing (the list is empty)");
    {
        // getLocalArchiveFileName 00536CA0 passes a local name through: an archive outside the save root is read, and what it holds lands in the save root; IMPORT_ALL of a file
        // that is no archive is "bad archive"; only a URL (downloadFileToTempLocation) is a stop, the host makes no network connection
        fs::create_directories(work / "outside");
        fs::copy_file(eva2, work / "outside/all.eva", fs::copy_options::overwrite_existing);
        fs::remove_all(work / "save2/font");
        const auto o = run_gui(engine, {"1 ARCHIVE IMPORT \"" + (work / "outside/all.eva").generic_string() + "\" FONT*F/Arial", "2 ARCHIVE IMPORT_ALL \"" + (work / "outside/none.eva").generic_string() + "\"",
                                        "3 ARCHIVE IMPORT_ALL \"" + (work / "save2/archive/readme.txt").generic_string() + "\"", "4 ARCHIVE IMPORT_FORCE \"http://example.invalid/a.eva\" SCENE*A"});
        expect(find(o, "1"), "1 ", "an archive outside the save root imports");
        require(fs::exists(work / "save2/font/F/Arial.peak") && !fs::exists(work / "outside/font"), "into the save root only");
        require(find(o, "2").find("bad archive") != std::string::npos, "IMPORT_ALL of a missing file: " + find(o, "2"));
        require(find(o, "3").find("bad archive") != std::string::npos, "IMPORT_ALL of a file that is no archive: " + find(o, "3"));
        require(find(o, "4").find("not reconstructed") != std::string::npos && find(o, "4").find("downloadFileToTempLocation") != std::string::npos, "a URL is the one stop: " + find(o, "4"));
    }
    const auto out4 = run_gui(engine, {"4 ARCHIVE IMPORT " + eva2});
    require(find(out4, "4").find("IMPORT needs archive file and object files as parameter") != std::string::npos, "the unquoted form needs objects: " + find(out4, "4"));
    require(find(out, "3").find("needs archive location") != std::string::npos, "IMPORT_ALL without a file: " + find(out, "3"));
}

void test_module_functions() {
    require(archive::pool_of_location("SCENE*a/b") == "SCENE" && archive::pool_of_location("plain").empty(), "pool_of_location");
    require(archive::group_of_location("SCENE*a/b") == "a/b" && archive::group_of_location("plain") == "plain", "group_of_location");
    // a stream with a doubled FE inside a string is read back whole
    Stream s;
    s.token(0xF0C); s.token(std::uint16_t(~0xF0C));
    s.token(0xF05); s.str(std::string("GEOM*a") + char(0xFE) + "b");
    write_bytes(work / "fe.eva", peak_file(s, 1, "Peak_Archive"));
    expect(archive::is_importable(work / "fe.eva"), std::string("ARCHIVE { } "), "the header ends the scan: the entry after it is not listed");
    require(archive::is_importable(work / "cfg/VIZ.cfg").empty(), "a text file is no archive");
    Stream t;
    t.token(0xF05); t.str(std::string("GEOM*a") + char(0xFE) + "b"); t.token(0xF09); t.token(0xF0A); t.str("IMAGE*x\\y"); t.token(0xF0F6);
    t.token(0xF0F3);
    write_bytes(work / "fe2.eva", peak_file(t, 1, "Peak_Archive"));
    expect(archive::is_importable(work / "fe2.eva"), std::string("ARCHIVE { { GEOM*a") + char(0xFE) + "b { IMAGE*x/y } } } ", "FE inside a string, and backslashes become slashes");
}

}  // namespace

int main() {
    try {
        test_lists_and_references();
        test_store_bytes();
        test_round_trip();
        test_module_functions();
    } catch (const std::exception& e) {
        std::cerr << "archive test failed: " << e.what() << '\n';
        return 1;
    }
    std::cout << "archive tests passed\n";
    return 0;
}
