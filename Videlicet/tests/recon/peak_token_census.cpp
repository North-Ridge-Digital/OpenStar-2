// Token census over .peak files (linear events, no tree recovery): for every
// begin token the number of files and occurrences, and how often an end token
// followed it (closed) versus never closed in the same nesting. Read-only.
// Usage: peak_token_census <root> [<root>...]  (only *.peak files whose kind is Peak_Scene)
#include "videlicet/peak.hpp"
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <map>
#include <set>
#include <vector>

int main(int argc, char** argv) {
    struct Stat {std::size_t files = 0, begins = 0, ends = 0;};
    std::map<unsigned, Stat> stats;
    std::size_t scenes = 0;
    std::string kind = "Peak_Scene";
    for (int a = 1; a < argc; ++a) {
        if (std::string(argv[a]) == "--kind" && a + 1 < argc) {kind = argv[++a]; continue;}
        for (const auto& entry : std::filesystem::recursive_directory_iterator(argv[a])) {
            if (!entry.is_regular_file() || entry.path().extension() != ".peak") continue;
            try {
                const auto file = videlicet::peak::load(entry.path());
                if (file.header.kind != kind) continue;
                ++scenes;
                const auto& p = file.payload;
                std::set<unsigned> seen;
                for (std::size_t i = 0; i < p.size();) {
                    if (p[i] != 0xfe) {++i; continue;}
                    if (i + 1 < p.size() && p[i + 1] == 0xfe) {i += 2; continue;}
                    if (i + 2 >= p.size()) break;
                    const unsigned t = (p[i + 1] << 8) | p[i + 2];
                    if (p[i + 1] >= 0x80) {++stats[(~t) & 0xffff].ends;}
                    else {auto& s = stats[t]; ++s.begins; if (seen.insert(t).second) ++s.files;}
                    i += 3;
                }
            } catch (const std::exception& e) {std::cerr << entry.path() << ": " << e.what() << '\n';}
        }
    }
    std::cout << "scenes=" << scenes << '\n';
    for (const auto& [t, s] : stats) std::printf("%04x files=%zu begins=%zu ends=%zu\n", t, s.files, s.begins, s.ends);
}
