#pragma once
#include <filesystem>
#include <string>
#include <vector>

// Read-only listing commands of a database pool (Pool::_command 00613EE0): the Artist UI's Scene / Object / Material / Font / Image databases use
// them to fill their folder tree and file lists. Platform free. Evidence: GET and GET_DETAIL in Pool::_command, Pool::Get_Groups 0060CDE0,
// Get_Groups_Detail 0060D0B0, Get_Groups_Down 006100C0, Get_All_Groups 00610180 / Get_All_Groups_check_dir 0060D590, select_dir_0 0060B790 and
// is_valid_directory_name 0060C230 (docs/ARTIST_TCL_HOST.md). Nothing here writes to the pool.
namespace videlicet::viz {

class PoolBrowser {
public:
    // `database` is the pool's directory (<data>\scene), `pool` the location prefix ("SCENE"). `overlay` (optional) is a writable directory laid over the read only pool:
    // what the editor saved (SAVE, SAVE_AS, NEW go there, never into the pool) is listed with the pool's objects, and its copy of an object wins.
    PoolBrowser(std::filesystem::path database, std::string pool, std::filesystem::path overlay = {})
        : database_(std::move(database)), pool_(std::move(pool)), overlay_(std::move(overlay)) {}

    // GET: "<POOL>*<dir>/<name> " for every <name>.peak of the folder; " " when it has none or does not exist.
    std::string get(const std::string& location) const;
    // GET_DETAIL: "{<POOL>*<dir>/<name> {} {} {} <%010ld modification time> } " per .peak file; a location that names a single scene lists that one;
    // " " when there is nothing.
    std::string get_detail(const std::string& location) const;
    // GET_GROUPS: the sub folders ("<POOL>*<dir>/<folder> " each), " " when there are none.
    std::string get_groups(const std::string& location) const;
    // GET_GROUPS_DETAIL: "{ <POOL>*<dir>/<folder>  <0|1> } " per sub folder; the flag says whether the folder has sub folders.
    std::string get_groups_detail(const std::string& location) const;
    // GET_GROUPS_DOWN: every folder below `location`; GET_ALL_GROUPS: every folder of the pool (depth first).
    std::string get_groups_down(const std::string& location) const;
    std::string get_all_groups() const;

private:
    std::filesystem::path database_;
    std::string pool_;
    std::filesystem::path overlay_;
    std::vector<std::filesystem::path> directories(const std::string& location) const;
    std::filesystem::path file_of(const std::string& location, const std::string& name) const;
    std::string folders_below(const std::string& location) const;
};

// The folder name rules of the pool (Pool::is_valid_directory_name): no * ( ) ! # $ % ^ " ' ? / \ and not ".svn".
bool valid_pool_folder_name(const std::string& name);

// "%010ld " of a file's modification time (the low 32 bits of the seconds, as the engine's _finddata64i32_t), "NO_DATE " when the file has none.
std::string pool_file_date(const std::filesystem::path& file);
// the same time as the number "%ld" prints (the low 32 bits of the seconds), 0 when the file has none
long pool_file_seconds(const std::filesystem::path& file);

}  // namespace videlicet::viz
