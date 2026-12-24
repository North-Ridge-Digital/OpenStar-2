// Draws the windows of the object editors (artist_gl: GEOM_EDITOR / FONT_EDITOR / IMAGE_EDITOR / MATERIAL_EDITOR redraw) for objects of a pool (read only) into PNG and PPM files; the
// real UI sessions compare their editor windows with these frames.
// usage: artist_editor_frames <pool dir (data)> <out dir> <geom|font|image|material> [location] [width height] [--text T] [--res N] [--mode f|o|w] [--zoom N] [--view N]
//                              [--material "<15 numbers of Material DATA GET>"] [--crop l r t b] [--image-mode N]
#include "videlicet/artist_gl.hpp"
#include "videlicet/peak.hpp"
#include "videlicet/picture_ops.hpp"
#include "videlicet/still_picture.hpp"

#include <cstdio>
#include <iostream>
#include <sstream>

namespace fs = std::filesystem;
using namespace videlicet;

int main(int argc, char** argv) {
    if (argc < 4) {
        std::cerr << "usage: artist_editor_frames <pool> <out> <geom|font|image|material> [location] [w h] [options]\n";
        return 2;
    }
    const fs::path pool = argv[1], out = argv[2];
    const std::string kind = argv[3];
    std::vector<std::string> positional;
    std::string text = "Hello World 123", draw_mode = "f", material_text;
    int resolution = 2, zoom = 1, view_number = 0, image_mode = 0;
    std::array<int, 4> crop{0, 0, 0, 0};
    for (int i = 4; i < argc; ++i) {
        const std::string a = argv[i];
        const auto next = [&]() -> std::string { return i + 1 < argc ? argv[++i] : ""; };
        if (a == "--text") text = next();
        else if (a == "--res") resolution = std::atoi(next().c_str());
        else if (a == "--mode") draw_mode = next();
        else if (a == "--zoom") zoom = std::atoi(next().c_str());
        else if (a == "--view") view_number = std::atoi(next().c_str());
        else if (a == "--image-mode") image_mode = std::atoi(next().c_str());
        else if (a == "--material") material_text = next();
        else if (a == "--crop") for (auto& c : crop) c = std::atoi(next().c_str());
        else positional.push_back(a);
    }
    const std::string location = positional.size() > 0 ? positional[0] : "";
    const unsigned width = positional.size() > 2 ? unsigned(std::atoi(positional[1].c_str())) : 400, height = positional.size() > 2 ? unsigned(std::atoi(positional[2].c_str())) : 300;
    fs::create_directories(out);
    try {
        render::Image image;
        std::vector<std::string> warnings;
        if (kind == "geom") {
            const auto file = peak::load(pool / "geom" / (location + ".peak"));
            const auto geometry = scene::read_group_geometry(file, peak::parse_tags(file.payload));
            artist_gl::GeometryEditorView view;
            image = artist_gl::geometry_editor_frame(geometry, pool, width, height, view, &warnings);
        } else if (kind == "font") {
            const auto font = render::load_font_file(pool / "font" / (location + ".peak"));
            image = artist_gl::font_editor_frame(*font, resolution, text, draw_mode.empty() ? 'f' : draw_mode[0], width, height);
        } else if (kind == "image") {
            const auto picture = render::picture_from_peak(peak::load(pool / "image" / (location + ".peak")));
            const auto& original = picture->original();
            artist_gl::ImageEditorView view;
            view.view = view_number ? view_number : (original.format() == 0x1906 ? 2 : 1);
            view.zoom = zoom;
            view.mode = image_mode;
            view.crop_left = crop[0];
            view.crop_right = crop[1];
            view.crop_top = crop[2];
            view.crop_bottom = crop[3];
            const auto pixels = original.pixels();
            artist_gl::ImagePixels data{original.width(), original.height(), original.format(), pixels.data()};
            image = artist_gl::image_editor_frame(data, view, width, height);
        } else if (kind == "material") {
            artist_gl::MaterialSpec spec;
            if (!material_text.empty()) {
                std::istringstream in(material_text);
                std::array<double, 15> v{};
                for (auto& value : v) in >> value;
                for (std::size_t i = 0; i < 3; ++i) {
                    spec.ambient[i] = float(v[i]);
                    spec.diffuse[i] = float(v[3 + i]);
                    spec.specular[i] = float(v[6 + i]);
                    spec.emission[i] = float(v[9 + i]);
                }
                spec.shininess = float(v[12] * 1.28);
                spec.alpha = float(v[13] / 100.0);
                spec.enlighted = v[14] != 0;
            }
            image = artist_gl::material_editor_frame(spec, width, height);
        } else throw std::runtime_error("unknown kind");
        for (const auto& w : warnings) std::cerr << w << "\n";
        render::save_png(out / (kind + ".png"), image);
        if (FILE* f = std::fopen((out / (kind + ".ppm")).string().c_str(), "wb")) {
            std::fprintf(f, "P6\n%u %u\n255\n", image.width, image.height);
            for (std::size_t i = 0; i + 3 < image.rgba.size(); i += 4) std::fwrite(&image.rgba[i], 1, 3, f);
            std::fclose(f);
        }
        std::cout << kind << " " << image.width << "x" << image.height << "\n";
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
