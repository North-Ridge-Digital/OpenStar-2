#pragma once
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace videlicet::runtime {class Instance;}
namespace videlicet::runtime::image_clip {
// Original 100031B0: fixed-position fields, local CRT standard time (isdst=0),
// signed minutes after epoch 1,000,000,000. Short input safely returns -1.
std::int32_t parse_time(std::string_view text);
using TimeParser=std::function<std::int32_t(std::string_view)>;
using PathConverter=std::function<std::string(std::string_view)>;

struct FileOptions {
    bool time_mode=false;
    std::string start_time,end_time,base_path;
    std::int32_t first_image=0,number_to_load=0,internal_format=0;
    // Native +3661 is cached before reading headers, not recomputed when a
    // START_TIME/END_TIME directive changes the parsed window.
    std::optional<bool> invalid_time_range;
};
// Read evaluated instance-local parameters using the native registration defaults.
// Does not perform PLUGIN_LOAD/INIT, file I/O or image import.
FileOptions file_options(const Instance& instance,std::size_t plugin);
struct Entry {
    std::string name; // Native list stores '/' + quoted filename.
    std::int32_t time=-1;
};

// Native file-list kernel 10007DD0 and lookup helpers. This is deliberately
// distinct from the inline VLN command parser 100078B0; their grammars differ.
// No image import, threads, dissolve, plugin callbacks or wire adapter implied.
class FileList {
public:
    void read(std::string_view text,FileOptions options,
              TimeParser time_parser=parse_time,PathConverter convert_path={});
    const FileOptions& options() const {return options_;}
    const std::string& georeference_file() const {return georeference_file_;}
    std::int32_t start_time() const {return start_;}
    std::int32_t end_time() const {return end_;}
    std::span<const Entry> entries() const {return {slots_.data(),count_};}
    std::size_t capacity() const {return slots_.size();}
    // Native searches allocated slots, including unused time=-1 entries.
    std::optional<std::size_t> find(std::int32_t time,bool closest,bool on_time=false) const;
    std::optional<std::pair<std::int32_t,std::int32_t>> bracket(std::int32_t time) const;
    std::int32_t time_at(float percentage) const;
    std::optional<std::string> path(std::int32_t time,PathConverter convert_path={}) const;
    // 10005460 with a2=0: key of the earliest valid slot (slot 0 is the seed even when its key is -1).
    std::int32_t earliest_key() const;
    // Number of allocated slots whose key is not -1 (+188 as 100078B0 recomputes it).
    std::int32_t valid_keys() const;
    // PLUGIN_CHANGED_CALLBACK cases 12/13 (1000B4A0): sStartTime/sEndTime re-parse the cached
    // window (+3596/+3600) without touching the entries.
    void set_start(std::string text,TimeParser parse=parse_time);
    void set_end(std::string text,TimeParser parse=parse_time);
    // 100078B0: the inline VLN command text parser. Different grammar from read() (10007DD0).
    // `time_data` is the TIME_DATA flag state carried between calls (native a3/a4); `importable`
    // is stat() success plus 10002980 on the converted path. Returns the entries added (v42).
    // BASE_PATH, NOF_FRAMES and FORMAT are NOT directives here: such lines are tried as file entries.
    std::size_t read_inline(std::string_view text,FileOptions options,bool& time_data,
                            const std::function<bool(const std::string&)>& importable,
                            TimeParser parse_time_text=parse_time,PathConverter convert_path={});
    // Numbered scan (1000A2A0 with +868 == 0): table of "/name" entries with compact keys 0..n-1.
    void assign_compact(FileOptions options,std::vector<std::string> names);
private:
    void allocate(std::size_t requested);
    FileOptions options_;
    std::vector<Entry> slots_;
    std::size_t count_=0;
    std::int32_t start_=-1,end_=-1;
    std::string georeference_file_;
};
}
