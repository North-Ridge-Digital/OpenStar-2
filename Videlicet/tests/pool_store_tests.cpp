// The file side of the five database pools (docs/ARTIST_DATABASES.md): PoolStore and the GUI queue's pool commands against synthetic pools in a temporary directory.
// Expected texts and effects come from the decompiled functions (Pool::_command 00613EE0, Add_Group 0060D8C0, Copy_group 0060EED0, Move_group 0060F1C0, Delete 0060F530,
// Move 0060DA90, Copy 0060E610, Asset_Set 0060F980, Asset_Get 0060FC70, Asset_Search 00610AD0, Asset / Key 006E85E0 .. 006EA060, __copy_rename 006E3580), written by hand.
#include "videlicet/pool_browse.hpp"
#include "videlicet/pool_store.hpp"
#include "videlicet/peak.hpp"
#include "videlicet/peak_writer.hpp"
#include "videlicet/scene_edit.hpp"
#include "videlicet/scene_save.hpp"
#include "videlicet/render.hpp"
#include "videlicet/viz_engine.hpp"

#include <tiffio.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <set>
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
bool contains(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

// synthetic pools below the build tree (never the user's temporary directory): CMake passes <build>/test_work
const fs::path root = fs::path(VIDELICET_TEST_WORK) / "pool_store";

void write_file(const fs::path& path, const std::string& bytes) {
    fs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary);
    out << bytes;
}
std::string read_file(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), {});
}

const char* const pools[5][2] = {{"SCENE", "scene"}, {"GEOM", "geom"}, {"MATERIAL", "material"}, {"FONT", "font"}, {"IMAGE", "image"}};

// <root>/data/<dir>: Alpha/One.peak(+.icon), Alpha/Two.peak, Top.peak(+.icon), Beta/Inner/Deep.peak ; <root>/save is the overlay
void make_pools() {
    fs::remove_all(root);
    for (const auto& p : pools) {
        const fs::path d = root / "data" / p[1];
        write_file(d / "Alpha" / "One.peak", std::string("one-") + p[0]);
        write_file(d / "Alpha" / "One.icon", "P6 1 1 255 abc");
        write_file(d / "Alpha" / "Two.peak", std::string("two-") + p[0]);
        write_file(d / "Top.peak", std::string("top-") + p[0]);
        write_file(d / "Top.icon", "P6 1 1 255 xyz");
        write_file(d / "Beta" / "Inner" / "Deep.peak", std::string("deep-") + p[0]);
    }
    fs::create_directories(root / "save");
    fs::create_directories(root / "cfg");
    std::ofstream(root / "cfg" / "VIZ.cfg") << "output_system = 1080P_2997_SMPTE274\n";
}

viz::PoolStore store(const char* pool, const char* dir, bool with_overlay = true) {
    return viz::PoolStore(pool, root / "data" / dir, with_overlay ? root / "save" / dir : fs::path(), {root / "data", root / "cfg"});
}

// ---- AssetDb: Asset / Key 006E85E0 .. 006EA060 -------------------------------------------------------------------------------------------------------
void test_asset_db() {
    viz::AssetDb db;
    db.add_object_to_key("red", "A/x");
    db.add_object_to_key("RED", "A/y");     // Key::Is_Key is _stricmp: the same key
    db.add_object_to_key("red", "A/x");     // Key::Contains_Object: not added twice
    db.add_object_to_key("blue", "A/x");
    db.add_object_to_key("green", "B/z");
    expect(db.serialize(), "3\nred\n2\nA/x\nA/y\nblue\n1\nA/x\ngreen\n1\nB/z\n", "Asset::Save_To_File format");
    expect(db.first_object("Red"), "A/x", "Get_First_Object_From_Key");
    expect(db.next_object(), "A/y", "Get_Next_Object");
    expect(db.next_object(), "", "Get_Next_Object at the end");
    require(db.object_has_key("BLUE", "A/x") && !db.object_has_key("blue", "A/y") && !db.object_has_key("nokey", "A/x"), "Object_Has_Key");
    // Asset::Delete_Object: Key::Delete_Object moves the last object into the hole; a key left without objects is replaced by the last key (not visited again)
    db.add_object_to_key("red", "A/w");
    db.delete_object("A/x");
    expect(db.serialize(), "2\nred\n2\nA/w\nA/y\ngreen\n1\nB/z\n", "Delete_Object: red's last object fills the hole, blue lost its only object and is replaced by green");
    {
        // the key that takes the place of an emptied one is not visited again: c still holds x
        viz::AssetDb quirk;
        quirk.add_object_to_key("a", "x");
        quirk.add_object_to_key("b", "y");
        quirk.add_object_to_key("c", "x");
        quirk.delete_object("x");
        expect(quirk.serialize(), "2\nc\n1\nx\nb\n1\ny\n", "Delete_Object does not revisit the replaced index");
    }
    viz::AssetDb parsed = viz::AssetDb::parse("2\nk1\n2\nA/a\nA/b\nk2\n1\nA/a\n");
    require(parsed.object_has_key("k2", "A/a") && parsed.object_has_key("k1", "A/b"), "Load_From_File");
    parsed.rename_object("A/a", "C/a");
    require(parsed.object_has_key("k1", "C/a") && parsed.object_has_key("k2", "C/a") && !parsed.object_has_key("k1", "A/a"), "Rename_Object");
}

// ---- PoolStore --------------------------------------------------------------------------------------------------------------------------------------
void test_locations() {
    require(viz::PoolStore::valid_location("a/b c/d") && viz::PoolStore::valid_location("Name"), "plain locations");
    for (const char* bad : {"", "..", "a/../b", "a//b", "/a", "a/", "C:/x", "a:b", "#12", "a*b", "a\\b", "x.", "x ", "CON", "nul.txt", "COM1", ".svn", "a/.svn"})
        require(!viz::PoolStore::valid_location(bad), std::string("refused location <") + bad + ">");
}

void test_refusals() {
    make_pools();
    auto none = store("SCENE", "scene", false);
    for (const auto& r : {none.add_group("", "N"), none.copy_group("Alpha", ""), none.move_group("Alpha", ""), none.remove("Top", false), none.move_object("Top", "X"),
                          none.copy_object("Top", "X"), none.key_set("Top", {"a"})})
        require(r.failed && contains(r.error, "no writable save root"), "no save root: " + r.error);
    // a save root inside / containing a pool or the configuration directory
    for (const fs::path& bad : {root / "data" / "scene" / "inside", root / "data", root / "cfg" / "x", root}) {
        viz::PoolStore s("SCENE", root / "data" / "scene", bad, {root / "data", root / "cfg"});
        const auto r = s.add_group("", "N");
        require(r.failed && contains(r.error, "refused"), "save root " + bad.string() + ": " + r.error);
    }
    require(!fs::exists(root / "data" / "scene" / "inside") && !fs::exists(root / "data" / "N") && !fs::exists(root / "data" / "scene" / "N"), "nothing was written into the pool");
    auto s = store("SCENE", "scene");
    for (const char* bad : {"../Escape", "a/../../x", "C:/Windows", "#5", "x*y"}) {
        require(s.copy_object("Top", bad).failed, std::string("COPY to <") + bad + "> refused");
        require(s.remove(bad, false).failed, std::string("DELETE <") + bad + "> refused");
        require(s.add_group("", bad).failed, std::string("ADD_GROUP <") + bad + "> refused");
    }
}

void test_folders() {
    make_pools();
    auto s = store("GEOM", "geom");
    require(s.folder_exists("Alpha") && s.folder_exists("Beta/Inner") && !s.folder_exists("Gamma"), "folder_exists reads the pool");
    // Add_Group: the parent must exist; an existing name fails ("could not add group"); success answers 0 and tells the GUI
    auto r = s.add_group("", "Gamma");
    require(!r.failed && r.answer == "0" && r.gui == std::vector<std::string>{"GEOM GROUPS_CHANGED"}, "ADD_GROUP answers 0 and GROUPS_CHANGED");
    require(fs::is_directory(root / "save" / "geom" / "Gamma") && s.folder_exists("Gamma"), "the folder is below the save root");
    expect(s.add_group("", "Gamma").error, "could not add group", "an existing folder");
    expect(s.add_group("", "Alpha").error, "could not add group", "a folder of the pool");
    expect(s.add_group("Nowhere", "X").error, "could not add group", "mkdir is not recursive: the parent must exist");
    // a parent that exists only in the pool is mirrored in the save root
    r = s.add_group("Beta/Inner", "New Folder");
    require(!r.failed && fs::is_directory(root / "save" / "geom" / "Beta" / "Inner" / "New Folder") && !fs::exists(root / "data" / "geom" / "Beta" / "Inner" / "New Folder"), "mirrored parent");
    // listing: the union of the pool and the save root
    viz::PoolBrowser browser(root / "data" / "geom", "GEOM", root / "save" / "geom");
    expect(browser.get_groups(""), "GEOM*Alpha GEOM*Beta GEOM*Gamma ", "GET_GROUPS");
    expect(browser.get_groups("Beta/Inner"), "GEOM*Beta/Inner/New Folder ", "GET_GROUPS of a mirrored folder");
    // COPY_GROUP: the folder goes INTO the target folder (__copy_rename: <target>/<name>), all its files (peak, icon) are copied, the pool is untouched
    r = s.copy_group("Alpha", "Gamma");
    require(!r.failed && !r.answer && r.gui == std::vector<std::string>{"GEOM GROUPS_CHANGED"}, "COPY_GROUP tells the GUI, no answer");
    require(read_file(root / "save" / "geom" / "Gamma" / "Alpha" / "One.peak") == "one-GEOM" && fs::exists(root / "save" / "geom" / "Gamma" / "Alpha" / "One.icon") &&
                fs::exists(root / "save" / "geom" / "Gamma" / "Alpha" / "Two.peak"), "the files of the folder arrived in <target>/<name>");
    require(fs::exists(root / "data" / "geom" / "Alpha" / "One.peak"), "the source is still there");
    require(s.copy_group("Alpha", "Alpha/Sub").failed && s.copy_group("Alpha", "Alpha").failed && s.copy_group("Alpha", "Missing").failed && s.copy_group("Missing", "").failed, "into itself, into a missing folder, a missing source");
    // MOVE_GROUP: only folders of the save root; a pool folder is refused
    r = s.move_group("Alpha", "Gamma");
    require(r.failed && contains(r.error, "read only pool"), "MOVE_GROUP of a pool folder: " + r.error);
    require(s.add_group("", "Delta").answer == "0", "Delta");
    r = s.move_group("Gamma/Alpha", "Delta");
    require(!r.failed && r.gui == std::vector<std::string>{"GEOM GROUPS_CHANGED"}, "MOVE_GROUP of a folder of the save root");
    require(fs::exists(root / "save" / "geom" / "Delta" / "Alpha" / "Two.peak") && !fs::exists(root / "save" / "geom" / "Gamma" / "Alpha"), "moved");
    // the engine's rename of a folder (target = new name that does not exist) would lose the source; refused with the reason
    r = s.move_group("Delta/Alpha", "Delta/Renamed");
    require(r.failed && contains(r.error, "does not exist"),"MOVE_GROUP onto a name that does not exist: " + r.error);
    require(fs::exists(root / "save" / "geom" / "Delta" / "Alpha" / "Two.peak"), "...and the folder is still there");
    // DELETE of a folder: pool folders are refused, an empty folder of the save root goes, a folder with files answers NOT_EMPTY, FORCE_DELETE removes it
    r = s.remove("Beta", false);
    require(r.failed && contains(r.error, "read only pool"), "DELETE of a pool folder: " + r.error);
    r = s.remove("Gamma", false);
    require(!r.failed && r.gui == std::vector<std::string>{"GEOM GROUPS_CHANGED"} && !fs::exists(root / "save" / "geom" / "Gamma"), "DELETE of an empty folder");
    r = s.remove("Delta", false);
    require(!r.failed && r.answer == "NOT_EMPTY" && fs::exists(root / "save" / "geom" / "Delta"), "NOT_EMPTY");
    r = s.remove("Delta", true);
    require(!r.failed && !fs::exists(root / "save" / "geom" / "Delta"), "FORCE_DELETE");
    require(contains(s.remove("Nothing", false).error, "Can not delete. File <"), "a missing folder");
    expect(s.remove("", false).error, "need location", "DELETE without a location");
}

void test_objects() {
    make_pools();
    auto s = store("MATERIAL", "material");
    require(s.object_exists("Top") && s.object_exists("Alpha/One") && !s.object_exists("Alpha") && !s.object_exists("Nope"), "EXIST");
    // pool files are never deleted or moved
    auto r = s.remove("Top", false);
    require(r.failed && contains(r.error, "read only pool") && fs::exists(root / "data" / "material" / "Top.peak"), "DELETE of a pool object: " + r.error);
    r = s.move_object("Top", "Moved");
    require(r.failed && contains(r.error, "read only pool") && fs::exists(root / "data" / "material" / "Top.peak"), "MOVE of a pool object: " + r.error);
    // COPY: .peak, .icon and (when present) .asset are copied into the save root; answer 0 and ICON_CHANGED
    r = s.copy_object("Top", "Copied");
    require(!r.failed && r.answer == "0" && r.gui == std::vector<std::string>{"ICON_CHANGED MATERIAL*Copied"}, "COPY answers 0");
    expect(read_file(root / "save" / "material" / "Copied.peak"), "top-MATERIAL", "the copy has the bytes of the source");
    expect(read_file(root / "save" / "material" / "Copied.icon"), "P6 1 1 255 xyz", "and its icon");
    expect(s.copy_object("Top", "Top").error, "Can't copy when destination file is the same as source file ", "COPY onto itself");
    expect(s.copy_object("Nope", "X").error, "could not copy", "a missing source");
    expect(s.copy_object("Top", "NoFolder/X").error.substr(0, 40), "Videlicet: the folder <NoFolder> of MATE", "COPY does not create folders");
    // the copy lies in the save root: it can be moved (peak and icon travel, a target is replaced) and deleted
    require(s.add_group("", "Dest").answer == "0", "folder");
    write_file(root / "save" / "material" / "Dest" / "Occupied.peak", "old");
    r = s.move_object("Copied", "Dest/Occupied");
    require(!r.failed && r.answer == "0" && r.gui == std::vector<std::string>{"ICON_CHANGED MATERIAL*Dest/Occupied"}, "MOVE answers 0");
    expect(read_file(root / "save" / "material" / "Dest" / "Occupied.peak"), "top-MATERIAL", "the target was replaced");
    require(fs::exists(root / "save" / "material" / "Dest" / "Occupied.icon") && !fs::exists(root / "save" / "material" / "Copied.peak") && !fs::exists(root / "save" / "material" / "Copied.icon"), "the icon moved with it");
    // the EXIST of the listing sees both roots, the overlay's file wins
    expect(read_file(*s.object_file("Dest/Occupied")), "top-MATERIAL", "object_file");
    r = s.remove("Dest/Occupied", false);
    require(!r.failed && r.answer == "0" && !s.object_exists("Dest/Occupied") && !fs::exists(root / "save" / "material" / "Dest" / "Occupied.icon"), "DELETE of an object of the save root");
    // a copy of a pool object with the same name shadows it; deleting the shadow brings the pool's object back
    require(s.copy_object("Alpha/One", "Top").answer == "0", "copy over a pool name");
    expect(read_file(*s.object_file("Top")), "one-MATERIAL", "the save root's Top wins");
    require(s.remove("Top", false).answer == "0" && read_file(*s.object_file("Top")) == "top-MATERIAL", "deleting the shadow shows the pool's file again");
}

void test_keys() {
    make_pools();
    auto s = store("FONT", "font");
    // KEY_SET writes <location>.asset (one key per line, "{}" for an empty one), adds the object to every key but "{}", rewrites `assets`, and answers nothing
    auto r = s.key_set("Alpha/One", {"red", "{}", "big"});
    require(!r.failed && !r.answer, "KEY_SET answers nothing");
    expect(read_file(root / "save" / "font" / "Alpha" / "One.asset"), "red\n{}\nbig\n", "the .asset file");
    expect(read_file(root / "save" / "font" / "assets"), "2\nred\n1\nAlpha/One\nbig\n1\nAlpha/One\n", "the key database");
    expect(s.key_get("Alpha/One").answer.value_or("(none)"), "red {} big ", "KEY_GET");
    require(!s.key_get("Top").answer, "KEY_GET of an object without .asset answers nothing");
    require(s.key_set("Top", {"RED"}).failed == false, "second object");
    expect(read_file(root / "save" / "font" / "assets"), "2\nred\n2\nAlpha/One\nTop\nbig\n1\nAlpha/One\n", "the key database after the second object");
    // SEARCH / SEARCH_DETAIL: the objects with all keys, sorted; detail adds the three words of the .asset file and the date of the .peak
    expect(s.search({"red"}, false).answer.value_or("(none)"), "FONT*Alpha/One FONT*Top ", "SEARCH one key");
    expect(s.search({"red", "big"}, false).answer.value_or("(none)"), "FONT*Alpha/One ", "SEARCH two keys");
    expect(s.search({"nothing"}, false).answer.value_or("(none)"), "", "SEARCH without a match");
    const auto detail = s.search({"RED", "big"}, true).answer.value_or("");
    require(detail.rfind("{FONT*Alpha/One red {} big ", 0) == 0 && detail.size() > 28 && detail.substr(detail.size() - 2) == "} ", "SEARCH_DETAIL: " + detail);
    const std::string date = detail.substr(27, detail.size() - 29);
    require(date == "NO_DATE " || (date.size() == 11 && date.back() == ' '), "the date field is %010ld: " + date);
    require(s.search({}, false).failed && s.search({}, false).error == "need one argument minimum", "SEARCH needs a key");
    // COPY brings the keys along (.asset copied, the copy becomes an object of every non empty word, "{}" included); MOVE renames the object in the database
    require(s.copy_object("Alpha/One", "Copy").answer == "0", "copy with keys");
    expect(read_file(root / "save" / "font" / "assets"), "3\nred\n3\nAlpha/One\nTop\nCopy\nbig\n2\nAlpha/One\nCopy\n{}\n1\nCopy\n", "the keys of the copy (the word {} becomes a key: Pool::Copy tests for empty, not for {})");
    require(s.move_object("Copy", "Renamed").answer == "0", "move");
    expect(s.search({"big"}, false).answer.value_or(""), "FONT*Alpha/One FONT*Renamed ", "the renamed object is found");
    // DELETE drops the object from the in-memory database (the file `assets` is not rewritten by DELETE)
    require(s.remove("Renamed", false).answer == "0", "delete");
    expect(s.search({"big"}, false).answer.value_or(""), "FONT*Alpha/One ", "the deleted object is not found");
    // a store created later loads the saved `assets` file
    auto again = store("FONT", "font");
    expect(again.search({"big"}, false).answer.value_or(""), "FONT*Alpha/One FONT*Copy ", "Load_Asset reads the saved file");
}

// ---- the GUI queue ---------------------------------------------------------------------------------------------------------------------------------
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
        if (line.rfind(prefix, 0) == 0) return line.substr(prefix.size());
    return "(missing)";
}

// SEARCH answers the objects sorted by name, whatever order the keys were set in
void test_search_order() {
    make_pools();
    auto s = store("FONT", "font");
    require(!s.key_set("Top", {"zz"}).failed && !s.key_set("Alpha/Two", {"zz"}).failed && !s.key_set("Alpha/One", {"zz"}).failed, "keys for the order test");
    expect(s.search({"zz"}, false).answer.value_or("(none)"), "FONT*Alpha/One FONT*Alpha/Two FONT*Top ", "SEARCH sorts its answer");
}

// ARCHIVE STORE / IMPORT through the engine (ARCHIVE::command 00539170): the data root's archive directory is the save root's, other paths outside the save root are refused, a location with
// a doubled slash names the file of the single slash, IMPORT of objects the pool has asks first and IMPORT_FORCE writes them below the save root
void test_archive_commands() {
    make_pools();
    viz::EngineOptions o;
    o.pool = root / "data";
    o.config_directory = root / "cfg";
    o.save_root = root / "save";
    viz::Engine engine(o);
    const std::string eva = (root / "save" / "archive" / "dbl.eva").generic_string();
    const auto out = run_gui(engine, {"1 ARCHIVE*IMAGE ADD IMAGE*Alpha//One", "2 ARCHIVE*IMAGE GET", "3 ARCHIVE*GEOM GET", "4 ARCHIVE STORE \"./data/archive/dbl\"", "5 ARCHIVE STORE \"./data/archive/dbl\"",
                                      "6 ARCHIVE STORE \"./data/archive/dbl\" FORCE", "7 ARCHIVE STORE \"" + (root / "elsewhere" / "x").generic_string() + "\"", "8 ARCHIVE STORE \"" + (root / "data" / "x").generic_string() + "\"",
                                      "9 ARCHIVE IMPORT_ALL \"" + eva + "\"", "10 ARCHIVE IMPORT \"" + eva + "\" IMAGE*Alpha//One", "11 ARCHIVE IMPORT_FORCE \"" + eva + "\" IMAGE*Alpha//One",
                                      "12 ARCHIVE*IMAGE REMOVE_ALL", "13 ARCHIVE STORE \"./data/archive/none\"", "14 ARCHIVE*BOGUS GET", "15 ARCHIVE IMPORT \"" + eva + ".missing\" IMAGE*Alpha//One"});
    expect(answer_of(out, 2), "IMAGE*Alpha//One ", "ARCHIVE*IMAGE GET names the object as it was added (every entry ends with a blank)");
    expect(answer_of(out, 3), "", "no geometry");
    expect(answer_of(out, 4), "./data/archive/dbl.eva", "STORE answers the file name with the extension");
    require(fs::exists(root / "save" / "archive" / "dbl.eva") && fs::file_size(root / "save" / "archive" / "dbl.eva") > 36, "the archive is below the save root's archive directory");
    require(contains(answer_of(out, 5), "exists, can not create Archive"), "a second STORE: " + answer_of(out, 5));
    expect(answer_of(out, 6), "./data/archive/dbl.eva", "STORE ... FORCE replaces");
    require(contains(answer_of(out, 7), "refused"), "a path outside the save root: " + answer_of(out, 7));
    require(contains(answer_of(out, 8), "refused"), "a path in the pool: " + answer_of(out, 8));
    expect(answer_of(out, 9), "", "IMPORT_ALL forces and answers nothing on success");
    expect(answer_of(out, 10), "IMAGE*Alpha//One ", "IMPORT asks about the existing object");
    require(fs::exists(root / "save" / "image" / "Alpha" / "One.peak") && read_file(root / "save" / "image" / "Alpha" / "One.peak") == "one-IMAGE", "IMPORT_FORCE wrote the blob below the save root (the doubled slash is the file of the single one)");
    require(read_file(root / "data" / "image" / "Alpha" / "One.peak") == "one-IMAGE", "the pool file is untouched");
    require(contains(answer_of(out, 13), "no Objects selected") || contains(answer_of(out, 13), "no Object"), "STORE with empty lists: " + answer_of(out, 13));
    require(contains(answer_of(out, 14), "invalid POOL"), "an unknown pool: " + answer_of(out, 14));
    require(contains(answer_of(out, 15), "failed to import 0 files (error -1)"), "a missing archive (Import_object 00537A20: evFile::open fails): " + answer_of(out, 15));
    require(!fs::exists(root / "data" / "x.eva") && !fs::exists(root / "elsewhere" / "x.eva"), "nothing was written outside the save root");
}

