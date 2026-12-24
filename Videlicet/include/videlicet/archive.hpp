#pragma once
// ARCHIVE of viz.exe 2.8 (the Archive view and the archive part of the Import view): ARCHIVE::command 00539170, Save_list 005371B0, Save_header 00537790, Import_object 00537A20,
// is_importable 005383B0, getArchiveContents 00538FA0, Add_referenced_objects 00538840 and the evFile primitives export_file 006BD2C0 / import_file 006BCB70 / skip_file 006BCCF0
// (phase A6b, docs/ARTIST_ADMIN.md). Platform free; the pools' files are reached through PoolAccess, so the host decides where reads come from and where writes may go.
#include <cstdint>
#include <deque>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace videlicet::viz::archive {

enum class Kind { Scene, Geom, Font, Image, Material, Resources };

struct Entry {
    std::string location;               // "SCENE*folder/name", "IMAGE*x", or a plain file name (resources, image file references)
    std::vector<std::string> children;  // ARCHIVE_ENTRY::child: the objects this one refers to (Add_child_element)
};

struct Lists {
    // deques: an entry keeps its address while Add_referenced_objects adds to the same list
    std::deque<Entry> scene, geom, image, font, material, resources;  // ARCHIVE::scene .. resources
    std::deque<Entry>& of(Kind kind);
    const std::deque<Entry>& of(Kind kind) const;
    bool empty() const;
};

// What the archive needs of one database pool (Pool::Is_in_database, Convert_location_to_filename / _iconname / _assetname).
struct PoolAccess {
    // the file of <group><extension> that exists (".peak", ".icon", ".asset"), or nullopt
    std::function<std::optional<std::filesystem::path>(const std::string& group, const char* extension)> existing;
    // where an imported file goes; nullopt (with the reason in `error`) when the host cannot take it
    std::function<std::optional<std::filesystem::path>(const std::string& group, const char* extension, std::string& error)> target;
};

struct Context {
    PoolAccess scene, geom, font, image, material;
    std::string data_root = "./data";  // CONFIGURATION_DATA::data_root_directory: "$DATA_ROOT" in a resource name stands for it
    // a resource (a file named by a scene: images, audio, ...) as a path to read, and as a path to write; nullopt = not allowed here
    std::function<std::optional<std::filesystem::path>(const std::string& path)> resource_read;
    std::function<std::optional<std::filesystem::path>(const std::string& path, std::string& error)> resource_write;
    unsigned compression = 1;  // CONFIGURATION_DATA::archive_compress: the Archives level of VIZ.cfg
    PoolAccess& pool(Kind kind);
    const PoolAccess& pool(Kind kind) const;
};

// ARCHIVE::Get_pool_of_location / Get_group_of_location: the text before / after the first '*'
std::string pool_of_location(const std::string& location);
std::string group_of_location(const std::string& location);
// the pool a location names: SCENE, GEOM, IMAGE, FONT, MATERIAL; "" (no '*') is a resource / file name
std::optional<Kind> kind_of_pool(const std::string& pool);

// `ARCHIVE*<pool> ADD <locations>` / SIMPLE_ADD: appends what is in the database (Pool::Is_in_database; every file counts for RESOURCES); ADD also adds what a scene or a geometry refers to.
void add(Lists& lists, const Context& context, Kind kind, const std::vector<std::string>& locations, bool with_referenced);
void remove(Lists& lists, Kind kind, const std::vector<std::string>& locations);
// `GET`: the entries with a name, each followed by a blank
std::string get(const Lists& lists, Kind kind);

// ARCHIVE::Add_referenced_objects: a flat scan of the object's token stream for the tokens that hold a reference (0x309 geometry, 0x218 / 0x228 / 0x259 font, 0x258 / 0xA05 / 0xA0C /
// 0x2330 image, 0xF10 resource file)
void add_referenced(Lists& lists, const Context& context, const std::string& location, const std::string& parent_location);

struct StoreResult {
    std::vector<std::uint8_t> file;  // the Peak_Archive file (header and compressed blocks)
    std::vector<std::string> messages;  // message_cb: "Adding Scene <group> to Archive"
    std::string error;                  // set: nothing was produced
};
// the part of `ARCHIVE STORE` after the file name is known: header information, then every list with its files (Save_header, Save_list)
StoreResult store(const Lists& lists, const Context& context);

struct ImportResult {
    int code = 0;            // Import_object's result: 0, 39321 (a file exists and force is off), -1 (cannot open), or an errno of a file that could not be written
    int error_count = 0;     // *_piErrorCounter (the engine also counts every icon and asset it imports)
    std::vector<std::string> remaining;  // the import list after the run: the objects not imported (for 39321 the objects that exist)
    std::vector<std::string> gui;        // "ICON_CHANGED <location>", "<POOL> GROUPS_CHANGED"
    std::vector<std::string> errors;     // "ERROR in Archive.cc: could not create file <%s> (error %d)"
};
// ARCHIVE::Import_object: `objects` are the locations to import (the import list). A file that exists is left alone unless `force`.
ImportResult import_objects(const std::filesystem::path& archive, const Context& context, std::vector<std::string> objects, bool force);
// ARCHIVE::is_importable: "ARCHIVE { { <location> { <children> } } ... } " for a Peak_Archive file, "" otherwise
std::string is_importable(const std::filesystem::path& archive);
// ARCHIVE::getArchiveContents: the locations (depth 2 of is_importable's text), each followed by a blank; empty when the file is not an archive
std::string contents(const std::filesystem::path& archive);

}  // namespace videlicet::viz::archive
