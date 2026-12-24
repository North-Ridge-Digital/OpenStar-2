// A6a: IMAGE IMPORT of a TIFF file against the original engine's own result. The unit pool has the pair `Weekend_Proj_Fcast_HD_1.tif` -> `Weekend_Proj_Fcast_HD_1.peak` / `.icon` next to each other
// (the TIFF was imported by the original engine); this tool imports the TIFF with the replica into a scratch pool and compares the payload, the header and the icon with the original files.
// usage: image_import_check <tif> <original .peak> <original .icon> <viz directory with VIZ.cfg (read only)> <work directory>
// The work directory is created below the given path (it must not exist yet); nothing is written elsewhere.
#include "videlicet/peak.hpp"
#include "videlicet/viz_engine.hpp"

#include <filesystem>
#include <fstream>
#include <cstdio>
#include <iostream>

using namespace videlicet;
namespace fs = std::filesystem;

namespace {
std::vector<std::uint8_t> read_bytes(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    return std::vector<std::uint8_t>((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}
}  // namespace

int main(int argc, char** argv) {
    if (argc < 6) {
        std::cerr << "usage: image_import_check <tif> <original .peak> <original .icon> <viz directory> <work directory>\n";
        return 2;
    }
    const fs::path tif = argv[1], original_peak = argv[2], original_icon = argv[3], viz = argv[4], work = argv[5];
    if (fs::exists(work)) {
        std::cerr << "the work directory exists already\n";
        return 2;
    }
    fs::create_directories(work / "data" / "image");
    fs::create_directories(work / "save" / "import");
    fs::copy_file(tif, work / "save" / "import" / tif.filename());
    viz::EngineOptions options;
    options.pool = work / "data";
    options.config_directory = viz;
    options.save_root = work / "save";
    viz::Engine engine(options);
    engine.queue_gui("1 IMAGE IMPORT \"" + (work / "save" / "import" / tif.filename()).generic_string() + "\"");
    engine.field(0, 0);
    for (const auto& m : engine.take_gui_messages()) std::cout << "engine: " << m << "\n";
    const auto name = tif.stem().string();
    const fs::path ours = work / "save" / "image" / (name + ".peak");
    const fs::path our_icon = work / "save" / "image" / (name + ".icon");
    if (!fs::exists(ours)) {
        std::cout << "no file was written\n";
        return 1;
    }
    const auto a = read_bytes(ours), b = read_bytes(original_peak);
    const auto fa = peak::load(a), fb = peak::load(b);
    std::cout << "file bytes: ours " << a.size() << ", original " << b.size() << (a == b ? "  IDENTICAL" : "  differ") << "\n";
    {
        // WriteHeader 006BB580 writes 36 bytes; the two reserved flag bytes are stack residue of the original (never invented here)
        std::size_t header_different = 0, body_different = 0;
        for (std::size_t i = 0; i < std::min(a.size(), b.size()); ++i)
            if (a[i] != b[i]) (i < 36 ? header_different : body_different)++;
        std::cout << "bytes that differ: " << header_different << " in the 36 byte header, " << body_different << " after it" << (a.size() == b.size() ? "" : "  (sizes differ)") << "\n";
    }
    std::cout << "header: type " << fa.header.type_id << "/" << fb.header.type_id << " kind " << fa.header.kind << "/" << fb.header.kind << " flags 0x" << std::hex << fa.header.flags << "/0x" << fb.header.flags << std::dec << "\n";
    std::cout << "payload bytes: ours " << fa.payload.size() << ", original " << fb.payload.size() << (fa.payload == fb.payload ? "  IDENTICAL" : "  differ") << "\n";
    if (fa.payload != fb.payload) {
        std::size_t first = 0;
        while (first < fa.payload.size() && first < fb.payload.size() && fa.payload[first] == fb.payload[first]) ++first;
        std::size_t different = 0;
        for (std::size_t i = 0; i < std::min(fa.payload.size(), fb.payload.size()); ++i) different += fa.payload[i] != fb.payload[i];
        std::cout << "first difference at payload byte " << first << ", " << different << " bytes differ\n";
        const auto tail = [&](const char* label, const std::vector<std::uint8_t>& payload) {
            const std::size_t from = first >= 24 ? first - 24 : 0;
            std::cout << label << " payload from byte " << from << ":";
            char text[8];
            for (std::size_t i = from; i < payload.size() && i < first + 40; ++i) {
                std::snprintf(text, sizeof text, " %02X", payload[i]);
                std::cout << text;
            }
            std::cout << "\n";
        };
        tail("ours    ", fa.payload);
        tail("original", fb.payload);
    }
    const auto ia = read_bytes(our_icon), ib = read_bytes(original_icon);
    std::cout << "icon bytes: ours " << ia.size() << ", original " << ib.size() << (ia == ib ? "  IDENTICAL" : "  differ") << "\n";
    if (ia != ib) {
        std::size_t different = 0, worst = 0;
        for (std::size_t i = 0; i < std::min(ia.size(), ib.size()); ++i) {
            const int d = std::abs(int(ia[i]) - int(ib[i]));
            different += d != 0;
            worst = std::max<std::size_t>(worst, std::size_t(d));
        }
        std::cout << "icon: " << different << " bytes differ, the largest difference is " << worst << "\n";
    }
    return fa.payload == fb.payload ? 0 : 1;
}