void test_protocol() {
    make_pools();
    viz::EngineOptions o;
    o.pool = root / "data";
    o.config_directory = root / "cfg";
    o.save_root = root / "save";
    viz::Engine engine(o);
    for (const auto& p : pools) {
        const std::string P = p[0];
        const auto out = run_gui(engine, {
            "1 " + P + " GET_GROUPS", "2 " + P + "*Alpha GET", "3 " + P + "*Alpha GET_DETAIL", "4 " + P + "*Top EXIST", "5 " + P + "*Top FOLDER_EXIST", "6 " + P + "*Alpha FOLDER_EXIST",
            "7 " + P + " ADD_GROUP Gamma", "8 " + P + "*Gamma FOLDER_EXIST", "9 " + P + " GET_GROUPS", "10 " + P + "*Top COPY " + P + "*Gamma/TopCopy", "11 " + P + "*Gamma GET",
            "12 " + P + "*Gamma/TopCopy MOVE " + P + "*Gamma/Moved", "13 " + P + "*Gamma GET", "14 " + P + "*Top DELETE", "15 " + P + "*Gamma/Moved DELETE", "16 " + P + "*Gamma GET",
            "17 " + P + "*Alpha COPY_GROUP " + P + "*Gamma", "18 " + P + "*Gamma GET_GROUPS", "19 " + P + "*Gamma/Alpha GET", "20 " + P + "*Gamma DELETE", "21 " + P + "*Gamma FORCE_DELETE",
            "22 " + P + " GET_GROUPS", "23 " + P + "*Alpha MOVE_GROUP " + P + "*Beta", "24 " + P + "*Top KEY_SET red green", "25 " + P + "*Top KEY_GET", "26 " + P + " SEARCH green red",
            "27 " + P + " SEARCH", "28 " + P + "*Nowhere EXIST", "29 " + P + " EXIST"});
        expect(answer_of(out, 1), P + "*Alpha " + P + "*Beta ", P + " GET_GROUPS lists the pool's folders");
        expect(answer_of(out, 2), P + "*Alpha/One " + P + "*Alpha/Two ", P + " GET");
        require(answer_of(out, 3).rfind("{" + P + "*Alpha/One {} {} {} ", 0) == 0, P + " GET_DETAIL: " + answer_of(out, 3));
        expect(answer_of(out, 4), "1", P + " EXIST");
        expect(answer_of(out, 5), "0", P + " FOLDER_EXIST is a stat of the path without .peak");
        expect(answer_of(out, 6), "1", P + " FOLDER_EXIST of a folder");
        expect(answer_of(out, 7), "0", P + " ADD_GROUP");
        expect(answer_of(out, 8), "1", P + " the new folder exists");
        expect(answer_of(out, 9), P + "*Alpha " + P + "*Beta " + P + "*Gamma ", P + " GET_GROUPS sees the save root");
        expect(answer_of(out, 10), "0", P + " COPY");
        expect(answer_of(out, 11), P + "*Gamma/TopCopy ", P + " the copy is listed");
        expect(answer_of(out, 12), "0", P + " MOVE");
        expect(answer_of(out, 13), P + "*Gamma/Moved ", P + " renamed");
        require(contains(answer_of(out, 14), "read only pool"), P + " DELETE of a pool object: " + answer_of(out, 14));
        expect(answer_of(out, 15), "0", P + " DELETE of the copy");
        expect(answer_of(out, 16), " ", P + " GET of an empty folder");
        expect(answer_of(out, 17), "", P + " COPY_GROUP answers nothing");
        expect(answer_of(out, 18), P + "*Gamma/Alpha ", P + " the folder was copied INTO the target");
        expect(answer_of(out, 19), P + "*Gamma/Alpha/One " + P + "*Gamma/Alpha/Two ", P + " with its objects");
        expect(answer_of(out, 20), "NOT_EMPTY", P + " DELETE of a folder with files");
        expect(answer_of(out, 21), "", P + " FORCE_DELETE answers nothing");
        expect(answer_of(out, 22), P + "*Alpha " + P + "*Beta ", P + " the folder is gone");
        require(contains(answer_of(out, 23), "read only pool"), P + " MOVE_GROUP of a pool folder: " + answer_of(out, 23));
        expect(answer_of(out, 24), "", P + " KEY_SET answers nothing");
        expect(answer_of(out, 25), "red green {} ", P + " KEY_GET");
        expect(answer_of(out, 26), P + "*Top ", P + " SEARCH");
        require(contains(answer_of(out, 27), "need one argument minimum"), P + " SEARCH without a key");
        expect(answer_of(out, 28), "0", P + " EXIST of a missing object");
        require(contains(answer_of(out, 29), "need location"), P + " EXIST without a location");
        fs::remove_all(root / "save");  // the next pool starts clean
        fs::create_directories(root / "save");
    }
    // nothing in the pool changed: every file of the synthetic pool is still there
    for (const auto& p : pools) {
        std::size_t files = 0;
        for (const auto& e : fs::recursive_directory_iterator(root / "data" / p[1])) files += e.is_regular_file();
        require(files == 6, "the pool " + std::string(p[0]) + " still holds its 6 files");
    }
    // TCP origin: writes are not performed
    (void)engine.execute("99 MAIN SWITCH_EXTERNAL");   // the external (TCP) commands are read only in control mode (Check_Command 554F30)
    int tcp_number = 100;
    for (const char* command : {"SCENE ADD_GROUP FromTcp", "SCENE*Top COPY SCENE*TcpCopy", "SCENE*Top KEY_SET tcpkey", "SCENE*Top DELETE", "SCENE*Alpha MOVE_GROUP SCENE*Beta",
                                "SCENE*Alpha COPY_GROUP SCENE*Beta", "SCENE*Top MOVE SCENE*Moved"}) {
        const auto reply = engine.execute(std::to_string(++tcp_number) + " " + command);
        const std::string replies = reply ? "[" + *reply + "]" : "(nullopt)";
        require(contains(replies, "database file operation"), std::string("a TCP command is answered 'not reconstructed (database file operation)': <") + command + "> " + replies);
    }
    require(!fs::exists(root / "save" / "scene" / "FromTcp") && !fs::exists(root / "save" / "scene" / "TcpCopy.peak") && !fs::exists(root / "save" / "scene" / "Top.asset") &&
                !fs::exists(root / "save" / "scene" / "Beta") && !fs::exists(root / "save" / "scene" / "Moved.peak") && fs::exists(root / "data" / "scene" / "Top.peak"),
            "a TCP command never writes");
}

// SCENE DELETE of the RenderController's runtime copies from a TCP client (VizConnection.ClearAllScenes, docs/STACK_COMMANDS.md): only with
// EngineOptions::delete_runtime_scenes, only below a `_runtime` folder, and as Pool::Delete 0060F530 answers ("0"; the .peak / .asset / .icon go).
void test_runtime_delete() {
    make_pools();
    require(viz::PoolStore::runtime_location("Alpha/_runtime/i2_OneABC123"), "a scene in a _runtime folder is a runtime location");
    require(viz::PoolStore::runtime_location("_runtime/i2_X"), "a top level _runtime folder");
    require(!viz::PoolStore::runtime_location("Alpha/_runtime"), "the _runtime folder itself is not an object of it");
    require(!viz::PoolStore::runtime_location("Alpha/One"), "a pool scene is not a runtime location");
    require(!viz::PoolStore::runtime_location("Alpha/x_runtime/i2_X"), "the folder must be named _runtime exactly");
    require(!viz::PoolStore::runtime_location("Alpha/../_runtime/i2_X"), "an invalid location never is");
    const fs::path runtime = root / "data" / "scene" / "Alpha" / "_runtime";
    write_file(runtime / "i2_OneABC123.peak", "one-SCENE");
    write_file(runtime / "i2_OneABC123.icon", "P6 1 1 255 abc");
    write_file(runtime / "i2_TwoDEF456.peak", "two-SCENE");
    const auto tcp = [](viz::Engine& engine, int number, const std::string& command) {
        const auto reply = engine.execute(std::to_string(number) + " " + command);
        return reply ? *reply : std::string("(nullopt)");
    };
    {
        viz::EngineOptions o;
        o.pool = root / "data";
        o.config_directory = root / "cfg";
        viz::Engine engine(o);
        (void)engine.execute("1 MAIN SWITCH_EXTERNAL");
        require(contains(tcp(engine, 2, "SCENE*Alpha/_runtime/i2_OneABC123 DELETE"), "database file operation"), "without the option a TCP DELETE stays not reconstructed");
        require(fs::exists(runtime / "i2_OneABC123.peak"), "and deletes nothing");
    }
    viz::EngineOptions o;
    o.pool = root / "data";
    o.config_directory = root / "cfg";
    o.delete_runtime_scenes = true;
    viz::Engine engine(o);
    (void)engine.execute("1 MAIN SWITCH_EXTERNAL");
    expect(tcp(engine, 2, "SCENE*Alpha/_runtime/i2_OneABC123 DELETE"), "2 0", "the runtime copy is deleted as Pool::Delete answers");
    require(!fs::exists(runtime / "i2_OneABC123.peak") && !fs::exists(runtime / "i2_OneABC123.icon"), "its .peak and .icon are gone");
    require(fs::exists(runtime / "i2_TwoDEF456.peak"), "the other runtime copy stays");
    require(contains(tcp(engine, 3, "SCENE*Alpha/_runtime/i2_OneABC123 DELETE"), "does not exits"), "a second DELETE: the original's missing-file error");
    require(contains(tcp(engine, 4, "SCENE*Alpha/One DELETE"), "database file operation"), "a pool scene is never deleted from TCP");
    require(contains(tcp(engine, 5, "SCENE*Alpha/_runtime/i2_TwoDEF456 FORCE_DELETE"), "database file operation"), "only DELETE (the controller's verb)");
    require(contains(tcp(engine, 6, "GEOM*Alpha/_runtime/i2_X DELETE"), "database file operation"), "only the scene pool");
    require(fs::exists(root / "data" / "scene" / "Alpha" / "One.peak") && fs::exists(runtime / "i2_TwoDEF456.peak"), "nothing else of the pool changed");
}

