#include "videlicet/archive.hpp"

#include "videlicet/peak.hpp"
#include "videlicet/peak_writer.hpp"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <iterator>
#include <sstream>

namespace videlicet::viz::archive {
namespace {

constexpr std::uint8_t ESCAPE = 0xFE;  // ESCAPE_CHAR of evFile

// tokens of the archive grammar (ARCHIVE::command 00539170, Save_list 005371B0)
constexpr std::uint16_t T_SCENE_LIST = 0xF00, T_GEOM_LIST = 0xF01, T_FONT_LIST = 0xF02, T_IMAGE_LIST = 0xF03, T_ENTRY = 0xF04, T_LOCATION = 0xF05, T_ICON = 0xF06, T_FILE = 0xF07,
    T_ASSET = 0xF08, T_CHILDREN = 0xF09, T_CHILD = 0xF0A, T_BLOB = 0xF0B, T_HEADER = 0xF0C, T_MATERIAL_LIST = 0xF0D, T_RESOURCES_LIST = 0xF11;

// ---- evFile output: write_token_begin / write_token_end 006BCED0 / 006BCF40, write 006BCE00 (FE is doubled), _write (raw) ----------------------------------------------
struct Out {
    std::vector<std::uint8_t> bytes;
    void token_begin(std::uint16_t token) {bytes.push_back(ESCAPE);bytes.push_back(static_cast<std::uint8_t>(token >> 8));bytes.push_back(static_cast<std::uint8_t>(token));}
    void token_end(std::uint16_t token) {token_begin(static_cast<std::uint16_t>(~token));}
    void escaped(const std::uint8_t* data, std::size_t size) {
        for (std::size_t i = 0; i < size; ++i) {
            bytes.push_back(data[i]);
            if (data[i] == ESCAPE) bytes.push_back(ESCAPE);
        }
    }
    void raw(const std::uint8_t* data, std::size_t size) {bytes.insert(bytes.end(), data, data + size);}
    void i32(std::int32_t value) {
        const std::uint8_t b[4] = {static_cast<std::uint8_t>(value), static_cast<std::uint8_t>(value >> 8), static_cast<std::uint8_t>(value >> 16), static_cast<std::uint8_t>(value >> 24)};
        escaped(b, 4);
    }
    // operator<<(evFile&, OTC_String&) 006BD4F0: the length, then the characters
    void string(const std::string& text) {
        i32(static_cast<std::int32_t>(text.size()));
        escaped(reinterpret_cast<const std::uint8_t*>(text.data()), text.size());
    }
    // evFile::export_file 006BD2C0: F0B, the raw flag, the size, the bytes (raw: not escaped), the end token. A file that cannot be read still writes an empty block.
    void blob(const std::optional<std::filesystem::path>& path, bool raw_flag) {
        std::vector<std::uint8_t> data;
        bool ok = false;
        if (path) {
            std::ifstream in(*path, std::ios::binary);
            if (in) {
                data.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
                ok = true;
            }
        }
        token_begin(T_BLOB);
        const std::uint8_t flag = raw_flag ? 1 : 0;
        escaped(&flag, 1);
        i32(ok ? static_cast<std::int32_t>(data.size()) : 0);
        if (ok) {
            if (raw_flag) raw(data.data(), data.size()); else escaped(data.data(), data.size());
        }
        token_end(T_BLOB);
    }
};

// ---- evFile input over a decoded payload: read_token 006BCA30, read 006BC960, operator>>(OTC_String&) 006BCFB0, import_file 006BCB70, skip_file 006BCCF0 --------------------------
struct In {
    const std::vector<std::uint8_t>& data;
    std::size_t pos = 0;
    bool failed = false;
    explicit In(const std::vector<std::uint8_t>& payload) : data(payload) {}
    bool eof() const { return pos >= data.size(); }
    // 0 at the end of the data
    std::uint16_t token() {
        while (pos < data.size()) {
            if (data[pos++] != ESCAPE) continue;
            if (pos >= data.size()) return 0;
            if (data[pos] == ESCAPE) {++pos;continue;}  // an escaped FE inside data
            if (pos + 1 >= data.size()) return 0;
            const std::uint16_t value = static_cast<std::uint16_t>((data[pos] << 8) | data[pos + 1]);
            pos += 2;
            return value;
        }
        return 0;
    }
    // evFile::read: n bytes of data, a doubled FE read as one
    std::vector<std::uint8_t> escaped(std::size_t n) {
        std::vector<std::uint8_t> out;
        out.reserve(n);
        while (out.size() < n) {
            if (pos >= data.size()) {failed = true;break;}
            const std::uint8_t b = data[pos++];
            out.push_back(b);
            if (b == ESCAPE) {
                if (pos >= data.size() || data[pos] != ESCAPE) {failed = true;break;}  // "unexpected token read"
                ++pos;
            }
        }
        return out;
    }
    std::vector<std::uint8_t> raw(std::size_t n) {
        if (n > data.size() - pos) {failed = true;n = data.size() - pos;}
        std::vector<std::uint8_t> out(data.begin() + static_cast<std::ptrdiff_t>(pos), data.begin() + static_cast<std::ptrdiff_t>(pos + n));
        pos += n;
        return out;
    }
    std::int32_t i32() {
        const auto b = escaped(4);
        if (b.size() < 4) return 0;
        return static_cast<std::int32_t>(b[0] | (b[1] << 8) | (b[2] << 16) | (static_cast<std::uint32_t>(b[3]) << 24));
    }
    std::string string() {
        const auto length = i32();
        if (length < 0 || static_cast<std::size_t>(length) > data.size() - std::min(pos, data.size())) {failed = true;return {};}
        const auto b = escaped(static_cast<std::size_t>(length));
        return std::string(b.begin(), b.end());
    }
    struct Blob {bool raw = false;std::vector<std::uint8_t> bytes;};
    // import_file / skip_file after the F07 / F06 / F08 token: the F0B token, the flag, the size, the bytes, the end token
    Blob blob() {
        Blob out;
        token();  // F0B
        const auto flag = escaped(1);
        out.raw = !flag.empty() && flag[0] != 0;
        const auto size = i32();
        if (size > 0) out.bytes = out.raw ? raw(static_cast<std::size_t>(size)) : escaped(static_cast<std::size_t>(size));
        token();  // the end token
        return out;
    }
};

std::string replace_all_slashes(std::string path) {  // replaceAllSlashes 005CAED0
    std::size_t from = (path.size() > 4 && path[0] == '\\' && path[1] == '\\') ? 3 : 0;
    for (auto i = from; i < path.size(); ++i) if (path[i] == '\\') path[i] = '/';
    return path;
}
std::string replace_all_spaces(std::string path) {  // replaceAllSpaces 005CAF80
    for (auto& c : path) if (c == ' ') c = '|';
    return path;
}
std::string clean_resources_file_path(std::string path) {  // cleanResourcesFilePath 005CAFE0
    while (!path.empty() && path.front() == '"') path.erase(0, 1);
    while (!path.empty() && path.back() == '"') path.pop_back();
    for (auto& c : path) if (c == '|') c = ' ';
    return path;
}
std::string convert_path_from_data_root(const std::string& path, std::string data_root) {  // global_convert_path_from_data_root 005CB290
    data_root = replace_all_slashes(data_root);
    if (path.find("$DATA_ROOT") != 0) return path;
    if (!data_root.empty() && (data_root.back() == '/' || data_root.back() == '\\')) data_root.pop_back();
    return data_root + path.substr(std::strlen("$DATA_ROOT"));
}
std::string trim_curly(std::string s) {  // cleanCurlyBrackets 005CAF50
    const auto ws = " \t\r\n";
    s.erase(0, std::min(s.find_first_not_of(ws), s.size()));
    s.erase(s.find_last_not_of(ws) == std::string::npos ? 0 : s.find_last_not_of(ws) + 1);
    while (!s.empty() && s.front() == '{') s.erase(0, 1);
    while (!s.empty() && s.back() == '}') s.pop_back();
    return s;
}

const char* pool_name_of(Kind kind) {
    switch (kind) {
        case Kind::Scene: return "SCENE";
        case Kind::Geom: return "GEOM";
        case Kind::Font: return "FONT";
        case Kind::Image: return "IMAGE";
        case Kind::Material: return "MATERIAL";
        default: return "";
    }
}

Entry& add_element(std::deque<Entry>& list, const std::string& location) {  // ARCHIVE::Add_element_to_list 005387A0
    for (auto& e : list) if (e.location == location) return e;
    list.push_back({location, {}});
    return list.back();
}
void add_child(Entry& parent, const std::string& child_location) {  // ARCHIVE_ENTRY::Add_child_element 00537830
    const auto child = replace_all_slashes(child_location);
    if (std::find(parent.children.begin(), parent.children.end(), child) == parent.children.end()) parent.children.push_back(child);
}

std::optional<std::vector<std::uint8_t>> load_payload(const std::filesystem::path& path, peak::Header* header = nullptr) {
    try {
        auto file = peak::load(path);
        if (header) *header = file.header;
        return std::move(file.payload);
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

void add_referenced_at(Lists& lists, const Context& context, const std::string& location, Entry& parent, int depth) {
    if (depth > 64) return;  // the engine has no guard; a geometry that refers to itself would run out of stack
    const auto pool = pool_of_location(location);
    const auto group = group_of_location(location);
    const auto kind = kind_of_pool(pool);
    if (!kind || *kind == Kind::Material) return;
    const auto path = context.pool(*kind).existing ? context.pool(*kind).existing(group, ".peak") : std::nullopt;
    if (!path) return;
    const auto payload = load_payload(*path);
    if (!payload) return;
    In in(*payload);
    const auto image = [&] {
        auto child = replace_all_slashes(in.string());
        const auto star = child.find('*');
        const bool built_in = star != std::string::npos && child.substr(0, star) == "BUILT_IN";
        if (!built_in && !child.empty()) {
            add_element(lists.image, child);
            add_child(parent, child);
        }
    };
    for (std::uint16_t t = in.token(); t != 0 && !in.failed; t = in.token()) {
        if (t == 0x309) {  // a geometry of the Object database
            const auto child = replace_all_slashes(in.string());
            if (!child.empty()) {
                const auto exists = context.geom.existing ? context.geom.existing(group_of_location(child), ".peak") : std::nullopt;
                if (exists) {
                    auto& entry = add_element(lists.geom, child);
                    add_child(parent, child);
                    add_referenced_at(lists, context, child, entry, depth + 1);
                }
            }
        } else if (t == 0x218 || t == 0x228 || t == 0x259) {  // fonts
            const auto child = replace_all_slashes(in.string());
            if (!child.empty()) {
                add_element(lists.font, child);
                add_child(parent, child);
            }
        } else if (t == 0x258 || t == 0xA05 || t == 0xA0C || t == 0x2330) {
            image();
        } else if (t == 0xF10) {  // a resource file
            const auto child = replace_all_spaces(replace_all_slashes(in.string()));
            if (!child.empty()) {
                add_element(lists.resources, child);
                add_child(parent, child);
            }
        }
    }
}

}  // namespace

std::deque<Entry>& Lists::of(Kind kind) {
    switch (kind) {
        case Kind::Scene: return scene;
        case Kind::Geom: return geom;
        case Kind::Font: return font;
        case Kind::Image: return image;
        case Kind::Material: return material;
        default: return resources;
    }
}
const std::deque<Entry>& Lists::of(Kind kind) const { return const_cast<Lists*>(this)->of(kind); }
bool Lists::empty() const { return scene.empty() && geom.empty() && image.empty() && font.empty() && material.empty() && resources.empty(); }

PoolAccess& Context::pool(Kind kind) {
    switch (kind) {
        case Kind::Scene: return scene;
        case Kind::Geom: return geom;
        case Kind::Font: return font;
        case Kind::Image: return image;
        default: return material;
    }
}
const PoolAccess& Context::pool(Kind kind) const { return const_cast<Context*>(this)->pool(kind); }

std::string pool_of_location(const std::string& location) {
    const auto star = location.find('*');
    return star == std::string::npos ? std::string() : location.substr(0, star);
}
std::string group_of_location(const std::string& location) {
    const auto star = location.find('*');
    return star == std::string::npos ? location : location.substr(star + 1);
}
std::optional<Kind> kind_of_pool(const std::string& pool) {
    if (pool == "SCENE") return Kind::Scene;
    if (pool == "GEOM") return Kind::Geom;
    if (pool == "IMAGE") return Kind::Image;
    if (pool == "FONT") return Kind::Font;
    if (pool == "MATERIAL") return Kind::Material;
    return std::nullopt;
}

void add(Lists& lists, const Context& context, Kind kind, const std::vector<std::string>& locations, bool with_referenced) {
    for (const auto& location : locations) {
        if (kind != Kind::Resources) {
            const auto& access = context.pool(kind);
            const auto file = access.existing ? access.existing(group_of_location(location), ".peak") : std::nullopt;
            if (!file) continue;  // Pool::Is_in_database
        }
        auto& entry = add_element(lists.of(kind), location);
        if (with_referenced && (kind == Kind::Scene || kind == Kind::Geom)) add_referenced_at(lists, context, location, entry, 0);
    }
}
void remove(Lists& lists, Kind kind, const std::vector<std::string>& locations) {
    auto& list = lists.of(kind);
    for (const auto& location : locations) {
        const auto found = std::find_if(list.begin(), list.end(), [&](const Entry& e) { return e.location == location; });
        if (found != list.end()) list.erase(found);
    }
}
std::string get(const Lists& lists, Kind kind) {
    std::string out;
    for (const auto& e : lists.of(kind)) if (!e.location.empty()) out += e.location + " ";
    return out;
}
void add_referenced(Lists& lists, const Context& context, const std::string& location, const std::string& parent_location) {
    for (Kind kind : {Kind::Scene, Kind::Geom, Kind::Image, Kind::Font, Kind::Material}) {
        for (auto& e : lists.of(kind)) if (e.location == parent_location) {add_referenced_at(lists, context, location, e, 0);return;}
    }
}

// ARCHIVE::command STORE: the header block, then the lists (Save_header 00537790, Save_list 005371B0)
StoreResult store(const Lists& lists, const Context& context) {
    StoreResult result;
    Out out;
    const auto save_header = [&](const std::deque<Entry>& list) {
        for (const auto& e : list) {
            out.token_begin(T_LOCATION);  // no end token: the engine writes none
            out.string(e.location);
            out.token_begin(T_CHILDREN);
            for (const auto& child : e.children) {
                out.token_begin(T_CHILD);
                out.string(child);
            }
            out.token_end(T_CHILDREN);
        }
    };
    out.token_begin(T_HEADER);
    out.token_begin(T_SCENE_LIST);    save_header(lists.scene);     out.token_end(T_SCENE_LIST);
    out.token_begin(T_GEOM_LIST);     save_header(lists.geom);      out.token_end(T_GEOM_LIST);
    out.token_begin(T_FONT_LIST);     save_header(lists.font);      out.token_end(T_FONT_LIST);
    out.token_begin(T_IMAGE_LIST);    save_header(lists.image);     out.token_end(T_IMAGE_LIST);
    out.token_begin(T_MATERIAL_LIST); save_header(lists.material);  out.token_end(T_MATERIAL_LIST);
    out.token_begin(T_RESOURCES_LIST); save_header(lists.resources); out.token_end(T_RESOURCES_LIST);
    out.token_end(T_HEADER);
    const auto save_list = [&](Kind kind, const char* label) {
        for (const auto& e : lists.of(kind)) {
            const auto group = group_of_location(e.location);
            if (group.empty()) continue;
            out.token_begin(T_ENTRY);
            result.messages.push_back(std::string("Adding ") + label + " " + group + " to Archive");
            out.token_begin(T_LOCATION);
            out.string(replace_all_slashes(e.location));
            const bool resource = kind == Kind::Resources || pool_of_location(e.location).empty();
            if (resource) {
                auto path = clean_resources_file_path(e.location);
                path = convert_path_from_data_root(path, context.data_root);
                out.token_begin(T_FILE);
                out.blob(context.resource_read ? context.resource_read(path) : std::nullopt, true);
                out.token_end(T_FILE);
            } else {
                const auto& access = context.pool(kind);
                out.token_begin(T_FILE);
                out.blob(access.existing ? access.existing(group, ".peak") : std::nullopt, true);
                out.token_end(T_FILE);
                out.token_begin(T_ICON);
                out.blob(access.existing ? access.existing(group, ".icon") : std::nullopt, false);
                out.token_end(T_ICON);
                if (const auto asset = access.existing ? access.existing(group, ".asset") : std::nullopt) {
                    out.token_begin(T_ASSET);
                    out.blob(asset, false);
                    out.token_end(T_ASSET);
                }
            }
            out.token_end(T_ENTRY);
        }
    };
    save_list(Kind::Scene, "Scene");
    save_list(Kind::Geom, "Object");
    save_list(Kind::Font, "Font");
    save_list(Kind::Image, "Image");
    save_list(Kind::Material, "Material");
    save_list(Kind::Resources, "Resources");
    // WriteHeader 006BB580: Peak_Archive is type id 1; the flags word is 1 | compression << 8 (ARCHIVE::command opens with PeakArchive and archive_compress)
    peak::Header header;
    header.type_id = 1;
    header.kind = "Peak_Archive";
    header.version = "0";
    header.block_size = 102400;
    header.flags = 1u | (std::min(context.compression, 9u) << 8);
    try {
        result.file = peak::encode_file(header, out.bytes);
    } catch (const std::exception& e) {
        result.error = e.what();
    }
    return result;
}

std::string is_importable(const std::filesystem::path& archive) {
    peak::Header header;
    const auto payload = load_payload(archive, &header);
    if (!payload || header.type_id != 1) return {};
    In in(*payload);
    std::string result = "ARCHIVE { ";
    std::string location;
    for (std::uint16_t t = in.token(); t != 0 && t != 0xF0F3 && !in.failed; t = in.token()) {
        if (t == T_LOCATION) {
            location = in.string();
            auto path = location;
            if (!path.empty()) result += "{ " + replace_all_slashes(path) + " ";
        } else if (t == T_CHILDREN && !location.empty()) {
            std::vector<std::string> children;  // ARCHIVE_ENTRY::Load_child 00537930
            for (std::uint16_t c = in.token(); c != 0xF0F6 && c != 0 && !in.failed; c = in.token()) {
                if (c == T_CHILD) children.push_back(replace_all_slashes(in.string()));
            }
            result += "{ ";
            for (const auto& c : children) result += c + " ";
            result += "} } ";
        }
    }
    return result + "} ";
}

std::string contents(const std::filesystem::path& archive) {
    const auto text = is_importable(archive);
    std::istringstream words(text);
    std::string word, out;
    int depth = 0;
    while (words >> word) {
        if (word == "{") ++depth;
        else if (word == "}") --depth;
        else if (depth == 2) out += word + " ";
    }
    return out;
}

ImportResult import_objects(const std::filesystem::path& archive, const Context& context, std::vector<std::string> objects, bool force) {
    ImportResult result;
    for (auto& o : objects) o = trim_curly(o);
    const auto payload = load_payload(archive);
    if (!payload) {result.code = -1;result.remaining = objects;return result;}
    In in(*payload);
    bool header_done = false, found = false;
    std::string location, pool_label;
    std::optional<Kind> kind;
    std::string group;
    int code = 0;
    const auto write_blob = [&](const In::Blob& blob, const std::optional<std::filesystem::path>& target) -> int {
        if (blob.bytes.empty()) return 0;   // import_file of a block of size 0 writes no file (it only reads the end token)
        if (!target) return 13;
        std::ofstream out(*target, std::ios::binary | std::ios::trunc);
        if (!out) return 13;
        out.write(reinterpret_cast<const char*>(blob.bytes.data()), static_cast<std::streamsize>(blob.bytes.size()));
        return out ? 0 : 28;
    };
    std::string resource_path;  // v43 of a resource entry
    for (std::uint16_t t = in.token(); t != 0 && !in.failed; t = in.token()) {
        if (!header_done) {
            if (t == 0xF0F3) header_done = true;
            continue;
        }
        if (t == T_LOCATION) {
            if (objects.empty()) break;
            location = replace_all_slashes(in.string());
            found = false;
            if (location.empty()) continue;
            if (std::find(objects.begin(), objects.end(), location) == objects.end()) continue;
            found = true;
            const auto pool = pool_of_location(location);
            kind = kind_of_pool(pool);
            if (pool.empty()) kind = Kind::Image;  // the engine takes the image pool for a resource
            if (!kind) found = false;
            group = group_of_location(location);
            pool_label = kind ? pool_name_of(*kind) : "";
            if (pool.empty()) resource_path = convert_path_from_data_root(clean_resources_file_path(location), context.data_root);
        } else if (t == T_ICON) {
            const auto blob = in.blob();
            if (!found || !kind || pool_of_location(location).empty()) continue;
            std::string error;
            const auto target = context.pool(*kind).target ? context.pool(*kind).target(group, ".icon", error) : std::nullopt;
            const int err = write_blob(blob, target);
            ++result.error_count;
            if (err != 0) code = err;
            result.gui.push_back("ICON_CHANGED " + location);
        } else if (t == T_FILE) {
            const auto blob = in.blob();
            if (!found || !kind) continue;
            const bool is_resource = pool_of_location(location).empty();
            bool exists;
            std::optional<std::filesystem::path> target;
            std::string error;
            if (is_resource) {
                exists = context.resource_read && context.resource_read(resource_path).has_value() && std::filesystem::exists(*context.resource_read(resource_path));
                target = context.resource_write ? context.resource_write(resource_path, error) : std::nullopt;
            } else {
                const auto& access = context.pool(*kind);
                exists = access.existing && access.existing(group, ".peak").has_value();
                target = access.target ? access.target(group, ".peak", error) : std::nullopt;
            }
            if (exists && !force) {
                code = 39321;
                found = false;
                continue;
            }
            const int err = write_blob(blob, target);
            if (err != 0) {
                result.errors.push_back("ERROR in Archive.cc: could not create file <" + (target ? target->string() : error) + "> (error " + std::to_string(err) + ")");
                ++result.error_count;
                code = err;
            } else {
                if (!exists) result.gui.push_back(pool_label + " GROUPS_CHANGED");
                const auto at = std::find(objects.begin(), objects.end(), location);
                if (at != objects.end()) objects.erase(at);
            }
        } else if (t == T_ASSET) {
            const auto blob = in.blob();
            if (!found || !kind || pool_of_location(location).empty()) continue;
            std::string error;
            const auto target = context.pool(*kind).target ? context.pool(*kind).target(group, ".asset", error) : std::nullopt;
            const int err = write_blob(blob, target);
            ++result.error_count;
            if (err != 0) code = err;
        }
    }
    result.code = code;
    result.remaining = objects;
    return result;
}

}  // namespace videlicet::viz::archive
