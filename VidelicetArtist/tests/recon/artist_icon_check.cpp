// Compares icons drawn by artist_gl (Scenepool::create_icon 00656070, Fontpool::create_icon 0047F830, Geompool::create_icon 004C1C90) with the .icon files next to the objects of a
// pool (read only).
// usage: artist_icon_check <scene|font|geom> <pool dir (the data directory)> <out dir (below the build directory)> [aspect] [limit] [name filter] [offset]
// Writes <out>/icons.tsv (one row per object: pixels, exact fraction, mean absolute difference per channel, maximum difference) and, for the first few objects, side by side PNGs.
#include "videlicet/artist_gl.hpp"
#include "videlicet/peak.hpp"
#include "videlicet/render.hpp"
#include "videlicet/scene.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>

namespace fs = std::filesystem;
using namespace videlicet;

int main(int argc, char** argv) {
    if (argc < 4) {
        std::cerr << "usage: artist_icon_check <scene|font|geom> <pool dir> <out dir> [aspect] [limit] [filter] [offset]\n";
        return 2;
    }
    const std::string kind = argv[1];
    const fs::path pool = argv[2], out = argv[3];
    const double aspect = argc > 4 ? std::atof(argv[4]) : 0.0;
    const std::size_t limit = argc > 5 ? std::size_t(std::atoi(argv[5])) : 20;
    const std::string filter = argc > 6 ? argv[6] : "";
    const std::size_t offset = argc > 7 ? std::size_t(std::atoi(argv[7])) : 0;
    fs::create_directories(out);
    std::vector<fs::path> objects;
    for (const auto& entry : fs::recursive_directory_iterator(pool / kind))
        if (entry.is_regular_file() && entry.path().extension() == ".peak") {
            auto icon = entry.path();
            icon.replace_extension(".icon");
            if (!fs::exists(icon)) continue;
            if (!filter.empty() && entry.path().generic_string().find(filter) == std::string::npos) continue;
            objects.push_back(entry.path());
        }
    std::sort(objects.begin(), objects.end());
    std::ofstream tsv(out / "icons.tsv");
    tsv << "object\twidth\theight\texact\tmean_abs\tmax_abs\tnonblack_native\tnonblack_ours\terror\n";
    std::size_t done = 0, failures = 0;
    double exact_sum = 0, mean_sum = 0;
    for (std::size_t i = offset; i < objects.size() && done < limit; ++i, ++done) {
        const auto& path = objects[i];
        auto icon_path = path;
        icon_path.replace_extension(".icon");
        const auto name = fs::relative(path, pool / kind).generic_string();
        try {
            std::ifstream in(icon_path, std::ios::binary);
            const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            const auto native = runtime::Icon::load_bytes(bytes);
            if (!native) throw std::runtime_error("native icon unreadable");
            std::vector<std::string> warnings;
            runtime::Icon ours;
            if (kind == "scene") {
                const auto file = peak::load(path);
                const auto scene = scene::read(file, peak::parse_tags(file.payload));
                ours = artist_gl::scene_icon(scene, pool, native->width(), native->height(), aspect, &warnings);
            } else if (kind == "font") {
                const auto font = render::load_font_file(path);
                ours = artist_gl::font_icon(*font, 0, native->width(), native->height());
            } else if (kind == "geom") {
                const auto file = peak::load(path);
                const auto geometry = scene::read_group_geometry(file, peak::parse_tags(file.payload));
                ours = artist_gl::geometry_icon(geometry, pool, native->width(), native->height(), false, &warnings);
            } else throw std::runtime_error("unknown kind");
            if (done < 3) for (const auto& w : warnings) std::cerr << name << ": " << w << '\n';
            const auto a = native->rgb(), b = ours.rgb();
            if (a.size() != b.size()) throw std::runtime_error("size differs");
            std::size_t same = 0, nb_a = 0, nb_b = 0;
            double sum = 0;
            int maximum = 0;
            for (std::size_t p = 0; p < a.size(); p += 3) {
                bool equal = true;
                bool ba = false, bb = false;
                for (int c = 0; c < 3; ++c) {
                    const int d = std::abs(int(a[p + c]) - int(b[p + c]));
                    if (d) equal = false;
                    sum += d;
                    maximum = std::max(maximum, d);
                    if (a[p + c]) ba = true;
                    if (b[p + c]) bb = true;
                }
                same += equal;
                nb_a += ba;
                nb_b += bb;
            }
            const double pixels = double(a.size()) / 3;
            exact_sum += double(same) / pixels;
            mean_sum += sum / double(a.size());
            tsv << name << '\t' << native->width() << '\t' << native->height() << '\t' << double(same) / pixels << '\t' << sum / double(a.size()) << '\t' << maximum << '\t'
                << double(nb_a) / pixels << '\t' << double(nb_b) / pixels << "\t\n";
            if (done < 6) {  // side by side: native | ours
                render::Image image;
                image.width = native->width() * 2;
                image.height = native->height();
                image.rgba.assign(std::size_t(image.width) * image.height * 4, 255);
                for (unsigned y = 0; y < native->height(); ++y)
                    for (unsigned x = 0; x < native->width(); ++x)
                        for (int c = 0; c < 3; ++c) {
                            image.rgba[(std::size_t(y) * image.width + x) * 4 + c] = a[(std::size_t(y) * native->width() + x) * 3 + c];
                            image.rgba[(std::size_t(y) * image.width + native->width() + x) * 4 + c] = b[(std::size_t(y) * native->width() + x) * 3 + c];
                        }
                render::save_png(out / (std::to_string(i) + ".png"), image);
                const auto ours_bytes = ours.save_bytes();
                std::ofstream(out / (std::to_string(i) + "-ours.icon"), std::ios::binary).write(reinterpret_cast<const char*>(ours_bytes.data()), std::streamsize(ours_bytes.size()));
            }
        } catch (const std::exception& e) {
            ++failures;
            tsv << name << "\t\t\t\t\t\t\t\t" << e.what() << '\n';
        }
    }
    std::cout << kind << " objects " << done << " failures " << failures << " mean exact fraction " << (done - failures ? exact_sum / double(done - failures) : 0.0) << " mean abs "
              << (done - failures ? mean_sum / double(done - failures) : 0.0) << "\n";
    return 0;
}