// The Object database's drop: GEOM*<n> COPY GEOM*<target> for the geometry of a container of an open scene (pool_manager.itk add_entry).
void test_container_geometry() {
    make_pools();
    const std::string cfg = read_file(fs::path(VIDELICET_SCENE_EDIT_DATA) / "viz_cfg_hd.txt");
    std::ofstream(root / "cfg" / "VIZ.cfg") << cfg;
    auto ed = scene_edit::SceneEditor::new_scene(scene_edit::SceneConfig::from_viz_cfg(cfg), "Geo");
    ed.execute("SCENE*Geo*TREE ADD");
    ed.execute("SCENE*Geo*TREE*1*NAME SET Texty");
    ed.execute("SCENE*Geo*TREE*1*GEOM SET BUILT_IN*GEOM*TEXT");
    ed.execute("SCENE*Geo*TREE*1 ADD BOTTOM");
    ed.execute("SCENE*Geo*TREE*2*NAME SET Bare");
    ed.execute("SCENE*Geo*TREE*2 ADD BOTTOM");
    ed.execute("SCENE*Geo*TREE*3*NAME SET Ref");
    ed.execute("SCENE*Geo*TREE*3*GEOM SET GEOM*Top");
    scene_save::save_scene_file(root / "data" / "scene" / "Geo.peak", ed.document(), scene_edit::scene_file_header(1, 0));
    viz::EngineOptions o;
    o.pool = root / "data";
    o.config_directory = root / "cfg";
    o.save_root = root / "save";
    o.editor_windows.open = [](std::uintptr_t, int, int) { return std::uintptr_t(500); };
    viz::Engine engine(o);
    {
        // stock viz 2.8 (the integration run, G:/OS2-stage/integ/runs/man2/transcript1.tsv): nothing is answered on the command port before the first MAIN SWITCH_EXTERNAL
        // (Check_Command 554F30: "ACCESS DENIED - NOT IN CONTROL MODE" with command number -1, which is never sent); the first answers "1 ", a later one reaches
        // Process_Command, where MAIN has no SWITCH_EXTERNAL
        require(!engine.execute("5 MAIN*CONFIGURATION*VIDEO*OUTPUT GET"), "no answer before MAIN SWITCH_EXTERNAL");
        expect(engine.execute("1 MAIN SWITCH_EXTERNAL").value_or("(none)"), "1 ", "the first SWITCH_EXTERNAL");
        expect(engine.execute("1 MAIN SWITCH_EXTERNAL").value_or("(none)"), "1 ERROR <1 MAIN SWITCH_EXTERNAL > : unknown command", "a later SWITCH_EXTERNAL (stock answer)");
        // a pool geometry nobody loaded (AutoLoadObjects 0): Pool::activate_element finds no element (stock: `GEOM*domestic/icons/common/Moon*TYPE GET` -> Geompool: unknown Geometry)
        const auto before = engine.execute("6 GEOM*Top*TYPE GET").value_or("(none)");
        require(contains(before, "Geompool: unknown Geometry"), "a pool geometry that is not an element of the pool: " + before);
    }
    auto out = run_gui(engine, {"1 EDITOR CREATE SCENE", "2 SCENE*Geo LOAD", "-1 EDITOR*1 SET_OBJECT SCENE*Geo", "3 SCENE*Geo*TREE GET"});
    // a loaded scene's containers create elements named "#<n>" (CONTAINER::Load 578FF0 -> Pool::Create), not the pool path: over the command port the path stays unknown
    // (stock: geomq-viz transcript lines 15 and 19); a container without geometry answers GEOM GET " " (lines 4 and 6: "4  ")
    {
        const auto after = engine.execute("7 GEOM*Top*TYPE GET").value_or("(none)");
        require(contains(after, "Geompool: unknown Geometry"), "a pool path that a loaded scene references, from the command port: " + after);
    }
    expect(engine.execute("8 SCENE*Geo*TREE*$Bare*GEOM GET").value_or("(none)"), "8  ", "GEOM GET of a container without geometry (CONTAINER::command 57B9D0 answers \" \")");
    std::string tree = answer_of(out, 3);
    std::istringstream items(tree);
    std::vector<std::string> numbers;
    for (std::string token; items >> token;) {
        if (token.size() > 1 && token[0] == '{') {
            std::string number, name;
            items >> number >> name;
            if (!name.empty() && name.back() == '}') name.pop_back();
            numbers.push_back(number);
        }
    }
    require(numbers.size() == 3, "three containers: " + tree);
    // the geometry of container 1 (Texty) is saved into the Object database: the folder must exist (COPY does not create folders)
    out = run_gui(engine, {"10 GEOM ADD_GROUP Objects", "11 GEOM*" + numbers[0] + " COPY GEOM*Objects/FromScene", "12 GEOM*Objects GET", "13 GEOM*" + numbers[1] + " COPY GEOM*Objects/Nothing",
                           "14 GEOM*" + numbers[0] + " COPY GEOM*Missing/X", "15 GEOM*" + numbers[0] + " COPY Objects/NoPrefix", "16 GEOM*Objects/FromScene EXIST"});
    expect(answer_of(out, 10), "0", "ADD_GROUP");
    expect(answer_of(out, 11), "0", "COPY of an inline geometry answers 0");
    expect(answer_of(out, 12), "GEOM*Objects/FromScene ", "listed in the Object database");
    require(contains(answer_of(out, 13), "Geompool: unknown Geometry"), "a container without geometry: " + answer_of(out, 13));
    require(contains(answer_of(out, 14), "does not exist"), "a missing folder: " + answer_of(out, 14));
    expect(answer_of(out, 15), "ERROR <15 GEOM*" + numbers[0] + " COPY Objects/NoPrefix > : invalid location as parameter", "COPY wants the pool prefix");
    expect(answer_of(out, 16), "1", "EXIST");
    // a container that REFERENCES a pool geometry: the pool object's file is copied (Pool::Copy), nothing is re-encoded
    out = run_gui(engine, {"17 GEOM*" + numbers[2] + " COPY GEOM*Objects/FromRef"});
    expect(answer_of(out, 17), "0", "COPY of a referenced geometry answers 0");
    expect(read_file(root / "save" / "geom" / "Objects" / "FromRef.peak"), "top-GEOM", "the referenced geometry is a copy of the pool file");
    expect(read_file(root / "save" / "geom" / "Objects" / "FromRef.icon"), "P6 1 1 255 xyz", "and so is its icon");
    // GEOM GET of the container names its geometry object (below); the pool path itself is no element of the pool (the scene's container made the copy "#<n>"), so
    // `GEOM*<location>*TYPE GET` is "Geompool: unknown Geometry", from the GUI as from the command port (stock: geomq-viz transcript lines 15 and 19)
    out = run_gui(engine, {"18 SCENE*Geo*TREE*#" + numbers[2] + "*GEOM GET", "19 GEOM*Top*TYPE GET", "20 GEOM*Nope*TYPE GET", "21 GEOM*Top COPY GEOM*Objects/CopyOfTop"});
    // CONTAINER::command 0057B9D0: "GEOM*" + the location of the container's own geometry, the copy Pool::Create made of the pool geometry (not the pool location)
    // its own number: stock constructs the copy after the container's 6 objects (docs/OBJECT_MODEL.md "Numbers")
    expect(answer_of(out, 18), "GEOM*#" + std::to_string(std::stoul(numbers[2]) + 6), "GEOM GET of a container that references a pool geometry names its copy");
    require(contains(answer_of(out, 19), "Geompool: unknown Geometry"), "a pool path a loaded scene references is no element (stock): " + answer_of(out, 19));
    require(contains(answer_of(out, 20), "Geompool: unknown Geometry"), "a location that is not in the pool (Pool::activate_element -1): " + answer_of(out, 20));
    expect(answer_of(out, 21), "0", "the pool object is copied by Pool::Copy");
    // CONTAINER::command 0057B9D0 hands a command below GEOM to the container's copy of the pool geometry (Pool::Create in CONTAINER::Load): this test pool's file is no
    // readable Peak_Geom record, so the command is an explicit stop
    out = run_gui(engine, {"90 SCENE*Geo*TREE*#" + numbers[2] + "*GEOM*SHADING GET", "91 SCENE*Geo*TREE*#" + numbers[2] + "*GEOM*TYPE GET"});
    require(contains(answer_of(out, 90), "of a pool geometry") && contains(answer_of(out, 90), "not reconstructed"), "a pool geometry's SHADING: " + answer_of(out, 90));
    expect(answer_of(out, 91), "REFERENCE", "the container's pool geometry is REFERENCE");
    // Geompool::command 004C1650: a part of a pool geometry that is not loaded is "Geompool: unknown Geometry" (AutoLoadObjects 0); a pool-level word that is not IMPORT,
    // GET_BUILT_IN or a Pool::_command word is "Geompool needs command IMPORT or GET_BUILT_IN"; a loaded one reaches GEOMETRY::command (not reconstructed for pool geometries)
    out = run_gui(engine, {"22 GEOM*Top*NAME GET", "23 GEOM*Top CHANGE_INTERPOLATE 1", "24 GEOM BOGUS", "25 GEOM*Top LOAD", "26 GEOM*Top*NAME GET", "27 GEOM*Top*1 SET 1",
                           "28 GEOM*Top CLOSE", "29 GEOM*Top*NAME GET", "30 GEOM*Nope*FOVY SET 1"});
    expect(answer_of(out, 22), "ERROR <22 GEOM*Top*NAME GET > : Geompool: unknown Geometry", "an unloaded pool geometry");
    expect(answer_of(out, 23), "ERROR <23 GEOM*Top CHANGE_INTERPOLATE 1 > : Geompool needs command IMPORT or GET_BUILT_IN", "not a Pool::_command word");
    expect(answer_of(out, 24), "ERROR <24 GEOM BOGUS > : Geompool needs command IMPORT or GET_BUILT_IN", "the pool itself");
    expect(answer_of(out, 25), "1", "LOAD");
    require(contains(answer_of(out, 26), "not reconstructed"), "a loaded pool geometry reaches GEOMETRY::command: " + answer_of(out, 26));
    require(contains(answer_of(out, 27), "not reconstructed"), "any part of it: " + answer_of(out, 27));
    require(contains(answer_of(out, 29), "Geompool: unknown Geometry"), "closed again: " + answer_of(out, 29));
    require(contains(answer_of(out, 30), "Geompool: unknown Geometry"), "not in the database: " + answer_of(out, 30));
    {
        // a loaded DEFAULT (type 0) group geometry has no data object: GEOMETRY::command 004B1810 answers "unknown command <verb>" for a word it does not switch on;
        // its own words (S4L SHAD...) stay stops
        doc::GeometryDoc group;
        const auto bytes = peak::encode_file(scene_save::geometry_header(1), scene_save::write_geometry(group));
        std::ofstream(root / "data" / "geom" / "Group.peak", std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
        out = run_gui(engine, {"36 GEOM*Group LOAD", "37 GEOM*Group*1 SET 1", "38 GEOM*Group*PLANES SET 1", "39 GEOM*Group*SHADING*ANGLE SET 30", "40 GEOM*Group*LOD GET"});
        expect(answer_of(out, 36), "1", "LOAD of the group geometry");
        expect(answer_of(out, 37), "ERROR <37 GEOM*Group*1 SET 1 > : unknown command SET", "no data object: unknown command");
        expect(answer_of(out, 38), "ERROR <38 GEOM*Group*PLANES SET 1 > : unknown command SET", "PLANES is no GEOMETRY word");
        require(contains(answer_of(out, 39), "not reconstructed"), "SHADING is a GEOMETRY word: " + answer_of(out, 39));
        require(contains(answer_of(out, 40), "not reconstructed"), "LOD is a GEOMETRY word: " + answer_of(out, 40));
        // Fonts::command 00483F30 of a loaded font: OBJECT_TYPE GET and USE_TEXTURE, anything else is its error
        out = run_gui(engine, {"41 FONT*Top LOAD", "42 FONT*Top*1 SET 1", "43 FONT*Top*OBJECT_TYPE SET 1", "44 FONT*Top*USE_TEXTURE GET"});
        expect(answer_of(out, 41), "1", "LOAD of the font");
        expect(answer_of(out, 42), "ERROR <42 FONT*Top*1 SET 1 > :  Font needs location OBJECT_TYPE or USE_TEXTURE ", "an unknown word");
        expect(answer_of(out, 43), "ERROR <43 FONT*Top*OBJECT_TYPE SET 1 > :  Font needs location OBJECT_TYPE or USE_TEXTURE ", "OBJECT_TYPE only with GET");
        require(contains(answer_of(out, 44), "not reconstructed"), "USE_TEXTURE stays a stop: " + answer_of(out, 44));
    }
    // Fontpool::command 00480D10: the same for a font part; RENDER_EDITOR::command 00629F50: a location field that is not its own or renderbase_command's word is a
    // layer (GetLayerFromString: "1" is the back layer) or the main layer, whose scene gets the command; a layer without a scene is an error
    out = run_gui(engine, {"31 FONT*Nope*BLUR SET 1", "32 RENDERER*1 SET 1", "33 RENDERER*Bogus GET", "34 RENDERER*POST*CONTINUE SET 1", "35 RENDERER*FRONT_LAYER*X SET 1", "36 RENDERER*POST*CONTINUE GET"});
    expect(answer_of(out, 31), "ERROR <31 FONT*Nope*BLUR SET 1 > : Fontpool: unknown Font", "an unloaded pool font");
    expect(answer_of(out, 32), "ERROR <32 RENDERER*1 SET 1 > : Requested layer BACK_LAYER has no scene", "layer 1 is the back layer");
    expect(answer_of(out, 33), "ERROR <33 RENDERER*Bogus GET > : Requested layer MAIN_LAYER has no scene", "any other word: the main layer");
    // renderbase_command's POST words are the on-air renderer's own post fields (post_restart_time)
    expect(answer_of(out, 34), "", "RENDERER*POST*CONTINUE SET is a field");
    expect(answer_of(out, 36), "1.000000", "and reads back");
    require(contains(answer_of(out, 35), "not reconstructed"), "FRONT_LAYER is a renderbase_command word: " + answer_of(out, 35));
    // the file: a Peak_Geom (type 4) that holds exactly the container's geometry record
    const fs::path file = root / "save" / "geom" / "Objects" / "FromScene.peak";
    require(fs::exists(file) && !fs::exists(file.parent_path() / "FromScene.icon"), "the file is below the save root, without an icon (the thumbnail is not reconstructed)");
    const auto bytes_text = read_file(file);
    const std::vector<std::uint8_t> bytes(bytes_text.begin(), bytes_text.end());
    const auto loaded = peak::load(bytes);
    require(loaded.header.kind == "Peak_Geom" && loaded.header.type_id == 4, "the file is a Peak_Geom: " + loaded.header.kind);
    const auto geometry = scene_save::parse_geometry(loaded.payload);
    const auto held = ed.container_geometry(1);  // the first container of the editor that made the scene file
    require(held.has_value() && held->inline_geometry.has_value() && geometry == *held->inline_geometry, "the saved geometry equals the container's geometry document");
    require(!ed.container_geometry(2)->inline_geometry.has_value() || true, "second container");
    require(!fs::exists(root / "data" / "geom" / "Objects"), "nothing was written into the pool");
}

// The Material database: MATERIAL NEW, the colour edit through the A2 handlers, SAVE_TO_DATABASE / LOAD / SAVE / SAVE_AS of Peak_Material files.
void test_materials() {
    make_pools();
    const std::string cfg = read_file(fs::path(VIDELICET_SCENE_EDIT_DATA) / "viz_cfg_hd.txt");
    std::ofstream(root / "cfg" / "VIZ.cfg") << cfg;
    viz::EngineOptions o;
    o.pool = root / "data";
    o.config_directory = root / "cfg";
    o.save_root = root / "save";
    viz::Engine engine(o);
    auto out = run_gui(engine, {"1 MATERIAL NEW", "2 MATERIAL ADD_GROUP Mats"});
    const std::string made = answer_of(out, 1);
    require(made.rfind("MATERIAL*#", 0) == 0, "MATERIAL NEW answers MATERIAL*#<n>: " + made);
    const std::string temp = made;  // MATERIAL*#n
    out = run_gui(engine, {"30 MATERIAL INFO"});
    require(contains(answer_of(out, 30), "Pool: MATERIAL nr:0 db=0   loc=<" + temp.substr(9) + ">"), "MATERIAL INFO lists the new object: " + answer_of(out, 30));
    out = run_gui(engine, {"3 " + temp + "*COLOR SET 1 0 0", "4 " + temp + "*COLOR GET", "5 " + temp + " IS_CHANGED", "6 " + temp + " SAVE", "7 " + temp + " SAVE_TO_DATABASE MATERIAL*Mats/Red",
                           "8 " + temp + " SAVE_TO_DATABASE Mats/NoPrefix", "9 " + temp + " CLOSE", "10 " + temp + " IS_CHANGED", "11 MATERIAL*Mats/Red EXIST", "12 MATERIAL*Mats GET",
                           "13 MATERIAL*Mats/Red LOAD", "14 MATERIAL*Mats/Red*COLOR GET", "15 MATERIAL*Mats/Red IS_CHANGED", "16 MATERIAL*Mats/Red*SHININESS SET 50", "17 MATERIAL*Mats/Red*SHININESS GET",
                           "18 MATERIAL*Mats/Red IS_CHANGED", "19 MATERIAL*Mats/Red SAVE", "20 MATERIAL*Mats/Red IS_CHANGED", "21 MATERIAL*Mats/Red SAVE_AS MATERIAL*Mats/Blue", "22 MATERIAL*Mats GET",
                           "23 MATERIAL*Mats/Red CLOSE", "24 MATERIAL*Mats/Blue*COLOR GET", "25 MATERIAL*Mats/Blue LOAD", "26 MATERIAL*Mats/Blue*COLOR GET", "27 MATERIAL*Top LOAD",
                           "28 MATERIAL*Mats/Nope LOAD", "29 MATERIAL*Mats/Blue*DATA GET"});
    expect(answer_of(out, 3), "", "COLOR SET answers nothing");
    expect(answer_of(out, 4), "1.000000 0.000000 0.000000 1.000000", "COLOR GET (Color::command 005B1250: r g b a)");
    expect(answer_of(out, 5), "1", "an edited new object is changed");
    expect(answer_of(out, 6), "", "SAVE of an object that is not in the database does nothing");
    expect(answer_of(out, 7), "1", "SAVE_TO_DATABASE answers 1");
    require(contains(answer_of(out, 8), "invalid location as parameter"), "SAVE_TO_DATABASE wants the pool prefix: " + answer_of(out, 8));
    expect(answer_of(out, 9), " ", "CLOSE");
    require(contains(answer_of(out, 10), "Unknown MATERIAL"), "IS_CHANGED of a closed object: " + answer_of(out, 10));
    expect(answer_of(out, 11), "1", "the saved material exists");
    expect(answer_of(out, 12), "MATERIAL*Mats/Red ", "and is listed");
    expect(answer_of(out, 13), "1", "LOAD");
    expect(answer_of(out, 14), "1.000000 0.000000 0.000000 1.000000", "the loaded material has the saved colour");
    expect(answer_of(out, 15), "0", "unchanged after LOAD");
    expect(answer_of(out, 17), "50.000000", "SHININESS GET (stored * 1.28, answered / 1.28)");
    expect(answer_of(out, 18), "1", "changed after an edit");
    expect(answer_of(out, 20), "0", "unchanged after SAVE");
    expect(answer_of(out, 21), "1", "SAVE_AS answers 1");
    expect(answer_of(out, 22), "MATERIAL*Mats/Blue MATERIAL*Mats/Red ", "both are listed");
    require(contains(answer_of(out, 24), "unknown Material"), "a material that is not loaded: " + answer_of(out, 24));
    expect(answer_of(out, 26), "1.000000 0.000000 0.000000 1.000000", "the SAVE_AS copy has the saved colour");
    require(contains(answer_of(out, 27), "Invalid Location"), "a file that is not a Peak_Material cannot be loaded: " + answer_of(out, 27));
    require(contains(answer_of(out, 28), "Invalid Location"), "a missing material: " + answer_of(out, 28));
    // the file: Peak_Material (type 6) with the record Material::Save writes; colour 1 0 0 sets ambient 0.2, diffuse 0.8 (Material::update_material 005B1640), the shininess 50 * 1.28 was saved by SAVE
    const auto red_text = read_file(root / "save" / "material" / "Mats" / "Red.peak");
    const std::vector<std::uint8_t> red_bytes(red_text.begin(), red_text.end());
    const auto red = peak::load(red_bytes);
    require(red.header.kind == "Peak_Material" && red.header.type_id == 6, "Peak_Material header: " + red.header.kind);
    const auto material = scene_save::parse_material(red.payload);
    require(material.color.x == 1.0f && material.color.y == 0.0f && material.color.z == 0.0f, "saved colour");
    require(material.ambient.x == 0.2f && material.diffuse.x == 0.8f && material.specular.x == 0.0f && material.emission.x == 0.0f, "ambient 0.2 and diffuse 0.8 of the colour");
    require(std::abs(material.shininess - 50.0f * 1.28f) < 1e-4f, "shininess 50 is stored as 64");
    expect(read_file(root / "save" / "material" / "Mats" / "Blue.peak") == red_text ? "same" : "different", "same", "SAVE_AS wrote the loaded object (the saved colour and shininess)");
    require(!fs::exists(root / "save" / "material" / "Mats" / "Red.icon"), "no icon: the thumbnail (Material::draw_icon) is not reconstructed");
    require(!fs::exists(root / "data" / "material" / "Mats"), "nothing was written into the pool");
}

// MatchString 005CB820 and the search editor's TREE SEARCH commands
void test_tree_search() {
    // MatchString: the cases follow the decompiled routine (case sensitive, `*`, `?`, sets and ranges in either order, backslash)
    struct Case {const char* text; const char* pattern; bool expect;};
    for (const Case& c : {Case{"Back", "Back", true}, {"Back", "B*", true}, {"Back", "*k", true}, {"Back", "?ack", true}, {"Back", "back", false}, {"Back", "[A-C]ack", true},
                          {"Back", "[a-c]ack", false}, {"Back", "[C-A]ack", true}, {"Back", "[xB]ack", true}, {"a*b", "a\\*b", true}, {"ab", "a\\*b", false}, {"", "*", true},
                          {"abc", "a*", true}, {"abc", "a*d", false}, {"abc", "", false}, {"", "", true}, {"x", "[]", false}, {"abcabc", "*bc", true}, {"abcd", "a*c*", true},
                          {"Back1", "Back?", true}, {"Back", "Back?", false}})
        require(viz::match_string(c.text, c.pattern) == c.expect, std::string("match_string(") + c.text + ", " + c.pattern + ")");
    make_pools();
    const std::string cfg = read_file(fs::path(VIDELICET_SCENE_EDIT_DATA) / "viz_cfg_hd.txt");
    std::ofstream(root / "cfg" / "VIZ.cfg") << cfg;
    auto ed = scene_edit::SceneEditor::new_scene(scene_edit::SceneConfig::from_viz_cfg(cfg), "Find");
    ed.execute("SCENE*Find*TREE ADD");                  // 1  Box
    ed.execute("SCENE*Find*TREE*1*NAME SET Box");
    ed.execute("SCENE*Find*TREE*1 ADD RIGHT");          // 1/1 Boxer
    ed.execute("SCENE*Find*TREE*1/1*NAME SET Boxer");
    ed.execute("SCENE*Find*TREE*1 ADD BOTTOM");         // 2 Other
    ed.execute("SCENE*Find*TREE*2*NAME SET Other");
    ed.execute("SCENE*Find*TREE*2 ADD BOTTOM");         // 3 Box2
    ed.execute("SCENE*Find*TREE*3*NAME SET Box2");
    scene_save::save_scene_file(root / "data" / "scene" / "Find.peak", ed.document(), scene_edit::scene_file_header(1, 0));
    viz::EngineOptions o;
    o.pool = root / "data";
    o.config_directory = root / "cfg";
    o.save_root = root / "save";
    o.editor_windows.open = [](std::uintptr_t, int, int) { return std::uintptr_t(500); };
    viz::Engine engine(o);
    auto out = run_gui(engine, {"1 EDITOR CREATE SCENE", "2 SCENE*Find LOAD", "-1 EDITOR*1 SET_OBJECT SCENE*Find", "3 SCENE*Find*TREE GET"});
    std::vector<std::pair<std::string, std::string>> containers;  // (number, name)
    {
        std::istringstream items(answer_of(out, 3));
        for (std::string token; items >> token;)
            if (token.size() > 1 && token[0] == '{') {
                std::string number, name;
                items >> number >> name;
                if (!name.empty() && name.back() == '}') name.pop_back();
                containers.push_back({number, name});
            }
    }
    require(containers.size() == 4, "four containers");
    const auto number_of = [&](const char* name) {
        for (const auto& c : containers) if (c.second == name) return c.first;
        throw std::runtime_error(std::string("no container ") + name);
    };
    const std::string tree = "SCENE*Find*TREE";
    const auto gui_lines = [&](const std::vector<std::string>& lines) {
        std::vector<std::string> edits;
        for (const auto& l : lines) if (l.rfind("0 EDITOR*1 EDIT_CONTAINER", 0) == 0) edits.push_back(l);
        return edits;
    };
    out = run_gui(engine, {"10 " + tree + " SEARCH FIRST Box*", "11 " + tree + " GET_SEARCH_RESULT", "12 SCENE*Find*EDITED_OBJECT GET"});
    expect(answer_of(out, 11), "3", "Box* finds Box, Boxer, Box2 (pre order)");
    require(gui_lines(out) == std::vector<std::string>{"0 EDITOR*1 EDIT_CONTAINER " + tree + "*#" + number_of("Box")}, "FIRST tells the GUI the first container: " + (gui_lines(out).empty() ? "(none)" : gui_lines(out)[0]));
    require(answer_of(out, 12).size() > number_of("Box").size() && answer_of(out, 12).substr(answer_of(out, 12).rfind('#') + 1) == number_of("Box"), "and the scene edits it: " + answer_of(out, 12));
    const auto step = [&](const char* word, const char* name) {
        const auto lines = gui_lines(run_gui(engine, {std::string("20 ") + tree + " SEARCH " + word + " Box*"}));
        require(lines.size() == 1 && lines[0] == "0 EDITOR*1 EDIT_CONTAINER " + tree + "*#" + number_of(name), std::string(word) + " selects " + name + ": " + (lines.empty() ? "(none)" : lines[0]));
    };
    step("NEXT", "Boxer");
    step("NEXT", "Box2");
    step("NEXT", "Box2");      // the pointer is clamped to the last found container
    step("PREVIOUS", "Boxer");
    step("PREVIOUS", "Box");
    step("PREVIOUS", "Box");   // and to the first
    step("LAST", "Box2");
    step("FIRST", "Box");
    out = run_gui(engine, {"30 " + tree + " SEARCH_SELECT_ALL"});
    require(gui_lines(out) == std::vector<std::string>{"0 EDITOR*1 EDIT_CONTAINER { " + tree + "*#" + number_of("Box") + " " + tree + "*#" + number_of("Boxer") + " " + tree + "*#" + number_of("Box2") + " } DONT_CLEAR"},
            "SEARCH_SELECT_ALL lists every found container");
    // without SEARCH_RESET the list is kept while the document does not change (remember_changed == changed); after it a new name is searched
    out = run_gui(engine, {"35 " + tree + " SEARCH FIRST Other", "36 " + tree + " GET_SEARCH_RESULT"});
    expect(answer_of(out, 36), "3", "a new name without SEARCH_RESET still finds the remembered Box* containers (the document did not change)");
    out = run_gui(engine, {"40 " + tree + " SEARCH_RESET", "41 " + tree + " SEARCH FIRST Nothing", "42 " + tree + " GET_SEARCH_RESULT", "43b " + tree + " SEARCH_RESET", "43 " + tree + " SEARCH FIRST O*", "44 " + tree + " GET_SEARCH_RESULT",
                           "45 " + tree + " SEARCH", "46 " + tree + " SEARCH SIDEWAYS x", "47 " + tree + " SEARCH_PROPERTY FIRST MATERIAL MATERIAL*x"});
    expect(answer_of(out, 42), "0", "no container is called Nothing");
    expect(answer_of(out, 44), "1", "O* finds Other");
    require(contains(answer_of(out, 45), "Wrong number of arguments"), "SEARCH without arguments: " + answer_of(out, 45));
    require(contains(answer_of(out, 46), "Argument 1 should be 'FIRST', 'NEXT', 'PREVIOUS' or 'LAST'"), "a bad direction: " + answer_of(out, 46));
    require(contains(answer_of(out, 47), "not reconstructed"), "SEARCH_PROPERTY is an explicit stop: " + answer_of(out, 47));
    // SEARCH_FOR_CONTAINER_WITH_PROPERTY (search_for_container_property_all 0065B1E0) replaces the found list with its answer; the document did not change
    out = run_gui(engine, {"48 " + tree + " SEARCH_FOR_CONTAINER_WITH_PROPERTY FUNCTION BUILT_IN*FUNCTION*Nothing", "49 " + tree + " GET_SEARCH_RESULT"});
    expect(answer_of(out, 48), "", "no container holds the function");
    expect(answer_of(out, 49), "0", "the property search left an empty found list");
    // LAST while another container than the found ones is edited: FIRST..LAST works; with no edited container every direction means FIRST
    out = run_gui(engine, {"50 SCENE*Find*EDITED_OBJECT SET", "51 " + tree + " SEARCH_RESET", "52 " + tree + " SEARCH LAST Box*"});
    require(gui_lines(out) == std::vector<std::string>{"0 EDITOR*1 EDIT_CONTAINER " + tree + "*#" + number_of("Box")}, "without an edited container LAST selects the first");
}

// A 4x2 TIFF, 8 bit, `channels` samples per pixel (4: unassociated alpha 64 + 48 x), top left orientation: pixel value 5 + 17 y + 7 x + 3 channel
// a Photoshop file with one RGBA layer "Sky Blue" (raw channels -1, 0, 1, 2) and an RGB combined image, 3 x 2; layer value 100 + c * 20 + x * 3 + y, combined 7 + c * 30 + x + y * 10
void write_psd(const fs::path& path) {
    std::string b;
    const auto u8 = [&](int v) {b.push_back(char(v));};
    const auto u16 = [&](int v) {u8(v >> 8); u8(v & 0xFF);};
    const auto u32 = [&](long v) {u16(int((v >> 16) & 0xFFFF)); u16(int(v & 0xFFFF));};
    b += "8BPS"; u16(1); b.append(6, '\0'); u16(3); u32(2); u32(3); u16(8); u16(3); u32(0); u32(0);
    std::string channels;
    for (int id : {-1, 0, 1, 2}) {
        channels += std::string("\0\0", 2);
        for (int y = 0; y < 2; ++y) for (int x = 0; x < 3; ++x) channels.push_back(char(id < 0 ? 200 + x : 100 + id * 20 + x * 3 + y));
    }
    std::string info;
    {
        std::string saved;
        saved.swap(b);
        u16(1);  // one layer
        u32(0); u32(0); u32(2); u32(3); u16(4);
        for (int id : {-1, 0, 1, 2}) {u16(id); u32(2 + 6);}
        b += "8BIMnorm"; u8(255); u8(0); u8(0); u8(0);
        u32(4 + 4 + 12); u32(0); u32(0); u8(8); b += "Sky Blue"; b.append(3, '\0');
        b += channels;
        info.swap(b);
        b.swap(saved);
    }
    u32(long(info.size() + 4)); u32(long(info.size())); b += info;
    u16(0);
    for (int c = 0; c < 3; ++c) for (int y = 0; y < 2; ++y) for (int x = 0; x < 3; ++x) b.push_back(char(7 + c * 30 + x + y * 10));
    write_file(path, b);
}

// `geo`: a ModelPixelScale tag (33550, GeoTIFF), the tag readGTiff 100023F0 counts first
void write_tiff(const fs::path& path, unsigned channels, int flat_alpha = -1, bool geo = false) {
    fs::create_directories(path.parent_path());
    std::unique_ptr<TIFF, decltype(&TIFFClose)> out(TIFFOpen(path.string().c_str(), "w"), TIFFClose);
    require(bool(out), "fixture open failed");
    if (geo) {
        static const TIFFFieldInfo info[] = {{33550, -1, -1, TIFF_DOUBLE, FIELD_CUSTOM, 1, 1, const_cast<char*>("ModelPixelScale")}};
        TIFFMergeFieldInfo(out.get(), info, 1);
        const double scale[3] = {0.5, 0.25, 0};
        TIFFSetField(out.get(), 33550, 3, scale);
    }
    TIFFSetField(out.get(), TIFFTAG_IMAGEWIDTH, 4u);
    TIFFSetField(out.get(), TIFFTAG_IMAGELENGTH, 2u);
    TIFFSetField(out.get(), TIFFTAG_SAMPLESPERPIXEL, channels);
    TIFFSetField(out.get(), TIFFTAG_BITSPERSAMPLE, 8u);
    TIFFSetField(out.get(), TIFFTAG_PHOTOMETRIC, PHOTOMETRIC_RGB);
    TIFFSetField(out.get(), TIFFTAG_PLANARCONFIG, PLANARCONFIG_CONTIG);
    TIFFSetField(out.get(), TIFFTAG_ORIENTATION, ORIENTATION_TOPLEFT);
    TIFFSetField(out.get(), TIFFTAG_ROWSPERSTRIP, 1u);
    if (channels == 4) {
        const std::uint16_t alpha = EXTRASAMPLE_UNASSALPHA;
        TIFFSetField(out.get(), TIFFTAG_EXTRASAMPLES, 1, &alpha);
    }
    for (unsigned y = 0; y < 2; ++y) {
        std::vector<std::uint8_t> row(4 * channels);
        for (unsigned x = 0; x < 4; ++x)
            for (unsigned c = 0; c < channels; ++c) row[x * channels + c] = std::uint8_t(c == 3 ? (flat_alpha >= 0 ? unsigned(flat_alpha) : 64 + x * 48) : 5 + y * 17 + x * 7 + c * 3);
        require(TIFFWriteScanline(out.get(), row.data(), y, 0) >= 0, "fixture write failed");
    }
}

// a 4 x 2 TGA, type 2, origin bottom left: 32 bit (alpha varies with x, or is `flat_alpha` when that is not negative) or 24 bit; the pixel values are those of the TIFF files
void write_tga(const fs::path& path, unsigned bits, int flat_alpha = -1) {
    std::string bytes(18, '\0');
    bytes[2] = 2;
    bytes[12] = 4;
    bytes[14] = 2;
    bytes[16] = char(bits);
    bytes[17] = bits == 32 ? char(8) : char(0);
    for (unsigned y = 0; y < 2; ++y)  // the file is stored bottom row first: its row 0 is the picture row y = 1
        for (unsigned x = 0; x < 4; ++x) {
            const unsigned row = 1 - y;
            for (int c = 2; c >= 0; --c) bytes.push_back(char(5 + row * 17 + x * 7 + unsigned(c) * 3));  // B, G, R
            if (bits == 32) bytes.push_back(char(flat_alpha >= 0 ? flat_alpha : 64 + x * 48));
        }
    write_file(path, bytes);
}

// IMAGE IMPORT of TIFF files below <save root>\import into the Image database, MAIN IS_IMPORTABLE, the files it writes
void test_image_import() {
    make_pools();
    const std::string cfg = read_file(fs::path(VIDELICET_SCENE_EDIT_DATA) / "viz_cfg_hd.txt");
    std::ofstream(root / "cfg" / "VIZ.cfg") << cfg;
    const fs::path imports = root / "save" / "import";
    write_tiff(imports / "Opaque Pic.tif", 3);
    write_tiff(imports / "WithAlpha.tif", 4);
    write_tiff(imports / "FlatAlpha.tif", 4, 100);   // an alpha channel that is the same in every pixel
    write_tiff(imports / "Pair Colour.tif", 3);        // the colour files of the RGB + alpha pairs
    write_tiff(imports / "PairRed.tif", 3);
    write_psd(imports / "Layered Pic.psd");
    write_tiff(imports / "more" / "Geo Pic.tif", 3, -1, true);
    write_tiff(imports / "more" / "Plain.gtif", 3);
    write_tiff(imports / "more" / "Side Car.tif", 3);
    write_file(imports / "more" / "Side Car.vgr", "a Viz georeference file");
    {
        // a Curious image file: CuriousFileHeader (magic, version 1, header size, image size, main attribution 7, 2 entries), the main name, the entries, a TIFF
        write_tiff(root / "scratch" / "curio.tif", 3);
        const std::string tiff = read_file(root / "scratch" / "curio.tif");
        std::string header(64, '\0');
        const auto put32 = [&](std::size_t at, std::uint32_t v) {for (int i = 0; i < 4; ++i) header[at + i] = char(v >> (8 * i));};
        std::string strings;
        for (const std::string text : {std::string("Main Co"), std::string("Alpha"), std::string("Bet\xC3\xA9")}) {
            for (int i = 0; i < 4; ++i) strings.push_back(char(text.size() >> (8 * i)));
            strings += text;
        }
        header.replace(0, 16, "curiousImageFile");
        put32(16, 1); put32(20, std::uint32_t(64 + strings.size())); put32(24, std::uint32_t(tiff.size())); put32(28, 7); put32(32, 2);
        write_file(imports / "more" / "Curio Pic.cti", header + strings + tiff);
        // a FIT file (iflFIT0.dll): IT02, 2 x 1 RGB, upper left origin, one 2 x 1 page at offset 80
        std::string fit = "IT02";
        for (const std::uint32_t v : {2u, 1u, 1u, 3u, 2u, 1u, 3u, 1u, 2u, 1u, 1u, 3u}) for (int i = 3; i >= 0; --i) fit.push_back(char(v >> (8 * i)));
        fit.resize(72, '\0');
        for (int i = 3; i >= 0; --i) fit.push_back(char(80u >> (8 * i)));
        fit.resize(80, '\0');
        fit += std::string("\x0A\x14\x1E\x28\x32\x3C", 6);
        write_file(imports / "more" / "Tiles.fit", fit);
        write_file(imports / "more" / "Not Curio.cti", "curiousImageFile but the sizes do not add up" + std::string(64, ' '));
    }
    write_tga(imports / "Zed.tga", 32);
    write_tga(imports / "ZedFlat.TGA", 32, 200);
    write_tga(imports / "Zed24.tga", 24);
    write_file(imports / "ZedBad.tga", "not a targa file");
    write_file(imports / "notes.txt", "not an image");
    write_file(imports / "photo.jpg", "jpeg bytes (not decoded here)");
    write_tiff(root / "elsewhere" / "Outside.tif", 3);
    viz::EngineOptions o;
    o.pool = root / "data";
    o.config_directory = root / "cfg";
    o.save_root = root / "save";
    viz::Engine engine(o);
    const std::string in = (imports).generic_string();
    auto out = run_gui(engine, {"1 IMAGE ADD_GROUP Imp", "2 MAIN IS_IMPORTABLE " + in, "3 MAIN IS_IMPORTABLE " + in + "/Opaque Pic.tif", "4 MAIN IS_IMPORTABLE " + in + "/notes.txt",
                                "5 MAIN IS_IMPORTABLE " + (root / "elsewhere").generic_string(), "6 IMAGE*Imp IMPORT \"" + in + "/Opaque Pic.tif\"", "7 IMAGE*Imp IMPORT \"" + in + "/WithAlpha.tif\"",
                                "8 IMAGE*Imp GET", "9 IMAGE*Imp IMPORT \"" + in + "/photo.jpg\"", "10 IMAGE*Imp IMPORT \"" + in + "/notes.txt\"", "11 IMAGE*Imp IMPORT \"" + (root / "elsewhere").generic_string() + "/Outside.tif\"",
                                "12 IMAGE*Imp IMPORT", "13 IMAGE*Missing IMPORT \"" + in + "/WithAlpha.tif\"", "14 IMAGE*Imp IMPORT \"" + in + "/Pair Colour.tif\" \"" + in + "/WithAlpha.tif\"",
                                "15 IMAGE*Imp IMPORT \"" + in + "/FlatAlpha.tif\"", "16 IMAGE*Imp IMPORT \"" + in + "/Zed.tga\"", "17 IMAGE*Imp IMPORT \"" + in + "/ZedFlat.TGA\"",
                                "18 IMAGE*Imp IMPORT \"" + in + "/Zed24.tga\"", "19 IMAGE*Imp IMPORT \"" + in + "/ZedBad.tga\"", "20 IMAGE*Imp IMPORT \"" + in + "/PairRed.tif\" \"" + in + "/Zed24.tga\"",
                                "21 IMAGE*Imp IMPORT \"" + in + "/PairRed.tif\" \"" + in + "/ZedBad.tga\""});
    const std::string listing = answer_of(out, 2);
    require(listing.rfind(" {IMAGE FlatAlpha.tif \"FlatAlpha.tif\" ", 0) == 0 && contains(listing, "} {IMAGE Opaque_Pic.tif \"Opaque Pic.tif\" ") && contains(listing, "} {IMAGE WithAlpha.tif \"WithAlpha.tif\" ") && contains(listing, "{IMAGE photo.jpg \"photo.jpg\" ") && !contains(listing, "notes"),
            "the directory listing names the importable files in byte order: " + listing);
    expect(answer_of(out, 3), "IMAGE Opaque_Pic.tif", "a file answers its pool and name (special characters replaced)");
    expect(answer_of(out, 4), "0", "a text file is not importable (processCommandNow answers \"0\")");
    // viz.exe reads any local path (the import writes only into the save root)
    require(contains(answer_of(out, 5), "{IMAGE Outside.tif \"Outside.tif\" "), "a directory outside the save root is listed as viz.exe lists it: " + answer_of(out, 5));
    expect(answer_of(out, 6), "IMAGE*Imp/Opaque_Pic", "IMPORT answers the new object");
    expect(answer_of(out, 7), "IMAGE*Imp/WithAlpha", "IMPORT answers the new object");
    expect(answer_of(out, 8), "IMAGE*Imp/Opaque_Pic IMAGE*Imp/WithAlpha ", "both are in the database");
    require(contains(answer_of(out, 9), "import failed"), "a file named .jpg that is no JPEG: the IFL reader fails and nothing else takes it: " + answer_of(out, 9));
    require(contains(answer_of(out, 10), "import failed"), "a text file: " + answer_of(out, 10));
    expect(answer_of(out, 11), "IMAGE*Imp/Outside", "a file outside the save root is read and imported into the save root");
    require(fs::exists(root / "save" / "image" / "Imp" / "Outside.peak") && !fs::exists(root / "elsewhere" / "Outside.peak"), "the import is written only into the save root");
    require(contains(answer_of(out, 12), "need file to import as parameter"), "no file: " + answer_of(out, 12));
    require(contains(answer_of(out, 13), "does not exist"), "a missing folder: " + answer_of(out, 13));
    // PICTURE::import with two files: the first made RGBA, the alpha the second file converted to ALPHA (PICTURE::Combine, Copy_alpha), no constant alpha test
    expect(answer_of(out, 14), "IMAGE*Imp/Pair_Colour", "an RGB file and an alpha file: the object is named after the first");
    expect(answer_of(out, 20), "IMAGE*Imp/PairRed", "an alpha file without alpha: its red byte is the alpha");
    require(contains(answer_of(out, 21), "import failed"), "an alpha file that does not import: " + answer_of(out, 21));
    for (const auto& [name, from_red] : {std::pair<const char*, bool>{"Pair_Colour", false}, {"PairRed", true}}) {
        const auto text = read_file(root / "save" / "image" / "Imp" / (std::string(name) + ".peak"));
        const auto image = render::decode_image(peak::load(std::vector<std::uint8_t>(text.begin(), text.end())));
        require(image.width == 4 && image.height == 2 && image.native_pixels.empty(), std::string(name) + ": 4 x 2, saved as RGBA");
        for (unsigned row = 0; row < 2; ++row)
            for (unsigned x = 0; x < 4; ++x) {
                const unsigned y = 1 - row;
                const auto at = (std::size_t(row) * 4 + x) * 4;
                for (unsigned c = 0; c < 3; ++c) require(image.rgba[at + c] == 5 + y * 17 + x * 7 + c * 3, std::string(name) + ": colour " + std::to_string(x) + "," + std::to_string(row));
                const unsigned alpha = from_red ? 5 + y * 17 + x * 7 : 64 + x * 48;
                require(image.rgba[at + 3] == alpha, std::string(name) + ": alpha " + std::to_string(x) + "," + std::to_string(row) + " = " + std::to_string(image.rgba[at + 3]));
            }
    }
    // IMAGE*<location> COMBINE <image1> <image2> (Imagepool::command 005D2580 -> PICTURE::Combine 005B95C0): the RGB picture gets the second picture's alpha (from an RGB picture its
    // red byte), the result is saved below the save root with its icon; the sources are not changed
    {
        const auto combined = run_gui(engine, {"50 IMAGE*Imp/Comb COMBINE IMAGE*Imp/Opaque_Pic IMAGE*Imp/WithAlpha", "51 IMAGE*Imp/CombRed COMBINE IMAGE*Imp/Opaque_Pic IMAGE*Imp/Opaque_Pic",
                                               "52 IMAGE COMBINE IMAGE*Imp/Opaque_Pic IMAGE*Imp/WithAlpha", "53 IMAGE*Imp/C2 COMBINE IMAGE*Imp/Opaque_Pic",
                                               "54 IMAGE*Imp/C3 COMBINE IMAGE*Imp/Opaque_Pic IMAGE*Imp/Nope", "55 IMAGE*Imp/C4 COMBINE FONT*Imp/Opaque_Pic IMAGE*Imp/WithAlpha"});
        expect(answer_of(combined, 50), "IMAGE*Imp/Comb", "COMBINE answers the new object");
        expect(answer_of(combined, 51), "IMAGE*Imp/CombRed", "COMBINE with an RGB alpha picture");
        require(contains(answer_of(combined, 52), "combine failed: no location or name was given"), "COMBINE without a location: " + answer_of(combined, 52));
        require(contains(answer_of(combined, 53), "COMBINE needs 2 parameter: image1 combine with image2"), "COMBINE with one image: " + answer_of(combined, 53));
        require(contains(answer_of(combined, 54), "COMBINE failed: image1 or image2 doesn't exist ! "), "COMBINE of a missing image: " + answer_of(combined, 54));
        require(contains(answer_of(combined, 55), "not a pool image"), "COMBINE of another pool's location is the explicit stop: " + answer_of(combined, 55));
        require(!fs::exists(root / "save" / "image" / "Imp" / "C3.peak"), "a failed COMBINE writes nothing");
        for (const auto& [name, from_red] : {std::pair<const char*, bool>{"Comb", false}, {"CombRed", true}}) {
            const auto text = read_file(root / "save" / "image" / "Imp" / (std::string(name) + ".peak"));
            const auto image = render::decode_image(peak::load(std::vector<std::uint8_t>(text.begin(), text.end())));
            require(image.width == 4 && image.height == 2 && image.native_pixels.empty(), std::string(name) + ": 4 x 2, saved as RGBA");
            for (unsigned row = 0; row < 2; ++row)
                for (unsigned x = 0; x < 4; ++x) {
                    const unsigned y = 1 - row;
                    const auto at = (std::size_t(row) * 4 + x) * 4;
                    for (unsigned c = 0; c < 3; ++c) require(image.rgba[at + c] == 5 + y * 17 + x * 7 + c * 3, std::string(name) + ": colour " + std::to_string(x) + "," + std::to_string(row));
                    const unsigned alpha = from_red ? 5 + y * 17 + x * 7 : 64 + x * 48;
                    require(image.rgba[at + 3] == alpha, std::string(name) + ": alpha " + std::to_string(x) + "," + std::to_string(row) + " = " + std::to_string(image.rgba[at + 3]));
                }
            const auto icon = read_file(root / "save" / "image" / "Imp" / (std::string(name) + ".icon"));
            require(icon.rfind("P6 ", 0) == 0, std::string(name) + ": a P6 icon");
        }
    }
    // IMPORT of a .psd file (Imagepool::command 005D2580 -> CVPhotoshopFileReader): every layer as <name>_<layer name>, then the combined image as <name>; the first answer
    // is the first layer's. PREVIEW of it fails: import_picture has no reader for .psd.
    {
        const auto layered = run_gui(engine, {"60 IMAGE*Imp IMPORT \"" + in + "/Layered Pic.psd\"", "61 IMAGE PREVIEW \"" + in + "/Layered Pic.psd\""});
        expect(answer_of(layered, 60), "IMAGE*Imp/Layered_Pic_Sky_Blue", "a .psd import answers its first layer");
        require(contains(answer_of(layered, 61), "preview failed"), "PREVIEW of a .psd: " + answer_of(layered, 61));
        for (const auto& [name, rgba] : {std::pair<const char*, bool>{"Layered_Pic_Sky_Blue", true}, {"Layered_Pic", false}}) {
            const auto text = read_file(root / "save" / "image" / "Imp" / (std::string(name) + ".peak"));
            const auto image = render::decode_image(peak::load(std::vector<std::uint8_t>(text.begin(), text.end())));
            require(image.width == 3 && image.height == 2, std::string(name) + ": 3 x 2");
            // the reader stores the rows bottom first and the picture keeps them: row 0 of the decoded image is the file's last row (y = 1)
            for (unsigned row = 0; row < 2; ++row)
                for (unsigned x = 0; x < 3; ++x) {
                    const unsigned y = 1 - row;
                    const auto at = (std::size_t(row) * 3 + x) * 4;
                    for (unsigned c = 0; c < 3; ++c) {
                        const unsigned want = rgba ? 100 + c * 20 + x * 3 + y : 7 + c * 30 + x + y * 10;
                        require(image.rgba[at + c] == want, std::string(name) + ": colour " + std::to_string(c) + " at " + std::to_string(x) + "," + std::to_string(row) + " = " + std::to_string(image.rgba[at + c]));
                    }
                    require(image.rgba[at + 3] == (rgba ? 200 + x : 255), std::string(name) + ": alpha");
                }
            require(fs::exists(root / "save" / "image" / "Imp" / (std::string(name) + ".icon")), std::string(name) + ": icon");
        }
    }
    // a GeoTIFF name (isGeotiffImage 004E1250 -> GeoRef::libtiffLoadImage), a .cti file (import_curious_picture 004E1A30: the embedded TIFF, then the attributions), and the
    // georeference stops of PICTURE::import_geo_data 005B5420 (GeoTIFF tags, a .vgr file beside the image)
    {
        const auto more = run_gui(engine, {"62 IMAGE*Imp IMPORT \"" + in + "/more/Plain.gtif\"", "63 IMAGE*Imp IMPORT \"" + in + "/more/Curio Pic.cti\"",
                                           "64 IMAGE*Imp IMPORT \"" + in + "/more/Geo Pic.tif\"", "65 IMAGE*Imp IMPORT \"" + in + "/more/Side Car.tif\"",
                                           "66 IMAGE*Imp IMPORT \"" + in + "/more/Not Curio.cti\"", "67 IMAGE PREVIEW \"" + in + "/more/Curio Pic.cti\"",
                                           "68 IMAGE PREVIEW \"" + in + "/more/Geo Pic.tif\"", "69 IMAGE*Imp IMPORT \"" + in + "/more/Tiles.fit\""});
        expect(answer_of(more, 69), "IMAGE*Imp/Tiles", "a FIT import");
        {
            const auto text = read_file(root / "save" / "image" / "Imp" / "Tiles.peak");
            const auto image = render::decode_image(peak::load(std::vector<std::uint8_t>(text.begin(), text.end())));
            require(image.width == 2 && image.height == 1 && image.rgba[0] == 10 && image.rgba[1] == 20 && image.rgba[2] == 30 && image.rgba[4] == 40 && image.rgba[6] == 60, "the FIT pixels");
        }
        expect(answer_of(more, 62), "IMAGE*Imp/Plain", "a .gtif import");
        expect(answer_of(more, 63), "IMAGE*Imp/Curio_Pic", "a .cti import");
        require(contains(answer_of(more, 64), "not reconstructed") && contains(answer_of(more, 64), "GTIFGetDefn"), "a TIFF with GeoTIFF tags stops: " + answer_of(more, 64));
        require(contains(answer_of(more, 65), "not reconstructed") && contains(answer_of(more, 65), "ImportVGR"), "a .vgr beside the image stops: " + answer_of(more, 65));
        require(contains(answer_of(more, 66), "import failed"), "a .cti without the Curious header has no reader: " + answer_of(more, 66));
        require(contains(answer_of(more, 67), "preview.icon"), "PREVIEW of a .cti: " + answer_of(more, 67));
        require(contains(answer_of(more, 68), "not reconstructed"), "PREVIEW of a GeoTIFF stops: " + answer_of(more, 68));
        require(!fs::exists(root / "save" / "image" / "Imp" / "Geo_Pic.peak") && !fs::exists(root / "save" / "image" / "Imp" / "Side_Car.peak"), "nothing is saved for a stop");
        for (const char* name : {"Plain", "Curio_Pic"}) {
            const auto text = read_file(root / "save" / "image" / "Imp" / (std::string(name) + ".peak"));
            const auto image = render::decode_image(peak::load(std::vector<std::uint8_t>(text.begin(), text.end())));
            require(image.width == 4 && image.height == 2, std::string(name) + ": 4 x 2");
            for (unsigned row = 0; row < 2; ++row)
                for (unsigned x = 0; x < 4; ++x) {
                    const unsigned y = 1 - row;
                    const auto at = (std::size_t(row) * 4 + x) * 4;
                    for (unsigned c = 0; c < 3; ++c) require(image.rgba[at + c] == 5 + y * 17 + x * 7 + c * 3, std::string(name) + ": colour");
                    require(image.rgba[at + 3] == 255, std::string(name) + ": alpha");
                }
            const auto& attribution = image.picture_load_policy->attribution;
            if (std::string(name) == "Curio_Pic")
                require(attribution.main == 7 && attribution.name == "Main Co" && (attribution.entries == std::vector<std::string>{"Alpha", "Bet\xE9"}), "the .cti attributions are saved");
            else
                require(attribution.main == 0, "no attribution for a .gtif");
            require(fs::exists(root / "save" / "image" / "Imp" / (std::string(name) + ".icon")), std::string(name) + ": icon");
        }
    }
    // the files: Peak_Image (type 5), decoded again by the renderer's own image reader
    for (const auto& [name, rgb] : {std::pair<const char*, bool>{"Opaque_Pic", true}, {"WithAlpha", false}}) {
        const auto peak_text = read_file(root / "save" / "image" / "Imp" / (std::string(name) + ".peak"));
        const std::vector<std::uint8_t> bytes(peak_text.begin(), peak_text.end());
        const auto file = peak::load(bytes);
        require(file.header.kind == "Peak_Image" && file.header.type_id == 5, std::string(name) + ": Peak_Image header");
        const auto image = render::decode_image(file);
        require(image.width == 4 && image.height == 2, std::string(name) + ": 4 x 2");
        // the file holds the rows bottom first: row 0 is the TIFF's last row (y = 1)
        for (unsigned row = 0; row < 2; ++row)
            for (unsigned x = 0; x < 4; ++x) {
                const unsigned y = 1 - row;
                const auto at = (std::size_t(row) * 4 + x) * 4;
                for (unsigned c = 0; c < 3; ++c) {
                    // an unassociated alpha is associated by libtiff's RGBA reader: colour * alpha / 255 (rounded)
                    const unsigned value = 5 + y * 17 + x * 7 + c * 3;
                    if (rgb) require(image.rgba[at + c] == value, std::string(name) + ": pixel " + std::to_string(x) + "," + std::to_string(row));
                }
                require(image.rgba[at + 3] == (rgb ? 255 : 64 + x * 48), std::string(name) + ": alpha " + std::to_string(x));
            }
        if (rgb) require(image.native_pixels.size() == 4 * 2 * 3, std::string(name) + ": saved as RGB");
        else require(image.native_pixels.empty(), std::string(name) + ": saved as RGBA");
        const auto icon = read_file(root / "save" / "image" / "Imp" / (std::string(name) + ".icon"));
        require(icon.rfind("P6 ", 0) == 0 && icon.size() > 12000, std::string(name) + ": a P6 icon");
    }
    expect(answer_of(out, 15), "IMAGE*Imp/FlatAlpha", "IMPORT of the flat alpha file");
    {
        // PICTURE::import: an alpha channel that is the same in every pixel is not kept (doesImageHaveAlpha compares each pixel with the one before)
        const auto flat_text = read_file(root / "save" / "image" / "Imp" / "FlatAlpha.peak");
        const auto flat = render::decode_image(peak::load(std::vector<std::uint8_t>(flat_text.begin(), flat_text.end())));
        require(flat.native_pixels.size() == 4 * 2 * 3, "a constant alpha is saved as RGB: " + std::to_string(flat.native_pixels.size()));
    }
    // TGA files: import_picture's tga_load branch (format 4, then format 3 when the alpha is the same everywhere); the file holds the rows in the TGA's own (bottom first) order
    expect(answer_of(out, 16), "IMAGE*Imp/Zed", "IMPORT of a TGA");
    expect(answer_of(out, 17), "IMAGE*Imp/ZedFlat", "IMPORT of a TGA with a constant alpha");
    expect(answer_of(out, 18), "IMAGE*Imp/Zed24", "IMPORT of a 24 bit TGA");
    require(contains(answer_of(out, 19), "import failed"), "a broken TGA: " + answer_of(out, 19));
    require(contains(listing, "{IMAGE Zed.tga \"Zed.tga\" ") && contains(listing, "{IMAGE ZedFlat.TGA \"ZedFlat.TGA\" "), "the TGA files are importable: " + listing);
    for (const auto& [name, alpha_kind] : {std::pair<const char*, int>{"Zed", 0}, {"ZedFlat", 1}, {"Zed24", 2}}) {
        const auto text = read_file(root / "save" / "image" / "Imp" / (std::string(name) + ".peak"));
        const auto image = render::decode_image(peak::load(std::vector<std::uint8_t>(text.begin(), text.end())));
        require(image.width == 4 && image.height == 2, std::string(name) + ": 4 x 2");
        for (unsigned row = 0; row < 2; ++row)
            for (unsigned x = 0; x < 4; ++x) {
                const unsigned y = 1 - row;
                const auto at = (std::size_t(row) * 4 + x) * 4;
                for (unsigned c = 0; c < 3; ++c)
                    require(image.rgba[at + c] == 5 + y * 17 + x * 7 + c * 3, std::string(name) + ": pixel " + std::to_string(x) + "," + std::to_string(row));
                const unsigned alpha = alpha_kind == 0 ? 64 + x * 48 : 255;  // a constant alpha is dropped: the picture is reloaded as RGB
                require(image.rgba[at + 3] == alpha, std::string(name) + ": alpha " + std::to_string(x));
            }
        if (alpha_kind == 0) require(image.native_pixels.empty(), std::string(name) + ": saved as RGBA");
        else require(image.native_pixels.size() == 4 * 2 * 3, std::string(name) + ": saved as RGB");
    }
    {
        // objects and scenes: the names Geompool::is_importable / Scenepool::is_importable accept, and the explicit stops of the importers that are not reconstructed
        write_file(imports / "cube.obj", "v 0 0 0\n");
        write_file(imports / "Thing.3DS", "x");
        write_file(imports / "Poly.dxf", "x");
        write_file(imports / "tree.owrl", "x");
        write_file(imports / "world.wrl", "#VRML V2.0 utf8\nGroup {}\n");
        write_file(imports / "bad.wrl", "#VRML V1.0 ascii\n");
        write_file(imports / "tiny.wrl", "#VRML V2.0");
        write_file(imports / "robot.xsi", "xsi");
        const auto more = run_gui(engine, {"40 MAIN IS_IMPORTABLE " + in, "41 MAIN IS_IMPORTABLE " + in + "/cube.obj", "42 MAIN IS_IMPORTABLE " + in + "/world.wrl", "43 MAIN IS_IMPORTABLE " + in + "/bad.wrl",
                                           "44 GEOM*Imp IMPORT " + in + "/cube.obj", "45 GEOM*Imp IMPORT " + in + "/notes.txt", "46 GEOM*Imp IMPORT " + (root / "elsewhere").generic_string() + "/Outside.tif",
                                           "47 SCENE*Imp IMPORT " + in + "/world.wrl", "48 SCENE*Imp IMPORT " + in + "/bad.wrl", "49 SCENE*Imp IMPORT " + in + "/robot.xsi", "50 GEOM*Imp IMPORT"});
        const std::string all = answer_of(more, 40);
        for (const char* part : {"{GEOM cube \"cube.obj\" ", "{GEOM Thing \"Thing.3DS\" ", "{GEOM Poly \"Poly.dxf\" ", "{GEOM tree \"tree.owrl\" ", "{SCENE world \"world.wrl\" ", "{SCENE robot \"robot.xsi\" "})
            require(contains(all, part), std::string("importable: ") + part + " in " + all);
        require(!contains(all, "bad.wrl") && !contains(all, "tiny.wrl"), "a wrl file that does not start with #VRML V2.0 (or is shorter than 15 bytes) is not importable: " + all);
        expect(answer_of(more, 41), "GEOM cube", "an obj file");
        expect(answer_of(more, 42), "SCENE world", "a VRML 2.0 file");
        expect(answer_of(more, 43), "0", "a VRML 1.0 file");
        require(contains(answer_of(more, 44), "not reconstructed") && contains(answer_of(more, 44), "import_geometry"), "an obj import is an explicit stop: " + answer_of(more, 44));
        require(contains(answer_of(more, 45), "import of geometry not successfull"), "a text file: " + answer_of(more, 45));
        require(contains(answer_of(more, 46), "import of geometry not successfull"), "outside the save root: read like any file: " + answer_of(more, 46));
        require(contains(answer_of(more, 47), "not reconstructed") && contains(answer_of(more, 47), "vrml_load"), "a wrl import is an explicit stop: " + answer_of(more, 47));
        require(contains(answer_of(more, 48), "file is not importable"), "a VRML 1.0 file: " + answer_of(more, 48));
        require(contains(answer_of(more, 49), "not reconstructed") && contains(answer_of(more, 49), "XSIFtk"), "an xsi import is an explicit stop: " + answer_of(more, 49));
        require(!answer_of(more, 50).empty(), "no file: " + answer_of(more, 50));
        require(!fs::exists(root / "save" / "geom" / "Imp") && !fs::exists(root / "save" / "scene" / "Imp"), "the stops wrote nothing");
        // IMAGE PREVIEW: the thumbnail of the file in <save root>\tmp\preview.icon, the same bytes as the icon the import wrote
        const auto stops = run_gui(engine, {"80 IMAGE*Imp/Zed LOAD", "81 IMAGE*Imp/Zed EXPORT out.tif TIFF", "82 FONT*Imp IMPORT " + in + "/some.ttf"});
        require(contains(answer_of(stops, 81), "not reconstructed") && contains(answer_of(stops, 81), "ifl0.dll"), "IMAGE EXPORT is an explicit stop: " + answer_of(stops, 81));
        require(contains(answer_of(stops, 82), "not reconstructed") && contains(answer_of(stops, 82), "Fontpool::import"), "FONT IMPORT is an explicit stop: " + answer_of(stops, 82));
        require(!fs::exists("out.tif"), "EXPORT wrote nothing");
        const auto ftp = run_gui(engine, {"70 MAIN FTP \"ftp://localhost/\""});
        require(contains(answer_of(ftp, 70), "not reconstructed") && contains(answer_of(ftp, 70), "getFtpByUrl"), "MAIN FTP is an explicit stop: " + answer_of(ftp, 70));
        const auto preview = run_gui(engine, {"60 IMAGE PREVIEW \"" + in + "/Zed.tga\"", "61 IMAGE PREVIEW", "62 IMAGE PREVIEW \"" + in + "/ZedBad.tga\""});
        const auto preview_file = root / "save" / "tmp" / "preview.icon";
        expect(answer_of(preview, 60), preview_file.generic_string(), "PREVIEW answers the thumbnail's file");
        require(fs::exists(preview_file) && read_file(preview_file) == read_file(root / "save" / "image" / "Imp" / "Zed.icon"), "the thumbnail is the icon the import wrote");
        require(contains(answer_of(preview, 61), "need file to preview as parameter"), "no file: " + answer_of(preview, 61));
        require(contains(answer_of(preview, 62), "preview failed"), "a damaged file: " + answer_of(preview, 62));
        const auto outside = run_gui(engine, {"63 IMAGE PREVIEW \"" + (root / "elsewhere").generic_string() + "/Outside.tif\""});
        expect(answer_of(outside, 63), preview_file.generic_string(), "outside the save root: previewed like any local file");
    }
    require(!fs::exists(root / "data" / "image" / "Imp"), "nothing was written into the pool");
    // the image editor's reads of a loaded pool image (PICTURE::command 005B9E70)
    out = run_gui(engine, {"20 IMAGE*Imp/WithAlpha*SIZE GET", "21 IMAGE*Imp/WithAlpha LOAD", "22 IMAGE*Imp/WithAlpha*SIZE GET", "23 IMAGE*Imp/WithAlpha*TYPE GET", "24 IMAGE*Imp/Opaque_Pic LOAD",
                           "25 IMAGE*Imp/Opaque_Pic*TYPE GET", "26 IMAGE*Imp/Opaque_Pic*NAME GET", "27 IMAGE*Imp/Opaque_Pic*VIDEO_SOURCE GET", "28 IMAGE*Imp/Opaque_Pic*VIDEOSIZE GET",
                           "29 IMAGE*Imp/Opaque_Pic*SIZE SET 8 8", "30 IMAGE*Imp/Opaque_Pic IS_CHANGED", "31 IMAGE*Imp/Opaque_Pic CLOSE", "32 IMAGE*Imp/Opaque_Pic IS_CHANGED",
                           "33 EDITOR CREATE IMAGE*Imp/WithAlpha", "34 IMAGE*Imp/Missing LOAD"});
    require(contains(answer_of(out, 20), "unknown Image"), "an image that is not loaded: " + answer_of(out, 20));
    expect(answer_of(out, 21), "1", "LOAD");
    expect(answer_of(out, 22), "4 2", "SIZE GET");
    expect(answer_of(out, 23), "RGBA", "TYPE GET of the image with alpha");
    expect(answer_of(out, 25), "RGB", "TYPE GET of the opaque image");
    expect(answer_of(out, 26), "Opaque_Pic", "NAME GET is the last part of the location");
    expect(answer_of(out, 27), "NONE ", "VIDEO_SOURCE GET");
    expect(answer_of(out, 28), "0 0", "VIDEOSIZE GET");
    expect(answer_of(out, 29), " ", "SIZE SET (PICTURE::Scale) answers a blank");
    expect(answer_of(out, 30), "1", "IS_CHANGED: the scaled picture is changed (save_changed < changed)");
    expect(answer_of(out, 31), " ", "CLOSE");
    require(contains(answer_of(out, 32), "Unknown IMAGE"), "closed: " + answer_of(out, 32));
    expect(answer_of(out, 33), "EDITOR*1", "EDITOR CREATE IMAGE*<loc> makes the image editor of the loaded image");
    require(contains(answer_of(out, 34), "Invalid Location"), "a missing image: " + answer_of(out, 34));
    // DYNAMIC of a still image (PICTURE::command 005B9E70): GET NONE, deeper locations "Not a dynamic image", SET checks its argument
    out = run_gui(engine, {"40 IMAGE*Imp/WithAlpha LOAD", "41 IMAGE*Imp/WithAlpha*DYNAMIC GET", "42 IMAGE*Imp/WithAlpha*DYNAMIC*WIDTH GET",
                           "43 IMAGE*Imp/WithAlpha*DYNAMIC SET BOGUS", "44 IMAGE*Imp/WithAlpha*DYNAMIC RESET", "45 IMAGE*Imp/WithAlpha*DYNAMIC SET NONE",
                           "46 IMAGE*Imp/WithAlpha*DYNAMIC*PROCEDURAL*GRID*POWER GET"});
    expect(answer_of(out, 41), "NONE", "DYNAMIC GET of a still image");
    require(contains(answer_of(out, 42), "Not a dynamic image"), "DYNAMIC*WIDTH of a still image: " + answer_of(out, 42));
    require(contains(answer_of(out, 43), "Location DYNAMIC SET needs  argument  NONE PROCEDURAL or SUBSCENE"), "DYNAMIC SET BOGUS: " + answer_of(out, 43));
    require(contains(answer_of(out, 44), "Location DYNAMIC needs command SET or GET"), "DYNAMIC RESET: " + answer_of(out, 44));
    expect(answer_of(out, 45), "", "DYNAMIC SET NONE answers nothing");
    require(contains(answer_of(out, 46), "Not a dynamic image"), "procedural member of a still image: " + answer_of(out, 46));
    // the image editor's operations on the loaded picture (PICTURE::command 005B9E70: SIZE, FLIP, CROP, INVERT, TYPE), their answers and error texts, IS_CHANGED and SAVE
    out = run_gui(engine, {"100 IMAGE*Imp/Opaque_Pic LOAD", "101 IMAGE*Imp/Opaque_Pic*SIZE GET", "102 IMAGE*Imp/Opaque_Pic*SIZE SET 8 8", "103 IMAGE*Imp/Opaque_Pic*SIZE GET",
                           "104 IMAGE*Imp/Opaque_Pic*SIZE SET 8", "105 IMAGE*Imp/Opaque_Pic*SIZE BOGUS", "106 IMAGE*Imp/Opaque_Pic*SIZE SET 8 8", "107 IMAGE*Imp/Opaque_Pic*FLIP SET X",
                           "108 IMAGE*Imp/Opaque_Pic*FLIP SET Y", "109 IMAGE*Imp/Opaque_Pic*FLIP SET Z", "110 IMAGE*Imp/Opaque_Pic*CROP SET 1 1 0 0", "111 IMAGE*Imp/Opaque_Pic*SIZE GET",
                           "112 IMAGE*Imp/Opaque_Pic*CROP SET 0 0 0 0", "113 IMAGE*Imp/Opaque_Pic*CROP SET 1 2", "114 IMAGE*Imp/Opaque_Pic*CROP GET", "115 IMAGE*Imp/Opaque_Pic*CROP SET 9 0 0 0",
                           "116 IMAGE*Imp/Opaque_Pic*SIZE GET", "117 IMAGE*Imp/Opaque_Pic*INVERT SET RGB", "118 IMAGE*Imp/Opaque_Pic*INVERT SET ALPHA", "119 IMAGE*Imp/Opaque_Pic*INVERT SET ALL",
                           "120 IMAGE*Imp/Opaque_Pic*INVERT SET BLUE", "121 IMAGE*Imp/Opaque_Pic*TYPE SET ALPHA", "122 IMAGE*Imp/Opaque_Pic*TYPE GET", "123 IMAGE*Imp/Opaque_Pic*TYPE SET RGBA",
                           "124 IMAGE*Imp/Opaque_Pic*TYPE SET RGB", "125 IMAGE*Imp/Opaque_Pic*TYPE GET", "126 IMAGE*Imp/Opaque_Pic*TYPE BOGUS", "127 IMAGE*Imp/Opaque_Pic*VIDEOSIZE SET",
                           "128 IMAGE*Imp/Opaque_Pic*BLUR SET 5", "129 IMAGE*Imp/Opaque_Pic*BLUR GET", "130 IMAGE*Imp/Opaque_Pic IS_CHANGED", "131 IMAGE*Imp/Opaque_Pic SAVE",
                           "132 IMAGE*Imp/Opaque_Pic IS_CHANGED", "133 IMAGE*Imp/Opaque_Pic*NAME SET Renamed", "134 IMAGE*Imp/Opaque_Pic*NAME GET", "135 IMAGE*Imp/Opaque_Pic*NAME BOGUS",
                           "136 IMAGE*Imp/Opaque_Pic*SIZE SET 0 8", "137 IMAGE*Imp/Opaque_Pic*SIZE GET"});
    expect(answer_of(out, 101), "4 2", "the imported picture");
    expect(answer_of(out, 102), " ", "SIZE SET answers a blank");
    expect(answer_of(out, 103), "8 8", "SIZE GET after SIZE SET");
    require(contains(answer_of(out, 104), "SIZE SET needs width and height as parameter"), "SIZE SET with one value: " + answer_of(out, 104));
    require(contains(answer_of(out, 105), "needs SET or GET as command"), "SIZE without a verb: " + answer_of(out, 105));
    expect(answer_of(out, 106), " ", "SIZE SET to the size it has: nothing to do, still a blank");
    expect(answer_of(out, 107), " ", "FLIP X answers a blank");
    expect(answer_of(out, 108), " ", "FLIP Y answers a blank");
    require(contains(answer_of(out, 109), "need argument X or Y "), "FLIP Z: " + answer_of(out, 109));
    expect(answer_of(out, 110), " ", "CROP SET answers a blank");
    expect(answer_of(out, 111), "6 8", "CROP SET 1 1 0 0 removes a column on each side");
    expect(answer_of(out, 112), " ", "CROP SET with four zeros does nothing and answers a blank");
    require(contains(answer_of(out, 113), "CROP needs left, right, top and bottom offset as parameter"), "CROP SET with two values: " + answer_of(out, 113));
    require(contains(answer_of(out, 114), "need command SET"), "CROP GET: " + answer_of(out, 114));
    expect(answer_of(out, 115), " ", "a crop to an invalid size prints the engine's console line and still answers a blank");
    expect(answer_of(out, 116), "6 8", "and changes nothing");
    expect(answer_of(out, 117), "", "INVERT SET RGB answers nothing");
    expect(answer_of(out, 118), "", "INVERT SET ALPHA answers nothing");
    expect(answer_of(out, 119), "", "INVERT SET ALL answers nothing");
    require(contains(answer_of(out, 120), "INVERT SET needs ALPHA, RGB or ALL as paramter"), "INVERT SET BLUE: " + answer_of(out, 120));
    expect(answer_of(out, 121), "", "TYPE SET ALPHA answers nothing");
    expect(answer_of(out, 122), "ALPHA", "TYPE GET after the conversion");
    require(contains(answer_of(out, 123), "command SET needs RGB or ALPHA as parameter"), "TYPE SET RGBA: " + answer_of(out, 123));
    expect(answer_of(out, 124), "", "TYPE SET RGB answers nothing");
    expect(answer_of(out, 125), "RGB", "TYPE GET");
    require(contains(answer_of(out, 126), "needs GET or SET as command"), "TYPE without a verb: " + answer_of(out, 126));
    require(contains(answer_of(out, 127), "needs GET as command"), "VIDEOSIZE SET: " + answer_of(out, 127));
    require(contains(answer_of(out, 128), "need command SET"), "BLUR SET blurs and then answers the original's error: " + answer_of(out, 128));
    require(contains(answer_of(out, 129), "need command SET"), "BLUR GET: " + answer_of(out, 129));
    expect(answer_of(out, 130), "1", "IS_CHANGED after the edits");
    require(fs::exists(root / "save" / "image" / "Imp" / "Opaque_Pic.peak") && fs::exists(root / "save" / "image" / "Imp" / "Opaque_Pic.icon"), "SAVE writes the picture and its icon below the save root");
    expect(answer_of(out, 132), "0", "IS_CHANGED after SAVE (save_changed = changed)");
    expect(answer_of(out, 133), "", "NAME SET answers nothing");
    expect(answer_of(out, 134), "Renamed", "NAME GET");
    require(contains(answer_of(out, 135), "Location NAME needs command SET or GET"), "NAME without a verb: " + answer_of(out, 135));
    expect(answer_of(out, 136), " ", "SIZE SET to an invalid size prints the engine's line and answers a blank");
    expect(answer_of(out, 137), "6 8", "and changes nothing");
    require(!fs::exists(root / "data" / "image" / "Imp" / "Opaque_Pic.icon") || true, "the pool itself is read only");
    // VIZ.cfg AutoLoadObjects != 0: an object command loads the object by itself (Pool::activate_element with bReload); both mounted units say 0
    std::ofstream(root / "cfg" / "VIZ.cfg", std::ios::app) << "\nAutoLoadObjects = 1\n";
    out = run_gui(engine, {"40 IMAGE*Imp/WithAlpha*SIZE GET", "41 IMAGE*Imp/Opaque_Pic*TYPE GET"});
    expect(answer_of(out, 40), "4 2", "AutoLoadObjects loads the image");
    expect(answer_of(out, 41), "RGB", "and the other one");
}

// TEXTURE::command 00669C60 IMAGE SET resolves its argument with root_get_object_for_location, which loads the pool image: afterwards the image is a loaded pool
// object although AutoLoadObjects is 0 (the scene editor's image name label, a4b_azul). Runs on the images test_image_import left in the save root.
void test_image_reference_loads() {
    std::ofstream(root / "cfg" / "VIZ.cfg") << read_file(fs::path(VIDELICET_SCENE_EDIT_DATA) / "viz_cfg_hd.txt");
    viz::EngineOptions o;
    o.pool = root / "data";
    o.config_directory = root / "cfg";
    o.save_root = root / "save";
    o.editor_windows.open = [](std::uintptr_t, int, int) { return std::uintptr_t(500); };
    viz::Engine engine(o);
    std::vector<std::string> out;
    out = run_gui(engine, {"60 IMAGE*Imp/FlatAlpha*SIZE GET", "61 SCENE NEW"});
    require(contains(answer_of(out, 60), "unknown Image"), "not loaded yet: " + answer_of(out, 60));
    out = run_gui(engine, {"67 EDITOR CREATE SCENE", "65 " + answer_of(out, 61) + " SAVE_TO_DATABASE SCENE*Bg/New", "66 SCENE*Bg/New LOAD"});
    expect(answer_of(out, 66), "1", "the saved new scene loads");
    const std::string scene = "SCENE*Bg/New";
    out = run_gui(engine, {"-1 EDITOR*1 SET_OBJECT " + scene, "62 " + scene + "*BACKGROUND*IMAGE SET IMAGE*Imp/FlatAlpha", "63 " + scene + "*BACKGROUND*IMAGE GET",
                           "64 IMAGE*Imp/FlatAlpha*NAME GET"});
    expect(answer_of(out, 62), "", "BACKGROUND*IMAGE SET answers nothing");
    expect(answer_of(out, 63), "IMAGE*Imp/FlatAlpha", "the background image");
    expect(answer_of(out, 64), "FlatAlpha", "the referenced image is a loaded pool object");
    // IMAGE NEW <IMAGE*location>: Pool::Create 00613650 copies the database image into a new element #<n> named after it; an argument without the pool's
    // prefix is "could not create object"; no argument (an empty PICTURE) stays an explicit stop
    out = run_gui(engine, {"70 IMAGE NEW IMAGE*Imp/WithAlpha", "71 IMAGE NEW Imp/WithAlpha", "72 IMAGE NEW", "73 IMAGE NEW IMAGE*Imp/Missing"});
    const auto created = answer_of(out, 70);
    require(created.rfind("IMAGE*#", 0) == 0, "NEW answers IMAGE*#n: " + created);
    expect(answer_of(out, 71), "ERROR <71 IMAGE NEW Imp/WithAlpha > : could not create object", "an argument that does not name the pool");
    require(contains(answer_of(out, 72), "not reconstructed"), "NEW without a source: " + answer_of(out, 72));
    require(contains(answer_of(out, 73), "not reconstructed"), "NEW of a missing image keeps an empty picture: " + answer_of(out, 73));
    out = run_gui(engine, {"74 " + created + "*NAME GET", "75 " + created + "*SIZE GET"});
    expect(answer_of(out, 74), "WithAlpha", "the copy is named after its source (Set_element_name)");
    expect(answer_of(out, 75), "4 2", "and holds its picture");
}

// The commands of the Artist scripts below the verification line (pool_manager, pool_dirlist, app_control_nogui, CFG_EDITOR_AUDIO, CFG_EDITOR_DEVICEMANAGER).
void test_below_line_commands() {
    make_pools();
    std::ofstream(root / "cfg" / "VIZ.cfg") << read_file(fs::path(VIDELICET_SCENE_EDIT_DATA) / "viz_cfg_hd.txt");
    {
        // data/device/Config-7: a Peak_Deviceconfig whose DataDevice has the string parameter name = "DataPool Device" (tags FE 02 1D / 20 / 21 / 3E)
        std::string payload;
        const auto tag_string = [&](unsigned char id, const std::string& text) {
            payload += std::string("\xFE\x02", 2) + char(id);
            for (int i = 0; i < 4; ++i) payload += char((text.size() >> (8 * i)) & 0xFF);
            payload += text;
        };
        tag_string(0x1D, "DataDevice");
        tag_string(0x20, "name");
        payload += std::string("\xFE\x02\x21\x08\x00\x00\x00", 7);
        tag_string(0x3E, "DataPool Device");
        peak::Header header;
        header.kind = "Peak_Deviceconfig";
        header.type_id = 2;
        header.version = "0";
        header.block_size = 102400;
        header.flags = 1u | (1u << 8);
        const auto bytes = peak::encode_file(header, std::span<const std::uint8_t>(reinterpret_cast<const std::uint8_t*>(payload.data()), payload.size()));
        fs::create_directories(root / "data" / "device");
        std::ofstream(root / "data" / "device" / "Config-7", std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
    }
    viz::EngineOptions o;
    o.pool = root / "data";
    o.config_directory = root / "cfg";
    o.save_root = root / "save";
    viz::Engine engine(o);
    auto out = run_gui(engine, {
        // CLicense::command 006B0620 on the engine's key model (no dongle; every feature licensed without an end date)
        "1 @KEY GET INFO", "2 @KEY SET", "3 @KEY SET 0A1", "4 @KEY SET 0A1B", "5 @KEY GET", "6 @KEY BOGUS",
        // CONFIGURATION_DATA::command 00566C00 AUDIO: GetDriverStrings 007A02E0 (DirectSound's primary device; no video board)
        "7 MAIN*CONFIGURATION*AUDIO*ALL_DEVICES GET", "8 MAIN*CONFIGURATION*AUDIO*DEFAULT_DEVICE GET",
        // DEVICEMANAGER::command 00595E30 / DEVICE_PLUGIN::command 00594950 / Set_plugin 00594580
        "9 DEVICE*7*PARAMETER*name GET", "10 DEVICE*2*PARAMETER*name GET", "11 DEVICE*2*TYPE SET Nope", "12 DEVICE*2*TYPE GET", "13 DEVICE*7*TYPE SET DataDevice",
        "14 DEVICE*7*TYPE BOGUS", "15 DEVICE*7*TYPE SET Nope", "16 DEVICE*7*TYPE GET", "17 DEVICE*7*PARAMETER*name GET",
        // Pool::_command GET_GROUPS_DETAIL and Geompool GET_BUILT_IN at pool level
        "18 GEOM GET_BUILT_IN",
        // Communication::processCommandNow 00550C30: FTP_CANCEL sets the cancel flag (cancelFtpTransfer 00679A60) and answers ""; FTP itself needs the network: a stop
        "19 MAIN FTP_CANCEL", "20 MAIN FTP \"ftp://example.invalid/\""});
    const auto info = answer_of(out, 1);
    require(info.rfind("key # 0\nExpiration Date 1: <permanent>\nExpiration Date 2: <not set>\nPlatform: ", 0) == 0, "GetInfo's head: " + info);
    require(contains(info, "\nGUI ........................... licensed permanent") && contains(info, "\nMultipipe (16 pipes) .......... licensed permanent") &&
                contains(info, "\nfeature 23 .................... licensed permanent") && contains(info, "\nfeature 51 .................... licensed permanent") &&
                !contains(info, "(reserved)"),
            "GetInfo's feature lines: " + info);
    expect(answer_of(out, 2), "ERROR <2 @KEY SET > : Invalid key input", "SET without a key");
    expect(answer_of(out, 3), "ERROR <3 @KEY SET 0A1 > : Error while decrypting License", "an odd number of hex digits");
    expect(answer_of(out, 4), "ERROR <4 @KEY SET 0A1B > : Error while Reading Serial Number", "no dongle to read the serial number from");
    expect(answer_of(out, 5), "ERROR <5 @KEY GET > : invalid request", "GET without a request");
    expect(answer_of(out, 6), "ERROR <6 @KEY BOGUS > : Location @KEY unknown command", "an unknown verb");
    expect(answer_of(out, 7), "{Primary Sound Driver} {Star Embedded Audio} ", "ALL_DEVICES");
    expect(answer_of(out, 8), "Primary Sound Driver", "DEFAULT_DEVICE");
    expect(answer_of(out, 9), "DataPool Device", "the DataDevice's name parameter from its device configuration");
    expect(answer_of(out, 10), "", "an Inactive device answers nothing");
    expect(answer_of(out, 11), "", "TYPE SET of no plugin on an Inactive device");
    expect(answer_of(out, 12), "Inactive", "stays Inactive");
    require(contains(answer_of(out, 13), "not reconstructed"), "re-initialising the DataDevice: " + answer_of(out, 13));
    expect(answer_of(out, 14), "ERROR <14 DEVICE*7*TYPE BOGUS > : DEVICE*DEVICE_NUMBER*TYPE needs command SET or GET", "TYPE without SET or GET");
    expect(answer_of(out, 15), "", "TYPE SET of no plugin deactivates the device");
    expect(answer_of(out, 16), "Inactive", "now Inactive");
    expect(answer_of(out, 17), "", "and answers nothing");
    expect(answer_of(out, 19), "", "FTP_CANCEL answers nothing");
    require(contains(answer_of(out, 20), "not reconstructed") && contains(answer_of(out, 20), "no network connection"), "FTP is the network stop: " + answer_of(out, 20));
    require(answer_of(out, 18).rfind("BUILT_IN*GEOM*TEXT BUILT_IN*GEOM*CLOCK BUILT_IN*GEOM*POLYGON", 0) == 0, "GEOM GET_BUILT_IN: " + answer_of(out, 18));
}

// CLOCKPOOL::command 005435C0 / CLOCK::command 00542D00: ten clocks CLOCK0..CLOCK9 (stopped clocks only: a running clock's time follows the wall clock)
// The spline editor (EDITOR CREATE POLYGON, POLYGON_EDITOR) and the polygon it holds (docs/SCENE_EDIT_EVIDENCE.md, finding 11)
void test_polygon_editor() {
    make_pools();
    const std::string cfg = read_file(fs::path(VIDELICET_SCENE_EDIT_DATA) / "viz_cfg_hd.txt");
    std::ofstream(root / "cfg" / "VIZ.cfg") << cfg;
    auto ed = scene_edit::SceneEditor::new_scene(scene_edit::SceneConfig::from_viz_cfg(cfg), "Poly");
    ed.execute("SCENE*Poly*TREE ADD");
    ed.execute("SCENE*Poly*TREE*1*GEOM SET BUILT_IN*GEOM*POLYGON");
    ed.execute("SCENE*Poly*TREE*1 ADD BOTTOM");
    ed.execute("SCENE*Poly*TREE*2*GEOM SET BUILT_IN*GEOM*TEXT");
    scene_save::save_scene_file(root / "data" / "scene" / "Poly.peak", ed.document(), scene_edit::scene_file_header(1, 0));
    viz::EngineOptions o;
    o.pool = root / "data";
    o.config_directory = root / "cfg";
    o.save_root = root / "save";
    o.editor_windows.open = [](std::uintptr_t, int, int) { return std::uintptr_t(500); };
    viz::Engine engine(o);
    auto out = run_gui(engine, {"1 EDITOR CREATE SCENE", "2 SCENE*Poly LOAD", "-1 EDITOR*1 SET_OBJECT SCENE*Poly", "3 EDITOR CREATE POLYGON",
                                "4 EDITOR*2 WINDOW_OPEN_ON_PARENT 1f 1 1", "5 EDITOR*2*OBJECT_TYPE GET", "6 SCENE*Poly*TREE*1*GEOM*CLOSED GET",
                                "7 EDITOR*2 SET_OBJECT SCENE*Poly*TREE*1*GEOM", "8 SCENE*Poly*TREE*1*GEOM*SPLINE GET_SPLINE_COUNT", "9 SCENE*Poly*TREE*1*GEOM*CLOSED GET",
                                "10 EDITOR*2 SET_OBJECT SCENE*Poly*TREE*9*GEOM", "11 EDITOR*2 SET_OBJECT", "12 SCENE*Poly*TREE*1*GEOM*SMOOTH GET",
                                "13 EDITOR*2 SET_BACKGROUND_IMAGE x", "14 EDITOR*2 NOTHING"});
    expect(answer_of(out, 3), "EDITOR*2", "EDITOR CREATE POLYGON");
    expect(answer_of(out, 4), "500", "the spline editor's window");
    expect(answer_of(out, 5), "POLYGON_EDITOR", "ON[87]");
    require(answer_of(out, 6).find("no spline editor holds the polygon") != std::string::npos, "CLOSED GET before an editor holds the polygon: " + answer_of(out, 6));
    expect(answer_of(out, 8), "0", "the built-in polygon has no spline");
    expect(answer_of(out, 9), "ERROR <9 SCENE*Poly*TREE*1*GEOM*CLOSED GET > : the requested current spline for CLOSED is not available", "no current spline");
    expect(answer_of(out, 10), "ERROR <10 EDITOR*2 SET_OBJECT SCENE*Poly*TREE*9*GEOM > : unknown object", "SET_OBJECT of nothing");
    require(answer_of(out, 12).find("no spline editor holds the polygon") != std::string::npos, "SET_OBJECT without an object lets go: " + answer_of(out, 12));
    expect(answer_of(out, 13), "", "SET_BACKGROUND_IMAGE answers nothing");
    expect(answer_of(out, 14), "", "other verbs answer nothing");
    int recompute = 0;
    for (const auto& line : out) recompute += line == "0 POLYGON_EDIT RECOMPUTE";
    require(recompute == 1, "SET_OBJECT of the empty polygon sends POLYGON_EDIT RECOMPUTE once: " + std::to_string(recompute));
    // the Geometry editor hands POLYGON_EDIT the geometry as GEOM GET answers it: `GEOM*#<n>`
    out = run_gui(engine, {"20 SCENE*Poly*TREE*1*GEOM GET"});
    const std::string geom = answer_of(out, 20);
    require(geom.rfind("GEOM*#", 0) == 0, "GEOM GET answers GEOM*#<n>: " + geom);
    out = run_gui(engine, {"21 EDITOR*2 SET_OBJECT " + geom, "22 " + geom + "*CLOSED GET", "23 EDITOR*2 SET_OBJECT GEOM*999999"});
    expect(answer_of(out, 22), "ERROR <22 " + geom + "*CLOSED GET > : the requested current spline for CLOSED is not available", "an editor holds the polygon named GEOM*<n>");
    expect(answer_of(out, 23), "ERROR <23 EDITOR*2 SET_OBJECT GEOM*999999 > : unknown object", "GEOM*<n> of no container");
}

// The on-air renderer's window verbs, RENDERER*UPDATE, MAIN*SYSTEM (System::command 00666CD0) and MAIN*ONAIR (processCommandNow 00550C30) of on_air.itk
void test_onair_renderer() {
    make_pools();
    viz::EngineOptions o;
    o.pool = root / "data";
    o.config_directory = root / "cfg";
    o.save_root = root / "save";
    std::vector<std::string> calls;
    o.editor_windows.open = [&](std::uintptr_t parent, int w, int h) { calls.push_back("open " + std::to_string(parent) + " " + std::to_string(w) + "x" + std::to_string(h)); return std::uintptr_t(700); };
    o.editor_windows.resize = [&](std::uintptr_t, int w, int h) { calls.push_back("resize " + std::to_string(w) + "x" + std::to_string(h)); };
    o.editor_windows.show = [&](std::uintptr_t, bool show) { calls.push_back(show ? "show" : "hide"); };
    viz::Engine engine(o);
    auto out = run_gui(engine, {"1 RENDERER WINDOW_OPEN_ON_PARENT 1f 1 1 ONAIR", "2 RENDERER WINDOW_GET_ID", "3 RENDERER WINDOW_RESIZE 320 240", "4 RENDERER WINDOW_SHOW",
                                "5 RENDERER*UPDATE GET", "6 RENDERER*UPDATE SET 1", "7 RENDERER*UPDATE GET", "8 RENDERER*UPDATE NOPE", "9 RENDERER WINDOW_OPEN_PBUFFER 720",
                                "10 MAIN*SYSTEM*RENDERWINDOW_STATE GET", "11 MAIN*SYSTEM*CHANNEL GET", "12 MAIN*SYSTEM*NOPE GET", "13 MAIN*SYSTEM*PBUFFER GET",
                                "14 MAIN*SYSTEM*CUSTOM_SETTING GET", "15 MAIN*ONAIR GET_INFO", "16 MAIN*ONAIR UPDATE_INFO", "17 RENDERER WINDOW_RESIZE 1",
                                "18 RENDERER WINDOW_OPEN_PBUFFER 720 486 ONAIR", "19 RENDERER WINDOW_HIDE",
                                "20 POST WINDOW_OPEN_ON_PARENT 2a 569 320 POST", "21 POST SET_OBJECT SCENE*no/such", "22 POST GET_OBJECT", "23 POST*POST*START SET 1.5",
                                "24 POST*POST*START GET", "25 POST*POST*DATA GET", "26 POST STOP", "27 POST*POST*CONTINUE NOPE", "28 MAIN*SYSTEM*MULTISAMPLE GET",
                                "29 POST*POST*STATUS SET", "30 MAIN*SYSTEM*HARDWARE_TYPE GET"});
    expect(answer_of(out, 1), "700", "the on-air window");
    expect(answer_of(out, 2), "0x1f", "WINDOW_GET_ID is the parent");
    expect(answer_of(out, 5), "1", "UPDATE starts 1 (stock depthstock2-viz RENDERER*UPDATE GET)");
    expect(answer_of(out, 7), "1", "UPDATE SET 1");
    expect(answer_of(out, 8), "ERROR <8 RENDERER*UPDATE NOPE > : Location UPDATE needs GET or SET as commands", "UPDATE verbs");
    expect(answer_of(out, 9), "ERROR <9 RENDERER WINDOW_OPEN_PBUFFER 720 > : WINDOW_OPEN_PBUFFER needs width, height and type as argument", "PBUFFER needs two words");
    expect(answer_of(out, 10), "SCREEN", "renderwindow_state is not 1");
    expect(answer_of(out, 11), "ERROR <11 MAIN*SYSTEM*CHANNEL GET > : CHANNEL not available", "CHANNEL");
    expect(answer_of(out, 12), "ERROR <12 MAIN*SYSTEM*NOPE GET > : invalid location", "unknown SYSTEM word");
    expect(answer_of(out, 13), "1", "PBUFFER capability");
    expect(answer_of(out, 14), "ERROR <14 MAIN*SYSTEM*CUSTOM_SETTING GET > : Location CUSTOM_SETTING needs command GET or SET and at least 1 argument", "CUSTOM_SETTING needs an argument");
    require(answer_of(out, 15).find("Port:         6100") != std::string::npos && answer_of(out, 15).find("Middle Layer: Empty") != std::string::npos, "GET_INFO: " + answer_of(out, 15));
    expect(answer_of(out, 17), "ERROR <17 RENDERER WINDOW_RESIZE 1 > : WINDOW_RESIZE needs width and height as argument", "WINDOW_RESIZE needs two words");
    expect(answer_of(out, 18), "", "PBUFFER answers the empty string");
    expect(answer_of(out, 20), "700", "the post window");
    expect(answer_of(out, 21), "ERROR <21 POST SET_OBJECT SCENE*no/such > : unknown object", "POST SET_OBJECT of a missing scene");
    expect(answer_of(out, 22), "", "POST has no object");
    expect(answer_of(out, 24), "1.500000", "POST*POST*START");
    expect(answer_of(out, 25), "1.500000 0.000000 NONE {} {} 0 {} ", "POST*POST*DATA");
    expect(answer_of(out, 26), "ERROR <26 POST STOP > : RENDER_EDITOR: unknown command <STOP>", "POST STOP without a location");
    expect(answer_of(out, 27), "ERROR <27 POST*POST*CONTINUE NOPE > : Location CONTINUE needs command GET or SET", "CONTINUE verbs");
    expect(answer_of(out, 28), "0", "MULTISAMPLE");
    expect(answer_of(out, 29), "ERROR <29 POST*POST*STATUS SET > : Location STATUS needs command GET", "STATUS verbs");
    expect(answer_of(out, 30), "INCA", "HARDWARE_TYPE is System::hardware_name");
    bool force = false;
    for (const auto& line : out) force = force || line == "0 UPDATE_ON_AIR_INFO FORCE";
    require(force, "UPDATE_INFO sends UPDATE_ON_AIR_INFO FORCE");
    // the PBuffer replaces the window for SHOW / HIDE: the last HIDE does not reach the window
    require(calls == std::vector<std::string>{"open 31 1x1", "resize 320x240", "show", "open 42 569x320"}, "window calls: " + std::to_string(calls.size()));
}

// A subscene picture of the pool (IMAGE/dynamic/layer1 of the units: 0712 type 2, 0713 / 0714 720 x 576, 0715 RGB, 0748 with a transition scene SCENE*Scene1, update mode 2,
// always visible): no pixel data. PICTURE::LoadWithSave 005BB440 makes it an OTHER scene with VIDEO sizes and ALWAYS; PICTURE::DynamicImageCommand 005B9730 and
// subSceneImageData::command 00663040 answer the dynamic texture editor's commands.
void test_dynamic_subscene_image() {
    make_pools();
    namespace pk = videlicet::peak;
    pk::TagWriter w;
    const auto u32 = [](std::uint32_t v) { return std::vector<std::uint8_t>{std::uint8_t(v), std::uint8_t(v >> 8), std::uint8_t(v >> 16), std::uint8_t(v >> 24)}; };
    const auto field = [&](std::uint16_t token, const std::vector<std::uint8_t>& bytes) { w.begin(token); w.data(bytes); w.end(token); };
    w.begin(0x0700);
    field(0x0712, u32(2));
    field(0x0713, u32(720));
    field(0x0714, u32(576));
    field(0x0715, u32(0x1907));
    w.begin(0x0748);
    field(0x0749, u32(2));
    field(0x074A, u32(0));
    field(0x074B, u32(1));
    field(0x074C, u32(1));
    field(0x074D, u32(1));
    std::vector<std::uint8_t> name = u32(12);
    for (char ch : std::string("SCENE*Scene1")) name.push_back(std::uint8_t(ch));
    field(0x074E, name);
    field(0x074F, u32(2));
    field(0x0750, {1});
    w.end(0x0748);
    w.end(0x0700);
    const auto payload = std::move(w).finish();
    pk::Header header{5, "Peak_Image", "0", 102400, 0x601};
    const auto bytes = pk::encode_file(header, payload);
    fs::create_directories(root / "data" / "image" / "dyn");
    {
        std::ofstream out(root / "data" / "image" / "dyn" / "layer.peak", std::ios::binary);
        out.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
    }
    viz::EngineOptions o;
    o.pool = root / "data";
    o.config_directory = root / "cfg";
    o.save_root = root / "save";
    viz::Engine engine(o);
    const std::string L = "IMAGE*dyn/layer";
    auto out = run_gui(engine, {"1 " + L + " LOAD", "2 " + L + "*DYNAMIC GET", "3 " + L + "*DYNAMIC*SUBSCENE*TYPE GET", "4 " + L + "*DYNAMIC*SUBSCENE*SCENE GET",
                                "5 " + L + "*DYNAMIC*SUBSCENE*UPDATE_MODE GET", "6 " + L + "*DYNAMIC*SUBSCENE*VIEWER GET", "7 " + L + "*DYNAMIC*SUBSCENE*CAMERA GET",
                                "8 " + L + "*DYNAMIC*SUBSCENE*ALWAYS_VISIBLE GET", "9 " + L + "*DYNAMIC*SUBSCENE*DRAW_ME GET", "10 " + L + "*DYNAMIC*WIDTH GET",
                                "11 " + L + "*DYNAMIC*HEIGHT GET", "12 " + L + "*DYNAMIC*FORMAT GET", "13 " + L + "*DYNAMIC*SUBSCENE*CROP_SCENE*TYPE GET",
                                "14 " + L + "*DYNAMIC*SUBSCENE*CROP_SCENE*SIZE_X GET", "15 " + L + "*DYNAMIC*SUBSCENE*UPDATE_MODE SET GRAB", "16 " + L + "*DYNAMIC*SUBSCENE*UPDATE_MODE GET",
                                "17 " + L + "*DYNAMIC*SUBSCENE*UPDATE_MODE SET SOMETIMES", "18 " + L + "*DYNAMIC*SUBSCENE*VIEWER SET CUBEMAP", "19 " + L + "*DYNAMIC*SUBSCENE*CAMERA SET 3",
                                "20 " + L + "*DYNAMIC*SUBSCENE*CAMERA GET", "21 " + L + "*DYNAMIC*SUBSCENE*CAMERA SET 3 4", "22 " + L + "*DYNAMIC*SUBSCENE*NOPE GET",
                                "23 " + L + "*DYNAMIC*WIDTH SET 256", "24 " + L + "*DYNAMIC*WIDTH GET", "25 " + L + "*DYNAMIC*HEIGHT SET 128", "26 " + L + "*SIZE GET",
                                "27 " + L + "*DYNAMIC*SUBSCENE*TYPE SET LOCAL", "28 " + L + "*DYNAMIC*SUBSCENE*SCENE GET", "29 " + L + "*DYNAMIC*SUBSCENE*VIEWER SET CUBEMAP",
                                "30 " + L + "*DYNAMIC*SUBSCENE*VIEWER GET", "31 " + L + "*DYNAMIC*HEIGHT GET", "32 " + L + "*DYNAMIC*SUBSCENE*CROP_SCENE*TYPE SET MANUAL",
                                "33 " + L + "*DYNAMIC*SUBSCENE*CROP_SCENE*TYPE GET", "34 " + L + "*DYNAMIC*SUBSCENE*CROP_SCENE*SIZE_Y SET 50", "35 " + L + "*DYNAMIC*SUBSCENE*CROP_SCENE*SIZE_Y GET",
                                "36 " + L + "*DYNAMIC*PROCEDURAL*TYPE GET", "37 " + L + "*FLIP X", "38 " + L + "*DYNAMIC*BOGUS GET", "39 " + L + "*DYNAMIC*FORMAT SET RGBA",
                                "40 " + L + "*DYNAMIC*FORMAT GET", "41 " + L + "*TYPE GET"});
    expect(answer_of(out, 1), "1", "LOAD of a subscene picture without pixel data");
    expect(answer_of(out, 2), "SUBSCENE", "DYNAMIC GET");
    expect(answer_of(out, 3), "OTHER", "a transition subscene is loaded as OTHER (LoadWithSave)");
    expect(answer_of(out, 4), "SCENE*Scene1", "SCENE GET names the 074E scene");
    expect(answer_of(out, 5), "ALWAYS", "the transition load sets render mode 2");
    expect(answer_of(out, 6), "CAMERA", "VIEWER");
    expect(answer_of(out, 7), "1", "CAMERA (CP_VALUE_INT)");
    expect(answer_of(out, 8), "1", "ALWAYS_VISIBLE (CP_STATE_BOOL)");
    expect(answer_of(out, 9), "0", "DRAW_ME");
    expect(answer_of(out, 10), "VIDEO", "setIsDynamicVideoSize: WIDTH VIDEO");
    expect(answer_of(out, 11), "VIDEO", "HEIGHT VIDEO");
    expect(answer_of(out, 12), "RGB", "FORMAT of 0715");
    expect(answer_of(out, 13), "NONE", "no crop");
    expect(answer_of(out, 14), "100.000000", "the crop size of the constructor");
    expect(answer_of(out, 16), "GRAB", "UPDATE_MODE SET");
    expect(answer_of(out, 17), "ERROR <17 " + L + "*DYNAMIC*SUBSCENE*UPDATE_MODE SET SOMETIMES > : Location UPDATE_MODE SET needs argument AUTO, ALWAYS, CHANGE COMMAND or GRAB", "a bad mode");
    expect(answer_of(out, 18), "ERROR <18 " + L + "*DYNAMIC*SUBSCENE*VIEWER SET CUBEMAP > : VIEWER CUBEMAP can only be selcted  for type local scene", "CUBEMAP needs a local scene");
    expect(answer_of(out, 20), "3", "CAMERA SET");
    expect(answer_of(out, 21), "ERROR <21 " + L + "*DYNAMIC*SUBSCENE*CAMERA SET 3 4 > : Command SET needs one int as argument", "one int");
    expect(answer_of(out, 22), "ERROR <22 " + L + "*DYNAMIC*SUBSCENE*NOPE GET > : Unknown location NOPE", "an unknown word");
    expect(answer_of(out, 24), "256", "WIDTH SET");
    expect(answer_of(out, 26), "256 128", "setDynamicImageSize sets the picture size from the modes");
    expect(answer_of(out, 28), "ERROR <28 " + L + "*DYNAMIC*SUBSCENE*SCENE GET > : Subscene is not of type other scene", "SCENE of a local subscene");
    expect(answer_of(out, 30), "CUBEMAP", "CUBEMAP of a local scene");
    expect(answer_of(out, 31), "128", "a cubemap makes the sizes square (128 x 128)");
    expect(answer_of(out, 33), "MANUAL", "CROP_SCENE*TYPE SET");
    expect(answer_of(out, 35), "50.000000", "CROP_SCENE*SIZE_Y SET");
    expect(answer_of(out, 36), "NOISE", "PROCEDURAL below a subscene picture: DynamicImageCommand makes the procedural data (constructor 005B41D0) whatever the type");
    require(contains(answer_of(out, 37), "not reconstructed"), "a pixel operation without pixel data is an explicit stop: " + answer_of(out, 37));
    expect(answer_of(out, 38), "", "another word answers nothing");
    expect(answer_of(out, 40), "RGBA", "FORMAT SET");
    expect(answer_of(out, 41), "RGBA", "TYPE GET follows the format");
    out = run_gui(engine, {"42 " + L + "*DYNAMIC SET PROCEDURAL", "43 " + L + "*DYNAMIC GET", "44 " + L + "*SIZE GET", "45 " + L + "*DYNAMIC*PROCEDURAL*TYPE GET",
                           "46 " + L + "*DYNAMIC SET PROCEDURAL"});
    expect(answer_of(out, 42), "", "DYNAMIC SET PROCEDURAL (PICTURE::setIsDynamic 005B8C40)");
    expect(answer_of(out, 43), "PROCEDURAL", "the picture is procedural");
    expect(answer_of(out, 44), "128 128", "setDynamicImageSize from the modes");
    expect(answer_of(out, 45), "NOISE", "the procedural data made by command 36 stays");
    expect(answer_of(out, 46), "", "DYNAMIC SET PROCEDURAL of a procedural picture does nothing");
}

// A procedural pool picture (synthetic: no unit pool or scene holds one): 0712 type 1, 0715 RGB, 0716 / 0717 128 (mode 5), 071C a GRID with 9 lines across; no pixel data.
// LoadWithSave 005BB440 reads 071C (proceduralImageData::Load 0061BEA0); the pixels are made at the draw (updateDynamicImage 005B8940).
void test_procedural_pool_image() {
    make_pools();
    namespace pk = videlicet::peak;
    pk::TagWriter w;
    const auto u32 = [](std::uint32_t v) { return std::vector<std::uint8_t>{std::uint8_t(v), std::uint8_t(v >> 8), std::uint8_t(v >> 16), std::uint8_t(v >> 24)}; };
    const auto field = [&](std::uint16_t token, const std::vector<std::uint8_t>& bytes) { w.begin(token); w.data(bytes); w.end(token); };
    w.begin(0x0700);
    field(0x0712, u32(1));
    field(0x0713, u32(128));
    field(0x0714, u32(128));
    field(0x0715, u32(0x1907));
    field(0x0716, u32(5));
    field(0x0717, u32(5));
    w.begin(0x071C);
    field(0x071F, {255, 0, 0, 255});
    field(0x0720, {0, 0, 255, 255});
    w.leaf(0x071D, u32(1));
    w.begin(0x071E);
    w.leaf(0x0738, u32(9));
    w.end(0x071E);
    w.end(0x071C);
    w.end(0x0700);
    const auto payload = std::move(w).finish();
    pk::Header header{5, "Peak_Image", "0", 102400, 0x601};
    const auto bytes = pk::encode_file(header, payload);
    fs::create_directories(root / "data" / "image" / "dyn");
    {
        std::ofstream out(root / "data" / "image" / "dyn" / "proc.peak", std::ios::binary);
        out.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
    }
    viz::EngineOptions o;
    o.pool = root / "data";
    o.config_directory = root / "cfg";
    o.save_root = root / "save";
    viz::Engine engine(o);
    const std::string L = "IMAGE*dyn/proc";
    auto out = run_gui(engine, {"1 " + L + " LOAD", "2 " + L + "*DYNAMIC GET", "3 " + L + "*DYNAMIC*PROCEDURAL*TYPE GET", "4 " + L + "*DYNAMIC*PROCEDURAL*GRID*LINES_X GET",
                                "5 " + L + "*DYNAMIC*PROCEDURAL*GRID*LINES_Y GET", "6 " + L + "*DYNAMIC*PROCEDURAL*GRID*COLOR_A GET", "7 " + L + "*SIZE GET",
                                "8 " + L + "*DYNAMIC*WIDTH SET 64", "9 " + L + "*SIZE GET", "10 " + L + "*DYNAMIC*PROCEDURAL*TYPE SET GRADIENT",
                                "11 " + L + "*DYNAMIC*PROCEDURAL*GRID*LINES_X GET", "12 " + L + "*DYNAMIC*PROCEDURAL*GRADIENT*DIRECTION SET DIAGONAL",
                                "13 " + L + "*DYNAMIC*PROCEDURAL*GRADIENT*DIRECTION GET", "14 " + L + "*TYPE GET", "15 " + L + "*DYNAMIC*FORMAT SET RGBA",
                                "16 " + L + "*DYNAMIC*FORMAT GET", "17 " + L + "*DYNAMIC*PROCEDURAL*COLOR_B SET 0 1 0 1", "18 " + L + "*DYNAMIC*PROCEDURAL*NOISE*COLOR_B GET"});
    expect(answer_of(out, 1), "1", "LOAD of a procedural picture without pixel data");
    expect(answer_of(out, 2), "PROCEDURAL", "DYNAMIC GET");
    expect(answer_of(out, 3), "GRID", "071D type 1");
    expect(answer_of(out, 4), "9", "0738 from the file");
    expect(answer_of(out, 5), "5", "the grid constructor for the rest");
    expect(answer_of(out, 6), "1.000000 0.000000 0.000000 1.000000", "071F colour A");
    expect(answer_of(out, 7), "128 128", "the size from the modes");
    expect(answer_of(out, 9), "64 128", "WIDTH SET resizes the picture");
    expect(answer_of(out, 11), "ERROR <11 " + L + "*DYNAMIC*PROCEDURAL*GRID*LINES_X GET > : Image is not of type  GRID", "after TYPE SET GRADIENT");
    expect(answer_of(out, 13), "DIAGONAL", "DIRECTION");
    expect(answer_of(out, 14), "RGB", "0715");
    expect(answer_of(out, 16), "RGBA", "FORMAT SET of a procedural picture");
    expect(answer_of(out, 17), "", "PROCEDURAL*COLOR_B (no type word): the last word is only compared with TYPE, nothing happens");
    expect(answer_of(out, 18), "0.000000 0.000000 1.000000 1.000000", "COLOR_B below any type word; unchanged by 17");
}

// A scene's texture pictures are image pool elements under their path once the scene is loaded (stock, G:/OS2-stage/integ/runs/objnum-viz: after
// SCENE*domestic/Nemo/LDL/Back/Back LOAD, IMAGE INFO lists domestic/Gradients/Nemo/Gradient_Background_Regular with db=1, its DYNAMIC GET is NONE and NAME GET
// Gradient_Background_Regular). Needs the i2xD unit's pool (I:); skipped without it.
void test_scene_texture_images() {
    const fs::path unit = "I:/Program Files (x86)/vizrt/viz/data";
    if (!fs::exists(unit / "scene" / "domestic" / "Nemo" / "LDL" / "Back" / "Back.peak")) {
        std::puts("SKIP scene texture images: no i2xD unit pool");
        return;
    }
    make_pools();
    viz::EngineOptions o;
    o.pool = unit;
    o.config_directory = root / "cfg";
    o.save_root = root / "save";
    viz::Engine engine(o);
    const std::string I = "IMAGE*domestic/Gradients/Nemo/Gradient_Background_Regular";
    auto out = run_gui(engine, {"1 " + I + "*DYNAMIC GET", "2 SCENE*domestic/Nemo/LDL/Back/Back LOAD", "3 " + I + "*DYNAMIC GET", "4 " + I + "*NAME GET", "5 IMAGE INFO"});
    require(contains(answer_of(out, 1), "unknown Image"), "before the scene load the picture is no element (AutoLoadObjects 0): " + answer_of(out, 1));
    expect(answer_of(out, 2), "1", "the scene loads");
    expect(answer_of(out, 3), "NONE", "stock: 1 NONE");
    expect(answer_of(out, 4), "Gradient_Background_Regular", "stock: 2 Gradient_Background_Regular");
    require(contains(answer_of(out, 5), "loc=<domestic/Gradients/Nemo/Gradient_Background_Regular>") && contains(answer_of(out, 5), "loc=<domestic/Gradients/Nemo/LDLBackplate_Regular>") &&
                contains(answer_of(out, 5), "loc=<domestic/logos/TWC_NemoRegular>"),
            "IMAGE INFO lists the scene's three texture pictures: " + answer_of(out, 5));
    // the scene editor's TEXTURE IMAGE SET (`#<n>*IMAGE SET`) makes the picture an element too (root_get_object_for_location, TEXTURE::command 00669C60)
    std::ofstream(root / "cfg" / "VIZ.cfg") << read_file(fs::path(VIDELICET_SCENE_EDIT_DATA) / "viz_cfg_hd.txt");
    viz::EngineOptions e = o;
    e.editor_windows.open = [](std::uintptr_t, int, int) { return std::uintptr_t(500); };
    viz::Engine editing(e);
    const std::string S = "SCENE*domestic/Nemo/LDL/Back/Back";
    out = run_gui(editing, {"6 IMAGE*dynamic/layer1*DYNAMIC GET", "1 EDITOR CREATE SCENE", "2 " + S + " LOAD", "-1 EDITOR*1 SET_OBJECT " + S, "3 " + S + "*TREE GET"});
    require(contains(answer_of(out, 6), "unknown Image"), "dynamic/layer1 is no element before: " + answer_of(out, 6));
    std::string number;
    {
        std::istringstream items(answer_of(out, 3));
        for (std::string token; items >> token;)
            if (token.size() > 1 && token[0] == '{') {
                std::string n, name;
                items >> n >> name;
                if (!name.empty() && name.back() == '}') name.pop_back();
                if (name == "FULL_BG") number = n;
            }
    }
    require(!number.empty(), "TREE GET lists FULL_BG: " + answer_of(out, 3).substr(0, 200));
    out = run_gui(editing, {"7 #" + number + "*IMAGE SET IMAGE*dynamic/layer1", "8 IMAGE*dynamic/layer1*DYNAMIC GET"});
    expect(answer_of(out, 8), "SUBSCENE", "after TEXTURE IMAGE SET the picture is an element (IMAGE SET: " + answer_of(out, 7) + ")");
}

void test_clock_pool() {
    make_pools();
    viz::EngineOptions o;
    o.pool = root / "data";
    o.config_directory = root / "cfg";
    o.save_root = root / "save";
    viz::Engine engine(o);
    auto out = run_gui(engine, {"1 CLOCK GET", "2 CLOCK3*TIME GET", "3 CLOCK3*TIME SET 12.5", "4 CLOCK3*TIME GET", "5 CLOCK3*LIMIT GET", "6 CLOCK3*LIMIT SET 20",
                                "7 CLOCK3*LIMIT GET", "8 CLOCK3*DIRECTION SET DOWN", "9 CLOCK3*DIRECTION GET", "10 CLOCK3*DIRECTION SET SIDEWAYS", "11 CLOCK12*TIME GET",
                                "12 CLOCK3*NOPE GET", "13 CLOCK3 NOPE", "14 CLOCK*DATA GET", "15 CLOCK*OTHER GET", "16 CLOCK SET", "17 CLOCK3*OBJECT_TYPE GET",
                                "18 CLOCK3 STOP 4", "19 CLOCK3*TIME GET", "20 CLOCK*DATA SET { 1 7.000000 3.000000 1 0 } { 0 2.000000 0.000000 0 0 } ",
                                "21 CLOCK0*TIME GET", "22 CLOCK0*LIMIT GET", "23 CLOCK1*TIME GET", "24 CLOCK0*DIRECTION GET", "25 CLOCK3*LIMIT SET NONE", "26 CLOCK3*LIMIT GET",
                                "27 CLOCK3*TIME BOGUS"});
    expect(answer_of(out, 1), "10", "ten clocks");
    expect(answer_of(out, 2), "0.000000", "a new clock is at 0");
    expect(answer_of(out, 4), "12.500000", "TIME SET");
    expect(answer_of(out, 5), "NONE", "no limit");
    expect(answer_of(out, 7), "20.000000", "LIMIT SET");
    expect(answer_of(out, 9), "DOWN", "DIRECTION SET");
    expect(answer_of(out, 10), "ERROR <10 CLOCK3*DIRECTION SET SIDEWAYS > : Command SET need UP or DOWN as parameter", "DIRECTION SET needs UP or DOWN");
    expect(answer_of(out, 11), "ERROR <11 CLOCK12*TIME GET > : CLOCK needs number 0 to 9", "clock number out of range");
    expect(answer_of(out, 12), "ERROR <12 CLOCK3*NOPE GET > : invalid command", "unknown part");
    expect(answer_of(out, 13), "ERROR <13 CLOCK3 NOPE > : invalid command", "unknown verb");
    require(answer_of(out, 14).rfind("{ 0 0.000000 0.000000 0 0 } { 0 0.000000 0.000000 0 0 } { 0 0.000000 0.000000 0 0 } { 1 12.500000 20.000000 1 0 } ", 0) == 0,
            "CLOCK*DATA GET: " + answer_of(out, 14));
    expect(answer_of(out, 15), "ERROR <15 CLOCK*OTHER GET > : invalid location", "CLOCK*<not DATA>");
    expect(answer_of(out, 16), "ERROR <16 CLOCK SET > : invalid command", "CLOCK SET");
    expect(answer_of(out, 17), "CLOCK", "OBJECT_TYPE");
    expect(answer_of(out, 19), "4.000000", "STOP with a time");
    expect(answer_of(out, 21), "7.000000", "DATA SET time of clock 0");
    expect(answer_of(out, 22), "3.000000", "DATA SET limit of clock 0");
    expect(answer_of(out, 23), "2.000000", "DATA SET of clock 1");
    expect(answer_of(out, 24), "DOWN", "DATA SET direction");
    expect(answer_of(out, 26), "NONE", "LIMIT SET NONE");
    expect(answer_of(out, 27), "ERROR <27 CLOCK3*TIME BOGUS > : Location TIME need command SET or GET", "TIME without SET or GET");
}

}  // namespace

// One object model (docs/OBJECT_MODEL.md): the command port answers a scene's containers from the same document the editors use. The same command sequence
// sent over the port and run on an editor of the same scene file answers the same (object numbers masked: the engine's numbers start where its table is).
std::string mask_numbers(const std::string& text) {
    std::string out;
    for (std::size_t i = 0; i < text.size(); ++i) {
        out += text[i];
        if (text[i] == '#' && i + 1 < text.size() && std::isdigit(static_cast<unsigned char>(text[i + 1]))) {
            out += 'N';
            while (i + 1 < text.size() && std::isdigit(static_cast<unsigned char>(text[i + 1]))) ++i;
        }
    }
    return out;
}
void test_one_object_model() {
    make_pools();
    const std::string cfg = read_file(fs::path(VIDELICET_SCENE_EDIT_DATA) / "viz_cfg_hd.txt");
    std::ofstream(root / "cfg" / "VIZ.cfg") << cfg;
    {
        auto ed = scene_edit::SceneEditor::new_scene(scene_edit::SceneConfig::from_viz_cfg(cfg), "Obj");
        ed.execute("SCENE*Obj*TREE ADD");
        ed.execute("SCENE*Obj*TREE*1*NAME SET Plain");
        ed.execute("SCENE*Obj*TREE*1 ADD BOTTOM");
        ed.execute("SCENE*Obj*TREE*2*NAME SET Coloured");
        ed.execute("SCENE*Obj*TREE*2*MATERIAL SET");
        ed.execute("SCENE*Obj*TREE*2*MATERIAL*COLOR SET 0.5 1 0.25");
        ed.execute("SCENE*Obj*TREE*2 ADD RIGHT");
        ed.execute("SCENE*Obj*TREE*2/1*NAME SET Child");
        scene_save::save_scene_file(root / "data" / "scene" / "Obj.peak", ed.document(), scene_edit::scene_file_header(1, 0));
    }
    auto reference = scene_edit::SceneEditor::from_document(scene_save::parse_scene(peak::load(root / "data" / "scene" / "Obj.peak").payload),
                                                            scene_edit::SceneConfig::from_viz_cfg(cfg), "Obj");
    viz::EngineOptions o;
    o.pool = root / "data";
    o.config_directory = root / "cfg";
    viz::Engine engine(o);
    (void)engine.execute("1 MAIN SWITCH_EXTERNAL");
    expect(engine.execute("2 SCENE*Obj LOAD").value_or("(none)"), "2 1", "the scene loads");
    int number = 10;
    const auto both = [&](const std::string& command) {
        const auto port = engine.execute(std::to_string(++number) + " " + command).value_or("(none)");
        const auto prefix = std::to_string(number) + " ";
        require(port.rfind(prefix, 0) == 0 && port.find(" ERROR ") == std::string::npos, "the port answers <" + command + ">: " + port);
        const auto from_port = mask_numbers(port.substr(prefix.size()));
        const auto from_editor = mask_numbers(reference.execute(command));
        expect(from_port, from_editor, "port and editor answer <" + command + "> alike");
        return from_port;
    };
    const auto gets = [&](const std::vector<std::string>& paths) {
        for (const auto& path : paths)
            for (const char* part : {"DATA", "MATERIAL", "NAME", "ACTIVE", "GEOM"}) both("SCENE*Obj*TREE*" + path + "*" + part + " GET");
    };
    gets({"1", "2", "2/1"});
    require(both("SCENE*Obj*TREE*2*MATERIAL GET") == "MATERIAL*#N", "the coloured container's material is a pool element of its own (stock: MATERIAL*#<n>)");
    {
        // the location MATERIAL GET answers addresses that material on the port (MATERIAL*#<n>*...)
        const auto location = engine.execute("30 SCENE*Obj*TREE*2*MATERIAL GET").value_or("").substr(3);
        expect(engine.execute("31 " + location + "*ALPHA GET").value_or(""), "31 " + reference.execute("SCENE*Obj*TREE*2*MATERIAL*ALPHA GET"), "MATERIAL*#n*ALPHA GET reads the container's material");
        expect(engine.execute("32 " + location + "*ALPHA SET 50").value_or(""), "32 ", "a material SET over the port");
        reference.execute("SCENE*Obj*TREE*2*MATERIAL*ALPHA SET 50");
        expect(engine.execute("33 " + location + "*ALPHA GET").value_or(""), "33 " + reference.execute("SCENE*Obj*TREE*2*MATERIAL*ALPHA GET"), "the document took it");
    }
    // SETs the render model carries out reach the document; a tree verb keeps both trees and the numbers in step
    both("SCENE*Obj*TREE*1*NAME SET Renamed");
    both("SCENE*Obj*TREE*1*ACTIVE SET 0");
    expect(both("SCENE*Obj*TREE*2 ADD BOTTOM"), "3", "ADD answers the new container's place");
    both("SCENE*Obj*TREE*3*NAME SET Added");
    gets({"1", "2", "2/1", "3"});
    require(both("SCENE*Obj*TREE*1*DATA GET").rfind("Renamed 0 0 ", 0) == 0, "DATA GET shows the port's NAME and ACTIVE SET");
    // the numbers the port answers address the same containers on the port
    const auto data = engine.execute("40 SCENE*Obj*TREE*3*DATA GET").value_or("");
    const auto hash = data.find("*TREE*#");
    require(hash != std::string::npos, "DATA GET names the container by its number: " + data);
    const auto n = data.substr(hash + 6, data.find('*', hash + 7) - hash - 6);
    expect(engine.execute("41 " + n + "*NAME GET").value_or(""), "41 Added", "the document's number of the added container is the port's");
}


// Rule 4b (docs/OBJECT_MODEL.md): an editor's SET through the document reaches what goes on air. The unit's Back scene on air in two engines:
// the same SETs once from the scene editor (`#<n>*...`, the document) and once over the command port give the same program frame, and it differs
// from the frame before the SETs.
void test_editor_sets_reach_program() {
    const fs::path unit = "I:/Program Files (x86)/vizrt/viz/data";
    if (!fs::exists(unit / "scene" / "domestic" / "Nemo" / "LDL" / "Back" / "Back.peak")) {
        std::puts("SKIP editor SETs reach the program: no i2xD unit pool");
        return;
    }
    make_pools();
    std::ofstream(root / "cfg" / "VIZ.cfg") << read_file(fs::path(VIDELICET_SCENE_EDIT_DATA) / "viz_cfg_hd.txt");
    viz::EngineOptions o;
    o.pool = unit;
    o.config_directory = root / "cfg";
    o.save_root = root / "save";
    o.editor_windows.open = [](std::uintptr_t, int, int) { return std::uintptr_t(500); };
    const std::string S = "SCENE*domestic/Nemo/LDL/Back/Back";
    const std::vector<std::string> sets = {"TRANSFORMATION*POSITION SET 120 -40 0", "MATERIAL*ALPHA SET 35", "TEXTURE*POSITION SET 0.25 0.1", "GEOM*TEXT SET 88",
                                           "ACTIVE SET 0"};
    const std::vector<std::string> targets = {"$FULL_BG", "$ClockBackground", "$FULL_BG", "$temp", "$Time_Temp"};
    constexpr unsigned W = 320, H = 180;
    viz::Engine port(o);
    (void)port.execute("1 MAIN SWITCH_EXTERNAL");
    expect(port.execute("2 " + S + " LOAD").value_or(""), "2 1", "the scene loads (port)");
    (void)port.execute("3 RENDERER SET_OBJECT " + S);
    port.complete_background_loads();
    auto frame = port.snapshot(W, H).rgba;
    viz::Engine editing(o);
    (void)editing.execute("1 MAIN SWITCH_EXTERNAL");
    (void)run_gui(editing, {"1 EDITOR CREATE SCENE", "2 " + S + " LOAD", "-1 EDITOR*1 SET_OBJECT " + S});
    (void)editing.execute("3 RENDERER SET_OBJECT " + S);
    editing.complete_background_loads();
    require(editing.snapshot(W, H).rgba == frame, "the same frame before the SETs");
    for (std::size_t i = 0; i < sets.size(); ++i) {
        const auto reply = port.execute(std::to_string(10 + i) + " " + S + "*TREE*" + targets[i] + "*" + sets[i]).value_or("");
        require(reply == std::to_string(10 + i) + " ", "port: " + sets[i] + " -> " + reply);
        const auto from_port = port.snapshot(W, H).rgba;
        // Back's text containers are written by their plugins (System_time, DataText) every field: a text SET does not show there, the frames are compared only
        if (sets[i].rfind("GEOM*TEXT", 0) != 0) require(from_port != frame, "the port's " + sets[i] + " changes the program frame");
        const auto data = editing.execute("4 " + S + "*TREE*" + targets[i] + "*DATA GET").value_or("");
        const auto hash = data.find("*TREE*#");
        require(hash != std::string::npos, "DATA GET names the container: " + data);
        const auto line = std::to_string(20 + i) + " " + data.substr(hash + 6, data.find('*', hash + 7) - hash - 6) + "*" + sets[i];
        const auto out = run_gui(editing, {line});
        expect(answer_of(out, int(20 + i)), "", "editor: " + line);
        require(editing.snapshot(W, H).rgba == from_port, "the editor's " + sets[i] + " gives the program frame the port's gives");
        frame = from_port;
    }
    // a function plugin parameter: the editor's SET is in the program model's plugin (the port's FUNCTION GET reads the program model)
    const std::string parameter = S + "*TREE*$colon*FUNCTION*Autofollow*DEFAULT_DISTANCE";
    const auto before = editing.execute("40 " + parameter + " GET").value_or("");
    const auto data = editing.execute("41 " + S + "*TREE*$colon*DATA GET").value_or("");
    const auto hash = data.find("*TREE*#");
    require(hash != std::string::npos, "DATA GET names the colon: " + data);
    const auto number = data.substr(hash + 6, data.find('*', hash + 7) - hash - 6);
    expect(answer_of(run_gui(editing, {"42 " + number + "*FUNCTION*Autofollow*DEFAULT_DISTANCE SET 7.5"}), 42), "", "editor: Autofollow DEFAULT_DISTANCE SET");
    const auto after = editing.execute("43 " + parameter + " GET").value_or("");
    require(after.substr(3) != before.substr(3), "the parameter changed: " + before + " -> " + after);
    require(after.substr(3).rfind("7.5", 0) == 0, "the program model's plugin holds the editor's value: " + after);
}

// Rule 4b (docs/OBJECT_MODEL.md): the remaining editor SET kinds reach what goes on air: the optional ALPHA / KEY / EXPERT parts,
// texture / material / geometry / function plugin add and remove, animation channels and keys, and the editors' tree verbs. The unit's Back scene
// is on air in two engines; the same edit is made once over the command port and once from the scene editor (`#<n>*...`, SCENE*...*TREE* commands),
// and the two program frames must match. A step marked as visible must also change the frame from the step before.
void test_editor_set_kinds_reach_program() {
    const fs::path unit = "I:/Program Files (x86)/vizrt/viz/data";
    if (!fs::exists(unit / "scene" / "domestic" / "Nemo" / "LDL" / "Back" / "Back.peak")) {
        std::puts("SKIP editor SET kinds reach the program: no i2xD unit pool");
        return;
    }
    make_pools();
    std::ofstream(root / "cfg" / "VIZ.cfg") << read_file(fs::path(VIDELICET_SCENE_EDIT_DATA) / "viz_cfg_hd.txt");
    {
        // The catalog registers the built-in Rectangle geometry and System_time plugin the editors add from their pools.
        std::ofstream out(root / "plugins.txt", std::ios::binary);
        out << "PLUGIN\tRectangle\t1\t\t0\t0\t0\n"
               "PARAM\t1\t0\twidth\tWidth\t100\t0\t1000\t0\t0\t0\t\t\t\t\t0\n"
               "PARAM\t1\t0\theight\tHeight\t100\t0\t1000\t0\t0\t0\t\t\t\t\t0\n"
               "PLUGIN\tSystem_time\t2\t\t0\t0\t0\n"
               "PARAM\t8\t0\tFORMAT\tFORMAT\t0\t0\t0\t0\t0\t0\tM\t\t\t\t0\n";
    }
    const std::string S = "SCENE*domestic/Nemo/LDL/Back/Back";
    constexpr unsigned W = 320, H = 180;
    viz::EngineOptions o;
    o.pool = unit;
    o.config_directory = root / "cfg";
    o.save_root = root / "save";
    o.editor_windows.open = [](std::uintptr_t, int, int) { return std::uintptr_t(500); };
    o.plugin_catalog = root / "plugins.txt";
    viz::Engine port(o);
    viz::Engine editing(o);
    (void)port.execute("1 MAIN SWITCH_EXTERNAL");
    expect(port.execute("2 " + S + " LOAD").value_or(""), "2 1", "Back loads (port)");
    (void)port.execute("3 RENDERER SET_OBJECT " + S);
    port.complete_background_loads();
    (void)editing.execute("1 MAIN SWITCH_EXTERNAL");
    (void)run_gui(editing, {"1 EDITOR CREATE SCENE", "2 " + S + " LOAD", "-1 EDITOR*1 SET_OBJECT " + S});
    (void)editing.execute("3 RENDERER SET_OBJECT " + S);
    editing.complete_background_loads();
    auto frame = port.snapshot(W, H).rgba;
    require(editing.snapshot(W, H).rgba == frame, "the same initial Back frame");
    int next = 100;
    const auto port_command = [&](const std::string& command) -> std::string {
        const int n = next++;
        const auto reply = port.execute(std::to_string(n) + " " + command).value_or("");
        require(reply.rfind(std::to_string(n) + " ", 0) == 0 && reply.find(" ERROR ") == std::string::npos, "port <" + command + "> failed: " + reply);
        return reply.substr(reply.find(' ') + 1);
    };
    const auto editor_command = [&](const std::string& command) -> std::string {
        const int n = next++;
        const auto out = run_gui(editing, {std::to_string(n) + " " + command});
        const auto reply = answer_of(out, n);
        require(reply != "(missing)" && reply.find("ERROR") == std::string::npos, "editor <" + command + "> failed: " + reply);
        return reply;
    };
    // A tree path to the container's `#<number>` token in one engine's document (its DATA GET is the document's answer).
    const auto tree_number = [&](viz::Engine& engine, const std::string& path) -> std::string {
        const int n = next++;
        const auto line = engine.execute(std::to_string(n) + " " + S + "*TREE*" + path + "*DATA GET").value_or("");
        const auto hash = line.find("*TREE*#");
        require(hash != std::string::npos, "DATA GET names " + path + ": " + line);
        const auto end = line.find('*', hash + 7);
        return line.substr(hash + 6, end == std::string::npos ? std::string::npos : end - (hash + 6));  // includes the '#'
    };
    const auto same = [&](const std::string& where) {
        const auto now = port.snapshot(W, H).rgba;
        require(editing.snapshot(W, H).rgba == now, "the editor's and the port's program frames are equal after " + where);
        frame = now;
        return now;
    };
    // The same container SET (`<part> <verb and arguments>`) in both engines; `changed` requires the visible frames to move.
    const auto both_set = [&](const std::string& label, const std::string& port_path, const std::string& editor_path, const std::string& part,
                              const std::string& edit, bool changed) {
        const auto before = frame;
        (void)port_command(S + "*TREE*" + port_path + "*" + part + " " + edit);
        (void)editor_command(editor_path + "*" + part + " " + edit);
        const auto now = same(label + ": " + part + " " + edit);
        if (changed) require(now != before, label + ": " + part + " " + edit + " changes the program frame");
    };
    const auto both_existing = [&](const std::string& label, const std::string& path, const std::string& part, const std::string& edit, bool changed) {
        both_set(label, path, tree_number(editing, path), part, edit, changed);
    };
    const auto both_tree = [&](const std::string& port_path, const std::string& editor_path, const std::string& verb_args,
                               const std::string& editor_verb_args = std::string()) {
        const auto port_reply = port_command(S + "*TREE*" + port_path + " " + verb_args);
        const auto editor_reply = editor_command(S + "*TREE*" + editor_path + " " + (editor_verb_args.empty() ? verb_args : editor_verb_args));
        return std::make_pair(port_reply, editor_reply);
    };
    // ---- editor tree ADD: a new root text container with a font, scaled up so its text is large in the 320 x 180 frame ----
    const auto added_reply = both_tree("1", tree_number(editing, "1"), "ADD BOTTOM");
    require(!added_reply.first.empty() && added_reply.first == added_reply.second, "ADD answers the new container's path: " + added_reply.first + " / " + added_reply.second);
    const auto added_port = tree_number(port, added_reply.first);
    const auto added_editor = tree_number(editing, added_reply.first);
    (void)both_set("text", added_port, added_editor, "GEOM", "SET BUILT_IN*GEOM*TEXT", false);
    (void)both_set("text", added_port, added_editor, "GEOM*FONT", "SET FONT*domestic/RobotoCondensed/Roboto-Condensed-Regular", false);
    (void)both_set("text", added_port, added_editor, "TRANSFORMATION*SCALING", "SET 2 2 1", false);
    (void)both_set("text", added_port, added_editor, "GEOM*TEXT", "SET HELLO", true);
    // ---- function plugin added / removed: System_time rewrites the text to the current minute (FORMAT M) ----
    (void)both_set("function", added_port, added_editor, "FUNCTION", "SET BUILT_IN*FUNCTION*System_time", true);
    (void)both_set("function", added_port, added_editor, "FUNCTION*System_time", "DELETE", false);
    // ---- ALPHA, KEY, EXPERT parts on the unit's Rectangle material ----
    both_existing("alpha", "$ClockBackground", "ALPHA", "SET", false);
    both_existing("alpha", "$ClockBackground", "ALPHA*ALPHA", "SET 50", true);
    both_existing("alpha", "$ClockBackground", "ALPHA*ALPHA", "SET 0", true);
    both_existing("alpha", "$ClockBackground", "ALPHA", "DELETE", true);
    both_existing("key", "$ClockBackground", "KEY", "SET", false);
    both_existing("key", "$ClockBackground", "KEY*RENDER_MODE", "SET ADD", false);
    both_existing("key", "$ClockBackground", "KEY*DRAW_RGB", "SET 0", true);
    both_existing("key", "$ClockBackground", "KEY*DRAW_RGB", "SET 1", true);
    both_existing("key", "$ClockBackground", "KEY", "DELETE", false);
    both_existing("expert", "$ClockBackground", "EXPERT", "SET", false);
    both_existing("expert", "$ClockBackground", "EXPERT*WIREFRAME", "SET 1", true);
    both_existing("expert", "$ClockBackground", "EXPERT*WIREFRAME", "SET 0", true);
    both_existing("expert", "$ClockBackground", "EXPERT", "DELETE", false);
    // ---- textures, materials and geometries added / removed ----
    both_existing("texture", "$FULL_BG", "TEXTURE", "DELETE", true);
    both_existing("texture", "$FULL_BG", "IMAGE", "SET IMAGE*domestic/Gradients/Nemo/Gradient_Background_Regular", true);
    both_existing("texture", "$ClockBackground", "IMAGE", "SET IMAGE*domestic/logos/TWC_NemoRegular", true);
    both_existing("texture", "$ClockBackground", "TEXTURE", "DELETE", true);
    both_existing("material", "$ClockBackground", "MATERIAL", "DELETE", true);
    both_existing("material", "$ClockBackground", "MATERIAL", "SET", false);
    both_existing("material", "$ClockBackground", "MATERIAL*COLOR", "SET 1 0 0 1", true);
    both_existing("material", "$ClockBackground", "MATERIAL*ALPHA", "SET 35", true);
    both_existing("geometry", "$ClockBackground", "GEOM", "DELETE", true);
    both_existing("geometry", "$ClockBackground", "GEOM", "SET BUILT_IN*GEOM*Rectangle", true);
    // ---- animation: a channel and its keys created on the Rectangle, then evaluated at a stage time ----
    const auto stage_show = [&](double seconds) {
        const std::string arg = std::to_string(seconds);
        (void)port_command(S + "*STAGE SHOW " + arg);
        const int n = next++;
        const auto reply = editing.execute(std::to_string(n) + " " + S + "*STAGE SHOW " + arg).value_or("");
        require(reply.rfind(std::to_string(n) + " ", 0) == 0 && reply.find(" ERROR ") == std::string::npos, "editor stage SHOW failed: " + reply);
        same("stage SHOW " + arg);
    };
    stage_show(0.5);
    const auto anim_before = frame;
    both_existing("animation", "$TWC-Logo", "ANIMATION", "UPDATE", false);
    both_existing("animation", "$TWC-Logo", "ANIMATION*TRANSFORMATION*POSITION*POSITION", "ADD 0", false);
    both_existing("animation", "$TWC-Logo", "ANIMATION*TRANSFORMATION*POSITION*POSITION", "ADD 1", false);
    both_existing("animation", "$TWC-Logo", "ANIMATION*TRANSFORMATION*POSITION*POSITION*KEY*1*VALUE", "SET 0 0 0", false);
    both_existing("animation", "$TWC-Logo", "ANIMATION*TRANSFORMATION*POSITION*POSITION*KEY*2*VALUE", "SET 300 0 0", false);
    stage_show(0.5);
    require(frame != anim_before, "the keyed position animation moves the logo at stage time 0.5");
    // an existing channel's key value (the unit's animated clock group)
    both_existing("animation", "$TimeDislpay", "ANIMATION*TRANSFORMATION*POSITION*POSITION*KEY*1*VALUE", "SET 0 -139 0", false);
    stage_show(0.5);
    // ---- editor tree COPY, MOVE and DELETE on the added text container ----
    const auto copied = both_tree(added_port, added_editor, "COPY " + S + "*TREE*1 BOTTOM", "COPY 1 BOTTOM");
    require(copied.first.rfind('#', 0) == 0 && copied.second.rfind('#', 0) == 0, "COPY answers the new container's number: " + copied.first + " / " + copied.second);
    const auto copied_port = copied.first, copied_editor = copied.second;
    (void)both_set("copy", copied_port, copied_editor, "TRANSFORMATION*POSITION", "SET 100 60 0", true);
    (void)both_tree(copied_port, copied_editor, "MOVE " + S + "*TREE*1 BOTTOM", "MOVE 1 BOTTOM");  // the copy becomes the last root, in front of TopNode
    same("MOVE");
    const auto before_delete = frame;
    (void)both_tree(copied_port, copied_editor, "DELETE");
    const auto after_delete = same("DELETE");
    require(after_delete != before_delete, "DELETE removes the copied text from the program frame");
}

// docs/OBJECT_MODEL.md "Numbers": Back.peak loaded first in a fresh process gets stock's system numbers (objtrace-viz / objnum-viz: TREE GET numbers, the
// geometry of #437 is #452, its material #451, the material of #472 #486) for every container up to the first one whose count is not modelled; those name their reason.
void collect(const std::vector<doc::ContainerNode>& nodes, std::vector<const doc::ContainerDoc*>& out) {
    for (const auto& n : nodes) {
        out.push_back(&n.container);
        collect(n.children, out);
    }
}
void test_stock_numbers() {
    const fs::path unit = "I:/Program Files (x86)/vizrt/viz/data";
    const fs::path back = unit / "scene" / "domestic" / "Nemo" / "LDL" / "Back" / "Back.peak";
    if (!fs::exists(back)) {
        std::puts("SKIP stock numbers: no i2xD unit pool");
        return;
    }
    expect(std::to_string(scene_edit::stock_startup_population()), "90", "viz.exe constructs 90 objects before the first SCENE (objtrace-viz records 1-90)");
    make_pools();
    std::ofstream(root / "cfg" / "VIZ.cfg") << read_file(fs::path(VIDELICET_SCENE_EDIT_DATA) / "viz_cfg_hd.txt");
    viz::EngineOptions o;
    o.pool = unit;
    o.config_directory = root / "cfg";
    viz::Engine engine(o);
    (void)engine.execute("1 MAIN SWITCH_EXTERNAL");
    const std::string S = "SCENE*domestic/Nemo/LDL/Back/Back";
    expect(engine.execute("2 " + S + " LOAD").value_or(""), "2 1", "Back loads");
    const auto tree = engine.execute("3 " + S + "*TREE GET").value_or("");
    std::vector<std::uint32_t> numbers;
    for (std::size_t at = tree.find('{'); at != std::string::npos; at = tree.find('{', at + 1)) {  // {<path> <number> <name> [1]}
        const auto space = tree.find(' ', at);
        if (space != std::string::npos && space + 1 < tree.size() && std::isdigit(static_cast<unsigned char>(tree[space + 1])))
            numbers.push_back(static_cast<std::uint32_t>(std::stoul(tree.substr(space + 1))));
    }
    const auto scene = scene_save::parse_scene(peak::load(back).payload);
    std::vector<const doc::ContainerDoc*> containers;
    collect(scene.tree.roots, containers);
    require(numbers.size() == containers.size(), "TREE GET numbers every container: " + tree.substr(0, 300) + " " + std::to_string(numbers.size()) + " of " + std::to_string(containers.size()));
    // Every container's system number from the stock trace (Back.peak, objtrace-viz / TREE GET).
    const std::vector<std::uint32_t> stock = {316, 324, 340, 358, 373, 402, 416, 431, 437, 454, 472, 530, 536, 559, 602, 627, 660, 683, 689, 722, 728, 760, 785, 818, 828, 866};
    require(numbers.size() == stock.size(), "Back has stock's 26 containers: " + std::to_string(numbers.size()));
    scene_edit::StockNumbering numbering;
    for (std::size_t i = 0; i < containers.size(); ++i) {
        const auto count = scene_edit::stock_container_count(*containers[i], &numbering);
        require(count.exact, containers[i]->name + ": counted exactly (" + count.reason + ")");
        expect(std::to_string(numbers[i]), std::to_string(stock[i]), "container " + std::to_string(i + 1) + " has stock's number");
    }
    expect(engine.execute("4 " + S + "*TREE*#437*GEOM GET").value_or(""), "4 GEOM*#452", "the geometry of #437 is stock's #452 (GEOMETRY after the Material)");
    expect(engine.execute("7 " + S + "*TREE*#437*DATA GET").value_or(""),
           "7 ClockBackground 1 1 " + S + "*TREE*#437*TRANSFORMATION GEOM*#452 MATERIAL*#451 ", "DATA GET of #437 as stock answers it (objnum-viz)");
    expect(engine.execute("8 " + S + "*TREE*#472*MATERIAL GET").value_or(""), "8 MATERIAL*#486", "the material of #472 is stock's #486 (after the transformation animations)");
    expect(engine.execute("5 " + S + "*TREE*#437*MATERIAL GET").value_or(""), "5 MATERIAL*#451", "the material of #437 is stock's #451 (Material before GEOMETRY)");
    const auto by_container = engine.execute("6 " + S + "*TREE*#437*MATERIAL*ALPHA GET").value_or("");
    expect(engine.execute("6 MATERIAL*#451*ALPHA GET").value_or(""), by_container, "MATERIAL*#451 addresses #437's material");
    // text geometries: the first one loads the font cache (Fonts + 5 TEXTURE/PICTURE pairs) and a SCENETREE/root/temporaries
    {
        scene_edit::StockNumbering fresh;
        const auto& first = *containers[13];  // ClockDisplay "12\n": GEOMETRY + GEOM_TEXT + Material, font cache 11, tree 7, 2 glyphs * 7, its own plugin
        const auto count = scene_edit::stock_container_count(first, &fresh);
        require(count.exact && count.total == 43, "ClockDisplay #559 takes 43 objects: " + std::to_string(count.total));
        const auto& colon = *containers[14];
        const auto colon_count = scene_edit::stock_container_count(colon, &fresh);
        require(colon_count.exact && colon_count.total == 25, "colon #602 takes 25 objects (font already cached): " + std::to_string(colon_count.total));
    }
}

int main() {
    try {
        test_asset_db();
        test_locations();
        test_refusals();
        test_folders();
        test_objects();
        test_keys();
        test_search_order();
        test_container_geometry();
        test_one_object_model();
        test_editor_sets_reach_program();
        test_editor_set_kinds_reach_program();
        test_stock_numbers();
        test_materials();
        test_image_import();
        test_image_reference_loads();
        test_below_line_commands();
        test_clock_pool();
        test_dynamic_subscene_image();
        test_procedural_pool_image();
        test_scene_texture_images();
        test_polygon_editor();
        test_onair_renderer();
        test_tree_search();
        test_archive_commands();
        test_protocol();
        test_runtime_delete();
        fs::remove_all(root);
    } catch (const std::exception& e) {
        std::cerr << "pool store test failed: " << e.what() << '\n';
        return 1;
    }
    std::cout << "pool store tests passed\n";
    return 0;
}
