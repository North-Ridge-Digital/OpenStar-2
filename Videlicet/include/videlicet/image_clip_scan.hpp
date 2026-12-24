#pragma once
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace videlicet::runtime::image_clip {
// 10007340: `width` zero-padded ASCII digits, most significant first, computed with float powers of ten
// exactly like the plugin (a value wider than `width` yields digit characters above '9'). Fails (nullopt)
// for width > 10 like the native routine.
std::optional<std::string> format_padded(std::int32_t value,int width);

// 10004C70: the names found in a directory (native skips the first two `_findnext` results, the
// "." and ".." entries). The list is only ever searched linearly with stricmp, so its order is not
// observable; the native qsort leaves the last name outside the sorted range, which is also unobservable.
using DirectoryLister=std::function<std::vector<std::string>(const std::string&)>;
std::vector<std::string> list_directory(const std::string& directory);

// Result of the numbered directory scan 100073D0.
struct NumberedScan {
    std::string directory,prefix,suffix; // +216, +220, +224 (also +108, the base path, in thread mode)
    int padding=0;                      // +1428: digit count of a zero padded run (0 = plain decimal)
    int count=0;                        // +188: names found on disk
    std::int32_t start=0;               // v62: first matched number (the configured one if nothing matched first)
    std::int32_t highest=0;             // v66: highest matched number
};
// `path` is the converted imageLoadFileName. Returns nullopt where the native routine returns 0 (no
// directory part, no trailing digit run, empty or unreadable directory, padding wider than 10 digits,
// or a numeric run at the very start of the file name, which the native routine reads one byte before
// its buffer for and is not imitated). Candidate numbers are tried over [start, start + 10000).
std::optional<NumberedScan> scan_numbered(std::string_view path,const DirectoryLister& lister=list_directory);
// +232 / +236 after the scan: m_iFirstImage + start, and either the explicit count (m_iNofImagesToLoad)
// or the match count, never above the highest matched number.
struct NumberedRange {std::int32_t first=0,last=0;};
NumberedRange numbered_range(const NumberedScan& scan,std::int32_t first_image,std::int32_t images_to_load);
// "/prefix<number>suffix" as 1000A2A0 builds it for one candidate number.
std::string numbered_name(const NumberedScan& scan,std::int32_t number);
}
