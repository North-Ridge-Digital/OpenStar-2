// Header census over .peak files: distinct (type, kind, version, flags, block) tuples with counts,
// plus per-file listing of scenes lacking given tokens (token list via --missing hex,hex).
// Read-only. Usage: peak_header_census <root> [<root>...] [--missing 2300,2900] [--list]
#include "videlicet/peak.hpp"
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

int main(int argc, char** argv) {
    std::vector<std::string> roots;
    std::vector<unsigned> missing;
    bool list = false;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--missing" && i + 1 < argc) {
            std::stringstream ss(argv[++i]);
            std::string t;
            while (std::getline(ss, t, ',')) missing.push_back(unsigned(std::stoul(t, nullptr, 16)));
        } else if (a == "--list") list = true;
        else roots.push_back(a);
    }
    std::map<std::string, std::size_t> tuples;
    for (const auto& root : roots) {
        for (const auto& entry : std::filesystem::recursive_directory_iterator(root)) {
            if (!entry.is_regular_file() || entry.path().extension() != ".peak") continue;
            try {
                const auto file = videlicet::peak::load(entry.path());
                char buf[256];
                std::snprintf(buf, sizeof buf, "type=%u kind=%s version=%s flags=%08x block=%u chunks=%s", file.header.type_id,
                              file.header.kind.c_str(), file.header.version.c_str(), file.header.flags, file.header.block_size, "");
                ++tuples[buf];
                if (file.header.kind != "Peak_Scene") continue;
                if (list || !missing.empty()) {
                    std::set<unsigned> seen;
                    const auto& p = file.payload;
                    for (std::size_t i = 0; i + 2 < p.size();) {
                        if (p[i] != 0xfe) {++i; continue;}
                        if (p[i + 1] == 0xfe) {i += 2; continue;}
                        if (p[i + 1] < 0x80) seen.insert((p[i + 1] << 8) | p[i + 2]);
                        i += 3;
                    }
                    std::string lacks;
                    for (auto t : missing) if (!seen.count(t)) {char b[16]; std::snprintf(b, sizeof b, " %04x", t); lacks += b;}
                    if (list || !lacks.empty()) std::printf("%s | %s | lacks:%s\n", entry.path().string().c_str(), buf, lacks.c_str());
                }
            } catch (const std::exception& e) {std::cerr << entry.path() << ": " << e.what() << '\n';}
        }
    }
    for (const auto& [k, v] : tuples) std::printf("%6zu  %s\n", v, k.c_str());
}
