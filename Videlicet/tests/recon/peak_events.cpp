// Linear PEAK event dump: every FE token and every data run in file order, no
// recovery heuristics. B tttt = begin token, E tttt = end (complement) token,
// D n hex... = n data bytes (FE FE already unescaped). Depth follows begin/end
// pairing only (fixed-grammar leaves that never close simply stay open, which
// shows exactly where the writer leaves tokens unclosed).
// Usage: peak_events <file.peak> [max-data-bytes-shown]
#include "videlicet/peak.hpp"
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <vector>

int main(int argc, char** argv) {
    if (argc < 2) {std::cerr << "peak_events <file.peak> [max-data]\n"; return 2;}
    const std::size_t shown = argc > 2 ? std::strtoul(argv[2], nullptr, 10) : 24;
    const auto file = videlicet::peak::load(argv[1]);
    const auto& p = file.payload;
    std::printf("kind=%s version=%s type=%u flags=%08x payload=%zu\n", file.header.kind.c_str(),
                file.header.version.c_str(), file.header.type_id, file.header.flags, p.size());
    std::vector<unsigned> stack;
    std::size_t i = 0, index = 0;
    while (i < p.size()) {
        if (p[i] == 0xfe && i + 1 < p.size() && p[i + 1] != 0xfe) {
            const unsigned t = (p[i + 1] << 8) | p[i + 2];
            if (p[i + 1] >= 0x80) {
                const unsigned open = (~t) & 0xffff;
                bool found = false;
                for (std::size_t k = stack.size(); k > 0; --k) if (stack[k - 1] == open) {stack.resize(k - 1); found = true; break;}
                std::printf("%6zu %*sE %04x%s\n", index++, int(stack.size()) * 2, "", open, found ? "" : " (unmatched)");
            } else {
                std::printf("%6zu %*sB %04x\n", index++, int(stack.size()) * 2, "", t);
                stack.push_back(t);
            }
            i += 3;
            continue;
        }
        std::vector<unsigned char> run;
        while (i < p.size()) {
            if (p[i] == 0xfe) {
                if (i + 1 < p.size() && p[i + 1] == 0xfe) {run.push_back(0xfe); i += 2; continue;}
                break;
            }
            run.push_back(p[i++]);
        }
        std::printf("%6zu %*sD %zu", index++, int(stack.size()) * 2 + 2, "", run.size());
        for (std::size_t k = 0; k < run.size() && k < shown; ++k) std::printf(" %02x", run[k]);
        if (run.size() > shown) std::printf(" ...");
        std::printf("\n");
    }
    return 0;
}
