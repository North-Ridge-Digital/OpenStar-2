#include "videlicet/pool_browse.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <vector>

namespace videlicet::viz {
namespace fs = std::filesystem;
namespace {

struct Entry {
    std::string name;
    bool directory = false;
};

// scandir 's file list: every entry of the directory, "." and ".." excluded, in alphasort (byte) order or, with `unsorted`, in the order the file
// system lists (NTFS: case-insensitive name order). With several directories (the read only pool and its writable overlay) the lists are united: a name
// that is in both is one entry.
std::vector<Entry> list_directories(const std::vector<fs::path>& directories, bool unsorted) {
    std::vector<Entry> out;
    std::error_code error;
    for (const auto& directory : directories) {
        for (fs::directory_iterator it(directory, error), end; !error && it != end; it.increment(error)) {
            Entry e;
            e.name = it->path().filename().string();
            e.directory = it->is_directory(error);
            const auto same = std::find_if(out.begin(), out.end(), [&](const Entry& x) { return x.name == e.name; });
            if (same != out.end()) {
                same->directory = same->directory || e.directory;
                continue;
            }
            out.push_back(std::move(e));
        }
        error.clear();
    }
    if (unsorted) {
        std::sort(out.begin(), out.end(), [](const Entry& a, const Entry& b) {
            return std::lexicographical_compare(a.name.begin(), a.name.end(), b.name.begin(), b.name.end(),
                                                [](char x, char y) { return std::tolower(static_cast<unsigned char>(x)) < std::tolower(static_cast<unsigned char>(y)); });
        });
    } else {
        std::sort(out.begin(), out.end(), [](const Entry& a, const Entry& b) { return std::strcmp(a.name.c_str(), b.name.c_str()) < 0; });
    }
    return out;
}

// select_dir_0: not "." / "..", and no ".peak", ".icon" or ".asset" anywhere in the name.
bool select_dir_0(const std::string& name) {
    return name != "." && name != ".." && name.find(".peak") == std::string::npos && name.find(".icon") == std::string::npos &&
           name.find(".asset") == std::string::npos;
}

bool has_peak_extension(const std::string& name) {
    if (name.size() < 5) return false;
    std::string tail = name.substr(name.size() - 5);
    for (auto& c : tail) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return tail == ".peak";
}

std::vector<std::string> peak_files(const std::vector<fs::path>& directories) {
    std::vector<std::string> out;
    for (const auto& e : list_directories(directories, false))
        if (!e.directory && has_peak_extension(e.name)) out.push_back(e.name);
    return out;
}

// "%010ld " of the modification time (seconds, the low 32 bits as the engine's _finddata64i32_t), else "NO_DATE ".
std::string modified(const fs::path& file) {
    std::error_code error;
    const auto time = fs::last_write_time(file, error);
    if (error) return "NO_DATE ";
    const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::clock_cast<std::chrono::system_clock>(time).time_since_epoch()).count();
    if (seconds <= 0) return "NO_DATE ";
    char text[32];
    std::snprintf(text, sizeof text, "%010ld ", static_cast<long>(static_cast<std::int32_t>(seconds)));
    return text;
}

std::string with_slash(const std::string& location) { return location.empty() ? std::string() : location + "/"; }

}  // namespace

std::string pool_file_date(const fs::path& file) { return modified(file); }

long pool_file_seconds(const fs::path& file) {
    std::error_code error;
    const auto time = fs::last_write_time(file, error);
    if (error) return 0;
    const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::clock_cast<std::chrono::system_clock>(time).time_since_epoch()).count();
    return static_cast<long>(static_cast<std::int32_t>(seconds));
}

bool valid_pool_folder_name(const std::string& name) {
    return name.find_first_of("*()!#$%^\"'?/\\") == std::string::npos && name != ".svn";
}

std::vector<fs::path> PoolBrowser::directories(const std::string& location) const {
    std::vector<fs::path> out;
    if (!overlay_.empty()) out.push_back(location.empty() ? overlay_ : overlay_ / location);  // the overlay's file wins (it is the newer copy)
    out.push_back(location.empty() ? database_ : database_ / location);
    return out;
}

fs::path PoolBrowser::file_of(const std::string& location, const std::string& name) const {
    for (const auto& directory : directories(location)) {
        std::error_code error;
        if (fs::is_regular_file(directory / name, error)) return directory / name;
    }
    return (location.empty() ? database_ : database_ / location) / name;
}

std::string PoolBrowser::get(const std::string& location) const {
    const auto files = peak_files(directories(location));
    if (files.empty()) return " ";
    std::string out;
    for (const auto& name : files) out += pool_ + "*" + with_slash(location) + name.substr(0, name.size() - 5) + " ";
    return out;
}

std::string PoolBrowser::get_detail(const std::string& location) const {
    std::string folder = location;
    std::string prefix = pool_ + "*" + with_slash(location);
    auto files = peak_files(directories(location));
    if (files.empty()) {
        // no folder of that name with scenes: the location may name one scene (<location>.peak)
        const auto slash = location.rfind('/');
        const std::string file = (slash == std::string::npos ? location : location.substr(slash + 1)) + ".peak";
        folder = slash == std::string::npos ? std::string() : location.substr(0, slash);
        std::error_code error;
        if (location.empty() || !fs::is_regular_file(file_of(folder, file), error)) return " ";
        prefix = pool_ + "*" + with_slash(folder);
        files.push_back(file);
    }
    std::string out;
    for (const auto& name : files)
        out += "{" + prefix + name.substr(0, name.size() - 5) + " {} {} {} " + modified(file_of(folder, name)) + "} ";
    return out;
}

std::string PoolBrowser::get_groups(const std::string& location) const {
    const auto entries = list_directories(directories(location), false);
    std::vector<Entry> selected;
    for (const auto& e : entries)
        if (select_dir_0(e.name)) selected.push_back(e);
    if (selected.empty()) return " ";
    std::string out;
    for (const auto& e : selected)
        if (e.directory && valid_pool_folder_name(e.name)) out += pool_ + "*" + with_slash(location) + e.name + " ";
    return out;
}

std::string PoolBrowser::get_groups_detail(const std::string& location) const {
    std::vector<Entry> selected;
    for (const auto& e : list_directories(directories(location), false))
        if (select_dir_0(e.name)) selected.push_back(e);
    if (selected.empty()) return " ";
    std::string out;
    for (const auto& e : selected) {
        if (!e.directory || !valid_pool_folder_name(e.name)) continue;
        bool has_children = false;
        for (const auto& child : list_directories(directories(with_slash(location) + e.name), false))
            if (select_dir_0(child.name) && child.directory && valid_pool_folder_name(child.name)) {has_children = true;break;}
        out += "{ " + pool_ + "*" + with_slash(location) + e.name + "  " + (has_children ? "1" : "0") + " } ";
    }
    return out;
}

std::string PoolBrowser::folders_below(const std::string& location) const {
    std::string out;
    for (const auto& e : list_directories(directories(location), true)) {
        if (!select_dir_0(e.name) || !e.directory || !valid_pool_folder_name(e.name)) continue;
        const auto relative = with_slash(location) + e.name;
        out += pool_ + "*" + relative + " ";
        out += folders_below(relative);
    }
    return out;
}

std::string PoolBrowser::get_groups_down(const std::string& location) const { return folders_below(location); }
std::string PoolBrowser::get_all_groups() const { return folders_below(std::string()); }

}  // namespace videlicet::viz
