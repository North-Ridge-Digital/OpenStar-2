// A6a corpus check, engine side: asks the engine (GUI queue, read only) for the folders, the objects and the icons of the five database pools of a unit's data directory and writes
// the answers to a text file; tests/recon/pool_listing_check.py compares them with the file system (os.walk, os.stat, the .icon files), which shares no code with this tool.
// usage: pool_listing_dump <data directory> <config directory (VIZ.cfg)> <out file>
#include "videlicet/viz_engine.hpp"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

using namespace videlicet;
namespace fs = std::filesystem;

namespace {
std::string ask(viz::Engine& engine, int& number, const std::string& command) {
    const std::string n = std::to_string(number++ % 90000 + 10);
    engine.queue_gui(n + " " + command);
    engine.field(0, 0);
    for (int tries = 0; tries < 5; ++tries) {
        for (const auto& m : engine.take_gui_messages())
            if (m.rfind(n + " ", 0) == 0) return m.substr(n.size() + 1);
        engine.field(0, 0);
    }
    return "(no answer)";
}
}  // namespace

int main(int argc, char** argv) {
    if (argc < 4) {
        std::cerr << "usage: pool_listing_dump <data directory> <config directory> <out file>\n";
        return 2;
    }
    viz::EngineOptions options;
    options.pool = argv[1];
    options.config_directory = argv[2];
    viz::Engine engine(options);
    std::ofstream out(argv[3], std::ios::binary);
    int number = 1;
    for (const char* pool : {"SCENE", "GEOM", "MATERIAL", "FONT", "IMAGE"}) {
        const std::string all = ask(engine, number, std::string(pool) + " GET_ALL_GROUPS");
        out << "ALL\t" << pool << "\t" << all << "\n";
        std::vector<std::string> folders{""};
        {
            std::istringstream tokens(all);
            const std::string prefix = std::string(pool) + "*";
            for (std::string t; tokens >> t;)
                if (t.rfind(prefix, 0) == 0) folders.push_back(t.substr(prefix.size()));
        }
        for (const auto& folder : folders) {
            const std::string location = folder.empty() ? std::string(pool) : std::string(pool) + "*" + folder;
            out << "DETAIL\t" << pool << "\t" << folder << "\t" << ask(engine, number, location + " GET_DETAIL") << "\n";
            out << "GROUPS\t" << pool << "\t" << folder << "\t" << ask(engine, number, location + " GET_GROUPS_DETAIL") << "\n";
        }
    }
    // the icon channel: the icon of every object the dump listed, as the engine sends it (width, height, byte sum, first and last bytes)
    out.flush();
    std::ifstream in(argv[3], std::ios::binary);
    std::string line;
    std::vector<std::pair<std::string, std::string>> objects;  // (pool, location)
    while (std::getline(in, line)) {
        std::istringstream fields(line);
        std::string kind, pool, folder;
        std::getline(fields, kind, '\t');
        if (kind != "DETAIL") continue;
        std::getline(fields, pool, '\t');
        std::getline(fields, folder, '\t');
        std::string answer;
        std::getline(fields, answer);
        std::size_t at = 0;
        while ((at = answer.find("{" + pool + "*", at)) != std::string::npos) {
            const auto end = answer.find(' ', at);
            objects.push_back({pool, answer.substr(at + 1 + pool.size() + 1, end - at - 1 - pool.size() - 1)});
            at = end;
        }
    }
    for (const auto& [pool, location] : objects) {
        const auto icon = engine.icon_for_request(pool + "*" + location);
        if (!icon) {
            out << "ICON\t" << pool << "\t" << location << "\tnone\n";
            continue;
        }
        unsigned long long sum = 0;
        for (const auto b : icon->rgb) sum += b;
        char head[64] = {};
        std::snprintf(head, sizeof head, "%d %d %llu", icon->width, icon->height, sum);
        out << "ICON\t" << pool << "\t" << location << "\t" << head << "\t" << int(icon->rgb.front()) << " " << int(icon->rgb.back()) << "\n";
    }
    return 0;
}
