// Decodes an image file with the reconstructed IFL readers and writes the result as a binary PNM, rows top first (so that an independent decoder can be compared pixel by pixel).
// usage: ifl_dump <input file> <output .pnm>      exit code 0 = converted, 1 = not converted (the reason on stdout), 2 = usage
// The input is only read.
#include "videlicet/ifl_image.hpp"

#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

int main(int argc, char** argv) {
    if (argc != 3) {
        std::cerr << "usage: ifl_dump <input> <output.pnm>\n";
        return 2;
    }
    std::ifstream in(argv[1], std::ios::binary);
    const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    const auto result = videlicet::runtime::ifl::read(bytes, true, argv[1]);
    std::cout << videlicet::runtime::ifl::format_name(result.format) << " opened=" << result.opened << " converted=" << result.converted << " " << result.width << "x" << result.height << " gl=0x" << std::hex
              << result.gl_format << std::dec << " " << result.message << "\n";
    if (!result.converted) return 1;
    unsigned channels = result.gl_format == 0x1909 ? 1 : result.gl_format == 0x190A ? 2 : result.gl_format == 0x1907 || result.gl_format == 0x80E0 ? 3 : 4;
    std::ofstream out(argv[2], std::ios::binary | std::ios::trunc);
    // channels: 1 -> P5, 3 -> P6; 2 and 4 have no PNM: written as a P6/P5 of the colour channels followed by a separate alpha plane file
    out << (channels == 1 || channels == 2 ? "P5" : "P6") << "\n" << result.width << " " << result.height << "\n255\n";
    const unsigned colour = channels == 2 ? 1 : channels == 4 ? 3 : channels;
    for (unsigned row = 0; row < result.height; ++row) {
        const unsigned y = result.height - 1 - row;  // the pixels are bottom first
        for (unsigned x = 0; x < result.width; ++x)
            out.write(reinterpret_cast<const char*>(&result.pixels[(std::size_t(y) * result.width + x) * channels]), colour);
    }
    if (channels == 2 || channels == 4) {
        std::ofstream alpha(std::string(argv[2]) + ".alpha", std::ios::binary | std::ios::trunc);
        for (unsigned row = 0; row < result.height; ++row) {
            const unsigned y = result.height - 1 - row;
            for (unsigned x = 0; x < result.width; ++x) alpha.put(char(result.pixels[(std::size_t(y) * result.width + x) * channels + colour]));
        }
    }
    return 0;
}
