// Round trip of the engine's own VIZ.cfg files through the reconstructed CONFIGURATION_DATA::Load / Save (A6b, docs/ARTIST_ADMIN.md).
// usage: cfg_roundtrip <scratch dir> <VIZ.cfg> [<VIZ.cfg> ...]
// Every input is read only; the Save output goes to <scratch dir>\<n>.cfg (refused when that is the input's directory). Prints one line per file:
// IDENTICAL, or the first differing line number and both lines. A second pass loads the saved file again and requires the save of that to be identical (idempotent).
#include "videlicet/cfg_data.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

namespace fs = std::filesystem;
using namespace videlicet;

static std::string slurp(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}
static std::vector<std::string> lines_of(const std::string& t) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : t) {
        if (c == '\n') {out.push_back(cur);cur.clear();}
        else if (c != '\r') cur.push_back(c);
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "usage: cfg_roundtrip <scratch dir> <VIZ.cfg>...\n";
        return 2;
    }
    const fs::path scratch = fs::weakly_canonical(argv[1]);
    fs::create_directories(scratch);
    int failures = 0;
    for (int i = 2; i < argc; ++i) {
        const fs::path in = fs::weakly_canonical(argv[i]);
        if (in.parent_path() == scratch) {
            std::cerr << "refused: the scratch directory is the input's directory\n";
            return 2;
        }
        cfg::Data data;
        if (!cfg::load(data, in)) {
            std::cout << in.string() << ": cannot open\n";
            ++failures;
            continue;
        }
        const fs::path out = scratch / (std::to_string(i - 1) + ".cfg");
        if (!cfg::save(data, out)) {
            std::cout << in.string() << ": cannot write " << out.string() << "\n";
            ++failures;
            continue;
        }
        const auto original = slurp(in), saved = slurp(out);
        cfg::Data again;
        cfg::load(again, out);
        const auto second = cfg::save_text(again);
        bool idempotent = true;
        {
            std::string crlf;
            for (char c : second) {if (c == '\n') crlf.push_back('\r');crlf.push_back(c);}
            idempotent = crlf == saved;
        }
        if (original == saved) {
            std::cout << in.string() << ": IDENTICAL (" << original.size() << " bytes), second pass " << (idempotent ? "identical" : "DIFFERS") << "\n";
            if (!idempotent) ++failures;
            continue;
        }
        const auto a = lines_of(original), b = lines_of(saved);
        std::size_t n = 0, diffs = 0;
        std::cout << in.string() << ": DIFFERS (" << original.size() << " against " << saved.size() << " bytes, " << a.size() << " against " << b.size() << " lines)\n";
        for (; n < std::max(a.size(), b.size()) && diffs < 12; ++n) {
            const std::string x = n < a.size() ? a[n] : "<none>", y = n < b.size() ? b[n] : "<none>";
            if (x != y) {
                std::cout << "  line " << n + 1 << ": [" << x << "] against [" << y << "]\n";
                ++diffs;
            }
        }
        ++failures;
    }
    return failures ? 1 : 0;
}
