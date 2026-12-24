#pragma once
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

// The file side of the five database pools (Scene, Object = GEOM, Material, Font, Image): Pool::_command 00613EE0 and the Pool methods it calls,
// reconstructed for a read only pool with a writable overlay (the save root). Platform free, no engine state; docs/ARTIST_DATABASES.md has the
// evidence table and the deviations. Nothing here writes below the pool or the configuration directory: every write goes to
// <save root>/<directory>, after the refusals of `write_refusal`.
namespace videlicet::viz {

// Asset / Key (viz.exe 006E85E0 .. 006EA060): the key database of a pool. A key is a word, an object a location; `assets` in the pool directory
// stores "<number of keys>\n" and per key "<key>\n<number of objects>\n<object>\n...".
class AssetDb {
public:
    // Asset::Add_Object_To_Key 006E9140
    void add_object_to_key(const std::string& key, const std::string& object);
    // Asset::Delete_Object 006E93A0 (a key without objects is replaced by the last key, the index is not visited again)
    void delete_object(const std::string& object);
    // Asset::Rename_Object 006E8F60
    void rename_object(const std::string& from, const std::string& to);
    // Asset::Object_Has_Key 006E8E50
    bool object_has_key(const std::string& key, const std::string& object) const;
    // Asset::Get_First_Object_From_Key 006E9480 / Get_Next_Object 006E85E0 (the objects of one key in stored order; empty when there are no more)
    std::string first_object(const std::string& key);
    std::string next_object();
    // Asset::Save_To_File 006E96F0 / Load_From_File 006E97E0
    std::string serialize() const;
    static AssetDb parse(const std::string& text);
    std::size_t key_count() const { return keys_.size(); }

private:
    struct Key {
        std::string key;
        std::vector<std::string> objects;
        std::size_t returned = 0;
    };
    std::vector<Key> keys_;
    int return_key_ = -1;
    int find_key(const std::string& key) const;
};

struct PoolReply {
    bool failed = false;
    std::optional<std::string> answer;       // answer_cb text (nullopt: the command answers nothing)
    std::string error;                       // error_cb text when failed
    std::vector<std::string> gui;            // command_cb lines for the GUI ("SCENE GROUPS_CHANGED", "ICON_CHANGED SCENE*x")
};

class PoolStore {
public:
    // `pool` is the location prefix ("SCENE"), `database` the read only pool directory (<viz>\data\scene), `overlay` the writable directory
    // laid over it (<save root>\scene; empty: nothing can be written). `forbidden` are directories no write may touch or contain (the pool
    // root and the configuration directory).
    PoolStore(std::string pool, std::filesystem::path database, std::filesystem::path overlay, std::vector<std::filesystem::path> forbidden = {});

    const std::string& pool() const { return pool_; }
    const std::filesystem::path& database() const { return database_; }
    const std::filesystem::path& overlay() const { return overlay_; }

    // ---- reads (overlay first) ------------------------------------------------------------
    // A location of folders and a name: no `..`, no drive, no `#n`, every part a valid folder name.
    static bool valid_location(const std::string& location);
    // The file of an object (<location>.peak) in the overlay or the pool; nullopt when neither exists.
    std::optional<std::filesystem::path> object_file(const std::string& location) const;
    std::optional<std::filesystem::path> sidecar_file(const std::string& location, const char* extension) const;  // ".icon", ".asset"
    bool object_exists(const std::string& location) const;                        // EXIST
    bool folder_exists(const std::string& location) const;                        // FOLDER_EXIST
    bool object_in_pool(const std::string& location) const;
    bool folder_in_pool(const std::string& location) const;

    // ---- writes (GUI origin only, into the overlay) -------------------------------------
    // Pool::Add_Group 0060D8C0
    PoolReply add_group(const std::string& location, const std::string& name);
    // Pool::Copy_group 0060EED0 (the folder goes INTO the target folder, as __copy_rename 006E3580 does)
    PoolReply copy_group(const std::string& location, const std::string& target);
    // Pool::Move_group 0060F1C0
    PoolReply move_group(const std::string& location, const std::string& target);
    // Pool::Delete 0060F530 (DELETE / FORCE_DELETE)
    PoolReply remove(const std::string& location, bool force);
    // Pool::Delete 0060F530 of an object of the pool itself (not the overlay): the files <location>.peak / .asset / .icon. Only for the scenes the
    // RenderController copies into a `_runtime` folder and deletes again (docs/STACK_COMMANDS.md); every other pool object stays read only.
    PoolReply remove_runtime_object(const std::string& location);
    // A location with a `_runtime` folder (not the object name): VizScene's runtime copies <folder>\_runtime\i2_<name>XXXXXX.
    static bool runtime_location(const std::string& location);
    // Pool::Move 0060DA90 / Pool::Copy 0060E610 (object files: .peak, .icon, .asset)
    PoolReply move_object(const std::string& location, const std::string& target);
    PoolReply copy_object(const std::string& location, const std::string& target);
    // Pool::Asset_Set 0060F980 / Asset_Get 0060FC70 / Asset_Search 00610AD0
    PoolReply key_set(const std::string& location, const std::vector<std::string>& keys);
    PoolReply key_get(const std::string& location);
    PoolReply search(const std::vector<std::string>& keys, bool detail);

    // Creates the directory of an object location below the overlay (create_directory 005CB720: recursive) when the folder exists in the pool or the overlay.
    // Returns the overlay file path of <location><extension>, or nullopt with `error` set when the save root cannot take it.
    std::optional<std::filesystem::path> overlay_object_path(const std::string& location, const std::string& extension, std::string& error);
    // The refusal a write meets: no save root, a save root inside / containing the pool or the configuration directory.
    std::optional<std::string> write_refusal(const std::string& what) const;

    AssetDb& assets();

private:
    std::string pool_;
    std::filesystem::path database_, overlay_;
    std::vector<std::filesystem::path> forbidden_;
    std::optional<AssetDb> assets_;
    std::filesystem::path folder_path(const std::filesystem::path& root, const std::string& location) const;
    void save_assets();
    std::optional<std::string> read_three_keys(const std::string& location, std::string out[3]) const;
};

// MatchString 005CB820 (the container name patterns of the tree search): `*`, `?`, `[a-z]`, `\\` escape; case sensitive
bool match_string(const char* string, const char* pattern);

// path is the same as or below parent (case-insensitive, weakly canonical)
bool path_inside(const std::filesystem::path& child, const std::filesystem::path& parent);

}  // namespace videlicet::viz
