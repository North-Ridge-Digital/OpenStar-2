// pe_subsystem <exe> <subsystem>: sets the Subsystem field of a PE image's optional header (2 = Windows GUI, 3 = console).
// Used by the viz_front target: stock viz.exe is a GUI-subsystem program (docs/TSII_OUTPUT.md "viz.exe front").
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>

int main(int argc, char** argv) {
    if (argc != 3) {std::fprintf(stderr, "usage: pe_subsystem <exe> <subsystem>\n"); return 2;}
    std::fstream f(argv[1], std::ios::in | std::ios::out | std::ios::binary);
    if (!f) {std::fprintf(stderr, "pe_subsystem: cannot open %s\n", argv[1]); return 1;}
    std::uint32_t pe = 0;
    f.seekg(0x3C);
    f.read(reinterpret_cast<char*>(&pe), 4);
    char sig[4] = {};
    f.seekg(pe);
    f.read(sig, 4);
    if (!f || sig[0] != 'P' || sig[1] != 'E' || sig[2] || sig[3]) {std::fprintf(stderr, "pe_subsystem: %s is no PE image\n", argv[1]); return 1;}
    const std::uint16_t value = static_cast<std::uint16_t>(std::atoi(argv[2]));
    f.seekp(pe + 24 + 68);  // optional header + Subsystem (same offset in PE32 and PE32+)
    f.write(reinterpret_cast<const char*>(&value), 2);
    return f ? 0 : 1;
}
