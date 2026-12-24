#include "videlicet/pool_store.hpp"

#include "videlicet/pool_browse.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <system_error>

namespace videlicet::viz {
namespace fs = std::filesystem;
namespace {

std::string lower(std::string text) {
    for (auto& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return text;
}

bool reserved_device_name(const std::string& part) {
    // Windows device names (with or without an extension) are not folders; a host access control, not a claim about Viz
    auto stem = lower(part.substr(0, part.find('.')));
    while (!stem.empty() && stem.back() == ' ') stem.pop_back();
    if (stem == "con" || stem == "prn" || stem == "aux" || stem == "nul") return true;
    if (stem.size() == 4 && (stem.compare(0, 3, "com") == 0 || stem.compare(0, 3, "lpt") == 0) && stem[3] >= '0' && stem[3] <= '9') return true;
    return false;
}

std::vector<std::string> split_location(const std::string& location) {
    std::vector<std::string> parts;
    std::size_t start = 0;
    while (true) {
        const auto slash = location.find('/', start);
        parts.push_back(location.substr(start, slash == std::string::npos ? std::string::npos : slash - start));
        if (slash == std::string::npos) break;
        start = slash + 1;
    }
    return parts;
}

std::string last_part(const std::string& location) {
    const auto slash = location.rfind('/');
    return slash == std::string::npos ? location : location.substr(slash + 1);
}

std::string parent_of(const std::string& location) {
    const auto slash = location.rfind('/');
    return slash == std::string::npos ? std::string() : location.substr(0, slash);
}

std::string join(const std::string& folder, const std::string& name) { return folder.empty() ? name : folder + "/" + name; }

bool is_dir(const fs::path& p) {
    std::error_code error;
    return fs::is_directory(p, error);
}
bool is_file(const fs::path& p) {
    std::error_code error;
    return fs::is_regular_file(p, error);
}

// the three key words of a .asset file: fscanf("%s") x 3, an empty token where the file ends
std::vector<std::string> three_tokens(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    std::vector<std::string> out(3);
    for (auto& token : out) {
        if (!(in >> token)) token.clear();
    }
    return out;
}

}  // namespace

bool path_inside(const fs::path& child, const fs::path& parent) {
    if (child.empty() || parent.empty()) return false;
    std::error_code error;
    const auto c = fs::weakly_canonical(child, error);
    const auto p = fs::weakly_canonical(parent, error);
    auto ci = c.begin();
    for (auto pi = p.begin(); pi != p.end(); ++pi, ++ci) {
        if (ci == c.end() || lower(ci->string()) != lower(pi->string())) return false;
    }
    return true;
}

// ---- AssetDb -----------------------------------------------------------------------------------------------------------------------------------------

int AssetDb::find_key(const std::string& key) const {
    for (std::size_t i = 0; i < keys_.size(); ++i)
        if (lower(keys_[i].key) == lower(key)) return static_cast<int>(i);  // Key::Is_Key 006E9A30: _stricmp
    return -1;
}

void AssetDb::add_object_to_key(const std::string& key, const std::string& object) {
    const int at = find_key(key);
    if (at < 0) {
        keys_.push_back({key, {object}, 0});
        return;
    }
    auto& objects = keys_[static_cast<std::size_t>(at)].objects;
    if (std::find(objects.begin(), objects.end(), object) == objects.end()) objects.push_back(object);
}

void AssetDb::delete_object(const std::string& object) {
    for (std::size_t i = 0; i < keys_.size(); ++i) {
        auto& objects = keys_[i].objects;
        const auto found = std::find(objects.begin(), objects.end(), object);
        if (found != objects.end()) {  // Key::Delete_Object 006E9DB0: the last object takes the place of the deleted one
            *found = objects.back();
            objects.pop_back();
        }
        if (objects.empty()) {  // the key is replaced by the last key and the index is not visited again
            keys_[i] = keys_.back();
            keys_.pop_back();
        }
    }
    return_key_ = -1;
}

void AssetDb::rename_object(const std::string& from, const std::string& to) {
    for (auto& key : keys_) {
        const auto found = std::find(key.objects.begin(), key.objects.end(), from);  // Key::Rename_Object 006E9CB0: the first match
        if (found != key.objects.end()) *found = to;
    }
}

bool AssetDb::object_has_key(const std::string& key, const std::string& object) const {
    const int at = find_key(key);
    if (at < 0) return false;
    const auto& objects = keys_[static_cast<std::size_t>(at)].objects;
    return std::find(objects.begin(), objects.end(), object) != objects.end();
}

std::string AssetDb::first_object(const std::string& key) {
    return_key_ = find_key(key);
    if (return_key_ < 0) return {};
    auto& k = keys_[static_cast<std::size_t>(return_key_)];
    if (k.objects.empty()) return {};
    k.returned = 1;
    return k.objects[0];
}

std::string AssetDb::next_object() {
    if (return_key_ < 0) return {};
    auto& k = keys_[static_cast<std::size_t>(return_key_)];
    if (k.objects.empty() || k.returned == k.objects.size()) return {};
    return k.objects[k.returned++];
}

std::string AssetDb::serialize() const {
    std::string text = std::to_string(keys_.size()) + "\n";
    for (const auto& k : keys_) {
        text += k.key + "\n" + std::to_string(k.objects.size()) + "\n";
        for (const auto& o : k.objects) text += o + "\n";
    }
    return text;
}

AssetDb AssetDb::parse(const std::string& text) {
    AssetDb db;
    std::istringstream in(text);
    long count = 0;
    if (!(in >> count)) return db;
    for (long i = 0; i < count; ++i) {
        Key k;
        long objects = 0;
        if (!(in >> k.key >> objects)) break;
        for (long j = 0; j < objects; ++j) {
            std::string o;
            if (!(in >> o)) break;
            k.objects.push_back(o);
        }
        db.keys_.push_back(std::move(k));
    }
    return db;
}

// ---- PoolStore ---------------------------------------------------------------------------------------------------------------------------------------

PoolStore::PoolStore(std::string pool, fs::path database, fs::path overlay, std::vector<fs::path> forbidden)
    : pool_(std::move(pool)), database_(std::move(database)), overlay_(std::move(overlay)), forbidden_(std::move(forbidden)) {}

bool PoolStore::valid_location(const std::string& location) {
    if (location.empty()) return false;
    for (const auto& part : split_location(location)) {
        if (part.empty() || part == "." || part == ".." || !valid_pool_folder_name(part) || part.find(':') != std::string::npos) return false;
        if (part.back() == '.' || part.back() == ' ' || reserved_device_name(part)) return false;
    }
    return true;
}

fs::path PoolStore::folder_path(const fs::path& root, const std::string& location) const { return location.empty() ? root : root / location; }

std::optional<fs::path> PoolStore::object_file(const std::string& location) const {
    if (!valid_location(location)) return std::nullopt;
    for (const auto* root : {&overlay_, &database_}) {
        if (root->empty()) continue;
        const auto file = *root / (location + ".peak");
        if (is_file(file)) return file;
    }
    return std::nullopt;
}

std::optional<fs::path> PoolStore::sidecar_file(const std::string& location, const char* extension) const {
    if (!valid_location(location)) return std::nullopt;
    for (const auto* root : {&overlay_, &database_}) {
        if (root->empty()) continue;
        const auto file = *root / (location + extension);
        if (is_file(file)) return file;
    }
    return std::nullopt;
}

bool PoolStore::object_exists(const std::string& location) const { return object_file(location).has_value(); }

bool PoolStore::folder_exists(const std::string& location) const {
    if (!location.empty() && !valid_location(location)) return false;
    for (const auto* root : {&overlay_, &database_}) {
        if (root->empty()) continue;
        std::error_code error;
        if (fs::exists(folder_path(*root, location), error)) return true;
    }
    return false;
}

bool PoolStore::object_in_pool(const std::string& location) const { return valid_location(location) && is_file(database_ / (location + ".peak")); }
bool PoolStore::folder_in_pool(const std::string& location) const {
    return (location.empty() || valid_location(location)) && is_dir(folder_path(database_, location));
}

std::optional<std::string> PoolStore::write_refusal(const std::string& what) const {
    if (overlay_.empty()) return "Videlicet: " + what + " is refused: no writable save root (the pools of a unit are read only)";
    for (const auto& f : forbidden_)
        if (path_inside(overlay_, f) || path_inside(f, overlay_))
            return "Videlicet: " + what + " is refused: the save root must be a directory of its own, outside and not containing a pool or the configuration directory";
    if (path_inside(overlay_, database_) || path_inside(database_, overlay_))
        return "Videlicet: " + what + " is refused: the save root must be a directory of its own, outside and not containing a pool or the configuration directory";
    return std::nullopt;
}

std::optional<fs::path> PoolStore::overlay_object_path(const std::string& location, const std::string& extension, std::string& error) {
    if (!valid_location(location)) {
        error = "Videlicet: <" + location + "> is not a database location of folders and a name";
        return std::nullopt;
    }
    if (const auto refusal = write_refusal("writing " + pool_ + " " + location)) {
        error = *refusal;
        return std::nullopt;
    }
    const auto folder = parent_of(location);
    if (!folder.empty() && !folder_exists(folder)) {
        error = "Videlicet: the folder <" + folder + "> of " + pool_ + " does not exist";
        return std::nullopt;
    }
    std::error_code ec;
    fs::create_directories(folder_path(overlay_, folder), ec);
    if (ec) {
        error = "Videlicet: could not create the folder <" + folder + "> in the save root: " + ec.message();
        return std::nullopt;
    }
    return overlay_ / (location + extension);
}

namespace {
PoolReply failure(std::string text) {
    PoolReply r;
    r.failed = true;
    r.error = std::move(text);
    return r;
}
PoolReply answered(std::string text) {
    PoolReply r;
    r.answer = std::move(text);
    return r;
}

// Copies every file below the `sources` (in order: a later source wins) into `destination`, creating the directories. Returns the number of failures.
int merge_trees(const std::vector<fs::path>& sources, const fs::path& destination) {
    int failures = 0;
    std::error_code ec;
    fs::create_directories(destination, ec);
    if (ec) return 1;
    for (const auto& source : sources) {
        if (!is_dir(source)) continue;
        for (fs::recursive_directory_iterator it(source, ec), end; !ec && it != end; it.increment(ec)) {
            const auto relative = fs::relative(it->path(), source, ec);
            if (ec) {++failures;ec.clear();continue;}
            const auto target = destination / relative;
            std::error_code step;
            if (it->is_directory(step)) {
                fs::create_directories(target, step);
                if (step) ++failures;
            } else {
                fs::create_directories(target.parent_path(), step);
                fs::copy_file(it->path(), target, fs::copy_options::overwrite_existing, step);
                if (step) ++failures;
            }
        }
        if (ec) ++failures;
        ec.clear();
    }
    return failures;
}
}  // namespace

PoolReply PoolStore::add_group(const std::string& location, const std::string& name) {
    if (name.empty()) return failure("need argument");
    if (const auto refusal = write_refusal("adding a folder")) return failure(*refusal);
    if (name.find('/') != std::string::npos || !valid_location(name)) return failure("Videlicet: adding a folder is refused: <" + name + "> is not a folder name");
    if (!location.empty() && !valid_location(location)) return failure("Videlicet: adding a folder is refused: <" + location + "> is not a database location");
    // _mkdir 0060D8C0 is not recursive: the parent must exist; an existing folder (or file) of that name makes it fail
    if (!(location.empty() || folder_exists(location)) || folder_exists(join(location, name)) || object_exists(join(location, name)))
        return failure("could not add group");
    std::error_code ec;
    fs::create_directories(folder_path(overlay_, location), ec);  // the parent that exists only in the pool is mirrored in the save root
    fs::create_directory(overlay_ / join(location, name), ec);
    if (ec) return failure("could not add group");
    auto r = answered("0");
    r.gui.push_back(pool_ + " GROUPS_CHANGED");
    return r;
}

PoolReply PoolStore::copy_group(const std::string& location, const std::string& target) {
    if (const auto refusal = write_refusal("copying a folder")) return failure(*refusal);
    if (!valid_location(location) || !(target.empty() || valid_location(target))) return failure("Videlicet: copying a folder is refused: not a database location");
    if (!folder_exists(location)) return failure("could not copy");
    // __copy_rename 006E3580 creates <target>/<folder name> with a non recursive mkdir: the target folder must exist (the engine reports success when it does not; here an error)
    if (!(target.empty() || folder_exists(target))) return failure("could not copy");
    if (target == location || target.rfind(location + "/", 0) == 0) return failure("could not copy");
    const auto name = last_part(location);
    const auto destination = join(target, name);
    if (object_exists(destination)) return failure("could not copy");
    const int failures = merge_trees({folder_path(database_, location), folder_path(overlay_, location)}, folder_path(overlay_, destination));
    if (failures != 0) return failure("could not copy");
    PoolReply r;
    r.gui.push_back(pool_ + " GROUPS_CHANGED");
    return r;
}

PoolReply PoolStore::move_group(const std::string& location, const std::string& target) {
    if (const auto refusal = write_refusal("moving a folder")) return failure(*refusal);
    if (!valid_location(location) || !(target.empty() || valid_location(target))) return failure("Videlicet: moving a folder is refused: not a database location");
    if (!folder_exists(location)) return failure("could not move");
    if (folder_in_pool(location)) return failure("Videlicet: moving the folder " + location + " is refused: it is a folder of the read only pool");
    if (!(target.empty() || folder_exists(target))) {
        // _frename 006E3990 -> __copy_rename 006E3580 creates <target>/<name> with a non recursive mkdir, fails, and Move_group then copies and REMOVES the source (traced, not reproduced:
        // renaming a folder to a name that does not exist would lose it). Refused here.
        return failure("Videlicet: moving the folder " + location + " onto <" + target + "> is refused: the target folder does not exist (the engine's _frename would lose the source, docs/ARTIST_DATABASES.md)");
    }
    if (target == location || target.rfind(location + "/", 0) == 0) return failure("could not move");
    const auto destination = join(target, last_part(location));
    if (destination == location) {
        PoolReply r;
        r.gui.push_back(pool_ + " GROUPS_CHANGED");
        return r;
    }
    if (object_exists(destination)) return failure("could not move");
    if (merge_trees({folder_path(overlay_, location)}, folder_path(overlay_, destination)) != 0) return failure("could not copy");
    std::error_code ec;
    fs::remove_all(folder_path(overlay_, location), ec);
    if (ec) return failure("could not remove original files");
    PoolReply r;
    r.gui.push_back(pool_ + " GROUPS_CHANGED");
    return r;
}

bool PoolStore::runtime_location(const std::string& location) {
    if (!valid_location(location)) return false;
    const auto slash = location.rfind('/');
    if (slash == std::string::npos) return false;
    const std::string folders = "/" + location.substr(0, slash) + "/";
    return folders.find("/_runtime/") != std::string::npos;
}

PoolReply PoolStore::remove_runtime_object(const std::string& location) {
    if (location.empty()) return failure("need location");
    if (!runtime_location(location)) return failure("Videlicet: deleting " + location + " is refused: only the RenderController's _runtime scenes are deleted from the pool");
    const auto peak = database_ / (location + ".peak");
    // Pool::Delete 0060F530: an object that does not exist is not a folder either.
    if (!is_file(peak)) return failure("Can not delete. File <" + (database_ / location).string() + "> does not exits.");
    std::error_code ec;
    fs::remove(peak, ec);
    if (ec) return failure("could not delete <" + peak.string() + ">");
    fs::remove(database_ / (location + ".asset"), ec);
    fs::remove(database_ / (location + ".icon"), ec);
    assets().delete_object(location);
    return answered("0");
}

PoolReply PoolStore::remove(const std::string& location, bool force) {
    if (location.empty()) return failure("need location");
    if (!valid_location(location)) return failure("Videlicet: deleting is refused: <" + location + "> is not a database location of folders and a name");
    if (const auto refusal = write_refusal("deleting " + pool_ + " " + location)) return failure(*refusal);
    std::error_code ec;
    const auto mine = overlay_ / (location + ".peak");
    if (object_exists(location)) {
        if (!is_file(mine)) return failure("Videlicet: deleting " + location + " is refused: it is a file of the read only pool");
        fs::remove(mine, ec);
        fs::remove(overlay_ / (location + ".asset"), ec);
        fs::remove(overlay_ / (location + ".icon"), ec);
        assets().delete_object(location);  // Asset::Delete_Object only (the file `assets` is not rewritten by DELETE)
        return answered("0");
    }
    const bool in_pool = folder_in_pool(location);
    if (!in_pool && !is_dir(overlay_ / location)) return failure("Can not delete. File <" + (database_ / location).string() + "> does not exits.");
    if (in_pool) return failure("Videlicet: deleting the folder " + location + " is refused: it is a folder of the read only pool");
    if (force) {
        fs::remove_all(overlay_ / location, ec);
        if (ec) return failure("could not delete Folder <" + (database_ / location).string() + ">");
    } else {
        // _rmdir: a folder that is not empty is not removed
        if (!fs::remove(overlay_ / location, ec) || ec) return answered("NOT_EMPTY");
    }
    PoolReply r;
    r.gui.push_back(pool_ + " GROUPS_CHANGED");
    return r;
}

PoolReply PoolStore::move_object(const std::string& location, const std::string& target) {
    if (location.empty()) return failure("need location");
    if (target.empty()) return failure("need argument");
    if (!valid_location(location) || !valid_location(target)) return failure("Videlicet: moving is refused: not a database location of folders and a name");
    if (const auto refusal = write_refusal("moving " + pool_ + " " + location)) return failure(*refusal);
    const auto mine = overlay_ / (location + ".peak");
    if (!is_file(mine)) {
        if (object_in_pool(location)) return failure("Videlicet: moving " + location + " is refused: it is a file of the read only pool");
        return failure("could not move");
    }
    std::string error;
    const auto new_peak = overlay_object_path(target, ".peak", error);
    if (!new_peak) return failure(error);  // the folder of the target must exist (_rename does not create it)
    std::error_code ec;
    const bool same = lower(location) == lower(target);
    for (const char* extension : {".peak", ".icon", ".asset"}) {
        const auto from = overlay_ / (location + extension);
        const auto to = overlay_ / (target + extension);
        if (!is_file(from)) {
            if (std::string(extension) == ".peak") return failure("could not move");
            continue;  // _rename of a missing sidecar fails and is ignored
        }
        if (!same && is_file(to)) fs::remove(to, ec);  // the existing target is replaced
        fs::rename(from, to, ec);
        if (ec && std::string(extension) == ".peak") return failure("could not move");
    }
    assets().rename_object(location, target);  // Asset::Rename_Object: memory only
    auto r = answered("0");
    r.gui.push_back("ICON_CHANGED " + pool_ + "*" + target);
    return r;
}

PoolReply PoolStore::copy_object(const std::string& location, const std::string& target) {
    if (location.empty()) return failure("need location");
    if (target.empty()) return failure("need destination location a argument");
    if (!valid_location(location) || !valid_location(target)) return failure("Videlicet: copying is refused: not a database location of folders and a name");
    if (const auto refusal = write_refusal("copying " + pool_ + " " + location)) return failure(*refusal);
    if (location == target) return failure("Can't copy when destination file is the same as source file ");
    const auto source = object_file(location);
    if (!source) return failure("could not copy");
    std::string error;
    const auto new_peak = overlay_object_path(target, ".peak", error);
    if (!new_peak) return failure(error);
    std::error_code ec;
    fs::copy_file(*source, *new_peak, fs::copy_options::overwrite_existing, ec);
    if (ec) return failure("could not copy");
    if (const auto icon = sidecar_file(location, ".icon")) fs::copy_file(*icon, overlay_ / (target + ".icon"), fs::copy_options::overwrite_existing, ec);  // failure ignored
    if (const auto asset = sidecar_file(location, ".asset")) {
        ec.clear();
        const auto new_asset = overlay_ / (target + ".asset");
        fs::copy_file(*asset, new_asset, fs::copy_options::overwrite_existing, ec);
        if (!ec) {
            // the keys of the copy are read back from its .asset file: three words, an empty word for a missing one; every non empty word (also "{}") becomes a key
            const auto keys = three_tokens(new_asset);
            assets().delete_object(target);
            for (const auto& key : keys)
                if (!key.empty()) assets().add_object_to_key(key, target);
            save_assets();
        }
    }
    auto r = answered("0");
    r.gui.push_back("ICON_CHANGED " + pool_ + "*" + target);
    return r;
}

AssetDb& PoolStore::assets() {
    if (!assets_) {
        assets_ = AssetDb();
        for (const auto* root : {&overlay_, &database_}) {  // Pool::Load_Asset 0060B8D0: <directory>/assets; the overlay's file is the newer one
            if (root->empty() || !is_file(*root / "assets")) continue;
            std::ifstream in(*root / "assets", std::ios::binary);
            std::stringstream buffer;
            buffer << in.rdbuf();
            assets_ = AssetDb::parse(buffer.str());
            break;
        }
    }
    return *assets_;
}

void PoolStore::save_assets() {
    if (overlay_.empty() || write_refusal("writing the key database")) return;
    std::error_code ec;
    fs::create_directories(overlay_, ec);
    std::ofstream out(overlay_ / "assets", std::ios::binary | std::ios::trunc);
    out << assets().serialize();
}

PoolReply PoolStore::key_set(const std::string& location, const std::vector<std::string>& keys) {
    if (keys.empty()) return failure("need argument");
    if (!valid_location(location)) return failure("Videlicet: KEY_SET is refused: <" + location + "> is not a database location of folders and a name");
    if (const auto refusal = write_refusal("setting the keys of " + pool_ + " " + location)) return failure(*refusal);
    assets().delete_object(location);
    std::string error;
    const auto file = overlay_object_path(location, ".asset", error);
    if (!file) return PoolReply();  // fopen failed: the engine returns without an answer
    std::ofstream out(*file, std::ios::binary | std::ios::trunc);
    if (!out) return PoolReply();
    for (const auto& key : keys) {
        if (key != "{}") assets().add_object_to_key(key, location);
        out << key << "\n";
    }
    out.close();
    save_assets();
    return PoolReply();
}

PoolReply PoolStore::key_get(const std::string& location) {
    const auto file = sidecar_file(location, ".asset");
    if (!file) return PoolReply();  // fopen failed: no answer
    std::string text;
    for (const auto& token : three_tokens(*file)) text += (token.empty() ? std::string("{}") : token) + " ";
    return answered(text);
}

PoolReply PoolStore::search(const std::vector<std::string>& keys, bool detail) {
    if (keys.empty()) return failure("need one argument minimum");
    auto& db = assets();
    std::vector<std::string> found;
    for (auto object = db.first_object(keys[0]); !object.empty(); object = db.next_object()) {
        bool all = true;
        for (std::size_t i = 1; i < keys.size(); ++i)
            if (!db.object_has_key(keys[i], object)) all = false;
        if (all) found.push_back(object);
    }
    std::sort(found.begin(), found.end(), [](const std::string& a, const std::string& b) { return a < b; });  // otc_string_sort_function (byte order assumed)
    std::string text;
    for (const auto& object : found) {
        if (!detail) {
            text += pool_ + "*" + object + " ";
            continue;
        }
        std::vector<std::string> tokens(3);
        if (const auto asset = sidecar_file(object, ".asset")) tokens = three_tokens(*asset);
        text += "{" + pool_ + "*" + object + " ";
        for (const auto& token : tokens) text += token.empty() ? std::string("{} ") : token + " ";
        const auto file = object_file(object);
        text += file ? pool_file_date(*file) : std::string("NO_DATE ");
        text += "} ";
    }
    return answered(text);
}

}  // namespace videlicet::viz

namespace videlicet::viz {
// MatchString 005CB820: `*` any run, `?` any character, `[abc]` / `[a-z]` a set (the range may be written in either order), `\` quotes the next character; case sensitive
bool match_string(const char* string, const char* pattern) {
    const char* v2 = pattern;
    char v3 = *pattern;
    if (v3 == 0) return *string == 0;
    while (true) {
        const char v5 = *string;
        if (v5 == 0) break;
        if (v3 == '*') goto star;
        if (v3 != '?') {
            if (v3 == '[') {
                while (true) {
                    const char v6 = *++v2;
                    if (v6 == ']' || v6 == 0) return false;
                    bool match = v6 == v5;
                    if (!match && v2[1] == '-') {
                        const char v7 = v2[2];
                        if (v7 == 0) return false;
                        if (v6 > v5) match = v7 <= v5;
                        else match = v7 >= v5;
                        if (!match) v2 += 2;
                    }
                    if (match) {
                        char v8 = *v2;
                        if (v8 != ']') {
                            bool closed = false;
                            while (v8 != 0) {
                                v8 = *++v2;
                                if (v8 == ']') {closed = true;break;}
                            }
                            if (!closed) --v2;
                        }
                        goto ok;
                    }
                }
            }
            if (v3 == '\\') {
                v3 = *++v2;
                if (v3 == 0) return false;
            }
            if (v3 != v5) return false;
        }
    ok:
        v3 = *++v2;
        ++string;
        if (v3 == 0) return *string == 0;
    }
    if (*v2 != '*') return false;
star: {
    const char* v10 = v2 + 1;
    if (*v10 != 0 && !match_string(string, v10)) {
        while (*string != 0) {
            if (match_string(++string, v10)) return true;
        }
        return false;
    }
    return true;
}
}
}  // namespace videlicet::viz
