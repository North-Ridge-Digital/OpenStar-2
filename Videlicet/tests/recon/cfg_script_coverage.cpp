// Runs the MAIN*CONFIGURATION command shapes found in the unit's scripts through the reconstructed CONFIGURATION_DATA::command (docs/ARTIST_ADMIN.md).
// usage: cfg_script_coverage <VIZ.cfg> <commands.tsv>
// commands.tsv: one command per line, tab separated: <location with * separators>\t<verb>\t<argument text>. Every command runs on its own copy of the data loaded from the
// (read only) VIZ.cfg. Output: <line number>\t<A|E|P|->\t<text> (answer, error, pending = a hardware query named, nothing).
#include "videlicet/cfg_command.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

using namespace videlicet;

static std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == sep) { out.push_back(cur); cur.clear(); }
        else cur.push_back(c);
    }
    out.push_back(cur);
    return out;
}

int main(int argc, char** argv) {
    if (argc != 3) {
        std::cerr << "usage: cfg_script_coverage <VIZ.cfg> <commands.tsv>\n";
        return 2;
    }
    cfg::Data base;
    if (!cfg::load(base, argv[1])) {
        std::cerr << "cannot read " << argv[1] << "\n";
        return 2;
    }
    std::ifstream in(argv[2]);
    std::string line;
    int number = 0;
    cfg::Environment env;
    env.create_directory = [](const std::string&) { return true; };  // nothing is created here
    while (std::getline(in, line)) {
        ++number;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const auto fields = split(line, '\t');
        if (fields.size() < 2) continue;
        std::vector<std::string> location{fields[0]};
        for (const auto& part : split(fields[0], '*')) location.push_back(part);
        std::vector<std::string> arguments{fields.size() > 2 ? fields[2] : std::string()};
        if (fields.size() > 2) {
            std::istringstream words(fields[2]);
            std::string w;
            while (words >> w) arguments.push_back(w);
        }
        cfg::Data data = base;
        // MAIN*CONFIGURATION*X: the first field after CONFIGURATION is index 3 (location[1] = MAIN, [2] = CONFIGURATION)
        const auto reply = cfg::command(data, location, 3, fields[1], arguments, env);
        if (!reply.pending.empty()) { std::cout << number << "\tP\t" << reply.pending << "\n"; continue; }
        if (reply.items.empty()) { std::cout << number << "\t-\t\n"; continue; }
        for (const auto& item : reply.items) std::cout << number << "\t" << (item.kind == cfg::Reply::Item::Kind::Answer ? "A" : "E") << "\t" << item.text << "\n";
    }
    return 0;
}
